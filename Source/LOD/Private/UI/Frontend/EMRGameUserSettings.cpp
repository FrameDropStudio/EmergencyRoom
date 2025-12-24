


#include "UI/Frontend/EMRGameUserSettings.h"

#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"


UEMRGameUserSettings::UEMRGameUserSettings()
	: OverallVolume(1.f)
	,MusicVolume(1.f)
	,SFXVolume(1.f)
	,ProximityChatVolume(1.f)
	,MicrophoneVolume(1.f)
	,bAllowBackgroundAudio(false)
	,bUseHDRAudio(false)
	,FieldOfView(90.f)
	,bMotionBlurEnabled(true)
{
	CurrentLanguage = FInternationalization::Get().GetCurrentCulture()->GetName();
	bShowFPSCounter = false;
	ColorBlindMode = TEXT("Off");
	MicrophoneMode = TEXT("PushToTalk");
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


void UEMRGameUserSettings::SetProximityChatVolume(float InVolume)
{
	ProximityChatVolume = InVolume;
}


void UEMRGameUserSettings::SetMicrophoneVolume(float InVolume)
{
	MicrophoneVolume = InVolume;
}


void UEMRGameUserSettings::SetAllowBackgroundAudio(bool ShouldAllowBackgroundAudio)
{
	bAllowBackgroundAudio = ShouldAllowBackgroundAudio;
}


void UEMRGameUserSettings::SetUseHDRAudio(bool ShouldUseHDRAudio)
{
	bUseHDRAudio = ShouldUseHDRAudio;
}


void UEMRGameUserSettings::SetCurrentLanguage(const FString& InNewLanguage)
{
	CurrentLanguage = InNewLanguage;

	FInternationalization::Get().SetCurrentCulture(CurrentLanguage);
}


void UEMRGameUserSettings::SetShowFPSCounter(bool bInShowFPSCounter)
{
	bShowFPSCounter = bInShowFPSCounter;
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


void UEMRGameUserSettings::SetFieldOfView(float InFieldOfView)
{
	FieldOfView = InFieldOfView;
}
