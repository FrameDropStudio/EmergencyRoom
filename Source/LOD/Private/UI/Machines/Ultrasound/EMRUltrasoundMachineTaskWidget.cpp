#include "UI/Machines/Ultrasound/EMRUltrasoundMachineTaskWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Data/EMRUltrasoundExamData.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "MediaAssets/MediaPlayer.h"
#include "MediaAssets/MediaSource.h"
#include "MediaAssets/MediaTexture.h"

void UEMRUltrasoundMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BindInput();

    UltrasoundExamTag = UltrasoundExamTag.IsValid() ? UltrasoundExamTag : EMRTags::Abilities::Exam::Ultrasound;

    InitializeMediaObjects();
}

void UEMRUltrasoundMachineTaskWidget::NativeDestruct()
{
    UnbindInput();
    Super::NativeDestruct();
}

void UEMRUltrasoundMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    LoadExamDataFromPatient();
    ApplyDifficultyScaling();

    PlayActiveMedia();

    if (Slider_Gain)
    {
        Slider_Gain->SetStepSize(CachedKnobStep);
    }

    if (Slider_Depth)
    {
        Slider_Depth->SetStepSize(CachedKnobStep);
    }

    if (Slider_Focus)
    {
        Slider_Focus->SetStepSize(CachedKnobStep);
    }
}

void UEMRUltrasoundMachineTaskWidget::BindInput()
{
    if (Button_Validate)
    {
        Button_Validate->OnClicked.AddDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked);
    }
}

void UEMRUltrasoundMachineTaskWidget::UnbindInput()
{
    if (Button_Validate)
    {
        Button_Validate->OnClicked.RemoveDynamic(this, &UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked);
    }
}

void UEMRUltrasoundMachineTaskWidget::OnValidateButtonClicked()
{
    const float GainValue = Slider_Gain ? Slider_Gain->GetValue() : 0.0f;
    const float DepthValue = Slider_Depth ? Slider_Depth->GetValue() : 0.0f;
    const float FocusValue = Slider_Focus ? Slider_Focus->GetValue() : 0.0f;

    const bool bSuccess = AreKnobsWithinTolerance(GainValue, DepthValue, FocusValue);
    SubmitUltrasoundResult(bSuccess);
}

void UEMRUltrasoundMachineTaskWidget::SubmitUltrasoundResult(bool bSuccess)
{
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

bool UEMRUltrasoundMachineTaskWidget::AreKnobsWithinTolerance(float GainValue, float DepthValue, float FocusValue) const
{
    const float Tolerance = CachedTolerance;

    const bool bGainOk = FMath::Abs(GainValue - ActiveTargets.Gain) <= Tolerance;
    const bool bDepthOk = FMath::Abs(DepthValue - ActiveTargets.Depth) <= Tolerance;
    const bool bFocusOk = FMath::Abs(FocusValue - ActiveTargets.Focus) <= Tolerance;

    return bGainOk && bDepthOk && bFocusOk;
}

void UEMRUltrasoundMachineTaskWidget::LoadExamDataFromPatient()
{
    ActiveTargets = FEMRUltrasoundTargetValues();
    ActiveMedia = nullptr;
    ActiveNoiseIntensity = DefaultNoiseIntensity;

    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] InitializeMachineWidget called with null patient"));
        return;
    }

    if (!PathologyToUltrasoundTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] No ultrasound data table assigned"));
        return;
    }

    const UEMRPatientData* PatientData = CurrentPatient->GetPatientData();
    if (!PatientData)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] Patient has no data asset"));
        return;
    }

    const FGameplayTagContainer PatientPathologies = PatientData->GetPathologies();
    if (PatientPathologies.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] Patient has no pathologies"));
        return;
    }

    TArray<FEMRUltrasoundExamData*> AllRows;
    static const FString Context(TEXT("UltrasoundExamTable"));
    PathologyToUltrasoundTable->GetAllRows(Context, AllRows);

    for (const FEMRUltrasoundExamData* Row : AllRows)
    {
        if (!Row || !Row->PathologyTag.IsValid())
        {
            continue;
        }

        if (!PatientPathologies.HasTagExact(Row->PathologyTag))
        {
            continue;
        }

        ActiveTargets.Gain = Row->GainTarget;
        ActiveTargets.Depth = Row->DepthTarget;
        ActiveTargets.Focus = Row->FocusTarget;
        ActiveMedia = Row->UltrasoundMedia;
        ActiveNoiseIntensity = Row->BaseNoiseIntensity;
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] No ultrasound row matched patient pathologies"));
}

void UEMRUltrasoundMachineTaskWidget::ApplyDifficultyScaling()
{
    CachedKnobStep = BaseKnobStep;
    CachedTolerance = BaseTolerance;

    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* GameState = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    if (!GameState)
    {
        return;
    }

    const UEMRNightShiftDefinition* NightShiftDef = GameState->GetCurrentNightShiftDefinition();
    if (!NightShiftDef)
    {
        return;
    }

    if (const UEMRDifficultyTuningData* DifficultyTuning = GameState->GetDifficultyTuning())
    {
        const float KnobScalar = DifficultyTuning->GetUltrasoundKnobStepScalar(NightShiftDef->DifficultyTier);
        const float ToleranceScalar = DifficultyTuning->GetUltrasoundToleranceScalar(NightShiftDef->DifficultyTier);
        CachedKnobStep = BaseKnobStep * KnobScalar;
        CachedTolerance = BaseTolerance * ToleranceScalar;

        const float NoiseScalar = DifficultyTuning->GetUltrasoundNoiseScalar(NightShiftDef->DifficultyTier);
        ActiveNoiseIntensity *= NoiseScalar;
    }
}

void UEMRUltrasoundMachineTaskWidget::InitializeMediaObjects()
{
    ActiveMediaPlayer = PreviewMediaPlayer ? PreviewMediaPlayer : NewObject<UMediaPlayer>(this);
    ActiveMediaTexture = PreviewMediaTexture ? PreviewMediaTexture : NewObject<UMediaTexture>(this);

    if (ActiveMediaTexture)
    {
        ActiveMediaTexture->SetDefaultMediaPlayer(ActiveMediaPlayer);
        ActiveMediaTexture->UpdateResource();
    }

    UpdatePreviewBrush();
}

void UEMRUltrasoundMachineTaskWidget::UpdatePreviewBrush()
{
    if (Image_Preview && ActiveMediaTexture)
    {
        Image_Preview->SetBrushFromTexture(ActiveMediaTexture, true);
    }
}

void UEMRUltrasoundMachineTaskWidget::PlayActiveMedia()
{
    if (!ActiveMediaPlayer)
    {
        return;
    }

    ActiveMediaPlayer->Close();

    UMediaSource* MediaSource = ActiveMedia.LoadSynchronous();
    if (!MediaSource)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UltrasoundWidget] No media source to play"));
        return;
    }

    if (!ActiveMediaTexture)
    {
        ActiveMediaTexture = NewObject<UMediaTexture>(this);
        if (ActiveMediaTexture)
        {
            ActiveMediaTexture->SetDefaultMediaPlayer(ActiveMediaPlayer);
            ActiveMediaTexture->UpdateResource();
            UpdatePreviewBrush();
        }
    }

    ActiveMediaPlayer->OpenSource(MediaSource);
    ActiveMediaPlayer->Play();
}

