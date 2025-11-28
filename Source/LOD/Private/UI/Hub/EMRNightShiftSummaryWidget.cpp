#include "UI/Hub/EMRNightShiftSummaryWidget.h"

#include "Components/TextBlock.h"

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
    if (!Summary.bIsValid)
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    SetVisibility(ESlateVisibility::Visible);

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
