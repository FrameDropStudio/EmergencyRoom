
#include "Widgets/EMRGameplayWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "EMRAbilityListViewWidget.h"
#include "EMRGameplayMenuWidget.h"
#include "EMRHUDResourceBarWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/WidgetSwitcher.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "GAS/Attributes/MobaAttributeSet.h"
#include "Shop/EMRShopWidget.h"


void UEMRGameplayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	OwnerAbilitySystemComponent = Cast<UEMRAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwningPlayerPawn()));
	if (!IsValid(OwnerAbilitySystemComponent)) { return; }
	
	if (OwnerAbilitySystemComponent->GetClass()->ImplementsInterface(UEMRAbilityInterface::StaticClass()))
	{
		const IEMRAbilityInterface* OwnerAbilityInterface = Cast<IEMRAbilityInterface>(OwnerAbilitySystemComponent);
		if (!OwnerAbilityInterface) { return; }

		ConfigureAbilities(OwnerAbilityInterface->GetMainAbilities());
	}

	GetOwningPlayer()->SetShowMouseCursor(false);
	SetFocusToGameOnly();
	
	if (Widget_HealthBar)
	{
		Widget_HealthBar->InitializeAndBindToAttributes(OwnerAbilitySystemComponent, UMobaAttributeSet::GetHealthAttribute(), UMobaAttributeSet::GetMaxHealthAttribute());
		Widget_ManaBar->InitializeAndBindToAttributes(OwnerAbilitySystemComponent, UMobaAttributeSet::GetManaAttribute(), UMobaAttributeSet::GetMaxManaAttribute());
	}

	if (Widget_Shop)
	{
		FWidgetTransform ShopTransform;
		ShopTransform.Scale = FVector2D::ZeroVector;
		Widget_Shop->SetRenderTransform(ShopTransform);

		Widget_Shop->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (Widget_GameplayMenu)
	{
		Widget_GameplayMenu->GetResumeButtonClickedEventDelegate().AddDynamic(this, &ThisClass::ToggleGameplayMenu);
	}
}




void UEMRGameplayWidget::ConfigureAbilities(const TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>>& MainAbilities)
{
	ListView_Abilities->ConfigureAbilities(MainAbilities);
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


void UEMRGameplayWidget::SetGameplayMenuTitle(const FString& NewTitle)
{
	if (!Widget_GameplayMenu) { return; }
	
	Widget_GameplayMenu->SetTitleText(NewTitle);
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
