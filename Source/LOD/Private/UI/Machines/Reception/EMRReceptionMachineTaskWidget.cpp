#include "UI/Machines/Reception/EMRReceptionMachineTaskWidget.h"

#include "GAS/EMRTags.h"
#include "Framework/EMRAssetManager.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Components/Button.h"
#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "TimerManager.h"
#include "UI/Patient/EMRPatientFolderWidget.h"
#include "UI/Patient/EMRPatientUIController.h"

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
        DefaultValidateButtonStyle = Button_Validate->GetStyle();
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

    CleanupPatientFolder();

    bNoExamNeeded = false;
    SelectedExams.Empty();
    ExamButtonMap.Empty();

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ValidateErrorTimerHandle);
    }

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

    InitializePatientFolder(Patient);
}

void UEMRReceptionMachineTaskWidget::InitializePatientFolder(AEMRPatient* Patient)
{
    CleanupPatientFolder();

    if (!Widget_PatientFolder)
    {
        UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] Widget_PatientFolder is NULL (not bound)"));
        return;
    }

    if (!Patient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Cannot initialize patient folder with null patient"));
        return;
    }

    PatientUIController = NewObject<UEMRPatientUIController>(this);
    if (!PatientUIController)
    {
        UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] Failed to create PatientUIController"));
        return;
    }

    PatientUIController->BindToPatient(Patient);
    PatientUIController->StartMonitoring();

    Widget_PatientFolder->InitializePatientFolder(PatientUIController);
}

void UEMRReceptionMachineTaskWidget::CleanupPatientFolder()
{
    if (Widget_PatientFolder)
    {
        Widget_PatientFolder->Cleanup();
    }

    if (PatientUIController)
    {
        PatientUIController->StopMonitoring();
        PatientUIController = nullptr;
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

    if (!CanSubmitResults_Implementation(Results))
    {
        PlayValidateErrorFeedback();
        return;
    }

    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Error, TEXT("[ReceptionWidget] CurrentPatient is NULL"));
        PlayValidateErrorFeedback();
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
        PlayValidateErrorFeedback();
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
    bool bHasRequirements = false;
    const FGameplayTagContainer RequiredExams = GetRequiredExamsForPatient(bHasRequirements);

    if (bHasRequirements && !DoesSelectionMatchRequirements(RequiredExams, Results, bNoExamNeeded))
    {
        return false;
    }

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

FGameplayTagContainer UEMRReceptionMachineTaskWidget::GetRequiredExamsForPatient(bool& bOutHasRequirementData) const
{
    bOutHasRequirementData = false;
    FGameplayTagContainer RequiredExams;

    const UEMRPatientData* PatientData = CurrentPatient ? CurrentPatient->GetPatientData() : nullptr;
    if (!PatientData)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Missing patient data while checking exam requirements"));
        return RequiredExams;
    }

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig) || LoadedSubsystemConfig.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] SubsystemConfig not loaded - cannot validate exam requirements"));
        return RequiredExams;
    }

    UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetExamRequirementsFromPathologyTable();
    if (!MappingTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ReceptionWidget] Exam requirements table is not set"));
        return RequiredExams;
    }

    static const FString Context(TEXT("ReceptionExamRequirements"));
    TArray<FEMRExamRequirementsForPathologyMapping*> Rows;
    MappingTable->GetAllRows(Context, Rows);

    for (const FGameplayTag& Pathology : PatientData->GetPathologies())
    {
        for (const FEMRExamRequirementsForPathologyMapping* Row : Rows)
        {
            if (!Row || !Row->Pathology.IsValid())
            {
                continue;
            }

            const bool bPathologyMatches = Row->bMatchByHierarchy ? Pathology.MatchesTag(Row->Pathology) : Pathology == Row->Pathology;
            if (!bPathologyMatches)
            {
                continue;
            }

            bOutHasRequirementData = true;
            RequiredExams.AppendTags(Row->RequiredExams);
        }
    }

    return RequiredExams;
}


bool UEMRReceptionMachineTaskWidget::DoesSelectionMatchRequirements(const FGameplayTagContainer& RequiredExams, const TArray<FGameplayTag>& SelectedResults, bool bSelectedNone) const
{
    if (RequiredExams.IsEmpty())
    {
        return bSelectedNone;
    }

    if (SelectedResults.Num() != RequiredExams.Num())
    {
        return false;
    }

    FGameplayTagContainer SelectedTags;
    for (const FGameplayTag& ResultTag : SelectedResults)
    {
        SelectedTags.AddTag(ResultTag);
    }

    for (const FGameplayTag& RequiredTag : RequiredExams)
    {
        if (!SelectedTags.HasTagExact(RequiredTag))
        {
            return false;
        }
    }

    return true;
}

void UEMRReceptionMachineTaskWidget::PlayValidateErrorFeedback()
{
    if (!Button_Validate)
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ValidateErrorTimerHandle);
    }

    FButtonStyle ErrorStyle = Button_Validate->GetStyle();
    ErrorStyle.Normal.TintColor = FSlateColor(FLinearColor::Red);
    ErrorStyle.Pressed.TintColor = FSlateColor(FLinearColor::Red);
    ErrorStyle.Hovered.TintColor = FSlateColor(FLinearColor::Red);

    Button_Validate->SetStyle(ErrorStyle);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(ValidateErrorTimerHandle, this, &UEMRReceptionMachineTaskWidget::ResetValidateButtonVisuals, ValidateErrorFlashDuration, false);
    }
}

void UEMRReceptionMachineTaskWidget::ResetValidateButtonVisuals()
{
    if (Button_Validate)
    {
        Button_Validate->SetStyle(DefaultValidateButtonStyle);
    }
}
