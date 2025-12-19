


#include "UI/Frontend/Data/EMROptionsDataRegistry.h"

#include "LocalizationLibrary.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"


void UEMROptionsDataRegistry::InitOptionsDataRegistry(ULocalPlayer* InOwningLocalPlayer)
{
	InitGameplayCollectionTab();
	InitAudioCollectionTab();
	InitVideoCollectionTab();
	InitControlCollectionTab();
}


void UEMROptionsDataRegistry::InitGameplayCollectionTab()
{
	UEMRListDataObjectCollection* GameplayTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!GameplayTabCollection) return;

	GameplayTabCollection->SetDataID(FName("GameplayTabCollection"));
	GameplayTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.MainMenu.Tab.Gameplay"));
	RegisteredOptionsTabCollections.Add(GameplayTabCollection);
}


void UEMROptionsDataRegistry::InitAudioCollectionTab()
{
	UEMRListDataObjectCollection* AudioTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!AudioTabCollection) return;

	AudioTabCollection->SetDataID(FName("AudioTabCollection"));
	AudioTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.MainMenu.Tab.Audio"));
	RegisteredOptionsTabCollections.Add(AudioTabCollection);
}


void UEMROptionsDataRegistry::InitVideoCollectionTab()
{
	UEMRListDataObjectCollection* VideoTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!VideoTabCollection) return;

	VideoTabCollection->SetDataID(FName("VideoTabCollection"));
	VideoTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.MainMenu.Tab.Video"));
	RegisteredOptionsTabCollections.Add(VideoTabCollection);
}


void UEMROptionsDataRegistry::InitControlCollectionTab()
{
	UEMRListDataObjectCollection* ControlTabCollection = NewObject<UEMRListDataObjectCollection>();
	if (!ControlTabCollection) return;

	ControlTabCollection->SetDataID(FName("ControlTabCollection"));
	ControlTabCollection->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.MainMenu.Tab.Control"));
	RegisteredOptionsTabCollections.Add(ControlTabCollection);
}
