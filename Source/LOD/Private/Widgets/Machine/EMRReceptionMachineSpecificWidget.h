#pragma once

#include "CoreMinimal.h"
#include "Widgets/Machine/EMRBaseMachineSpecificWidget.h"
#include "GameplayTagContainer.h"
#include "EMRReceptionMachineSpecificWidget.generated.h"

class UEMRExamQueueSubsystem;
class UButton;
class UImage;

/**
 * Widget for Reception machine minigame
 * Player selects appropriate medical exams based on patient's pathology
 */
UCLASS()
class LOD_API UEMRReceptionMachineSpecificWidget : public UEMRBaseMachineSpecificWidget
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

	
private:
	/** Map exam tags to buttons for visual updates */
	UPROPERTY()
	TMap<FGameplayTag, UButton*> ExamButtonMap;
	
    /** Currently selected exams */
    UPROPERTY()
    TSet<FGameplayTag> SelectedExams;

	UPROPERTY()
	TObjectPtr<UEMRExamQueueSubsystem> ExamQueueSubsystem;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_XRay;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_CTScan;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Ultrasound;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Electrocardiogram;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Oximeter;

	
	// LabAnalyzer
	/*UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_BloodTest;*/

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_UrineDipstick;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Troponin;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Glucose;
	
 
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Validate;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Close;



	UFUNCTION()
	void OnXRayButtonClicked();

	UFUNCTION()
	void OnCTScanButtonClicked();

	UFUNCTION()
	void OnUltrasoundButtonClicked();

	UFUNCTION()
	void OnElectrocardiogramButtonClicked();

	UFUNCTION()
	void OnOximeterButtonClicked();
	
	/*UFUNCTION()
	void OnBloodTestButtonClicked();*/

	UFUNCTION()
	void OnUrineDipstickButtonClicked();

	UFUNCTION()
	void OnTroponinButtonClicked();

	UFUNCTION()
	void OnGlucoseButtonClicked();

	UFUNCTION()
	void OnCloseButtonClicked();

	
    /** Map of exam tags to expected count (for validation)
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reception", meta = (Categories = "EMR.Patient.Pathology"))
    TMap<FGameplayTag, int32> PathologyToExamCount; */
};