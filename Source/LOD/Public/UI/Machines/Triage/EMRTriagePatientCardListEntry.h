// 

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserListEntry.h"
#include "EMRTriagePatientCardListEntry.generated.h"

class UAnalogSlider;
class UCommonTextBlock;
class UCommonLazyImage;
class UBorder;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriagePatientCardListEntry : public UCommonUserWidget, public IUserListEntry
{
	GENERATED_BODY()
	
private:
	//***** Bound Widgets *****//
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
