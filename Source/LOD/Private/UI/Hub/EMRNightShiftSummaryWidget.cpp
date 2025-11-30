#include "UI/Hub/EMRNightShiftSummaryWidget.h"

#include "Components/TextBlock.h"
#include "Engine/World.h"

void UEMRNightShiftSummaryWidget::NativeConstruct()
{
    Super::NativeConstruct();

    BindToRunState();
    InitializeFromExistingState();
}

void UEMRNightShiftSummaryWidget::NativeDestruct()
{
    UnbindFromRunState();
    CachedRunState.Reset();

    Super::NativeDestruct();
}

void UEMRNightShiftSummaryWidget::BindToRunState()
{
    if (UWorld* World = GetWorld())
    {
        CachedRunState = World->GetGameState<AEMRNightShiftGameState>();
    }

    if (AEMRNightShiftGameState* RunGS = CachedRunState.Get())
    {
        if (!SummaryChangedHandle.IsValid())
        {
            SummaryChangedHandle = RunGS->OnNightShiftSummaryChanged().AddUObject(
                this,
                &ThisClass::HandleSummaryChanged);
        }
    }
}

void UEMRNightShiftSummaryWidget::UnbindFromRunState()
{
    if (AEMRNightShiftGameState* RunGS = CachedRunState.Get())
    {
        if (SummaryChangedHandle.IsValid())
        {
            RunGS->OnNightShiftSummaryChanged().Remove(SummaryChangedHandle);
            SummaryChangedHandle.Reset();
        }
    }
}

void UEMRNightShiftSummaryWidget::InitializeFromExistingState()
{
    if (const AEMRNightShiftGameState* RunGS = CachedRunState.Get())
    {
        if (RunGS->HasLastNightShiftSummary())
        {
            RefreshFromSummary(RunGS->GetLastNightShiftSummary(), RunGS);
        }
    }
}

void UEMRNightShiftSummaryWidget::HandleSummaryChanged(const FEMRNightShiftSummary& Summary)
{
    RefreshFromSummary(Summary, CachedRunState.Get());
}

void UEMRNightShiftSummaryWidget::RefreshFromSummary(const FEMRNightShiftSummary& Summary, const AEMRNightShiftGameState* RunGS)
{
    const AEMRNightShiftGameState* EffectiveRunState = RunGS;
    if (!EffectiveRunState)
    {
        if (const UWorld* World = GetWorld())
        {
            EffectiveRunState = World->GetGameState<AEMRNightShiftGameState>();
        }
    }

    const bool bShouldDisplay =
        Summary.bIsValid &&
        EffectiveRunState &&
        EffectiveRunState->GetRunPhase() == EER_RunPhase::Hub &&
        EffectiveRunState->GetNightShiftIndexInCycle() > 0;

    SetVisibility(bShouldDisplay ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

    if (!bShouldDisplay)
    {
        return;
    }

    if (Text_PatientsTreated)
    {
        Text_PatientsTreated->SetText(FText::AsNumber(Summary.PatientsTreated));
    }

    if (Text_PatientsLeft)
    {
        Text_PatientsLeft->SetText(FText::AsNumber(Summary.PatientsLeftWithoutPay));
    }

    if (Text_RevenueEarned)
    {
        Text_RevenueEarned->SetText(FText::AsNumber(FMath::RoundToInt(Summary.NightShiftRevenue)));
    }

    if (Text_RevenueToQuota)
    {
        Text_RevenueToQuota->SetText(FText::AsNumber(FMath::RoundToInt(Summary.RevenueToCycleQuota)));
    }
}
