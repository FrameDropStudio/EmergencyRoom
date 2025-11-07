
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRPatient.generated.h"


class UEMRPatientData;

UCLASS()
class AEMRPatient : public AEMRBaseCharacter, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
	
	void InitializeFromPatientData(const UEMRPatientData* InPatientData);

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const UEMRPatientData* GetPatientData() const { return PatientData; }
	
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;

	bool IsActive();
	void Activate() const;
	void SetGoal(AActor* Goal);
	bool IsReadyToRespawn();
	
protected:
	virtual void OnRep_TeamID() override;
	virtual void OnDead() override;
	virtual void OnRespawn() override;

	
private:
	void ApplyPatientVisuals();
	void ApplyPatientAttributes();
	void GrantPatientAbilities();
	
	void PickSkinBasedOnTeamID();
	void OnRespawnCooldownEnded();

	bool bReadyToRespawn = false;
	
	FTimerHandle RespawnCooldownTimer;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|AI")
	FName GoalBlackboardKeyName = TEXT("Goal");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TMap<FGenericTeamId, TObjectPtr<USkeletalMesh>> SkinMapping;

	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Patient")
	TObjectPtr<const UEMRPatientData> PatientData;
};
