
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRGameplayWidget.generated.h"


class UCanvasPanel;
class UWidgetSwitcher;
class UEMRShopWidget;
class UEMRNightShiftStatusWidget;

UCLASS()
class UEMRGameplayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	void ToggleShopVisibility();

	
private:
	void OpenShop();
	void CloseShop();
	
	void SetOwningPawnInputEnabled(bool bIsPawnInputEnabled);
	void SetFocusToGameAndUI();
	void SetFocusToGameOnly();
	

        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UEMRShopWidget> Widget_Shop;

        UPROPERTY(meta = (BindWidgetOptional))
        TObjectPtr<UEMRNightShiftStatusWidget> Widget_NightShiftStatus;
	
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> ShopPopupAnimation;
};
