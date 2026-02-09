#include "Interaction/Reference/EMRPathologyReferencePaperActor.h"

#include "Components/SceneComponent.h"
#include "Components/WidgetComponent.h"

AEMRPathologyReferencePaperActor::AEMRPathologyReferencePaperActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    PaperWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("PaperWidget"));
    PaperWidgetComponent->SetupAttachment(Root);
    PaperWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
    PaperWidgetComponent->SetDrawAtDesiredSize(true);
    PaperWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PaperWidgetComponent->SetGenerateOverlapEvents(false);
    PaperWidgetComponent->SetWindowFocusable(false);
}

void AEMRPathologyReferencePaperActor::BeginPlay()
{
    Super::BeginPlay();

    if (!PaperWidgetComponent)
    {
        return;
    }

    if (PaperWidgetClass && PaperWidgetComponent->GetWidgetClass() != PaperWidgetClass)
    {
        PaperWidgetComponent->SetWidgetClass(PaperWidgetClass);
    }

    if (!PaperWidgetComponent->GetUserWidgetObject())
    {
        PaperWidgetComponent->InitWidget();
    }

    if (UEMRPathologyReferencePaperWidget* PaperWidget = Cast<UEMRPathologyReferencePaperWidget>(PaperWidgetComponent->GetUserWidgetObject()))
    {
        PaperWidget->InitializePaper(PaperType);
    }
}
