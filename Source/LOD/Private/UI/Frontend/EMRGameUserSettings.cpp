


#include "UI/Frontend/EMRGameUserSettings.h"


UEMRGameUserSettings::UEMRGameUserSettings()
	: OverallVolume(1.f)
	,MusicVolume(1.f)
	,SFXVolume(1.f)
	,bAllowBackgroundAudio(false)
	,bUseHDRAudio(false)
{
	
}


UEMRGameUserSettings* UEMRGameUserSettings::Get()
{
	if (GEngine)
	{
		return CastChecked<UEMRGameUserSettings>(GEngine->GetGameUserSettings());
	}
	
	return nullptr;
}


void UEMRGameUserSettings::SetOverallVolume(float InVolume)
{
	OverallVolume = InVolume;
	
	// The actual logic for controlling the volume goes here
}


void UEMRGameUserSettings::SetMusicVolume(float InVolume)
{
	MusicVolume = InVolume;
}


void UEMRGameUserSettings::SetSFXVolume(float InVolume)
{
	SFXVolume = InVolume;
}


void UEMRGameUserSettings::SetAllowBackgroundAudio(bool ShouldAllowBackgroundAudio)
{
	bAllowBackgroundAudio = ShouldAllowBackgroundAudio;
}


void UEMRGameUserSettings::SetUseHDRAudio(bool ShouldUseHDRAudio)
{
	bUseHDRAudio = ShouldUseHDRAudio;
}


float UEMRGameUserSettings::GetCurrentDisplayGamma()
{
	if (GEngine)
	{
		return GEngine->GetDisplayGamma();
	}
	
	return 0.5f;
}


void UEMRGameUserSettings::SetCurrentDisplayGamma(float InNewDisplayGamma)
{
	if (GEngine)
	{
		GEngine->DisplayGamma = InNewDisplayGamma;
	}
}
