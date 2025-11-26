#include "UI/Machines/PatientCaller/EMRPatientCallerMachineTaskWidget.h"

#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/VerticalBox.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "Environment/EMRWaitingSeatComponent.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "UI/Machines/PatientCaller/EMRPatientCallerEntryWidget.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Interaction/EMRBaseMachine.h"
#include "EngineUtils.h"

UEMRPatientCallerMachineTaskWidget::UEMRPatientCallerMachineTaskWidget()
{
    PatientEntryWidgetClass = UEMRPatientCallerEntryWidget::StaticClass();
}

void UEMRPatientCallerMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshPatientEntries();
}

void UEMRPatientCallerMachineTaskWidget::NativeDestruct()
{
    ClearPatientEntries();

    if (WaitingRoomManager.IsValid())
    {
        WaitingRoomManager->OnSeatAssigned.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnSeatAssigned);
        WaitingRoomManager->OnSeatReleased.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnSeatReleased);
        WaitingRoomManager->OnPatientCalled.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnPatientCalled);
    }

    WaitingRoomManager = nullptr;

    Super::NativeDestruct();
}

void UEMRPatientCallerMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    RefreshPatientEntries();
}

void UEMRPatientCallerMachineTaskWidget::RefreshPatientEntries()
{
    ClearPatientEntries();

    UEMRWaitingRoomManagerComponent* Manager = ResolveWaitingRoomManager();
    if (!Manager)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] No WaitingRoomManager found"));
        return;
    }

    if (!PatientEntryWidgetClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[PatientCaller] PatientEntryWidgetClass not set"));
        return;
    }

    const TArray<FEMRWaitingPatientEntry> WaitingPatients = Manager->GetNextCallablePatients(MaxDisplayedPatients);
    for (const FEMRWaitingPatientEntry& Entry : WaitingPatients)
    {
        AEMRPatient* Patient = Cast<AEMRPatient>(Entry.Patient.Get());
        if (!Patient || !Entry.Seat.IsValid())
        {
            continue;
        }

        UEMRPatientUIController* UIController = NewObject<UEMRPatientUIController>(this);
        if (!UIController)
        {
            continue;
        }

        UIController->BindToPatient(Patient);

        UEMRPatientCallerEntryWidget* EntryWidget = CreateWidget<UEMRPatientCallerEntryWidget>(this, PatientEntryWidgetClass);
        if (!EntryWidget)
        {
            continue;
        }

        EntryWidget->InitializeEntry(Patient, UIController);
        EntryWidget->OnPatientCallRequested.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCallPatientRequested);

        ActiveEntries.Add(EntryWidget);

        if (Box_PatientList)
        {
            Box_PatientList->AddChild(EntryWidget);
        }
    }
}

void UEMRPatientCallerMachineTaskWidget::ClearPatientEntries()
{
    for (UEMRPatientCallerEntryWidget* Entry : ActiveEntries)
    {
        if (Entry)
        {
            Entry->OnPatientCallRequested.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCallPatientRequested);
            Entry->ResetEntry();
            Entry->RemoveFromParent();
        }
    }

    ActiveEntries.Empty();

    if (Box_PatientList)
    {
        Box_PatientList->ClearChildren();
    }
}

UEMRWaitingRoomManagerComponent* UEMRPatientCallerMachineTaskWidget::ResolveWaitingRoomManager()
{
    if (WaitingRoomManager.IsValid())
    {
        return WaitingRoomManager.Get();
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    for (TActorIterator<AEMRWaitingRoomArea> It(World); It; ++It)
    {
        if (AEMRWaitingRoomArea* WaitingArea = *It)
        {
            if (UEMRWaitingRoomManagerComponent* Manager = WaitingArea->GetManagerComponent())
            {
                WaitingRoomManager = Manager;
                Manager->OnSeatAssigned.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnSeatAssigned);
                Manager->OnSeatReleased.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnSeatReleased);
                Manager->OnPatientCalled.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnPatientCalled);
                return Manager;
            }
        }
    }

    return nullptr;
}

bool UEMRPatientCallerMachineTaskWidget::IsReceptionOccupied() const
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    const UGameInstance* GameInstance = World->GetGameInstance();
    if (!GameInstance)
    {
        return false;
    }

    const UEMRNavigationIntentSubsystem* NavigationSubsystem = GameInstance->GetSubsystem<UEMRNavigationIntentSubsystem>();
    if (!NavigationSubsystem)
    {
        return false;
    }

    AActor* ReferenceActor = nullptr;
    if (const APlayerController* PC = GetOwningPlayer())
    {
        ReferenceActor = PC->GetPawn();
    }

    if (!ReferenceActor)
    {
        ReferenceActor = GetOwningPlayer();
    }

    if (AEMRBaseMachine* ReceptionMachine = NavigationSubsystem->FindClosestMachine(ReferenceActor, EMRTags::Machine::Reception))
    {
        return ReceptionMachine->IsOccupied();
    }

    return false;
}

void UEMRPatientCallerMachineTaskWidget::OnSeatAssigned(UEMRWaitingSeatComponent* Seat, AActor* PatientActor)
{
    RefreshPatientEntries();
}

void UEMRPatientCallerMachineTaskWidget::OnSeatReleased(UEMRWaitingSeatComponent* Seat)
{
    RefreshPatientEntries();
}

void UEMRPatientCallerMachineTaskWidget::OnPatientCalled(AActor* PatientActor)
{
    RefreshPatientEntries();
}

void UEMRPatientCallerMachineTaskWidget::OnCallPatientRequested(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    if (IsReceptionOccupied())
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Reception is currently occupied"));
        return;
    }

    if (AEMRPlayerController* PC = GetOwningPlayer<AEMRPlayerController>())
    {
        PC->Server_CallWaitingPatient(Patient);
    }

    RefreshPatientEntries();
}

