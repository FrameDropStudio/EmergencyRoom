


#include "UI/Frontend/EMRGameUserSettings.h"

#include "AudioDevice.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "ProximityVoiceLocalPlayerSubsystem.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{
	struct FEMRScalabilityPresetProfile
	{
		int32 ViewDistanceQuality = 2;
		int32 ShadowQuality = 2;
		int32 GlobalIlluminationQuality = 2;
		int32 ReflectionQuality = 2;
		int32 AntiAliasingQuality = 2;
		int32 TextureQuality = 2;
		int32 VisualEffectQuality = 2;
		int32 PostProcessQuality = 2;
		int32 FoliageQuality = 2;
		int32 ShadingQuality = 2;
		float ResolutionScaleNormalized = 1.0f;
	};

	void SetIntCVar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}

	void SetFloatCVar(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}

	int32 ResolveEffectiveScalabilityLevel(const UEMRGameUserSettings& Settings)
	{
		const int32 OverallLevel = Settings.GetOverallScalabilityLevel();
		if (OverallLevel >= 0 && OverallLevel <= 4)
		{
			return OverallLevel;
		}

		// Benchmark/autodetect can produce mixed group levels. Derive a conservative
		// tier so runtime policies (TSR/DR ranges) still apply predictably.
		int32 InferredLevel = 4;
		InferredLevel = FMath::Min(InferredLevel, Settings.GetViewDistanceQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetShadowQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetGlobalIlluminationQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetReflectionQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetAntiAliasingQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetTextureQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetVisualEffectQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetPostProcessingQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetFoliageQuality());
		InferredLevel = FMath::Min(InferredLevel, Settings.GetShadingQuality());
		return FMath::Clamp(InferredLevel, 0, 4);
	}

	void ApplyScalabilityRuntimePolicy(UEMRGameUserSettings& Settings, int32 ScalabilityLevel)
	{
		if (ScalabilityLevel < 0 || ScalabilityLevel > 4)
		{
			return;
		}

		// Make dynamic resolution follow user settings, then apply project tier policy.
		SetIntCVar(TEXT("r.DynamicRes.OperationMode"), 1);

		if (ScalabilityLevel <= 1)
		{
			// Minimum hardware path: TSR + dynamic resolution safety net.
			Settings.SetDynamicResolutionEnabled(true);
			if (GEngine)
			{
				GEngine->SetDynamicResolutionUserSetting(Settings.IsDynamicResolutionEnabled());
			}
			SetIntCVar(TEXT("r.AntiAliasingMethod"), 4);
			SetFloatCVar(TEXT("r.DynamicRes.MinScreenPercentage"), ScalabilityLevel == 0 ? 50.0f : 70.0f);
			SetFloatCVar(TEXT("r.DynamicRes.MaxScreenPercentage"), 100.0f);
			SetFloatCVar(TEXT("r.DynamicRes.FrameTimeBudget"), 16.67f);
			return;
		}

		// Recommended / high-end defaults: native rendering and no dynamic resolution.
		Settings.SetDynamicResolutionEnabled(false);
		if (GEngine)
		{
			GEngine->SetDynamicResolutionUserSetting(Settings.IsDynamicResolutionEnabled());
		}
		SetIntCVar(TEXT("r.AntiAliasingMethod"), 2);
		SetFloatCVar(TEXT("r.DynamicRes.MinScreenPercentage"), 85.0f);
		SetFloatCVar(TEXT("r.DynamicRes.MaxScreenPercentage"), 100.0f);
		SetFloatCVar(TEXT("r.DynamicRes.FrameTimeBudget"), ScalabilityLevel >= 3 ? 8.33f : 11.11f);
	}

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

	FEMRScalabilityPresetProfile GetCustomPresetProfile(int32 PresetLevel)
	{
		// Presets 0/1 intentionally map to custom low/medium tiers.
		// Lumen stays enabled at all levels through project DefaultScalability.ini overrides.
		switch (PresetLevel)
		{
		case 0:
			return FEMRScalabilityPresetProfile
			{
				0, // ViewDistanceQuality
				0, // ShadowQuality
				0, // GlobalIlluminationQuality
				0, // ReflectionQuality
				1, // AntiAliasingQuality
				0, // TextureQuality
				0, // VisualEffectQuality
				1, // PostProcessQuality
				0, // FoliageQuality
				0, // ShadingQuality
				1.0f // ResolutionScaleNormalized
			};
		case 1:
			return FEMRScalabilityPresetProfile
			{
				1, // ViewDistanceQuality
				1, // ShadowQuality
				1, // GlobalIlluminationQuality
				1, // ReflectionQuality
				1, // AntiAliasingQuality
				1, // TextureQuality
				1, // VisualEffectQuality
				1, // PostProcessQuality
				1, // FoliageQuality
				1, // ShadingQuality
				1.0f // ResolutionScaleNormalized
			};
		default:
			return FEMRScalabilityPresetProfile{};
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
	,bMicMonitorEnabled(false)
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
	CurrentGameDifficulty = TEXT("Standard");
	CurrentLanguage = FInternationalization::Get().GetCurrentCulture()->GetName();
	bShowFPSCounter = false;
	ColorBlindMode = TEXT("Off");
	MicrophoneMode = TEXT("PushToTalk");
	PreferredMicrophoneInputDevice = TEXT("");
	StartupShaderOptimizationKey = TEXT("");
	bStartupShaderOptimizationCompleted = false;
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
}

void UEMRGameUserSettings::ApplyImmediateSettingByDataID(const FName& DataID)
{
	if (DataID.IsNone())
	{
		return;
	}

	const auto IsID = [&DataID](const TCHAR* IDText)
	{
		return DataID == FName(IDText);
	};

	if (IsID(TEXT("Language")) || IsID(TEXT("DisplayGamma")))
	{
		// Applied directly by their setters.
		return;
	}

	if (IsID(TEXT("ShowFPSCounter")))
	{
		ApplyShowFPSCounter();
		return;
	}

	if (IsID(TEXT("ColorBlindMode")))
	{
		ApplyColorBlindMode();
		return;
	}

	if (IsID(TEXT("WindowMode")) || IsID(TEXT("ScreenResolution")))
	{
		ApplyResolutionSettings(true);
		return;
	}

	if (IsID(TEXT("VerticalSync")))
	{
		if (IConsoleVariable* VSyncVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
		{
			VSyncVar->Set(IsVSyncEnabled() ? 1 : 0, ECVF_SetByGameSetting);
		}
		return;
	}

	if (IsID(TEXT("FrameRateLimit")))
	{
		SetFrameRateLimitCVar(GetEffectiveFrameRateLimit());
		return;
	}

	if (IsID(TEXT("FieldOfView")))
	{
		ApplyFieldOfView();
		return;
	}

	if (IsID(TEXT("MotionBlur")))
	{
		ApplyMotionBlur();
		return;
	}

	if (IsID(TEXT("OverallQuality")) ||
		IsID(TEXT("ResolutionScale")) ||
		IsID(TEXT("GlobalIlluminationQuality")) ||
		IsID(TEXT("ShadowQuality")) ||
		IsID(TEXT("AntiAliasingQuality")) ||
		IsID(TEXT("ViewDistanceQuality")) ||
		IsID(TEXT("TextureQuality")) ||
		IsID(TEXT("VisualEffectQuality")) ||
		IsID(TEXT("ReflectionQuality")) ||
		IsID(TEXT("PostProcessingQuality")))
	{
		if (GEngine && GEngine->IsInitialized())
		{
			Scalability::SetQualityLevels(ScalabilityQuality);
			IConsoleManager::Get().CallAllConsoleVariableSinks();
		}

		if (IsID(TEXT("OverallQuality")))
		{
			ApplyScalabilityRuntimePolicy(*this, ResolveEffectiveScalabilityLevel(*this));
		}
		return;
	}

	if (IsID(TEXT("OverallVolume")) ||
		IsID(TEXT("MusicVolume")) ||
		IsID(TEXT("SFXVolume")) ||
		IsID(TEXT("ProximityChatVolume")) ||
		IsID(TEXT("MicrophoneVolume")) ||
		IsID(TEXT("MicrophoneMode")) ||
		IsID(TEXT("MicrophoneInputDevice")) ||
		IsID(TEXT("MicMonitorPreview")) ||
		IsID(TEXT("AllowBackgroundAudio")))
	{
		ApplyAudioSettings();
		return;
	}

	if (IsID(TEXT("MouseSensitivity")) ||
		IsID(TEXT("MouseInvertX")) ||
		IsID(TEXT("MouseInvertY")) ||
		IsID(TEXT("GamepadSensitivity")) ||
		IsID(TEXT("GamepadInvertX")) ||
		IsID(TEXT("GamepadInvertY")))
	{
		ApplyControlSettings();
	}
}

void UEMRGameUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();

	ApplyScalabilityRuntimePolicy(*this, ResolveEffectiveScalabilityLevel(*this));

	ApplyGameplaySettings();
	ApplyAudioSettings();
	ApplyVideoSettings();
	ApplyControlSettings();
}


void UEMRGameUserSettings::SetOverallVolume(float InVolume)
{
	OverallVolume = FMath::Clamp(InVolume, 0.0f, 2.0f);
	
	// The actual logic for controlling the volume goes here
}


void UEMRGameUserSettings::SetMusicVolume(float InVolume)
{
	MusicVolume = FMath::Clamp(InVolume, 0.0f, 2.0f);
}


void UEMRGameUserSettings::SetSFXVolume(float InVolume)
{
	SFXVolume = FMath::Clamp(InVolume, 0.0f, 2.0f);
}


void UEMRGameUserSettings::SetProximityChatVolume(float InVolume)
{
	ProximityChatVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);
}


void UEMRGameUserSettings::SetMicrophoneVolume(float InVolume)
{
	MicrophoneVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);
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
	if (InNewLanguage.IsEmpty())
	{
		return;
	}

	const bool bSucceeded = FInternationalization::Get().SetCurrentCulture(InNewLanguage);
	if (bSucceeded)
	{
		CurrentLanguage = InNewLanguage;
	}
	else
	{
		CurrentLanguage = FInternationalization::Get().GetCurrentCulture()->GetName();
	}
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
	
	return 2.2f;
}


void UEMRGameUserSettings::SetCurrentDisplayGamma(float InNewDisplayGamma)
{
	if (GEngine)
	{
		GEngine->DisplayGamma = FMath::Clamp(InNewDisplayGamma, 0.5f, 5.0f);
	}
}


void UEMRGameUserSettings::SetFieldOfView(float InFieldOfView)
{
	FieldOfView = FMath::Clamp(InFieldOfView, 60.0f, 120.0f);
}

void UEMRGameUserSettings::SetOverallScalabilityLevel(int32 Value)
{
	const int32 ClampedValue = FMath::Clamp(Value, 0, 4);

	if (ClampedValue >= 2)
	{
		Super::SetOverallScalabilityLevel(ClampedValue);
		SetResolutionScaleNormalized(1.0f);
		ApplyScalabilityRuntimePolicy(*this, ClampedValue);
		return;
	}

	ApplyCustomScalabilityPreset(ClampedValue);
	ApplyScalabilityRuntimePolicy(*this, ClampedValue);
}

int32 UEMRGameUserSettings::GetOverallScalabilityLevel() const
{
	if (IsCustomScalabilityPreset(0))
	{
		return 0;
	}

	if (IsCustomScalabilityPreset(1))
	{
		return 1;
	}

	for (int32 QualityLevel = 4; QualityLevel >= 0; --QualityLevel)
	{
		if (AreCoreScalabilityQualitiesUniform(QualityLevel))
		{
			return QualityLevel;
		}
	}

	return -1;
}

void UEMRGameUserSettings::ApplyCustomScalabilityPreset(int32 PresetLevel)
{
	const FEMRScalabilityPresetProfile Profile = GetCustomPresetProfile(PresetLevel);

	SetViewDistanceQuality(Profile.ViewDistanceQuality);
	SetShadowQuality(Profile.ShadowQuality);
	SetGlobalIlluminationQuality(Profile.GlobalIlluminationQuality);
	SetReflectionQuality(Profile.ReflectionQuality);
	SetAntiAliasingQuality(Profile.AntiAliasingQuality);
	SetTextureQuality(Profile.TextureQuality);
	SetVisualEffectQuality(Profile.VisualEffectQuality);
	SetPostProcessingQuality(Profile.PostProcessQuality);
	SetFoliageQuality(Profile.FoliageQuality);
	SetShadingQuality(Profile.ShadingQuality);
	SetResolutionScaleNormalized(Profile.ResolutionScaleNormalized);
}

bool UEMRGameUserSettings::IsCustomScalabilityPreset(int32 PresetLevel) const
{
	if (PresetLevel < 0 || PresetLevel > 1)
	{
		return false;
	}

	const FEMRScalabilityPresetProfile Profile = GetCustomPresetProfile(PresetLevel);

	return
		GetViewDistanceQuality() == Profile.ViewDistanceQuality &&
		GetShadowQuality() == Profile.ShadowQuality &&
		GetGlobalIlluminationQuality() == Profile.GlobalIlluminationQuality &&
		GetReflectionQuality() == Profile.ReflectionQuality &&
		GetAntiAliasingQuality() == Profile.AntiAliasingQuality &&
		GetTextureQuality() == Profile.TextureQuality &&
		GetVisualEffectQuality() == Profile.VisualEffectQuality &&
		GetPostProcessingQuality() == Profile.PostProcessQuality &&
		GetFoliageQuality() == Profile.FoliageQuality &&
		GetShadingQuality() == Profile.ShadingQuality;
}

bool UEMRGameUserSettings::AreCoreScalabilityQualitiesUniform(int32 QualityLevel) const
{
	return
		GetViewDistanceQuality() == QualityLevel &&
		GetShadowQuality() == QualityLevel &&
		GetGlobalIlluminationQuality() == QualityLevel &&
		GetReflectionQuality() == QualityLevel &&
		GetAntiAliasingQuality() == QualityLevel &&
		GetTextureQuality() == QualityLevel &&
		GetVisualEffectQuality() == QualityLevel &&
		GetPostProcessingQuality() == QualityLevel &&
		GetFoliageQuality() == QualityLevel &&
		GetShadingQuality() == QualityLevel;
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
	ProximityChatVolume = FMath::Clamp(ProximityChatVolume, 0.0f, 1.0f);
	MicrophoneVolume = FMath::Clamp(MicrophoneVolume, 0.0f, 1.0f);

	if (IConsoleVariable* MuteWhenUnfocusedVar = IConsoleManager::Get().FindConsoleVariable(TEXT("au.MuteAudioWhenNotInFocus")))
	{
		MuteWhenUnfocusedVar->Set(bAllowBackgroundAudio ? 0 : 1, ECVF_SetByGameSetting);
	}

	if (IConsoleVariable* HDRAudioVar = IConsoleManager::Get().FindConsoleVariable(TEXT("au.EnableHDR")))
	{
		HDRAudioVar->Set(bUseHDRAudio ? 1 : 0, ECVF_SetByGameSetting);
	}

	if (IConsoleVariable* MicInputGainVar = IConsoleManager::Get().FindConsoleVariable(TEXT("voice.MicInputGain")))
	{
		MicInputGainVar->Set(MicrophoneVolume, ECVF_SetByGameSetting);
	}

	ForEachGameWorld([this](UWorld* World)
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PlayerController = It->Get();
			if (!PlayerController || !PlayerController->IsLocalController())
			{
				continue;
			}

			ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
			if (!LocalPlayer)
			{
				continue;
			}

			if (UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = LocalPlayer->GetSubsystem<UProximityVoiceLocalPlayerSubsystem>())
			{
				VoiceSubsystem->ApplyVoiceSettings(MicrophoneMode, MicrophoneVolume, ProximityChatVolume, bMicMonitorEnabled, PreferredMicrophoneInputDevice);
			}
		}
	});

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
	if (bHasAppliedShowFPSCounterState && bAppliedShowFPSCounter == bShowFPSCounter)
	{
		return;
	}

	// This command is a toggle. We only execute it when the desired state changes.
	if (!bHasAppliedShowFPSCounterState && !bShowFPSCounter)
	{
		bAppliedShowFPSCounter = bShowFPSCounter;
		bHasAppliedShowFPSCounterState = true;
		return;
	}

	ForEachGameWorld([this](UWorld* World)
	{
		if (!GEngine)
		{
			return;
		}

		GEngine->Exec(World, TEXT("stat fps"));
	});

	bAppliedShowFPSCounter = bShowFPSCounter;
	bHasAppliedShowFPSCounterState = true;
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
		SettingsSoundMix = NewObject<USoundMix>(this, TEXT("EMR_SettingsSoundMix"));
		SettingsSoundMix->bApplyEQ = false;
	}

	const bool bAnyOverrideApplied =
		ApplySoundClassVolume(MasterSoundClass, OverallVolume) |
		ApplySoundClassVolume(MusicSoundClass, MusicVolume) |
		ApplySoundClassVolume(SFXSoundClass, SFXVolume) |
		ApplySoundClassVolume(ProximityChatSoundClass, ProximityChatVolume) |
		ApplySoundClassVolume(MicrophoneSoundClass, MicrophoneVolume);

	if (bAnyOverrideApplied)
	{
		ForEachGameWorld([this](UWorld* World)
		{
			UGameplayStatics::PushSoundMixModifier(World, SettingsSoundMix);
		});
	}
}

bool UEMRGameUserSettings::ApplySoundClassVolume(const TSoftObjectPtr<USoundClass>& SoundClass, float InVolume)
{
	if (!SettingsSoundMix)
	{
		return false;
	}

	USoundClass* LoadedSoundClass = SoundClass.LoadSynchronous();
	if (!LoadedSoundClass)
	{
		return false;
	}

	ForEachGameWorld([this, LoadedSoundClass, InVolume](UWorld* World)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, SettingsSoundMix, LoadedSoundClass, InVolume, 1.0f, 0.0f, true);
	});

	return true;
}

bool UEMRGameUserSettings::IsStartupShaderOptimizationCompleteForKey(const FString& RuntimeKey) const
{
	return bStartupShaderOptimizationCompleted && !RuntimeKey.IsEmpty() && StartupShaderOptimizationKey == RuntimeKey;
}

void UEMRGameUserSettings::MarkStartupShaderOptimizationComplete(const FString& RuntimeKey)
{
	if (RuntimeKey.IsEmpty())
	{
		return;
	}

	StartupShaderOptimizationKey = RuntimeKey;
	bStartupShaderOptimizationCompleted = true;
	SaveSettings();
}
