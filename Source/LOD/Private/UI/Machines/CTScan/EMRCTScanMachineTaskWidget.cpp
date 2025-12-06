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
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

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
}

int32 UEMRCTScanMachineTaskWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
    const int32 BaseLayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

    if (!Image_Body || ActiveTargetPoints.Num() == 0)
    {
        return BaseLayerId;
    }

    const FGeometry BodyGeometry = Image_Body->GetCachedGeometry();
    const FVector2D BodySize = BodyGeometry.GetLocalSize();
    const FVector2D HalfMarkerSize = TargetMarkerSize * 0.5f;
    const FSlateBrush* MarkerBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
    int32 CurrentLayer = BaseLayerId;

    for (const FVector2D& Target : ActiveTargetPoints)
    {
        const FVector2D ClampedTarget(FMath::Clamp(Target.X, 0.0f, 1.0f), FMath::Clamp(Target.Y, 0.0f, 1.0f));
        const FVector2D BodySpacePosition = FVector2D(ClampedTarget.X * BodySize.X, ClampedTarget.Y * BodySize.Y);

        const FVector2D MarkerTopLeft = BodyGeometry.LocalToAbsolute(BodySpacePosition - HalfMarkerSize);
        const FVector2D MarkerBottomRight = BodyGeometry.LocalToAbsolute(BodySpacePosition + HalfMarkerSize);
        const FSlateRect PaintRect(MarkerTopLeft.X, MarkerTopLeft.Y, MarkerBottomRight.X, MarkerBottomRight.Y);

        FSlateDrawElement::MakeBox(
            OutDrawElements,
            ++CurrentLayer,
            PaintRect,
            MarkerBrush,
            ESlateDrawEffect::None,
            TargetMarkerColor
        );
    }

    return CurrentLayer;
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
