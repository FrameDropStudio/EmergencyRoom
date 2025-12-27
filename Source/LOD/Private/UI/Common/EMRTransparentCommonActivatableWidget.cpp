#include "UI/Common/EMRTransparentCommonActivatableWidget.h"

#include "GameFramework/PlayerController.h"
#include "UI/Common/EMRPreferredFocusWidgetInterface.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRTransparentCommonActivatableWidget::SetFocusTargetWidget(UWidget* InFocusTargetWidget)
{
	FocusTargetWidget = InFocusTargetWidget;
}


UWidget* UEMRTransparentCommonActivatableWidget::GetFocusTargetWidget() const
{
	return FocusTargetWidget.Get();
}


void UEMRTransparentCommonActivatableWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	ApplyFocusToTarget();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		bWasIgnoringLookInput = PlayerController->IsLookInputIgnored();
		PlayerController->SetIgnoreLookInput(true);
	}
}


void UEMRTransparentCommonActivatableWidget::NativeOnDeactivated()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (PlayerController)
	{
		PlayerController->SetIgnoreLookInput(bWasIgnoringLookInput);
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->SetShowMouseCursor(false);
	}

	OnTransparentWidgetDeactivated.Broadcast();

	Super::NativeOnDeactivated();
}

UWidget* UEMRTransparentCommonActivatableWidget::ResolvePreferredFocusWidget() const
{
	UWidget* TargetWidget = FocusTargetWidget.Get();
	if (!TargetWidget)
	{
		return nullptr;
	}

	if (TargetWidget->Implements<UEMRPreferredFocusWidgetInterface>())
	{
		return IEMRPreferredFocusWidgetInterface::Execute_GetPreferredFocusWidget(TargetWidget);
	}

	return TargetWidget;
}

void UEMRTransparentCommonActivatableWidget::ApplyFocusToTarget()
{
	UWidget* PreferredWidget = ResolvePreferredFocusWidget();
	if (!PreferredWidget)
	{
		return;
	}

	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetWidgetToFocus(PreferredWidget->TakeWidget());

	PlayerController->SetInputMode(InputMode);
	PlayerController->SetShowMouseCursor(true);
	PreferredWidget->SetFocus();
}
