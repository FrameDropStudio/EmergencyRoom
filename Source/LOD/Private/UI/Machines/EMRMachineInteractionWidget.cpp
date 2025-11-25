#include "UI/Machines/EMRMachineInteractionWidget.h"

#include "Components/NamedSlot.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"


void UEMRMachineInteractionWidget::NativeConstruct()
{
    Super::NativeConstruct();
}


void UEMRMachineInteractionWidget::NativeDestruct()
{
    CurrentMachineWidget = nullptr;
    CurrentPatient = nullptr;

    Super::NativeDestruct();
}


void UEMRMachineInteractionWidget::InitializeMachineInteraction(AEMRPatient* Patient, FGameplayTag MachineType)
{
    if (!Patient || !MachineType.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("[MachineInteraction] Invalid initialization parameters"));
        return;
    }

    CurrentPatient = Patient;

    // Create and initialize machine-specific widget
    TSubclassOf<UEMRBaseMachineTaskWidget> MachineWidgetClass = GetMachineWidgetClass(MachineType);
    if (MachineWidgetClass && Slot_MachineWidget)
    {
        CurrentMachineWidget = CreateWidget<UEMRBaseMachineTaskWidget>(this, MachineWidgetClass);
        if (CurrentMachineWidget)
        {
            Slot_MachineWidget->ClearChildren();
            Slot_MachineWidget->AddChild(CurrentMachineWidget);

            CurrentMachineWidget->InitializeMachineWidget(Patient);
        }
    }
}


TSubclassOf<UEMRBaseMachineTaskWidget> UEMRMachineInteractionWidget::GetMachineWidgetClass_Implementation(FGameplayTag MachineType) const
{
    const TSubclassOf<UEMRBaseMachineTaskWidget>* FoundClass = MachineWidgetClassMap.Find(MachineType);
    return FoundClass ? *FoundClass : nullptr;
}
