#include "Framework/EMRLobbyPlayerSlot.h"

#include "Framework/EMRLobbyGameState.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Lobby/EMRLobbyCharacterDisplayActor.h"
#include "Net/UnrealNetwork.h"
#include "UI/Frontend/Utils/DebugHelper.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h"

AEMRLobbyPlayerSlot::AEMRLobbyPlayerSlot()
{
    bReplicates = true;
    bAlwaysRelevant = true;

    CharacterDisplayActorClass = AEMRLobbyCharacterDisplayActor::StaticClass();
}


void AEMRLobbyPlayerSlot::BeginPlay()
{
    Super::BeginPlay();

    CachePlayerInfoWidget();
    if (CachedPlayerInfoWidgetComponent.IsValid() && !IsOccupied())
    {
        CachedPlayerInfoWidgetComponent->SetHiddenInGame(true);
        CachedPlayerInfoWidgetComponent->SetVisibility(false);
    }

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


bool AEMRLobbyPlayerSlot::GetLobbyPlayerInfo(FLobbyPlayerInfo& OutLobbyPlayerInfo) const
{
    const AEMRPlayerState* EMRPlayerState = GetAssignedEMRPlayerState();
    if (!EMRPlayerState)
    {
        return false;
    }

    OutLobbyPlayerInfo = EMRPlayerState->GetLobbyPlayerInfo();
    return true;
}


AEMRPlayerState* AEMRLobbyPlayerSlot::GetAssignedEMRPlayerState() const
{
    return Cast<AEMRPlayerState>(AssignedPlayerState);
}


void AEMRLobbyPlayerSlot::HandleSlotAssigned_Implementation(APlayerState* NewPlayerState)
{
    AEMRPlayerState* EMRPlayerState = Cast<AEMRPlayerState>(NewPlayerState);
    if (!EMRPlayerState)
    {
        return;
    }

    BoundPlayerState = EMRPlayerState;
    EMRPlayerState->OnLobbyPlayerInfoChanged.AddDynamic(this, &ThisClass::HandleLobbyPlayerInfoChanged);
    HandleLobbyPlayerInfoChanged(EMRPlayerState->GetLobbyPlayerInfo());

    CachePlayerInfoWidget();
    if (CachedPlayerInfoWidgetInstance.IsValid())
    {
        CachedPlayerInfoWidgetInstance->SetAssignedPlayerState(EMRPlayerState);
    }

    if (HasAuthority())
    {
        SpawnCharacterDisplayActor();
        UpdateCharacterDisplayActor(EMRPlayerState->GetLobbyPlayerInfo());
    }
}

void AEMRLobbyPlayerSlot::HandleSlotCleared_Implementation(APlayerState* OldPlayerState)
{
    AEMRPlayerState* EMRPlayerState = Cast<AEMRPlayerState>(OldPlayerState);
    if (EMRPlayerState)
    {
        EMRPlayerState->OnLobbyPlayerInfoChanged.RemoveDynamic(this, &ThisClass::HandleLobbyPlayerInfoChanged);
    }

    BoundPlayerState.Reset();

    CachePlayerInfoWidget();
    if (CachedPlayerInfoWidgetInstance.IsValid())
    {
        CachedPlayerInfoWidgetInstance->ClearPlayerInfo();
        CachedPlayerInfoWidgetInstance->SetAssignedPlayerState(nullptr);
    }

    if (CachedPlayerInfoWidgetComponent.IsValid())
    {
        CachedPlayerInfoWidgetComponent->SetHiddenInGame(true);
        CachedPlayerInfoWidgetComponent->SetVisibility(false);
    }

    if (HasAuthority())
    {
        DestroyCharacterDisplayActor();
    }
}


void AEMRLobbyPlayerSlot::OnRep_AssignedPlayerState(APlayerState* PreviousPlayerState)
{
    NotifyAssignmentChanged(PreviousPlayerState, AssignedPlayerState);
}


void AEMRLobbyPlayerSlot::HandleLobbyPlayerInfoChanged(const FLobbyPlayerInfo& Info)
{
    OnLobbyPlayerInfoChanged(Info);

    CachePlayerInfoWidget();
    if (CachedPlayerInfoWidgetInstance.IsValid())
    {
        CachedPlayerInfoWidgetInstance->SetPlayerInfo(Info.PlayerName, Info.bIsPlayerReady);
    }

    if (CachedPlayerInfoWidgetComponent.IsValid())
    {
        CachedPlayerInfoWidgetComponent->SetHiddenInGame(false);
        CachedPlayerInfoWidgetComponent->SetVisibility(true);
    }

    if (HasAuthority())
    {
        UpdateCharacterDisplayActor(Info);
    }
}


void AEMRLobbyPlayerSlot::CachePlayerInfoWidget()
{
    if (CachedPlayerInfoWidgetComponent.IsValid())
    {
        if (!CachedPlayerInfoWidgetInstance.IsValid())
        {
            CachedPlayerInfoWidgetInstance = Cast<UEMRFrontendPlayerSlotInfosWidget>(CachedPlayerInfoWidgetComponent->GetUserWidgetObject());
        }
        return;
    }

    TInlineComponentArray<UWidgetComponent*> WidgetComponents(this);
    for (UWidgetComponent* WidgetComponent : WidgetComponents)
    {
        if (!WidgetComponent)
        {
            continue;
        }

        UClass* WidgetClass = WidgetComponent->GetWidgetClass();
        if (WidgetClass && WidgetClass->IsChildOf(UEMRFrontendPlayerSlotInfosWidget::StaticClass()))
        {
            CachedPlayerInfoWidgetComponent = WidgetComponent;
            CachedPlayerInfoWidgetInstance = Cast<UEMRFrontendPlayerSlotInfosWidget>(WidgetComponent->GetUserWidgetObject());
            CachedPlayerInfoWidgetComponent->SetDrawAtDesiredSize(true);
            CachedPlayerInfoWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            break;
        }
    }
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

void AEMRLobbyPlayerSlot::SpawnCharacterDisplayActor()
{
    if (!HasAuthority() || SpawnedCharacterDisplayActor.IsValid())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    TSubclassOf<AEMRLobbyCharacterDisplayActor> SpawnClass = CharacterDisplayActorClass;
    if (!SpawnClass)
    {
        SpawnClass = AEMRLobbyCharacterDisplayActor::StaticClass();
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AEMRLobbyCharacterDisplayActor* SpawnedActor = World->SpawnActor<AEMRLobbyCharacterDisplayActor>(SpawnClass, GetActorTransform(), SpawnParams);
    if (!SpawnedActor)
    {
        return;
    }

    SpawnedActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
    SpawnedCharacterDisplayActor = SpawnedActor;
}

void AEMRLobbyPlayerSlot::DestroyCharacterDisplayActor()
{
    if (!HasAuthority())
    {
        return;
    }

    if (AEMRLobbyCharacterDisplayActor* SpawnedActor = SpawnedCharacterDisplayActor.Get())
    {
        SpawnedActor->Destroy();
    }

    SpawnedCharacterDisplayActor.Reset();
}

void AEMRLobbyPlayerSlot::UpdateCharacterDisplayActor(const FLobbyPlayerInfo& Info)
{
    if (!HasAuthority())
    {
        return;
    }

    if (AEMRLobbyCharacterDisplayActor* SpawnedActor = SpawnedCharacterDisplayActor.Get())
    {
        SpawnedActor->SetCharacterIndex(Info.SelectedCharacterIndex);
    }
}
