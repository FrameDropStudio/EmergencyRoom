
#include "AI/EMRPatient.h"

#include "EMRAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "EMRGameplayTags.h"


void AEMRPatient::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	Super::SetGenericTeamId(NewTeamID);
	// Not necessary to do it on server, but we prefer to keep client/server visuals as close as possible
	PickSkinBasedOnTeamID();
}

void AEMRPatient::OnRep_TeamID()
{
	// Only on Client
	Super::OnRep_TeamID();
	PickSkinBasedOnTeamID();
}

void AEMRPatient::OnDead()
{
	Super::OnDead();
	if (!HasAuthority()) return;

	GetWorldTimerManager().ClearTimer(RespawnCooldownTimer);
	GetWorldTimerManager().SetTimer(RespawnCooldownTimer, this, &AEMRPatient::OnRespawnCooldownEnded, 10.f, false);
}

void AEMRPatient::OnRespawn()
{
	Super::OnRespawn();
	if (!HasAuthority()) return;
	
	bReadyToRespawn = false;
}

bool AEMRPatient::IsActive()
{
	// true if minion not dead
	return !GetAbilitySystemComponent()->HasMatchingGameplayTag(MobaStatusTags::Status_Dead);
}

void AEMRPatient::Activate() const
{
	GetAbilitySystemComponent()->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(MobaStatusTags::Status_Dead));
}

void AEMRPatient::SetGoal(AActor* Goal)
{
	AEMRAIController* MinionAIController = Cast<AEMRAIController>(GetController());
	if (!IsValid(MinionAIController)) return;

	UBlackboardComponent* MinionBlackboardComponent = MinionAIController->GetBlackboardComponent();
	if (!MinionBlackboardComponent) return;

	MinionBlackboardComponent->SetValueAsObject(GoalBlackboardKeyName, Goal);
}

void AEMRPatient::PickSkinBasedOnTeamID()
{
	USkeletalMesh* MeshSkin = SkinMapping.FindRef(GetGenericTeamId());
	if (MeshSkin)
	{
		GetMesh()->SetSkeletalMesh(MeshSkin);
	}
}

bool AEMRPatient::IsReadyToRespawn()
{
	return bReadyToRespawn;
}

void AEMRPatient::OnRespawnCooldownEnded()
{
	bReadyToRespawn = true;
}
