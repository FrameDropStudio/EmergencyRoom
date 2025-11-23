#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "EMRPlayerState.generated.h"

class UGameplayEffect;
class UEMRAbilitySystemComponent;
class UEMRPatientAttributeSet;
class UEMRTeamAttributeSet;

UCLASS()
class AEMRPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AEMRPlayerState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	void InitializeAbilitySystemForPawn(APawn* InPawn);

	void TryInitAbilityActorInfo();

	TSubclassOf<UGameplayEffect> GetAddTagsToPlayerEffect() const { return AddTagsToPlayerEffect; };


protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;


private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|GAS", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(ReplicatedUsing = OnRep_AbilityActorInfoReady)
	bool bAbilityActorInfoReady = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|GAS", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UGameplayEffect> AddTagsToPlayerEffect;
	
	UFUNCTION()
	void OnRep_AbilityActorInfoReady();
};
