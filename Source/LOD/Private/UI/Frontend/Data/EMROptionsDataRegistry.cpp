


#include "UI/Frontend/Data/EMROptionsDataRegistry.h"

#include "LocalizationLibrary.h"
#include "GAS/EMRTags.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "UI/Frontend/Data/EMRListDataObjectString.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"
#include "UI/Frontend/Data/EMRListDataObjectScalar.h"
#include "UI/Frontend/Utils/EMRFrontendFunctionLibrary.h"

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
	
	UEMRListDataObjectString* TestSetting = NewObject<UEMRListDataObjectString>();
	TestSetting->SetDataID(FName("TestSetting"));
	TestSetting->SetDataDisplayName(FText::FromString(TEXT("Test Image Item")));
	TestSetting->SetSoftDescriptionImage(UEMRFrontendFunctionLibrary::GetOptionsSoftImageByTag(EMRTags::UI::OptionsImages::TestImage));
	TestSetting->SetDescriptionRichText(FText::FromString(TEXT("Description for testing")));
	TestSetting->AddDynamicOption(TEXT("Invalid Option"), FText::FromString(TEXT("Invalid Option")));
	
	GameplayTabCollection->AddChildListData(GameDifficulty);
	GameplayTabCollection->AddChildListData(TestSetting);
	
	
	RegisteredOptionsTabCollections.Add(GameplayTabCollection);
}


void UEMROptionsDataRegistry::InitAudioCollectionTab()
{
	UEMRListDataObjectCollection* AudioTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!AudioTabCollection) return;

	AudioTabCollection->SetDataID(FName("AudioTabCollection"));
	AudioTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio"));
	
	//Volume Category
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
		
		// TestSetting
		{
			UEMRListDataObjectString* TestSetting = NewObject<UEMRListDataObjectString>();
			TestSetting->SetDataID(FName("TestSetting"));
			TestSetting->SetDataDisplayName(FText::FromString(TEXT("Test Image Item")));
			TestSetting->SetSoftDescriptionImage(UEMRFrontendFunctionLibrary::GetOptionsSoftImageByTag(EMRTags::UI::OptionsImages::TestImage));
			TestSetting->SetDescriptionRichText(FText::FromString(TEXT("Description for testing")));
			TestSetting->AddDynamicOption(TEXT("Invalid Option"), FText::FromString(TEXT("Invalid Option")));
	
			VolumeCategoryCollection->AddChildListData(TestSetting);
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
