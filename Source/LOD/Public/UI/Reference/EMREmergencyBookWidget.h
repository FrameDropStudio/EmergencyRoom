#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "EMREmergencyBookWidget.generated.h"

class UEMRLocalizationSubsystem;
class UEMRSubsystemConfig;
class UButton;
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

UENUM(BlueprintType)
enum class EEmergencyBookDisplayMode : uint8
{
    Exams,
    Treatments
};

UCLASS()
class UEMREmergencyBookEntryObject : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY()
    FEmergencyBookEntry Entry;

    UPROPERTY()
    EEmergencyBookDisplayMode DisplayMode = EEmergencyBookDisplayMode::Exams;

    void Init(const FEmergencyBookEntry& InEntry, EEmergencyBookDisplayMode InDisplayMode)
    {
        Entry = InEntry;
        DisplayMode = InDisplayMode;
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

    UFUNCTION(BlueprintCallable, Category = "EMR|Book")
    void ShowExamRequirements();

    UFUNCTION(BlueprintCallable, Category = "EMR|Book")
    void ShowTreatmentRequirements();

    UFUNCTION(BlueprintPure, Category = "EMR|Book")
    const TArray<FEmergencyBookEntry>& GetBookEntries() const { return BookEntries; }

    UFUNCTION(BlueprintPure, Category = "EMR|Book")
    EEmergencyBookDisplayMode GetCurrentDisplayMode() const { return CurrentDisplayMode; }

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "EMR|Book")
    void OnBookEntriesRefreshed();

private:
    void BuildEntriesFromSubsystemConfig(const UEMRSubsystemConfig* SubsystemConfig, UEMRLocalizationSubsystem* LocalizationSubsystem);
    FText BuildListText(const FGameplayTagContainer& Tags, UEMRLocalizationSubsystem* LocalizationSubsystem) const;

    void RebuildListView();

    void BindToggleButtons();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UListView> ListView_BookEntries;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Button_ShowExams;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Button_ShowTreatments;

    UPROPERTY()
    TArray<FEmergencyBookEntry> BookEntries;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Book", meta = (AllowPrivateAccess = "true"))
    EEmergencyBookDisplayMode CurrentDisplayMode = EEmergencyBookDisplayMode::Exams;
};
