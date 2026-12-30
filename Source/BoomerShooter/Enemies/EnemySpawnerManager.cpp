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

#include "EnemySpawnerManager.h"

#include "../Character/BoomerShooterCharacter.h"

#include "Kismet/GameplayStatics.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DrawDebugHelpers.h"

AEnemySpawnerManager::AEnemySpawnerManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnemySpawnerManager::BeginPlay()
{
	Super::BeginPlay();
	World = GetWorld();

	if (World && (World->GetMapName().Contains(TEXT("DropZone_Battle")) || World->GetMapName().Contains(TEXT("BattleRoyale"))))
	{
		bBattleRoyaleMode = true;
		SafeZoneCenter = FVector(0.0f, 850.0f, 0.0f);
		SafeZoneRadius = 4600.0f;
		SafeZoneElapsed = 0.0f;
		SafeZoneDamageTimer = 0.0f;
		GoToDemoOnComplete = false;
		LevelToComplete = NAME_None;
		UGameplayStatics::GetAllActorsWithTag(World, TEXT("DropPlane"), DropPlaneActors);
		SpawnDropZonePopulation();
		CurrentWave = SpawnWaves.Num();
	}
	else
	{
		SpawnWave();
	}
}

void AEnemySpawnerManager::SpawnDropZonePopulation()
{
	if (!IsValid(World))
	{
		return;
	}

	TSubclassOf<AEnemyCharacter> BotClass = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Blueprints/Enemy/Enemies/BP_Chaser.BP_Chaser_C"));
	if (!BotClass)
	{
		// Keep the battle royale playable in cooked builds where the optional
		// Blueprint enemy is unavailable.
		BotClass = AEnemyCharacter::StaticClass();
		UE_LOG(LogTemp, Warning, TEXT("Using native EnemyCharacter fallback for DropZone bots"));
	}

	constexpr int32 BotCount = 20;
	CurrentWaveCharacters.Empty();
	for (int32 Index = 0; Index < BotCount; ++Index)
	{
		const float Angle = (2.0f * PI * static_cast<float>(Index)) / static_cast<float>(BotCount);
		const float Radius = FMath::FRandRange(1000.0f, 4200.0f);
		const FVector SpawnLocation(SafeZoneCenter.X + FMath::Cos(Angle) * Radius,
			SafeZoneCenter.Y + FMath::Sin(Angle) * Radius,
			320.0f + FMath::FRandRange(-20.0f, 20.0f));
		const FRotator SpawnRotation(0.0f, FMath::RadiansToDegrees(Angle), 0.0f);
		AActor* Spawned = UAIBlueprintHelperLibrary::SpawnAIFromClass(World, BotClass, nullptr, SpawnLocation, SpawnRotation, true, nullptr);
		if (!Spawned)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			Spawned = World->SpawnActor<AEnemyCharacter>(BotClass, SpawnLocation, SpawnRotation, SpawnParams);
			UE_LOG(LogTemp, Warning, TEXT("[BOT_SPAWN] AI helper failed, spawned native fallback at %s"), *SpawnLocation.ToCompactString());
		}
		if (AEnemyCharacter* Bot = Cast<AEnemyCharacter>(Spawned))
		{
			Bot->GetCharacterMovement()->GravityScale = 1.0f;
			Bot->GetCharacterMovement()->AirControl = 0.65f;
			CurrentWaveCharacters.Add(Bot);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("DropZone_Battle drop phase: %d bots released from the aircraft"), CurrentWaveCharacters.Num());
}

void AEnemySpawnerManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	MoveDropPlane(DeltaTime);
	TickSafeZone(DeltaTime);
	if (bBattleRoyaleMode && !bMatchComplete)
	{
		UpdateEnemies();
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(98, 0.2f, FColor::White,
				FString::Printf(TEXT("SURVIVORS  %d BOTS"), CurrentWaveCharacters.Num()));
		}
		// Give the population time to spawn and land. An empty list during this
		// window used to end the match before the first frame of gameplay.
		if (CurrentWaveCharacters.Num() == 0 && SafeZoneElapsed > 15.0f)
		{
			bMatchComplete = true;
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(99, 8.0f, FColor::Yellow, TEXT("MATCH COMPLETE - ALL BOTS ELIMINATED"));
			}
		}
	}

	if(CurrentWave < SpawnWaves.Num())
	{
		bool IsWaveComplete = true;

		for(int i = 0; i < CurrentWaveCharacters.Num(); i++)
		{
			if(IsValid(CurrentWaveCharacters[i]))
			{
				if(!CurrentWaveCharacters[i]->IsDead())
				{
					IsWaveComplete = false;
					break;
				}
			}
		}

		if(IsWaveComplete)
		{
			CurrentWave += 1;
			SpawnWave();
		}
	}
}

void AEnemySpawnerManager::TickSafeZone(float DeltaTime)
{
	if (!bBattleRoyaleMode || !IsValid(World))
	{
		return;
	}

	SafeZoneElapsed += DeltaTime;
	// Keep the first 30 seconds for landing and looting, then close the ring slowly.
	if (SafeZoneElapsed >= 20.0f && SafeZoneElapsed < 30.0f && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(96, 0.2f, FColor::Yellow,
			FString::Printf(TEXT("BLUE ZONE SHRINKS IN %.0f"), 30.0f - SafeZoneElapsed));
	}
	if (SafeZoneElapsed > 30.0f)
	{
		SafeZoneRadius = FMath::Max(900.0f, SafeZoneRadius - DeltaTime * 28.0f);
	}

	DrawDebugCircle(World, SafeZoneCenter + FVector(0.0f, 0.0f, 12.0f), SafeZoneRadius, 96, FColor(40, 170, 255), false, 0.1f, 0, 8.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	DrawDebugCylinder(World,
		SafeZoneCenter + FVector(0.0f, 0.0f, 500.0f),
		SafeZoneCenter - FVector(0.0f, 0.0f, 500.0f),
		SafeZoneRadius, 96, FColor(40, 140, 255), false, 0.1f, 0, 5.0f);
	if (GEngine && SafeZoneElapsed > 25.0f)
	{
		GEngine->AddOnScreenDebugMessage(97, 0.2f, FColor(80, 180, 255),
			FString::Printf(TEXT("BLUE ZONE  %.0f m"), SafeZoneRadius));
	}

	SafeZoneDamageTimer -= DeltaTime;
	if (SafeZoneDamageTimer > 0.0f)
	{
		return;
	}
	SafeZoneDamageTimer = 2.0f;

	TArray<AActor*> Characters;
	UGameplayStatics::GetAllActorsOfClass(World, ACharacter::StaticClass(), Characters);
	for (AActor* CharacterActor : Characters)
	{
		if (!IsValid(CharacterActor))
		{
			continue;
		}
		const FVector Location = CharacterActor->GetActorLocation();
		if (FVector::Dist2D(Location, SafeZoneCenter) <= SafeZoneRadius)
		{
			continue;
		}

		if (ABoomerShooterCharacter* PlayerCharacter = Cast<ABoomerShooterCharacter>(CharacterActor))
		{
			PlayerCharacter->TookDamage(8, SafeZoneCenter);
		}
		else if (AEnemyCharacter* BotCharacter = Cast<AEnemyCharacter>(CharacterActor))
		{
			BotCharacter->DamageEnemy(8);
		}
	}
}

void AEnemySpawnerManager::MoveDropPlane(float DeltaTime)
{
	if (World)
	{
		// The red ground line remains visible in the map camera as the aircraft route.
		DrawDebugLine(World, FVector(-6200.0f, 850.0f, 90.0f), FVector(6200.0f, 850.0f, 90.0f), FColor::Red, false, 0.2f, 0, 12.0f);
	}
	if (DropPlaneActors.Num() == 0)
	{
		return;
	}

	const float Speed = 520.0f;
	const FVector Delta(Speed * DeltaTime, 0.0f, 0.0f);
	for (AActor* PlanePart : DropPlaneActors)
	{
		if (IsValid(PlanePart))
		{
			PlanePart->AddActorWorldOffset(Delta, false);
		}
	}
	DropPlaneDistance += Speed * DeltaTime;
	if (DropPlaneDistance > 9000.0f)
	{
		for (AActor* PlanePart : DropPlaneActors)
		{
			if (IsValid(PlanePart))
			{
				PlanePart->AddActorWorldOffset(FVector(-10400.0f, 0.0f, 0.0f), false);
			}
		}
		DropPlaneDistance = -1400.0f;
	}
}

void AEnemySpawnerManager::SpawnWave()
{
	if(IsValid(World))
	{
		if(CurrentWave < SpawnWaves.Num())
		{
			CurrentWaveCharacters.Empty();
			TArray<FSpawnCharacterData> WaveCharacters = SpawnWaves[CurrentWave].SpawnCharacters;

			for(int i = 0; i < WaveCharacters.Num(); i++)
			{
				if(IsValid(WaveCharacters[i].SpawnPoint))
				{
					AActor* spawnActor = WaveCharacters[i].SpawnPoint;

					const FRotator SpawnRotation = spawnActor->GetActorRotation();
					const FVector SpawnLocation = spawnActor->GetActorLocation() + FVector(0, 0, 100);

					FActorSpawnParameters ActorSpawnParams;
					ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

					auto* SpawnedCharacter = UAIBlueprintHelperLibrary::SpawnAIFromClass(World, WaveCharacters[i].SpawnCharacter, nullptr, SpawnLocation, SpawnRotation, true, nullptr);
					auto* EnemyCharacter = Cast<AEnemyCharacter>(SpawnedCharacter);
					EnemyCharacter->LineMoverStartPoint = WaveCharacters[i].LineMoverStartPoint;
					EnemyCharacter->LineMoverEndPoint = WaveCharacters[i].LineMoverEndPoint;

					CurrentWaveCharacters.Add(EnemyCharacter);
				}
			}
		}
		else
		{
			// BattleRoyale has no Arena completion map. A match ends in-place and
			// the future match-state/UI layer can decide what happens next.
			if(GoToDemoOnComplete && !(World && (World->GetMapName().Contains(TEXT("BattleRoyale")) || World->GetMapName().Contains(TEXT("DropZone_Battle")))) && !LevelToComplete.IsNone())
			{
				UGameplayStatics::OpenLevel(World, LevelToComplete);
			}
		}
	}
}

void AEnemySpawnerManager::UpdateEnemies()
{
	for(int i = CurrentWaveCharacters.Num() - 1; i >= 0; i--)
	{
		if(!IsValid(CurrentWaveCharacters[i]) ||
			CurrentWaveCharacters[i]->IsDead())
		{
			CurrentWaveCharacters.RemoveAt(i);
		}
	}
}

TArray<AEnemyCharacter*> AEnemySpawnerManager::GetWaveCharacters()
{
	UpdateEnemies();

	if(CurrentWaveCharacters.Num() > 0)
	{
		return CurrentWaveCharacters;
	}
	
	return {};
}
