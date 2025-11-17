#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EMRClinicItemPoolSubsystem.generated.h"

class AEMRClinicItemActor;

USTRUCT()
struct FClinicItemPool
{
    GENERATED_BODY()

    /** Actors currently available for reuse (hidden / collision disabled). */
    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRClinicItemActor>> InactiveItems;
};

/**
 * Dynamically growing pool for clinic item actors to amortize spawn cost.
 */
UCLASS()
class LOD_API UEMRClinicItemPoolSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

    /** Acquire (or spawn) an item actor, configured and ready at the given transform. */
    AEMRClinicItemActor* Acquire(const TSubclassOf<AEMRClinicItemActor> ActorClass, const FTransform& SpawnTransform,
                                AActor* NewOwner);

    /** Return an actor to the pool for future reuse. */
    void Release(AEMRClinicItemActor* ItemActor);

private:
    AEMRClinicItemActor* SpawnNew(const TSubclassOf<AEMRClinicItemActor> ActorClass, const FTransform& SpawnTransform,
                                 AActor* NewOwner) const;
    void ReactivatePooledActor(AEMRClinicItemActor& ItemActor, const FTransform& SpawnTransform, AActor* NewOwner) const;
    void DeactivateActor(AEMRClinicItemActor& ItemActor) const;

    /** Pools keyed per actor class to avoid mixing meshes/behaviour. */
    UPROPERTY()
    TMap<TSubclassOf<AEMRClinicItemActor>, FClinicItemPool> Pools;
};
