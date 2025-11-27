#include "Environment/EMRHospitalExit.h"

#include "Components/ArrowComponent.h"

AEMRHospitalExit::AEMRHospitalExit()
{
        PrimaryActorTick.bCanEverTick = false;

        ExitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ExitPoint"));
        SetRootComponent(ExitPoint);
}

FTransform AEMRHospitalExit::GetExitTransform() const
{
        if (ExitPoint)
        {
                return ExitPoint->GetComponentTransform();
        }

        return GetActorTransform();
}
