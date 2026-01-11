#pragma once

#include "CoreMinimal.h"
#include "Interaction/EMRBaseMachine.h"
#include "EMRReceptionMachine.generated.h"

class UWidgetComponent;

UCLASS()
class LOD_API AEMRReceptionMachine : public AEMRBaseMachine
{
	GENERATED_BODY()

public:
	AEMRReceptionMachine();

	UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
	UWidgetComponent* GetTriageWidgetComponent() const { return TriageWidgetComponent; }

	UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
	UWidgetComponent* GetTriageDetailPanelWidgetComponent() const { return TriageDetailPanelWidgetComponent; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
	TObjectPtr<UWidgetComponent> TriageWidgetComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
	TObjectPtr<UWidgetComponent> TriageDetailPanelWidgetComponent = nullptr;
};
