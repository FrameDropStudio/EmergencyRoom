#include "Framework/EMRLobbyPlayerSlot.h"

#include "Components/CapsuleComponent.h"
#include "Framework/EMRLobbyGameState.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

AEMRLobbyPlayerSlot::AEMRLobbyPlayerSlot()
{
    bReplicates = true;
    bAlwaysRelevant = true;
}

void AEMRLobbyPlayerSlot::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
        {
            LobbyGameState->RegisterLobbySlot(this);
        }
    }
}

void AEMRLobbyPlayerSlot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HasAuthority())
    {
        if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
        {
            LobbyGameState->UnregisterLobbySlot(this);
        }
    }

    Super::EndPlay(EndPlayReason);
}

bool AEMRLobbyPlayerSlot::AssignPlayerState(APlayerState* NewPlayerState)
{
    if (!HasAuthority() || !NewPlayerState)
    {
        return false;
    }

    if (AssignedPlayerState == NewPlayerState)
    {
        return true;
    }

    if (AssignedPlayerState)
    {
        return false;
    }

    SetAssignedPlayerState(NewPlayerState);
    return true;
}

bool AEMRLobbyPlayerSlot::ClearPlayerState()
{
    if (!HasAuthority())
    {
        return false;
    }

    if (!AssignedPlayerState)
    {
        return true;
    }

    SetAssignedPlayerState(nullptr);
    return true;
}

bool AEMRLobbyPlayerSlot::IsOccupied() const
{
    return AssignedPlayerState != nullptr;
}

APlayerState* AEMRLobbyPlayerSlot::GetAssignedPlayerState() const
{
    return AssignedPlayerState;
}

int32 AEMRLobbyPlayerSlot::GetSlotIndex() const
{
    return SlotIndex;
}

FTransform AEMRLobbyPlayerSlot::GetPlacementTransformForPawn(APawn* Pawn) const
{
    FVector Location = GetActorLocation();
    float CapsuleHalfHeight = 0.0f;

    if (const ACharacter* Character = Cast<ACharacter>(Pawn))
    {
        if (const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent())
        {
            CapsuleHalfHeight = CapsuleComponent->GetScaledCapsuleHalfHeight();
        }
    }
    else if (const UCapsuleComponent* CapsuleComponent = Pawn ? Pawn->FindComponentByClass<UCapsuleComponent>() : nullptr)
    {
        CapsuleHalfHeight = CapsuleComponent->GetScaledCapsuleHalfHeight();
    }

    Location.Z += CapsuleHalfHeight;
    return FTransform(GetActorRotation(), Location);
}

void AEMRLobbyPlayerSlot::HandleSlotAssigned_Implementation(APlayerState* NewPlayerState)
{
    if (!HasAuthority() || !NewPlayerState)
    {
        return;
    }

    const AController* OwnerController = Cast<AController>(NewPlayerState->GetOwner());
    APawn* Pawn = OwnerController ? OwnerController->GetPawn() : nullptr;
    if (!Pawn)
    {
        return;
    }

    Pawn->SetActorTransform(GetPlacementTransformForPawn(Pawn));
    Pawn->SetActorHiddenInGame(false);
    Pawn->SetActorEnableCollision(true);
}

void AEMRLobbyPlayerSlot::HandleSlotCleared_Implementation(APlayerState* OldPlayerState)
{
    if (!HasAuthority() || !OldPlayerState)
    {
        return;
    }

    const AController* OwnerController = Cast<AController>(OldPlayerState->GetOwner());
    APawn* Pawn = OwnerController ? OwnerController->GetPawn() : nullptr;
    if (!Pawn)
    {
        return;
    }

    Pawn->SetActorHiddenInGame(true);
    Pawn->SetActorEnableCollision(false);
}

void AEMRLobbyPlayerSlot::OnRep_AssignedPlayerState(APlayerState* PreviousPlayerState)
{
    NotifyAssignmentChanged(PreviousPlayerState, AssignedPlayerState);
}

void AEMRLobbyPlayerSlot::SetAssignedPlayerState(APlayerState* NewPlayerState)
{
    APlayerState* PreviousPlayerState = AssignedPlayerState;
    AssignedPlayerState = NewPlayerState;

    if (HasAuthority())
    {
        NotifyAssignmentChanged(PreviousPlayerState, AssignedPlayerState);
    }
}

void AEMRLobbyPlayerSlot::NotifyAssignmentChanged(APlayerState* PreviousPlayerState, APlayerState* NewPlayerState)
{
    if (PreviousPlayerState && PreviousPlayerState != NewPlayerState)
    {
        HandleSlotCleared(PreviousPlayerState);
    }

    if (NewPlayerState && PreviousPlayerState != NewPlayerState)
    {
        HandleSlotAssigned(NewPlayerState);
    }
}


void AEMRLobbyPlayerSlot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyPlayerSlot, AssignedPlayerState);
}
