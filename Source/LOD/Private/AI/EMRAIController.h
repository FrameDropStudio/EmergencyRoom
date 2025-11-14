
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
	void GetPawnBlackboardComponent();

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
};
