#include "UI/Machines/Reception/EMRReceptionMachineTaskWidget.h"

#include "GAS/EMRTags.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"

void UEMRReceptionMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // Build button map
    ExamButtonMap.Add(EMRTags::Abilities::Exam::None, Button_None);
    ExamButtonMap.Add(EMRTags::Abilities::Exam::XRay, Button_XRay);
    ExamButtonMap.Add(EMRTags::Abilities::Exam::CTScan, Button_CTScan);
    ExamButtonMap.Add(EMRTags::Abilities::Exam::Ultrasound, Button_Ultrasound);
    ExamButtonMap.Add(EMRTags::Abilities::Exam::Electrocardiogram, Button_Electrocardiogram);
    ExamButtonMap.Add(EMRTags::Abilities::Exam::LabAnalyzer::Root, Button_BloodTest);

    // Bind exam buttons
    if (Button_None)
    {
        Button_None->OnClicked.AddDynamic(this, &UEMRReceptionMachineTaskWidget::OnNoneButtonClicked);
    }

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

    for (const TPair<FGameplayTag, UButton*>& Pair : ExamButtonMap)
    {
        UpdateButtonVisuals(Pair.Value, Pair.Key);
    }
}

void UEMRReceptionMachineTaskWidget::NativeDestruct()
{
    if (Button_None)
    {
        Button_None->OnClicked.RemoveDynamic(this, &UEMRReceptionMachineTaskWidget::OnNoneButtonClicked);
    }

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

    bNoExamNeeded = false;
    SelectedExams.Empty();
    ExamButtonMap.Empty();

    Super::NativeDestruct();
}

void UEMRReceptionMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    bNoExamNeeded = false;
    SelectedExams.Empty();

    for (const TPair<FGameplayTag, UButton*>& Pair : ExamButtonMap)
    {
        UpdateButtonVisuals(Pair.Value, Pair.Key);
    }
}

void UEMRReceptionMachineTaskWidget::ToggleExamSelection(FGameplayTag ExamTag)
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Invalid exam tag"));
        return;
    }

    if (bNoExamNeeded)
    {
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

    if (UButton** ButtonPtr = ExamButtonMap.Find(ExamTag))
    {
        UpdateButtonVisuals(*ButtonPtr, ExamTag);
    }

    if (UButton** NoneButtonPtr = ExamButtonMap.Find(EMRTags::Abilities::Exam::None))
    {
        UpdateButtonVisuals(*NoneButtonPtr, EMRTags::Abilities::Exam::None);
    }
}

void UEMRReceptionMachineTaskWidget::UpdateButtonVisuals(UButton* Button, FGameplayTag ExamTag)
{
    if (!Button)
    {
        return;
    }

    const bool bIsNoneTag = ExamTag.MatchesTagExact(EMRTags::Abilities::Exam::None);
    const bool bIsSelected = bIsNoneTag ? bNoExamNeeded : SelectedExams.Contains(ExamTag);
    const bool bIsButtonEnabled = !bNoExamNeeded || bIsNoneTag;

    FButtonStyle ButtonStyle = Button->GetStyle();

    const FLinearColor TintColor = bIsSelected ? FLinearColor::Green : FLinearColor::White;
    const FLinearColor DisabledTint = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);

    ButtonStyle.Normal.TintColor = FSlateColor(TintColor);
    ButtonStyle.Pressed.TintColor = FSlateColor(TintColor);
    ButtonStyle.Disabled.TintColor = FSlateColor(DisabledTint);

    Button->SetStyle(ButtonStyle);
    Button->SetIsEnabled(bIsButtonEnabled);
}

void UEMRReceptionMachineTaskWidget::OnValidateButtonClicked()
{
    const TArray<FGameplayTag> Results = GetSelectedExams();

    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] CurrentPatient is NULL"));
        return;
    }

    if (AEMRPlayerController* PC = Cast<AEMRPlayerController>(GetOwningPlayer()))
    {
        PC->Server_CompleteReceptionTask(CurrentPatient, Results, bNoExamNeeded);
        PC->CloseMachineInteractionUI();
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] PlayerController cast failed"));
    }
}

bool UEMRReceptionMachineTaskWidget::IsExamSelected(FGameplayTag ExamTag) const
{
    if (ExamTag.MatchesTagExact(EMRTags::Abilities::Exam::None))
    {
        return bNoExamNeeded;
    }

    return SelectedExams.Contains(ExamTag);
}

TArray<FGameplayTag> UEMRReceptionMachineTaskWidget::GetSelectedExams() const
{
    if (bNoExamNeeded)
    {
        return {EMRTags::Abilities::Exam::None};
    }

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
    return bNoExamNeeded || Results.Num() > 0;
}

void UEMRReceptionMachineTaskWidget::OnNoneButtonClicked()
{
    bNoExamNeeded = !bNoExamNeeded;

    if (bNoExamNeeded)
    {
        SelectedExams.Empty();
    }

    for (const TPair<FGameplayTag, UButton*>& Pair : ExamButtonMap)
    {
        UpdateButtonVisuals(Pair.Value, Pair.Key);
    }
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
