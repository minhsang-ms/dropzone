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

#include "Weapon.h"

#include "../Character/BoomerShooterCharacter.h"
#include "../Enemies/EnemyCharacter.h"

#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundAttenuation.h"

static TMap<AActor*, float> GVehicleHealth;


void AWeapon::RepairVehicle(AActor* Vehicle)
{
	if (IsValid(Vehicle) && Vehicle->ActorHasTag(TEXT("Vehicle")))
	{
		GVehicleHealth.FindOrAdd(Vehicle, 100.0f) = 100.0f;
	}
}
AWeapon::AWeapon()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraRaycastOffset = FVector(100.0f, 0.0f, 10.0f);

	auto ParentChild = CreateDefaultSubobject<USceneComponent>(TEXT("Parent"));
	RootComponent = ParentChild;

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SkeletalMesh->SetupAttachment(ParentChild);
	SkeletalMesh->SetGenerateOverlapEvents(false);
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMesh->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;

	WeaponFireLocation = CreateDefaultSubobject<UChildActorComponent>(TEXT("FireLocation"));
	WeaponFireLocation->SetupAttachment(ParentChild);

	RollAmount = 5.0f;
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();
	DistanceAttenuation = NewObject<USoundAttenuation>(this);
	DistanceAttenuation->Attenuation.bAttenuate = true;
	DistanceAttenuation->Attenuation.bSpatialize = true;
	DistanceAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	DistanceAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	DistanceAttenuation->Attenuation.AttenuationShapeExtents = FVector(5000.0f);
	DistanceAttenuation->Attenuation.FalloffDistance = 5000.0f;
	World = GetWorld();

	// Use the detailed imported M416 for the DropZone showcase build.
	if (UseDropZoneM416 && IsValid(SkeletalMesh))
	{
		if (USkeletalMesh* DropZoneMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DropZone/Weapons/ImportedSkeletal/m416.m416")))
		{
			SkeletalMesh->SetSkeletalMesh(DropZoneMesh);
			SkeletalMesh->SetRelativeScale3D(FVector(1.0f));
		}
	}
}

void AWeapon::SetFirePressed(bool Pressed)
{
	FirePressed = Pressed;
}

void AWeapon::Reload()
{
	if (ReloadTimeRemaining > 0.0f || MagazineAmmo >= MagazineCapacity || ReserveAmmo <= 0)
	{
		return;
	}
	ReloadTimeRemaining = 1.25f;
	FirePressed = false;
}

void AWeapon::RefreshAttachmentStats()
{
	if (IsValid(Character) && Character->HasWeaponAttachment())
	{
		const int32 PreviousCapacity = MagazineCapacity;
		MagazineCapacity = 40;
		MagazineAmmo += MagazineCapacity - PreviousCapacity;
	}
}

bool AWeapon::IsShooting() const
{
	return CurrentShootTime > 0.0f;
}

bool AWeapon::IsFirePressed() const
{
	return FirePressed;
}

float AWeapon::GetCrosshairAngle() const
{
	return FMath::Lerp(-180.0f, 180.0f, ChangeWeaponTime / 0.3f);
}

float AWeapon::GetCrosshairScale() const
{
	return (1.0f + FMath::Sin(FMath::Clamp(CrosshairHitTime / 0.2f, 0.0f, 1.0f) * PI));
}

void AWeapon::Fire()
{
	if(!IsValid(Character) || !IsValid(Character->GetController()))
	{
		return;
	}
	if (ReloadTimeRemaining > 0.0f || MagazineAmmo <= 0)
	{
		return;
	}
	MagazineAmmo -= 1;

	//if(IsValid(ParticleComponent))
	//{
	//	ParticleComponent->ResetParticles();
	//	ParticleComponent->ForceReset();
	//	ParticleComponent->Activate();
	//}

	if(IsValid(ShootAudio))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ShootAudio, GetActorLocation(), 1.0f, 1.0f, 0.0f, DistanceAttenuation);
	}

	// Short camera kick gives automatic and semi-automatic weapons readable recoil.
	// The random yaw keeps repeated shots from landing on a perfectly identical ray.
	if (IsValid(PlayerController))
	{
		const float RecoilMultiplier = Character->HasWeaponAttachment() ? 0.72f : 1.0f;
		PlayerController->AddPitchInput(-FMath::FRandRange(0.45f, 0.85f) * RecoilMultiplier);
		PlayerController->AddYawInput(FMath::FRandRange(-0.18f, 0.18f) * RecoilMultiplier);
	}

	const FRotator SpawnRotation = PlayerController->PlayerCameraManager->GetCameraRotation();
	const FVector SpawnLocation = Character->GetActorLocation() + SpawnRotation.RotateVector(CameraRaycastOffset);

	auto PlayerCam = Character->GetFirstPersonCameraComponent();

	// Raycasting
	for(int i = 0; i < BulletsPerShot; i++)
	{
		float RayLength = 10000.0f;

		auto SpreadDist = (RayLength * SpreadDistance);
		auto RandomRight = FMath::RandRange(-SpreadDist, SpreadDist);
		auto RandomUp = FMath::RandRange(-SpreadDist, SpreadDist);

		FVector RayOrigin = PlayerCam->GetComponentLocation();
		FVector RayEnd = RayOrigin +
			(PlayerCam->GetForwardVector() * RayLength) +
			(PlayerCam->GetRightVector() * RandomRight) +
			(PlayerCam->GetUpVector() * RandomUp);

		if(IsValid(Projectile))
		{
			// Projectile shooting
			FActorSpawnParameters ActorSpawnParams;
			ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			auto ShootDirection = (RayEnd - RayOrigin);
			ShootDirection.Normalize();

			auto Rotation = UKismetMathLibrary::MakeRotFromXZ(ShootDirection, 
				FVector::CrossProduct(ShootDirection, PlayerCam->GetUpVector()));

			auto ProjectileSpawned = World->SpawnActor<AProjectile>(Projectile,
				RayOrigin + (PlayerCam->GetForwardVector() * 100.0f),
				Rotation, ActorSpawnParams);
			ProjectileSpawned->BulletDamage = BulletDamage;
		}
		else
		{
			// Line trace shooting
			FCollisionQueryParams TraceParams(FName(TEXT("")), false, this->GetOwner());
			TraceParams.AddIgnoredActor(Character);

			FCollisionObjectQueryParams CollisionObjectTypes;
			CollisionObjectTypes.AddObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
			CollisionObjectTypes.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);

			FHitResult Hit;
			World->LineTraceSingleByObjectType(
				OUT Hit,
				RayOrigin,
				RayEnd,
				CollisionObjectTypes,
				TraceParams
			);

			FActorSpawnParameters ActorSpawnParams;
			ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			float TraceDistance = RayLength;
			FVector TraceEnd = RayEnd;

			AActor* ActorHit = Hit.GetActor();
			if(IsValid(ActorHit))
			{
				bool HitEnemy = false;
				FVector HitNormal = Hit.ImpactNormal;

				// If we've hit a enemy then damage it
				if(ActorHit->IsA(AEnemyCharacter::StaticClass()))
				{
					auto EnemyCharacter = Cast<AEnemyCharacter>(ActorHit);
					EnemyCharacter->DamageEnemy(BulletDamage);

					CrosshairHitTime = 0.2f;

					HitEnemy = true;
					HitNormal = RayOrigin - RayEnd;
					HitNormal.Normalize();
				}
				else if (ActorHit->ActorHasTag(TEXT("Vehicle")))
				{
					// Apply a physical impact when the vehicle has a physics-enabled root.
					if (UPrimitiveComponent* VehicleBody = Cast<UPrimitiveComponent>(ActorHit->GetRootComponent()))
					{
						VehicleBody->AddImpulseAtLocation((RayEnd - RayOrigin).GetSafeNormal() * 35000.0f, Hit.ImpactPoint);
					}
					float& HealthValue = GVehicleHealth.FindOrAdd(ActorHit, 100.0f);
					HealthValue -= static_cast<float>(BulletDamage);
					UE_LOG(LogTemp, Display, TEXT("[VEHICLE_DAMAGE] %s health=%.0f hit=%d"), *ActorHit->GetName(), FMath::Max(0.0f, HealthValue), BulletDamage);
					if (GEngine)
					{
						GEngine->AddOnScreenDebugMessage(81, 1.0f, FColor::Orange,
							FString::Printf(TEXT("VEHICLE DAMAGE  %.0f%%"), FMath::Max(0.0f, HealthValue)));
					}
					if (HealthValue <= 0.0f)
					{
						ActorHit->Tags.AddUnique(TEXT("Vehicle_Destroyed"));
						UE_LOG(LogTemp, Warning, TEXT("[VEHICLE_DESTROYED] %s destroyed by weapon fire"), *ActorHit->GetName());
						if (UPrimitiveComponent* VehicleBody = Cast<UPrimitiveComponent>(ActorHit->GetRootComponent()))
						{
							VehicleBody->SetSimulatePhysics(true);
							VehicleBody->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
						}
						GVehicleHealth.Remove(ActorHit);
						ActorHit->SetLifeSpan(8.0f);
					}
				}

				TraceDistance = FVector::Distance(WeaponFireLocation->GetComponentLocation(), Hit.ImpactPoint);
				TraceEnd = Hit.ImpactPoint;

				// Spawn VFX (Blood or Ground)
				auto SpawnActor = HitEnemy ? EnemyHit : GroundHit;
				if(IsValid(SpawnActor))
				{
					auto UpDirection = FVector(0, 0, 1);
					if(UKismetMathLibrary::Dot_VectorVector(UpDirection, HitNormal) > 0.9f)
					{
						UpDirection = FVector(0, 1, 0);
					}

					auto Rotation = UKismetMathLibrary::MakeRotFromXZ(HitNormal, FVector::CrossProduct(HitNormal, UpDirection));
					auto SpawnedActor = World->SpawnActor<AActor>(SpawnActor, Hit.ImpactPoint, Rotation, ActorSpawnParams);
				}

				if(!HitEnemy)
				{
					if(IsValid(HitSurfaceAudio))
					{
						UGameplayStatics::PlaySoundAtLocation(this, HitSurfaceAudio, TraceEnd, 1.0f, 1.0f, 0.0f, DistanceAttenuation);
					}
				}
			}

			// Spawn bullet line VFX
			if(BulletTrace->IsValid())
			{
				auto ShootDirection = TraceEnd - WeaponFireLocation->GetComponentLocation();

				auto UpDirection = FVector(0, 0, 1);
				if(UKismetMathLibrary::Dot_VectorVector(UpDirection, ShootDirection) > 0.9f)
				{
					UpDirection = FVector(0, 1, 0);
				}

				auto Rotation = UKismetMathLibrary::MakeRotFromXZ(ShootDirection, FVector::CrossProduct(ShootDirection, UpDirection));
				UNiagaraComponent* effect =
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(
						World, BulletTrace, WeaponFireLocation->GetComponentLocation(), Rotation);

				effect->SetNiagaraVariableVec4(FString("BeamEnd"), FVector(TraceDistance, 0, 0));
			}
		}
	}
}

void AWeapon::SpawnWeapon(ABoomerShooterCharacter* TargetCharacter)
{
	Character = TargetCharacter; 

	ChangeWeaponTime = 0.3f;

	if(!IsValid(TargetCharacter))
	{
		return;
	}

	PlayerController = Cast<APlayerController>(Character->GetController());

	// Attach to player
	FAttachmentTransformRules AttachmentRules(EAttachmentRule::SnapToTarget, true);
	AttachToComponent(
		Cast<USceneComponent>(TargetCharacter->GetFirstPersonCameraComponent()), 
		AttachmentRules, FName(TEXT("GripPoint")));

	SetActorRelativeLocation(FVector(1.0f, 10.3f, -14.3f));
	SetActorRelativeRotation(FRotator(0.0f, 0.0f, -100.0f));
	SetActorRelativeScale3D(FVector(0.9f, 0.9f, 0.9f));

	auto Parent = Character->GetFirstPersonCameraComponent();
	auto RelativeLocation = UKismetMathLibrary::InverseTransformLocation(Parent->GetComponentTransform(), GetActorLocation());
	TargetRelativeLocation = RelativeLocation;
}

void AWeapon::Tick(float DeltaTime)
{
	if (ReloadTimeRemaining > 0.0f)
	{
		ReloadTimeRemaining = FMath::Max(0.0f, ReloadTimeRemaining - DeltaTime);
		if (ReloadTimeRemaining <= 0.0f)
		{
			const int32 Needed = MagazineCapacity - MagazineAmmo;
			const int32 Loaded = FMath::Min(Needed, ReserveAmmo);
			MagazineAmmo += Loaded;
			ReserveAmmo -= Loaded;
		}
	}
	auto Velocity = FVector(-Character->GetVelocity().X, -Character->GetVelocity().Y, Character->GetVelocity().Z);

	auto Transform = Character->GetFirstPersonCameraComponent()->GetComponentTransform();
	auto RelativeLocation = UKismetMathLibrary::InverseTransformLocation(Transform, GetActorLocation());
	auto RelativeVelocity = UKismetMathLibrary::InverseTransformDirection(Transform, Velocity);

	CurrentSpringVelocity -= RelativeVelocity;

	// Character sway
	// Hooke law spring
	auto SpringTightness = 10.0f;
	auto SpringDamping = 0.2f;
	CurrentSpringVelocity = -(SpringTightness * (RelativeLocation - TargetRelativeLocation)) - (SpringDamping * CurrentSpringVelocity);
	auto NewRelativeLocation = RelativeLocation + (CurrentSpringVelocity * DeltaTime);

	// Clamp so it only moves slightly
	NewRelativeLocation.X = FMath::Clamp(NewRelativeLocation.X, TargetRelativeLocation.X - 1.0f, TargetRelativeLocation.X + 1.0f);
	NewRelativeLocation.Y = FMath::Clamp(NewRelativeLocation.Y, TargetRelativeLocation.Y - 1.0f, TargetRelativeLocation.Y + 1.0f);
	NewRelativeLocation.Z = FMath::Clamp(NewRelativeLocation.Z, TargetRelativeLocation.Z - 1.0f, TargetRelativeLocation.Z + 1.0f);

	auto RollAngle = -FMath::Clamp(RelativeVelocity.Y / Character->GetMoveComponent()->MaxWalkSpeed, -1.0f, 1.0f) * RollAmount;
	SetActorRelativeLocation(NewRelativeLocation);
	SetActorRelativeRotation(FRotator(RollAngle, -90.0f, 0.0f));

	// Shooting
	CurrentShootTime = FMath::Clamp(CurrentShootTime + DeltaTime, 0.0f, ShootTime);
	if(FirePressed)
	{
		if(CurrentShootTime >= ShootTime)
		{
			CurrentShootTime = 0.0f;
			Fire();
		}

		// Minigun rotation
		if (IsValid(SkeletalMesh) && SpinWeapon)
		{
			CurrentRoll = (CurrentRoll + DeltaTime * 700);
			if(CurrentRoll > 360.0f)
			{
				CurrentRoll = 360.0f - CurrentRoll;
			}

			SkeletalMesh->SetRelativeRotation(FRotator(-CurrentRoll, 0.0f, -180.0f));
		}
	}

	ChangeWeaponTime = FMath::Clamp(ChangeWeaponTime - DeltaTime, 0.0f, 0.3f);
	CrosshairHitTime = FMath::Clamp(CrosshairHitTime - DeltaTime, 0.0f, 0.2f);
}



