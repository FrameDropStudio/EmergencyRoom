// EMRReceptionMachineSpecificWidget.cpp
#include "Widgets/Machine/EMRReceptionMachineSpecificWidget.h"

#include "EMRTags.h"
#include "AI/EMRPatient.h"
#include "Components/Button.h"
#include "Data/Patient/EMRPatientData.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "Player/EMRPlayerController.h"


void UEMRReceptionMachineSpecificWidget::NativeConstruct()
{
    Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>();
	}
	
	// Build button map
	ExamButtonMap.Add(EMRTags::Abilities::Exam::XRay, Button_XRay);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::CTScan, Button_CTScan);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::Ultrasound, Button_Ultrasound);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::Electrocardiogram, Button_Electrocardiogram);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::Oximeter, Button_Oximeter);
	//ExamButtonMap.Add(EMRTags::Abilities::Exam::BloodTest, Button_BloodTest);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::UrineDipstick, Button_UrineDipstick);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::Troponin, Button_Troponin);
	ExamButtonMap.Add(EMRTags::Abilities::Exam::Glucose, Button_Glucose);
	

	// Bind exam buttons
	if (Button_XRay)
	{
		Button_XRay->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnXRayButtonClicked);
	}

	if (Button_CTScan)
	{
		Button_CTScan->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnCTScanButtonClicked);
	}

	if (Button_Ultrasound)
	{
		Button_Ultrasound->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnUltrasoundButtonClicked);
	}

	if (Button_Electrocardiogram)
	{
		Button_Electrocardiogram->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnElectrocardiogramButtonClicked);
	}

	if (Button_Oximeter)
	{
		Button_Oximeter->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnOximeterButtonClicked);
	}


	/*if (Button_BloodTest)
	{
		Button_BloodTest->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnBloodTestButtonClicked);
	}*/

	if (Button_UrineDipstick)
	{
		Button_UrineDipstick->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnUrineDipstickButtonClicked);
	}

	if (Button_Troponin)
	{
		Button_Troponin->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnTroponinButtonClicked);
	}

	if (Button_Glucose)
	{
		Button_Glucose->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnGlucoseButtonClicked);
	}
	
	if (Button_Validate)
	{
		Button_Validate->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnValidateButtonClicked);
	}

	if (Button_Close)
	{
		Button_Close->OnClicked.AddDynamic(this, &UEMRReceptionMachineSpecificWidget::OnCloseButtonClicked);
	}
}


void UEMRReceptionMachineSpecificWidget::NativeDestruct()
{
    SelectedExams.Empty();
    Super::NativeDestruct();
}


void UEMRReceptionMachineSpecificWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    if (!Patient)
    {
        return;
    }

    const UEMRPatientData* PatientData = Patient->GetPatientData();
    if (!PatientData)
    {
        return;
    }

    // Reset selection
    SelectedExams.Empty();
}


void UEMRReceptionMachineSpecificWidget::ToggleExamSelection(FGameplayTag ExamTag)
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Invalid exam tag"));
        return;
    }

    if (SelectedExams.Contains(ExamTag))
    {
        SelectedExams.Remove(ExamTag);
        UE_LOG(LogTemp, Log, TEXT("[ReceptionWidget] Deselected exam: %s"), *ExamTag.ToString());
    }
    else
    {
        SelectedExams.Add(ExamTag);
        UE_LOG(LogTemp, Log, TEXT("[ReceptionWidget] Selected exam: %s"), *ExamTag.ToString());
    }

	// Update button visual
	if (UButton** ButtonPtr = ExamButtonMap.Find(ExamTag))
	{
		UpdateButtonVisuals(*ButtonPtr, ExamTag);
	}
}


void UEMRReceptionMachineSpecificWidget::UpdateButtonVisuals(UButton* Button, FGameplayTag ExamTag)
{
	if (!Button)
	{
		return;
	}

	const bool bIsSelected = SelectedExams.Contains(ExamTag);

	// Get current button style
	FButtonStyle ButtonStyle = Button->GetStyle();

	// Change tint color based on selection
	FLinearColor TintColor = bIsSelected ? FLinearColor::Green : FLinearColor::White;
    
	ButtonStyle.Normal.TintColor = FSlateColor(TintColor);
	ButtonStyle.Pressed.TintColor = FSlateColor(TintColor);

	// Apply modified style
	Button->SetStyle(ButtonStyle);
}


void UEMRReceptionMachineSpecificWidget::OnValidateButtonClicked()
{
	TArray<FGameplayTag> Results = SelectedExams.Array();

	if (Results.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Cannot validate: no exam selected"));
        
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("❌ No exam selected!"));
		}
		return;
	}

	if (!CurrentPatient)
	{
		UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] No patient assigned"));
		return;
	}

	if (!ExamQueueSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] ExamQueueSubsystem not found"));
		return;
	}

	// Send Patient to Exams Queues
	ExamQueueSubsystem->EnqueuePatientForExams(CurrentPatient, Results);

	UE_LOG(LogTemp, Log, TEXT("[ReceptionWidget] Patient %s enqueued for %d exam(s)"), *CurrentPatient->GetName(), Results.Num());

	// Debug screen
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, 
			FString::Printf(TEXT("✅ Patient enqueued for %d exam(s)"), Results.Num()));
	}

	// Close UI
	OnCloseButtonClicked();
}


bool UEMRReceptionMachineSpecificWidget::IsExamSelected(FGameplayTag ExamTag) const
{
    return SelectedExams.Contains(ExamTag);
}


TArray<FGameplayTag> UEMRReceptionMachineSpecificWidget::GetSelectedExams() const
{
    return SelectedExams.Array();
}


FGameplayTagContainer UEMRReceptionMachineSpecificWidget::GetPatientPathologies() const
{
    if (!CurrentPatient)
    {
        return FGameplayTagContainer::EmptyContainer;
    }

    const UEMRPatientData* PatientData = CurrentPatient->GetPatientData();
    if (!PatientData)
    {
        return FGameplayTagContainer::EmptyContainer;
    }

    return PatientData->GetPathologies();
}


bool UEMRReceptionMachineSpecificWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
    // Needs to select at least 1 exam
    return Results.Num() > 0;
}


void UEMRReceptionMachineSpecificWidget::OnXRayButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::XRay);
}

void UEMRReceptionMachineSpecificWidget::OnCTScanButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::CTScan);
}

void UEMRReceptionMachineSpecificWidget::OnUltrasoundButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::Ultrasound);
}

void UEMRReceptionMachineSpecificWidget::OnElectrocardiogramButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::Electrocardiogram);
}

void UEMRReceptionMachineSpecificWidget::OnOximeterButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::Oximeter);
}

/*void UEMRReceptionMachineSpecificWidget::OnBloodTestButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::BloodTest);
}*/

void UEMRReceptionMachineSpecificWidget::OnUrineDipstickButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::UrineDipstick);
}

void UEMRReceptionMachineSpecificWidget::OnTroponinButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::Troponin);
}

void UEMRReceptionMachineSpecificWidget::OnGlucoseButtonClicked()
{
	ToggleExamSelection(EMRTags::Abilities::Exam::Glucose);
}


void UEMRReceptionMachineSpecificWidget::OnCloseButtonClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[ReceptionWidget] Close button clicked"));

	// Get PlayerController
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(PC))
		{
			EMRPC->CloseMachineInteractionUI();
		}
	}
}
