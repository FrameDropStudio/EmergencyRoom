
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
	
	// Build button map
	ExamButtonMap.Add(EMRTags::Machine::XRay::Root, Button_XRay);
	ExamButtonMap.Add(EMRTags::Machine::CTScan::Root, Button_CTScan);
	ExamButtonMap.Add(EMRTags::Machine::Ultrasound::Root, Button_Ultrasound);
	ExamButtonMap.Add(EMRTags::Machine::Electrocardiogram::Root, Button_Electrocardiogram);
	ExamButtonMap.Add(EMRTags::Machine::Oximeter::Root, Button_Oximeter);
	ExamButtonMap.Add(EMRTags::Machine::LabAnalyzer::Root, Button_UrineDipstick);
	ExamButtonMap.Add(EMRTags::Machine::LabAnalyzer::Root, Button_Troponin);
	ExamButtonMap.Add(EMRTags::Machine::LabAnalyzer::Root, Button_Glucose);
	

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
	if (Button_XRay)
	{
		Button_XRay->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnXRayButtonClicked);
	}

	if (Button_CTScan)
	{
		Button_CTScan->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnCTScanButtonClicked);
	}

	if (Button_Ultrasound)
	{
		Button_Ultrasound->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnUltrasoundButtonClicked);
	}

	if (Button_Electrocardiogram)
	{
		Button_Electrocardiogram->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnElectrocardiogramButtonClicked);
	}

	if (Button_Oximeter)
	{
		Button_Oximeter->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnOximeterButtonClicked);
	}

	if (Button_UrineDipstick)
	{
		Button_UrineDipstick->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnUrineDipstickButtonClicked);
	}

	if (Button_Troponin)
	{
		Button_Troponin->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnTroponinButtonClicked);
	}

	if (Button_Glucose)
	{
		Button_Glucose->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnGlucoseButtonClicked);
	}

	if (Button_Validate)
	{
		Button_Validate->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnValidateButtonClicked);
	}

	if (Button_Close)
	{
		Button_Close->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineSpecificWidget::OnCloseButtonClicked);
	}

	
	SelectedExams.Empty();
	ExamButtonMap.Empty();
	
    Super::NativeDestruct();
}


void UEMRReceptionMachineSpecificWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);
	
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
    
    if (!CanSubmitResults(Results))
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Cannot submit results"));
        return;
    }

    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] No patient assigned"));
        return;
    }
	
    UEMRExamQueueSubsystem* QueueSubsystem = GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>();
    if (QueueSubsystem)
    {
        QueueSubsystem->AddPatientToExamQueue(CurrentPatient, Results);
        UE_LOG(LogTemp, Log, TEXT("[ReceptionWidget] Added patient to queue with %d exams"), Results.Num());
    }

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(PC))
		{
			EMRPC->CloseMachineInteractionUI();
		}
	}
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
	ToggleExamSelection(EMRTags::Machine::XRay::Root);
}

void UEMRReceptionMachineSpecificWidget::OnCTScanButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::CTScan::Root);
}

void UEMRReceptionMachineSpecificWidget::OnUltrasoundButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Ultrasound::Root);
}

void UEMRReceptionMachineSpecificWidget::OnElectrocardiogramButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Electrocardiogram::Root);
}

void UEMRReceptionMachineSpecificWidget::OnOximeterButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Oximeter::Root);
}

/*void UEMRReceptionMachineSpecificWidget::OnBloodTestButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::::BloodTest);
}*/

void UEMRReceptionMachineSpecificWidget::OnUrineDipstickButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
}

void UEMRReceptionMachineSpecificWidget::OnTroponinButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
}

void UEMRReceptionMachineSpecificWidget::OnGlucoseButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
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
