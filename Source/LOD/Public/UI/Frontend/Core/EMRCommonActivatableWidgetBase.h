

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "EMRCommonActivatableWidgetBase.generated.h"

class AEMRFrontendPlayerController;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonActivatableWidgetBase : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	UFUNCTION(BlueprintPure)
	AEMRFrontendPlayerController* GetOwningFrontendPlayerController();
	
private:
	TWeakObjectPtr<AEMRFrontendPlayerController> CachedOwningFrontendPC;
};
