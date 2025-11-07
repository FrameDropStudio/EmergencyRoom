// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRBaseCharacter.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRPatientCharacter.generated.h"

class UEMRPatientData;

UCLASS()
class LOD_API AEMRPatientCharacter : public AEMRBaseCharacter, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRPatientCharacter();

	// Interface IEMRInteractableInterface
	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
	
	void InitializeFromPatientData(const UEMRPatientData* InPatientData);

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const UEMRPatientData* GetPatientData() const { return PatientData; }

protected:
	virtual void BeginPlay() override;

private:
	void ApplyPatientVisuals();
	void ApplyPatientAttributes();
	void GrantPatientAbilities();

	UPROPERTY(VisibleAnywhere, Category = "EMR|Patient")
	TObjectPtr<const UEMRPatientData> PatientData;
};
