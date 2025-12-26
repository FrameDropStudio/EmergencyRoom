// 

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "EMRTriagePatientCardListEntry.generated.h"

class UEMRTriagePatientCard;
class UEMRTriagePatientCardCommonButton;
class UAnalogSlider;
class UCommonTextBlock;
class UCommonLazyImage;
class UBorder;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriagePatientCardListEntry : public UCommonUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRTriagePatientCard> Widget_TriagePatientCard;
	
};
