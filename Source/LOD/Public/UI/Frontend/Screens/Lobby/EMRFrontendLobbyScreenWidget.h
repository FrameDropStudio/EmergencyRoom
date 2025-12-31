#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRFrontendLobbyScreenWidget.generated.h"

class UEMRFrontendCommonButtonBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSocialsWidgetPushed, UEMRFrontendCommonActivatableWidgetBase*, PushedWidget);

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

public:
	UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby Screen")
	FOnSocialsWidgetPushed OnSocialsWidgetPushed;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|Lobby Screen")
	TWeakObjectPtr<UEMRFrontendCommonActivatableWidgetBase> LastPushedSocialsWidget;

private:
	UFUNCTION(BlueprintCallable)
	void HandleSocialsButtonClicked();

	UFUNCTION(BlueprintCallable)
	void HandleReadyButtonClicked();

	//***** Bound Widgets *****//
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_InviteFriends;
	
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Ready;
	//***** Bound Widgets *****//
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Lobby Screen")
	TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> SocialsScreenWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Lobby Screen", meta = (Categories = "EMR.UI.WidgetStack"))
	FGameplayTag SocialsScreenStackTag;
};
