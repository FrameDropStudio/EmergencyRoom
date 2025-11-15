
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRGameMode.generated.h"


class AEMRDestroyer;

UCLASS()
class AEMRGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;

private:

};

