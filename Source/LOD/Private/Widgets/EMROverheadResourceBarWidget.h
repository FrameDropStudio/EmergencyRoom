
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMROverheadResourceBarWidget.generated.h"


class UEMRAbilitySystemComponent;
class UEMRHUDResourceBarWidget;
class UAbilitySystemComponent;

UCLASS()
class UEMROverheadResourceBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindToAbilitySystemComponent(UAbilitySystemComponent* InAbilitySystemComponent);

private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UEMRHUDResourceBarWidget> HealthBar = nullptr;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UEMRHUDResourceBarWidget> ManaBar = nullptr;
	
};
