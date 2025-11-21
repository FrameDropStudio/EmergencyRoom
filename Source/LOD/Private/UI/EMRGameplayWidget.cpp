
#include "UI/EMRGameplayWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/WidgetSwitcher.h"
#include "UI/Shop/EMRShopWidget.h"



void UEMRGameplayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	GetOwningPlayer()->SetShowMouseCursor(false);
	SetFocusToGameOnly();
	
	
	if (Widget_Shop)
	{
		FWidgetTransform ShopTransform;
		ShopTransform.Scale = FVector2D::ZeroVector;
		Widget_Shop->SetRenderTransform(ShopTransform);

		Widget_Shop->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}


void UEMRGameplayWidget::ToggleShopVisibility()
{
	if (Widget_Shop->GetVisibility() == ESlateVisibility::HitTestInvisible)
	{
		OpenShop();
	}
	else
	{
		CloseShop();
	}
}


void UEMRGameplayWidget::ToggleGameplayMenu()
{
	if (!WidgetSwitcher_Main || !RootPanel_GameplayMenuWidget || !RootPanel_GameplayWidget) { return; }

	if (WidgetSwitcher_Main->GetActiveWidget() == RootPanel_GameplayMenuWidget)
	{
		WidgetSwitcher_Main->SetActiveWidget(RootPanel_GameplayWidget);
		SetOwningPawnInputEnabled(true);
		GetOwningPlayer()->SetShowMouseCursor(false);
		SetFocusToGameOnly();
	}
	else
	{
		ShowGameplayMenu();
	}
}


void UEMRGameplayWidget::ShowGameplayMenu()
{
	if (!WidgetSwitcher_Main || !RootPanel_GameplayMenuWidget) { return; }
	
	WidgetSwitcher_Main->SetActiveWidget(RootPanel_GameplayMenuWidget);
	SetOwningPawnInputEnabled(false);
	GetOwningPlayer()->SetShowMouseCursor(true);
	SetFocusToGameAndUI();
}



void UEMRGameplayWidget::OpenShop()
{
	Widget_Shop->SetVisibility(ESlateVisibility::Visible);
	PlayAnimationForward(ShopPopupAnimation);
	GetOwningPlayer()->SetShowMouseCursor(true);
	SetFocusToGameAndUI();

	Widget_Shop->SetFocus();
}



void UEMRGameplayWidget::CloseShop()
{
	PlayAnimationReverse(ShopPopupAnimation);
	Widget_Shop->SetVisibility(ESlateVisibility::HitTestInvisible);
	GetOwningPlayer()->SetShowMouseCursor(false);
	SetFocusToGameOnly();
}



void UEMRGameplayWidget::SetOwningPawnInputEnabled(bool bIsPawnInputEnabled)
{
	if (bIsPawnInputEnabled)
	{
		GetOwningPlayerPawn()->EnableInput(GetOwningPlayer());
	}
	else
	{
		GetOwningPlayerPawn()->DisableInput(GetOwningPlayer());
	}
}



void UEMRGameplayWidget::SetFocusToGameAndUI()
{
	FInputModeGameAndUI GameAndUIInputMode;
	GameAndUIInputMode.SetHideCursorDuringCapture(false);
	
	GetOwningPlayer()->SetInputMode(GameAndUIInputMode);
}



void UEMRGameplayWidget::SetFocusToGameOnly()
{
	FInputModeGameOnly GameOnlyInputMode;

	GetOwningPlayer()->SetInputMode(GameOnlyInputMode);
}
