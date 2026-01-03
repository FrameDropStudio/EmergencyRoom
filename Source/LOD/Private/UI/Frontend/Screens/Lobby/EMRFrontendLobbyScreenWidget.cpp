#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h"

#include "CommonTextBlock.h"
#include "Components/EditableTextBox.h"
#include "Framework/EMRLobbyGameState.h"
#include "GAS/EMRTags.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"


UEMRFrontendLobbyScreenWidget::UEMRFrontendLobbyScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SocialsScreenStackTag = EMRTags::UI::WidgetStack::Frontend;
}


void UEMRFrontendLobbyScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (CommonButton_Ready)
	{
		CommonButton_Ready->OnClicked().RemoveAll(this);
		CommonButton_Ready->OnClicked().AddUObject(this, &ThisClass::HandleReadyButtonClicked);
	}

	if (CommonButton_ValidateInviteCode)
	{
		CommonButton_ValidateInviteCode->OnClicked().RemoveAll(this);
		CommonButton_ValidateInviteCode->OnClicked().AddUObject(this, &ThisClass::HandleValidateInviteCodeClicked);
	}

	if (CommonButton_RegenerateInviteCode)
	{
		CommonButton_RegenerateInviteCode->OnClicked().RemoveAll(this);
		CommonButton_RegenerateInviteCode->OnClicked().AddUObject(this, &ThisClass::HandleRegenerateInviteCodeClicked);
	}

	if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
	{
		LobbyGameState->OnLobbyInviteCodeChanged.AddUObject(this, &ThisClass::RefreshInviteCodeDisplay);
		RefreshInviteCodeDisplay(LobbyGameState->GetLobbyInviteCode());
	}

	if (CommonButton_RegenerateInviteCode)
	{
		const bool bIsHost = GetOwningPlayer() && GetOwningPlayer()->HasAuthority();
		CommonButton_RegenerateInviteCode->SetIsEnabled(bIsHost);
	}
}


void UEMRFrontendLobbyScreenWidget::HandleSocialsButtonClicked()
{
	if (SocialsScreenWidgetClass.IsNull())
	{
		return;
	}

	UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this);
	if (!UIManagerSubsystem)
	{
		return;
	}

	UIManagerSubsystem->PushSoftWidgetToStackAsync(
		SocialsScreenStackTag,
		SocialsScreenWidgetClass,
		[this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
		{
			if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
			{
				LastPushedSocialsWidget = PushedWidget;
				OnSocialsWidgetPushed.Broadcast(PushedWidget);
			}
		});
}

void UEMRFrontendLobbyScreenWidget::HandleReadyButtonClicked()
{
	if (AEMRFrontendLobbyPlayerController* LobbyPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		LobbyPlayerController->ToggleLobbyReady();
	}
}

void UEMRFrontendLobbyScreenWidget::HandleValidateInviteCodeClicked()
{
	if (!EditableTextBox_InviteCode)
	{
		return;
	}

	const FString Code = EditableTextBox_InviteCode->GetText().ToString();
	if (AEMRFrontendLobbyPlayerController* LobbyPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		LobbyPlayerController->RequestJoinLobbyByInviteCode(Code);
	}
}

void UEMRFrontendLobbyScreenWidget::HandleRegenerateInviteCodeClicked()
{
	if (AEMRFrontendLobbyPlayerController* LobbyPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		LobbyPlayerController->RequestRegenerateLobbyInviteCode();
	}
}

void UEMRFrontendLobbyScreenWidget::RefreshInviteCodeDisplay(const FString& NewCode)
{
	if (!CommonTextBlock_InviteCode)
	{
		return;
	}

	CommonTextBlock_InviteCode->SetText(FText::FromString(NewCode));
}
