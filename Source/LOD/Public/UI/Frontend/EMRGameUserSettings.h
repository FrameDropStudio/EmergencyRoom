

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
	bool GetAllowBackgroundAudio() const { return bAllowBackgroundAudio; }
	
	UFUNCTION()
	void SetAllowBackgroundAudio(bool ShouldAllowBackgroundAudio);
	
	UFUNCTION()
	bool GetUseHDRAudio() const { return bUseHDRAudio; }
	
	UFUNCTION()
	void SetUseHDRAudio(bool ShouldUseHDRAudio);
	//***** Audio Collection Tab *****//
	
	
	//***** Video Collection Tab *****//
	UFUNCTION()
	float GetCurrentDisplayGamma();
	
	UFUNCTION()
	void SetCurrentDisplayGamma(float InNewDisplayGamma);
	//***** Video Collection Tab *****//
	
	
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
	
	UPROPERTY(Config)
	bool bUseHDRAudio;
	//***** Audio Collection Tab *****//
	
};
