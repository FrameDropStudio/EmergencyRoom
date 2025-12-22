


#include "UI/Frontend/Data/EMROptionsDataRegistry.h"

#include "LocalizationLibrary.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "UI/Frontend/Data/EMRListDataObjectString.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"
#include "UI/Frontend/Data/EMRListDataObjectScalar.h"
#include "UI/Frontend/Data/EMRListDataObjectStringResolution.h"

#define MAKE_OPTIONS_DATA_CONTROL(SetterOrGetterFuncName) \
	MakeShared<FEMROptionsDataInteractionHelper>(GET_FUNCTION_NAME_STRING_CHECKED(UEMRGameUserSettings, SetterOrGetterFuncName))

void UEMROptionsDataRegistry::InitOptionsDataRegistry(ULocalPlayer* InOwningLocalPlayer)
{
	InitGameplayCollectionTab();
	InitAudioCollectionTab();
	InitVideoCollectionTab();
	InitControlCollectionTab();
}


TArray<UEMRListDataObjectBase*> UEMROptionsDataRegistry::GetListSourceItemsBySelectedTabID(const FName& InSelectedTabID) const
{
	UEMRListDataObjectCollection* const* FoundTabCollectionPointer = RegisteredOptionsTabCollections.FindByPredicate([InSelectedTabID](UEMRListDataObjectCollection* AvailableTabCollection)->bool
	{
		return AvailableTabCollection->GetDataID() == InSelectedTabID;
	});
	
	checkf(FoundTabCollectionPointer, TEXT("No valid tab found under the ID %s"), *InSelectedTabID.ToString());
	
	UEMRListDataObjectCollection* FoundTabCollection = *FoundTabCollectionPointer;
	
	TArray<UEMRListDataObjectBase*> AllChildListItems;
	
	for (UEMRListDataObjectBase* ChildListData : FoundTabCollection->GetAllChildListData())
	{
		if (!ChildListData) continue;
		
		AllChildListItems.Add(ChildListData);
		
		if (ChildListData->HasAnyChildListData())
		{
			FindChildListDataRecursively(ChildListData, AllChildListItems);
		}
	}
	
	return AllChildListItems;
}


void UEMROptionsDataRegistry::InitGameplayCollectionTab()
{
	UEMRListDataObjectCollection* GameplayTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!GameplayTabCollection) return;
	
	GameplayTabCollection->SetDataID(FName("GameplayTabCollection"));
	GameplayTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay"));
	
	/* This is the full code for constructor data interactor helper
	TSharedPtr<FEMROptionsDataInteractionHelper> ConstructedHelper = 
		MakeShared<FEMROptionsDataInteractionHelper>(GET_FUNCTION_NAME_STRING_CHECKED(UEMRGameUserSettings, GetCurrentGameDifficulty));
	*/
	
	// Game Difficulty
	UEMRListDataObjectString* GameDifficulty = NewObject<UEMRListDataObjectString>();
	GameDifficulty->SetDataID(FName("GameDifficulty"));
	GameDifficulty->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty"));
	GameDifficulty->SetDescriptionRichText(FText::FromString(TEXT("Example for description text in details view")));
	
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Easy"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Easy"));
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Medium"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Medium"));
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Hard"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Hard"));
	
	GameDifficulty->SetDefaultValueFromString(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Medium"));
	
	GameDifficulty->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetCurrentGameDifficulty));
	GameDifficulty->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetCurrentGameDifficulty));
	
	GameDifficulty->SetShouldApplySettingsImmediately(true);
	
	GameplayTabCollection->AddChildListData(GameDifficulty);
	
	RegisteredOptionsTabCollections.Add(GameplayTabCollection);
}


void UEMROptionsDataRegistry::InitAudioCollectionTab()
{
	UEMRListDataObjectCollection* AudioTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!AudioTabCollection) return;

	AudioTabCollection->SetDataID(FName("AudioTabCollection"));
	AudioTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio"));
	
	// Volume Category
	{
		UEMRListDataObjectCollection* VolumeCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		VolumeCategoryCollection->SetDataID(FName("VolumeCategoryCollection"));
		VolumeCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume"));
	
		AudioTabCollection->AddChildListData(VolumeCategoryCollection);
		
		// Overall Volume
		{
			UEMRListDataObjectScalar* OverallVolume = NewObject<UEMRListDataObjectScalar>();
			OverallVolume->SetDataID(FName("OverallVolume"));
			OverallVolume->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.OverallVolume.Name"));
			OverallVolume->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.OverallVolume.Description"));
			OverallVolume->SetDisplayValueRange(TRange<float>(0.f, 1.f));
			OverallVolume->SetOutputValueRange(TRange<float>(0.f, 2.f));
			OverallVolume->SetSliderStepSize(0.01f);
			OverallVolume->SetDefaultValueFromString(LexToString(1.f));
			OverallVolume->SetDisplayNumericType(ECommonNumericType::Percentage);
			OverallVolume->SetNumberFormattingOptions(UEMRListDataObjectScalar::NoDecimal());
			
			OverallVolume->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetOverallVolume));
			OverallVolume->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetOverallVolume));
			OverallVolume->SetShouldApplySettingsImmediately(true);
			
			VolumeCategoryCollection->AddChildListData(OverallVolume);
		}
		
		// Music Volume
		{
			UEMRListDataObjectScalar* MusicVolume = NewObject<UEMRListDataObjectScalar>();
			MusicVolume->SetDataID(FName("MusicVolume"));
			MusicVolume->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.MusicVolume.Name"));
			MusicVolume->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.MusicVolume.Description"));
			MusicVolume->SetDisplayValueRange(TRange<float>(0.f, 1.f));
			MusicVolume->SetOutputValueRange(TRange<float>(0.f, 2.f));
			MusicVolume->SetSliderStepSize(0.01f);
			MusicVolume->SetDefaultValueFromString(LexToString(1.f));
			MusicVolume->SetDisplayNumericType(ECommonNumericType::Percentage);
			MusicVolume->SetNumberFormattingOptions(UEMRListDataObjectScalar::NoDecimal());
			
			MusicVolume->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetMusicVolume));
			MusicVolume->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetMusicVolume));
			MusicVolume->SetShouldApplySettingsImmediately(true);
			
			VolumeCategoryCollection->AddChildListData(MusicVolume);
		}
		
		// SFX Volume
		{
			UEMRListDataObjectScalar* SFXVolume = NewObject<UEMRListDataObjectScalar>();
			SFXVolume->SetDataID(FName("SFXVolume"));
			SFXVolume->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.SFXVolume.Name"));
			SFXVolume->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Volume.SFXVolume.Description"));
			SFXVolume->SetDisplayValueRange(TRange<float>(0.f, 1.f));
			SFXVolume->SetOutputValueRange(TRange<float>(0.f, 2.f));
			SFXVolume->SetSliderStepSize(0.01f);
			SFXVolume->SetDefaultValueFromString(LexToString(1.f));
			SFXVolume->SetDisplayNumericType(ECommonNumericType::Percentage);
			SFXVolume->SetNumberFormattingOptions(UEMRListDataObjectScalar::NoDecimal());
			
			SFXVolume->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetSFXVolume));
			SFXVolume->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetSFXVolume));
			SFXVolume->SetShouldApplySettingsImmediately(true);
			
			VolumeCategoryCollection->AddChildListData(SFXVolume);
		}
	}
	
	// Sound Category
	{
		UEMRListDataObjectCollection* SoundCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		if (!SoundCategoryCollection) return;
		
		SoundCategoryCollection->SetDataID(FName("SoundCategoryCollection"));
		SoundCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Sound"));
		
		AudioTabCollection->AddChildListData(SoundCategoryCollection);
		
		// Allow Background Audio
		{
			UEMRListDataObjectStringBool* AllowBackgroundAudio = NewObject<UEMRListDataObjectStringBool>();
			if (!AllowBackgroundAudio) return;
			
			AllowBackgroundAudio->SetDataID(FName("AllowBackgroundAudio"));
			AllowBackgroundAudio->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Sound.AllowBackgroundAudio.Name"));
			AllowBackgroundAudio->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Sound.AllowBackgroundAudio.Description"));
			
			AllowBackgroundAudio->SetFalseAsDefaultValue();
			AllowBackgroundAudio->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetAllowBackgroundAudio));
			AllowBackgroundAudio->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetAllowBackgroundAudio));
			
			AllowBackgroundAudio->SetShouldApplySettingsImmediately(true);
			
			SoundCategoryCollection->AddChildListData(AllowBackgroundAudio);
		}
		
		// Use HDR Audio
		{
			UEMRListDataObjectStringBool* UseHDRAudio = NewObject<UEMRListDataObjectStringBool>();
			if (!UseHDRAudio) return;
			
			UseHDRAudio->SetDataID(FName("UseHDRAudio"));
			UseHDRAudio->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Sound.UseHDRAudio.Name"));
			UseHDRAudio->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio.Category.Sound.UseHDRAudio.Description"));
			
			UseHDRAudio->SetFalseAsDefaultValue();
			UseHDRAudio->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetUseHDRAudio));
			UseHDRAudio->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetUseHDRAudio));
			
			UseHDRAudio->SetShouldApplySettingsImmediately(true);
			
			SoundCategoryCollection->AddChildListData(UseHDRAudio);
		}
	}
	
	RegisteredOptionsTabCollections.Add(AudioTabCollection);
}


void UEMROptionsDataRegistry::InitVideoCollectionTab()
{
	UEMRListDataObjectCollection* VideoTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!VideoTabCollection) return;

	VideoTabCollection->SetDataID(FName("VideoTabCollection"));
	VideoTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video"));
	
	
	// Display Category 
	{
		UEMRListDataObjectCollection* DisplayCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		if (!DisplayCategoryCollection) return;
		
		DisplayCategoryCollection->SetDataID(FName("DisplayCategoryCollection"));
		DisplayCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display"));
		
		VideoTabCollection->AddChildListData(DisplayCategoryCollection);
		
		FOptionsDataEditConditionDescriptor PackagedBuildOnlyCondition;
		PackagedBuildOnlyCondition.SetEditConditionFunction(
			[]()->bool
			{
				const bool bIsInEditor = GIsEditor || GIsPlayInEditorWorld;
				
				return !bIsInEditor;
			});
		
		
		PackagedBuildOnlyCondition.SetDisabledRichReason(FText::FromString(TEXT("<Disabled>This settings can only be adjusted in a packaged build</>")));
		
		
		UEMRListDataObjectStringEnum* CachedWindowMode = nullptr;
		// Window Mode
		{
			UEMRListDataObjectStringEnum* WindowMode = NewObject<UEMRListDataObjectStringEnum>();
			if (!WindowMode) return;
			
			WindowMode->SetDataID(FName("WindowModeCollection"));
			WindowMode->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.WindowMode.Name"));
			WindowMode->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.WindowMode.Description"));
			WindowMode->AddEnumOption(EWindowMode::Fullscreen, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.WindowMode.Fullscreen"));
			WindowMode->AddEnumOption(EWindowMode::Windowed, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.WindowMode.Windowed"));
			WindowMode->AddEnumOption(EWindowMode::WindowedFullscreen, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.WindowMode.BorderlessFullscreen"));
			WindowMode->SetDefaultValueFromEnumOption(EWindowMode::WindowedFullscreen);
			
			WindowMode->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetFullscreenMode));
			WindowMode->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetFullscreenMode));
			WindowMode->SetShouldApplySettingsImmediately(true);

			WindowMode->AddEditCondition(PackagedBuildOnlyCondition);
			
			CachedWindowMode = WindowMode;
			
			DisplayCategoryCollection->AddChildListData(WindowMode);
		}
		
		// Screen Resolution
		{
			UEMRListDataObjectStringResolution* ScreenResolution = NewObject<UEMRListDataObjectStringResolution>();
			if (!ScreenResolution) return;
			
			ScreenResolution->SetDataID(FName("ScreenResolutionCollection"));
			ScreenResolution->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.ScreenResolution.Name"));
			ScreenResolution->SetDisabledRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.ScreenResolution.Description"));
			ScreenResolution->InitResolutionValues();
			
			ScreenResolution->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetScreenResolution));
			ScreenResolution->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetScreenResolution));
			ScreenResolution->SetShouldApplySettingsImmediately(true);
			
			ScreenResolution->AddEditCondition(PackagedBuildOnlyCondition);
			
			// Screen resolution is editable only when not in BorderlessFullScreen
			FOptionsDataEditConditionDescriptor ScreenResolutionEditCondition;
			ScreenResolutionEditCondition.SetEditConditionFunction(
				[CachedWindowMode]()->bool
				{
					const bool bIsBorderlessWindow = CachedWindowMode->GetCurrentValueAsEnum<EWindowMode::Type>() == EWindowMode::WindowedFullscreen;
					
					return !bIsBorderlessWindow;
				});
			
			ScreenResolutionEditCondition.SetDisabledRichReason(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.ScreenResolution.DisabledReason"));
			ScreenResolutionEditCondition.SetDisabledForcedStringValue(ScreenResolution->GetMaximumAllowedResolution());
			
			ScreenResolution->AddEditCondition(ScreenResolutionEditCondition);
			
			ScreenResolution->AddEditDependencyData(CachedWindowMode);
			
			DisplayCategoryCollection->AddChildListData(ScreenResolution);
		}
	}
	
	
	RegisteredOptionsTabCollections.Add(VideoTabCollection);
}


void UEMROptionsDataRegistry::InitControlCollectionTab()
{
	UEMRListDataObjectCollection* ControlTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!ControlTabCollection) return;

	ControlTabCollection->SetDataID(FName("ControlTabCollection"));
	ControlTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Control"));
	RegisteredOptionsTabCollections.Add(ControlTabCollection);
}


void UEMROptionsDataRegistry::FindChildListDataRecursively(UEMRListDataObjectBase* InParentData, TArray<UEMRListDataObjectBase*>& OutFoundChildListData) const
{
	if (!InParentData || !InParentData->HasAnyChildListData()) return;
	
	for (UEMRListDataObjectBase* SubChildListData : InParentData->GetAllChildListData())
	{
		if (!SubChildListData) continue;
		
		OutFoundChildListData.Add(SubChildListData);
		
		if (SubChildListData->HasAnyChildListData())
		{
			FindChildListDataRecursively(SubChildListData, OutFoundChildListData);
		}
	}
}
