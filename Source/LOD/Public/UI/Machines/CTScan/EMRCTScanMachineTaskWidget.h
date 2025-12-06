#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "Styling/SlateBrush.h"
#include "EMRCTScanMachineTaskWidget.generated.h"

class UButton;
class UCanvasPanel;
class UDataTable;
class UImage;
class USlider;
class UWidget;
class AEMRPatient;
class UEMRDifficultyTuningData;

USTRUCT()
struct FEMRCTScanTargetVisual
{
    GENERATED_BODY()

    FVector2D NormalizedLocation = FVector2D::ZeroVector;

    UPROPERTY()
    TObjectPtr<UWidget> MarkerWidget = nullptr;
};

/**
 * Mini-game widget for the CT scan machine.
 * A moving bar must be stopped over pathology target points to validate the exam.
 */
UCLASS()
class LOD_API UEMRCTScanMachineTaskWidget : public UEMRBaseMachineTaskWidget
{
    GENERATED_BODY()

public:
    virtual void InitializeMachineWidget(AEMRPatient* Patient) override;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "EMR|CTScan")
    void OnStopButtonClicked();

    /** Retrieve patient targets from the data table using their pathologies. */
    UFUNCTION(BlueprintCallable, Category = "EMR|CTScan")
    void LoadTargetPointsFromPatient();

    UFUNCTION(BlueprintCallable, Category = "EMR|CTScan")
    void ResetBar();

    UFUNCTION(BlueprintPure, Category = "EMR|CTScan")
    bool IsWithinTolerance(float NormalizedBarPosition) const;

    /** Sends the gameplay event to validate the exam via GAS. */
    UFUNCTION(BlueprintCallable, Category = "EMR|CTScan")
    void SubmitCTScanResult(bool bSuccess);

    /** Difficulty helpers */
    float GetCurrentDifficultySpeedScalar() const;
    float GetCurrentDifficultyToleranceScalar() const;

private:
    void BindInput();
    void UnbindInput();
    void RebuildTargetVisuals();
    void ClearTargetVisuals();
    void ProcessTargetVisualLayout();
    void MarkTargetLayoutDirty();

    /** UI bindings */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Stop;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_ScanBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> Image_Body;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> Canvas_TargetLayer;

    /** Datatable mapping pathologies to CT scan target points. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Data", meta = (RowType = "/Script/LOD.EMRCTScanTargetData"))
    TObjectPtr<UDataTable> PathologyToTargetsTable = nullptr;

    /** Baseline speed (normalized units per second) before difficulty scaling. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Tuning", meta = (ClampMin = "0.0"))
    float BaseBarSpeed = 0.3f;

    /** Baseline tolerance window around a target (0..1 normalized). */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Tuning", meta = (ClampMin = "0.0"))
    float BaseTolerance = 0.05f;

    /** Visual size of the target markers drawn over the body image (in slate units). */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|UI")
    FVector2D TargetMarkerSize = FVector2D(10.0f, 10.0f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|UI")
    FSlateBrush TargetMarkerBrush;

    /** Color used when drawing the target markers. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|UI")
    FLinearColor TargetMarkerColor = FLinearColor::Red;

    /** Gameplay tag for CT scan exam event. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Tags", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag CTScanExamTag;

    /** Active target points for the current patient. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|CTScan", meta = (AllowPrivateAccess = "true"))
    TArray<FVector2D> ActiveTargetPoints;

    UPROPERTY(Transient)
    TArray<FEMRCTScanTargetVisual> TargetVisuals;

    /** Current direction of the moving bar (true = forward). */
    bool bMoveForward = true;

    /** Current normalized bar position (0..1). */
    float CurrentBarPosition = 0.0f;

    /** Cached per-difficulty scalars. */
    float CachedSpeedScalar = 1.0f;
    float CachedToleranceScalar = 1.0f;

    FVector2D CachedTargetLayerSize = FVector2D::ZeroVector;
    bool bTargetLayoutDirty = true;
};
