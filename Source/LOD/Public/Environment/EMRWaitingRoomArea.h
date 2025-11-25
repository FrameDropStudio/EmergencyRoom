#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EMRWaitingRoomArea.generated.h"

class UBoxComponent;

/**
 * Volume wrapper used to mark the waiting room space for patients.
 */
UCLASS()
class LOD_API AEMRWaitingRoomArea : public AActor
{
    GENERATED_BODY()

public:
    AEMRWaitingRoomArea();

    UFUNCTION(BlueprintCallable, Category = "EMR|WaitingRoom")
    UBoxComponent* GetAreaVolume() const { return AreaVolume; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Components")
    TObjectPtr<UBoxComponent> AreaVolume;
};
