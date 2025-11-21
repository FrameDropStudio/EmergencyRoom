#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EMRShopItemPoolSubsystem.generated.h"

class AEMRShopItemActor;

USTRUCT()
struct FClinicItemPool
{
    GENERATED_BODY()

    /** Actors currently available for reuse (hidden / collision disabled). */
    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRShopItemActor>> InactiveItems;
};

/**
 * Dynamically growing pool for clinic item actors to amortize spawn cost.
 */
UCLASS()
class LOD_API UEMRShopItemPoolSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

    /** Acquire (or spawn) an item actor, configured and ready at the given transform. */
    AEMRShopItemActor* Acquire(const TSubclassOf<AEMRShopItemActor> ActorClass, const FTransform& SpawnTransform,
                                AActor* NewOwner);

    /** Return an actor to the pool for future reuse. */
    void Release(AEMRShopItemActor* ItemActor);

private:
    AEMRShopItemActor* SpawnNew(const TSubclassOf<AEMRShopItemActor> ActorClass, const FTransform& SpawnTransform,
                                 AActor* NewOwner) const;
    void ReactivatePooledActor(AEMRShopItemActor& ItemActor, const FTransform& SpawnTransform, AActor* NewOwner) const;
    void DeactivateActor(AEMRShopItemActor& ItemActor) const;

    /** Pools keyed per actor class to avoid mixing meshes/behaviour. */
    UPROPERTY()
    TMap<TSubclassOf<AEMRShopItemActor>, FClinicItemPool> Pools;
};
