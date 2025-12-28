
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Framework/EMRNightShiftGameState.h"
#include "EMRGameplayWidget.generated.h"


class UCanvasPanel;
class UWidgetSwitcher;
class UEMRShopWidget;
class UEMRNightShiftStatusWidget;
class UEMRCommonHubNightShiftSelectionWidget;
class UDEPRECATEDEMRNightShiftSummaryWidget;
class AEMRNightShiftGameState;

UCLASS()
class UEMRGameplayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
        virtual void NativeConstruct() override;
        virtual void NativeDestruct() override;
        void ToggleShopVisibility();

	
private:
	void OpenShop();
    void CloseShop();

    void BindToRunState();
    void UnbindFromRunState();
    void HandleRunPhaseChanged(EER_RunPhase /*NewPhase*/, EER_RunPhase /*PreviousPhase*/);
    void UpdateNightShiftWidgetsVisibility();
	
        void SetOwningPawnInputEnabled(bool bIsPawnInputEnabled);
        void SetFocusToGameAndUI();
        void SetFocusToGameOnly();
        void UpdateInputStateForHub(bool bIsInHub);
        UWidget* GetHubWidgetToFocus() const;
	

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRShopWidget> Widget_Shop;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRNightShiftStatusWidget> Widget_NightShiftStatus;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRCommonHubNightShiftSelectionWidget> Widget_NightShiftSelection;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UDEPRECATEDEMRNightShiftSummaryWidget> Widget_NightShiftSummary;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> ShopPopupAnimation;

    TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
    FDelegateHandle RunPhaseChangedHandle;
};
