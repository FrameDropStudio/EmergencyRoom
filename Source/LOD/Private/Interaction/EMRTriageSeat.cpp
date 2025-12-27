#include "Interaction/EMRTriageSeat.h"

#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "GAS/EMRTags.h"
#include "LOD/EMRCollisionChannels.h"

AEMRTriageSeat::AEMRTriageSeat()
{
	PrimaryActorTick.bCanEverTick = false;

	SeatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SeatMesh"));
	SetRootComponent(SeatMesh);
	SeatMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SeatMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	SeatMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SeatPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SeatPoint"));
	SeatPoint->SetupAttachment(GetRootComponent());
	SeatPoint->SetArrowColor(FLinearColor::Blue);
	SeatPoint->bIsScreenSizeScaled = true;

	ExitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ExitPoint"));
	ExitPoint->SetupAttachment(GetRootComponent());
	ExitPoint->SetArrowColor(FLinearColor::Green);
	ExitPoint->bIsScreenSizeScaled = true;
	ExitPoint->SetRelativeLocation(FVector(0.0f, 75.0f, 0.0f));

	InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
	if (InteractableComponent)
	{
		InteractableComponent->SetDisplayName(FText::FromString(TEXT("Triage Seat")));
		InteractableComponent->SetInteractionEventTag(EMRTags::Abilities::TriageSeat);
	}
}


FGameplayEventData AEMRTriageSeat::GetInteractionEventData_Implementation(AActor* InterActor) const
{
	if (InteractableComponent)
	{
		return InteractableComponent->BuildInteractionEventData(InterActor);
	}

	return FGameplayEventData();
}


FText AEMRTriageSeat::GetInteractableDisplayName_Implementation() const
{
	return InteractableComponent ? InteractableComponent->GetDisplayName() : FText::FromString(GetName());
}


bool AEMRTriageSeat::IsInteractableEnabled_Implementation() const
{
	return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}


FTransform AEMRTriageSeat::GetSeatTransform() const
{
	return SeatPoint ? SeatPoint->GetComponentTransform() : GetActorTransform();
}


USceneComponent* AEMRTriageSeat::GetSeatPointComponent() const
{
	return SeatPoint;
}

FTransform AEMRTriageSeat::GetExitTransform() const
{
	return ExitPoint ? ExitPoint->GetComponentTransform() : GetActorTransform();
}
