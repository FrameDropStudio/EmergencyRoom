#include "UI/Machines/CTScan/EMRCTScanMachineTaskWidget.h"

#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Data/EMRCTScanTargetData.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interfaces/EMRGameplayEventInterface.h"

void UEMRCTScanMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BindInput();

    CTScanExamTag = CTScanExamTag.IsValid() ? CTScanExamTag : EMRTags::Abilities::Exam::CTScan;
}

void UEMRCTScanMachineTaskWidget::NativeDestruct()
{
    UnbindInput();
    Super::NativeDestruct();
}

void UEMRCTScanMachineTaskWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!Slider_ScanBar)
    {
        return;
    }

    const float Speed = BaseBarSpeed * CachedSpeedScalar;
    CurrentBarPosition += (bMoveForward ? 1.0f : -1.0f) * Speed * InDeltaTime;

    if (CurrentBarPosition >= 1.0f)
    {
        CurrentBarPosition = 1.0f;
        bMoveForward = false;
    }
    else if (CurrentBarPosition <= 0.0f)
    {
        CurrentBarPosition = 0.0f;
        bMoveForward = true;
    }

    Slider_ScanBar->SetValue(CurrentBarPosition);
}

void UEMRCTScanMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    if (!Patient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] InitializeMachineWidget called with null patient"));
        return;
    }

    CachedSpeedScalar = GetCurrentDifficultySpeedScalar();
    CachedToleranceScalar = GetCurrentDifficultyToleranceScalar();

    LoadTargetPointsFromPatient();
    ResetBar();
}

void UEMRCTScanMachineTaskWidget::BindInput()
{
    if (Button_Stop)
    {
        Button_Stop->OnClicked.AddDynamic(this, &UEMRCTScanMachineTaskWidget::OnStopButtonClicked);
    }
}

void UEMRCTScanMachineTaskWidget::UnbindInput()
{
    if (Button_Stop)
    {
        Button_Stop->OnClicked.RemoveDynamic(this, &UEMRCTScanMachineTaskWidget::OnStopButtonClicked);
    }
}

void UEMRCTScanMachineTaskWidget::OnStopButtonClicked()
{
    const bool bSuccess = IsWithinTolerance(CurrentBarPosition);
    SubmitCTScanResult(bSuccess);
}

void UEMRCTScanMachineTaskWidget::LoadTargetPointsFromPatient()
{
    ActiveTargetPoints.Reset();

    if (!CurrentPatient || !PathologyToTargetsTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] Missing patient or target table"));
        return;
    }

    const UEMRPatientData* PatientData = CurrentPatient->GetPatientData();
    if (!PatientData)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] Patient has no data"));
        return;
    }

    const FGameplayTagContainer PatientPathologies = PatientData->GetPathologies();
    const FGameplayTagContainer* PathologiesThatRequireCTScan = MachineToPathologyMap.Find(EMRTags::Machine::CTScan);

    if (!PathologiesThatRequireCTScan)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] No CTScan mapping configured"));
        return;
    }

    for (const FGameplayTag& Pathology : PatientPathologies)
    {
        if (!PathologiesThatRequireCTScan->HasTag(Pathology))
        {
            continue;
        }

        static const FString ContextString(TEXT("CTScanPathologyLookup"));
        const FEMRCTScanTargetData* Row = PathologyToTargetsTable->FindRow<FEMRCTScanTargetData>(Pathology.GetTagName(), ContextString, true);
        if (Row && Row->TargetPoints.Num() > 0)
        {
            ActiveTargetPoints = Row->TargetPoints;
            break;
        }
    }

    if (ActiveTargetPoints.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] No CTScan targets found for patient pathologies"));
    }
}

void UEMRCTScanMachineTaskWidget::ResetBar()
{
    CurrentBarPosition = 0.0f;
    bMoveForward = true;

    if (Slider_ScanBar)
    {
        Slider_ScanBar->SetValue(CurrentBarPosition);
    }
}

bool UEMRCTScanMachineTaskWidget::IsWithinTolerance(float NormalizedBarPosition) const
{
    if (ActiveTargetPoints.Num() == 0)
    {
        return false;
    }

    const float Tolerance = BaseTolerance * CachedToleranceScalar;
    for (const FVector2D& Target : ActiveTargetPoints)
    {
        const float Distance = FMath::Abs(Target.X - NormalizedBarPosition);
        if (Distance <= Tolerance)
        {
            return true;
        }
    }

    return false;
}

void UEMRCTScanMachineTaskWidget::SubmitCTScanResult(bool bSuccess)
{
    FGameplayEventData Payload;
    Payload.Target = CurrentPatient;
    Payload.Instigator = GetOwningPlayer();
    Payload.EventMagnitude = bSuccess ? 1.0f : 0.0f;
    Payload.EventTag = CTScanExamTag;

    if (IEMRGameplayEventInterface* PlayerControllerGEI = Cast<IEMRGameplayEventInterface>(GetOwningPlayer()))
    {
        PlayerControllerGEI->SendGameplayEvent(CTScanExamTag, Payload);
    }
}

float UEMRCTScanMachineTaskWidget::GetCurrentDifficultySpeedScalar() const
{
    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* GameState = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    if (!GameState)
    {
        return 1.0f;
    }

    const UEMRNightShiftDefinition* NightShiftDef = GameState->GetCurrentNightShiftDefinition();
    if (!NightShiftDef)
    {
        return 1.0f;
    }

    if (const UEMRDifficultyTuningData* DifficultyTuning = GameState->GetDifficultyTuning())
    {
        return DifficultyTuning->GetCTScanBarSpeedMultiplier(NightShiftDef->DifficultyTier);
    }

    return 1.0f;
}

float UEMRCTScanMachineTaskWidget::GetCurrentDifficultyToleranceScalar() const
{
    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* GameState = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    if (!GameState)
    {
        return 1.0f;
    }

    const UEMRNightShiftDefinition* NightShiftDef = GameState->GetCurrentNightShiftDefinition();
    if (!NightShiftDef)
    {
        return 1.0f;
    }

    if (const UEMRDifficultyTuningData* DifficultyTuning = GameState->GetDifficultyTuning())
    {
        return DifficultyTuning->GetCTScanToleranceScalar(NightShiftDef->DifficultyTier);
    }

    return 1.0f;
}
