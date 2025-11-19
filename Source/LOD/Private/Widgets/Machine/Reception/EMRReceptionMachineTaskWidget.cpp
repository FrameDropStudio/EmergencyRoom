
#include "Widgets/Machine/Reception/EMRReceptionMachineTaskWidget.h"

#include "EMRTags.h"
#include "AI/EMRPatient.h"
#include "Components/Button.h"
#include "Data/Patient/EMRPatientData.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "Player/EMRPlayerController.h"


void UEMRReceptionMachineTaskWidget::NativeConstruct()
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


	/*if (Button_BloodTest)
	{
		Button_BloodTest->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnBloodTestButtonClicked);
	}*/

	if (Button_UrineDipstick)
	{
		Button_UrineDipstick->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnUrineDipstickButtonClicked);
	}

	if (Button_Troponin)
	{
		Button_Troponin->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnTroponinButtonClicked);
	}

	if (Button_Glucose)
	{
		Button_Glucose->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnGlucoseButtonClicked);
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

	if (Button_UrineDipstick)
	{
		Button_UrineDipstick->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnUrineDipstickButtonClicked);
	}

	if (Button_Troponin)
	{
		Button_Troponin->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnTroponinButtonClicked);
	}

	if (Button_Glucose)
	{
		Button_Glucose->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnGlucoseButtonClicked);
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
        PreselectMissingRequiredExams();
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


void UEMRReceptionMachineTaskWidget::PreselectMissingRequiredExams()
{
        if (!CurrentPatient)
        {
                return;
        }

        UWorld* World = GetWorld();
        if (!World)
        {
                return;
        }

        UGameInstance* GameInstance = World->GetGameInstance();
        if (!GameInstance)
        {
                return;
        }

        UEMRExamQueueSubsystem* ExamSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>();
        if (!ExamSubsystem)
        {
                return;
        }

        const FGameplayTagContainer MissingExams = ExamSubsystem->GetMissingRequiredExamsForPatient(CurrentPatient);
        TArray<FGameplayTag> MissingExamTags;
        MissingExams.GetGameplayTagArray(MissingExamTags);

        for (const FGameplayTag& ExamTag : MissingExamTags)
        {
                if (!ExamTag.IsValid() || SelectedExams.Contains(ExamTag))
                {
                        continue;
                }

                SelectedExams.Add(ExamTag);

                if (UButton** ButtonPtr = ExamButtonMap.Find(ExamTag))
                {
                        UpdateButtonVisuals(*ButtonPtr, ExamTag);
                }
        }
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
	ToggleExamSelection(EMRTags::Machine::XRay::Root);
}

void UEMRReceptionMachineTaskWidget::OnCTScanButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::CTScan::Root);
}

void UEMRReceptionMachineTaskWidget::OnUltrasoundButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Ultrasound::Root);
}

void UEMRReceptionMachineTaskWidget::OnElectrocardiogramButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Electrocardiogram::Root);
}

void UEMRReceptionMachineTaskWidget::OnOximeterButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::Oximeter::Root);
}

/*void UEMRReceptionMachineTaskWidget::OnBloodTestButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::::BloodTest);
}*/

void UEMRReceptionMachineTaskWidget::OnUrineDipstickButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
}

void UEMRReceptionMachineTaskWidget::OnTroponinButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
}

void UEMRReceptionMachineTaskWidget::OnGlucoseButtonClicked()
{
	ToggleExamSelection(EMRTags::Machine::LabAnalyzer::Root);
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
