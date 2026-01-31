#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Input/CommonUIInputTypes.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRGameplayMenuWidget.generated.h"

class UEMRFrontendCommonButtonBase;
class UEMRFrontendCommonActivatableWidgetBase;
class UWidget;

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRGameplayMenuWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    UEMRGameplayMenuWidget(const FObjectInitializer& ObjectInitializer);

    virtual void NativeOnInitialized() override;
    virtual void NativeOnActivated() override;
    virtual void NativeOnDeactivated() override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
    UFUNCTION()
    void HandleMainMenuClicked();

    UFUNCTION()
    void HandleOptionsClicked();

    UFUNCTION()
    void HandleBugFeedbackClicked();

    void OnBackBoundActionTriggered();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_MainMenu = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Options = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_BugFeedback = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Options", meta = (Categories = "EMR.UI.WidgetStack"))
    FGameplayTag OptionsScreenStackTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Options")
    TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> OptionsScreenWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu", meta = (Categories = "EMR.UI.WidgetStack"))
    FGameplayTag GameMenuStackTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|MainMenu")
    FText MainMenuConfirmTitle;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|MainMenu")
    FText MainMenuConfirmMessage;

    FUIActionBindingHandle BackActionHandle;
};
