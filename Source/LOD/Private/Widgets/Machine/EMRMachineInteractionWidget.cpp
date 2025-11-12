// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRMachineInteractionWidget.h"
#include "Widgets/Patient/EMRPatientFolderWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"
#include "Widgets/Machine/EMRBaseMachineSpecificWidget.h"
#include "Components/NamedSlot.h"

void UEMRMachineInteractionWidget::NativeConstruct()
{
    Super::NativeConstruct();
}


void UEMRMachineInteractionWidget::NativeDestruct()
{
    CloseWidget();
    Super::NativeDestruct();
}


void UEMRMachineInteractionWidget::InitializeMachineInteraction(UEMRPatientUIController* InUIController, const AEMRPatient* Patient, FGameplayTag MachineType)
{
    if (!InUIController || !Patient || !MachineType.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("[MachineInteraction] Invalid initialization parameters"));
        return;
    }

    UIController = InUIController;
    CurrentPatient = Patient;
    CurrentMachineType = MachineType;

    // Initialize PatientFolder
    if (Widget_PatientFolder)
    {
        Widget_PatientFolder->InitializePatientFolder(UIController);
    }

    // Create and initialize machine-specific widget
    TSubclassOf<UEMRBaseMachineSpecificWidget> MachineWidgetClass = GetMachineWidgetClass(MachineType);
    if (MachineWidgetClass && Slot_MachineWidget)
    {
        CurrentMachineWidget = CreateWidget<UEMRBaseMachineSpecificWidget>(this, MachineWidgetClass);
        if (CurrentMachineWidget)
        {
            Slot_MachineWidget->ClearChildren();
            Slot_MachineWidget->AddChild(CurrentMachineWidget);

            CurrentMachineWidget->InitializeMachineWidget(Patient);
            CurrentMachineWidget->OnTaskCompleted.AddDynamic(this, &UEMRMachineInteractionWidget::OnMachineTaskCompleted);
        }
    }
}


void UEMRMachineInteractionWidget::OnMachineTaskCompleted(const TArray<FGameplayTag>& Results)
{
    // TODO: Send results to GameplayAbility or Machine Queue System
    UE_LOG(LogTemp, Warning, TEXT("[MachineInteraction] Task completed with %d results"), Results.Num());
    
 
    CloseWidget();
}


void UEMRMachineInteractionWidget::CloseWidget()
{
    if (CurrentMachineWidget)
    {
        CurrentMachineWidget->OnTaskCompleted.RemoveDynamic(this, &UEMRMachineInteractionWidget::OnMachineTaskCompleted);
        CurrentMachineWidget = nullptr;
    }

    UIController = nullptr;
    CurrentPatient = nullptr;
}


TSubclassOf<UEMRBaseMachineSpecificWidget> UEMRMachineInteractionWidget::GetMachineWidgetClass_Implementation(FGameplayTag MachineType) const
{
	const TSubclassOf<UEMRBaseMachineSpecificWidget>* FoundClass = MachineWidgetClassMap.Find(MachineType);
	return FoundClass ? *FoundClass : nullptr;
}