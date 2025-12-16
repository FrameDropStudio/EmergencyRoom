#include "UI/Machines/PatientCaller/EMRPatientCallerMachineTaskWidget.h"

#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"
#include "Components/TileView.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "UI/Machines/PatientCaller/EMRPatientCallerEntryItem.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Interaction/EMRBaseMachine.h"
#include "EngineUtils.h"
#include "UI/Machines/PatientCaller/EMRPatientCallerEntryWidget.h"


UEMRPatientCallerMachineTaskWidget::UEMRPatientCallerMachineTaskWidget()
{
}


void UEMRPatientCallerMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (TileView_PatientList)
    {
        TileView_PatientList->OnEntryWidgetGenerated().AddUObject(this, &UEMRPatientCallerMachineTaskWidget::HandleEntryWidgetGenerated);
        TileView_PatientList->OnEntryWidgetReleased().AddUObject(this, &UEMRPatientCallerMachineTaskWidget::HandleEntryWidgetReleased);
    }

    if (Button_Close)
    {
        Button_Close->OnClicked.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCloseButtonClicked);
    }

    RefreshPatientEntries();
}


void UEMRPatientCallerMachineTaskWidget::NativeDestruct()
{
    if (Button_Close)
    {
        Button_Close->OnClicked.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCloseButtonClicked);
    }

    ClearPatientEntries();

    if (TileView_PatientList)
    {
        TileView_PatientList->OnEntryWidgetGenerated().RemoveAll(this);
        TileView_PatientList->OnEntryWidgetReleased().RemoveAll(this);
    }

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

    if (!PatientEntryWidgetClass || !TileView_PatientList)
    {
        UE_LOG(LogTemp, Error, TEXT("[PatientCaller] Missing PatientEntryWidgetClass or TileView binding"));
        return;
    }

    const TArray<FEMRWaitingPatientEntry> WaitingPatients = Manager->GetNextCallablePatients();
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

        UEMRPatientCallerEntryItem* Item = NewObject<UEMRPatientCallerEntryItem>(this);
        Item->Initialize(Patient, UIController);
        PatientEntryItems.Add(Item);
        TileView_PatientList->AddItem(Item);
    }
}


void UEMRPatientCallerMachineTaskWidget::ClearPatientEntries()
{
    for (UObject* ItemObject : PatientEntryItems)
    {
        if (UEMRPatientCallerEntryItem* Item = Cast<UEMRPatientCallerEntryItem>(ItemObject))
        {
            Item->Cleanup();
        }
    }

    PatientEntryItems.Empty();

    if (TileView_PatientList)
    {
        TileView_PatientList->ClearListItems();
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
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Cannot check reception occupancy: missing world context"));
        return true;
    }

    const UGameInstance* GameInstance = World->GetGameInstance();
    if (!GameInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Cannot check reception occupancy: missing game instance"));
        return true;
    }

    const UEMRNavigationIntentSubsystem* NavigationSubsystem = GameInstance->GetSubsystem<UEMRNavigationIntentSubsystem>();
    if (!NavigationSubsystem)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Cannot check reception occupancy: navigation subsystem unavailable"));
        return true;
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

    UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Cannot check reception occupancy: no reception machine found"));
    return true;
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
    CloseWidget();
}


void UEMRPatientCallerMachineTaskWidget::OnCloseButtonClicked()
{
    CloseWidget();
}


void UEMRPatientCallerMachineTaskWidget::CloseWidget()
{
    AEMRPlayerController* PlayerController = GetOwningPlayer<AEMRPlayerController>();
    if (!PlayerController)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCaller] Unable to close widget: missing owning player controller"));
        return;
    }

    PlayerController->CloseMachineInteractionUI();
}


void UEMRPatientCallerMachineTaskWidget::HandleEntryWidgetGenerated(UUserWidget& Widget)
{
    if (UEMRPatientCallerEntryWidget* EntryWidget = Cast<UEMRPatientCallerEntryWidget>(&Widget))
    {
        EntryWidget->OnPatientCallRequested.AddDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCallPatientRequested);
    }
}


void UEMRPatientCallerMachineTaskWidget::HandleEntryWidgetReleased(UUserWidget& Widget)
{
    if (UEMRPatientCallerEntryWidget* EntryWidget = Cast<UEMRPatientCallerEntryWidget>(&Widget))
    {
        EntryWidget->OnPatientCallRequested.RemoveDynamic(this, &UEMRPatientCallerMachineTaskWidget::OnCallPatientRequested);
        EntryWidget->ResetEntry();
    }
}
