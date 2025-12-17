

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "EMRActivatableWidgetBase.generated.h"

class AEMRFrontendPlayerController;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRActivatableWidgetBase : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	UFUNCTION(BlueprintPure)
	AEMRFrontendPlayerController* GetOwningFrontendPlayerController();
	
private:
	TWeakObjectPtr<AEMRFrontendPlayerController> CachedOwningFrontendPC;
};
