#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "EMRPlayerState.generated.h"

class UEMRAbilitySystemComponent;
class UEMRPatientAttributeSet;
class UEMRTeamAttributeSet;

UCLASS()
class AEMRPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AEMRPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	void InitializeAbilitySystemForPawn(APawn* InPawn);

	void TryInitAbilityActorInfo();
	
	UPROPERTY(ReplicatedUsing = OnRep_AbilityActorInfoReady)
	bool bAbilityActorInfoReady = false;
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|GAS", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent;
	

	UFUNCTION()
	void OnRep_AbilityActorInfoReady();
};
