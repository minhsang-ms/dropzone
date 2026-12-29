#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "BoomerShooterGameInstance.generated.h"

UCLASS()
class BOOMERSHOOTER_API UBoomerShooterGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	void HostLobby();
	void FindAndJoinLobby();
	void ToggleReady();
	void StartLobbyMatch();
	void KickLastPlayer();
	void InviteSteamFriends();

private:
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	IOnlineSessionPtr SessionInterface;
	IOnlineExternalUIPtr ExternalUI;
	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	TSharedPtr<class SWidget> LobbyWidget;
	void ShowLobbyPanel(const FString& Status);
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
	bool bReady = false;
};
