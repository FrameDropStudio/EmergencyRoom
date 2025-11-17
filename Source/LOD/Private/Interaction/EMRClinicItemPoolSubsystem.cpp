
#include "Interaction/EMRClinicItemPoolSubsystem.h"

#include "Interaction/EMRClinicItemActor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"


bool UEMRClinicItemPoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}


AEMRClinicItemActor* UEMRClinicItemPoolSubsystem::Acquire(const TSubclassOf<AEMRClinicItemActor> ActorClass,
                                                         const FTransform& SpawnTransform, AActor* NewOwner)
{
    if (!GetWorld() || !ActorClass)
    {
        return nullptr;
    }

    FClinicItemPool& Pool = Pools.FindOrAdd(ActorClass);

    while (Pool.InactiveItems.Num() > 0)
    {
    	TWeakObjectPtr<AEMRClinicItemActor> CachedActor = Pool.InactiveItems.Pop();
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


void UEMRClinicItemPoolSubsystem::Release(AEMRClinicItemActor* ItemActor)
{
    if (!ItemActor)
    {
        return;
    }

    const TSubclassOf<AEMRClinicItemActor> ActorClass = ItemActor->GetClass();
    FClinicItemPool& Pool = Pools.FindOrAdd(ActorClass);

    DeactivateActor(*ItemActor);
    Pool.InactiveItems.Add(ItemActor);
}


AEMRClinicItemActor* UEMRClinicItemPoolSubsystem::SpawnNew(const TSubclassOf<AEMRClinicItemActor> ActorClass,
                                                          const FTransform& SpawnTransform, AActor* NewOwner) const
{
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = NewOwner;
    SpawnParams.Instigator = NewOwner ? NewOwner->GetInstigator() : nullptr;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    AEMRClinicItemActor* NewActor = GetWorld()->SpawnActor<AEMRClinicItemActor>(ActorClass, SpawnTransform, SpawnParams);
    if (NewActor)
    {
        ReactivatePooledActor(*NewActor, SpawnTransform, NewOwner);
    }

    return NewActor;
}


void UEMRClinicItemPoolSubsystem::ReactivatePooledActor(AEMRClinicItemActor& ItemActor, const FTransform& SpawnTransform,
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


void UEMRClinicItemPoolSubsystem::DeactivateActor(AEMRClinicItemActor& ItemActor) const
{
    ItemActor.SetActorHiddenInGame(true);
    ItemActor.SetActorEnableCollision(false);
    ItemActor.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    ItemActor.SetItemOwner(nullptr);
    ItemActor.ForceNetUpdate();
}
