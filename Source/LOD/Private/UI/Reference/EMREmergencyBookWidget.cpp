#include "UI/Reference/EMREmergencyBookWidget.h"

#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Data/EMRTreatmentForPathologyMapping.h"
#include "Framework/EMRAssetManager.h"
#include "Subsystems/EMRLocalizationSubsystem.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "Components/ListView.h"
#include "Characters/Player/EMRPlayerController.h"
#include "GAS/EMRTags.h"
#include "UI/Frontend/Core/EMRFrontendCommonTabListWidgetBase.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"
#include "Input/UIActionBindingHandle.h"

const FName UEMREmergencyBookWidget::TabId_Exams(TEXT("EmergencyBook.Exams"));
const FName UEMREmergencyBookWidget::TabId_Treatments(TEXT("EmergencyBook.Treatments"));

UEMREmergencyBookWidget::UEMREmergencyBookWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bIsBackHandler = true;
    bIsModal = false;

    ExamsTabText = FText::FromString(TEXT("Exams"));
    TreatmentsTabText = FText::FromString(TEXT("Treatments"));
}

void UEMREmergencyBookWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (TabListWidget_BookTabs)
    {
        TabListWidget_BookTabs->OnTabSelected.AddUniqueDynamic(this, &ThisClass::OnBookTabSelected);
        RegisterBookTabs();
    }
}

void UEMREmergencyBookWidget::NativeConstruct()
{
    Super::NativeConstruct();
}

void UEMREmergencyBookWidget::NativeOnActivated()
{
    Super::NativeOnActivated();
    UE_LOG(LogTemp, Log, TEXT("[EmergencyBook] Activated widget=%s owningPlayer=%s"), *GetName(), *GetNameSafe(GetOwningPlayer()));

    RefreshBookEntries();
    RegisterBookTabs();
    SelectTabForDisplayMode();
}

void UEMREmergencyBookWidget::NativeOnDeactivated()
{
    UE_LOG(LogTemp, Log, TEXT("[EmergencyBook] Deactivated widget=%s owningPlayer=%s"), *GetName(), *GetNameSafe(GetOwningPlayer()));
    Super::NativeOnDeactivated();

    if (AEMRPlayerController* PlayerController = GetOwningPlayer<AEMRPlayerController>())
    {
        UE_LOG(LogTemp, Log, TEXT("[EmergencyBook] Deactivated -> request CloseEmergencyBook on PC=%s"), *GetNameSafe(PlayerController));
        PlayerController->CloseEmergencyBook();
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[EmergencyBook] Deactivated -> no owning player controller"));
    }
}

bool UEMREmergencyBookWidget::NativeOnHandleBackAction()
{
    UE_LOG(LogTemp, Log, TEXT("[EmergencyBook] BackAction handled by CommonUI for widget=%s"), *GetName());
    return Super::NativeOnHandleBackAction();
}

TOptional<FUIInputConfig> UEMREmergencyBookWidget::GetDesiredInputConfig() const
{
    // Keep gameplay input active while this widget is displayed.
    return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::CapturePermanently);
}

void UEMREmergencyBookWidget::RefreshBookEntries()
{
    BookEntries.Reset();

    UEMRLocalizationSubsystem* LocalizationSubsystem = GetWorld()
        ? GetWorld()->GetGameInstance()->GetSubsystem<UEMRLocalizationSubsystem>()
        : nullptr;

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig) || LoadedSubsystemConfig.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EmergencyBook] SubsystemConfig not loaded; unable to build entries"));
        return;
    }

    BuildEntriesFromSubsystemConfig(LoadedSubsystemConfig[0], LocalizationSubsystem);

    BookEntries.Sort([](const FEmergencyBookEntry& A, const FEmergencyBookEntry& B)
    {
        return A.PathologyName.ToString() < B.PathologyName.ToString();
    });

    RebuildListView();

    OnBookEntriesRefreshed();
}


void UEMREmergencyBookWidget::ShowExamRequirements()
{
    CurrentDisplayMode = EEmergencyBookDisplayMode::Exams;
    RebuildListView();
}


void UEMREmergencyBookWidget::ShowTreatmentRequirements()
{
    CurrentDisplayMode = EEmergencyBookDisplayMode::Treatments;
    RebuildListView();
}

void UEMREmergencyBookWidget::SetDisplayMode(EEmergencyBookDisplayMode InMode)
{
    CurrentDisplayMode = InMode;
    if (IsActivated())
    {
        RebuildListView();
        SelectTabForDisplayMode();
    }
}

void UEMREmergencyBookWidget::OnBookTabSelected(FName TabID)
{
    UE_LOG(LogTemp, Log, TEXT("[EmergencyBook] TabSelected %s"), *TabID.ToString());
    if (TabID == TabId_Exams)
    {
        ShowExamRequirements();
    }
    else if (TabID == TabId_Treatments)
    {
        ShowTreatmentRequirements();
    }

    if (AEMRPlayerController* PlayerController = GetOwningPlayer<AEMRPlayerController>())
    {
        PlayerController->SetEmergencyBookDisplayMode(CurrentDisplayMode);
    }
}

void UEMREmergencyBookWidget::RegisterBookTabs()
{
    if (!TabListWidget_BookTabs)
    {
        return;
    }

    if (TabListWidget_BookTabs->GetTabButtonBaseByID(TabId_Exams) == nullptr)
    {
        TabListWidget_BookTabs->RequestRegisterTab(TabId_Exams, ExamsTabText);
    }
    else if (UEMRFrontendCommonButtonBase* ExamTabButton = Cast<UEMRFrontendCommonButtonBase>(TabListWidget_BookTabs->GetTabButtonBaseByID(TabId_Exams)))
    {
        ExamTabButton->SetButtonText(ExamsTabText);
    }

    if (TabListWidget_BookTabs->GetTabButtonBaseByID(TabId_Treatments) == nullptr)
    {
        TabListWidget_BookTabs->RequestRegisterTab(TabId_Treatments, TreatmentsTabText);
    }
    else if (UEMRFrontendCommonButtonBase* TreatmentsTabButton = Cast<UEMRFrontendCommonButtonBase>(TabListWidget_BookTabs->GetTabButtonBaseByID(TabId_Treatments)))
    {
        TreatmentsTabButton->SetButtonText(TreatmentsTabText);
    }
}

void UEMREmergencyBookWidget::SelectTabForDisplayMode()
{
    if (!TabListWidget_BookTabs)
    {
        return;
    }

    TabListWidget_BookTabs->SelectTabByID(CurrentDisplayMode == EEmergencyBookDisplayMode::Exams ? TabId_Exams : TabId_Treatments);
}


void UEMREmergencyBookWidget::BuildEntriesFromSubsystemConfig(const UEMRSubsystemConfig* SubsystemConfig, UEMRLocalizationSubsystem* LocalizationSubsystem)
{
    if (!SubsystemConfig)
    {
        return;
    }

    TMap<FGameplayTag, FEmergencyBookEntry> EntryMap;

    UDataTable* ExamRequirementsTable = SubsystemConfig->GetExamRequirementsFromPathologyTable();
    if (ExamRequirementsTable)
    {
        static const FString ExamContext(TEXT("EmergencyBook_Exam"));
        TArray<FEMRExamRequirementsForPathologyMapping*> Rows;
        ExamRequirementsTable->GetAllRows(ExamContext, Rows);

        for (const FEMRExamRequirementsForPathologyMapping* Row : Rows)
        {
            if (!Row || !Row->Pathology.IsValid())
            {
                continue;
            }

            FEmergencyBookEntry& Entry = EntryMap.FindOrAdd(Row->Pathology);
            Entry.PathologyTag = Row->Pathology;
            Entry.RequiredExams.AppendTags(Row->RequiredExams);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[EmergencyBook] Exam requirements table not set"));
    }

    UDataTable* TreatmentTable = SubsystemConfig->GetTreatmentsFromPathologyMappingTable();
    if (TreatmentTable)
    {
        static const FString TreatmentContext(TEXT("EmergencyBook_Treatment"));
        TArray<FEMRTreatmentForPathologyMapping*> Rows;
        TreatmentTable->GetAllRows(TreatmentContext, Rows);

        for (const FEMRTreatmentForPathologyMapping* Row : Rows)
        {
            if (!Row || !Row->Pathology.IsValid())
            {
                continue;
            }

            FEmergencyBookEntry& Entry = EntryMap.FindOrAdd(Row->Pathology);
            Entry.PathologyTag = Row->Pathology;
            Entry.RequiredTreatments.AppendTags(Row->Treatments);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[EmergencyBook] Treatment mapping table not set"));
    }

    for (TPair<FGameplayTag, FEmergencyBookEntry>& Pair : EntryMap)
    {
        FEmergencyBookEntry& Entry = Pair.Value;
        Entry.PathologyName = LocalizationSubsystem
            ? LocalizationSubsystem->GetLocalizedTag(Entry.PathologyTag)
            : FText::FromName(Entry.PathologyTag.GetTagName());

        Entry.ExamsText = BuildListText(Entry.RequiredExams, LocalizationSubsystem);
        Entry.TreatmentsText = BuildListText(Entry.RequiredTreatments, LocalizationSubsystem);

        BookEntries.Add(Entry);
    }
}


FText UEMREmergencyBookWidget::BuildListText(const FGameplayTagContainer& Tags, UEMRLocalizationSubsystem* LocalizationSubsystem) const
{
    if (Tags.IsEmpty())
    {
        return FText::GetEmpty();
    }

    const FGameplayTag LabAnalyzerRoot = EMRTags::Abilities::Exam::LabAnalyzer::Root;
    TArray<FGameplayTag> TagArray;
    Tags.GetGameplayTagArray(TagArray);

    TArray<FGameplayTag> DisplayTags;
    DisplayTags.Reserve(TagArray.Num());

    int32 LabInsertIndex = INDEX_NONE;
    for (const FGameplayTag& Tag : TagArray)
    {
        if (Tag.MatchesTag(LabAnalyzerRoot))
        {
            if (LabInsertIndex == INDEX_NONE)
            {
                LabInsertIndex = DisplayTags.Num();
            }
            continue;
        }

        DisplayTags.Add(Tag);
    }

    if (LabInsertIndex != INDEX_NONE && LabAnalyzerRoot.IsValid())
    {
        DisplayTags.Insert(LabAnalyzerRoot, LabInsertIndex);
    }

    if (LocalizationSubsystem)
    {
        return LocalizationSubsystem->GetLocalizedList(DisplayTags, true);
    }

    FGameplayTagContainer DisplayContainer;
    for (const FGameplayTag& Tag : DisplayTags)
    {
        DisplayContainer.AddTag(Tag);
    }

    return FText::FromString(DisplayContainer.ToStringSimple());
}


void UEMREmergencyBookWidget::RebuildListView()
{
    if (!ListView_BookEntries)
    {
        return;
    }

    ListView_BookEntries->ClearListItems();

    for (const FEmergencyBookEntry& Entry : BookEntries)
    {
        UEMREmergencyBookEntryObject* EntryObject = NewObject<UEMREmergencyBookEntryObject>(this);
        EntryObject->Init(Entry, CurrentDisplayMode);
        ListView_BookEntries->AddItem(EntryObject);
    }

    ListView_BookEntries->RegenerateAllEntries();
}



