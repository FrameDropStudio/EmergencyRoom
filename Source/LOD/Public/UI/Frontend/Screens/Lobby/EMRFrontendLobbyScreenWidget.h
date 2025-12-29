#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRFrontendLobbyScreenWidget.generated.h"

class UEMRFrontendCommonButtonBase;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendLobbyScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
	GENERATED_BODY()

public:
	UEMRFrontendLobbyScreenWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;

private:
	void HandleSocialsButtonClicked();

	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Socials;
	//***** Bound Widgets *****//

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Lobby Screen")
	TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> SocialsScreenWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Lobby Screen", meta = (Categories = "EMR.UI.WidgetStack"))
	FGameplayTag SocialsScreenStackTag;
};
