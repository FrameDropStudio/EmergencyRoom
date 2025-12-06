#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "EMRUltrasoundMachineTaskWidget.generated.h"

class UButton;
class UDataTable;
class UMediaSource;
class UMediaPlayer;
class UMediaTexture;
class USlider;
class UImage;
class AEMRPatient;
class UEMRDifficultyTuningData;

struct FEMRUltrasoundExamData;

USTRUCT(BlueprintType)
struct FEMRUltrasoundTargetValues
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
    float Gain = 0.5f;

    UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
    float Depth = 0.5f;

    UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
    float Focus = 0.5f;
};

/**
 * Mini-game widget for the ultrasound machine.
 * Player must align three knobs (Gain/Depth/Focus) to the hidden target values.
 */
UCLASS()
class LOD_API UEMRUltrasoundMachineTaskWidget : public UEMRBaseMachineTaskWidget
{
    GENERATED_BODY()

public:
    virtual void InitializeMachineWidget(AEMRPatient* Patient) override;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Ultrasound")
    void OnValidateButtonClicked();

    /** Sends the gameplay event to validate the exam via GAS. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Ultrasound")
    void SubmitUltrasoundResult(bool bSuccess);

    /** Exposes the active media asset for binding in Blueprint. */
    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    TSoftObjectPtr<UMediaSource> GetActiveMedia() const { return ActiveMedia; }

    /** Current noise scalar after difficulty adjustment. */
    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    float GetNoiseIntensity() const { return ActiveNoiseIntensity; }

    /** Snap increment applied to all knobs after difficulty scaling. */
    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    float GetKnobStep() const { return CachedKnobStep; }

    /** Tolerance window applied during validation after difficulty scaling. */
    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    float GetTolerance() const { return CachedTolerance; }

private:
    void BindInput();
    void UnbindInput();
    void LoadExamDataFromPatient();
    void ApplyDifficultyScaling();
    bool AreKnobsWithinTolerance(float GainValue, float DepthValue, float FocusValue) const;

    /** UI bindings */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Gain;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Depth;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Focus;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Validate;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> Image_Preview;

    /** Optional media assets wired in the widget blueprint. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|UI")
    TObjectPtr<UMediaPlayer> PreviewMediaPlayer = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|UI")
    TObjectPtr<UMediaTexture> PreviewMediaTexture = nullptr;

    /** Datatable mapping pathologies to ultrasound clips and target values. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Data", meta = (RowType = "/Script/LOD.EMRUltrasoundExamData"))
    TObjectPtr<UDataTable> PathologyToUltrasoundTable = nullptr;

    /** Baseline step for knobs before difficulty scaling. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float BaseKnobStep = 0.05f;

    /** Baseline tolerance window (0..1). Smaller is harder. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float BaseTolerance = 0.08f;

    /** Optional baseline noise intensity when no data row provides one. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float DefaultNoiseIntensity = 0.0f;

    /** Gameplay tag for ultrasound exam event. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tags", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag UltrasoundExamTag;

    /** Runtime state */
    UPROPERTY(BlueprintReadOnly, Category = "EMR|Ultrasound|Data", meta = (AllowPrivateAccess = "true"))
    FEMRUltrasoundTargetValues ActiveTargets;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Ultrasound|Data", meta = (AllowPrivateAccess = "true"))
    TSoftObjectPtr<UMediaSource> ActiveMedia;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Ultrasound|Tuning", meta = (AllowPrivateAccess = "true"))
    float ActiveNoiseIntensity = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Ultrasound|Tuning", meta = (AllowPrivateAccess = "true"))
    float CachedKnobStep = 0.05f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Ultrasound|Tuning", meta = (AllowPrivateAccess = "true"))
    float CachedTolerance = 0.08f;

    /** Runtime media objects to drive the preview. */
    UPROPERTY(Transient)
    TObjectPtr<UMediaPlayer> ActiveMediaPlayer = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMediaTexture> ActiveMediaTexture = nullptr;

    void InitializeMediaObjects();
    void UpdatePreviewBrush();
    void PlayActiveMedia();
};

