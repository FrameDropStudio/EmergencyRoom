#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Input/CommonUIInputTypes.h"
#include "ProximityVoiceTypes.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRGameplayMenuWidget.generated.h"

class UEMRFrontendCommonButtonBase;
class UEMRFrontendCommonActivatableWidgetBase;
class UBorder;
class UCommonListView;
class UProximityVoiceLocalPlayerSubsystem;
class UEMRVoiceRosterEntryData;
class UScrollBox;
class UTextBlock;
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
    virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

    UFUNCTION(BlueprintCallable, Category = "EMR|GameMenu|Voice")
    TArray<FProximityVoiceRemotePlayerView> GetVoiceRemotePlayers() const;

    UFUNCTION(BlueprintCallable, Category = "EMR|GameMenu|Voice")
    bool IsLocalMicActivityDetected() const;

    UFUNCTION(BlueprintCallable, Category = "EMR|GameMenu|Voice")
    void SetRemotePlayerVoiceVolume(const FString& RemotePlayerId, float InVolume);

    UFUNCTION(BlueprintCallable, Category = "EMR|GameMenu|Voice")
    void SetRemotePlayerVoiceMuted(const FString& RemotePlayerId, bool bMuted);

    UFUNCTION(BlueprintImplementableEvent, Category = "EMR|GameMenu|Voice")
    void BP_OnVoiceRosterUpdated();

    UFUNCTION(BlueprintImplementableEvent, Category = "EMR|GameMenu|Voice")
    void BP_OnLocalMicActivityChanged(bool bIsMicActive);

private:
    bool FocusVoiceRosterFirstEntry();
    bool IsCenterButtonsFocused() const;
    bool IsVoiceRosterFocused() const;

    UProximityVoiceLocalPlayerSubsystem* ResolveVoiceSubsystem() const;
    void BindVoiceDelegates();
    void UnbindVoiceDelegates();

    UFUNCTION()
    void HandleMainMenuClicked();

    UFUNCTION()
    void HandleOptionsClicked();

    UFUNCTION()
    void HandleBugFeedbackClicked();

    void HandleVoiceRosterChanged();
    void HandleLocalMicActivityChanged(bool bIsMicActive);
    void RebuildVoiceRosterWidgets();
    void UpdateLocalMicActivityDot(bool bIsMicActive);

    void OnBackBoundActionTriggered();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_MainMenu = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Options = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_BugFeedback = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UBorder> Border_LocalMicActivityDot = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UTextBlock> Text_LocalMicStatusLabel = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UCommonListView> CommonListView_VoiceRoster = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UScrollBox> ScrollBox_VoiceRoster = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UTextBlock> Text_VoiceRosterHint = nullptr;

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
    FDelegateHandle VoiceRosterChangedHandle;
    FDelegateHandle VoiceMicActivityChangedHandle;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UEMRVoiceRosterEntryData>> VoiceRosterItems;
};
