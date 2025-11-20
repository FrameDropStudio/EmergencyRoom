
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"
#include "Interfaces/EMRInteractableInterface.h"

#include "EMRPatient.generated.h"


class UEMRInteractableComponent;
class UEMRPatientData;

UCLASS()
class AEMRPatient : public AEMRBaseCharacter, public IAbilitySystemInterface, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRPatient();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;

	
	void InitializeFromPatientData(const UEMRPatientData* InPatientData);

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const UEMRPatientData* GetPatientData() const { return PatientData; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	bool CanReceiveTreatment() const { return bCanReceiveTreatment; }
	
	void SetbCanReceiveTreatment(bool CanReceiveTreatment) { bCanReceiveTreatment = CanReceiveTreatment; }
	
	bool IsActive();
	void Activate() const;

	
protected:
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void OnRep_PatientDataID();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Abilities")
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Abilities")
	TObjectPtr<UEMRPatientAttributeSet> AttributeSet = nullptr ;

private:
	void InitializeAbilitySystemComponent();
	
	void ApplyPatientVisuals();
	void ApplyPatientAttributes();
	void GrantStartupAbilities();
	void GrantStartupEffects();
	
	void LoadPatientDataFromID();

	FGameplayTag GetAttributeTag(const FGameplayAttribute& Attribute);

	bool bReadyToRespawn = false;

	UPROPERTY(Replicated)
	bool bCanReceiveTreatment = false;
	
	FTimerHandle RespawnCooldownTimer;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|AI")
	FName GoalBlackboardKeyName = TEXT("Goal");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TMap<FGenericTeamId, TObjectPtr<USkeletalMesh>> SkinMapping;

	UPROPERTY(ReplicatedUsing = OnRep_PatientDataID)
	FPrimaryAssetId PatientDataID;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Patient")
	TObjectPtr<const UEMRPatientData> PatientData;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableComponent> InteractableComponent;
};
