#include "UI/Reference/EMREmergencyBookWidget.h"

#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Data/EMRTreatmentForPathologyMapping.h"
#include "Framework/EMRAssetManager.h"
#include "Subsystems/EMRLocalizationSubsystem.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "Components/Button.h"
#include "Components/ListView.h"


void UEMREmergencyBookWidget::NativeConstruct()
{
    Super::NativeConstruct();

    BindToggleButtons();
    RefreshBookEntries();
	Button_ShowExams->SetBackgroundColor(FLinearColor::Green);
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
	Button_ShowTreatments->SetBackgroundColor(FLinearColor::Gray);
	Button_ShowExams->SetBackgroundColor(FLinearColor::Green);
    CurrentDisplayMode = EEmergencyBookDisplayMode::Exams;
    RebuildListView();
}


void UEMREmergencyBookWidget::ShowTreatmentRequirements()
{
	Button_ShowExams->SetBackgroundColor(FLinearColor::Gray);
	Button_ShowTreatments->SetBackgroundColor(FLinearColor::Green);
	CurrentDisplayMode = EEmergencyBookDisplayMode::Treatments;
    RebuildListView();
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

    if (LocalizationSubsystem)
    {
        TArray<FGameplayTag> TagArray;
        Tags.GetGameplayTagArray(TagArray);
        return LocalizationSubsystem->GetLocalizedList(TagArray, true);
    }

    return FText::FromString(Tags.ToStringSimple());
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


void UEMREmergencyBookWidget::BindToggleButtons()
{
    if (Button_ShowExams)
    {
        Button_ShowExams->OnClicked.Clear();
        Button_ShowExams->OnClicked.AddDynamic(this, &UEMREmergencyBookWidget::ShowExamRequirements);
    }

    if (Button_ShowTreatments)
    {
        Button_ShowTreatments->OnClicked.Clear();
        Button_ShowTreatments->OnClicked.AddDynamic(this, &UEMREmergencyBookWidget::ShowTreatmentRequirements);
    }
}
