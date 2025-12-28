
#include "UI/EMRGameplayWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/WidgetSwitcher.h"
#include "Framework/EMRNightShiftGameState.h"
#include "UI/Hub/EMRCommonHubNightShiftSelectionWidget.h"
#include "UI/Hub/DEPRECATEDEMRNightShiftSummaryWidget.h"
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

        BindToRunState();
        UpdateNightShiftWidgetsVisibility();
}


void UEMRGameplayWidget::NativeDestruct()
{
        UnbindFromRunState();

        Super::NativeDestruct();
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


void UEMRGameplayWidget::BindToRunState()
{
        if (UWorld* World = GetWorld())
        {
                CachedNightShiftGameState = World->GetGameState<AEMRNightShiftGameState>();
        }

        if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
        {
                if (!RunPhaseChangedHandle.IsValid())
                {
                        RunPhaseChangedHandle = RunGS->OnRunPhaseChanged().AddUObject(
                                this,
                                &ThisClass::HandleRunPhaseChanged);
                }
        }
}


void UEMRGameplayWidget::UnbindFromRunState()
{
        if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
        {
                if (RunPhaseChangedHandle.IsValid())
                {
                        RunGS->OnRunPhaseChanged().Remove(RunPhaseChangedHandle);
                        RunPhaseChangedHandle.Reset();
                }
        }

        CachedNightShiftGameState.Reset();
}


void UEMRGameplayWidget::HandleRunPhaseChanged(EER_RunPhase /*NewPhase*/, EER_RunPhase /*PreviousPhase*/)
{
        UpdateNightShiftWidgetsVisibility();
}


void UEMRGameplayWidget::UpdateNightShiftWidgetsVisibility()
{
        const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();

        const bool bIsInHub = RunGS && RunGS->GetRunPhase() == EER_RunPhase::Hub;
        const bool bBetweenNightShiftsInCycle = bIsInHub && RunGS->GetNightShiftIndexInCycle() > 0;

        if (Widget_NightShiftSelection)
        {
                Widget_NightShiftSelection->SetVisibility(bIsInHub ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }

        if (Widget_NightShiftSummary)
        {
                Widget_NightShiftSummary->SetVisibility(
                        bBetweenNightShiftsInCycle ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }

        UpdateInputStateForHub(bIsInHub);
}


void UEMRGameplayWidget::UpdateInputStateForHub(bool bIsInHub)
{
        if (APlayerController* PlayerController = GetOwningPlayer())
        {
                if (bIsInHub)
                {
                        if (UWidget* FocusWidget = GetHubWidgetToFocus())
                        {
                                FInputModeGameAndUI GameAndUIInputMode;
                                GameAndUIInputMode.SetHideCursorDuringCapture(false);
                                GameAndUIInputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
                                PlayerController->SetInputMode(GameAndUIInputMode);

                                FocusWidget->SetFocus();
                        }
                        else
                        {
                                SetFocusToGameAndUI();
                        }

                        PlayerController->SetShowMouseCursor(true);
                }
                else
                {
                        PlayerController->SetShowMouseCursor(false);
                        SetFocusToGameOnly();
                }
        }
}


UWidget* UEMRGameplayWidget::GetHubWidgetToFocus() const
{
        if (Widget_NightShiftSelection && Widget_NightShiftSelection->GetVisibility() == ESlateVisibility::Visible)
        {
                return Widget_NightShiftSelection;
        }

        if (Widget_NightShiftSummary && Widget_NightShiftSummary->GetVisibility() == ESlateVisibility::Visible)
        {
                return Widget_NightShiftSummary;
        }

        return nullptr;
}
