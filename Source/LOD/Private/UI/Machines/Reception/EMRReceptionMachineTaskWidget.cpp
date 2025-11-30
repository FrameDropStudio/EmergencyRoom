
#include "UI/Machines/Reception/EMRReceptionMachineTaskWidget.h"

#include "GAS/EMRTags.h"
#include "Characters/Patient/EMRPatient.h"
#include "Components/Button.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"


void UEMRReceptionMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();
	
	// Build button map
        ExamButtonMap.Add(EMRTags::Abilities::Exam::XRay, Button_XRay);
        ExamButtonMap.Add(EMRTags::Abilities::Exam::CTScan, Button_CTScan);
        ExamButtonMap.Add(EMRTags::Abilities::Exam::Ultrasound, Button_Ultrasound);
        ExamButtonMap.Add(EMRTags::Abilities::Exam::Electrocardiogram, Button_Electrocardiogram);
        ExamButtonMap.Add(EMRTags::Abilities::Exam::Oximeter, Button_Oximeter);
        ExamButtonMap.Add(EMRTags::Abilities::Exam::LabAnalyzer::Root, Button_BloodTest);

	
	// Bind exam buttons
	if (Button_XRay)
	{
		Button_XRay->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnXRayButtonClicked);
	}

	if (Button_CTScan)
	{
		Button_CTScan->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnCTScanButtonClicked);
	}

	if (Button_Ultrasound)
	{
		Button_Ultrasound->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnUltrasoundButtonClicked);
	}

	if (Button_Electrocardiogram)
	{
		Button_Electrocardiogram->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnElectrocardiogramButtonClicked);
	}

	if (Button_Oximeter)
	{
		Button_Oximeter->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnOximeterButtonClicked);
	}


	if (Button_BloodTest)
	{
		Button_BloodTest->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnBloodTestButtonClicked);
	}
	
	
	if (Button_Validate)
	{
		Button_Validate->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnValidateButtonClicked);
	}

	if (Button_Close)
	{
		Button_Close->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnCloseButtonClicked);
	}
}


void UEMRReceptionMachineTaskWidget::NativeDestruct()
{
	if (Button_XRay)
	{
		Button_XRay->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnXRayButtonClicked);
	}

	if (Button_CTScan)
	{
		Button_CTScan->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnCTScanButtonClicked);
	}

	if (Button_Ultrasound)
	{
		Button_Ultrasound->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnUltrasoundButtonClicked);
	}

	if (Button_Electrocardiogram)
	{
		Button_Electrocardiogram->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnElectrocardiogramButtonClicked);
	}

	if (Button_Oximeter)
	{
		Button_Oximeter->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnOximeterButtonClicked);
	}


	if (Button_BloodTest)
	{
		Button_BloodTest->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnBloodTestButtonClicked);
	}

	
	if (Button_Validate)
	{
		Button_Validate->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnValidateButtonClicked);
	}

	if (Button_Close)
	{
		Button_Close->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnCloseButtonClicked);
	}

	
	SelectedExams.Empty();
	ExamButtonMap.Empty();
	
    Super::NativeDestruct();
}


void UEMRReceptionMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    SelectedExams.Empty();
}


void UEMRReceptionMachineTaskWidget::ToggleExamSelection(FGameplayTag ExamTag)
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Invalid exam tag"));
        return;
    }

    if (SelectedExams.Contains(ExamTag))
    {
        SelectedExams.Remove(ExamTag);
    }
    else
    {
        SelectedExams.Add(ExamTag);
    }

	// Update button visual
	if (UButton** ButtonPtr = ExamButtonMap.Find(ExamTag))
	{
		UpdateButtonVisuals(*ButtonPtr, ExamTag);
	}
}


void UEMRReceptionMachineTaskWidget::UpdateButtonVisuals(UButton* Button, FGameplayTag ExamTag)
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


void UEMRReceptionMachineTaskWidget::OnValidateButtonClicked()
{
	TArray<FGameplayTag> Results = SelectedExams.Array();
    
	if (!CanSubmitResults(Results))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Cannot submit results (validation failed)"));
		return;
	}

	if (!CurrentPatient)
	{
		UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] CurrentPatient is NULL"));
		return;
	}
	

	if (AEMRPlayerController* PC = Cast<AEMRPlayerController>(GetOwningPlayer()))
	{
		PC->Server_CompleteReceptionTask(CurrentPatient, Results);
		PC->CloseMachineInteractionUI();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] PlayerController cast failed"));
	}
}


bool UEMRReceptionMachineTaskWidget::IsExamSelected(FGameplayTag ExamTag) const
{
    return SelectedExams.Contains(ExamTag);
}


TArray<FGameplayTag> UEMRReceptionMachineTaskWidget::GetSelectedExams() const
{
    return SelectedExams.Array();
}


FGameplayTagContainer UEMRReceptionMachineTaskWidget::GetPatientPathologies() const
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


bool UEMRReceptionMachineTaskWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
    // Needs to select at least 1 exam
    return Results.Num() > 0;
}


void UEMRReceptionMachineTaskWidget::OnXRayButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::XRay);
}

void UEMRReceptionMachineTaskWidget::OnCTScanButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::CTScan);
}

void UEMRReceptionMachineTaskWidget::OnUltrasoundButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::Ultrasound);
}

void UEMRReceptionMachineTaskWidget::OnElectrocardiogramButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::Electrocardiogram);
}

void UEMRReceptionMachineTaskWidget::OnOximeterButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::Oximeter);
}


void UEMRReceptionMachineTaskWidget::OnBloodTestButtonClicked()
{
        ToggleExamSelection(EMRTags::Abilities::Exam::LabAnalyzer::Root);
}



void UEMRReceptionMachineTaskWidget::OnCloseButtonClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(PC))
		{
			EMRPC->CloseMachineInteractionUI();
		}
	}
}
