

#include "EMRCameraAimComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "EMRPlayerCharacter.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Camera/CameraComponent.h"
#include "Data/EMRCameraAimingProfile.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "EMRGameplayTagsDeprecated.h"


UEMRCameraAimComponent::UEMRCameraAimComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}




void UEMRCameraAimComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCamera.IsValid())
	{
		SetComponentTickEnabled(false);
		return;
	}
	
	
	if (!IsCameraTransitionFinished())
	{
		MoveCameraToTargetLocation(DeltaTime);	
	}
}




void UEMRCameraAimComponent::MoveCameraToTargetLocation(float DeltaTime)
{
	const float Alpha = FMath::Clamp(DeltaTime * AimTransitionSpeed, 0.f, 1.f);
	NewCameraRelativeLocation = FMath::Lerp(CachedCameraRelativeLocation, CameraTargetRelativeLocation, Alpha);
	OwnerCamera->SetRelativeLocation(NewCameraRelativeLocation);
}




bool UEMRCameraAimComponent::IsCameraTransitionFinished()
{
	CachedCameraRelativeLocation = OwnerCamera->GetRelativeLocation();
	
	if (FVector::Dist(CachedCameraRelativeLocation, CameraTargetRelativeLocation) <= KINDA_SMALL_NUMBER)
	{
		OwnerCamera->SetRelativeLocation(CameraTargetRelativeLocation);
		SetComponentTickEnabled(false);
		return true;
	}
	return false;
}




void UEMRCameraAimComponent::BeginPlay()
{
	Super::BeginPlay();
	
	OwnerCharacter = GetOwner<AEMRPlayerCharacter>();
	if (!OwnerCharacter || !OwnerCharacter->IsLocallyControlled()) { return; }
	
	OwnerCamera = OwnerCharacter->FindComponentByClass<UCameraComponent>();
	if (!OwnerCamera.IsValid()) { return; }

	OwnerASC = Cast<UEMRAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter));
	if (!OwnerASC) { return; }

	
	CameraDefaultRelativeLocation = OwnerCamera->GetRelativeLocation();
	
	OwnerASC->RegisterGameplayTagEvent(MobaAbilityAimingEventTags::Ability_Aiming, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAimingTagChanged);
}




void UEMRCameraAimComponent::OnAimingTagChanged(const FGameplayTag AimingTag, const int32 AimingTagCount)
{
	if (!OwnerCamera.IsValid() || !OwnerASC) { return; }
	
	bAiming = AimingTagCount > 0;
	
	if (bAiming)
	{
		FindAimingProfileBasedOnChildGameplayTag();
		
		if (!CameraAimingProfile) { return; }
		
		CameraTargetRelativeLocation = CameraAimingProfile->TargetCameraOffset;
		AimTransitionSpeed = CameraAimingProfile->InTransitionSpeed;
	}
	else
	{
		CameraAimingProfile = CameraAimProfileMap.FindRef(LastAimingTag);
		if (CameraAimingProfile)
		{
			CameraTargetRelativeLocation = CameraDefaultRelativeLocation;
			AimTransitionSpeed = CameraAimingProfile->OutTransitionSpeed;

			LastAimingTag = FGameplayTag::EmptyTag;	
		}
	}
	
	SetComponentTickEnabled(true);
}




void UEMRCameraAimComponent::FindAimingProfileBasedOnChildGameplayTag()
{
	FGameplayTagContainer OwnedTags;
	OwnerASC->GetOwnedGameplayTags(OwnedTags);

	for (const FGameplayTag& Tag : OwnedTags)
	{
		if (Tag.MatchesTag(MobaAbilityAimingEventTags::Ability_Aiming) && !Tag.MatchesTagExact(MobaAbilityAimingEventTags::Ability_Aiming))
		{
			CameraAimingProfile = CameraAimProfileMap.FindRef(Tag);
			if (!CameraAimingProfile) { continue; }
			LastAimingTag = Tag;
				
			break;
		}
	}
}


