


#include "UI/Frontend/Data/EMROptionsDataRegistry.h"

#include "EnhancedInputSubsystems.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "LocalizationLibrary.h"
#include "UI/Frontend/EMRFrontendDeveloperSettings.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "UI/Frontend/Data/EMRListDataObjectString.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"
#include "UI/Frontend/Data/EMRListDataObjectKeyRemap.h"
#include "UI/Frontend/Data/EMRListDataObjectValue.h"
#include "UI/Frontend/Data/EMRListDataObjectScalar.h"
#include "UI/Frontend/Data/EMRListDataObjectStringResolution.h"
#include "UI/Frontend/Data/EMROptionsMenuDefinition.h"
#include "UI/Frontend/Utils/DebugHelper.h"

#define MAKE_OPTIONS_DATA_CONTROL(SetterOrGetterFuncName) \
	MakeShared<FEMROptionsDataInteractionHelper>(GET_FUNCTION_NAME_STRING_CHECKED(UEMRGameUserSettings, SetterOrGetterFuncName))

void UEMROptionsDataRegistry::InitOptionsDataRegistry(ULocalPlayer* InOwningLocalPlayer)
{
	RegisteredOptionsTabCollections.Reset();

	if (BuildFromDefinition(InOwningLocalPlayer))
	{
		return;
	}

	InitGameplayCollectionTab();
	InitAudioCollectionTab();
	InitVideoCollectionTab();
	InitControlCollectionTab(InOwningLocalPlayer);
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

namespace
{
	struct FEMRListDataObjectBuildContext
	{
		ULocalPlayer* OwningLocalPlayer = nullptr;
		TMap<FName, UEMRListDataObjectBase*> DataByID;
		TMap<UEMRListDataObjectBase*, const UEMROptionEntryDefinition*> DefinitionByDataObject;
	};

	void ApplyCommonDefinition(UEMRListDataObjectBase* DataObject, const UEMROptionEntryDefinition* Definition)
	{
		if (!DataObject || !Definition) return;

		if (!Definition->DataID.IsNone())
		{
			DataObject->SetDataID(Definition->DataID);
		}

		if (!Definition->DisplayName.IsEmpty())
		{
			DataObject->SetDataDisplayName(Definition->DisplayName);
		}

		if (!Definition->DescriptionRichText.IsEmpty())
		{
			DataObject->SetDescriptionRichText(Definition->DescriptionRichText);
		}

		if (!Definition->DisabledRichText.IsEmpty())
		{
			DataObject->SetDisabledRichText(Definition->DisabledRichText);
		}

		if (!Definition->SoftDescriptionImage.IsNull())
		{
			DataObject->SetSoftDescriptionImage(Definition->SoftDescriptionImage);
		}

		DataObject->SetShouldApplySettingsImmediately(Definition->bApplySettingsImmediately);
	}

	void ApplyValueDefinition(UEMRListDataObjectValue* DataObject, const UEMROptionEntryDefinition* Definition)
	{
		if (!DataObject || !Definition) return;

		if (!Definition->GetterFunctionName.IsEmpty())
		{
			DataObject->SetDataDynamicGetter(MakeShared<FEMROptionsDataInteractionHelper>(Definition->GetterFunctionName));
		}

		if (!Definition->SetterFunctionName.IsEmpty())
		{
			DataObject->SetDataDynamicSetter(MakeShared<FEMROptionsDataInteractionHelper>(Definition->SetterFunctionName));
		}

		if (Definition->bHasDefaultValue)
		{
			DataObject->SetDefaultValueFromString(Definition->DefaultValue);
		}
	}
}

bool UEMROptionsDataRegistry::BuildFromDefinition(ULocalPlayer* InOwningLocalPlayer)
{
	const UEMRFrontendDeveloperSettings* FrontendSettings = GetDefault<UEMRFrontendDeveloperSettings>();
	if (!FrontendSettings)
	{
		return false;
	}

	if (FrontendSettings->OptionsMenuDefinition.IsNull())
	{
		return false;
	}

	UEMROptionsMenuDefinition* OptionsDefinition = FrontendSettings->OptionsMenuDefinition.LoadSynchronous();
	if (!OptionsDefinition)
	{
		return false;
	}

	FEMRListDataObjectBuildContext Context;
	Context.OwningLocalPlayer = InOwningLocalPlayer;

	const auto RegisterDataObject = [&Context](UEMRListDataObjectBase* DataObject, const UEMROptionEntryDefinition* Definition)
	{
		if (!DataObject || !Definition) return;

		Context.DefinitionByDataObject.Add(DataObject, Definition);

		if (!DataObject->GetDataID().IsNone())
		{
			Context.DataByID.Add(DataObject->GetDataID(), DataObject);
		}
	};

	const TFunction<UEMRListDataObjectBase*(const UEMROptionEntryDefinition*, UEMRListDataObjectCollection*)> BuildLeafDataObject =
		[&](const UEMROptionEntryDefinition* EntryDefinition, UEMRListDataObjectCollection* ParentCollection)->UEMRListDataObjectBase*
	{
		if (!EntryDefinition) return nullptr;

		if (const UEMROptionStringEnumDefinition* EnumDefinition = Cast<UEMROptionStringEnumDefinition>(EntryDefinition))
		{
			UEMRListDataObjectStringEnum* EnumData = NewObject<UEMRListDataObjectStringEnum>();
			ApplyCommonDefinition(EnumData, EnumDefinition);
			ApplyValueDefinition(EnumData, EnumDefinition);

			for (const FEMROptionStringOptionDefinition& Option : EnumDefinition->Options)
			{
				EnumData->AddDynamicOption(Option.Value, Option.DisplayText);
			}

			RegisterDataObject(EnumData, EnumDefinition);
			ParentCollection->AddChildListData(EnumData);
			return EnumData;
		}

		if (const UEMROptionStringDefinition* StringDefinition = Cast<UEMROptionStringDefinition>(EntryDefinition))
		{
			UEMRListDataObjectString* StringData = NewObject<UEMRListDataObjectString>();
			ApplyCommonDefinition(StringData, StringDefinition);
			ApplyValueDefinition(StringData, StringDefinition);

			for (const FEMROptionStringOptionDefinition& Option : StringDefinition->Options)
			{
				StringData->AddDynamicOption(Option.Value, Option.DisplayText);
			}

			RegisterDataObject(StringData, StringDefinition);
			ParentCollection->AddChildListData(StringData);
			return StringData;
		}

		if (const UEMROptionStringBoolDefinition* BoolDefinition = Cast<UEMROptionStringBoolDefinition>(EntryDefinition))
		{
			UEMRListDataObjectStringBool* BoolData = NewObject<UEMRListDataObjectStringBool>();
			ApplyCommonDefinition(BoolData, BoolDefinition);
			ApplyValueDefinition(BoolData, BoolDefinition);

			if (BoolDefinition->bOverrideTrueDisplayText)
			{
				BoolData->OverrideTrueDisplayText(BoolDefinition->TrueDisplayText);
			}

			if (BoolDefinition->bOverrideFalseDisplayText)
			{
				BoolData->OverrideFalseDisplayText(BoolDefinition->FalseDisplayText);
			}

			RegisterDataObject(BoolData, BoolDefinition);
			ParentCollection->AddChildListData(BoolData);
			return BoolData;
		}

		if (const UEMROptionStringIntegerDefinition* IntegerDefinition = Cast<UEMROptionStringIntegerDefinition>(EntryDefinition))
		{
			UEMRListDataObjectStringInteger* IntegerData = NewObject<UEMRListDataObjectStringInteger>();
			ApplyCommonDefinition(IntegerData, IntegerDefinition);
			ApplyValueDefinition(IntegerData, IntegerDefinition);

			for (const FEMROptionIntegerOptionDefinition& Option : IntegerDefinition->Options)
			{
				IntegerData->AddIntegerOption(Option.Value, Option.DisplayText);
			}

			RegisterDataObject(IntegerData, IntegerDefinition);
			ParentCollection->AddChildListData(IntegerData);
			return IntegerData;
		}

		if (const UEMROptionScalarDefinition* ScalarDefinition = Cast<UEMROptionScalarDefinition>(EntryDefinition))
		{
			UEMRListDataObjectScalar* ScalarData = NewObject<UEMRListDataObjectScalar>();
			ApplyCommonDefinition(ScalarData, ScalarDefinition);
			ApplyValueDefinition(ScalarData, ScalarDefinition);

			ScalarData->SetDisplayValueRange(TRange<float>(ScalarDefinition->DisplayValueRange.X, ScalarDefinition->DisplayValueRange.Y));
			ScalarData->SetOutputValueRange(TRange<float>(ScalarDefinition->OutputValueRange.X, ScalarDefinition->OutputValueRange.Y));
			ScalarData->SetSliderStepSize(ScalarDefinition->SliderStepSize);
			ScalarData->SetDisplayNumericType(ScalarDefinition->DisplayNumericType);
			ScalarData->SetNumberFormattingOptions(ScalarDefinition->NumberFormattingOptions);

			RegisterDataObject(ScalarData, ScalarDefinition);
			ParentCollection->AddChildListData(ScalarData);
			return ScalarData;
		}

		if (const UEMROptionResolutionDefinition* ResolutionDefinition = Cast<UEMROptionResolutionDefinition>(EntryDefinition))
		{
			UEMRListDataObjectStringResolution* ResolutionData = NewObject<UEMRListDataObjectStringResolution>();
			ApplyCommonDefinition(ResolutionData, ResolutionDefinition);

			if (ResolutionDefinition->bInitResolutionValues)
			{
				ResolutionData->InitResolutionValues();
			}

			ApplyValueDefinition(ResolutionData, ResolutionDefinition);

			RegisterDataObject(ResolutionData, ResolutionDefinition);
			ParentCollection->AddChildListData(ResolutionData);
			return ResolutionData;
		}

		return nullptr;
	};

	const TFunction<UEMRListDataObjectCollection*(const UEMROptionCollectionDefinition*)> BuildCollectionFromDefinition =
		[&](const UEMROptionCollectionDefinition* CollectionDefinition)->UEMRListDataObjectCollection*
	{
		if (!CollectionDefinition) return nullptr;

		UEMRListDataObjectCollection* CollectionData = NewObject<UEMRListDataObjectCollection>();
		ApplyCommonDefinition(CollectionData, CollectionDefinition);
		RegisterDataObject(CollectionData, CollectionDefinition);

		for (const UEMROptionEntryDefinition* ChildDefinition : CollectionDefinition->Children)
		{
			if (!ChildDefinition) continue;

			if (const UEMROptionCollectionDefinition* ChildCollectionDefinition = Cast<UEMROptionCollectionDefinition>(ChildDefinition))
			{
				if (UEMRListDataObjectCollection* ChildCollection = BuildCollectionFromDefinition(ChildCollectionDefinition))
				{
					CollectionData->AddChildListData(ChildCollection);
				}
				continue;
			}

			if (const UEMROptionKeyRemapDefinition* KeyRemapDefinition = Cast<UEMROptionKeyRemapDefinition>(ChildDefinition))
			{
				if (!Context.OwningLocalPlayer) continue;

				UEnhancedInputLocalPlayerSubsystem* EISubsystem = Context.OwningLocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
				if (!EISubsystem) continue;

				UEnhancedInputUserSettings* EIUserSettings = EISubsystem->GetUserSettings();
				if (!EIUserSettings) continue;

				UEnhancedPlayerMappableKeyProfile* MappableKeyProfile = EIUserSettings->GetActiveKeyProfile();
				if (!MappableKeyProfile) continue;

				FPlayerMappableKeyQueryOptions QueryOptions;
				QueryOptions.KeyToMatch = KeyRemapDefinition->Query.KeyToMatch;
				QueryOptions.bMatchBasicKeyTypes = KeyRemapDefinition->Query.bMatchBasicKeyTypes;

				for (const TPair<FName, FKeyMappingRow>& MappingRowPair : MappableKeyProfile->GetPlayerMappingRows())
				{
					for (const FPlayerKeyMapping& KeyMapping : MappingRowPair.Value.Mappings)
					{
						if (!MappableKeyProfile->DoesMappingPassQueryOptions(KeyMapping, QueryOptions))
						{
							continue;
						}

						UEMRListDataObjectKeyRemap* KeyRemapDataObject = NewObject<UEMRListDataObjectKeyRemap>();
						if (!KeyRemapDataObject) continue;

						KeyRemapDataObject->SetDataID(KeyMapping.GetMappingName());
						KeyRemapDataObject->SetDataDisplayName(KeyMapping.GetDisplayName());
						ApplyCommonDefinition(KeyRemapDataObject, KeyRemapDefinition);
						KeyRemapDataObject->InitKeyRemapData(EIUserSettings, MappableKeyProfile, KeyRemapDefinition->DesiredInputType, KeyMapping);

						RegisterDataObject(KeyRemapDataObject, KeyRemapDefinition);
						CollectionData->AddChildListData(KeyRemapDataObject);
					}
				}

				continue;
			}

			BuildLeafDataObject(ChildDefinition, CollectionData);
		}

		return CollectionData;
	};

	for (const UEMROptionCollectionDefinition* TabDefinition : OptionsDefinition->Tabs)
	{
		if (UEMRListDataObjectCollection* TabCollection = BuildCollectionFromDefinition(TabDefinition))
		{
			RegisteredOptionsTabCollections.Add(TabCollection);
		}
	}

	for (const TPair<UEMRListDataObjectBase*, const UEMROptionEntryDefinition*>& Pair : Context.DefinitionByDataObject)
	{
		UEMRListDataObjectBase* DataObject = Pair.Key;
		const UEMROptionEntryDefinition* Definition = Pair.Value;
		if (!DataObject || !Definition) continue;

		for (const FName& DependencyID : Definition->DependencyDataIDs)
		{
			if (UEMRListDataObjectBase* DependencyData = Context.DataByID.FindRef(DependencyID))
			{
				DataObject->AddEditDependencyData(DependencyData);
			}
		}

		for (const FEMROptionEditConditionDefinition& Condition : Definition->EditConditions)
		{
			FOptionsDataEditConditionDescriptor EditConditionDescriptor;
			UEMRListDataObjectBase* DependentData = nullptr;

			switch (Condition.ConditionType)
			{
			case EEMROptionEditConditionType::NotInEditor:
				EditConditionDescriptor.SetEditConditionFunction(
					[]()->bool
					{
						const bool bIsInEditor = GIsEditor || GIsPlayInEditorWorld;
						return !bIsInEditor;
					});
				break;
			case EEMROptionEditConditionType::DataValueEquals:
			case EEMROptionEditConditionType::DataValueNotEquals:
				DependentData = Context.DataByID.FindRef(Condition.DependentDataID);
				if (DependentData)
				{
					const bool bShouldEqual = Condition.ConditionType == EEMROptionEditConditionType::DataValueEquals;
					const FString ComparisonValue = Condition.ComparisonValue;
					TWeakObjectPtr<UEMRListDataObjectBase> WeakDependency = DependentData;
					EditConditionDescriptor.SetEditConditionFunction(
						[WeakDependency, ComparisonValue, bShouldEqual]()->bool
						{
							if (!WeakDependency.IsValid())
							{
								return true;
							}

							const FString CurrentValue = WeakDependency->GetCurrentValueAsString();
							const bool bIsEqual = CurrentValue == ComparisonValue;
							return bShouldEqual ? bIsEqual : !bIsEqual;
						});
				}
				break;
			case EEMROptionEditConditionType::Always:
			default:
				break;
			}

			if (!Condition.DisabledReason.IsEmpty())
			{
				EditConditionDescriptor.SetDisabledRichReason(Condition.DisabledReason);
			}

			if (Condition.ForcedValueSource == EEMROptionEditConditionForcedValueSource::CustomString
				&& !Condition.ForcedValue.IsEmpty())
			{
				EditConditionDescriptor.SetDisabledForcedStringValue(Condition.ForcedValue);
			}
			else if (Condition.ForcedValueSource == EEMROptionEditConditionForcedValueSource::MaxResolution)
			{
				if (UEMRListDataObjectStringResolution* ResolutionData = Cast<UEMRListDataObjectStringResolution>(DataObject))
				{
					EditConditionDescriptor.SetDisabledForcedStringValue(ResolutionData->GetMaximumAllowedResolution());
				}
			}

			if (EditConditionDescriptor.IsValid())
			{
				DataObject->AddEditCondition(EditConditionDescriptor);

				if (DependentData)
				{
					DataObject->AddEditDependencyData(DependentData);
				}
			}
		}
	}

	return !RegisteredOptionsTabCollections.IsEmpty();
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
			
			WindowMode->SetDataID(FName("WindowMode"));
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
			
			ScreenResolution->SetDataID(FName("ScreenResolution"));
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
		
		
		// Vertical Sync
		{
			UEMRListDataObjectStringBool* VerticalSync = NewObject<UEMRListDataObjectStringBool>();
			if (!VerticalSync) return;
			
			VerticalSync->SetDataID(FName("VerticalSync"));
			VerticalSync->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.VerticalSync.Name"));
			VerticalSync->SetDisabledRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.VerticalSync.Description"));
			
			VerticalSync->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(IsVSyncEnabled));
			VerticalSync->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetVSyncEnabled));
			VerticalSync->SetFalseAsDefaultValue();
			
			VerticalSync->SetShouldApplySettingsImmediately(true);
			
			FOptionsDataEditConditionDescriptor VerticalSyncEditCondition;
			VerticalSyncEditCondition.SetEditConditionFunction(
				[CachedWindowMode]()->bool
				{
					return CachedWindowMode->GetCurrentValueAsEnum<EWindowMode::Type>() == EWindowMode::Fullscreen;
				});
			
			VerticalSyncEditCondition.SetDisabledRichReason(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.VerticalSync.DisabledReason"));
			VerticalSyncEditCondition.SetDisabledForcedStringValue(TEXT("False"));
			
			VerticalSync->AddEditCondition(VerticalSyncEditCondition);
			
			DisplayCategoryCollection->AddChildListData(VerticalSync);
		}
		
		
		// Frame Rate Limit
		{
			UEMRListDataObjectString* FrameRateLimit = NewObject<UEMRListDataObjectString>();
			if (!FrameRateLimit) return;
			
			FrameRateLimit->SetDataID(FName("FrameRateLimit"));
			FrameRateLimit->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.Name"));
			FrameRateLimit->SetDisabledRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.Description"));
			
			FrameRateLimit->AddDynamicOption(LexToString(30.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.30"));
			FrameRateLimit->AddDynamicOption(LexToString(60.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.60"));
			FrameRateLimit->AddDynamicOption(LexToString(90.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.90"));
			FrameRateLimit->AddDynamicOption(LexToString(120.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.120"));
			FrameRateLimit->AddDynamicOption(LexToString(144.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.144"));
			FrameRateLimit->AddDynamicOption(LexToString(165.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.165"));
			FrameRateLimit->AddDynamicOption(LexToString(240.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.240"));
			FrameRateLimit->AddDynamicOption(LexToString(360.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.360"));
			FrameRateLimit->AddDynamicOption(LexToString(0.f), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Display.FrameRateLimit.NoLimit"));
			
			FrameRateLimit->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetFrameRateLimit));
			FrameRateLimit->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetFrameRateLimit));
			FrameRateLimit->SetDefaultValueFromString(LexToString(0.f));
			
			FrameRateLimit->SetShouldApplySettingsImmediately(true);
			
			DisplayCategoryCollection->AddChildListData(FrameRateLimit);
		}
	}
	
	// Graphics Category
	{
		UEMRListDataObjectCollection* GraphicsCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		if (!GraphicsCategoryCollection) return;
		
		GraphicsCategoryCollection->SetDataID(FName("GraphicsCategoryCollection"));
		GraphicsCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics"));
		
		VideoTabCollection->AddChildListData(GraphicsCategoryCollection);
	
		// Display Gamma
		{
			UEMRListDataObjectScalar* DisplayGamma = NewObject<UEMRListDataObjectScalar>();
			if (!DisplayGamma) return;
			
			DisplayGamma->SetDataID(FName("DisplayGamma"));
			DisplayGamma->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.DisplayGamma.Name"));
			DisplayGamma->SetDisabledRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.DisplayGamma.Description"));
			DisplayGamma->SetDisplayValueRange(TRange<float>(0.f, 1.f));
			DisplayGamma->SetOutputValueRange(TRange<float>(1.7f, 2.7f)); // The default value Unreal has is 2.2f
			DisplayGamma->SetSliderStepSize(0.01f);
			DisplayGamma->SetDisplayNumericType(ECommonNumericType::Percentage);
			DisplayGamma->SetNumberFormattingOptions(UEMRListDataObjectScalar::NoDecimal());
			DisplayGamma->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetCurrentDisplayGamma));
			DisplayGamma->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetCurrentDisplayGamma));
			DisplayGamma->SetDefaultValueFromString(LexToString(2.2f));
		
			DisplayGamma->SetShouldApplySettingsImmediately(true);
		
			GraphicsCategoryCollection->AddChildListData(DisplayGamma);
		}
		
		
		UEMRListDataObjectStringInteger* CachedOverallQuality = nullptr;
		// Overall Quality
		{
			UEMRListDataObjectStringInteger* OverallQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!OverallQuality) return;
			
			OverallQuality->SetDataID(FName("OverallQuality"));
			OverallQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Name"));
			OverallQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Description"));
			
			OverallQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			OverallQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			OverallQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			OverallQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			OverallQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			OverallQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetOverallScalabilityLevel));
			OverallQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetOverallScalabilityLevel));
			
			OverallQuality->SetShouldApplySettingsImmediately(true);
			
			CachedOverallQuality = OverallQuality;
			
			GraphicsCategoryCollection->AddChildListData(OverallQuality);
		}
		
		// Resolution Scale
		{
			UEMRListDataObjectScalar* ResolutionScale = NewObject<UEMRListDataObjectScalar>();
			if (!ResolutionScale) return;
			
			ResolutionScale->SetDataID(FName("ResolutionScale"));
			ResolutionScale->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ResolutionScale.Name"));
			ResolutionScale->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ResolutionScale.Description"));
			
			ResolutionScale->SetDisplayValueRange(TRange<float>(0.f, 1.f));
			ResolutionScale->SetOutputValueRange(TRange<float>(0.f, 1.f));
			ResolutionScale->SetSliderStepSize(0.01f);
			ResolutionScale->SetDisplayNumericType(ECommonNumericType::Percentage);
			ResolutionScale->SetNumberFormattingOptions(UEMRListDataObjectScalar::NoDecimal());
			
			ResolutionScale->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetResolutionScaleNormalized));
			ResolutionScale->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetResolutionScaleNormalized));
			
			ResolutionScale->SetShouldApplySettingsImmediately(true);
			ResolutionScale->AddEditDependencyData(CachedOverallQuality);
			
			GraphicsCategoryCollection->AddChildListData(ResolutionScale);
		}
		
		
		// Global Illumination Quality
		{
			UEMRListDataObjectStringInteger* GlobalIlluminationQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!GlobalIlluminationQuality) return;
			
			GlobalIlluminationQuality->SetDataID(FName("GlobalIlluminationQuality"));
			GlobalIlluminationQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.GlobalIlluminationQuality.Name"));
			GlobalIlluminationQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.GlobalIlluminationQuality.Description"));
			
			GlobalIlluminationQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			GlobalIlluminationQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			GlobalIlluminationQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			GlobalIlluminationQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			GlobalIlluminationQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			GlobalIlluminationQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetGlobalIlluminationQuality));
			GlobalIlluminationQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetGlobalIlluminationQuality));
			
			GlobalIlluminationQuality->SetShouldApplySettingsImmediately(true);
			
			GlobalIlluminationQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(GlobalIlluminationQuality);
			
			GraphicsCategoryCollection->AddChildListData(GlobalIlluminationQuality);
		}
		
		
		// Shadow Quality
		{
			UEMRListDataObjectStringInteger* ShadowQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!ShadowQuality) return;
			
			ShadowQuality->SetDataID(FName("ShadowQuality"));
			ShadowQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ShadowQuality.Name"));
			ShadowQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ShadowQuality.Description"));
			
			ShadowQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			ShadowQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			ShadowQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			ShadowQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			ShadowQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			ShadowQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetShadowQuality));
			ShadowQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetShadowQuality));
			
			ShadowQuality->SetShouldApplySettingsImmediately(true);
			
			ShadowQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(ShadowQuality);
			
			GraphicsCategoryCollection->AddChildListData(ShadowQuality);
		}
		
		
		// AntiAliasing Quality
		{
			UEMRListDataObjectStringInteger* AntiAliasingQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!AntiAliasingQuality) return;
			
			AntiAliasingQuality->SetDataID(FName("AntiAliasingQuality"));
			AntiAliasingQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.AntiAliasingQuality.Name"));
			AntiAliasingQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.AntiAliasingQuality.Description"));
			
			AntiAliasingQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			AntiAliasingQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			AntiAliasingQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			AntiAliasingQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			AntiAliasingQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			AntiAliasingQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetAntiAliasingQuality));
			AntiAliasingQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetAntiAliasingQuality));
			
			AntiAliasingQuality->SetShouldApplySettingsImmediately(true);
			
			AntiAliasingQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(AntiAliasingQuality);
			
			GraphicsCategoryCollection->AddChildListData(AntiAliasingQuality);
		}
		
		
		// View Distance
		{
			UEMRListDataObjectStringInteger* ViewDistanceQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!ViewDistanceQuality) return;
			
			ViewDistanceQuality->SetDataID(FName("ViewDistanceQuality"));
			ViewDistanceQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.Name"));
			ViewDistanceQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.Description"));
			
			ViewDistanceQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.Near"));
			ViewDistanceQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.Medium"));
			ViewDistanceQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.Far"));
			ViewDistanceQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.VeryFar"));
			ViewDistanceQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ViewDistanceQuality.VeryVeryFar"));
			
			ViewDistanceQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetViewDistanceQuality));
			ViewDistanceQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetViewDistanceQuality));
			
			ViewDistanceQuality->SetShouldApplySettingsImmediately(true);
			
			ViewDistanceQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(ViewDistanceQuality);
			
			GraphicsCategoryCollection->AddChildListData(ViewDistanceQuality);
		}
		
		
		// Texture Quality
		{
			UEMRListDataObjectStringInteger* TextureQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!TextureQuality) return;
			
			TextureQuality->SetDataID(FName("TextureQuality"));
			TextureQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.TextureQuality.Name"));
			TextureQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.TextureQuality.Description"));
			
			TextureQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			TextureQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			TextureQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			TextureQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			TextureQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			TextureQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetTextureQuality));
			TextureQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetTextureQuality));
			
			TextureQuality->SetShouldApplySettingsImmediately(true);
			
			TextureQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(TextureQuality);
			
			GraphicsCategoryCollection->AddChildListData(TextureQuality);
		}
		
		
		// Visual Effect Quality
		{
			UEMRListDataObjectStringInteger* VisualEffectQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!VisualEffectQuality) return;
			
			VisualEffectQuality->SetDataID(FName("VisualEffectQuality"));
			VisualEffectQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.VisualEffectQuality.Name"));
			VisualEffectQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.VisualEffectQuality.Description"));
			
			VisualEffectQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			VisualEffectQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			VisualEffectQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			VisualEffectQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			VisualEffectQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			VisualEffectQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetVisualEffectQuality));
			VisualEffectQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetVisualEffectQuality));
			
			VisualEffectQuality->SetShouldApplySettingsImmediately(true);
			
			VisualEffectQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(VisualEffectQuality);
			
			GraphicsCategoryCollection->AddChildListData(VisualEffectQuality);
		}
		
		
		// Reflection Quality
		{
			UEMRListDataObjectStringInteger* ReflectionQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!ReflectionQuality) return;
			
			ReflectionQuality->SetDataID(FName("ReflectionQuality"));
			ReflectionQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ReflectionQuality.Name"));
			ReflectionQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.ReflectionQuality.Description"));
			
			ReflectionQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			ReflectionQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			ReflectionQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			ReflectionQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			ReflectionQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			ReflectionQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetReflectionQuality));
			ReflectionQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetReflectionQuality));
			
			ReflectionQuality->SetShouldApplySettingsImmediately(true);
			
			ReflectionQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(ReflectionQuality);
			
			GraphicsCategoryCollection->AddChildListData(ReflectionQuality);
		}
		
		
		// Post Processing Quality
		{
			UEMRListDataObjectStringInteger* PostProcessingQuality = NewObject<UEMRListDataObjectStringInteger>();
			if (!PostProcessingQuality) return;
			
			PostProcessingQuality->SetDataID(FName("PostProcessingQuality"));
			PostProcessingQuality->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.PostProcessingQuality.Name"));
			PostProcessingQuality->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.PostProcessingQuality.Description"));
			
			PostProcessingQuality->AddIntegerOption(0, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Low"));
			PostProcessingQuality->AddIntegerOption(1, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Medium"));
			PostProcessingQuality->AddIntegerOption(2, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.High"));
			PostProcessingQuality->AddIntegerOption(3, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Epic"));
			PostProcessingQuality->AddIntegerOption(4, GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.OverallQuality.Cinematic"));
			
			PostProcessingQuality->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetPostProcessingQuality));
			PostProcessingQuality->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetPostProcessingQuality));
			
			PostProcessingQuality->SetShouldApplySettingsImmediately(true);
			
			PostProcessingQuality->AddEditDependencyData(CachedOverallQuality);
			CachedOverallQuality->AddEditDependencyData(PostProcessingQuality);
			
			GraphicsCategoryCollection->AddChildListData(PostProcessingQuality);
		}
	}
	
	
	RegisteredOptionsTabCollections.Add(VideoTabCollection);
}


void UEMROptionsDataRegistry::InitControlCollectionTab(ULocalPlayer* InOwningLocalPlayer)
{
	UEMRListDataObjectCollection* ControlsTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!ControlsTabCollection) return;

	ControlsTabCollection->SetDataID(FName("ControlTabCollection"));
	ControlsTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Controls"));
	
	UEnhancedInputLocalPlayerSubsystem* EISubsystem = InOwningLocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(EISubsystem);
	
	UEnhancedInputUserSettings* EIUserSettings = EISubsystem->GetUserSettings();
	check(EIUserSettings);
	
	// Mouse and Keyboard Category
	{
		UEMRListDataObjectCollection* MouseKeyboardCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		if (!MouseKeyboardCategoryCollection) return;

		MouseKeyboardCategoryCollection->SetDataID(FName("MouseKeyboardCategoryCollection"));
		MouseKeyboardCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Controls.Category.MouseAndKeyboard"));
		
		ControlsTabCollection->AddChildListData(MouseKeyboardCategoryCollection);
		

		UEnhancedPlayerMappableKeyProfile* MappableKeyProfile = EIUserSettings->GetActiveKeyProfile();
		
		check(MappableKeyProfile);
		
		FPlayerMappableKeyQueryOptions MouseKeyboardOnly;
		MouseKeyboardOnly.KeyToMatch = EKeys::S;
		MouseKeyboardOnly.bMatchBasicKeyTypes = true;
		
		/*FPlayerMappableKeyQueryOptions GamepadOnly;
		GamepadOnly.KeyToMatch = EKeys::Gamepad_DPad_Up;
		GamepadOnly.bMatchBasicKeyTypes = true;
		*/
		
		for (const TPair<FName, FKeyMappingRow>& MappingRowPair : MappableKeyProfile->GetPlayerMappingRows())
		{
			for (const FPlayerKeyMapping& KeyMapping :MappingRowPair.Value.Mappings)
			{
				if (MappableKeyProfile->DoesMappingPassQueryOptions(KeyMapping, MouseKeyboardOnly))
				{
					UEMRListDataObjectKeyRemap* KeyRemapDataObject = NewObject<UEMRListDataObjectKeyRemap>();
					if (!KeyRemapDataObject) continue;
					
					KeyRemapDataObject->SetDataID(KeyMapping.GetMappingName());
					KeyRemapDataObject->SetDataDisplayName(KeyMapping.GetDisplayName());
					KeyRemapDataObject->InitKeyRemapData(EIUserSettings, MappableKeyProfile, ECommonInputType::MouseAndKeyboard, KeyMapping);
					
					MouseKeyboardCategoryCollection->AddChildListData(KeyRemapDataObject);
				}
			}
		}
	}
	
	// Gamepad Category
	{
		UEMRListDataObjectCollection* GamepadCategoryCollection = NewObject<UEMRListDataObjectCollection>();
		if (!GamepadCategoryCollection) return;

		GamepadCategoryCollection->SetDataID(FName("GamepadCategoryCollection"));
		GamepadCategoryCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Controls.Category.Gamepad"));
		
		ControlsTabCollection->AddChildListData(GamepadCategoryCollection);
		
		UEnhancedPlayerMappableKeyProfile* MappableKeyProfile = EIUserSettings->GetActiveKeyProfile();
		
		check(MappableKeyProfile);
		
		FPlayerMappableKeyQueryOptions GamepadOnly;
		GamepadOnly.KeyToMatch = EKeys::Gamepad_DPad_Up;
		GamepadOnly.bMatchBasicKeyTypes = true;
		
		for (const TPair<FName, FKeyMappingRow>& MappingRowPair : MappableKeyProfile->GetPlayerMappingRows())
		{
			for (const FPlayerKeyMapping& KeyMapping :MappingRowPair.Value.Mappings)
			{
				if (MappableKeyProfile->DoesMappingPassQueryOptions(KeyMapping, GamepadOnly))
				{
					UEMRListDataObjectKeyRemap* KeyRemapDataObject = NewObject<UEMRListDataObjectKeyRemap>();
					if (!KeyRemapDataObject) continue;
					
					KeyRemapDataObject->SetDataID(KeyMapping.GetMappingName());
					KeyRemapDataObject->SetDataDisplayName(KeyMapping.GetDisplayName());
					KeyRemapDataObject->InitKeyRemapData(EIUserSettings, MappableKeyProfile, ECommonInputType::Gamepad, KeyMapping);
					
					GamepadCategoryCollection->AddChildListData(KeyRemapDataObject);
				}
			}
		}
	}
	
	RegisteredOptionsTabCollections.Add(ControlsTabCollection);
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
