#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h"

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
