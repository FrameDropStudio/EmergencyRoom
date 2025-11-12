// EMRMachineSpecificWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "EMRBaseMachineSpecificWidget.generated.h"


class AEMRPatient;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMachineTaskCompleted, const TArray<FGameplayTag>&, Results);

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
	virtual void InitializeMachineWidget(const AEMRPatient* Patient);

	/** Submit machine results */
	UFUNCTION(BlueprintCallable, Category = "EMR|UI|Machine")
	void SubmitResults(const TArray<FGameplayTag>& Results);

	
	UPROPERTY(BlueprintAssignable, Category = "EMR|UI|Machine")
	FOnMachineTaskCompleted OnTaskCompleted;

protected:
	/** Blueprint hook for initialization */
	UFUNCTION(BlueprintImplementableEvent, Category = "EMR|UI|Machine", meta = (DisplayName = "On Machine Widget Initialized"))
	void BP_OnMachineWidgetInitialized(const AEMRPatient* Patient);

	/** Blueprint hook before submitting results (for validation) */
	UFUNCTION(BlueprintNativeEvent, Category = "EMR|UI|Machine")
	bool CanSubmitResults(const TArray<FGameplayTag>& Results) const;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|UI|Machine")
	TObjectPtr<const AEMRPatient> CurrentPatient;
};
