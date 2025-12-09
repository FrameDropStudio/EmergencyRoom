#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EMRShopItemPoolSubsystem.generated.h"

class AEMRItemActor;

USTRUCT()
struct FClinicItemPool
{
    GENERATED_BODY()

    /** Actors currently available for reuse (hidden / collision disabled). */
    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRItemActor>> InactiveItems;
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
    AEMRItemActor* Acquire(const TSubclassOf<AEMRItemActor> ActorClass, const FTransform& SpawnTransform,
                                AActor* NewOwner);

    /** Return an actor to the pool for future reuse. */
    void Release(AEMRItemActor* ItemActor);

private:
    AEMRItemActor* SpawnNew(const TSubclassOf<AEMRItemActor> ActorClass, const FTransform& SpawnTransform,
                                 AActor* NewOwner) const;
    void ReactivatePooledActor(AEMRItemActor& ItemActor, const FTransform& SpawnTransform, AActor* NewOwner) const;
    void DeactivateActor(AEMRItemActor& ItemActor) const;

    /** Pools keyed per actor class to avoid mixing meshes/behaviour. */
    UPROPERTY()
    TMap<TSubclassOf<AEMRItemActor>, FClinicItemPool> Pools;
};
