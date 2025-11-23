#include "GAS/Abilities/EMRGameplayAbility_SelectNightShift.h"

#include "AbilitySystemComponent.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRHubGameMode.h"
#include "Framework/EMRRunGameState.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"

UEMRGameplayAbility_SelectNightShift::UEMRGameplayAbility_SelectNightShift()
{
    InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Abilities::SelectNightShift;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);

    ActivationBlockedTags.AddTag(EMRTags::GameMode::Hub::PendingNightShift);
}


void UEMRGameplayAbility_SelectNightShift::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    if (!HasAuthority(&ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    const int32 OfferIndex = TriggerEventData ? FMath::RoundToInt(TriggerEventData->EventMagnitude) : INDEX_NONE;
    if (OfferIndex < 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GA_SelectNightShift] No valid offer index in event payload."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    UEMRNightShiftDefinition* NightShiftDefinition = ResolveDefinitionFromOfferIndex(ActorInfo, OfferIndex);
    if (!NightShiftDefinition)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GA_SelectNightShift] Offer index %d could not be resolved."), OfferIndex);
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (!ValidateSelection(ActorInfo, NightShiftDefinition))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    CacheSelectionOnServer(ActorInfo, NightShiftDefinition);

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AController* Controller = GetAvatarActorFromActorInfo()->GetInstigatorController();
	if (!Controller)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	
	AEMRPlayerState* PlayerState = Controller->GetPlayerState<AEMRPlayerState>();
	if (!PlayerState)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	TSubclassOf<UGameplayEffect> Effect = PlayerState->GetAddTagsToPlayerEffect();
	if (!Effect)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	
	// Apply effect
	FGameplayEffectContextHandle EffectContext = PlayerState->GetAbilitySystemComponent()->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = PlayerState->GetAbilitySystemComponent()->MakeOutgoingSpec(Effect,1.0f,EffectContext);

	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->DynamicGrantedTags.AddTag(EMRTags::GameMode::Hub::PendingNightShift);
		FActiveGameplayEffectHandle ActiveHandle = PlayerState->GetAbilitySystemComponent()->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		PendingNightShiftEffects.Add(ActiveHandle);
	}
	
 

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


bool UEMRGameplayAbility_SelectNightShift::ValidateSelection(const FGameplayAbilityActorInfo* ActorInfo, UEMRNightShiftDefinition* Definition) const
{
    if (!ActorInfo || !GetAvatarActorFromActorInfo())
    {
        return false;
    }

    const UWorld* World = GetAvatarActorFromActorInfo()->GetWorld();
    const AEMRRunGameState* RunGameState = World ? World->GetGameState<AEMRRunGameState>() : nullptr;
    if (!RunGameState)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GA_SelectNightShift] RunGameState unavailable."));
        return false;
    }

    if (RunGameState->GetRunPhase() != EER_RunPhase::Hub)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GA_SelectNightShift] Selection rejected: phase is not Hub."));
        return false;
    }

    const TArray<UEMRNightShiftDefinition*>& AvailableNightShifts = RunGameState->GetAvailableNextNightShifts();
    if (!AvailableNightShifts.Contains(Definition))
    {
        UE_LOG(LogTemp, Warning, TEXT("[GA_SelectNightShift] Selection rejected: %s not in offers."), *Definition->GetName());
        return false;
    }

    return true;
}

UEMRNightShiftDefinition* UEMRGameplayAbility_SelectNightShift::ResolveDefinitionFromOfferIndex(const FGameplayAbilityActorInfo* ActorInfo, int32 OfferIndex) const
{
    if (!ActorInfo || !GetAvatarActorFromActorInfo())
    {
        return nullptr;
    }

    if (OfferIndex < 0)
    {
        return nullptr;
    }

    const UWorld* World = GetAvatarActorFromActorInfo()->GetWorld();
    const AEMRRunGameState* RunGameState = World ? World->GetGameState<AEMRRunGameState>() : nullptr;
    if (!RunGameState)
    {
        return nullptr;
    }

    const TArray<UEMRNightShiftDefinition*>& Offers = RunGameState->GetAvailableNextNightShifts();
    return Offers.IsValidIndex(OfferIndex) ? Offers[OfferIndex] : nullptr;
}


void UEMRGameplayAbility_SelectNightShift::CacheSelectionOnServer(const FGameplayAbilityActorInfo* ActorInfo, UEMRNightShiftDefinition* Definition) const
{
    if (!ActorInfo || !GetAvatarActorFromActorInfo())
    {
        return;
    }

    UWorld* World = GetAvatarActorFromActorInfo()->GetWorld();
    if (!World)
    {
        return;
    }

    if (AEMRHubGameMode* HubGameMode = World->GetAuthGameMode<AEMRHubGameMode>())
    {
        HubGameMode->Server_StartNightShiftFromSelection(Definition);
        return;
    }

    AEMRRunGameState* RunGameState = World->GetGameState<AEMRRunGameState>();
    if (!RunGameState)
    {
        return;
    }

    RunGameState->SetCurrentNightShiftDefinition(Definition);

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = World->GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>())
    {
        ProgressionSubsystem->SetPendingNightShiftForTravel(Definition);
        ProgressionSubsystem->CacheFromGameState(RunGameState);
    }
}
