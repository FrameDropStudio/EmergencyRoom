#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EMRWaitingRoomArea.generated.h"

class UActorComponent;
class UBoxComponent;
class UEMRWaitingRoomManagerComponent;

/**
 * Volume wrapper used to mark the waiting room space for patients.
 */
UCLASS()
class LOD_API AEMRWaitingRoomArea : public AActor
{
    GENERATED_BODY()

public:
    AEMRWaitingRoomArea(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "EMR|WaitingRoom")
    UBoxComponent* GetAreaVolume() const { return AreaVolume; }

    UFUNCTION(BlueprintCallable, Category = "EMR|WaitingRoom")
    UActorComponent* GetManagerComponent() const { return ManagerComponent; }

    UFUNCTION(BlueprintCallable, Category = "EMR|WaitingRoom")
    UEMRWaitingRoomManagerComponent* GetWaitingRoomManager() const { return Cast<UEMRWaitingRoomManagerComponent>(ManagerComponent); }

protected:
    UPROPERTY(EditAnywhere, Category = "EMR|WaitingRoom")
    TSubclassOf<UActorComponent> ManagerComponentClass;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Components")
    TObjectPtr<UBoxComponent> AreaVolume;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Components")
    TObjectPtr<UActorComponent> ManagerComponent;
};
