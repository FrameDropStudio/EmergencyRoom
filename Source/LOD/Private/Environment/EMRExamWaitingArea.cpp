#include "Environment/EMRExamWaitingArea.h"

#include "Components/BoxComponent.h"
#include "Environment/EMRExamWaitingSeatManagerComponent.h"

AEMRExamWaitingArea::AEMRExamWaitingArea()
{
    AreaVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AreaVolume"));
    ExamWaitingSeatManager = CreateDefaultSubobject<UEMRExamWaitingSeatManagerComponent>(TEXT("ExamWaitingSeatManager"));
    SetRootComponent(AreaVolume);

    bReplicates = true;

    AreaVolume->SetBoxExtent(FVector(200.f));
    AreaVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
