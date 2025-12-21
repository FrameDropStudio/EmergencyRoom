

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
	UEMRGameUserSettings();
	
	static UEMRGameUserSettings* Get();
	
	//***** Gameplay Collection Tab *****//
	UFUNCTION()
	FString GetCurrentGameDifficulty() const { return CurrentGameDifficulty; }
	
	UFUNCTION()
	void SetCurrentGameDifficulty(const FString& InNewDifficulty) { CurrentGameDifficulty = InNewDifficulty; }
	//***** Gameplay Collection Tab *****//
	
	
	//***** Audio Collection Tab *****//
	UFUNCTION()
	float GetOverallVolume() const { return OverallVolume; }
	
	UFUNCTION()
	void SetOverallVolume(float InVolume);
	
	UFUNCTION()
	float GetMusicVolume() const { return MusicVolume; }
	
	UFUNCTION()
	void SetMusicVolume(float InVolume);
	
		
	UFUNCTION()
	float GetSFXVolume() const { return SFXVolume; }
	
	UFUNCTION()
	void SetSFXVolume(float InVolume);
	
	UFUNCTION()
	float GetAllowBackgroundAudio() const { return bAllowBackgroundAudio; }
	
	UFUNCTION()
	void SetAllowBackgroundAudio(bool ShouldAllowBackgroundAudio);
	//***** Audio Collection Tab *****//
	
	
private:
	//***** Gameplay Collection Tab *****//
	UPROPERTY(Config)
	FString CurrentGameDifficulty;
	//***** Gameplay Collection Tab *****//
	
	//***** Audio Collection Tab *****//
	UPROPERTY(Config)
	float OverallVolume;
	
	UPROPERTY(Config)
	float MusicVolume;
	
	UPROPERTY(Config)
	float SFXVolume;
	
	UPROPERTY(Config)
	bool bAllowBackgroundAudio;
	//***** Audio Collection Tab *****//
	
};
