// EMRMachineSpecificWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "EMRBaseMachineSpecificWidget.generated.h"


class UButton;
class AEMRPatient;



/**
 * Base class for all machine-specific widgets (minigames)
 */
UCLASS(Abstract, Blueprintable)
class LOD_API UEMRBaseMachineSpecificWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Initialize widget with patient data */
	UFUNCTION(BlueprintCallable, Category = "EMR|UI|Machine")
	virtual void InitializeMachineWidget(AEMRPatient* Patient);
	

	/** Get current patient */
	UFUNCTION(BlueprintPure, Category = "EMR|UI|Machine")
	AEMRPatient* GetCurrentPatient() const { return CurrentPatient; }

	
protected:
	/** Override to validate results before submission */
	UFUNCTION(BlueprintNativeEvent, Category = "EMR|UI|Machine")
	bool CanSubmitResults(const TArray<FGameplayTag>& Results) const;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|UI|Machine")
	TObjectPtr<AEMRPatient> CurrentPatient;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Reception")
	TMap<FGameplayTag, FGameplayTagContainer> MachineToPathologyMap;
};
