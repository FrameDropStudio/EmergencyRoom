


#include "UI/Frontend/Data/EMROptionsDataRegistry.h"

#include "LocalizationLibrary.h"
#include "UI/Frontend/Data/EMRListDataObjectString.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"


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
	
	return FoundTabCollection->GetAllChildListData();
}


void UEMROptionsDataRegistry::InitGameplayCollectionTab()
{
	UEMRListDataObjectCollection* GameplayTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!GameplayTabCollection) return;
	
	GameplayTabCollection->SetDataID(FName("GameplayTabCollection"));
	GameplayTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay"));
	
	// Game Difficulty
	UEMRListDataObjectString* GameDifficulty = NewObject<UEMRListDataObjectString>();
	GameDifficulty->SetDataID(FName("GameDifficulty"));
	GameDifficulty->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty"));
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Easy"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Easy"));
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Medium"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Medium"));
	GameDifficulty->AddDynamicOption(TEXT("UI.Options.Tab.Gameplay.GameDifficulty.Hard"), GetLocalizedText(UIStringTableId, "UI.Options.Tab.Gameplay.GameDifficulty.Hard"));
	
	GameplayTabCollection->AddChildListData(GameDifficulty);
	
	
	RegisteredOptionsTabCollections.Add(GameplayTabCollection);
}


void UEMROptionsDataRegistry::InitAudioCollectionTab()
{
	UEMRListDataObjectCollection* AudioTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!AudioTabCollection) return;

	AudioTabCollection->SetDataID(FName("AudioTabCollection"));
	AudioTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Audio"));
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
