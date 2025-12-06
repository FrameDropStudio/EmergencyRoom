#include "UI/Machines/CTScan/EMRCTScanMachineTaskWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Data/EMRCTScanTargetData.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void UEMRCTScanMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BindInput();

    CTScanExamTag = CTScanExamTag.IsValid() ? CTScanExamTag : EMRTags::Abilities::Exam::CTScan;
    MarkTargetLayoutDirty();
}

void UEMRCTScanMachineTaskWidget::NativeDestruct()
{
    UnbindInput();
    ClearTargetVisuals();
    Super::NativeDestruct();
}

void UEMRCTScanMachineTaskWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (Canvas_TargetLayer)
    {
        const FVector2D CurrentSize = Canvas_TargetLayer->GetCachedGeometry().GetLocalSize();
        if (!CurrentSize.Equals(CachedTargetLayerSize, KINDA_SMALL_NUMBER))
        {
            CachedTargetLayerSize = CurrentSize;
            MarkTargetLayoutDirty();
        }
    }

    if (bTargetLayoutDirty)
    {
        ProcessTargetVisualLayout();
    }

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

    static const FString ContextString(TEXT("CTScanPathologyLookup"));
    TArray<FEMRCTScanTargetData*> AllRows;
    PathologyToTargetsTable->GetAllRows(ContextString, AllRows);

    for (const FEMRCTScanTargetData* Row : AllRows)
    {
        if (!Row || !Row->PathologyTag.IsValid())
        {
            continue;
        }

        if (PatientPathologies.HasTagExact(Row->PathologyTag) && Row->TargetPoints.Num() > 0)
        {
            ActiveTargetPoints.Append(Row->TargetPoints);
        }
    }

    if (ActiveTargetPoints.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[CTScanWidget] No CTScan targets found for patient pathologies"));
    }

    RebuildTargetVisuals();
}

void UEMRCTScanMachineTaskWidget::RebuildTargetVisuals()
{
    ClearTargetVisuals();

    if (!Canvas_TargetLayer)
    {
        return;
    }

    for (const FVector2D& Target : ActiveTargetPoints)
    {
        UWidget* MarkerWidget = WidgetTree ? WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("CTMarker")) : nullptr;
        if (!MarkerWidget)
        {
            continue;
        }

        if (UImage* MarkerImage = Cast<UImage>(MarkerWidget))
        {
            MarkerImage->SetBrush(TargetMarkerBrush); // brush contains texture + tint
            MarkerImage->SetColorAndOpacity(TargetMarkerColor);
        }

        Canvas_TargetLayer->AddChild(MarkerWidget);

        if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(MarkerWidget->Slot))
        {
            MarkerSlot->SetAutoSize(true);
            MarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
            MarkerSlot->SetZOrder(1);
        }

        FEMRCTScanTargetVisual Visual;
        Visual.NormalizedLocation = Target;
        Visual.MarkerWidget = MarkerWidget;
        TargetVisuals.Add(Visual);
    }

    MarkTargetLayoutDirty();
}

void UEMRCTScanMachineTaskWidget::ClearTargetVisuals()
{
    if (!Canvas_TargetLayer)
    {
        TargetVisuals.Reset();
        return;
    }

    for (FEMRCTScanTargetVisual& Visual : TargetVisuals)
    {
        if (Visual.MarkerWidget)
        {
            Canvas_TargetLayer->RemoveChild(Visual.MarkerWidget);
        }
    }

    TargetVisuals.Reset();
}

void UEMRCTScanMachineTaskWidget::ProcessTargetVisualLayout()
{
    if (!Canvas_TargetLayer)
    {
        bTargetLayoutDirty = false;
        return;
    }

    const FVector2D LayerSize = Canvas_TargetLayer->GetCachedGeometry().GetLocalSize();
    if (LayerSize.IsNearlyZero())
    {
        return;
    }

    for (FEMRCTScanTargetVisual& Visual : TargetVisuals)
    {
        if (!Visual.MarkerWidget)
        {
            continue;
        }

        const FVector2D ClampedLocation(
            FMath::Clamp(Visual.NormalizedLocation.X, 0.0f, 1.0f),
            FMath::Clamp(Visual.NormalizedLocation.Y, 0.0f, 1.0f));

        const FVector2D PixelPosition = FVector2D(ClampedLocation.X * LayerSize.X, ClampedLocation.Y * LayerSize.Y);

        if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(Visual.MarkerWidget->Slot))
        {
            MarkerSlot->SetPosition(PixelPosition);
        }
    }

    bTargetLayoutDirty = false;
}

void UEMRCTScanMachineTaskWidget::MarkTargetLayoutDirty()
{
    bTargetLayoutDirty = true;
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
