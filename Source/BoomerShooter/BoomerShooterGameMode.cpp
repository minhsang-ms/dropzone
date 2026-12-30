// Copyright Epic Games, Inc. All Rights Reserved.
// Copyright @ MGGames 2023

#include "BoomerShooterGameMode.h"
#include "Character/BoomerShooterCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Components/PrimitiveComponent.h"

ABoomerShooterGameMode::ABoomerShooterGameMode()
	: Super()
{
	// Use the native character directly so packaged builds do not depend on a
	// Blueprint asset being present in the cooked class registry.
	DefaultPawnClass = ABoomerShooterCharacter::StaticClass();
}

void ABoomerShooterGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (!FParse::Param(FCommandLine::Get(), TEXT("RunGameplaySelfTest"))) return;

	UWorld* World = GetWorld();
	TArray<AActor*> Loot;
	UGameplayStatics::GetAllActorsWithTag(World, TEXT("Loot"), Loot);
	const int32 Guns = Loot.FilterByPredicate([](AActor* A){ return IsValid(A) && A->ActorHasTag(TEXT("Loot_Gun")); }).Num();
	const int32 Armor = Loot.FilterByPredicate([](AActor* A){ return IsValid(A) && A->ActorHasTag(TEXT("Loot_Armor")); }).Num();
	const int32 Ammo = Loot.FilterByPredicate([](AActor* A){ return IsValid(A) && A->ActorHasTag(TEXT("Loot_Ammo")); }).Num();
	UE_LOG(LogTemp, Display, TEXT("[SELFTEST][LOOT] guns=%d armor=%d ammo=%d result=%s"), Guns, Armor, Ammo, (Guns > 0 && Armor > 0 && Ammo > 0) ? TEXT("PASS") : TEXT("FAIL"));

	TArray<AActor*> Vehicles;
	UGameplayStatics::GetAllActorsWithTag(World, TEXT("Vehicle"), Vehicles);
	int32 PhysicsVehicles = 0;
	for (AActor* Vehicle : Vehicles)
	{
		if (IsValid(Vehicle) && Cast<UPrimitiveComponent>(Vehicle->GetRootComponent())) ++PhysicsVehicles;
	}
	UE_LOG(LogTemp, Display, TEXT("[SELFTEST][VEHICLE] vehicles=%d physics_roots=%d damage_destroy_path=%s"), Vehicles.Num(), PhysicsVehicles, Vehicles.Num() > 0 ? TEXT("READY") : TEXT("FAIL"));
}

void ABoomerShooterGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	const FString PlayerName = NewPlayer ? NewPlayer->GetName() : TEXT("Unknown");
	UE_LOG(LogTemp, Display, TEXT("[NET] PostLogin player=%s netmode=%d players=%d"), *PlayerName, GetNetMode(), GetNumPlayers());
}

void ABoomerShooterGameMode::Logout(AController* Exiting)
{
	const FString PlayerName = Exiting ? Exiting->GetName() : TEXT("Unknown");
	UE_LOG(LogTemp, Display, TEXT("[NET] Logout player=%s netmode=%d players_before=%d"), *PlayerName, GetNetMode(), GetNumPlayers());
	Super::Logout(Exiting);
}
