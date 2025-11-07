
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "EMRGameplayWidget.generated.h"


class UEMRCrosshairWidget;
class UCanvasPanel;
class UWidgetSwitcher;
class UEMRGameplayMenuWidget;
class UEMRMatchStatsWidget;
class UEMRSkeletalMeshSceneCaptureWidget;
class UEMRInventoryWidget;
class UEMRShopWidget;
class UEMRPlayerStatWidget;
class UEMRAbilityListViewWidget;
class UGameplayAbility;
class UEMRAbilitySystemComponent;
class UEMRHUDResourceBarWidget;

UCLASS()
class UEMRGameplayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	void ToggleShopVisibility();
	
	void ShowGameplayMenu();
	void SetGameplayMenuTitle(const FString& NewTitle);

	UFUNCTION()
	void ToggleGameplayMenu();
	
private:
	void ConfigureAbilities(const TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>>& MainAbilities);
	
	void OpenShop();
	void CloseShop();
	
	void SetOwningPawnInputEnabled(bool bIsPawnInputEnabled);
	void SetFocusToGameAndUI();
	void SetFocusToGameOnly();
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRHUDResourceBarWidget> Widget_HealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRHUDResourceBarWidget> Widget_ManaBar;
	

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_AttackDamageStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_AbilityPowerStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_AttackSpeedStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_ArmorStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_MagicResistanceStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_MoveSpeedStat;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_CooldownReductionStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_ExperienceStat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPlayerStatWidget> Widget_GoldStat;

	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRAbilityListViewWidget> ListView_Abilities;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRShopWidget> Widget_Shop;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRInventoryWidget> Widget_Inventory;

	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRSkeletalMeshSceneCaptureWidget> Widget_HeroPortrait;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRCrosshairWidget> Widget_Crosshair;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRMatchStatsWidget> Widget_MatchStats;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRGameplayMenuWidget> Widget_GameplayMenu;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WidgetSwitcher_Main;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> RootPanel_GameplayWidget;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> RootPanel_GameplayMenuWidget;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> ShopPopupAnimation;

	UPROPERTY()
	TObjectPtr<UEMRAbilitySystemComponent> OwnerAbilitySystemComponent;
};
