#include "Environment/EMRWaitingRoomArea.h"

#include "Components/BoxComponent.h"

AEMRWaitingRoomArea::AEMRWaitingRoomArea()
{
    AreaVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AreaVolume"));
    SetRootComponent(AreaVolume);

    AreaVolume->SetBoxExtent(FVector(200.f));
    AreaVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
