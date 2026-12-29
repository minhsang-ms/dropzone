#include "BoomerShooterGameInstance.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Engine/GameViewportClient.h"
#include "Misc/OutputDevice.h"

void UBoomerShooterGameInstance::Init()
{
	Super::Init();
	if (IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get())
	{
		SessionInterface = Subsystem->GetSessionInterface();
		ExternalUI = Subsystem->GetExternalUIInterface();
		UE_LOG(LogTemp, Display, TEXT("[SESSION] Init subsystem=%s session_valid=%s"), *Subsystem->GetSubsystemName().ToString(), SessionInterface.IsValid() ? TEXT("true") : TEXT("false"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[SESSION] Online subsystem unavailable"));
	}
}

void UBoomerShooterGameInstance::HostLobby()
{
	ShowLobbyPanel(TEXT("Creating Steam lobby..."));
	if (!SessionInterface.IsValid()) return;
	SessionInterface->DestroySession(NAME_GameSession);
	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = false;
	Settings.NumPublicConnections = 16;
	Settings.bShouldAdvertise = true;
	Settings.bUsesPresence = true;
	Settings.Set(FName(TEXT("GAME")), FString(TEXT("DropZone Battle Royale")), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
		FString HostName = TEXT("Host");
		if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
		{
			if (IOnlineIdentityPtr Identity = OSS->GetIdentityInterface())
			{
				if (FUniqueNetIdPtr UserId = Identity->GetUniquePlayerId(0)) HostName = Identity->GetPlayerNickname(0);
			}
		}
		Settings.Set(FName(TEXT("HOST")), HostName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Settings.Set(FName(TEXT("READY")), false, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	CreateHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UBoomerShooterGameInstance::OnCreateSessionComplete));
	SessionInterface->CreateSession(0, NAME_GameSession, Settings);
	UE_LOG(LogTemp, Display, TEXT("[SESSION] CreateSession requested name=%s connections=%d lan=false presence=true"), *HostName, Settings.NumPublicConnections);
}

void UBoomerShooterGameInstance::FindAndJoinLobby()
{
	ShowLobbyPanel(TEXT("Searching Steam lobbies..."));
	if (!SessionInterface.IsValid()) return;
	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->bIsLanQuery = false;
	SessionSearch->MaxSearchResults = 32;
	FindHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UBoomerShooterGameInstance::OnFindSessionsComplete));
	SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
	UE_LOG(LogTemp, Display, TEXT("[SESSION] FindSessions requested online=true max=%d"), SessionSearch->MaxSearchResults);
}

void UBoomerShooterGameInstance::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionInterface.IsValid()) SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	UE_LOG(LogTemp, Display, TEXT("[SESSION] CreateSession complete name=%s success=%s"), *SessionName.ToString(), bWasSuccessful ? TEXT("true") : TEXT("false"));
	ShowLobbyPanel(bWasSuccessful ? TEXT("Lobby ready\nWaiting for players...\nF2 joins a lobby") : TEXT("Lobby creation failed"));
	if (bWasSuccessful && GetWorld()) GetWorld()->ServerTravel(TEXT("/Game/Maps/BattleRoyaleFinal?listen"));
}

void UBoomerShooterGameInstance::OnFindSessionsComplete(bool bWasSuccessful)
{
	if (SessionInterface.IsValid()) SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	UE_LOG(LogTemp, Display, TEXT("[SESSION] FindSessions complete success=%s results=%d"), bWasSuccessful ? TEXT("true") : TEXT("false"), SessionSearch.IsValid() ? SessionSearch->SearchResults.Num() : 0);
	if (bWasSuccessful && SessionSearch.IsValid() && SessionSearch->SearchResults.Num() > 0)
	{
		FString LobbyList = FString::Printf(TEXT("Found %d lobby(s)\n"), SessionSearch->SearchResults.Num());
		for (int32 Index = 0; Index < SessionSearch->SearchResults.Num(); ++Index)
		{
			const FOnlineSessionSearchResult& Result = SessionSearch->SearchResults[Index];
			FString GameName;
			Result.Session.SessionSettings.Get(FName(TEXT("GAME")), GameName);
			FString HostName;
			Result.Session.SessionSettings.Get(FName(TEXT("HOST")), HostName);
			LobbyList += FString::Printf(TEXT("[%d] %s  Host: %s  Players %d/%d  Ping %d\n"),
				Index + 1,
				GameName.IsEmpty() ? TEXT("DropZone") : *GameName,
				HostName.IsEmpty() ? TEXT("Unknown") : *HostName,
				Result.Session.SessionSettings.NumPublicConnections - Result.Session.NumOpenPublicConnections,
				Result.Session.SessionSettings.NumPublicConnections,
				Result.PingInMs);
		}
		LobbyList += TEXT("Joining first available...");
		ShowLobbyPanel(LobbyList);
		JoinHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UBoomerShooterGameInstance::OnJoinSessionComplete));
		SessionInterface->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[0]);
	}
	else
	{
		ShowLobbyPanel(TEXT("No lobby found\nF1 creates a lobby"));
	}
}

void UBoomerShooterGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionInterface.IsValid()) SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	UE_LOG(LogTemp, Display, TEXT("[SESSION] JoinSession complete name=%s result=%d"), *SessionName.ToString(), static_cast<int32>(Result));
	ShowLobbyPanel(Result == EOnJoinSessionCompleteResult::Success ? TEXT("Joined lobby\nLoading match...") : TEXT("Join failed"));
	FString ConnectString;
	if (Result == EOnJoinSessionCompleteResult::Success && SessionInterface->GetResolvedConnectString(SessionName, ConnectString))
	{
		UE_LOG(LogTemp, Display, TEXT("[SESSION] ResolvedConnectString=%s"), *ConnectString);
		if (APlayerController* PC = GetFirstLocalPlayerController()) PC->ClientTravel(ConnectString, TRAVEL_Absolute);
	}
}

void UBoomerShooterGameInstance::ShowLobbyPanel(const FString& Status)
{
	if (!GetWorld() || !GetWorld()->GetGameViewport()) return;
	if (LobbyWidget.IsValid()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(LobbyWidget.ToSharedRef());
	SAssignNew(LobbyWidget, SBorder)
		.Padding(FMargin(24.0f))
		.BorderBackgroundColor(FLinearColor(0.01f, 0.02f, 0.04f, 0.92f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("STEAM LOBBY\n\n%s\n\nF1 Host  F2 Join  F3 Ready\nF4 Start  F5 Kick  F6 Invite"), *Status)))
			.ColorAndOpacity(FLinearColor(0.8f, 0.9f, 1.0f, 1.0f))
		];
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(LobbyWidget.ToSharedRef(), 30);
}

void UBoomerShooterGameInstance::ToggleReady()
{
	bReady = !bReady;
	if (SessionInterface.IsValid())
	{
		FOnlineSessionSettings Settings;
		Settings.Set(FName(TEXT("READY")), bReady, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
		SessionInterface->UpdateSession(NAME_GameSession, Settings, true);
	}
	const int32 PlayerCount = SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession)
		? SessionInterface->GetNamedSession(NAME_GameSession)->RegisteredPlayers.Num() : 1;
	FString PlayerList;
	if (SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession))
	{
		const FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession);
		for (int32 Index = 0; Index < Session->RegisteredPlayers.Num(); ++Index)
		{
			PlayerList += FString::Printf(TEXT("\nPlayer %d  %s"), Index + 1, *Session->RegisteredPlayers[Index]->ToString());
		}
	}
	if (PlayerList.IsEmpty()) PlayerList = TEXT("\nPlayer 1  Local");
	ShowLobbyPanel(FString::Printf(TEXT("Players in lobby: %d\n%s\n%s\nWaiting for host..."), PlayerCount, bReady ? TEXT("READY") : TEXT("NOT READY"), *PlayerList));
}

void UBoomerShooterGameInstance::StartLobbyMatch()
{
	if (!SessionInterface.IsValid()) return;
	FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession);
	if (!Session || !Session->bHosting)
	{
		ShowLobbyPanel(TEXT("Only the host can start the match"));
		return;
	}
	ShowLobbyPanel(TEXT("Starting match..."));
	if (GetWorld()) GetWorld()->ServerTravel(TEXT("/Game/Maps/BattleRoyaleFinal?listen"));
}

void UBoomerShooterGameInstance::KickLastPlayer()
{
	if (!SessionInterface.IsValid()) return;
	FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession);
	if (!Session || !Session->bHosting || Session->RegisteredPlayers.Num() < 2)
	{
		ShowLobbyPanel(TEXT("Host only: no remote player to kick"));
		return;
	}
	TArray<FUniqueNetIdRef> PlayersToRemove;
	PlayersToRemove.Add(Session->RegisteredPlayers.Last());
	SessionInterface->UnregisterPlayers(NAME_GameSession, PlayersToRemove);
	ShowLobbyPanel(TEXT("Last player kicked\nF1 Host  F2 Join  F3 Ready  F4 Start  F5 Kick  F6 Invite"));
}

void UBoomerShooterGameInstance::InviteSteamFriends()
{
	if (ExternalUI.IsValid())
	{
		ExternalUI->ShowInviteUI(0, NAME_GameSession);
		ShowLobbyPanel(TEXT("Steam invite window opened"));
	}
	else
	{
		ShowLobbyPanel(TEXT("Steam Friends UI unavailable"));
	}
}









