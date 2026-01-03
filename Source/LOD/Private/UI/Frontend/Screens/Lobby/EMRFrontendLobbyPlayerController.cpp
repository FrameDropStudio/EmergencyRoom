// 


#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"

#include "Camera/CameraActor.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Framework/EMRLobbyGameState.h"
#include "Kismet/GameplayStatics.h"
#include "LocalizationLibrary.h"
#include "Subsystems/EMRLobbyInviteCodeSubsystem.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Utils/EMRFrontendEnumTypes.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void AEMRFrontendLobbyPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	

}


void AEMRFrontendLobbyPlayerController::AcknowledgePossession(class APawn* P)
{
	Super::AcknowledgePossession(P);
	

}

void AEMRFrontendLobbyPlayerController::ToggleLobbyReady()
{
	AEMRPlayerState* EMRPlayerState = GetPlayerState<AEMRPlayerState>();
	if (!EMRPlayerState)
	{
		return;
	}

	EMRPlayerState->SetLobbyReady(!EMRPlayerState->IsLobbyReady());
}

void AEMRFrontendLobbyPlayerController::RequestJoinLobbyByInviteCode(const FString& Code)
{
	if (UEMRLobbyInviteCodeSubsystem* InviteCodeSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbyInviteCodeSubsystem>() : nullptr)
	{
		InviteCodeSubsystem->OnInviteJoinResult.RemoveAll(this);
		InviteCodeSubsystem->OnInviteJoinResult.AddUObject(this, &ThisClass::HandleInviteJoinResult);
		InviteCodeSubsystem->FindAndJoinSessionByInviteCode(Code, this);
		return;
	}

	HandleInviteJoinResult(ELobbyInviteJoinResult::SearchFailed);
}

void AEMRFrontendLobbyPlayerController::RequestRegenerateLobbyInviteCode()
{
	Server_RegenerateLobbyInviteCode();
}

void AEMRFrontendLobbyPlayerController::Server_RegenerateLobbyInviteCode_Implementation()
{
	if (!IsLocalController())
	{
		return;
	}

	UEMRLobbyInviteCodeSubsystem* InviteCodeSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbyInviteCodeSubsystem>() : nullptr;
	if (!InviteCodeSubsystem)
	{
		return;
	}

	const FString NewCode = InviteCodeSubsystem->GenerateInviteCode();
	if (NewCode.IsEmpty())
	{
		return;
	}

	if (!InviteCodeSubsystem->UpdateSessionInviteCode(NewCode))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbyPlayerController] Failed to update invite code in session."));
		return;
	}

	if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
	{
		LobbyGameState->SetLobbyInviteCode(NewCode);
	}
}

void AEMRFrontendLobbyPlayerController::HandleInviteJoinResult(ELobbyInviteJoinResult Result)
{
	if (Result == ELobbyInviteJoinResult::Success)
	{
		return;
	}

	if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
	{
		UIManagerSubsystem->PushConfirmScreenToModalStackAsync(
			EConfirmScreenType::Ok,
			FText::GetEmpty(),
			GetLocalizedText(UIStringTableId, "UI.Confirm.Message.LobbyCodeNotFound"),
			[](EConfirmScreenButtonType ClickedButtonType) {});
	}
}
