#include "UI/Machines/PatientCaller/EMRPatientCallerEntryWidget.h"

#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "UI/Patient/EMRPatientFolderWidget.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/Patient/EMRPatient.h"

UEMRPatientCallerEntryWidget::UEMRPatientCallerEntryWidget()
{
    PatientFolderWidgetClass = UEMRPatientFolderWidget::StaticClass();
}

void UEMRPatientCallerEntryWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (!RootBox)
    {
        BuildLayout();
    }
}

void UEMRPatientCallerEntryWidget::NativeDestruct()
{
    ClearEntry();

    Super::NativeDestruct();
}

void UEMRPatientCallerEntryWidget::InitializeEntry(AEMRPatient* InPatient, UEMRPatientUIController* InUIController)
{
    ClearEntry();

    if (!InPatient || !InUIController)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Invalid initialization parameters"));
        return;
    }

    Patient = InPatient;
    UIController = InUIController;

    if (!RootBox)
    {
        BuildLayout();
    }

    if (FolderSlot && PatientFolderWidgetClass)
    {
        PatientFolderWidget = WidgetTree->ConstructWidget<UEMRPatientFolderWidget>(PatientFolderWidgetClass);
        if (PatientFolderWidget)
        {
            PatientFolderWidget->InitializePatientFolder(UIController);
            FolderSlot->SetContent(PatientFolderWidget);
        }
    }

    if (Button_Call)
    {
        Button_Call->OnClicked.AddDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
    }

    if (UIController)
    {
        UIController->StartMonitoring();
    }
}

void UEMRPatientCallerEntryWidget::ResetEntry()
{
    ClearEntry();
}

void UEMRPatientCallerEntryWidget::BuildLayout()
{
    if (WidgetTree->RootWidget)
    {
        return;
    }

    RootBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RootBox"));
    WidgetTree->RootWidget = RootBox;

    FolderSlot = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FolderSlot"));
    if (FolderSlot)
    {
        UHorizontalBoxSlot* FolderSlotContainer = RootBox->AddChildToHorizontalBox(FolderSlot);
        if (FolderSlotContainer)
        {
            FolderSlotContainer->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        }
    }

    Button_Call = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Button_Call"));
    if (Button_Call)
    {
        UHorizontalBoxSlot* ButtonSlot = RootBox->AddChildToHorizontalBox(Button_Call);
        if (ButtonSlot)
        {
            ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        }

        Text_CallLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_CallLabel"));
        if (Text_CallLabel)
        {
            Text_CallLabel->SetText(FText::FromString(TEXT("Call")));
            Button_Call->AddChild(Text_CallLabel);
        }
    }
}

void UEMRPatientCallerEntryWidget::ClearEntry()
{
    if (Button_Call)
    {
        Button_Call->OnClicked.RemoveDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
    }

    if (PatientFolderWidget)
    {
        PatientFolderWidget->Cleanup();
        PatientFolderWidget = nullptr;
    }

    if (UIController)
    {
        UIController->StopMonitoring();
        UIController = nullptr;
    }

    Patient.Reset();
}

void UEMRPatientCallerEntryWidget::OnCallButtonClicked()
{
    if (!Patient.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Attempted to call an invalid patient"));
        return;
    }

    OnPatientCallRequested.Broadcast(Patient.Get());
}

