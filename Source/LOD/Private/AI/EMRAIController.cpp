
#include "AI/EMRAIController.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "BrainComponent.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EMRGameplayTagsDeprecated.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"


AEMRAIController::AEMRAIController()
{
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));
	SetupSightPerception();
}




void AEMRAIController::SetupSightPerception()
{
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("AISightConfig"));

	// Config Sight sense to only detect Enemies (based on TeamID Interface)
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = false;

	SightConfig->SightRadius = 1000.f;
	SightConfig->LoseSightRadius = 1200.f;

	// AI will still remember target for 5sc after losing sight
	SightConfig->SetMaxAge(5.f);
	
	SightConfig->PeripheralVisionAngleDegrees = 180.f;

	AIPerceptionComponent->ConfigureSense(*SightConfig);
	
	AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &AEMRAIController::TargetPerceptionUpdate);
	AIPerceptionComponent->OnTargetPerceptionForgotten.AddDynamic(this, &AEMRAIController::TargetPerceptionForgotten);
}




void AEMRAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	SetPawnGenericTeamID(InPawn);

	GetPawnBlackboardComponent();

	BindToGameplayTagChange();
}

void AEMRAIController::BeginPlay()
{
	Super::BeginPlay();
}


void AEMRAIController::SetPawnGenericTeamID(APawn* InPawn)
{
	IGenericTeamAgentInterface* PawnTeamInterface = Cast<IGenericTeamAgentInterface>(InPawn);
	if (PawnTeamInterface)
	{
		SetGenericTeamId(PawnTeamInterface->GetGenericTeamId());
		ClearAndDisableAllSenses();
		EnableAllSenses();
	}
}




void AEMRAIController::GetPawnBlackboardComponent()
{
	if (!BehaviorTree)
	{
		return;
	}
	RunBehaviorTree(BehaviorTree);
	
	if (!GetBlackboardComponent())
	{
		return;
	}
	BlackboardComponent = GetBlackboardComponent();	
}




void AEMRAIController::BindToGameplayTagChange()
{
	UAbilitySystemComponent* PawnASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn());
	if (PawnASC)
	{
		PawnASC->RegisterGameplayTagEvent(MobaStatusTags::Status_Dead, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &AEMRAIController::OnDeathTagUpdated);
		PawnASC->RegisterGameplayTagEvent(MobaStatusTags::Status_Stun, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &AEMRAIController::OnStunTagUpdated);
	}
}




void AEMRAIController::SetCurrentTarget(AActor* NewTarget)
{
	if (BlackboardComponent)
	{
		BlackboardComponent->SetValueAsObject(TargetBlackboardKeyName, NewTarget);	
	}
}




AActor* AEMRAIController::GetCurrentTarget() const
{
	// Check if Target BBKey already has a value
	if (BlackboardComponent)
	{
		return Cast<AActor>(BlackboardComponent->GetValueAsObject(TargetBlackboardKeyName));
	}
	return nullptr;
}




void AEMRAIController::EnableAllSenses()
{
	if (!AIPerceptionComponent)
	{
		return;
	}

	UAIPerceptionComponent::TAISenseConfigConstIterator SensesConfigIterator = AIPerceptionComponent->GetSensesConfigIterator();
	for (SensesConfigIterator; SensesConfigIterator; ++SensesConfigIterator)
	{
		const UAISenseConfig* AISenseConfig = *SensesConfigIterator;
		if (!AISenseConfig)
		{
			continue;
		}
		
		const TSubclassOf<UAISense> SenseClass = AISenseConfig->GetSenseImplementation();
		AIPerceptionComponent->SetSenseEnabled(SenseClass, true);
	}
}




void AEMRAIController::ClearAndDisableAllSenses()
{
	if (!AIPerceptionComponent)
	{
		return;
	}

	AIPerceptionComponent->ForgetAll();
	/*constexpr float StimuliMaxAge = TNumericLimits<float>::Max();
	AIPerceptionComponent->AgeStimuli(StimuliMaxAge);*/

	// We deactivate every AISenseConfig this AI has
	UAIPerceptionComponent::TAISenseConfigConstIterator SensesConfigIterator = AIPerceptionComponent->GetSensesConfigIterator();
	for (SensesConfigIterator; SensesConfigIterator; ++SensesConfigIterator)
	{
		const UAISenseConfig* AISenseConfig = *SensesConfigIterator;
		if (!AISenseConfig)
		{
			continue;
		}
		
		const TSubclassOf<UAISense> SenseClass = AISenseConfig->GetSenseImplementation();
		if (!SenseClass)
		{
			continue;
		}
		
		AIPerceptionComponent->SetSenseEnabled(SenseClass, false);
	}

	if (BlackboardComponent)
	{
		BlackboardComponent->ClearValue(TargetBlackboardKeyName);
	}
}

void AEMRAIController::OnStunTagUpdated(const FGameplayTag Tag, const int32 StunTagCount)
{
	if (IsPawnDead()) return;
	
	bPawnStunned = StunTagCount != 0;
	if (IsPawnStunned())
	{
		if (GetBrainComponent())
		{
			GetBrainComponent()->StopLogic("Stun");
		}
	}
	else
	{
		if (GetBrainComponent())
		{
			GetBrainComponent()->StartLogic();
		}
	}
	
}


void AEMRAIController::OnDeathTagUpdated(const FGameplayTag Tag, const int32 DeadTagCount)
{
	bPawnDead = DeadTagCount != 0;
	if (IsPawnDead())
	{
		ClearAndDisableAllSenses();
		if (GetBrainComponent())
		{
			GetBrainComponent()->StopLogic("Dead");	
		}
	}
	else
	{
		if (GetBrainComponent())
		{
			GetBrainComponent()->StartLogic();	
		}
		EnableAllSenses();
	}
}




void AEMRAIController::TargetPerceptionUpdate(AActor* ActorPerceived, FAIStimulus Stimulus)
{
	// this function is called everytime the perception change for THIS ActorPerceived
	const bool bIsActorPerceived = Stimulus.WasSuccessfullySensed();
	if (bIsActorPerceived)
	{
		if (!GetCurrentTarget())
		{
			SetCurrentTarget(ActorPerceived);
		}
	}
	else // Lose perception of this actor
	{
		//If Actor is not dead AI will wait for MaxAge before forgetting
		ForgetActorIfDead(ActorPerceived);
	}
}




void AEMRAIController::ForgetActorIfDead(AActor* ActorToForget)
{
	const UAbilitySystemComponent* ActorToForgetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ActorToForget);
	if (!ActorToForgetASC)
		return;
	
	if (ActorToForgetASC->HasMatchingGameplayTag(MobaStatusTags::Status_Dead))
	{
		if (!AIPerceptionComponent)
		{
			return;
		}
		
		AIPerceptionComponent->ForgetActor(ActorToForget);

		if (ActorToForget == GetCurrentTarget() && BlackboardComponent)
		{
			BlackboardComponent->ClearValue(TargetBlackboardKeyName);
		}
	}
}




void AEMRAIController::TargetPerceptionForgotten(AActor* ForgottenActor)
{
	// Function called when Target is forgotten (lose sight for more than MaxAge or dead)
	if (!ForgottenActor)
		return;

	if (GetCurrentTarget() == ForgottenActor)
	{
		SetCurrentTarget(GetNextPerceivedActor());
	}
}




AActor* AEMRAIController::GetNextPerceivedActor() const
{
	if (!AIPerceptionComponent)
	{
		return nullptr;
	}

	TArray<AActor*> PerceivedActors;
	AIPerceptionComponent->GetPerceivedHostileActors(PerceivedActors);
	
	if (PerceivedActors.Num() == 0)
	{
		return nullptr;
	}

	AActor* NextPerceivedActor = PerceivedActors[0];
	
	return NextPerceivedActor;
}
