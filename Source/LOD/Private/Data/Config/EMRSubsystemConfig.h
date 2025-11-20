
#pragma once

#include "CoreMinimal.h"
#include "EMRSubsystemConfig.generated.h"


class UDataTable;
struct FEMRExamQueueMapping;
struct FEMROralTreatmentMappingRow;
struct FEMRTreatmentForPathologyMapping;
struct FEMRExamRequirementsForPathologyMapping;
struct FEMRExamMachineCompletionMapping;
struct FEMRNavigationTargetData;

/**
 * Centralized configuration asset listing data tables required by EMR subsystems.
 */
UCLASS()
class LOD_API UEMRSubsystemConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	static FPrimaryAssetType GetSubsystemConfigAssetType();

	UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
	UDataTable* GetExamQueueMappingTable() const { return ExamQueueMappingTable; }

	UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
	UDataTable* GetTreatmentQueueMappingTable() const { return TreatmentQueueMappingTable; }

	UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
	UDataTable* GetOralTreatmentMappingTable() const { return OralTreatmentMappingTable; }

    UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
    UDataTable* GetTreatmentsFromPathologyMappingTable() const { return TreatmentForPathologyTable; }

    UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
    UDataTable* GetExamRequirementsFromPathologyTable() const { return ExamRequirementsFromPathologyTable; }

    UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
    UDataTable* GetExamCompletionMappingTable() const { return ExamCompletionMappingTable; }

    UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
    UDataTable* GetNavigationIntentMappingTable() const { return NavigationIntentMappingTable; }

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRExamQueueMapping"))
	TObjectPtr<UDataTable> ExamQueueMappingTable = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRTreatmentQueueMapping"))
	TObjectPtr<UDataTable> TreatmentQueueMappingTable = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMROralTreatmentMapping"))
	TObjectPtr<UDataTable> OralTreatmentMappingTable = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRTreatmentForPathology"))
    TObjectPtr<UDataTable> TreatmentForPathologyTable = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRExamRequirementsForPathologyMapping"))
    TObjectPtr<UDataTable> ExamRequirementsFromPathologyTable = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRExamMachineCompletionMapping"))
    TObjectPtr<UDataTable> ExamCompletionMappingTable = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRNavigationTargetData"))
    TObjectPtr<UDataTable> NavigationIntentMappingTable = nullptr;
};

