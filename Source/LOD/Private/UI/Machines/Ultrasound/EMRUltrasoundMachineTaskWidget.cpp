#include "UI/Machines/Ultrasound/EMRUltrasoundMachineTaskWidget.h"

#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Engine/DataTable.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystems/EMRSubsystemConfig.h"

void UEMRUltrasoundMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BindInput();

    UltrasoundExamTag = UltrasoundExamTag.IsValid() ? UltrasoundExamTag : EMRTags::Abilities::Exam::Ultrasound;
}

void UEMRUltrasoundMachineTaskWidget::NativeDestruct()
{
    UnbindInput();
    Super::NativeDestruct();
}

void UEMRUltrasoundMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    if (!Patient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] InitializeMachineWidget called with null patient"));
        return;
    }

    UpdateDifficultyTunables();
    ApplyMaterialForPatientPathology();
    InitializeTargets();

    if (UltrasoundMaterialInstance)
    {
        UltrasoundMaterialInstance->SetScalarParameterValue(TEXT("NoiseAmount"), BaseNoiseAmount);
    }
}

void UEMRUltrasoundMachineTaskWidget::BindInput()
{
    if (Button_Validate)
    {
        Button_Validate->OnClicked.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked);
    }

    if (Button_Close)
    {
        Button_Close->OnClicked.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnCloseButtonClicked);
    }

    if (Slider_Gain)
    {
        Slider_Gain->OnValueChanged.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnGainValueChanged);
    }

    if (Slider_Depth)
    {
        Slider_Depth->OnValueChanged.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnDepthValueChanged);
    }

    if (Slider_Focus)
    {
        Slider_Focus->OnValueChanged.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnFocusValueChanged);
    }
}

void UEMRUltrasoundMachineTaskWidget::UnbindInput()
{
    if (Button_Validate)
    {
        Button_Validate->OnClicked.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked);
    }

    if (Button_Close)
    {
        Button_Close->OnClicked.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnCloseButtonClicked);
    }

    if (Slider_Gain)
    {
        Slider_Gain->OnValueChanged.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnGainValueChanged);
    }

    if (Slider_Depth)
    {
        Slider_Depth->OnValueChanged.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnDepthValueChanged);
    }

    if (Slider_Focus)
    {
        Slider_Focus->OnValueChanged.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnFocusValueChanged);
    }
}

void UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked()
{
    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] No patient assigned"));
        return;
    }

    const bool bSuccess = bGainLocked && bDepthLocked && bFocusLocked;

    FGameplayEventData Payload;
    Payload.Target = CurrentPatient;
    Payload.Instigator = GetOwningPlayer();
    Payload.EventMagnitude = bSuccess ? 1.0f : 0.0f;
    Payload.EventTag = UltrasoundExamTag;

    if (IEMRGameplayEventInterface* PlayerControllerGEI = Cast<IEMRGameplayEventInterface>(GetOwningPlayer()))
    {
        PlayerControllerGEI->SendGameplayEvent(UltrasoundExamTag, Payload);
    }
}

void UEMRUltrasoundMachineTaskWidget::OnCloseButtonClicked()
{
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(PC))
        {
            EMRPC->CloseMachineInteractionUI();
        }
    }
}

void UEMRUltrasoundMachineTaskWidget::OnGainValueChanged(float NewValue)
{
    if (bGainLocked)
    {
        return;
    }

    SyncSliderToStep(Slider_Gain, NewValue);
    if (!bIsSynchronizingSliderValue)
    {
        TryLockSlider(Slider_Gain, TargetGain, bGainLocked);
        UpdateNoiseFromSliders();
    }
}

void UEMRUltrasoundMachineTaskWidget::OnDepthValueChanged(float NewValue)
{
    if (bDepthLocked)
    {
        return;
    }

    SyncSliderToStep(Slider_Depth, NewValue);
    if (!bIsSynchronizingSliderValue)
    {
        TryLockSlider(Slider_Depth, TargetDepth, bDepthLocked);
        UpdateNoiseFromSliders();
    }
}

void UEMRUltrasoundMachineTaskWidget::OnFocusValueChanged(float NewValue)
{
    if (bFocusLocked)
    {
        return;
    }

    SyncSliderToStep(Slider_Focus, NewValue);
    if (!bIsSynchronizingSliderValue)
    {
        TryLockSlider(Slider_Focus, TargetFocus, bFocusLocked);
        UpdateNoiseFromSliders();
    }
}

void UEMRUltrasoundMachineTaskWidget::ApplyMaterialForPatientPathology()
{
    UMaterialInterface* TargetMaterial = nullptr;

    const UEMRPatientData* PatientData = CurrentPatient ? CurrentPatient->GetPatientData() : nullptr;
    UDataTable* ExamRequirementsTable = nullptr;

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    if (UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig) && LoadedSubsystemConfig.Num() > 0)
    {
        ExamRequirementsTable = LoadedSubsystemConfig[0]->GetExamRequirementsFromPathologyTable();
    }

    if (ExamRequirementsTable && PatientData)
    {
        static const FString Context(TEXT("UltrasoundExamRequirements"));
        TArray<FEMRExamRequirementsForPathologyMapping*> Rows;
        ExamRequirementsTable->GetAllRows(Context, Rows);

        for (const FGameplayTag& Pathology : PatientData->GetPathologies())
        {
            for (const FEMRExamRequirementsForPathologyMapping* Row : Rows)
            {
                if (!Row || !Row->Pathology.IsValid())
                {
                    continue;
                }

                const bool bPathologyMatches = Row->bMatchByHierarchy ? Pathology.MatchesTag(Row->Pathology) : Pathology == Row->Pathology;
                if (!bPathologyMatches || !Row->RequiredExams.HasTag(UltrasoundExamTag))
                {
                    continue;
                }

                if (UMaterialInterface** FoundMaterial = PathologyToUltrasoundMaterialMap.Find(Pathology))
                {
                    TargetMaterial = *FoundMaterial;
                    break;
                }
            }

            if (TargetMaterial)
            {
                break;
            }
        }
    }

    if (!TargetMaterial && PatientData)
    {
        for (const FGameplayTag& Pathology : PatientData->GetPathologies())
        {
            if (UMaterialInterface** FoundMaterial = PathologyToUltrasoundMaterialMap.Find(Pathology))
            {
                TargetMaterial = *FoundMaterial;
                break;
            }
        }
    }

    if (!TargetMaterial && PathologyToUltrasoundMaterialMap.Num() > 0)
    {
        TArray<UMaterialInterface*> Materials;
        PathologyToUltrasoundMaterialMap.GenerateValueArray(Materials);
        TargetMaterial = Materials.Num() > 0 ? Materials[0] : nullptr;
    }

    if (TargetMaterial)
    {
        UltrasoundMaterialInstance = UMaterialInstanceDynamic::Create(TargetMaterial, this);
        if (Image_Ultrasound)
        {
            Image_Ultrasound->SetBrushFromMaterial(UltrasoundMaterialInstance);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] No ultrasound material found for patient"));
    }
}


void UEMRUltrasoundMachineTaskWidget::InitializeTargets()
{
    const float MinTarget = FMath::Clamp(TargetMinValue, 0.0f, 1.0f);
    const float MaxTarget = FMath::Clamp(TargetMaxValue, MinTarget, 1.0f);

    TargetGain = GetSnappedValue(FMath::FRandRange(MinTarget, MaxTarget));
    TargetDepth = GetSnappedValue(FMath::FRandRange(MinTarget, MaxTarget));
    TargetFocus = GetSnappedValue(FMath::FRandRange(MinTarget, MaxTarget));

    bGainLocked = false;
    bDepthLocked = false;
    bFocusLocked = false;

    const float InitialGain = GenerateInitialSliderValue(TargetGain);
    const float InitialDepth = GenerateInitialSliderValue(TargetDepth);
    const float InitialFocus = GenerateInitialSliderValue(TargetFocus);

    if (Slider_Gain)
    {
        Slider_Gain->SetStepSize(CurrentStepSize);
        ResetSliderState(Slider_Gain);
        SyncSliderToStep(Slider_Gain, InitialGain);
    }

    if (Slider_Depth)
    {
        Slider_Depth->SetStepSize(CurrentStepSize);
        ResetSliderState(Slider_Depth);
        SyncSliderToStep(Slider_Depth, InitialDepth);
    }

    if (Slider_Focus)
    {
        Slider_Focus->SetStepSize(CurrentStepSize);
        ResetSliderState(Slider_Focus);
        SyncSliderToStep(Slider_Focus, InitialFocus);
    }

    const float BaselineAvgError = ComputeAverageError(InitialGain, InitialDepth, InitialFocus);
    const float GraceBand = CurrentStepSize * NoiseGraceFractionOfStep;
    const float BaselineErrorAfterGrace = FMath::Max(BaselineAvgError - GraceBand, 0.0f);

    MaxAverageTargetError = FMath::Max(BaselineErrorAfterGrace, CurrentStepSize);
    MaxAverageTargetError = FMath::Max(MaxAverageTargetError, KINDA_SMALL_NUMBER);

    UpdateNoiseFromSliders();
}


void UEMRUltrasoundMachineTaskWidget::UpdateDifficultyTunables()
{
    const float StepScalar = FMath::Max(KINDA_SMALL_NUMBER, GetCurrentDifficultyStepScalar());
    const float ToleranceScalar = FMath::Max(KINDA_SMALL_NUMBER, GetCurrentDifficultyToleranceScalar());

    CurrentStepSize = FMath::Max(0.001f, BaseStepSize / StepScalar);
    const float ScaledTolerance = FMath::Max(0.0f, BaseTolerance / ToleranceScalar);
    const float StepBoundTolerance = CurrentStepSize * ToleranceStepMultiplier;
    CurrentTolerance = FMath::Max(ScaledTolerance, StepBoundTolerance);
}

void UEMRUltrasoundMachineTaskWidget::UpdateNoiseFromSliders()
{
    if (!UltrasoundMaterialInstance)
    {
        return;
    }

    const float GainValue = Slider_Gain ? GetSnappedValue(Slider_Gain->GetValue()) : 0.0f;
    const float DepthValue = Slider_Depth ? GetSnappedValue(Slider_Depth->GetValue()) : 0.0f;
    const float FocusValue = Slider_Focus ? GetSnappedValue(Slider_Focus->GetValue()) : 0.0f;

    const float AvgError = ComputeAverageError(GainValue, DepthValue, FocusValue);
    const float GraceBand = CurrentStepSize * NoiseGraceFractionOfStep;
    const float ErrorAfterGrace = FMath::Max(AvgError - GraceBand, 0.0f);
    const float NormalizedError = FMath::Clamp(ErrorAfterGrace / MaxAverageTargetError, 0.0f, 1.0f);
    const float NoiseAmount = FMath::Lerp(MinNoiseAmount, BaseNoiseAmount, NormalizedError);

    UltrasoundMaterialInstance->SetScalarParameterValue(TEXT("NoiseAmount"), NoiseAmount);
}

bool UEMRUltrasoundMachineTaskWidget::TryLockSlider(USlider* Slider, float TargetValue, bool& bLockFlag)
{
    if (!Slider || bLockFlag)
    {
        return false;
    }

    const float CurrentValue = GetSnappedValue(Slider->GetValue());
    const float Difference = FMath::Abs(CurrentValue - TargetValue);

    if (Difference > CurrentTolerance)
    {
        return false;
    }

    bLockFlag = true;
    Slider->SetLocked(true);
    Slider->SetSliderBarColor(LockedSliderColor);
    Slider->SetSliderHandleColor(LockedSliderColor);

    return true;
}

void UEMRUltrasoundMachineTaskWidget::ResetSliderState(USlider* Slider)
{
    if (!Slider)
    {
        return;
    }

    Slider->SetLocked(false);
    Slider->SetSliderBarColor(UnlockedSliderColor);
    Slider->SetSliderHandleColor(UnlockedSliderColor);
}

EEMRNightShiftDifficultyTier UEMRUltrasoundMachineTaskWidget::GetCurrentDifficultyTier() const
{
    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* GameState = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    if (!GameState)
    {
        return EEMRNightShiftDifficultyTier::Standard;
    }

    const UEMRNightShiftDefinition* NightShiftDef = GameState->GetCurrentNightShiftDefinition();
    if (!NightShiftDef)
    {
        return EEMRNightShiftDifficultyTier::Standard;
    }

    return NightShiftDef->DifficultyTier;
}

float UEMRUltrasoundMachineTaskWidget::GetCurrentDifficultyStepScalar() const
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
        return DifficultyTuning->GetUltrasoundStepSizeScalar(NightShiftDef->DifficultyTier);
    }

    return 1.0f;
}

float UEMRUltrasoundMachineTaskWidget::GetCurrentDifficultyToleranceScalar() const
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
        return DifficultyTuning->GetUltrasoundToleranceScalar(NightShiftDef->DifficultyTier);
    }

    return 1.0f;
}

float UEMRUltrasoundMachineTaskWidget::GetSnappedValue(float RawValue) const
{
    const float Step = FMath::Max(CurrentStepSize, KINDA_SMALL_NUMBER);
    const float ClampedValue = FMath::Clamp(RawValue, 0.0f, 1.0f);
    const float SnappedValue = FMath::GridSnap(ClampedValue, Step);
    return FMath::Clamp(SnappedValue, 0.0f, 1.0f);
}

float UEMRUltrasoundMachineTaskWidget::SyncSliderToStep(USlider* Slider, float RawValue)
{
    if (!Slider)
    {
        return 0.0f;
    }

    const float SnappedValue = GetSnappedValue(RawValue);
    const float CurrentValue = Slider->GetValue();

    if (!FMath::IsNearlyEqual(CurrentValue, SnappedValue))
    {
        bIsSynchronizingSliderValue = true;
        Slider->SetValue(SnappedValue);
        bIsSynchronizingSliderValue = false;
    }

    return SnappedValue;
}

float UEMRUltrasoundMachineTaskWidget::GenerateInitialSliderValue(float TargetValue) const
{
    const float StartMin = FMath::Clamp(InitialSliderMinValue, 0.0f, 1.0f);
    const float StartMax = FMath::Clamp(InitialSliderMaxValue, StartMin, 1.0f);

    const float Range = FMath::Max(StartMax - StartMin, 0.0f);
    if (Range <= KINDA_SMALL_NUMBER)
    {
        return GetSnappedValue(StartMin);
    }

    float InitialValue = FMath::FRandRange(StartMin, StartMax);
    const float TargetOffset = FMath::Max(InitialOffsetFromTarget, 0.0f);
    const float CurrentOffset = FMath::Abs(InitialValue - TargetValue);

    if (CurrentOffset < TargetOffset)
    {
        const float DistanceToMin = TargetValue - StartMin;
        const float DistanceToMax = StartMax - TargetValue;
        const bool bPreferHigher = DistanceToMax >= DistanceToMin;
        const float Direction = (bPreferHigher ? 1.0f : -1.0f);
        const float DesiredValue = TargetValue + Direction * TargetOffset;
        InitialValue = FMath::Clamp(DesiredValue, StartMin, StartMax);
    }

    return GetSnappedValue(InitialValue);
}

float UEMRUltrasoundMachineTaskWidget::ComputeAverageError(float GainValue, float DepthValue, float FocusValue) const
{
    const float GainDiff = FMath::Abs(GainValue - TargetGain);
    const float DepthDiff = FMath::Abs(DepthValue - TargetDepth);
    const float FocusDiff = FMath::Abs(FocusValue - TargetFocus);

    return (GainDiff + DepthDiff + FocusDiff) / 3.0f;
}
