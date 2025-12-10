#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "EMREmergencyBookWidget.generated.h"

class UEMRLocalizationSubsystem;
class UEMRSubsystemConfig;
class UListView;

USTRUCT(BlueprintType)
struct FEmergencyBookEntry
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FGameplayTag PathologyTag;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FText PathologyName;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FGameplayTagContainer RequiredExams;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FGameplayTagContainer RequiredTreatments;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FText ExamsText;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Book")
    FText TreatmentsText;
};

UCLASS()
class UEMREmergencyBookEntryObject : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY()
    FEmergencyBookEntry Entry;

    void Init(const FEmergencyBookEntry& InEntry)
    {
        Entry = InEntry;
    }
};

/**
 * Reference widget showing required exams and treatments for each pathology.
 */
UCLASS()
class LOD_API UEMREmergencyBookWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Book")
    void RefreshBookEntries();

    UFUNCTION(BlueprintPure, Category = "EMR|Book")
    const TArray<FEmergencyBookEntry>& GetBookEntries() const { return BookEntries; }

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "EMR|Book")
    void OnBookEntriesRefreshed();

private:
    void BuildEntriesFromSubsystemConfig(const UEMRSubsystemConfig* SubsystemConfig, UEMRLocalizationSubsystem* LocalizationSubsystem);
    FText BuildListText(const FGameplayTagContainer& Tags, UEMRLocalizationSubsystem* LocalizationSubsystem) const;

    void RebuildListView();

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UListView> ListView_BookEntries;

    UPROPERTY()
    TArray<FEmergencyBookEntry> BookEntries;
};
