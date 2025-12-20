

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "EMRGameUserSettings.generated.h"

/**
 * 
 */
UCLASS()
class LOD_API UEMRGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()
	
public:
	static UEMRGameUserSettings* Get();
	
	//***** Gameplay Collection Tab *****//
	UFUNCTION()
	FString GetCurrentGameDifficulty() const { return CurrentGameDifficulty; }
	
	UFUNCTION()
	void SetCurrentGameDifficulty(const FString& InNewDifficulty) { CurrentGameDifficulty = InNewDifficulty; }
	//***** Gameplay Collection Tab *****//
	
private:
	UPROPERTY(Config)
	FString CurrentGameDifficulty;
};
