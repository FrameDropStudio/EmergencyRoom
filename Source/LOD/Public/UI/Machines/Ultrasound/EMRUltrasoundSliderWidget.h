#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRUltrasoundSliderWidget.generated.h"

class UButton;
class AEMRUltrasoundMachine;

UCLASS()
class LOD_API UEMRUltrasoundSliderWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void InitializeForMachine(AEMRUltrasoundMachine* InMachine);

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void HandleSlider1Clicked();

    UFUNCTION()
    void HandleSlider2Clicked();

    UFUNCTION()
    void HandleSlider3Clicked();

private:
    void HandleSliderClicked(int32 SliderIndex);

    TWeakObjectPtr<AEMRUltrasoundMachine> OwningMachine;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Button_Slider1 = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Button_Slider2 = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Button_Slider3 = nullptr;
};
