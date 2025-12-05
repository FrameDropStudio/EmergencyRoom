#include "Environment/EMRWaitingRoomArea.h"

#include "Components/BoxComponent.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"

AEMRWaitingRoomArea::AEMRWaitingRoomArea(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
    , ManagerComponentClass(UEMRWaitingRoomManagerComponent::StaticClass())
{
    AreaVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AreaVolume"));

    if (ManagerComponentClass)
    {
        ManagerComponent = ObjectInitializer.CreateDefaultSubobject<UActorComponent>(this, TEXT("ManagerComponent"), ManagerComponentClass, ManagerComponentClass, true, false);
    }

    SetRootComponent(AreaVolume);

    bReplicates = true;

    AreaVolume->SetBoxExtent(FVector(200.f));
    AreaVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
