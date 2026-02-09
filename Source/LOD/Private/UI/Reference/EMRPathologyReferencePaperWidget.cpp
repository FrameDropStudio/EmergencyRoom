#include "UI/Reference/EMRPathologyReferencePaperWidget.h"

#include "Components/ListView.h"
#include "Components/TextBlock.h"
#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Data/EMRTreatmentForPathologyMapping.h"
#include "Engine/DataTable.h"
#include "Framework/EMRAssetManager.h"
#include "Subsystems/EMRLocalizationSubsystem.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "UI/Reference/EMRPathologyReferencePaperRowItem.h"

namespace
{
    void SortTagsByName(TArray<FGameplayTag>& Tags)
    {
        Tags.Sort([](const FGameplayTag& A, const FGameplayTag& B)
        {
            return A.ToString() < B.ToString();
        });
    }
}

void UEMRPathologyReferencePaperWidget::InitializePaper(EEMRPathologyReferencePaperType InPaperType)
{
    if (PaperType != InPaperType)
    {
        PaperType = InPaperType;
        bHasBuiltStaticContent = false;
    }

    BuildRowsAndRefresh();
}

void UEMRPathologyReferencePaperWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BuildRowsAndRefresh();
}

void UEMRPathologyReferencePaperWidget::BuildRowsAndRefresh()
{
    if (bHasBuiltStaticContent)
    {
        return;
    }

    if (Text_Title)
    {
        Text_Title->SetText(PaperType == EEMRPathologyReferencePaperType::Exams
            ? NSLOCTEXT("EMRPathologyReferencePaper", "TitleExams", "Pathologies and Required Exams")
            : NSLOCTEXT("EMRPathologyReferencePaper", "TitleTreatments", "Pathologies and Required Treatments"));
    }

    UDataTable* ExamTable = nullptr;
    UDataTable* TreatmentTable = nullptr;
    if (!ResolveMappingTables(ExamTable, TreatmentTable))
    {
        RequestSubsystemConfigIfNeeded();
        CachedRowItems.Reset();
        if (List_ReferenceRows)
        {
            List_ReferenceRows->ClearListItems();
        }
        return;
    }

    UDataTable* SelectedTable = PaperType == EEMRPathologyReferencePaperType::Exams ? ExamTable : TreatmentTable;
    if (!SelectedTable)
    {
        CachedRowItems.Reset();
        if (List_ReferenceRows)
        {
            List_ReferenceRows->ClearListItems();
        }
        bHasBuiltStaticContent = true;
        return;
    }

    TArray<FEMRPathologyReferenceRowView> RowViews;

    if (PaperType == EEMRPathologyReferencePaperType::Exams)
    {
        TArray<FEMRExamRequirementsForPathologyMapping*> Rows;
        SelectedTable->GetAllRows(TEXT("PathologyReferencePaper"), Rows);

        Rows.Sort([](const FEMRExamRequirementsForPathologyMapping& A, const FEMRExamRequirementsForPathologyMapping& B)
        {
            return A.Pathology.ToString() < B.Pathology.ToString();
        });

        for (const FEMRExamRequirementsForPathologyMapping* Row : Rows)
        {
            if (!Row || !Row->Pathology.IsValid())
            {
                continue;
            }

            FEMRPathologyReferenceRowView RowView;
            RowView.PathologyLabel = LocalizeTag(Row->Pathology);

            TArray<FGameplayTag> RequirementTags;
            Row->RequiredExams.GetGameplayTagArray(RequirementTags);
            SortTagsByName(RequirementTags);

            for (const FGameplayTag& RequirementTag : RequirementTags)
            {
                RowView.RequirementLabels.Add(LocalizeTag(RequirementTag));
            }

            RowViews.Add(MoveTemp(RowView));
        }
    }
    else
    {
        TArray<FEMRTreatmentForPathologyMapping*> Rows;
        SelectedTable->GetAllRows(TEXT("PathologyReferencePaper"), Rows);

        Rows.Sort([](const FEMRTreatmentForPathologyMapping& A, const FEMRTreatmentForPathologyMapping& B)
        {
            return A.Pathology.ToString() < B.Pathology.ToString();
        });

        for (const FEMRTreatmentForPathologyMapping* Row : Rows)
        {
            if (!Row || !Row->Pathology.IsValid())
            {
                continue;
            }

            FEMRPathologyReferenceRowView RowView;
            RowView.PathologyLabel = LocalizeTag(Row->Pathology);

            TArray<FGameplayTag> RequirementTags;
            Row->Treatments.GetGameplayTagArray(RequirementTags);
            SortTagsByName(RequirementTags);

            for (const FGameplayTag& RequirementTag : RequirementTags)
            {
                RowView.RequirementLabels.Add(LocalizeTag(RequirementTag));
            }

            RowViews.Add(MoveTemp(RowView));
        }
    }

    CachedRowItems.Reset();
    CachedRowItems.Reserve(RowViews.Num());

    for (const FEMRPathologyReferenceRowView& RowView : RowViews)
    {
        UEMRPathologyReferencePaperRowItem* RowItem = NewObject<UEMRPathologyReferencePaperRowItem>(this);
        if (!RowItem)
        {
            continue;
        }

        RowItem->Initialize(RowView.PathologyLabel, RowView.RequirementLabels);
        CachedRowItems.Add(RowItem);
    }

    if (List_ReferenceRows)
    {
        List_ReferenceRows->ClearListItems();
        for (UEMRPathologyReferencePaperRowItem* RowItem : CachedRowItems)
        {
            if (RowItem)
            {
                List_ReferenceRows->AddItem(RowItem);
            }
        }
    }

    BP_OnReferenceRowsBuilt(RowViews);

    bConfigLoadRequested = false;
    bHasBuiltStaticContent = true;
}

void UEMRPathologyReferencePaperWidget::RequestSubsystemConfigIfNeeded()
{
    if (bConfigLoadRequested)
    {
        return;
    }

    bConfigLoadRequested = true;
    UEMRAssetManager::Get().LoadSubsystemConfig(FStreamableDelegate::CreateUObject(this, &ThisClass::HandleSubsystemConfigLoaded));
}

void UEMRPathologyReferencePaperWidget::HandleSubsystemConfigLoaded()
{
    bConfigLoadRequested = false;
    BuildRowsAndRefresh();
}

bool UEMRPathologyReferencePaperWidget::ResolveMappingTables(UDataTable*& OutExamTable, UDataTable*& OutTreatmentTable) const
{
    OutExamTable = nullptr;
    OutTreatmentTable = nullptr;

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig) || LoadedSubsystemConfig.Num() <= 0)
    {
        return false;
    }

    const UEMRSubsystemConfig* SubsystemConfig = LoadedSubsystemConfig[0];
    if (!SubsystemConfig)
    {
        return false;
    }

    OutExamTable = SubsystemConfig->GetExamRequirementsFromPathologyTable();
    OutTreatmentTable = SubsystemConfig->GetTreatmentsFromPathologyMappingTable();
    return true;
}

FText UEMRPathologyReferencePaperWidget::LocalizeTag(const FGameplayTag& Tag) const
{
    if (!Tag.IsValid())
    {
        return FText::GetEmpty();
    }

    if (UGameInstance* GameInstance = GetGameInstance())
    {
        if (UEMRLocalizationSubsystem* LocalizationSubsystem = GameInstance->GetSubsystem<UEMRLocalizationSubsystem>())
        {
            const FText Localized = LocalizationSubsystem->GetLocalizedTag(Tag);
            if (!Localized.IsEmpty())
            {
                return Localized;
            }
        }
    }

    FString TagLeafName;
    if (Tag.ToString().Split(TEXT("."), nullptr, &TagLeafName, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
    {
        return FText::FromString(TagLeafName);
    }

    return FText::FromString(Tag.ToString());
}
