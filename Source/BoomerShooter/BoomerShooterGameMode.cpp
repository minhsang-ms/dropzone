// Copyright Epic Games, Inc. All Rights Reserved.
// Copyright @ MGGames 2023

#include "BoomerShooterGameMode.h"
#include "Character/BoomerShooterCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Controller.h"

ABoomerShooterGameMode::ABoomerShooterGameMode()
	: Super()
{
	// Use the native character directly so packaged builds do not depend on a
	// Blueprint asset being present in the cooked class registry.
	DefaultPawnClass = ABoomerShooterCharacter::StaticClass();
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
