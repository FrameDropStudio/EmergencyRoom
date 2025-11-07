
#include "AI/EMRPatient.h"

#include "EMRAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "EMRGameplayTags.h"
#include "EMRTags.h"
#include "Data/Patient/EMRPatientData.h"


FGameplayEventData AEMRPatient::GetInteractionEventData_Implementation(AActor* InterActor) const
{
	FGameplayEventData EventData;
	
	EventData.EventTag = EMRTags::Patient::Phase::Interaction;
    
	EventData.Target = this;
	EventData.Instigator = InterActor;
	
	EventData.OptionalObject = PatientData;

	return EventData;
}


void AEMRPatient::InitializeFromPatientData(const UEMRPatientData* InPatientData)
{
	if (!InPatientData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRPatientCharacter] Attempted to initialize with null PatientData"));
		return;
	}

	PatientData = InPatientData;

	ApplyPatientVisuals();
	ApplyPatientAttributes();
	GrantPatientAbilities();
}


void AEMRPatient::ApplyPatientVisuals()
{
	if (!PatientData) return;

	// Load mesh
	TSoftObjectPtr<USkeletalMesh> MeshPtr = PatientData->GetCharacterMesh();
	if (MeshPtr.IsValid() || !MeshPtr.IsNull())
	{
		USkeletalMesh* LoadedMesh = MeshPtr.LoadSynchronous();
		if (LoadedMesh && GetMesh())
		{
			GetMesh()->SetSkeletalMesh(LoadedMesh);
		}
	}
}


void AEMRPatient::ApplyPatientAttributes()
{
	if (!PatientData || !GetAbilitySystemComponent() || !HasAuthority())
	{
		return;
	}

	TSubclassOf<UGameplayEffect> InitEffect = PatientData->GetInitializationEffectClass();
	if (!InitEffect)
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = GetAbilitySystemComponent()->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = GetAbilitySystemComponent()->MakeOutgoingSpec(
		InitEffect,
		1.0f,
		EffectContext
	);

	if (SpecHandle.IsValid())
	{
		const TArray<FER_AttributeValue>& VitalStats = PatientData->GetDefaultVitalStats();
		for (const FER_AttributeValue& Stat : VitalStats)
		{
			if (Stat.Attribute.IsValid())
			{
				FString AttributeTagString = FString::Printf(TEXT("EMR.Attribute.%s"), *Stat.Attribute.GetName());
				FGameplayTag AttributeTag = FGameplayTag::RequestGameplayTag(FName(*AttributeTagString));

				SpecHandle.Data->SetSetByCallerMagnitude(AttributeTag, Stat.Value);
			}
		}

		GetAbilitySystemComponent()->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}


void AEMRPatient::GrantPatientAbilities()
{
	if (!PatientData || !GetAbilitySystemComponent() || !HasAuthority()) return;

	
	const TArray<TSubclassOf<UGameplayAbility>>& Abilities = PatientData->GetStartupAbilities();
	for (const TSubclassOf<UGameplayAbility>& AbilityClass : Abilities)
	{
		if (AbilityClass)
		{
			GetAbilitySystemComponent()->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
		}
	}
}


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
