// Copyright Epic Games, Inc. All Rights Reserved.
// Copyright (c) Marty Green 2023
// https://github.com/KamikaziUk

// MIT License
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this softwareand associated documentation files(the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions :
// 
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "EnemyCharacter.h"

#include "../Character/BoomerShooterCharacter.h"

#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Kismet/KismetMathLibrary.h"
#include "Math/UnrealMathUtility.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Net/UnrealNetwork.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
}

void AEnemyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCharacter, Health);
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	DistanceAttenuation = NewObject<USoundAttenuation>(this);
	DistanceAttenuation->Attenuation.bAttenuate = true;
	DistanceAttenuation->Attenuation.bSpatialize = true;
	DistanceAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	DistanceAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	DistanceAttenuation->Attenuation.AttenuationShapeExtents = FVector(5000.0f);
	DistanceAttenuation->Attenuation.FalloffDistance = 5000.0f;
	Health = StartingHealth;

	World = GetWorld();
	SquadIndex = static_cast<int32>(GetUniqueID() % 4);
	BotWeaponDamage = SquadIndex == 0 ? 8 : (SquadIndex == 1 ? 6 : 5);
	Player = Cast<ABoomerShooterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	SpawnerManager = nullptr;
	if (!IsValid(FootstepAudio))
	{
		FootstepAudio = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/JumpLand.JumpLand"));
	}
	EnemyShootAudio = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/EnemyShoot.EnemyShoot"));
}

void AEnemyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AEnemyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const float HorizontalSpeed = GetVelocity().Size2D();
	ShootCooldown = FMath::Max(0.0f, ShootCooldown - DeltaTime);
	if (Health > 0 && Health < StartingHealth / 2 && BotMedKits > 0)
	{
		BotMedKits -= 1;
		Health = FMath::Min(StartingHealth, Health + 50);
		if (IsValid(DamageAudio)) UGameplayStatics::PlaySoundAtLocation(this, DamageAudio, GetActorLocation(), 0.25f);
	}
	if (!bBotDriving && IsValid(World) && FVector::Dist2D(GetActorLocation(), FVector(0.0f, 850.0f, GetActorLocation().Z)) > 1800.0f)
	{
		TArray<AActor*> Vehicles;
		UGameplayStatics::GetAllActorsWithTag(World, TEXT("Vehicle"), Vehicles);
		for (AActor* Vehicle : Vehicles)
		{
			if (IsValid(Vehicle) && FVector::Dist2D(GetActorLocation(), Vehicle->GetActorLocation()) < 140.0f)
			{
				BotVehicle = Vehicle;
				bBotDriving = true;
				AttachToActor(BotVehicle, FAttachmentTransformRules::KeepWorldTransform);
				break;
			}
		}
	}
	if (bBotDriving && IsValid(BotVehicle))
	{
		const FVector Target(0.0f, 850.0f, BotVehicle->GetActorLocation().Z);
		const FVector Direction = (Target - BotVehicle->GetActorLocation()).GetSafeNormal2D();
		BotVehicle->SetActorRotation(Direction.Rotation());
		BotVehicle->AddActorWorldOffset(Direction * 520.0f * DeltaTime, true);
	}
	if (IsValid(Player) && bHasLootedWeapon && ShootCooldown <= 0.0f && FVector::Dist(GetActorLocation(), Player->GetActorLocation()) < 1200.0f)
	{
		const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
		const FVector End = Player->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
		FCollisionQueryParams AimParams(SCENE_QUERY_STAT(BotShot), true, this);
		FHitResult AimHit;
		if (World && !World->LineTraceSingleByChannel(AimHit, Start, End, ECC_Visibility, AimParams))
		{
			Player->TookDamage(BotWeaponDamage, GetActorLocation());
			if (IsValid(EnemyShootAudio)) UGameplayStatics::PlaySoundAtLocation(this, EnemyShootAudio, GetActorLocation(), 0.35f, 1.0f, 0.0f, DistanceAttenuation);
			ShootCooldown = 1.4f;
		}
	}
	TArray<AActor*> NearbyLoot;
	UGameplayStatics::GetAllActorsWithTag(World, TEXT("Loot"), NearbyLoot);
	for (AActor* Loot : NearbyLoot)
	{
		// Let bots collect nearby physical loot reliably instead of walking past
		// a gun marker because of a small collision radius.
		if (IsValid(Loot) && FVector::Dist2D(GetActorLocation(), Loot->GetActorLocation()) < 500.0f)
		{
			if (Loot->ActorHasTag(TEXT("Loot_Gun")))
			{
				bHasLootedWeapon = true;
				BotAmmo = FMath::Min(BotAmmo + 60, 240);
				BotWeaponDamage = 12;
				UE_LOG(LogTemp, Display, TEXT("[BOT_LOOT] %s picked GUN, ammo=%d damage=%d"), *GetName(), BotAmmo, BotWeaponDamage);
			}
			else if (Loot->ActorHasTag(TEXT("Loot_Ammo"))) { BotAmmo = FMath::Min(BotAmmo + 60, 240); UE_LOG(LogTemp, Display, TEXT("[BOT_LOOT] %s picked AMMO, ammo=%d"), *GetName(), BotAmmo); }
			else if (Loot->ActorHasTag(TEXT("Loot_Med"))) { BotMedKits = FMath::Min(BotMedKits + 1, 5); UE_LOG(LogTemp, Display, TEXT("[BOT_LOOT] %s picked MEDKIT, count=%d"), *GetName(), BotMedKits); }
			else if (Loot->ActorHasTag(TEXT("Loot_Armor"))) { bBotArmor = true; bBotHelmet = true; UE_LOG(LogTemp, Display, TEXT("[BOT_LOOT] %s picked ARMOR and HELMET"), *GetName()); }
			else if (Loot->ActorHasTag(TEXT("Loot_Attachment"))) { BotAttachments = FMath::Min(BotAttachments + 1, 5); UE_LOG(LogTemp, Display, TEXT("[BOT_LOOT] %s picked ATTACHMENT, count=%d"), *GetName(), BotAttachments); }
			Loot->Destroy();
			break;
		}
	}
	if (GetCharacterMovement() && GetCharacterMovement()->IsMovingOnGround() && HorizontalSpeed > 100.0f && IsValid(FootstepAudio))
	{
		FootstepTimer -= DeltaTime;
		if (FootstepTimer <= 0.0f)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FootstepAudio, GetActorLocation(), 0.22f, FMath::FRandRange(0.90f, 1.02f), 0.0f, DistanceAttenuation);
			FootstepTimer = 0.38f;
		}
	}
	else
	{
		FootstepTimer = 0.0f;
	}
}

bool AEnemyCharacter::IsDead() const
{
	return Health <= 0;
}

void AEnemyCharacter::DamageEnemy(int BulletDamage)
{
	Health -= BulletDamage;

	if(IsValid(DamageAudio))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DamageAudio, GetActorLocation());
	}

	if(IsDead())
	{
		if(!IsValid(SpawnerManager))
		{
			SpawnerManager = Player->GetSpawnManager();
		}

		Player->KilledEnemy(PlayerScoreIncreaseOnKilled);
		SpawnerManager->UpdateEnemies();
		Destroy();
	}
}
