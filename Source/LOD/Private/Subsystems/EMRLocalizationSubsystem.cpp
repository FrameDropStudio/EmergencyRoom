
#include "Subsystems/EMRLocalizationSubsystem.h"

#include "Engine/DataTable.h"
#include "Data/EMRTagsLocalizationTable.h"
#include "Internationalization/StringTableRegistry.h"
#include "Internationalization/TextKey.h"

namespace
{
    struct FEMRRuntimeStringTableEntry
    {
        const TCHAR* Key;
        const TCHAR* SourceString;
    };

    static const FEMRRuntimeStringTableEntry RuntimeGameplayTagEntries[] =
    {
        { TEXT("Treatment_IntravenousMedication"), TEXT("Intravenous Medication") },
        { TEXT("Treatment_OralMedication"), TEXT("Oral Medication") },
        { TEXT("Pathology_LeftAnkleSprain"), TEXT("Left Ankle Sprain") },
        { TEXT("Pathology_LeftArmFracture"), TEXT("Left Arm Fracture") },
        { TEXT("Pathology_LeftKneeDislocation"), TEXT("Left Knee Dislocation") },
        { TEXT("Pathology_LeftLegFracture"), TEXT("Left Leg Fracture") },
        { TEXT("Pathology_LeftShoulderDislocation"), TEXT("Left Shoulder Dislocation") },
        { TEXT("Pathology_RightAnkleSprain"), TEXT("Right Ankle Sprain") },
        { TEXT("Pathology_RightArmFracture"), TEXT("Right Arm Fracture") },
        { TEXT("Pathology_RightKneeDislocation"), TEXT("Right Knee Dislocation") },
        { TEXT("Pathology_RightLegFracture"), TEXT("Right Leg Fracture") },
        { TEXT("Pathology_RightShoulderDislocation"), TEXT("Right Shoulder Dislocation") },
    };
}


void UEMRLocalizationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // Default config
    GameplayTagLocalizationTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(
        TEXT("/Game/EmergencyRoom/Localization/DT_Localization_GameplayTags_Remake.DT_Localization_GameplayTags_Remake")
    ));

    GameplayTagsStringTableId = FName(TEXT("/Game/EmergencyRoom/Localization/ST_GameplayTags_Remake.ST_GameplayTags_Remake"));

    LoadLocalizationTable();

    UE_LOG(LogTemp, Log, TEXT("[LocalizationSubsystem] Initialized with %d cached tags"), CachedTagLocalizations.Num());
}


void UEMRLocalizationSubsystem::Deinitialize()
{
    CachedTagLocalizations.Empty();
    Super::Deinitialize();
}


void UEMRLocalizationSubsystem::LoadLocalizationTable()
{
    CachedTagLocalizations.Empty();

    UDataTable* DataTable = GameplayTagLocalizationTable.LoadSynchronous();
    if (!DataTable)
    {
        UE_LOG(LogTemp, Error, TEXT("[LocalizationSubsystem] Failed to load GameplayTagLocalizationTable"));
        return;
    }

    TArray<FEMRGameplayTagLocalizationEntry*> AllRows;
    DataTable->GetAllRows<FEMRGameplayTagLocalizationEntry>(TEXT("LoadCache"), AllRows);

	UE_LOG(LogTemp, Log, TEXT("[LocalizationSubsystem] Loading %d rows from DT"), AllRows.Num());
	
    for (const FEMRGameplayTagLocalizationEntry* Row : AllRows)
    {
    	if (!Row) continue;
    	UE_LOG(LogTemp, Verbose, TEXT("[LocalizationSubsystem] Row Tag: %s  Key: %s"), *Row->Tag.ToString(), *Row->LocalizationKey);
    	
        if (Row->Tag.IsValid() && !Row->LocalizationKey.IsEmpty())
        {
            CachedTagLocalizations.Add(Row->Tag, Row->LocalizationKey);
        }
    }

	
    if (GameplayTagsStringTableId.IsNone())
    {
        UE_LOG(LogTemp, Error, TEXT("[LocalizationSubsystem] GameplayTagsStringTableId is not set!"));
    }
    else if (!FStringTableRegistry::Get().FindStringTable(GameplayTagsStringTableId))
    {
        UE_LOG(LogTemp, Error, TEXT("[LocalizationSubsystem] String Table not found: %s"),
            *GameplayTagsStringTableId.ToString());
    }
    else
    {
        RegisterRuntimeStringTableEntries();
    }
}


FText UEMRLocalizationSubsystem::GetLocalizedTag(const FGameplayTag& Tag) const
{
    if (!Tag.IsValid())
    {
        return FText::GetEmpty();
    }

    const FString* LocalizationKey = CachedTagLocalizations.Find(Tag);

    if (LocalizationKey && !LocalizationKey->IsEmpty())
    {
        FText LocalizedText = FText::FromStringTable(GameplayTagsStringTableId, *LocalizationKey);

    	// UE_LOG(LogTemp, Warning, TEXT("[LocalizationSubsystem] LocalizedText: %s"), *LocalizedText.ToString());

        if (LocalizedText.IsEmpty() || LocalizedText.ToString().Equals(*LocalizationKey))
        {
            UE_LOG(LogTemp, Warning, TEXT("[LocalizationSubsystem] Missing String Table entry: %s"), **LocalizationKey);
            return GetFallbackTagName(Tag);
        }

        return LocalizedText;
    }
	
   // UE_LOG(LogTemp, Warning, TEXT("[LocalizationSubsystem] Tag not found in localization table: %s"), *Tag.ToString());

    return GetFallbackTagName(Tag);
}


FText UEMRLocalizationSubsystem::GetLocalizedList(const TArray<FGameplayTag>& Tags, bool bUseCommaList) const
{
    if (Tags.Num() == 0)
    {
        return FText::FromStringTable(GameplayTagsStringTableId, TEXT("Fallback_None"));
    }

    TArray<FText> LocalizedTags;
    for (const FGameplayTag& Tag : Tags)
    {
        LocalizedTags.Add(GetLocalizedTag(Tag));
    }

    if (bUseCommaList)
    {
        // TODO: Récupérer séparateur/connecteur depuis String Table (selon article)
        FText Separator = FText::FromString(TEXT(", "));
        return FText::Join(Separator, LocalizedTags);
    }
    else
    {
        FText Newline = FText::FromString(TEXT("\n"));
        return FText::Join(Newline, LocalizedTags);
    }
}


void UEMRLocalizationSubsystem::ReloadLocalizationCache()
{
    UE_LOG(LogTemp, Log, TEXT("[LocalizationSubsystem] Reloading localization cache..."));
    LoadLocalizationTable();
}

void UEMRLocalizationSubsystem::RegisterRuntimeStringTableEntries() const
{
    for (const FEMRRuntimeStringTableEntry& Entry : RuntimeGameplayTagEntries)
    {
        FStringTableRegistry::Get().Internal_SetLocTableEntry(
            GameplayTagsStringTableId,
            FTextKey(Entry.Key),
            Entry.SourceString
        );
    }
}


FText UEMRLocalizationSubsystem::GetFallbackTagName(const FGameplayTag& Tag) const
{
    FString TagName;
    if (Tag.ToString().Split(TEXT("."), nullptr, &TagName, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
    {
        return FText::FromString(TagName);
    }

    return FText::FromString(Tag.ToString());
}
