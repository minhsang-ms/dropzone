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

#include "BoomerShooterCharacter.h"
#include "../BoomerShooterGameInstance.h"
#include "../Weapon/Weapon.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Net/UnrealNetwork.h"
#include "Engine/GameViewportClient.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/EngineTypes.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"

ABoomerShooterCharacter::ABoomerShooterCharacter()
{
	bReplicates = true;
	SetReplicateMovement(true);
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	ThirdPersonSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ThirdPersonSpringArm"));
	ThirdPersonSpringArm->SetupAttachment(GetCapsuleComponent());
	ThirdPersonSpringArm->TargetArmLength = 420.0f;
	ThirdPersonSpringArm->SocketOffset = FVector(0.0f, 0.0f, 35.0f);
	ThirdPersonSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	ThirdPersonSpringArm->bUsePawnControlRotation = false;
	ThirdPersonSpringArm->SetRelativeRotation(FRotator(-10.0f, 0.0f, 0.0f));
	ThirdPersonSpringArm->bDoCollisionTest = true;

	ThirdPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCamera"));
	ThirdPersonCameraComponent->SetupAttachment(ThirdPersonSpringArm, USpringArmComponent::SocketName);
	ThirdPersonCameraComponent->bUsePawnControlRotation = false;
	ThirdPersonCameraComponent->SetActive(false);

	TPPBodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TPPBodyMesh"));
	TPPBodyMesh->SetupAttachment(GetCapsuleComponent());
	TPPBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TPPBodyMesh->SetCastShadow(true);
	TPPBodyMesh->SetVisibility(false, true);

	VaultIKMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("VaultIKMesh"));
	VaultIKMesh->SetupAttachment(GetCapsuleComponent());
	VaultIKMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VaultIKMesh->SetVisibility(false, true);

	ParachuteCanopy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ParachuteCanopy"));
	ParachuteCanopy->SetupAttachment(GetCapsuleComponent());
	ParachuteCanopy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ParachuteCanopy->SetVisibility(false, true);
	ParachuteCanopy->SetRelativeLocation(FVector(0.0f, 0.0f, 240.0f));
	ParachuteCanopy->SetRelativeScale3D(FVector(3.0f, 3.0f, 0.28f));

	CameraRollAmount = 1.0f;
	CameraBobSpeed = 0.01f;
	CameraBobHeight = 20.0f;
	CameraBobFallOff = 10.0f;

	for(int i = 0; i < 4; i++)
	{
		DamageDirectionUI[i] = 0;
	}
}

void ABoomerShooterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABoomerShooterCharacter, Health);
	DOREPLIFETIME(ABoomerShooterCharacter, bInDropPhase);
	DOREPLIFETIME(ABoomerShooterCharacter, bInVehicle);
}

void ABoomerShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	World = GetWorld();
	DistanceAttenuation = NewObject<USoundAttenuation>(this);
	DistanceAttenuation->Attenuation.bAttenuate = true;
	DistanceAttenuation->Attenuation.bSpatialize = true;
	DistanceAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	DistanceAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	DistanceAttenuation->Attenuation.AttenuationShapeExtents = FVector(2200.0f);
	DistanceAttenuation->Attenuation.FalloffDistance = 2200.0f;
	if (World && (World->GetMapName().Contains(TEXT("DropZone_Battle")) || World->GetMapName().Contains(TEXT("BattleRoyale"))))
	{
		LevelToLoadOnDeath = NAME_None;
		// Begin the match on the transport aircraft. Space or F releases the player.
		bInDropPhase = true;
		bOnDropPlane = true;
		bParachuteOpen = false;
		DropPhaseElapsed = 0.0f;
	}
	if (World && bInDropPhase && World->GetMapName().Contains(TEXT("BattleRoyale")))
	{
		// The preview starts on the main island instead of at the aircraft's
		// high-altitude PlayerStart, so the map and character are visible at launch.
		SetActorLocation(FVector(-5200.0f, 850.0f, 3150.0f));
		if (Controller)
		{
			Controller->SetControlRotation(FRotator(0.0f, 0.0f, 0.0f));
		}
	}

	CanDash = true;
	MovementVector = FVector2D(0, 0);
	Health = MaxHealth;
	if (!IsValid(FootstepAudio))
	{
		FootstepAudio = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/JumpLand.JumpLand"));
	}

	if(APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if(UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	CurrentWeapon = nullptr;
	// Keep a hidden weapon object alive for the existing HUD, then reveal it only
	// when the player collects a physical loot marker after landing.
	if (bInDropPhase)
	{
		UpdateWeapon(0);
		if (IsValid(CurrentWeapon))
		{
			CurrentWeapon->SetActorHiddenInGame(true);
			CurrentWeapon->SetActorTickEnabled(false);
			bLootWeaponHidden = true;
		}
	}
	else
	{
		UpdateWeapon(1);
	}

	auto MovementComponent = FindComponentByClass(UCharacterMovementComponent::StaticClass());
	if(IsValid(MovementComponent))
	{
		CharacterMovement = Cast<UCharacterMovementComponent>(MovementComponent);
		if (World && (World->GetMapName().Contains(TEXT("DropZone_Battle")) || World->GetMapName().Contains(TEXT("BattleRoyale"))))
		{
			CharacterMovement->GravityScale = 1.0f;
			CharacterMovement->AirControl = 0.65f;
			CharacterMovement->MaxWalkSpeed = 420.0f;
			CharacterMovement->SetMovementMode(bOnDropPlane ? MOVE_None : (bInDropPhase ? MOVE_Falling : MOVE_Walking));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("No Character Movement Component Found on Player"));
	}

	CameraRelativeLocation = FirstPersonCameraComponent->GetRelativeLocation();
	if (USkeletalMesh* PlaceholderCharacterMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Run_jog_forwards/SkeletalMeshes/SuperHero_Male.SuperHero_Male")))
	{
		GetMesh()->SetSkeletalMesh(PlaceholderCharacterMesh);
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		GetMesh()->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
		GetMesh()->SetRelativeScale3D(FVector(0.5f));
		if (IsValid(TPPBodyMesh))
		{
			TPPBodyMesh->SetSkeletalMesh(PlaceholderCharacterMesh);
			TPPBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
			TPPBodyMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
			TPPBodyMesh->SetRelativeScale3D(FVector(0.5f));
			VaultIKMesh->SetSkeletalMesh(PlaceholderCharacterMesh);
			VaultIKMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
			VaultIKMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
			VaultIKMesh->SetRelativeScale3D(FVector(0.5f));
		}
	}
	if (IsValid(ParachuteCanopy))
	{
		if (UStaticMesh* CanopyMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			ParachuteCanopy->SetStaticMesh(CanopyMesh);
		}
	}
	SetThirdPerson(false);

	// Point the player toward the island during the drop so the terrain and route are visible.
	if (bInDropPhase && Controller)
	{
		FRotator DropView = Controller->GetControlRotation();
		DropView.Pitch = -45.0f;
		Controller->SetControlRotation(DropView);
	}
}

void ABoomerShooterCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Slow on performance but using for demonstration
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemySpawnerManager::StaticClass(), FoundActors);
	if(FoundActors.Num() == 1)
	{
		SpawnerManager = Cast<AEnemySpawnerManager>(FoundActors[0]);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Can't find enemy spawn manager"));
	}
}

void ABoomerShooterCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	if(UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ABoomerShooterCharacter::JumpInput);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::Move);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::Look);

		//Dash
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::Dash);

		//Change Weapon
		EnhancedInputComponent->BindAction(ChangeWeaponSlot0, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::ChangeWeapon1);
		EnhancedInputComponent->BindAction(ChangeWeaponSlot1, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::ChangeWeapon2);
		EnhancedInputComponent->BindAction(ChangeWeaponSlot2, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::ChangeWeapon3);
		EnhancedInputComponent->BindAction(ChangeWeaponSlot3, ETriggerEvent::Triggered, this, &ABoomerShooterCharacter::ChangeWeapon4);

		//Shoot
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Started, this, &ABoomerShooterCharacter::FireInputStart);
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Canceled, this, &ABoomerShooterCharacter::FireInputCancelled);
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Completed, this, &ABoomerShooterCharacter::FireInputCancelled);

		// PUBG-style camera and parachute controls remain available without requiring
		// a new asset-only input mapping. V toggles TPP/FPP and Space opens the chute.
		PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &ABoomerShooterCharacter::TogglePerspective);
		PlayerInputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ABoomerShooterCharacter::HostMatch);
		PlayerInputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ABoomerShooterCharacter::JoinLocalMatch);
		PlayerInputComponent->BindKey(EKeys::F3, IE_Pressed, this, &ABoomerShooterCharacter::ToggleLobbyReady);
		PlayerInputComponent->BindKey(EKeys::F4, IE_Pressed, this, &ABoomerShooterCharacter::StartLobbyMatch);
		PlayerInputComponent->BindKey(EKeys::F5, IE_Pressed, this, &ABoomerShooterCharacter::KickLobbyPlayer);
		PlayerInputComponent->BindKey(EKeys::F6, IE_Pressed, this, &ABoomerShooterCharacter::InviteLobbyFriends);
		PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ABoomerShooterCharacter::JumpInputLegacy);
		PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ABoomerShooterCharacter::HandleFKey);
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ABoomerShooterCharacter::TryPickupLoot);
		PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &ABoomerShooterCharacter::WeaponSlot1Legacy);
		PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ABoomerShooterCharacter::WeaponSlot2Legacy);
		PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ABoomerShooterCharacter::WeaponSlot3Legacy);
		PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ABoomerShooterCharacter::WeaponSlot4Legacy);
		PlayerInputComponent->BindKey(EKeys::M, IE_Pressed, this, &ABoomerShooterCharacter::ToggleMap);
		PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ABoomerShooterCharacter::SprintStart);
		PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ABoomerShooterCharacter::SprintStop);
		PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ABoomerShooterCharacter::ReloadWeapon);
		PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ABoomerShooterCharacter::UseMedKit);
		PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ABoomerShooterCharacter::ToggleInventory);
		PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ABoomerShooterCharacter::ToggleCrouch);
		PlayerInputComponent->BindKey(EKeys::Z, IE_Pressed, this, &ABoomerShooterCharacter::ToggleProne);
	}
}

void ABoomerShooterCharacter::JumpInputLegacy()
{
	JumpInput(FInputActionValue());
}

void ABoomerShooterCharacter::WeaponSlot1Legacy() { UpdateWeapon(0); }
void ABoomerShooterCharacter::WeaponSlot2Legacy() { UpdateWeapon(1); }
void ABoomerShooterCharacter::WeaponSlot3Legacy() { UpdateWeapon(2); }
void ABoomerShooterCharacter::WeaponSlot4Legacy() { UpdateWeapon(3); }

void ABoomerShooterCharacter::HostMatch()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance()))
	{
		GI->HostLobby();
		if (GEngine) GEngine->AddOnScreenDebugMessage(75, 3.0f, FColor::Green, TEXT("ĐANG TẠO LOBBY LAN"));
	}
}

void ABoomerShooterCharacter::JoinLocalMatch()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance()))
	{
		GI->FindAndJoinLobby();
		if (GEngine) GEngine->AddOnScreenDebugMessage(75, 3.0f, FColor::Yellow, TEXT("ĐANG TÌM LOBBY LAN"));
	}
}

void ABoomerShooterCharacter::ToggleLobbyReady()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance()))
	{
		GI->ToggleReady();
	}
}

void ABoomerShooterCharacter::StartLobbyMatch()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance()))
	{
		GI->StartLobbyMatch();
	}
}

void ABoomerShooterCharacter::KickLobbyPlayer()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance())) GI->KickLastPlayer();
}

void ABoomerShooterCharacter::InviteLobbyFriends()
{
	if (UBoomerShooterGameInstance* GI = Cast<UBoomerShooterGameInstance>(GetGameInstance())) GI->InviteSteamFriends();
}

void ABoomerShooterCharacter::Move(const FInputActionValue& Value)
{
	MovementVector = Value.Get<FVector2D>();

	if(IsValid(Controller))
	{
		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void ABoomerShooterCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if(IsValid(Controller))
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void ABoomerShooterCharacter::JumpInput(const FInputActionValue& Value)
{
	if (bInDropPhase)
	{
		if (bOnDropPlane && CharacterMovement)
		{
			bOnDropPlane = false;
			CharacterMovement->SetMovementMode(MOVE_Falling);
			CharacterMovement->GravityScale = 1.0f;
			CharacterMovement->Velocity = FVector(0.0f, 0.0f, -150.0f);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(74, 3.0f, FColor::Yellow, TEXT("Đã nhảy khỏi máy bay - F để bung dù"));
			}
			return;
		}
		ToggleParachute();
		return;
	}

	TryVaultOrJump();
}

void ABoomerShooterCharacter::TryVaultOrJump()
{
	if (!CharacterMovement || !CharacterMovement->IsMovingOnGround())
	{
		return;
	}

	const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	const FVector End = Start + GetActorForwardVector() * 125.0f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(VaultCheck), true, this);
	FHitResult Hit;
	const bool bObstacleAhead = World && World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	if (bObstacleAhead)
	{
		// A short forward launch lets the player clear window sills and low walls.
		bVaulting = true;
		CurrentVaultHeight = FMath::Clamp(Hit.ImpactPoint.Z - GetActorLocation().Z, 0.0f, 100.0f);
		VaultObstaclePoint = Hit.ImpactPoint;
		VaultTimeRemaining = 0.8f;
		if (IsValid(JumpAudio)) UGameplayStatics::PlaySoundAtLocation(this, JumpAudio, GetActorLocation(), 0.7f);
		LaunchCharacter(GetActorForwardVector() * 260.0f + FVector(0.0f, 0.0f, 300.0f), false, false);
	}
	else if (CanJump())
	{
		if (IsValid(JumpAudio))
		{
			UGameplayStatics::PlaySoundAtLocation(this, JumpAudio, GetActorLocation());
		}
		Jump();
	}
}

void ABoomerShooterCharacter::Dash(const FInputActionValue& Value)
{
	if(CanDash)
	{
		auto CharacterBase = Cast<ACharacter>(this);

		auto LaunchDir = this->GetActorForwardVector();
		if(MovementVector.Length() > 0.1f)
		{
			LaunchDir = (this->GetActorForwardVector() * MovementVector.Y) +
				(this->GetActorRightVector() * MovementVector.X);
		}

		CharacterBase->LaunchCharacter(LaunchDir * DashVelocity, false, false);
		CanDash = false;

		if(IsValid(DashAudio))
		{
			UGameplayStatics::PlaySoundAtLocation(this, DashAudio, GetActorLocation());
		}
	}
}

void ABoomerShooterCharacter::Interaction(const FInputActionValue& Value)
{
	TryPickupLoot();
	if(OnPlayerInteractionPress.IsBound())
	{
		OnPlayerInteractionPress.Broadcast();
	}
}

void ABoomerShooterCharacter::TogglePerspective()
{
	SetThirdPerson(!bThirdPerson);
}

void ABoomerShooterCharacter::SetThirdPerson(bool bEnable)
{
	bThirdPerson = bEnable;
	if (IsValid(FirstPersonCameraComponent))
	{
		FirstPersonCameraComponent->SetActive(!bThirdPerson);
	}
	if (IsValid(ThirdPersonCameraComponent))
	{
		ThirdPersonCameraComponent->SetActive(bThirdPerson);
	}
	if (IsValid(ThirdPersonSpringArm))
	{
		// Keep the TPP camera at a stable distance when the player is near roofs
		// and railings. The collision test was forcing the camera into the mesh.
		ThirdPersonSpringArm->bDoCollisionTest = !bThirdPerson;
		ThirdPersonSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
		ThirdPersonSpringArm->TargetArmLength = 360.0f;
		ThirdPersonSpringArm->SocketOffset = FVector(0.0f, 0.0f, 35.0f);
		ThirdPersonSpringArm->SetRelativeRotation(FRotator(-10.0f, 0.0f, 0.0f));
	}
	if (IsValid(ThirdPersonCameraComponent))
	{
		ThirdPersonCameraComponent->SetRelativeLocation(FVector::ZeroVector);
		ThirdPersonCameraComponent->SetRelativeRotation(FRotator::ZeroRotator);
	}
	// Keep the full character visible in TPP while hiding it from its own FPP view.
	GetMesh()->SetOwnerNoSee(!bThirdPerson);
	GetMesh()->SetOnlyOwnerSee(false);
	GetMesh()->SetHiddenInGame(false);
	GetMesh()->SetVisibility(true, true);
	if (IsValid(TPPBodyMesh))
	{
		TPPBodyMesh->SetHiddenInGame(!bThirdPerson);
		TPPBodyMesh->SetVisibility(bThirdPerson, true);
	}
	// The weapon actor is authored for the first-person view. Hide it in TPP
	// so it cannot appear as oversized rods in front of the character body.
	if (IsValid(CurrentWeapon))
	{
		const bool bHideWeaponForTPP = bThirdPerson || bLootWeaponHidden;
		CurrentWeapon->SetActorHiddenInGame(bHideWeaponForTPP);
		CurrentWeapon->SetActorTickEnabled(!bHideWeaponForTPP);
	}
}

void ABoomerShooterCharacter::ToggleParachute()
{
	if (!bInDropPhase || bParachuteOpen || !CharacterMovement)
	{
		return;
	}

	bParachuteOpen = true;
	if (IsValid(JumpAudio))
	{
		UGameplayStatics::PlaySoundAtLocation(this, JumpAudio, GetActorLocation(), 0.8f);
	}
	if (IsValid(ParachuteCanopy))
	{
		ParachuteCanopy->SetHiddenInGame(false);
		ParachuteCanopy->SetVisibility(true, true);
	}
	CharacterMovement->GravityScale = 0.16f;
	CharacterMovement->AirControl = 0.95f;
	UE_LOG(LogTemp, Display, TEXT("Parachute deployed at %s"), *GetActorLocation().ToCompactString());
}

void ABoomerShooterCharacter::HandleFKey()
{
	if (bInDropPhase)
	{
		JumpInput(FInputActionValue());
	}
	else
	{
		TryEnterExitVehicle();
		TryPickupLoot();
	}
}

void ABoomerShooterCharacter::TryEnterExitVehicle()
{
	if (!World || !FirstPersonCameraComponent)
	{
		return;
	}
	if (bInVehicle)
	{
		bInVehicle = false;
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetThirdPerson(false);
		if (CharacterMovement)
		{
			CharacterMovement->SetMovementMode(MOVE_Walking);
			CharacterMovement->MaxWalkSpeed = 420.0f;
		}
		CurrentVehicle = nullptr;
		VehicleSpeed = 0.0f;
		VehicleFuel = 100.0f;
		GEngine->AddOnScreenDebugMessage(46, 2.0f, FColor::White, TEXT("Exited vehicle"));
		return;
	}
	const FVector Start = FirstPersonCameraComponent->GetComponentLocation();
	const FVector End = Start + FirstPersonCameraComponent->GetForwardVector() * 300.0f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(VehicleCheck), true, this);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Vehicle")))
	{
		CurrentVehicle = Hit.GetActor();
		bInVehicle = true;
		AttachToActor(CurrentVehicle, FAttachmentTransformRules::KeepWorldTransform);
		SetThirdPerson(true);
		if (CharacterMovement)
		{
			CharacterMovement->StopMovementImmediately();
			CharacterMovement->SetMovementMode(MOVE_None);
		}
		GEngine->AddOnScreenDebugMessage(46, 2.0f, FColor::Cyan, TEXT("Entered vehicle - F to exit"));
		if (IsValid(DashAudio))
		{
			UGameplayStatics::PlaySoundAtLocation(this, DashAudio, GetActorLocation(), 0.7f);
		}
	}
}

void ABoomerShooterCharacter::ToggleCrouch()
{
	if (bProne)
	{
		bProne = false;
		UnCrouch();
		if (CharacterMovement) CharacterMovement->MaxWalkSpeed = 420.0f;
		return;
	}
	if (bIsCrouched)
	{
		UnCrouch();
		if (CharacterMovement) CharacterMovement->MaxWalkSpeed = 420.0f;
	}
	else
	{
		Crouch();
		if (CharacterMovement) CharacterMovement->MaxWalkSpeed = 220.0f;
	}
}

void ABoomerShooterCharacter::ToggleProne()
{
	bProne = !bProne;
	if (bProne)
	{
		Crouch();
		if (CharacterMovement) CharacterMovement->MaxWalkSpeed = 90.0f;
		GEngine->AddOnScreenDebugMessage(47, 1.5f, FColor::White, TEXT("PRONE"));
	}
	else
	{
		UnCrouch();
		if (CharacterMovement) CharacterMovement->MaxWalkSpeed = 420.0f;
	}
}

void ABoomerShooterCharacter::UpdateCharacterAnimation()
{
	if (!GetMesh() || !CharacterMovement)
	{
		return;
	}
	FString DesiredPath = TEXT("/Game/Characters/KinemIQ/KinemIQ_Mannequin_Anim.KinemIQ_Mannequin_Anim");
	bool bLoop = true;
	if (Health <= 0)
	{
		DesiredPath = TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Death_fall_backwards/SkeletalMeshes/Death_fall_backwardsArmature_001_Death_fall_backwards_BaseLayer.Death_fall_backwardsArmature_001_Death_fall_backwards_BaseLayer");
		bLoop = false;
	}
	else if (bReloading)
	{
		DesiredPath = CurrentWeaponId == 1 ? TEXT("/Game/Characters/KinemIQ/CustomAnimations/Reload/Shotgun/Reload_Shotgun_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer.Reload_Shotgun_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer") : (CurrentWeaponId == 2 ? TEXT("/Game/Characters/KinemIQ/CustomAnimations/Reload/Sniper/Reload_Sniper_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer.Reload_Sniper_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer") : TEXT("/Game/Characters/KinemIQ/CustomAnimations/Reload/Rifle/Reload_Rifle_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer.Reload_Rifle_CustomArmature_Armature_KinemIQ_Mannequin_BaseLayer"));
		bLoop = false;
	}
	else if (bVaulting)
	{
		DesiredPath = CurrentVaultHeight > 70.0f ? TEXT("/Game/Characters/KinemIQ/CustomAnimations/Vault/Vault_High_CustomHeroArmature_Armature_KinemIQ_Mannequin_BaseLayer.Vault_High_CustomHeroArmature_Armature_KinemIQ_Mannequin_BaseLayer") : TEXT("/Game/Characters/KinemIQ/CustomAnimations/Vault/Vault_Low_CustomHeroArmature_Armature_KinemIQ_Mannequin_BaseLayer.Vault_Low_CustomHeroArmature_Armature_KinemIQ_Mannequin_BaseLayer");
		bLoop = false;
	}
	else if (!CharacterMovement->IsMovingOnGround())
	{
		DesiredPath = TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Jump_in_the_air/SkeletalMeshes/Jump_in_the_airArmature_001_Jump_in_the_air_BaseLayer.Jump_in_the_airArmature_001_Jump_in_the_air_BaseLayer");
		bLoop = true;
	}
	else if (bProne || bIsCrouched)
	{
		DesiredPath = TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Walk_crouched_forwards/SkeletalMeshes/Walk_crouched_forwardsArmature_001_Walk_crouched_forwards_BaseLayer.Walk_crouched_forwardsArmature_001_Walk_crouched_forwards_BaseLayer");
	}
	else if (GetVelocity().Size2D() > 650.0f)
	{
		DesiredPath = TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Run_sprint/SkeletalMeshes/Run_sprintArmature_001_Run_sprint_BaseLayer.Run_sprintArmature_001_Run_sprint_BaseLayer");
	}
	else if (GetVelocity().Size2D() > 80.0f)
	{
		DesiredPath = TEXT("/Game/Characters/KinemIQ/AnimationsGLB/Run_jog_forwards/SkeletalMeshes/Run_jog_forwardsArmature_001_Run_jog_forwards_BaseLayer.Run_jog_forwardsArmature_001_Run_jog_forwards_BaseLayer");
	}
	if (DesiredPath == CurrentAnimationPath)
	{
		return;
	}
	if (UAnimationAsset* Animation = LoadObject<UAnimationAsset>(nullptr, *DesiredPath))
	{
		GetMesh()->PlayAnimation(Animation, bLoop);
		CurrentAnimationPath = DesiredPath;
	}
}

void ABoomerShooterCharacter::ReloadWeapon()
{
	if (IsValid(CurrentWeapon) && !bLootWeaponHidden)
	{
		CurrentWeapon->Reload();
		if (IsValid(DashAudio)) UGameplayStatics::PlaySoundAtLocation(this, DashAudio, GetActorLocation(), 0.45f);
		bReloading = true;
		ReloadTimeRemaining = 1.4f;
		UpdateCharacterAnimation();
	}
}

void ABoomerShooterCharacter::UseMedKit()
{
	if (bInVehicle)
	{
		if (VehicleFuelCans > 0)
		{
			VehicleFuelCans -= 1;
			VehicleFuel = FMath::Min(100.0f, VehicleFuel + 25.0f);
			if (GEngine) GEngine->AddOnScreenDebugMessage(44, 2.0f, FColor::Green, TEXT("Vehicle refueled +25%"));
			return;
		}
		if (VehicleRepairKits > 0 && IsValid(CurrentVehicle))
		{
			VehicleRepairKits -= 1;
			AWeapon::RepairVehicle(CurrentVehicle);
			if (GEngine) GEngine->AddOnScreenDebugMessage(44, 2.0f, FColor::Green, TEXT("Vehicle repaired"));
			return;
		}
	}
	if (MedKits > 0 && Health > 0 && Health < MaxHealth)
	{
		MedKits -= 1;
		Health = FMath::Min(MaxHealth, Health + 50);
		GEngine->AddOnScreenDebugMessage(44, 2.0f, FColor::Green, TEXT("Used med kit +50 health"));
	}
}

void ABoomerShooterCharacter::ToggleInventory()
{
	if (!GetWorld() || !GetWorld()->GetGameViewport()) return;
	if (bInventoryOpen)
	{
		if (InventoryWidget.IsValid()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(InventoryWidget.ToSharedRef());
		InventoryWidget.Reset();
		bInventoryOpen = false;
		return;
	}

	const FText Status = FText::FromString(FString::Printf(
		TEXT("DROPZONE\n\nWEAPON\n  Current weapon: %s\n  Magazine / reserve: %d / %d\n\nEQUIPMENT\n  Armor: %s\n  Helmet: %s\n  Backpack: %s\n  Attachment: %s\n\nITEMS\n  Med kits: %d\n  Melee: %s\n  Grenade: %s\n\n[E] Pick up    [TAB] Close"),
		IsValid(CurrentWeapon) ? TEXT("Equipped") : TEXT("Empty"),
		IsValid(CurrentWeapon) ? CurrentWeapon->GetMagazineAmmo() : 0,
		ReserveAmmo,
		bHasArmor ? TEXT("Level 1") : TEXT("Empty"),
		bHasHelmet ? TEXT("Level 1") : TEXT("Empty"),
		bHasBackpack ? TEXT("Level 1") : TEXT("Empty"),
		bHasAttachment ? TEXT("Equipped") : TEXT("Empty"),
		MedKits,
		bHasMelee ? TEXT("Owned") : TEXT("Empty"),
		bHasGrenade ? TEXT("Owned") : TEXT("Empty")));

	SAssignNew(InventoryWidget, SBorder)
		.Padding(FMargin(28.0f))
		.BorderBackgroundColor(FLinearColor(0.015f, 0.02f, 0.03f, 0.94f))
		[
			SNew(STextBlock)
			.Text(Status)
			.ColorAndOpacity(FLinearColor(0.85f, 0.92f, 1.0f, 1.0f))
			.Font(FSlateFontInfo(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"), 18))
		];
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(InventoryWidget.ToSharedRef(), 20);
	bInventoryOpen = true;
}

void ABoomerShooterCharacter::SprintStart()
{
	if (CharacterMovement && !bMapOpen)
	{
		CharacterMovement->MaxWalkSpeed = 760.0f;
	}
}

void ABoomerShooterCharacter::SprintStop()
{
	if (CharacterMovement)
	{
		CharacterMovement->MaxWalkSpeed = 420.0f;
	}
}

void ABoomerShooterCharacter::ToggleMap()
{
	if (!IsValid(ThirdPersonSpringArm) || !IsValid(Controller))
	{
		return;
	}

	bMapOpen = !bMapOpen;
	if (bMapOpen)
	{
		SetThirdPerson(true);
		SavedMapLocation = GetActorLocation();
		SavedThirdPersonArmLength = ThirdPersonSpringArm->TargetArmLength;
		SavedMapRotation = Controller->GetControlRotation();
		SetActorLocation(FVector(0.0f, 850.0f, 900.0f), false);
		ThirdPersonSpringArm->TargetArmLength = 9000.0f;
		ThirdPersonSpringArm->bDoCollisionTest = false;
		Controller->SetControlRotation(FRotator(-90.0f, 0.0f, 0.0f));
		if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
		{
			PlayerController->SetIgnoreMoveInput(true);
			PlayerController->SetIgnoreLookInput(true);
		}
		GEngine->AddOnScreenDebugMessage(42, 3.0f, FColor::Cyan, TEXT("MAP VIEW  |  M to close"));
	}
	else
	{
		SetActorLocation(SavedMapLocation, false);
		ThirdPersonSpringArm->TargetArmLength = SavedThirdPersonArmLength;
		ThirdPersonSpringArm->bDoCollisionTest = true;
		Controller->SetControlRotation(SavedMapRotation);
		if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
		{
			PlayerController->SetIgnoreMoveInput(false);
			PlayerController->SetIgnoreLookInput(false);
		}
	}
}

void ABoomerShooterCharacter::TryPickupLoot()
{
	if (!IsValid(World) || !IsValid(FirstPersonCameraComponent))
	{
		return;
	}

	const FVector Start = FirstPersonCameraComponent->GetComponentLocation();
	const FVector End = Start + FirstPersonCameraComponent->GetForwardVector() * 260.0f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LootPickup), true, this);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && IsValid(Hit.GetActor()))
	{
		AActor* LootActor = Hit.GetActor();
		if (LootActor->ActorHasTag(TEXT("Loot")) || LootActor->ActorHasTag(TEXT("Loot_Gun")))
		{
			FString PickupName = TEXT("Item");
			if (LootActor->ActorHasTag(TEXT("Loot_Gun")) && IsValid(CurrentWeapon))
			{
				CurrentWeapon->SetActorHiddenInGame(false);
				CurrentWeapon->SetActorTickEnabled(true);
				bLootWeaponHidden = false;
				PickupName = TEXT("Weapon");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Ammo")))
			{
				const int32 AmmoCapacity = bHasBackpack ? 240 : 120;
				const int32 AddedAmmo = FMath::Min(60, FMath::Max(0, AmmoCapacity - ReserveAmmo));
				ReserveAmmo += AddedAmmo;
				PickupName = FString::Printf(TEXT("Ammo +%d"), AddedAmmo);
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Fuel")))
			{
				VehicleFuelCans += 1;
				PickupName = TEXT("Fuel can");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Repair")))
			{
				VehicleRepairKits += 1;
				PickupName = TEXT("Repair kit");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Med")))
			{
				MedKits += 1;
				PickupName = TEXT("Med kit");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Armor")))
			{
				bHasArmor = true;
				bHasHelmet = true;
				PickupName = TEXT("Armor and helmet");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Attachment")))
			{
				bHasAttachment = true;
				if (IsValid(CurrentWeapon))
				{
					CurrentWeapon->RefreshAttachmentStats();
				}
				PickupName = TEXT("Weapon attachment");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Melee")))
			{
				bHasMelee = true;
				PickupName = TEXT("Melee weapon");
			}
			else if (LootActor->ActorHasTag(TEXT("Loot_Grenade")))
			{
				bHasGrenade = true;
				PickupName = TEXT("Grenade");
			}
			else
			{
				return;
			}
			LootActor->Destroy();
			GEngine->AddOnScreenDebugMessage(43, 2.0f, FColor::Yellow, FString::Printf(TEXT("Picked up %s"), *PickupName));
		}
	}
}

void ABoomerShooterCharacter::ChangeWeapon1(const FInputActionValue& Value)
{
	UpdateWeapon(0);
}

void ABoomerShooterCharacter::ChangeWeapon2(const FInputActionValue& Value)
{
	UpdateWeapon(1);
}

void ABoomerShooterCharacter::ChangeWeapon3(const FInputActionValue& Value)
{
	UpdateWeapon(2);
}

void ABoomerShooterCharacter::ChangeWeapon4(const FInputActionValue& Value)
{
	UpdateWeapon(3);
}

void ABoomerShooterCharacter::FireInputStart()
{
	if(IsValid(CurrentWeapon) && !bLootWeaponHidden)
	{
		CurrentWeapon->SetFirePressed(true);
	}
}

void ABoomerShooterCharacter::FireInputCancelled()
{
	if(IsValid(CurrentWeapon))
	{
		CurrentWeapon->SetFirePressed(false);
	}
}

void ABoomerShooterCharacter::UpdateWeapon(int WeaponId)
{
		CurrentWeaponId = WeaponId;
	if(IsValid(World))
	{
		TSubclassOf<AWeapon> WeaponClass = nullptr;
		if (WeaponId >= 0 && WeaponId < Weapons.Num())
		{
			WeaponClass = Weapons[WeaponId];
		}
		if (!WeaponClass)
		{
			WeaponClass = LoadClass<AWeapon>(nullptr, TEXT("/Game/Blueprints/Weapons/BP_Shotgun.BP_Shotgun_C"));
		}
		if (!WeaponClass)
		{
			UE_LOG(LogTemp, Error, TEXT("No weapon class available for WeaponId %d"), WeaponId);
			return;
		}

		const FRotator SpawnRotation = FirstPersonCameraComponent->GetComponentRotation();
		const FVector SpawnLocation = FirstPersonCameraComponent->GetComponentLocation();

		FActorSpawnParameters ActorSpawnParams;
		ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if(IsValid(CurrentWeapon))
		{
			CurrentWeapon->Destroy();
			CurrentWeapon = nullptr;
		}

		CurrentWeapon = World->SpawnActor<AWeapon>(WeaponClass, SpawnLocation, SpawnRotation, ActorSpawnParams);
		CurrentWeapon->SpawnWeapon(this);
	}
}

bool ABoomerShooterCharacter::IsWeaponShooting()
{
	if(IsValid(CurrentWeapon))
	{
		return CurrentWeapon->IsShooting();
	}

	return false;
}

void ABoomerShooterCharacter::Landed(const FHitResult& Hit)
{
	CanDash = true;
	if (bInDropPhase)
	{
		if (GetActorLocation().Z < 100.0f)
		{
			SetActorLocation(GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogTemp, Warning, TEXT("Landing correction raised player above floor"));
		}
		bInDropPhase = false;
		bOnDropPlane = false;
		if (IsValid(ParachuteCanopy))
		{
			ParachuteCanopy->SetHiddenInGame(true);
			ParachuteCanopy->SetVisibility(false, true);
		}
		bParachuteOpen = false;
		if (CharacterMovement)
		{
			CharacterMovement->GravityScale = 1.0f;
			CharacterMovement->AirControl = 0.35f;
			CharacterMovement->StopMovementImmediately();
		}
		// Reset the FPP camera after the drop phase. During parachuting the
		// camera can inherit the falling rotation and bob offset, leaving the
		// view pointed at the ground after landing.
		CameraRelativeLocation = FVector(-10.0f, 0.0f, 60.0f);
		FirstPersonCameraComponent->SetRelativeLocation(CameraRelativeLocation);
		FirstPersonCameraComponent->SetRelativeRotation(FRotator::ZeroRotator);
		if (Controller)
		{
			// Always face horizontally on touchdown. Keeping the parachute pitch
			// can leave the camera looking into the sky or a nearby surface.
			FRotator ControlRotation(0.0f, GetActorRotation().Yaw, 0.0f);
			Controller->SetControlRotation(ControlRotation);
			FirstPersonCameraComponent->SetWorldRotation(ControlRotation);
		}
		SetThirdPerson(true);
		UE_LOG(LogTemp, Display, TEXT("Player landed and can now loot"));
	}

	if(IsValid(JumpLandAudio))
	{
		UGameplayStatics::PlaySoundAtLocation(this, JumpLandAudio, GetActorLocation());
	}
}

void ABoomerShooterCharacter::Tick(float DeltaTime)
{
	const float Pi = 3.1415926535897932f;

	LevelTimer += DeltaTime;
	if (VaultTimeRemaining > 0.0f)
	{
		VaultTimeRemaining -= DeltaTime;
		if (VaultTimeRemaining <= 0.0f) bVaulting = false;
	}
	if (ReloadTimeRemaining > 0.0f)
	{
		ReloadTimeRemaining -= DeltaTime;
		if (ReloadTimeRemaining <= 0.0f) bReloading = false;
	}
	UpdateCharacterAnimation();
	if (bVaulting && bThirdPerson && IsValid(VaultIKMesh))
	{
		VaultIKMesh->CopyPoseFromSkeletalComponent(GetMesh());
		VaultIKMesh->SetVisibility(true, true);
		if (IsValid(TPPBodyMesh)) TPPBodyMesh->SetVisibility(false, true);
		const FVector Edge = VaultObstaclePoint + GetActorForwardVector() * 8.0f + FVector(0.0f, 0.0f, 4.0f);
		VaultIKMesh->SetBoneLocationByName(TEXT("hand_l"), Edge + GetActorRightVector() * -18.0f, EBoneSpaces::WorldSpace);
		VaultIKMesh->SetBoneLocationByName(TEXT("hand_r"), Edge + GetActorRightVector() * 18.0f, EBoneSpaces::WorldSpace);
		for (const float Side : {-18.0f, 18.0f})
		{
			const FVector FootStart = GetActorLocation() + GetActorRightVector() * Side + FVector(0.0f, 0.0f, 60.0f);
			const FVector FootEnd = FootStart - FVector(0.0f, 0.0f, 180.0f);
			FCollisionQueryParams FootParams(SCENE_QUERY_STAT(VaultFootIK), true, this);
			FHitResult FootHit;
			if (World && World->LineTraceSingleByChannel(FootHit, FootStart, FootEnd, ECC_Visibility, FootParams))
			{
				VaultIKMesh->SetBoneLocationByName(Side < 0.0f ? TEXT("foot_l") : TEXT("foot_r"), FootHit.ImpactPoint, EBoneSpaces::WorldSpace);
			}
		}
	}
	else if (IsValid(VaultIKMesh) && VaultIKMesh->IsVisible())
	{
		VaultIKMesh->SetVisibility(false, true);
		if (bThirdPerson && IsValid(TPPBodyMesh)) TPPBodyMesh->SetVisibility(true, true);
	}
	if (bVaulting && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(88, 0.1f, FColor::Cyan, TEXT("Vault IK target aligned to obstacle edge"));
	}
	if (bInVehicle && IsValid(CurrentVehicle))
	{
		const FVector Forward = CurrentVehicle->GetActorForwardVector();
		const FVector Right = CurrentVehicle->GetActorRightVector();
		const float Throttle = FMath::Clamp(MovementVector.Y, -1.0f, 1.0f);
		const float Acceleration = Throttle > 0.0f ? 1800.0f : 2600.0f;
		if (FMath::Abs(Throttle) > 0.05f && VehicleFuel > 0.0f)
		{
			VehicleFuel = FMath::Max(0.0f, VehicleFuel - FMath::Abs(Throttle) * DeltaTime * 0.8f);
		}
		const float TargetSpeed = VehicleFuel > 0.0f ? Throttle * 1200.0f : 0.0f;
		VehicleSpeed = FMath::FInterpTo(VehicleSpeed, TargetSpeed, DeltaTime, Acceleration / 1000.0f);
		const float Steering = FMath::Clamp(MovementVector.X, -1.0f, 1.0f);
		CurrentVehicle->AddActorWorldRotation(FRotator(0.0f, Steering * VehicleSpeed * 0.018f * DeltaTime, 0.0f));
		const FVector DriveDelta = CurrentVehicle->GetActorForwardVector() * VehicleSpeed * DeltaTime;
		CurrentVehicle->AddActorWorldOffset(DriveDelta, true);
		if (GEngine)
		{
			const float VehicleSpeedKmh = CurrentVehicle->GetVelocity().Size() * 0.036f;
			GEngine->AddOnScreenDebugMessage(78, 0.2f, FColor::Cyan,
				FString::Printf(TEXT("VEHICLE  %.0f km/h   FUEL %.0f%%   |   F: EXIT"), VehicleSpeedKmh, VehicleFuel));
		}
	}
	else if (!bInDropPhase && !bInventoryOpen && IsValid(FirstPersonCameraComponent) && GEngine)
	{
		if (IsValid(CurrentWeapon))
		{
			GEngine->AddOnScreenDebugMessage(79, 0.2f, FColor::White,
				FString::Printf(TEXT("AMMO  %d / %d"), CurrentWeapon->GetMagazineAmmo(), CurrentWeapon->GetReserveAmmo()));
		}
		const FVector TraceStart = FirstPersonCameraComponent->GetComponentLocation();
		const FVector TraceEnd = TraceStart + FirstPersonCameraComponent->GetForwardVector() * 260.0f;
		FCollisionQueryParams PromptParams(SCENE_QUERY_STAT(InteractionPrompt), true, this);
		FHitResult PromptHit;
		if (World && World->LineTraceSingleByChannel(PromptHit, TraceStart, TraceEnd, ECC_Visibility, PromptParams) && IsValid(PromptHit.GetActor()))
		{
			AActor* Target = PromptHit.GetActor();
			if (Target->ActorHasTag(TEXT("Loot")) || Target->ActorHasTag(TEXT("Loot_Gun")))
			{
				GEngine->AddOnScreenDebugMessage(77, 0.2f, FColor::Yellow, TEXT("[E] PICK UP LOOT"));
			}
			else if (Target->ActorHasTag(TEXT("Vehicle")))
			{
				GEngine->AddOnScreenDebugMessage(77, 0.2f, FColor::Cyan, TEXT("[F] ENTER VEHICLE"));
			}
			else
			{
				GEngine->AddOnScreenDebugMessage(77, 0.2f, FColor::Transparent, TEXT(""));
			}
		}
	}
	if (bInDropPhase)
	{
		DropPhaseElapsed += DeltaTime;
		if (bOnDropPlane)
		{
			AddActorWorldOffset(FVector(520.0f * DeltaTime, 0.0f, 0.0f), false);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(74, 0.2f, FColor::White, TEXT("TRÊN MÁY BAY  |  SPACE/F: NHẢY DÙ"));
			}
			return;
		}
		if (!bParachuteOpen && GetActorLocation().Z < 1100.0f)
		{
			ToggleParachute();
		}
	}

	auto Velocity = FVector(-GetVelocity().X, -GetVelocity().Y, GetVelocity().Z);
	auto Transform = FirstPersonCameraComponent->GetRelativeTransform();
	auto RelativeVelocity = UKismetMathLibrary::InverseTransformDirection(Transform, Velocity);

	// Camera roll and bobbing are only applied to FPP. The spring arm handles TPP.
	if (bThirdPerson)
	{
		// Keep the camera behind the full body and follow the player's yaw.
		if (IsValid(ThirdPersonSpringArm) && Controller)
		{
			const FRotator ControlRotation = Controller->GetControlRotation();
			ThirdPersonSpringArm->SetWorldRotation(FRotator(0.0f, ControlRotation.Yaw, 0.0f));
		}
		return;
	}

	// Camera roll
	auto RollAngle = -FMath::Clamp(RelativeVelocity.Y / CharacterMovement->MaxWalkSpeed, -1.0f, 1.0f) * CameraRollAmount;
	auto RelativeRotation = GetControlRotation();
	RelativeRotation.Roll = RollAngle;
	FirstPersonCameraComponent->SetWorldRotation(RelativeRotation);

	// Camera bobbing up/down
	BobTime += (Velocity.Size() * CameraBobSpeed * DeltaTime);

	// Loop back around so we don't get floating point issues
	if(BobTime >= Pi)
	{
		BobTime = BobTime - Pi;
	}

	// Decrease back to normal when not moving or in air
	if(Velocity.Size() < 5.0f || !CharacterMovement->IsMovingOnGround())
	{
		BobTime = FMath::Max(BobTime - (CameraBobFallOff * DeltaTime), 0.0f);
	}

	BobVelocity = (0.5f + 0.5f * FMath::Sin(BobTime)) * CameraBobHeight;
	FirstPersonCameraComponent->SetRelativeLocation(CameraRelativeLocation + FVector(0.0f, 0.0f, BobVelocity));

	// Decrease damage indicator times
	for(int i = 0; i < 4; i++)
	{
		DamageDirectionUI[i] = FMath::Max(0, DamageDirectionUI[i] - DeltaTime);
	}

	const float HorizontalSpeed = GetVelocity().Size2D();
	if (CharacterMovement && CharacterMovement->IsMovingOnGround() && HorizontalSpeed > 100.0f && IsValid(FootstepAudio))
	{
		FootstepTimer -= DeltaTime;
		if (FootstepTimer <= 0.0f)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FootstepAudio, GetActorLocation(), 0.32f, FMath::FRandRange(0.94f, 1.06f), 0.0f, DistanceAttenuation);
			FootstepTimer = FMath::GetMappedRangeValueClamped(FVector2D(100.0f, 700.0f), FVector2D(0.48f, 0.25f), HorizontalSpeed);
		}
	}
	else
	{
		FootstepTimer = 0.0f;
	}
}

// Blueprint functions
void ABoomerShooterCharacter::KilledEnemy(int ScoreIncrease)
{
	Combo += 1;
	Score += (float)ScoreIncrease * (float)Combo;
}

void ABoomerShooterCharacter::TookDamage(int Damage, FVector DamageLocation)
{
	Combo = 0;
	if (bHasArmor)
	{
		Damage = FMath::Max(1, FMath::RoundToInt(static_cast<float>(Damage) * 0.65f));
	}
	Health -= Damage;

	if(IsValid(TakeDamageAudio))
	{
		UGameplayStatics::PlaySoundAtLocation(this, TakeDamageAudio, GetActorLocation());
	}

	auto DirectionToTarget = DamageLocation - GetActorLocation();

	auto ForwardDot = FVector::DotProduct(FirstPersonCameraComponent->GetForwardVector(), DirectionToTarget);
	auto RightDot = FVector::DotProduct(FirstPersonCameraComponent->GetRightVector(), DirectionToTarget);

	if(FMath::Abs(ForwardDot) > FMath::Abs(RightDot))
	{
		if(ForwardDot > 0)
		{
			DamageDirectionUI[0] = DamageDirectionUIFadeTime;
		}
		else
		{
			DamageDirectionUI[2] = DamageDirectionUIFadeTime;
		}
	}
	else
	{
		if(RightDot > 0)
		{
			DamageDirectionUI[1] = DamageDirectionUIFadeTime;
		}
		else
		{
			DamageDirectionUI[3] = DamageDirectionUIFadeTime;
		}
	}

	if(Health <= 0 && !LevelToLoadOnDeath.IsNone())
	{
		UGameplayStatics::OpenLevel(World, LevelToLoadOnDeath);
	}
}

float ABoomerShooterCharacter::GetDamageDirectionUI(int DirectionId)
{
	return FMath::Lerp(0.0f, 1.0f, DamageDirectionUI[DirectionId] / DamageDirectionUIFadeTime);
}

float ABoomerShooterCharacter::GetHealth01()
{
	return (float)Health / (float)MaxHealth;
}

float ABoomerShooterCharacter::GetLevelTimer()
{
	return LevelTimer;
}

FString ABoomerShooterCharacter::GetComboText()
{
	auto ComboStr = FString::FromInt(Combo);
	return ComboStr.Append(TEXT("X"));
}

FString ABoomerShooterCharacter::GetScoreText()
{
	return FString::FormatAsNumber(Score);
}

const AWeapon* ABoomerShooterCharacter::GetCurrentWeapon()
{
	return CurrentWeapon;
}

























