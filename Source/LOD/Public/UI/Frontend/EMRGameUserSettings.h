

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

	UFUNCTION()
	FString GetCurrentLanguage() const { return CurrentLanguage; }

	UFUNCTION()
	void SetCurrentLanguage(const FString& InNewLanguage);

	UFUNCTION()
	bool GetShowFPSCounter() const { return bShowFPSCounter; }

	UFUNCTION()
	void SetShowFPSCounter(bool bInShowFPSCounter);

	UFUNCTION()
	FString GetColorBlindMode() const { return ColorBlindMode; }

	UFUNCTION()
	void SetColorBlindMode(const FString& InNewColorBlindMode) { ColorBlindMode = InNewColorBlindMode; }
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
	float GetProximityChatVolume() const { return ProximityChatVolume; }

	UFUNCTION()
	void SetProximityChatVolume(float InVolume);

	UFUNCTION()
	float GetMicrophoneVolume() const { return MicrophoneVolume; }

	UFUNCTION()
	void SetMicrophoneVolume(float InVolume);

	UFUNCTION()
	FString GetMicrophoneMode() const { return MicrophoneMode; }

	UFUNCTION()
	void SetMicrophoneMode(const FString& InNewMicrophoneMode) { MicrophoneMode = InNewMicrophoneMode; }
	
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

	UFUNCTION()
	float GetFieldOfView() const { return FieldOfView; }

	UFUNCTION()
	void SetFieldOfView(float InFieldOfView);

	UFUNCTION()
	bool GetMotionBlurEnabled() const { return bMotionBlurEnabled; }

	UFUNCTION()
	void SetMotionBlurEnabled(bool bInMotionBlurEnabled) { bMotionBlurEnabled = bInMotionBlurEnabled; }
	//***** Video Collection Tab *****//
	
	
private:
	//***** Gameplay Collection Tab *****//
	UPROPERTY(Config)
	FString CurrentGameDifficulty;

	UPROPERTY(Config)
	FString CurrentLanguage;

	UPROPERTY(Config)
	bool bShowFPSCounter;

	UPROPERTY(Config)
	FString ColorBlindMode;
	//***** Gameplay Collection Tab *****//
	
	//***** Audio Collection Tab *****//
	UPROPERTY(Config)
	float OverallVolume;
	
	UPROPERTY(Config)
	float MusicVolume;
	
	UPROPERTY(Config)
	float SFXVolume;

	UPROPERTY(Config)
	float ProximityChatVolume;

	UPROPERTY(Config)
	float MicrophoneVolume;

	UPROPERTY(Config)
	FString MicrophoneMode;
	
	UPROPERTY(Config)
	bool bAllowBackgroundAudio;
	
	UPROPERTY(Config)
	bool bUseHDRAudio;
	//***** Audio Collection Tab *****//

	//***** Video Collection Tab *****//
	UPROPERTY(Config)
	float FieldOfView;

	UPROPERTY(Config)
	bool bMotionBlurEnabled;
	//***** Video Collection Tab *****//
	
};
