#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "DEPRECATEDEMRHubNightShiftSelectionWidget.generated.h"

class UButton;
class UListView;
class UTextBlock;
class UEMRNightShiftDefinition;
class UEMRHubNightShiftEntryObject;
class AEMRNightShiftGameState;

/** Widget displayed in the hub to pick the next NightShift. */
UCLASS()
class LOD_API UDEPRECATEDEMRHubNightShiftSelectionWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    /** Refresh the list of available NightShifts based on the progression subsystem. */
    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift")
    void RefreshNightShifts();

private:
    void BuildEntriesFromSubsystem(TArray<UEMRHubNightShiftEntryObject*>& OutEntries, bool& bOutHasProgression);
    void BuildEntriesFromGameState(TArray<UEMRHubNightShiftEntryObject*>& OutEntries, bool bSubsystemHasProgression);

    void UpdateSelectionFromItem(UObject* SelectedItem);
    void UpdateMetadataDisplay(UEMRNightShiftDefinition* Definition);
    void UpdateConfirmState(bool bHasUnlockedSelection);

    UFUNCTION()
    void HandleSelectionChanged(UObject* SelectedItem);

    UFUNCTION()
    void OnConfirmClicked();

    UFUNCTION()
    void OnCancelClicked();

    UPROPERTY(meta = (BindWidget))
    UListView* ListView_NightShifts = nullptr;

    UPROPERTY(meta = (BindWidget))
    UButton* Button_Confirm = nullptr;
	
    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_Difficulty = nullptr;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_Reward = nullptr;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_Map = nullptr;

    UPROPERTY()
    TObjectPtr<UEMRNightShiftDefinition> SelectedNightShift = nullptr;

    UPROPERTY()
    int32 SelectedOfferIndex = INDEX_NONE;

    TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
    FDelegateHandle GameStateDelegateHandle;
    FTimerHandle GameStateBindingRetryHandle;

    void BindToGameStateUpdates();
    void UnbindFromGameStateUpdates();
    AEMRNightShiftGameState* ResolveNightShiftGameState() const;
    void OnGameStateNightShiftsUpdated();
    void OnGameStateSelectionLockChanged();
};
