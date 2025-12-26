
#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "EMRCommonTriageMainWidget.generated.h"

class UCommonTileView;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonTriageMainWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
	
private:
	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTileView> CommonTileView_PatientCards;
	
	
	//***** Bound Widgets *****//
};
