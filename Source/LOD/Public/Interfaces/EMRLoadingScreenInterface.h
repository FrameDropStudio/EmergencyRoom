// 

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EMRLoadingScreenInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(BlueprintType)
class UEMRLoadingScreenInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class LOD_API IEMRLoadingScreenInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintNativeEvent)
	void OnLoadingScreenActivated();
	
	UFUNCTION(BlueprintNativeEvent)
	void OnLoadingScreenDeactivated();
};
