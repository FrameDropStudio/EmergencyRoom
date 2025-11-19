
#pragma once

#include "CoreMinimal.h"
#include "EMRSubsystemConfig.generated.h"


class UDataTable;
struct FEMRExamQueueMappingRow;
struct FEMROralTreatmentMappingRow;
struct FEMRTreatmentForPathologyRow;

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
	UDataTable* GetOralTreatmentMappingTable() const { return OralTreatmentMappingTable; }

	UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
	UDataTable* GetTreatmentForPathologyTable() const { return TreatmentForPathologyTable; }

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRExamQueueMappingRow"))
	TObjectPtr<UDataTable> ExamQueueMappingTable = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMROralTreatmentMappingRow"))
	TObjectPtr<UDataTable> OralTreatmentMappingTable = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRTreatmentForPathologyRow"))
	TObjectPtr<UDataTable> TreatmentForPathologyTable = nullptr;
};

