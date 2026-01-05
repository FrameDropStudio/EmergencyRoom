#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h"

#include "CommonTextBlock.h"
#include "Components/EditableTextBox.h"
#include "Framework/EMRLobbyGameState.h"
#include "GAS/EMRTags.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"
#include "Subsystems/EMRLobbySessionSubsystem.h"
#include "Subsystems/EMRLobbyCharacterSelectionSubsystem.h"


UEMRFrontendLobbyScreenWidget::UEMRFrontendLobbyScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SocialsScreenStackTag = EMRTags::UI::WidgetStack::Frontend;
	CharactersScreenStackTag = EMRTags::UI::WidgetStack::Frontend;
}


void UEMRFrontendLobbyScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (CommonButton_InviteFriends)
	{
		CommonButton_InviteFriends->OnClicked().RemoveAll(this);
		CommonButton_InviteFriends->OnClicked().AddUObject(this, &ThisClass::HandleSocialsButtonClicked);
	}

	if (CommonButton_Characters)
	{
		CommonButton_Characters->OnClicked().RemoveAll(this);
		CommonButton_Characters->OnClicked().AddUObject(this, &ThisClass::HandleCharactersButtonClicked);
	}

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

	if (CommonButton_BackToMenu)
	{
		CommonButton_BackToMenu->OnClicked().RemoveAll(this);
		CommonButton_BackToMenu->OnClicked().AddUObject(this, &ThisClass::HandleBackToMenuClicked);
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

	if (UEMRLobbyCharacterSelectionSubsystem* SelectionSubsystem = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UEMRLobbyCharacterSelectionSubsystem>() : nullptr)
	{
		SelectionSubsystem->ApplySavedSelectionToPlayerState();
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

	if (LastPushedSocialsWidget.IsValid())
	{
		UEMRFrontendCommonActivatableWidgetBase* ExistingWidget = LastPushedSocialsWidget.Get();
		if (ExistingWidget->IsActivated())
		{
			UIManagerSubsystem->RemoveWidgetFromStack(SocialsScreenStackTag, ExistingWidget);
			LastPushedSocialsWidget = nullptr;
			return;
		}

		LastPushedSocialsWidget = nullptr;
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

void UEMRFrontendLobbyScreenWidget::HandleCharactersButtonClicked()
{
	if (CharactersScreenWidgetClass.IsNull())
	{
		return;
	}

	UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this);
	if (!UIManagerSubsystem)
	{
		return;
	}

	if (LastPushedCharactersWidget.IsValid())
	{
		UEMRFrontendCommonActivatableWidgetBase* ExistingWidget = LastPushedCharactersWidget.Get();
		if (ExistingWidget->IsActivated())
		{
			UIManagerSubsystem->RemoveWidgetFromStack(CharactersScreenStackTag, ExistingWidget);
			LastPushedCharactersWidget = nullptr;
			return;
		}

		LastPushedCharactersWidget = nullptr;
	}

	UIManagerSubsystem->PushSoftWidgetToStackAsync(
		CharactersScreenStackTag,
		CharactersScreenWidgetClass,
		[this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
		{
			if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
			{
				LastPushedCharactersWidget = PushedWidget;
			}
		});
}

void UEMRFrontendLobbyScreenWidget::HandleReadyButtonClicked()
{
	if (AEMRFrontendLobbyPlayerController* FrontendPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		FrontendPlayerController->ToggleLobbyReady();
	}
}

void UEMRFrontendLobbyScreenWidget::HandleValidateInviteCodeClicked()
{
	if (!EditableTextBox_InviteCode)
	{
		return;
	}

	const FString Code = EditableTextBox_InviteCode->GetText().ToString();
	if (AEMRFrontendLobbyPlayerController* FrontendPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		FrontendPlayerController->RequestJoinLobbyByInviteCode(Code);
	}
}

void UEMRFrontendLobbyScreenWidget::HandleRegenerateInviteCodeClicked()
{
	if (AEMRFrontendLobbyPlayerController* FrontendPlayerController = GetOwningPlayer<AEMRFrontendLobbyPlayerController>())
	{
		FrontendPlayerController->RequestRegenerateLobbyInviteCode();
	}
}

void UEMRFrontendLobbyScreenWidget::HandleBackToMenuClicked()
{
	if (UEMRLobbySessionSubsystem* LobbySessionSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbySessionSubsystem>() : nullptr)
	{
		LobbySessionSubsystem->ReturnToFrontend(GetOwningPlayer());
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
