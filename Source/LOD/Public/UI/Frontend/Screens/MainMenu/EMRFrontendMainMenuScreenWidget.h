#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRFrontendMainMenuScreenWidget.generated.h"

class UEMRFrontendCommonButtonBase;

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendMainMenuScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION()
    void HandleLobbyButtonClicked();

    UFUNCTION()
    void HandleOptionsButtonClicked();

    UFUNCTION()
    void HandleCreditsButtonClicked();

    UFUNCTION()
    void HandleReportBugButtonClicked();

    UFUNCTION()
    void HandleQuitButtonClicked();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Lobby;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Options;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Credits;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_ReportBug;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Quit;
};
