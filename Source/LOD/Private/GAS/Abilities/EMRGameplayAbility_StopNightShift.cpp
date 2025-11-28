#include "GAS/Abilities/EMRGameplayAbility_StopNightShift.h"

#include "Run/NightShiftGameMode.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/World.h"


UEMRGameplayAbility_StopNightShift::UEMRGameplayAbility_StopNightShift()
{
    InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Abilities::StopNightShift;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}

void UEMRGameplayAbility_StopNightShift::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    if (!HasAuthority(&ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (ANightShiftGameMode* NightShiftGameMode = GetNightShiftGameMode())
    {
        if (IsNightShiftInOvertime(*NightShiftGameMode))
        {
            NightShiftGameMode->NotifyNightShiftFinished();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[GA_StopNightShift] Ignored trigger outside overtime"));
        }
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

ANightShiftGameMode* UEMRGameplayAbility_StopNightShift::GetNightShiftGameMode() const
{
    if (const UWorld* World = GetWorld())
    {
        return World->GetAuthGameMode<ANightShiftGameMode>();
    }

    return nullptr;
}

bool UEMRGameplayAbility_StopNightShift::IsNightShiftInOvertime(const ANightShiftGameMode& GameMode) const
{
    if (const AEMRNightShiftGameState* NightShiftGameState = GameMode.GetGameState<AEMRNightShiftGameState>())
    {
        return NightShiftGameState->IsInNightShiftOvertime();
    }

    return false;
}
