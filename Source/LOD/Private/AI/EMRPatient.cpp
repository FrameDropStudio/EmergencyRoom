
#include "AI/EMRPatient.h"

#include "EMRAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "EMRGameplayTagsDeprecated.h"
#include "EMRTags.h"
#include "Data/Patient/EMRPatientData.h"
#include "Engine/StreamableManager.h"
#include "Framework/EMRAssetManager.h"
#include "Net/UnrealNetwork.h"



void AEMRPatient::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, PatientDataID, COND_None, REPNOTIFY_Always);
}


void AEMRPatient::InitializeFromPatientData(const UEMRPatientData* InPatientData)
{
	if (!InPatientData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRPatientCharacter] Attempted to initialize with null PatientData"));
		return;
	}

	PatientData = InPatientData;

	if (HasAuthority())
	{
		PatientDataID = InPatientData->GetPrimaryAssetId();

		ApplyPatientVisuals();
		ApplyPatientAttributes();
		GrantStartupAbilities();
		GrantStartupEffects();
	}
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
				FGameplayTag AttributeTag = GetAttributeTag(Stat.Attribute);
				if (AttributeTag.IsValid())
				{
					SpecHandle.Data->SetSetByCallerMagnitude(AttributeTag, Stat.Value);
				}
			}
		}

		GetAbilitySystemComponent()->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}


void AEMRPatient::GrantStartupAbilities()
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


void AEMRPatient::GrantStartupEffects()
{
	if (!PatientData || !GetAbilitySystemComponent() || !HasAuthority())
	{
		return;
	}

	const TArray<TSubclassOf<UGameplayEffect>>& Effects = PatientData->GetStartupEffects();
	for (const TSubclassOf<UGameplayEffect>& Effect : Effects)
	{
		if (Effect)
		{
			FGameplayEffectContextHandle EffectContext = GetAbilitySystemComponent()->MakeEffectContext();
			EffectContext.AddSourceObject(this);

			FGameplayEffectSpecHandle SpecHandle = GetAbilitySystemComponent()->MakeOutgoingSpec(
				Effect,
				1.0f,
				EffectContext
			);

			if (SpecHandle.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("[EMRPatientCharacter] Granting effect: %s"), *Effect->GetName());
				GetAbilitySystemComponent()->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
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


void AEMRPatient::LoadPatientDataFromID()
{
	if (!PatientDataID.IsValid()) return;

	UEMRAssetManager& AssetManager = UEMRAssetManager::Get();
	
	FStreamableDelegate LoadDelegate;
	LoadDelegate.BindLambda([this]()
	{
		UObject* LoadedAsset = UEMRAssetManager::Get().GetPrimaryAssetObject(PatientDataID);
		PatientData = Cast<UEMRPatientData>(LoadedAsset);

		if (PatientData)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Client] PatientData loaded: %s"), *PatientData->GetName());
			ApplyPatientVisuals();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[Client] Failed to load PatientData from ID: %s"), *PatientDataID.ToString());
		}
	});

	AssetManager.LoadPrimaryAsset(PatientDataID, TArray<FName>(), LoadDelegate);
}


void AEMRPatient::OnRep_PatientDataID()
{
	if (!PatientDataID.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Client] Received invalid PatientDataID"));
		return;
	}

	LoadPatientDataFromID();
}


FGameplayTag AEMRPatient::GetAttributeTag(const FGameplayAttribute& Attribute)
{
	static TMap<FGameplayAttribute, FGameplayTag> AttributeTagMap;

	if (AttributeTagMap.Num() == 0)
	{
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetHeartRateAttribute(), EMRTags::Attributes::Patient::HeartRate);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetBloodPressureSystolicAttribute(), EMRTags::Attributes::Patient::BloodPressureSystolic);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetBloodPressureDiastolicAttribute(), EMRTags::Attributes::Patient::BloodPressureDiastolic);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetOxygenSaturationAttribute(), EMRTags::Attributes::Patient::OxygenSaturation);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetRespiratoryRateAttribute(), EMRTags::Attributes::Patient::RespiratoryRate);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetTemperatureAttribute(), EMRTags::Attributes::Patient::Temperature);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetGlasgowScoreAttribute(), EMRTags::Attributes::Patient::GlasgowScore);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetPatienceAttribute(), EMRTags::Attributes::Patient::Patience);
		AttributeTagMap.Add(UEMRPatientAttributeSet::GetMaxPatienceAttribute(), EMRTags::Attributes::Patient::MaxPatience);
	}

	const FGameplayTag* Tag = AttributeTagMap.Find(Attribute);
	return Tag ? *Tag : FGameplayTag::EmptyTag;
}