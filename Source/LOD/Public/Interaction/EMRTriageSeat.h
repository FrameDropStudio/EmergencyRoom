#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRTriageSeat.generated.h"

class UArrowComponent;
class UEMRInteractableComponent;
class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class LOD_API AEMRTriageSeat : public AActor, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRTriageSeat();

	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual bool IsInteractableEnabled_Implementation() const override;

	FTransform GetSeatTransform() const;
	USceneComponent* GetSeatPointComponent() const;
	FTransform GetExitTransform() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UStaticMeshComponent> SeatMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UArrowComponent> SeatPoint = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UArrowComponent> ExitPoint = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;
};
