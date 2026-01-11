#include "Interaction/EMRReceptionMachine.h"

#include "Components/WidgetComponent.h"

AEMRReceptionMachine::AEMRReceptionMachine()
{
	TriageWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("TriageWidget"));
	TriageWidgetComponent->SetupAttachment(GetRootComponent());
	TriageWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	TriageWidgetComponent->SetDrawAtDesiredSize(true);
	TriageWidgetComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriageWidgetComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriageWidgetComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	TriageDetailPanelWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("TriageDetailPanel"));
	TriageDetailPanelWidgetComponent->SetupAttachment(GetRootComponent());
	TriageDetailPanelWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	TriageDetailPanelWidgetComponent->SetDrawAtDesiredSize(true);
	TriageDetailPanelWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriageDetailPanelWidgetComponent->SetVisibility(false);
	TriageDetailPanelWidgetComponent->SetHiddenInGame(true);
}

void AEMRReceptionMachine::BeginPlay()
{
	Super::BeginPlay();

	if (TriageDetailPanelWidgetComponent)
	{
		TriageDetailPanelWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TriageDetailPanelWidgetComponent->SetVisibility(false);
		TriageDetailPanelWidgetComponent->SetHiddenInGame(true);
	}
}
