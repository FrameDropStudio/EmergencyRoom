
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"

#include "EMRPatient.generated.h"


class UEMRPatientData;

UCLASS()
class AEMRPatient : public AEMRBaseCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AEMRPatient();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	void InitializeFromPatientData(const UEMRPatientData* InPatientData);

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const UEMRPatientData* GetPatientData() const { return PatientData; }
	
	bool IsActive();
	void Activate() const;
	void SetGoal(AActor* Goal);
	bool IsReadyToRespawn();
	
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
	
	void OnRespawnCooldownEnded();
	void LoadPatientDataFromID();

	FGameplayTag GetAttributeTag(const FGameplayAttribute& Attribute);

	bool bReadyToRespawn = false;
	
	FTimerHandle RespawnCooldownTimer;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|AI")
	FName GoalBlackboardKeyName = TEXT("Goal");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TMap<FGenericTeamId, TObjectPtr<USkeletalMesh>> SkinMapping;

	UPROPERTY(ReplicatedUsing = OnRep_PatientDataID)
	FPrimaryAssetId PatientDataID;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Patient")
	TObjectPtr<const UEMRPatientData> PatientData;
};
