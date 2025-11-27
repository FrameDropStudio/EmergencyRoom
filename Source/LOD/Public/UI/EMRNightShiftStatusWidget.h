#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRNightShiftStatusWidget.generated.h"

class UTextBlock;
class UAbilitySystemComponent;
class AEMRRunGameState;

/**
 * Displays the key information for the active NightShift (timer, quota, revenue, reputation).
 */
UCLASS()
class LOD_API UEMRNightShiftStatusWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void InitializeFromRunState();
    void TryBindToTeamASC();
    void UnbindFromTeamASC();

    void UpdateTimeDisplay(float RemainingSeconds);
    void UpdateCycleQuota(float NewQuota);
    void UpdateCycleRevenue(float NewRevenue);
    void UpdateReputation(float NewReputation);

    UFUNCTION()
    void HandleRevenueChanged(const FOnAttributeChangeData& ChangeData);

    UFUNCTION()
    void HandleReputationChanged(const FOnAttributeChangeData& ChangeData);

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_TimeRemaining;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CycleQuota;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CycleRevenue;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Reputation;

    TWeakObjectPtr<AEMRRunGameState> CachedRunGameState;
    TWeakObjectPtr<UAbilitySystemComponent> CachedTeamASC;

    FDelegateHandle RevenueDelegateHandle;
    FDelegateHandle ReputationDelegateHandle;

    float CachedQuota = 0.f;
    float CachedRemainingTime = -1.f;
};
