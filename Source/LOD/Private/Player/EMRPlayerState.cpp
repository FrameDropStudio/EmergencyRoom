// EMRPlayerState.cpp

#include "Player/EMRPlayerState.h"

#include "GAS/EMRAbilitySystemComponent.h"
#include "Net/UnrealNetwork.h"

AEMRPlayerState::AEMRPlayerState()
{
    // Replicate to all clients
    SetReplicates(true);
	SetNetUpdateFrequency(10.f);
	
    // Create ASC (authority only, but exists on clients for replication)
    AbilitySystemComponent = CreateDefaultSubobject<UEMRAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(true);
    AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
}


UAbilitySystemComponent* AEMRPlayerState::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}


void AEMRPlayerState::InitializeAbilitySystemForPawn(APawn* InPawn)
{
    if (!HasAuthority() || !InPawn || !AbilitySystemComponent)
    {
        return;
    }

    // Init ASC with PlayerState as Owner and Pawn as Avatar
    AbilitySystemComponent->InitAbilityActorInfo(this, InPawn);

    // Mark as ready and replicate
    bAbilityActorInfoReady = true;

    UE_LOG(LogTemp, Log, TEXT("[PlayerState] AbilityActorInfo initialized for %s (Pawn: %s)"),
        *GetPlayerName(), *InPawn->GetName());
}


void AEMRPlayerState::BeginPlay()
{
    Super::BeginPlay();

    // Client might receive PlayerState before Pawn, so we try init here too
    if (!HasAuthority())
    {
        TryInitAbilityActorInfo();
    }
}


void AEMRPlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->ClearActorInfo();
	}
}


void AEMRPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION_NOTIFY(AEMRPlayerState, bAbilityActorInfoReady, COND_OwnerOnly, REPNOTIFY_Always);
}


void AEMRPlayerState::TryInitAbilityActorInfo()
{
    if (!AbilitySystemComponent ||  !bAbilityActorInfoReady)
    {
        return;
    }

    // Try to get the owning Pawn
    APawn* OwnerPawn = GetPawn();
    if (OwnerPawn && AbilitySystemComponent->GetAvatarActor() == nullptr)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, OwnerPawn);

        UE_LOG(LogTemp, Log, TEXT("[PlayerState] Client: AbilityActorInfo initialized for %s"),
            *GetPlayerName());
    }
}


void AEMRPlayerState::OnRep_AbilityActorInfoReady()
{
    // When server marks ASC as ready, client can init its side
    if (bAbilityActorInfoReady)
    {
        TryInitAbilityActorInfo();
    }
}
