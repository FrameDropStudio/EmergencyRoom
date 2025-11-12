// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "EMRMachineInteractionWidget.generated.h"

class UEMRBaseMachineSpecificWidget;
class UEMRPatientFolderWidget;
class UEMRPatientUIController;
class AEMRPatient;
/**
 * 
 */
UCLASS()
class LOD_API UEMRMachineInteractionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Initialize with patient and machine type */
	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	void InitializeMachineInteraction(UEMRPatientUIController* InUIController, const AEMRPatient* Patient, FGameplayTag MachineType);

	/** Called when machine task is completed */
	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	void OnMachineTaskCompleted(const TArray<FGameplayTag>& Results);


	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	void CloseWidget();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Machine", meta = (Categories = "EMR.Machine"))
	TMap<FGameplayTag, TSubclassOf<UEMRBaseMachineSpecificWidget>> MachineWidgetClassMap;
	
	/** Factory method to create the specific machine widget */
	UFUNCTION(BlueprintNativeEvent, Category = "EMR|Machine")
	TSubclassOf<UEMRBaseMachineSpecificWidget> GetMachineWidgetClass(FGameplayTag MachineType) const;

private:
	/** Left panel - Patient information */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRPatientFolderWidget> Widget_PatientFolder;

	/** Right panel - Machine specific widget (dynamically created) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNamedSlot> Slot_MachineWidget;

	UPROPERTY()
	TObjectPtr<UEMRPatientUIController> UIController;

	UPROPERTY()
	TObjectPtr<UEMRBaseMachineSpecificWidget> CurrentMachineWidget;

	UPROPERTY()
	TObjectPtr<const AEMRPatient> CurrentPatient;

	FGameplayTag CurrentMachineType;
};
