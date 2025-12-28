#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Framework/EMRNightShiftGameState.h"
#include "DEPRECATEDEMRNightShiftSummaryWidget.generated.h"

class UTextBlock;

/** Displays end-of-NightShift metrics once players return to the Hub. */
UCLASS()
class LOD_API UDEPRECATEDEMRNightShiftSummaryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

protected:
    void RefreshFromSummary(const FEMRNightShiftSummary& Summary, const AEMRNightShiftGameState* RunGS);
    void HandleSummaryChanged(const FEMRNightShiftSummary& Summary);
    void BindToRunState();
    void UnbindFromRunState();
    void InitializeFromExistingState();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PatientsTreated;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PatientsLeft;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_RevenueEarned;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_RevenueToQuota;

private:
    TWeakObjectPtr<AEMRNightShiftGameState> CachedRunState;
    FDelegateHandle SummaryChangedHandle;
};
