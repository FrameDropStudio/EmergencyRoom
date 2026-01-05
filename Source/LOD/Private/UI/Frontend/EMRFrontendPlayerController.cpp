

#include "UI/Frontend/EMRFrontendPlayerController.h"

#include "Camera/CameraActor.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Framework/EMRFrontendGameState.h"
#include "Kismet/GameplayStatics.h"
#include "LocalizationLibrary.h"
#include "Subsystems/EMRLobbyInviteCodeSubsystem.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "UI/Frontend/Utils/EMRFrontendEnumTypes.h"


void AEMRFrontendPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	TArray<AActor*> FoundCameras;
	UGameplayStatics::GetAllActorsOfClassWithTag(this, ACameraActor::StaticClass(), FName("Default"), FoundCameras);

	if (!FoundCameras.IsEmpty())
	{
		SetViewTarget(FoundCameras[0]);
	}
	
	UEMRGameUserSettings* GameUserSettings = UEMRGameUserSettings::Get();
	if (!GameUserSettings) return;
	
	if (GameUserSettings->GetLastCPUBenchmarkResult() == -1.f || GameUserSettings->GetLastGPUBenchmarkResult() == -1.f) // -1.f means no hardwarebenchmark has been run before
	{
		GameUserSettings->RunHardwareBenchmark();
		GameUserSettings->ApplyHardwareBenchmarkResults();
	}
}

void AEMRFrontendPlayerController::ToggleLobbyReady()
{
	AEMRPlayerState* EMRPlayerState = GetPlayerState<AEMRPlayerState>();
	if (!EMRPlayerState)
	{
		return;
	}

	EMRPlayerState->SetLobbyReady(!EMRPlayerState->IsLobbyReady());
}

void AEMRFrontendPlayerController::RequestJoinLobbyByInviteCode(const FString& Code)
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

void AEMRFrontendPlayerController::RequestRegenerateLobbyInviteCode()
{
	Server_RegenerateLobbyInviteCode();
}

void AEMRFrontendPlayerController::Server_RegenerateLobbyInviteCode_Implementation()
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
		UE_LOG(LogTemp, Warning, TEXT("[FrontendPlayerController] Failed to update invite code in session."));
		return;
	}

	if (AEMRFrontendGameState* FrontendGameState = GetWorld() ? GetWorld()->GetGameState<AEMRFrontendGameState>() : nullptr)
	{
		FrontendGameState->SetLobbyInviteCode(NewCode);
	}
}

void AEMRFrontendPlayerController::HandleInviteJoinResult(ELobbyInviteJoinResult Result)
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
			[](EConfirmScreenButtonType) {});
	}
}
