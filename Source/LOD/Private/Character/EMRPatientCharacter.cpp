
#include "Character/EMRPatientCharacter.h"

#include "EMRTags.h"
#include "Data/Patient/EMRPatientData.h"
#include "GAS/EMRAbilitySystemComponent.h"


AEMRPatientCharacter::AEMRPatientCharacter()
{
}

void AEMRPatientCharacter::BeginPlay()
{
    Super::BeginPlay();
}


void AEMRPatientCharacter::InitializeFromPatientData(const UEMRPatientData* InPatientData)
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


void AEMRPatientCharacter::ApplyPatientVisuals()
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


void AEMRPatientCharacter::ApplyPatientAttributes()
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


void AEMRPatientCharacter::GrantPatientAbilities()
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


FGameplayEventData AEMRPatientCharacter::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData;
	
    EventData.EventTag = EMRTags::Patient::Phase::Interaction;
    
    EventData.Target = this;
    EventData.Instigator = InterActor;
	
    EventData.OptionalObject = PatientData;

    return EventData;
}