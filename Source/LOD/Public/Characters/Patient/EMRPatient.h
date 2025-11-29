#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "GameplayEffectTypes.h"

#include "EMRPatient.generated.h"


class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UEMRInteractableComponent;
class UEMRPatientData;
class UEMRDifficultyTuningData;

UCLASS()
class AEMRPatient : public ACharacter, public IAbilitySystemInterface, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRPatient();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// IEMRInteractableInterface
        virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;

        void InitializeFromPatientData(const UEMRPatientData* InPatientData);

        /** Reset all patient-specific state so the actor can safely return to the pool. */
        void ResetForPooling();

        /** (Server) Applies or refreshes the patience drain effect with the provided overtime multiplier. */
        void RefreshPatienceDrainEffect(float OvertimeMultiplier);


	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const UEMRPatientData* GetPatientData() const { return PatientData; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	bool CanReceiveTreatment() const { return bCanReceiveTreatment; }

	UFUNCTION(BlueprintCallable, Category = "EMR|Patient")
	void SetCanReceiveTreatment(bool CanReceiveTreatment) { bCanReceiveTreatment = CanReceiveTreatment; }


protected:
        virtual void BeginPlay() override;
        virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Abilities")
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Abilities")
	TObjectPtr<UEMRPatientAttributeSet> AttributeSet = nullptr ;

private:
	void ApplyPatientVisuals();
	void ApplyPatientAttributes();
	void GrantStartupAbilities();
	void GrantStartupEffects();
	void ApplyPathologyTags();
        void LoadPatientDataFromID();

        void BuildAttributeToTagMap();
        const UEMRDifficultyTuningData* GetDifficultyTuning() const;
        float GetInitialPatienceForSeverity() const;
        FGameplayTag GetAttributeTag(const FGameplayAttribute& Attribute) const;

        void RegisterPatienceChangeDelegate();
        void UnregisterPatienceChangeDelegate();
        void HandlePatienceChanged(const FOnAttributeChangeData& ChangeData);

	
	UFUNCTION()
	void OnRep_PatientDataID();


	UPROPERTY(VisibleAnywhere, Category = "EMR|Patient")
	TObjectPtr<const UEMRPatientData> PatientData;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableComponent> InteractableComponent;

	UPROPERTY(Replicated)
	bool bCanReceiveTreatment = false;

	UPROPERTY(ReplicatedUsing = OnRep_PatientDataID)
	FPrimaryAssetId PatientDataID;
	

        TMap<FGameplayAttribute, FGameplayTag> CachedAttributeToTagMap;

        FActiveGameplayEffectHandle ActivePatienceDrainEffectHandle;

        FDelegateHandle PatienceChangeDelegateHandle;

        mutable TWeakObjectPtr<const UEMRDifficultyTuningData> CachedDifficultyTuning;
};
