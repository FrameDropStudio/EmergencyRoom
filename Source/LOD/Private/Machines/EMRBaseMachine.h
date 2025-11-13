// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRBaseMachine.generated.h"

class AEMRPatient;
class USphereComponent;

UCLASS()
class LOD_API AEMRBaseMachine : public AActor, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRBaseMachine();

	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;

protected:
	virtual void BeginPlay() override;
	
	virtual AEMRPatient* FindNearestPatient() const;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine", meta = (Categories = "EMR.Machine"))
	FGameplayTag MachineTypeTag; // EMR.Machine.Reception
    
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine")
	TSubclassOf<UUserWidget> MachineWidgetClass;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Machine")
	TObjectPtr<UStaticMeshComponent> MachineMesh;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> DetectionRadius;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|Machine")
	TObjectPtr<AEMRPatient> CurrentPatient;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|Machine")
	bool bOccupied = false;

private:
	UFUNCTION()
	void OnPatientAddedToQueue(FGameplayTag ExamTag);

	void TryAssignNextPatient();

	void AssignPatient(AEMRPatient* NextPatientInQueue);

	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	void ReleaseMachine();
};
