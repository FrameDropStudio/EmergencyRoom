
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRGameplayWidget.generated.h"


class UCanvasPanel;
class UWidgetSwitcher;
class UEMRShopWidget;

UCLASS()
class UEMRGameplayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	void ToggleShopVisibility();
	
	void ShowGameplayMenu();

	UFUNCTION()
	void ToggleGameplayMenu();
	
private:
	void OpenShop();
	void CloseShop();
	
	void SetOwningPawnInputEnabled(bool bIsPawnInputEnabled);
	void SetFocusToGameAndUI();
	void SetFocusToGameOnly();
	

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRShopWidget> Widget_Shop;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WidgetSwitcher_Main;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> RootPanel_GameplayWidget;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> RootPanel_GameplayMenuWidget;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> ShopPopupAnimation;
};
