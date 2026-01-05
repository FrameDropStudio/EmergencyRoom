#include "Lobby/EMRLobbyCharacterDisplayActor.h"

#include "Components/SkeletalMeshComponent.h"
#include "Framework/EMRLobbyGameState.h"
#include "Lobby/EMRLobbyCharacterCatalog.h"
#include "Net/UnrealNetwork.h"

AEMRLobbyCharacterDisplayActor::AEMRLobbyCharacterDisplayActor()
{
    bReplicates = true;
    bAlwaysRelevant = true;

    MeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComponent"));
    SetRootComponent(MeshComponent);
    MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEMRLobbyCharacterDisplayActor::SetCharacterIndex(int32 NewIndex)
{
    if (!HasAuthority())
    {
        return;
    }

    if (CharacterIndex == NewIndex)
    {
        return;
    }

    CharacterIndex = NewIndex;
    OnRep_CharacterIndex();
}

void AEMRLobbyCharacterDisplayActor::OnRep_CharacterIndex()
{
    ApplyCharacterDefinition();
}

void AEMRLobbyCharacterDisplayActor::ApplyCharacterDefinition()
{
    if (!MeshComponent)
    {
        return;
    }

    const AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr;
    const UEMRLobbyCharacterCatalog* Catalog = LobbyGameState ? LobbyGameState->GetLobbyCharacterCatalog() : nullptr;
    if (!Catalog || Catalog->Characters.IsEmpty())
    {
        static bool bWarnedMissingCatalog = false;
        if (!bWarnedMissingCatalog)
        {
            UE_LOG(LogTemp, Warning, TEXT("[LobbyCharacterDisplay] Missing or empty lobby character catalog."));
            bWarnedMissingCatalog = true;
        }
        MeshComponent->SetSkeletalMesh(nullptr);
        return;
    }

    int32 ResolvedIndex = CharacterIndex;
    if (!Catalog->Characters.IsValidIndex(ResolvedIndex))
    {
        ResolvedIndex = FMath::Clamp(Catalog->DefaultCharacterIndex, 0, Catalog->Characters.Num() - 1);
    }

    const FLobbyCharacterDefinition* Definition = Catalog->GetCharacterDefinition(ResolvedIndex);
    if (!Definition)
    {
        MeshComponent->SetSkeletalMesh(nullptr);
        return;
    }

    MeshComponent->SetSkeletalMesh(Definition->SkeletalMesh);
    if (Definition->AnimClass)
    {
        MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
        MeshComponent->SetAnimInstanceClass(Definition->AnimClass);
    }
    else
    {
        MeshComponent->SetAnimInstanceClass(nullptr);
    }

    MeshComponent->SetRelativeTransform(Definition->RelativeTransform);
    MeshComponent->AddLocalRotation(Definition->SlotRotationOffset);
}

void AEMRLobbyCharacterDisplayActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyCharacterDisplayActor, CharacterIndex);
}
