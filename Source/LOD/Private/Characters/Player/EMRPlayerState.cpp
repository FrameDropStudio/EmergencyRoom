#include "Characters/Player/EMRPlayerState.h"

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


void AEMRPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(AEMRPlayerState, bAbilityActorInfoReady, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(AEMRPlayerState, LobbyPlayerInfo, COND_None, REPNOTIFY_OnChanged);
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
}


void AEMRPlayerState::BeginPlay()
{
    Super::BeginPlay();

	if (HasAuthority())
	{
		UpdateLobbyPlayerInfo();
	}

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


void AEMRPlayerState::SetLobbyReady(bool bReady)
{
	if (!HasAuthority())
	{
		Server_SetLobbyReady(bReady);
		return;
	}

	if (LobbyPlayerInfo.bIsPlayerReady == bReady)
	{
		return;
	}

	LobbyPlayerInfo.bIsPlayerReady = bReady;
	UpdateLobbyPlayerInfo();
	NotifyLobbyPlayerInfoChanged();
}


void AEMRPlayerState::Server_SetLobbyReady_Implementation(bool bReady)
{
	SetLobbyReady(bReady);
}


void AEMRPlayerState::UpdateLobbyPlayerInfo()
{
	if (!HasAuthority())
	{
		Server_UpdateLobbyPlayerInfo();
		return;
	}
	
	LobbyPlayerInfo.PlayerName = FText::FromString(GetPlayerName());
	
	OnRep_LobbyPlayerInfo();
}


void AEMRPlayerState::OnRep_LobbyPlayerInfo()
{
	NotifyLobbyPlayerInfoChanged();
}


void AEMRPlayerState::Server_UpdateLobbyPlayerInfo_Implementation()
{
	UpdateLobbyPlayerInfo();
}


void AEMRPlayerState::NotifyLobbyPlayerInfoChanged()
{
	OnLobbyPlayerInfoChanged.Broadcast(LobbyPlayerInfo);
}
