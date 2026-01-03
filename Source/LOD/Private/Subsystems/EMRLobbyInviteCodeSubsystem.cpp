#include "Subsystems/EMRLobbyInviteCodeSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemUtils.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"

const FName UEMRLobbyInviteCodeSubsystem::LobbyInviteCodeSessionKey(TEXT("LobbyInviteCode"));

FString UEMRLobbyInviteCodeSubsystem::GenerateInviteCode(int32 Length) const
{
	const int32 ClampedLength = FMath::Clamp(Length, 1, 5);
	FString Result;
	Result.Reserve(ClampedLength);

	for (int32 Index = 0; Index < ClampedLength; ++Index)
	{
		const int32 Digit = FMath::RandRange(0, 9);
		Result.AppendChar(static_cast<TCHAR>(TEXT('0') + Digit));
	}

	return Result;
}

bool UEMRLobbyInviteCodeSubsystem::IsInviteCodeValid(const FString& Code) const
{
	const int32 CodeLength = Code.Len();
	if (CodeLength <= 0 || CodeLength > 5)
	{
		return false;
	}

	for (int32 Index = 0; Index < CodeLength; ++Index)
	{
		if (!FChar::IsDigit(Code[Index]))
		{
			return false;
		}
	}

	return true;
}

bool UEMRLobbyInviteCodeSubsystem::UpdateSessionInviteCode(const FString& Code)
{
	if (!IsInviteCodeValid(Code))
	{
		return false;
	}

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		return false;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		return false;
	}

	FOnlineSessionSettings* SessionSettings = SessionInterface->GetSessionSettings(GetLobbySessionName());
	if (!SessionSettings)
	{
		return false;
	}

	SessionSettings->Set(LobbyInviteCodeSessionKey, Code, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	return SessionInterface->UpdateSession(GetLobbySessionName(), *SessionSettings, true);
}

void UEMRLobbyInviteCodeSubsystem::FindAndJoinSessionByInviteCode(const FString& Code, APlayerController* PlayerController)
{
	PendingJoinPlayerController = PlayerController;
	PendingInviteCode = Code;

	if (!IsInviteCodeValid(Code))
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::InvalidCode);
		return;
	}

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
		return;
	}

	if (SessionInterface->GetNamedSession(GetLobbySessionName()) != nullptr)
	{
		DestroySessionCompleteHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleDestroySessionComplete));

		if (!SessionInterface->DestroySession(GetLobbySessionName()))
		{
			SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
			OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		}

		return;
	}

	StartFindSessions(Code, PlayerController);
}

void UEMRLobbyInviteCodeSubsystem::StartFindSessions(const FString& Code, APlayerController* PlayerController)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
		return;
	}

	if (InviteCodeSearch.IsValid())
	{
		SessionInterface->CancelFindSessions();
		InviteCodeSearch.Reset();
	}

	InviteCodeSearch = MakeShared<FOnlineSessionSearch>();
	InviteCodeSearch->MaxSearchResults = 50;

	const FName SubsystemName = Subsystem->GetSubsystemName();
	const FName NullSubsystemName(TEXT("NULL"));
	const FName LanSubsystemName(TEXT("LAN"));
	InviteCodeSearch->bIsLanQuery = (SubsystemName == NAME_None || SubsystemName == NullSubsystemName || SubsystemName == LanSubsystemName);
	InviteCodeSearch->QuerySettings.Set(LobbyInviteCodeSessionKey, Code, EOnlineComparisonOp::Equals);

	FindSessionsCompleteHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &ThisClass::HandleFindSessionsComplete));

	const int32 LocalUserNum = PlayerController && PlayerController->GetLocalPlayer()
		? PlayerController->GetLocalPlayer()->GetControllerId()
		: 0;

	if (!SessionInterface->FindSessions(LocalUserNum, InviteCodeSearch.ToSharedRef()))
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
	}
}

void UEMRLobbyInviteCodeSubsystem::HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
	}

	if (!bWasSuccessful)
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		return;
	}

	StartFindSessions(PendingInviteCode, PendingJoinPlayerController.Get());
}

void UEMRLobbyInviteCodeSubsystem::HandleFindSessionsComplete(bool bWasSuccessful)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
	}

	if (!bWasSuccessful || !InviteCodeSearch.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::SearchFailed);
		InviteCodeSearch.Reset();
		return;
	}

	FOnlineSessionSearchResult FoundResult;
	for (const FOnlineSessionSearchResult& Result : InviteCodeSearch->SearchResults)
	{
		FString FoundCode;
		if (Result.Session.SessionSettings.Get(LobbyInviteCodeSessionKey, FoundCode) && FoundCode == PendingInviteCode)
		{
			FoundResult = Result;
			break;
		}
	}

	if (!FoundResult.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::NotFound);
		InviteCodeSearch.Reset();
		return;
	}

	if (!SessionInterface.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		InviteCodeSearch.Reset();
		return;
	}

	JoinSessionCompleteHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleJoinSessionComplete));

	const int32 LocalUserNum = PendingJoinPlayerController.IsValid() && PendingJoinPlayerController->GetLocalPlayer()
		? PendingJoinPlayerController->GetLocalPlayer()->GetControllerId()
		: 0;

	if (!SessionInterface->JoinSession(LocalUserNum, GetLobbySessionName(), FoundResult))
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		InviteCodeSearch.Reset();
	}
}

void UEMRLobbyInviteCodeSubsystem::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineSessionPtr SessionInterface = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
	}

	InviteCodeSearch.Reset();

	if (Result != EOnJoinSessionCompleteResult::Success || !SessionInterface.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		return;
	}

	FString ConnectString;
	if (!SessionInterface->GetResolvedConnectString(SessionName, ConnectString) || !PendingJoinPlayerController.IsValid())
	{
		OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::JoinFailed);
		return;
	}

	PendingJoinPlayerController->ClientTravel(ConnectString, TRAVEL_Absolute, true, FGuid());
	OnInviteJoinResult.Broadcast(ELobbyInviteJoinResult::Success);
}

FName UEMRLobbyInviteCodeSubsystem::GetLobbySessionName() const
{
	return LobbySessionName.IsNone() ? NAME_GameSession : LobbySessionName;
}
