#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "Data/EMRNightShiftDefinition.h"
#include "EMRUltrasoundMachineTaskWidget.generated.h"

class UButton;
class UImage;
class USlider;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class AEMRPatient;

/**
 * Mini-game widget for the Ultrasound machine.
 * Players must align three sliders (Gain, Depth, Focus) close to randomly generated targets
 * to reduce noise on the ultrasound material and validate the exam.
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

    /** Button bindings */
    void BindInput();
    void UnbindInput();

    UFUNCTION()
    void OnValidateButtonClicked();

    UFUNCTION()
    void OnCloseButtonClicked();

    UFUNCTION()
    void OnGainValueChanged(float NewValue);

    UFUNCTION()
    void OnDepthValueChanged(float NewValue);

    UFUNCTION()
    void OnFocusValueChanged(float NewValue);

    /** Helpers */
    void ApplyMaterialForPatientPathology();
    void InitializeTargets();
    void UpdateDifficultyTunables();
    void UpdateNoiseFromSliders();
    bool TryLockSlider(USlider* Slider, float TargetValue, bool& bLockFlag);
    void ResetSliderState(USlider* Slider);
    float GenerateInitialSliderValue(float TargetValue) const;

    float GetCurrentDifficultyStepScalar() const;
    float GetCurrentDifficultyToleranceScalar() const;
    EEMRNightShiftDifficultyTier GetCurrentDifficultyTier() const;

    /** UI bindings */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> Image_Ultrasound;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Gain;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Depth;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> Slider_Focus;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Validate;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Close;
	

    /** Mapping pathologies to ultrasound materials (flipbook + noise parameter). */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Data", meta = (Categories = "EMR.Patient.Pathology"))
    TMap<FGameplayTag, UMaterialInterface*> PathologyToUltrasoundMaterialMap;

    /** Gameplay tag for the ultrasound exam event. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tags", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag UltrasoundExamTag;

    /** Base visual noise values. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float BaseNoiseAmount = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float MinNoiseAmount = 0.05f;

    /** Base tolerance window and slider step before difficulty scaling. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float BaseTolerance = 0.05f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.001"))
    float BaseStepSize = 0.05f;

    /** Minimum tolerance expressed in multiples of the step to avoid unreachable targets. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float ToleranceStepMultiplier = 1.0f;

    /** Portion of a step considered "grace" where noise stays at its minimum. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0"))
    float NoiseGraceFractionOfStep = 0.5f;

    /** Randomization range for slider targets. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TargetMinValue = 0.1f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TargetMaxValue = 0.9f;

    /** Visual feedback for locked/unlocked sliders. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning")
    FLinearColor LockedSliderColor = FLinearColor(0.1f, 0.9f, 0.1f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning")
    FLinearColor UnlockedSliderColor = FLinearColor::White;

    /** Target values */
    float TargetGain = 0.0f;
    float TargetDepth = 0.0f;
    float TargetFocus = 0.0f;

    /** Initial placement tuning to vary slider start positions. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float InitialSliderMinValue = 0.15f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float InitialSliderMaxValue = 0.85f;

    /** Minimum distance from target to keep initial noise high without touching extremes. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float InitialOffsetFromTarget = 0.2f;

    /** Cached difficulty-scaled tunables. */
    float CurrentTolerance = 0.05f;
    float CurrentStepSize = 0.05f;

    /** Per-slider lock state. */
    bool bGainLocked = false;
    bool bDepthLocked = false;
    bool bFocusLocked = false;

    /** Normalization factor for the current set of randomized targets. */
    float MaxAverageTargetError = 1.0f;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> UltrasoundMaterialInstance;

    /** Prevents recursive slider updates when snapping values. */
    bool bIsSynchronizingSliderValue = false;

    /** Value helpers */
    float GetSnappedValue(float RawValue) const;
    float SyncSliderToStep(USlider* Slider, float RawValue);
    float ComputeAverageError(float GainValue, float DepthValue, float FocusValue) const;
};
