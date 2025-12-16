// 

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EMRFrontendPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class LOD_API AEMRFrontendPlayerController : public APlayerController
{
	GENERATED_BODY()


	
protected:
	virtual void OnPossess(APawn* InPawn) override;
};
