
#include "Subsystems/EMRShopItemPoolSubsystem.h"

#include "Shop/EMRItemActor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"


bool UEMRShopItemPoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}


AEMRItemActor* UEMRShopItemPoolSubsystem::Acquire(const TSubclassOf<AEMRItemActor> ActorClass,
                                                         const FTransform& SpawnTransform, AActor* NewOwner)
{
    if (!GetWorld() || !ActorClass)
    {
        return nullptr;
    }

    FClinicItemPool& Pool = Pools.FindOrAdd(ActorClass);

    while (Pool.InactiveItems.Num() > 0)
    {
    	TWeakObjectPtr<AEMRItemActor> CachedActor = Pool.InactiveItems.Pop();
        if (CachedActor.IsValid())
        {
            if (CachedActor.IsValid())
            {
                ReactivatePooledActor(*CachedActor.Get(), SpawnTransform, NewOwner);
                return CachedActor.Get();
            }
        }
    }

    return SpawnNew(ActorClass, SpawnTransform, NewOwner);
}


void UEMRShopItemPoolSubsystem::Release(AEMRItemActor* ItemActor)
{
    if (!ItemActor)
    {
        return;
    }

    const TSubclassOf<AEMRItemActor> ActorClass = ItemActor->GetClass();
    FClinicItemPool& Pool = Pools.FindOrAdd(ActorClass);

    DeactivateActor(*ItemActor);
    Pool.InactiveItems.Add(ItemActor);
}


AEMRItemActor* UEMRShopItemPoolSubsystem::SpawnNew(const TSubclassOf<AEMRItemActor> ActorClass,
                                                          const FTransform& SpawnTransform, AActor* NewOwner) const
{
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = NewOwner;
    SpawnParams.Instigator = NewOwner ? NewOwner->GetInstigator() : nullptr;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    AEMRItemActor* NewActor = GetWorld()->SpawnActor<AEMRItemActor>(ActorClass, SpawnTransform, SpawnParams);
    if (NewActor)
    {
        ReactivatePooledActor(*NewActor, SpawnTransform, NewOwner);
    }

    return NewActor;
}


void UEMRShopItemPoolSubsystem::ReactivatePooledActor(AEMRItemActor& ItemActor, const FTransform& SpawnTransform,
                                                       AActor* NewOwner) const
{
    ItemActor.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    ItemActor.SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::ResetPhysics);
    ItemActor.SetActorHiddenInGame(false);
    ItemActor.SetActorEnableCollision(true);
    ItemActor.SetItemOwner(NewOwner);
    ItemActor.ForceNetUpdate();
	ItemActor.FlushNetDormancy();
}


void UEMRShopItemPoolSubsystem::DeactivateActor(AEMRItemActor& ItemActor) const
{
    ItemActor.SetActorHiddenInGame(true);
    ItemActor.SetActorEnableCollision(false);
    ItemActor.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    ItemActor.SetItemOwner(nullptr);
    ItemActor.ForceNetUpdate();
}
