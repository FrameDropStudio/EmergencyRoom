
#include "GAS/Abilities/EMRGameplayAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "EMRGameplayTagsDeprecated.h"
#include "Kismet/KismetSystemLibrary.h"

UEMRGameplayAbility::UEMRGameplayAbility()
{
	ActivationBlockedTags.AddTag(MobaStatusTags::Status_Dead);
	ActivationBlockedTags.AddTag(MobaStatusTags::Status_Stun);
}



bool UEMRGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const FGameplayAbilitySpec* AbilitySpec = ActorInfo->AbilitySystemComponent->FindAbilitySpecFromHandle(Handle);
	if (AbilitySpec && AbilitySpec->Level <= 0)
	{
		return false;
	}
	
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}





UAnimInstance* UEMRGameplayAbility::GetAvatarAnimInstance() const
{
	const USkeletalMeshComponent* AvatarSkeletalMeshComponent = GetOwningComponentFromActorInfo();
	if (!AvatarSkeletalMeshComponent)
	{
		return nullptr;
	}
		
	return AvatarSkeletalMeshComponent->GetAnimInstance();	
}


void UEMRGameplayAbility::PlayMontageLocally(UAnimMontage* MontageToPlay)
{
	UAnimInstance* AvatarAnimInstance = GetAvatarAnimInstance();
	if (!AvatarAnimInstance && !MontageToPlay) { return; }

	if (!AvatarAnimInstance->Montage_IsPlaying(MontageToPlay))
	{
		AvatarAnimInstance->Montage_Play(MontageToPlay);
	}
}


void UEMRGameplayAbility::StopMontageAfterCurrentSection(UAnimMontage* MontageToStop)
{
	UAnimInstance* AvatarAnimInstance = GetAvatarAnimInstance();
	if (!AvatarAnimInstance && !MontageToStop) { return; }

	const FName CurrentSectionName = AvatarAnimInstance->Montage_GetCurrentSection(MontageToStop);
	AvatarAnimInstance->Montage_SetNextSection(CurrentSectionName, NAME_None, MontageToStop);
	
}


ACharacter* UEMRGameplayAbility::GetAvatarCharacter()
{
	if (!AvatarCharacter)
	{
		AvatarCharacter = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	}

	return AvatarCharacter;
}


void UEMRGameplayAbility::SendLocalGameplayEvent(const FGameplayTag& EventTag, const FGameplayEventData& EventData)
{
	UAbilitySystemComponent* OwnerASC = GetAbilitySystemComponentFromActorInfo();
	if (OwnerASC)
	{
		OwnerASC->HandleGameplayEvent(EventTag, &EventData);
	}
}
