#include "UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/EMRUltrasoundMachine.h"

void UEMRUltrasoundSliderWidget::InitializeForMachine(AEMRUltrasoundMachine* InMachine)
{
    OwningMachine = InMachine;
}

void UEMRUltrasoundSliderWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Button_Slider1)
    {
        Button_Slider1->OnClicked.RemoveAll(this);
        Button_Slider1->OnClicked.AddDynamic(this, &ThisClass::HandleSlider1Clicked);
    }

    if (Button_Slider2)
    {
        Button_Slider2->OnClicked.RemoveAll(this);
        Button_Slider2->OnClicked.AddDynamic(this, &ThisClass::HandleSlider2Clicked);
    }

    if (Button_Slider3)
    {
        Button_Slider3->OnClicked.RemoveAll(this);
        Button_Slider3->OnClicked.AddDynamic(this, &ThisClass::HandleSlider3Clicked);
    }
}

void UEMRUltrasoundSliderWidget::HandleSlider1Clicked()
{
    HandleSliderClicked(0);
}

void UEMRUltrasoundSliderWidget::HandleSlider2Clicked()
{
    HandleSliderClicked(1);
}

void UEMRUltrasoundSliderWidget::HandleSlider3Clicked()
{
    HandleSliderClicked(2);
}

void UEMRUltrasoundSliderWidget::HandleSliderClicked(int32 SliderIndex)
{
    if (!OwningMachine.IsValid())
    {
        return;
    }

    APlayerController* PlayerController = GetOwningPlayer();
    if (!PlayerController)
    {
        UWorld* World = GetWorld();
        PlayerController = World ? World->GetFirstPlayerController() : nullptr;
    }

    if (!PlayerController || !PlayerController->IsLocalController())
    {
        return;
    }

    AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(PlayerController->GetPawn());
    if (!PlayerCharacter)
    {
        return;
    }

    PlayerCharacter->Server_SetUltrasoundActiveSlider(OwningMachine.Get(), SliderIndex);
}
