


#include "UI/Frontend/EMRGameUserSettings.h"

#include "AudioDevice.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{
	EColorVisionDeficiency ToColorVisionDeficiency(const FString& Mode)
	{
		if (Mode.Equals(TEXT("Deuteranopia"), ESearchCase::IgnoreCase))
		{
			return EColorVisionDeficiency::Deuteranope;
		}

		if (Mode.Equals(TEXT("Protanopia"), ESearchCase::IgnoreCase))
		{
			return EColorVisionDeficiency::Protanope;
		}

		if (Mode.Equals(TEXT("Tritanopia"), ESearchCase::IgnoreCase))
		{
			return EColorVisionDeficiency::Tritanope;
		}

		return EColorVisionDeficiency::NormalVision;
	}

	template <typename FuncType>
	void ForEachGameWorld(FuncType&& Func)
	{
		if (!GEngine)
		{
			return;
		}

		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.World();
			if (!World || !World->IsGameWorld())
			{
				continue;
			}

			Func(World);
		}
	}

	TAutoConsoleVariable<FString> CVarEMRGameDifficulty(
		TEXT("emr.GameDifficulty"),
		TEXT("Standard"),
		TEXT("Preferred gameplay difficulty from the options menu."),
		ECVF_Default);

	TAutoConsoleVariable<FString> CVarEMRMicrophoneMode(
		TEXT("emr.MicrophoneMode"),
		TEXT("PushToTalk"),
		TEXT("Preferred microphone mode from the options menu."),
		ECVF_Default);
}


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
	,MouseSensitivity(1.f)
	,bMouseInvertX(false)
	,bMouseInvertY(false)
	,GamepadSensitivity(1.f)
	,bGamepadInvertX(false)
	,bGamepadInvertY(false)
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

void UEMRGameUserSettings::ApplySettings(bool bCheckForCommandLineOverrides)
{
	Super::ApplySettings(bCheckForCommandLineOverrides);

	ApplyGameplaySettings();
	ApplyAudioSettings();
	ApplyVideoSettings();
	ApplyControlSettings();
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

void UEMRGameUserSettings::ApplyGameplaySettings()
{
	CVarEMRGameDifficulty->Set(*CurrentGameDifficulty, ECVF_SetByGameSetting);
	CVarEMRMicrophoneMode->Set(*MicrophoneMode, ECVF_SetByGameSetting);

	ApplyShowFPSCounter();
	ApplyColorBlindMode();
}

void UEMRGameUserSettings::ApplyVideoSettings()
{
	ApplyFieldOfView();
	ApplyMotionBlur();
}

void UEMRGameUserSettings::ApplyAudioSettings()
{
	if (IConsoleVariable* MuteWhenUnfocusedVar = IConsoleManager::Get().FindConsoleVariable(TEXT("au.MuteAudioWhenNotInFocus")))
	{
		MuteWhenUnfocusedVar->Set(bAllowBackgroundAudio ? 0 : 1, ECVF_SetByGameSetting);
	}

	if (IConsoleVariable* HDRAudioVar = IConsoleManager::Get().FindConsoleVariable(TEXT("au.EnableHDR")))
	{
		HDRAudioVar->Set(bUseHDRAudio ? 1 : 0, ECVF_SetByGameSetting);
	}

	if (MasterSoundClass.IsNull() && GEngine)
	{
		if (FAudioDeviceHandle AudioDevice = GEngine->GetMainAudioDevice())
		{
			AudioDevice->SetTransientPrimaryVolume(OverallVolume);
		}
	}

	ApplySoundMix();
}

void UEMRGameUserSettings::ApplyControlSettings()
{
	// Control settings are consumed by input handlers (e.g., player look input).
}

void UEMRGameUserSettings::ApplyShowFPSCounter()
{
	ForEachGameWorld([this](UWorld* World)
	{
		if (!GEngine)
		{
			return;
		}

		if (bShowFPSCounter)
		{
			GEngine->Exec(World, TEXT("stat fps"));
		}
		else
		{
			GEngine->Exec(World, TEXT("stat none"));
		}
	});
}

void UEMRGameUserSettings::ApplyColorBlindMode()
{
	const EColorVisionDeficiency Deficiency = ToColorVisionDeficiency(ColorBlindMode);
	const bool bCorrectDeficiency = Deficiency != EColorVisionDeficiency::NormalVision;
	constexpr int32 Severity = 5;

	UWidgetBlueprintLibrary::SetColorVisionDeficiencyType(Deficiency, Severity, bCorrectDeficiency, false);
}

void UEMRGameUserSettings::ApplyFieldOfView()
{
	ForEachGameWorld([this](UWorld* World)
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PlayerController = It->Get())
			{
				if (PlayerController->PlayerCameraManager)
				{
					PlayerController->PlayerCameraManager->SetFOV(FieldOfView);
				}
			}
		}
	});
}

void UEMRGameUserSettings::ApplyMotionBlur()
{
	if (IConsoleVariable* MotionBlurVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.MotionBlur")))
	{
		MotionBlurVar->Set(bMotionBlurEnabled ? 1 : 0, ECVF_SetByGameSetting);
	}
}

void UEMRGameUserSettings::ApplySoundMix()
{
	if (!SettingsSoundMix)
	{
		SettingsSoundMix = NewObject<USoundMix>(GetTransientPackage(), TEXT("EMR_SettingsSoundMix"));
		SettingsSoundMix->bApplyEQ = false;
		SettingsSoundMix->AddToRoot();
	}

	ApplySoundClassVolume(MasterSoundClass, OverallVolume);
	ApplySoundClassVolume(MusicSoundClass, MusicVolume);
	ApplySoundClassVolume(SFXSoundClass, SFXVolume);
	ApplySoundClassVolume(ProximityChatSoundClass, ProximityChatVolume);
	ApplySoundClassVolume(MicrophoneSoundClass, MicrophoneVolume);
}

void UEMRGameUserSettings::ApplySoundClassVolume(const TSoftObjectPtr<USoundClass>& SoundClass, float InVolume)
{
	if (!SettingsSoundMix)
	{
		return;
	}

	USoundClass* LoadedSoundClass = SoundClass.LoadSynchronous();
	if (!LoadedSoundClass)
	{
		return;
	}

	ForEachGameWorld([this, LoadedSoundClass, InVolume](UWorld* World)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, SettingsSoundMix, LoadedSoundClass, InVolume, 1.0f, 0.0f, true);
		UGameplayStatics::PushSoundMixModifier(World, SettingsSoundMix);
	});
}
