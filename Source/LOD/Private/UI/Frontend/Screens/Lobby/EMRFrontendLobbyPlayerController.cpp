// 


#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"

#include "Camera/CameraActor.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Framework/EMRLobbyGameMode.h"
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

        if (IsLocalController())
        {
                TArray<AActor*> FoundCameras;
                UGameplayStatics::GetAllActorsOfClassWithTag(this, ACameraActor::StaticClass(), FName("Default"), FoundCameras);
                if (!FoundCameras.IsEmpty())
                {
                        SetViewTarget(FoundCameras[0]);
                }
        }
	
	

}


void AEMRFrontendLobbyPlayerController::AcknowledgePossession(class APawn* P)
{
        Super::AcknowledgePossession(P);

        if (IsLocalController())
        {
                TArray<AActor*> FoundCameras;
                UGameplayStatics::GetAllActorsOfClassWithTag(this, ACameraActor::StaticClass(), FName("Default"), FoundCameras);
                if (!FoundCameras.IsEmpty())
                {
                        SetViewTarget(FoundCameras[0]);
                }
        }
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

void AEMRFrontendLobbyPlayerController::RequestStartGame()
{
	Server_RequestStartGame();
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

void AEMRFrontendLobbyPlayerController::Server_RequestStartGame_Implementation()
{
	if (!HasAuthority() || !IsLocalController())
	{
		return;
	}

	if (AEMRLobbyGameMode* LobbyGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AEMRLobbyGameMode>() : nullptr)
	{
		LobbyGameMode->StartLobbyGame();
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
	const FString MessageKey = [Result]()
	{
		switch (Result)
		{
		case ELobbyInviteJoinResult::InvalidCode:
			return FString(TEXT("UI.Confirm.Message.LobbyCodeInvalid"));
		case ELobbyInviteJoinResult::SearchFailed:
			return FString(TEXT("UI.Confirm.Message.LobbyCodeSearchFailed"));
		case ELobbyInviteJoinResult::LobbyFull:
			return FString(TEXT("UI.Confirm.Message.LobbyFull"));
		case ELobbyInviteJoinResult::JoinFailed:
			return FString(TEXT("UI.Confirm.Message.LobbyCodeJoinFailed"));
		case ELobbyInviteJoinResult::NotFound:
		default:
			return FString(TEXT("UI.Confirm.Message.LobbyCodeNotFound"));
		}
		}();

		UIManagerSubsystem->PushConfirmScreenToModalStackAsync(
			EConfirmScreenType::Ok,
			FText::GetEmpty(),
			GetLocalizedText(UIStringTableId, MessageKey),
			[](EConfirmScreenButtonType ClickedButtonType) {});
	}
}
