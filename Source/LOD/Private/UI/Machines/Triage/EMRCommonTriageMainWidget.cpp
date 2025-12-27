

#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"

#include "CommonTileView.h"
#include "Characters/Patient/EMRPatient.h"
#include "EngineUtils.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "GameFramework/PlayerController.h"
#include "UI/Machines/Triage/EMRTriagePatientCardListEntry.h"
#include "UI/Machines/Triage/EMRTriagePatientCardObject.h"
#include "UI/Patient/EMRPatientUIController.h"


void UEMRCommonTriageMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][CommonTriage] NativeConstruct widget=%s owningPlayer=%s"),
		*GetName(), GetOwningPlayer() ? *GetOwningPlayer()->GetName() : TEXT("None"));

	if (CommonTileView_PatientCards)
	{
		CommonTileView_PatientCards->OnEntryWidgetReleased().AddUObject(this, &ThisClass::HandleEntryWidgetReleased);
	}

	RefreshPatientCards();
}

void UEMRCommonTriageMainWidget::NativeDestruct()
{
	ClearPatientCards();

	if (CommonTileView_PatientCards)
	{
		CommonTileView_PatientCards->OnEntryWidgetReleased().RemoveAll(this);
	}

	if (WaitingRoomManager.IsValid())
	{
		WaitingRoomManager->OnSeatAssigned.RemoveDynamic(this, &ThisClass::OnSeatAssigned);
		WaitingRoomManager->OnSeatReleased.RemoveDynamic(this, &ThisClass::OnSeatReleased);
		WaitingRoomManager->OnPatientCalled.RemoveDynamic(this, &ThisClass::OnPatientCalled);
	}

	WaitingRoomManager = nullptr;

	Super::NativeDestruct();
}

void UEMRCommonTriageMainWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][CommonTriage] Activated widget=%s owningPlayer=%s"),
		*GetName(), GetOwningPlayer() ? *GetOwningPlayer()->GetName() : TEXT("None"));

	ApplyFocusToPreferredWidget();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		bWasIgnoringLookInput = PlayerController->IsLookInputIgnored();
		PlayerController->SetIgnoreLookInput(true);
	}
}

void UEMRCommonTriageMainWidget::NativeOnDeactivated()
{
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetIgnoreLookInput(bWasIgnoringLookInput);
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->SetShowMouseCursor(false);
	}

	OnTriageWidgetDeactivated.Broadcast();

	Super::NativeOnDeactivated();
}


UWidget* UEMRCommonTriageMainWidget::GetPreferredFocusWidget_Implementation() const
{
	if (!CommonTileView_PatientCards)
	{
		return nullptr;
	}

	if (CommonTileView_PatientCards->GetNumItems() > 0)
	{
		if (UObject* Item = CommonTileView_PatientCards->GetItemAt(0))
		{
			if (UUserWidget* EntryWidget = CommonTileView_PatientCards->GetEntryWidgetFromItem(Item))
			{
				return EntryWidget;
			}
		}
	}

	return CommonTileView_PatientCards;
}

UWidget* UEMRCommonTriageMainWidget::ResolvePreferredFocusWidget() const
{
	return GetPreferredFocusWidget_Implementation();
}

void UEMRCommonTriageMainWidget::ApplyFocusToPreferredWidget()
{
	UWidget* PreferredWidget = ResolvePreferredFocusWidget();
	if (!PreferredWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][CommonTriage] Preferred focus widget not found"));
		return;
	}

	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][CommonTriage] Missing owning player controller when applying focus"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][CommonTriage] Applying focus to %s"), *PreferredWidget->GetName());

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetWidgetToFocus(PreferredWidget->TakeWidget());

	PlayerController->SetInputMode(InputMode);
	PlayerController->SetShowMouseCursor(true);
	PreferredWidget->SetFocus();
}

void UEMRCommonTriageMainWidget::RefreshPatientCards()
{
	ClearPatientCards();

	UEMRWaitingRoomManagerComponent* Manager = ResolveWaitingRoomManager();
	if (!Manager)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CommonTriage] No WaitingRoomManager found"));
		return;
	}

	if (!CommonTileView_PatientCards)
	{
		UE_LOG(LogTemp, Error, TEXT("[CommonTriage] Missing CommonTileView_PatientCards binding"));
		return;
	}

	TArray<FEMRWaitingPatientEntry> WaitingPatients = Manager->GetWaitingPatients();
	WaitingPatients.RemoveAllSwap([](const FEMRWaitingPatientEntry& Entry)
	{
		return !Entry.Patient.IsValid();
	});
	WaitingPatients.Sort([](const FEMRWaitingPatientEntry& Lhs, const FEMRWaitingPatientEntry& Rhs)
	{
		return Lhs.ArrivalTime < Rhs.ArrivalTime;
	});

	for (const FEMRWaitingPatientEntry& Entry : WaitingPatients)
	{
		AEMRPatient* Patient = Cast<AEMRPatient>(Entry.Patient.Get());
		if (!Patient)
		{
			continue;
		}

		UEMRPatientUIController* UIController = NewObject<UEMRPatientUIController>(this);
		if (!UIController)
		{
			continue;
		}

		UIController->BindToPatient(Patient);

		UEMRTriagePatientCardObject* CardObject = NewObject<UEMRTriagePatientCardObject>(this);
		CardObject->Initialize(Patient, UIController);
		PatientCardObjects.Add(CardObject);
		CommonTileView_PatientCards->AddItem(CardObject);
	}
}

void UEMRCommonTriageMainWidget::ClearPatientCards()
{
	for (UObject* ItemObject : PatientCardObjects)
	{
		if (UEMRTriagePatientCardObject* CardObject = Cast<UEMRTriagePatientCardObject>(ItemObject))
		{
			CardObject->Cleanup();
		}
	}

	PatientCardObjects.Empty();

	if (CommonTileView_PatientCards)
	{
		CommonTileView_PatientCards->ClearListItems();
	}
}

UEMRWaitingRoomManagerComponent* UEMRCommonTriageMainWidget::ResolveWaitingRoomManager()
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
				Manager->OnSeatAssigned.AddDynamic(this, &ThisClass::OnSeatAssigned);
				Manager->OnSeatReleased.AddDynamic(this, &ThisClass::OnSeatReleased);
				Manager->OnPatientCalled.AddDynamic(this, &ThisClass::OnPatientCalled);
				return Manager;
			}
		}
	}

	return nullptr;
}

void UEMRCommonTriageMainWidget::OnSeatAssigned(UEMRWaitingSeatComponent* Seat, AActor* PatientActor)
{
	RefreshPatientCards();
}

void UEMRCommonTriageMainWidget::OnSeatReleased(UEMRWaitingSeatComponent* Seat)
{
	RefreshPatientCards();
}

void UEMRCommonTriageMainWidget::OnPatientCalled(AActor* PatientActor)
{
	RefreshPatientCards();
}

void UEMRCommonTriageMainWidget::HandleEntryWidgetReleased(UUserWidget& Widget)
{
	if (UEMRTriagePatientCardListEntry* EntryWidget = Cast<UEMRTriagePatientCardListEntry>(&Widget))
	{
		EntryWidget->ResetEntry();
	}
}
