#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Styling/SlateTypes.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "TimerManager.h"
#include "EMRReceptionMachineTaskWidget.generated.h"

class UEMRExamQueueSubsystem;
class UButton;
class UImage;
class UEMRPatientFolderWidget;
class UEMRPatientUIController;

/**
 * Widget for Reception machine minigame
 * Player selects appropriate medical exams based on patient's pathology
 */
UCLASS()
class LOD_API UEMRReceptionMachineTaskWidget : public UEMRBaseMachineTaskWidget
{
    GENERATED_BODY()

public:
    virtual void InitializeMachineWidget(AEMRPatient* Patient) override;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    /** Validate selected exams before submission */
    virtual bool CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const override;

    /** Toggle exam selection state */
    UFUNCTION(BlueprintCallable, Category = "EMR|Reception")
    void ToggleExamSelection(FGameplayTag ExamTag);

    /** Called when validate button is clicked */
    UFUNCTION(BlueprintCallable, Category = "EMR|Reception")
    void OnValidateButtonClicked();

    /** Check if an exam is currently selected */
    UFUNCTION(BlueprintPure, Category = "EMR|Reception")
    bool IsExamSelected(FGameplayTag ExamTag) const;

    /** Get currently selected exams */
    UFUNCTION(BlueprintPure, Category = "EMR|Reception")
    TArray<FGameplayTag> GetSelectedExams() const;

    /** Get patient pathologies for chart display */
    UFUNCTION(BlueprintPure, Category = "EMR|Reception")
    FGameplayTagContainer GetPatientPathologies() const;

    /** Update button visual state based on selection */
    UFUNCTION(BlueprintCallable, Category = "EMR|Reception")
    void UpdateButtonVisuals(UButton* Button, FGameplayTag ExamTag);

    /** Get required exams for the patient's pathologies */
    FGameplayTagContainer GetRequiredExamsForPatient(bool& bOutHasRequirementData) const;

    /** Verify the selected exams satisfy the patient requirements */
    bool DoesSelectionMatchRequirements(const FGameplayTagContainer& RequiredExams, const TArray<FGameplayTag>& SelectedResults, bool bSelectedNone) const;

    /** Play feedback when the validation fails */
    void PlayValidateErrorFeedback();

    /** Restore validate button visuals after feedback */
    void ResetValidateButtonVisuals();

private:
    /** Map exam tags to buttons for visual updates */
    UPROPERTY()
    TMap<FGameplayTag, UButton*> ExamButtonMap;

    /** Currently selected exams */
    UPROPERTY()
    TSet<FGameplayTag> SelectedExams;

    UPROPERTY()
    bool bNoExamNeeded = false;

    /** Cached validate button style for reset after error feedback */
    FButtonStyle DefaultValidateButtonStyle;

    /** Timer handle for resetting the validate button visuals */
    FTimerHandle ValidateErrorTimerHandle;

    /** Duration of the error flash on the validate button */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reception")
    float ValidateErrorFlashDuration = 0.35f;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRPatientFolderWidget> Widget_PatientFolder;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_None;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_XRay;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_CTScan;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Ultrasound;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Electrocardiogram;

    // LabAnalyzer
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_BloodTest;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Validate;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Close;

    UFUNCTION()
    void OnNoneButtonClicked();

    UFUNCTION()
    void OnXRayButtonClicked();

    UFUNCTION()
    void OnCTScanButtonClicked();

    UFUNCTION()
    void OnUltrasoundButtonClicked();

    UFUNCTION()
    void OnElectrocardiogramButtonClicked();

    UFUNCTION()
    void OnBloodTestButtonClicked();

    UFUNCTION()
    void OnCloseButtonClicked();

    void InitializePatientFolder(AEMRPatient* Patient);

    void CleanupPatientFolder();

    UPROPERTY()
    TObjectPtr<UEMRPatientUIController> PatientUIController;
};
