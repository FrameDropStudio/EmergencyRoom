
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "EMRAIController.generated.h"



struct FAIStimulus;
class UAISenseConfig_Sight;

UCLASS()
class AEMRAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEMRAIController();
	virtual void OnPossess(APawn* InPawn) override;

protected:
	virtual void BeginPlay() override;

private:
	void SetupSightPerception();
	
	void SetPawnGenericTeamID(APawn* InPawn);
	
	void GetPawnBlackboardComponent();
	void BindToGameplayTagChange();
	
	void SetCurrentTarget(AActor* NewTarget);
	AActor* GetCurrentTarget() const;

	void EnableAllSenses();
	void ClearAndDisableAllSenses();

	
	void OnStunTagUpdated(const FGameplayTag Tag, const int32 StunTagCount);
	
	void OnDeathTagUpdated(const FGameplayTag Tag, const int32 DeadTagCount);

	UFUNCTION()
	void TargetPerceptionUpdate(AActor* ActorPerceived, FAIStimulus Stimulus);

	void ForgetActorIfDead(AActor* ActorToForget);

	UFUNCTION()
	void TargetPerceptionForgotten(AActor* ForgottenActor);
	
	AActor* GetNextPerceivedActor() const;

	bool IsPawnStunned() { return bPawnStunned; };
	
	bool bPawnStunned = false;

	bool IsPawnDead() { return bPawnDead; };
	
	bool bPawnDead = false;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Behavior")
	TObjectPtr<UBehaviorTree> BehaviorTree = nullptr;

	UPROPERTY(Transient, VisibleDefaultsOnly, Category = "EMR|Behavior")
	TObjectPtr<UBlackboardComponent> BlackboardComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Behavior")
	FName TargetBlackboardKeyName = TEXT("Target");
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Perception")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComponent = nullptr;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Perception|Sight")
	TObjectPtr<UAISenseConfig_Sight> SightConfig = nullptr;
};
