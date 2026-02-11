#include "Subsystems/EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemUtils.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/EMRFrontendGameState.h"
#include "Subsystems/EMRLoadingScreenSubsystem.h"
#include "Subsystems/EMRLobbyInviteCodeSubsystem.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "UI/Frontend/Utils/EMRFrontendFunctionLibrary.h"
#include "UI/Frontend/Utils/EMRFrontendEnumTypes.h"
#include "GAS/EMRTags.h"
#include "Framework/EMRLobbyGameState.h"
#include "Subsystems/EMRGameplayTelemetrySubsystem.h"
#include "Misc/PackageName.h"
#include "Camera/CameraActor.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UEMRLobbySessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UEMRLoadingScreenSubsystem* LoadingScreenSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLoadingScreenSubsystem>() : nullptr)
	{
		LoadingScreenSubsystem->RegisterLoadingProcessor(this);
	}

	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);

	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &ThisClass::HandleNetworkFailure);
		TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &ThisClass::HandleTravelFailure);
	}

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInviteAcceptedHandle = SessionInterface->AddOnSessionUserInviteAcceptedDelegate_Handle(
			FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &ThisClass::HandleSessionUserInviteAccepted));
	}
}

void UEMRLobbySessionSubsystem::Deinitialize()
{
	if (UEMRLoadingScreenSubsystem* LoadingScreenSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLoadingScreenSubsystem>() : nullptr)
	{
		LoadingScreenSubsystem->UnregisterLoadingProcessor(this);
	}

	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (Subsystem)
	{
		IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
		if (SessionInterface.IsValid() && SessionInviteAcceptedHandle.IsValid())
		{
			SessionInterface->ClearOnSessionUserInviteAcceptedDelegate_Handle(SessionInviteAcceptedHandle);
		}
	}

	if (GEngine)
	{
		if (NetworkFailureHandle.IsValid())
		{
			GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
		}

		if (TravelFailureHandle.IsValid())
		{
			GEngine->OnTravelFailure().Remove(TravelFailureHandle);
		}
	}

	Super::Deinitialize();
}

bool UEMRLobbySessionSubsystem::ShouldShowLoadingScreen(FString& OutReason) const
{
	if (CurrentState == ELobbySessionState::Creating)
	{
		OutReason = TEXT("Creating lobby session");
		return true;
	}

	if (CurrentState == ELobbySessionState::Joining)
	{
		OutReason = TEXT("Joining lobby session");
		return true;
	}

	if (bPendingHostListenTravel)
	{
		OutReason = TEXT("Pending host listen travel");
		return true;
	}

	if (bPendingShowLobbyScreen)
	{
		OutReason = TEXT("Pending lobby presentation");
		return true;
	}

	if (bPendingReturnToFrontend)
	{
		OutReason = TEXT("Pending return to frontend");
		return true;
	}

	return false;
}

void UEMRLobbySessionSubsystem::HostLobbySession(APlayerController* OwningPC)
{
	PendingHostPlayerController = OwningPC;

        if (UWorld* World = GetWorld())
        {
                const bool bIsStandaloneNetMode = (World->GetNetMode() == NM_Standalone);
                const bool bCanListenTravel = bIsStandaloneNetMode
                        && (World->WorldType == EWorldType::Game
                                || World->WorldType == EWorldType::PIE
                                || World->WorldType == EWorldType::GamePreview);
                if (bCanListenTravel)
                {
                        const FName LobbyMap = GetLobbyMapName();
                        const FString CurrentMapName = UGameplayStatics::GetCurrentLevelName(World, true);
                        const FString CurrentLobbyMapName = FPackageName::GetShortName(LobbyMap.ToString());
                        const bool bAlreadyInLobbyMap = !CurrentMapName.IsEmpty() && (CurrentMapName == CurrentLobbyMapName);
                        if (!LobbyMap.IsNone() && !bAlreadyInLobbyMap)
                        {
                                bPendingHostListenTravel = true;
                                UE_LOG(LogTemp, Log, TEXT("[LobbySessionHost] Opening listen session on %s"), *LobbyMap.ToString());
                                UGameplayStatics::OpenLevel(World, LobbyMap, true, TEXT("listen"));
                                return;
                        }
                }
        }

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		SetState(ELobbySessionState::Failed);
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		SetState(ELobbySessionState::Failed);
		return;
	}


	if (SessionInterface->GetNamedSession(GetLobbySessionName()) != nullptr)
	{
		DestroySessionInternal();
		return;
	}

	CreateSessionInternal();
}

void UEMRLobbySessionSubsystem::DestroyLobbySession()
{
	DestroySessionInternal();
}

void UEMRLobbySessionSubsystem::DestroySessionInternal()
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		return;
	}

	if (SessionInterface->GetNamedSession(GetLobbySessionName()) == nullptr)
	{
		SetState(ELobbySessionState::Idle);
		return;
	}

	DestroySessionCompleteHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleDestroySessionComplete));

	SessionInterface->DestroySession(GetLobbySessionName());
}

void UEMRLobbySessionSubsystem::CreateSessionInternal()
{
	SetState(ELobbySessionState::Creating);

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		SetState(ELobbySessionState::Failed);
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		SetState(ELobbySessionState::Failed);
		return;
	}

	const FName SubsystemName = Subsystem->GetSubsystemName();
	const FName NullSubsystemName(TEXT("NULL"));
	const FName LanSubsystemName(TEXT("LAN"));
	const bool bIsLan = (SubsystemName == NAME_None || SubsystemName == NullSubsystemName || SubsystemName == LanSubsystemName);

	FOnlineSessionSettings SessionSettings;
	SessionSettings.bIsLANMatch = bIsLan;
	SessionSettings.bUsesPresence = !bIsLan;
	SessionSettings.bUseLobbiesIfAvailable = !bIsLan;
	SessionSettings.bShouldAdvertise = true;
	SessionSettings.bAllowJoinInProgress = true;
        SessionSettings.bAllowJoinViaPresence = true;
        SessionSettings.bAllowJoinViaPresenceFriendsOnly = false;
        SessionSettings.NumPublicConnections = GetPublicConnections();
        if (UWorld* World = GetWorld())
        {
                const int32 HostPort = World->URL.Port;
                if (HostPort > 0)
                {
                        SessionSettings.Set(UEMRLobbyInviteCodeSubsystem::LobbyHostPortSessionKey, HostPort,
                                EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
                }
        }

	CreateSessionCompleteHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleCreateSessionComplete));

	const int32 LocalUserNum = PendingHostPlayerController.IsValid() && PendingHostPlayerController->GetLocalPlayer()
		? PendingHostPlayerController->GetLocalPlayer()->GetControllerId()
		: 0;

	if (!SessionInterface->CreateSession(LocalUserNum, GetLobbySessionName(), SessionSettings))
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
		SetState(ELobbySessionState::Failed);
	}
}

void UEMRLobbySessionSubsystem::HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
	}

	if (!bWasSuccessful)
	{
		PendingHostPlayerController.Reset();
		SetState(ELobbySessionState::Failed);
		return;
	}

	StartSessionCompleteHandle = SessionInterface->AddOnStartSessionCompleteDelegate_Handle(
		FOnStartSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleStartSessionComplete));

	SessionInterface->StartSession(SessionName);
}

void UEMRLobbySessionSubsystem::HandleStartSessionComplete(FName SessionName, bool bWasSuccessful)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionCompleteHandle);
	}

	if (!bWasSuccessful)
	{
		PendingHostPlayerController.Reset();
		SetState(ELobbySessionState::Failed);
		return;
	}

	SetState(ELobbySessionState::Hosting);
	PendingHostPlayerController.Reset();

	if (AEMRFrontendGameState* FrontendGameState = GetWorld() ? GetWorld()->GetGameState<AEMRFrontendGameState>() : nullptr)
	{
		FrontendGameState->SetLobbyHosting(true);
	}

	if (UEMRLobbyInviteCodeSubsystem* InviteCodeSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbyInviteCodeSubsystem>() : nullptr)
	{
		const FString NewCode = InviteCodeSubsystem->GenerateInviteCode();
		if (!NewCode.IsEmpty() && InviteCodeSubsystem->UpdateSessionInviteCode(NewCode))
		{
			if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
			{
				LobbyGameState->SetLobbyInviteCode(NewCode);
			}
		}
	}

	EnsureLobbyPresentation();
}

void UEMRLobbySessionSubsystem::HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
	}

	if (AEMRFrontendGameState* FrontendGameState = GetWorld() ? GetWorld()->GetGameState<AEMRFrontendGameState>() : nullptr)
	{
		FrontendGameState->SetLobbyHosting(false);
	}

	if (bPendingReturnToFrontend)
	{
		APlayerController* ReturnController = PendingReturnPlayerController.IsValid()
			? PendingReturnPlayerController.Get()
			: (GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		bPendingReturnToFrontend = false;
		PendingReturnPlayerController.Reset();
		TravelToFrontend(ReturnController);
		SetState(ELobbySessionState::Idle);
		return;
	}

	if (PendingInviteJoinResult.IsSet())
	{
		FOnlineSessionSearchResult PendingResult = PendingInviteJoinResult.GetValue();
		PendingInviteJoinResult.Reset();
		JoinSessionInternal(PendingResult);
		return;
	}

	if (PendingHostPlayerController.IsValid())
	{
		CreateSessionInternal();
		return;
	}

	SetState(ELobbySessionState::Idle);
}

void UEMRLobbySessionSubsystem::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	UE_LOG(LogTemp, Log, TEXT("[LobbySessionJoin] JoinSessionComplete %s Result=%d"), *SessionName.ToString(), static_cast<int32>(Result));
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
	}

	if (Result != EOnJoinSessionCompleteResult::Success || !SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySessionJoin] JoinSession failed Result=%d"), static_cast<int32>(Result));
		PendingJoinPlayerController.Reset();
		SetState(ELobbySessionState::Failed);
		return;
	}

	APlayerController* JoinController = PendingJoinPlayerController.IsValid()
		? PendingJoinPlayerController.Get()
		: (GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);

	FString ConnectString;
	if (!JoinController || !SessionInterface->GetResolvedConnectString(SessionName, ConnectString))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySessionJoin] ResolveConnectString failed. PC=%s"), *GetNameSafe(JoinController));
		PendingJoinPlayerController.Reset();
		SetState(ELobbySessionState::Failed);
		return;
	}

	bPendingShowLobbyScreen = true;
	UE_LOG(LogTemp, Log, TEXT("[LobbySessionJoin] ClientTravel to %s (Absolute, non-seamless)"), *ConnectString);
	JoinController->ClientTravel(ConnectString, TRAVEL_Absolute, false, FGuid());
	PendingJoinPlayerController.Reset();
	SetState(ELobbySessionState::Joined);
}

void UEMRLobbySessionSubsystem::HandleSessionUserInviteAccepted(bool bWasSuccessful, int32 LocalUserNum, FUniqueNetIdPtr PersonInvited, const FOnlineSessionSearchResult& SearchResult)
{
	if (!bWasSuccessful || !SearchResult.IsValid())
	{
		SetState(ELobbySessionState::Failed);
		return;
	}

	PendingJoinPlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (!SessionInterface.IsValid())
	{
		SetState(ELobbySessionState::Failed);
		return;
	}

	if (SessionInterface->GetNamedSession(GetLobbySessionName()) != nullptr)
	{
		PendingInviteJoinResult = SearchResult;
		DestroySessionInternal();
		return;
	}

	JoinSessionInternal(SearchResult);
}

void UEMRLobbySessionSubsystem::JoinSessionInternal(const FOnlineSessionSearchResult& Result)
{
	UE_LOG(LogTemp, Log, TEXT("[LobbySessionJoin] JoinSessionInternal ResultValid=%d"), Result.IsValid() ? 1 : 0);
	SetState(ELobbySessionState::Joining);

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySessionJoin] Invalid SessionInterface"));
		SetState(ELobbySessionState::Failed);
		return;
	}

	JoinSessionCompleteHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleJoinSessionComplete));

	const int32 LocalUserNum = PendingJoinPlayerController.IsValid() && PendingJoinPlayerController->GetLocalPlayer()
		? PendingJoinPlayerController->GetLocalPlayer()->GetControllerId()
		: 0;

	if (!SessionInterface->JoinSession(LocalUserNum, GetLobbySessionName(), Result))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySessionJoin] JoinSession failed to start"));
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
		SetState(ELobbySessionState::Failed);
	}
}

void UEMRLobbySessionSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	TryShowPendingKickedMessage(LoadedWorld);

	const FName FrontendMap = GetFrontendMapName();
	const FString CurrentMapName = LoadedWorld ? UGameplayStatics::GetCurrentLevelName(LoadedWorld, true) : FString();
	const FString FrontendMapShortName = FPackageName::GetShortName(FrontendMap.ToString());
	const bool bIsFrontendMapLoaded = LoadedWorld && !FrontendMap.IsNone() && CurrentMapName == FrontendMapShortName;
	const bool bLikelyActiveSession = CurrentState == ELobbySessionState::Joined
		|| CurrentState == ELobbySessionState::Hosting
		|| bPendingReturnToFrontend;
	if (bIsFrontendMapLoaded && bLikelyActiveSession)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[TempFlowReset] Frontend map post-load fallback triggered. Map=%s State=%d PendingReturn=%d"),
			*CurrentMapName,
			static_cast<int32>(CurrentState),
			bPendingReturnToFrontend ? 1 : 0);

		ResetLocalSessionFlowState(TEXT("PostLoadMapFrontendFallback"));
		bPendingReturnToFrontend = false;
		PendingReturnPlayerController.Reset();
		SetState(ELobbySessionState::Idle);
	}

	if (bPendingHostListenTravel)
	{
		bPendingHostListenTravel = false;
		PendingHostPlayerController = LoadedWorld ? LoadedWorld->GetFirstPlayerController() : nullptr;

		IOnlineSubsystem* Subsystem = Online::GetSubsystem(LoadedWorld);
		IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
		if (!SessionInterface.IsValid())
		{
			SetState(ELobbySessionState::Failed);
			return;
		}

		if (SessionInterface->GetNamedSession(GetLobbySessionName()) != nullptr)
		{
			DestroySessionInternal();
			return;
		}

		CreateSessionInternal();
		return;
	}

	if (!bPendingShowLobbyScreen || !LoadedWorld)
	{
		return;
	}

	bPendingShowLobbyScreen = false;

	EnsureLobbyPresentation();
}

void UEMRLobbySessionSubsystem::QueueKickedFromLobbyMessage(const FText& Title, const FText& Message)
{
	PendingKickedTitle = Title;
	PendingKickedMessage = Message;
	bPendingKickedMessage = true;
}

void UEMRLobbySessionSubsystem::TryShowPendingKickedMessage(UWorld* LoadedWorld)
{
	if (!bPendingKickedMessage || !LoadedWorld)
	{
		return;
	}

	const FName FrontendMap = GetFrontendMapName();
	if (FrontendMap.IsNone())
	{
		return;
	}

	const FString CurrentMapName = UGameplayStatics::GetCurrentLevelName(LoadedWorld, true);
	const FString FrontendMapShortName = FPackageName::GetShortName(FrontendMap.ToString());
	if (CurrentMapName != FrontendMapShortName)
	{
		return;
	}

	bPendingKickedMessage = false;

	UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(LoadedWorld);
	if (!UIManagerSubsystem)
	{
		return;
	}

	UIManagerSubsystem->PushConfirmScreenToModalStackAsync(
		EConfirmScreenType::Ok,
		PendingKickedTitle,
		PendingKickedMessage,
		[](EConfirmScreenButtonType) {});
}

void UEMRLobbySessionSubsystem::EnsureLobbyPresentation()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (APlayerController* PrimaryPC = World->GetFirstPlayerController())
	{
		if (PrimaryPC->IsLocalController())
		{
			TArray<AActor*> FoundCameras;
			UGameplayStatics::GetAllActorsOfClassWithTag(World, ACameraActor::StaticClass(), FName("Default"), FoundCameras);
			if (!FoundCameras.IsEmpty())
			{
				PrimaryPC->SetViewTarget(FoundCameras[0]);
			}
		}
	}

	TryPushLobbyScreen();
}

void UEMRLobbySessionSubsystem::TryPushLobbyScreen()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(World);
	if (!UIManagerSubsystem)
	{
		return;
	}

	UEMRCommonPrimaryLayoutWidget* PrimaryLayout = UIManagerSubsystem->GetPrimaryLayoutWidget();
	APlayerController* PrimaryPC = World->GetFirstPlayerController();
	if (PrimaryLayout && !PrimaryLayout->IsInViewport() && PrimaryPC)
	{
		PrimaryLayout = UIManagerSubsystem->EnsurePrimaryLayout(PrimaryPC, PrimaryLayout->GetClass());
	}

	const bool bLayoutReady = PrimaryLayout && PrimaryLayout->IsInViewport();
	if (!bLayoutReady)
	{
		const int32 MaxRetries = 20;
		if (LobbyScreenRetryCount < MaxRetries)
		{
			++LobbyScreenRetryCount;
			World->GetTimerManager().SetTimer(
				LobbyScreenRetryHandle,
				this,
				&ThisClass::TryPushLobbyScreen,
				0.1f,
				false);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[LobbySessionHost] Lobby screen push timed out waiting for PrimaryLayout."));
		}
		return;
	}

	LobbyScreenRetryCount = 0;
	World->GetTimerManager().ClearTimer(LobbyScreenRetryHandle);

	const TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> LobbyScreenClass =
		UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(EMRTags::UI::Widgets::LobbyScreen);
	const FSoftObjectPath LobbyScreenPath = LobbyScreenClass.ToSoftObjectPath();
	if (LobbyScreenPath.IsValid())
	{
		if (UCommonActivatableWidgetContainerBase* FoundWidgetStack = PrimaryLayout->FindWidgetStackByTag(EMRTags::UI::WidgetStack::Frontend))
		{
			if (UCommonActivatableWidget* ActiveWidget = FoundWidgetStack->GetActiveWidget())
			{
				if (ActiveWidget->GetClass()->GetPathName() == LobbyScreenPath.ToString())
				{
					return;
				}
			}

			for (UCommonActivatableWidget* ExistingWidget : FoundWidgetStack->GetWidgetList())
			{
				if (ExistingWidget && ExistingWidget->GetClass()->GetPathName() == LobbyScreenPath.ToString())
				{
					return;
				}
			}
		}
	}

	UIManagerSubsystem->PushSoftWidgetToStackAsync(
		EMRTags::UI::WidgetStack::Frontend,
		LobbyScreenClass,
		[](EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*) {});
}

void UEMRLobbySessionSubsystem::SetState(ELobbySessionState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	CurrentState = NewState;
	OnLobbySessionStateChanged.Broadcast(CurrentState);
}


FName UEMRLobbySessionSubsystem::GetLobbySessionName() const
{
        const FName BaseName = LobbySessionName.IsNone() ? NAME_GameSession : LobbySessionName;
#if WITH_EDITOR
        if (UWorld* World = GetWorld())
        {
                if (World->WorldType == EWorldType::PIE && GEngine)
                {
                        if (const FWorldContext* Context = GEngine->GetWorldContextFromWorld(World))
                        {
                                return FName(*FString::Printf(TEXT("%s_PIE_%d"), *BaseName.ToString(), Context->PIEInstance));
                        }
                }
        }
#endif
        return BaseName;
}

FName UEMRLobbySessionSubsystem::GetLobbyMapName() const
{
	if (!LobbyMapName.IsNone())
	{
		return LobbyMapName;
	}

	return FName(TEXT("/Game/EmergencyRoom/Maps/NewLobbyMap"));
}

FName UEMRLobbySessionSubsystem::GetFrontendMapName() const
{
	if (!FrontendMapName.IsNone())
	{
		return FrontendMapName;
	}

	return FName(TEXT("/Game/EmergencyRoom/Maps/FrontEndTestMap"));
}

int32 UEMRLobbySessionSubsystem::GetPublicConnections() const
{
	return DefaultPublicConnections > 0 ? DefaultPublicConnections : 8;
}

void UEMRLobbySessionSubsystem::ReturnToFrontend(APlayerController* OwningPC)
{
	UE_LOG(LogTemp, Log, TEXT("[LobbySession] ReturnToFrontend called. OwningPC=%s World=%s"),
		*GetNameSafe(OwningPC),
		*GetNameSafe(GetWorld()));

	ResetLocalSessionFlowState(TEXT("ReturnToFrontend"));

	PendingReturnPlayerController = OwningPC;
	bPendingReturnToFrontend = true;

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (!SessionInterface.IsValid() || SessionInterface->GetNamedSession(GetLobbySessionName()) == nullptr)
	{
		UE_LOG(LogTemp, Log, TEXT("[LobbySession] ReturnToFrontend no active session; traveling to frontend."));
		TravelToFrontend(OwningPC);
		bPendingReturnToFrontend = false;
		PendingReturnPlayerController.Reset();
		SetState(ELobbySessionState::Idle);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[LobbySession] ReturnToFrontend destroying session before travel."));
	DestroySessionInternal();
}

void UEMRLobbySessionSubsystem::TravelToFrontend(APlayerController* OwningPC)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySession] TravelToFrontend failed: World is null."));
		return;
	}

	const FName FrontendMap = GetFrontendMapName();
	if (FrontendMap.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySession] TravelToFrontend failed: FrontendMapName is None."));
		return;
	}

	APlayerController* TravelController = OwningPC ? OwningPC : World->GetFirstPlayerController();
	if (TravelController && !TravelController->HasAuthority())
	{
		UE_LOG(LogTemp, Log, TEXT("[LobbySession] TravelToFrontend: ClientTravel to %s."), *FrontendMap.ToString());
		TravelController->ClientTravel(FrontendMap.ToString(), TRAVEL_Absolute, false);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[LobbySession] TravelToFrontend: OpenLevel %s."), *FrontendMap.ToString());
	UGameplayStatics::OpenLevel(World, FrontendMap);
}

void UEMRLobbySessionSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	(void)World;
	(void)NetDriver;

	const bool bLikelyActiveSession = CurrentState == ELobbySessionState::Joined
		|| CurrentState == ELobbySessionState::Hosting
		|| bPendingReturnToFrontend;
	if (!bLikelyActiveSession)
	{
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[TempFlowReset] Network failure detected. FailureType=%d Error=%s"),
		static_cast<int32>(FailureType),
		*ErrorString);
	ResetLocalSessionFlowState(TEXT("NetworkFailure"));
}

void UEMRLobbySessionSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
	(void)World;

	const bool bLikelyActiveSession = CurrentState == ELobbySessionState::Joined
		|| CurrentState == ELobbySessionState::Hosting
		|| bPendingReturnToFrontend;
	if (!bLikelyActiveSession)
	{
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[TempFlowReset] Travel failure detected. FailureType=%d Error=%s"),
		static_cast<int32>(FailureType),
		*ErrorString);
	ResetLocalSessionFlowState(TEXT("TravelFailure"));
}

void UEMRLobbySessionSubsystem::ResetLocalSessionFlowState(const TCHAR* Context)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[TempFlowReset] Begin local flow reset. Context=%s State=%d PendingReturn=%d"),
		Context ? Context : TEXT("Unknown"),
		static_cast<int32>(CurrentState),
		bPendingReturnToFrontend ? 1 : 0);

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TempFlowReset] Skip local flow reset: GameInstance is null."));
		return;
	}

	if (UEMRRunProgressionSubsystem* RunProgressionSubsystem = GI->GetSubsystem<UEMRRunProgressionSubsystem>())
	{
		RunProgressionSubsystem->ResetCachedState();
		UE_LOG(LogTemp, Warning, TEXT("[TempFlowReset] Run progression cache reset."));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[TempFlowReset] Run progression subsystem missing; cache reset skipped."));
	}

	if (UEMRGameplayTelemetrySubsystem* TelemetrySubsystem = GI->GetSubsystem<UEMRGameplayTelemetrySubsystem>())
	{
		TelemetrySubsystem->ResetRuntimeState();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[TempFlowReset] Telemetry subsystem missing; runtime reset skipped."));
	}
}
