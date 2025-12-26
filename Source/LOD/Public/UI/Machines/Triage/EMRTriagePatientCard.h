// 

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "EMRTriagePatientCard.generated.h"

class UAnalogSlider;
class UCommonTextBlock;
class UCommonLazyImage;
class UBorder;
class UEMRTriagePatientCardCommonButton;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriagePatientCard : public UCommonUserWidget
{
	GENERATED_BODY()
	
	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRTriagePatientCardCommonButton> CommonButton_EntryButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Border_CardColor;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonLazyImage> CommonLazyImage_Portrait;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_Name;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_Age;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_BloodGroup;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_Symptoms;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_Pathologies;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAnalogSlider> AnalogSlider_PatienceLevel;
	//***** Bound Widgets *****//
};
