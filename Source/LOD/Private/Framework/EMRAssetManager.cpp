
#include "EMRAssetManager.h"

#include "Data/EMREconomySystemGenerics.h"
#include "Data/EMRPlayerSystemGenerics.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Data/Patient/EMRPatientData.h"
#include "Data/Patient/EMRPatientSystemGenerics.h"


UEMRAssetManager& UEMRAssetManager::Get()
{
	UEMRAssetManager* Singleton = Cast<UEMRAssetManager>(GEngine->AssetManager.Get());
	if (Singleton)
	{
		return *Singleton;
	}

	UE_LOG(LogLoad, Fatal, TEXT("Asset Manager needs to be of type UEMRAssetManager"))
	return (*NewObject<UEMRAssetManager>());
}


void UEMRAssetManager::LoadPlayerSystemGenerics(const FStreamableDelegate& LoadFinishedCallback)
{
	LoadPrimaryAssetsWithType(
	UEMRPlayerSystemGenerics::GetPlayerSystemGenericsAssetType(),
	TArray<FName>(),
	FStreamableDelegate::CreateUObject(this, &UEMRAssetManager::OnPlayerSystemGenericsLoadFinished, LoadFinishedCallback)
);
}


void UEMRAssetManager::OnPlayerSystemGenericsLoadFinished(FStreamableDelegate Callback)
{
	TArray<UObject*> LoadedObjects;
	const bool bIsLoaded = GetPrimaryAssetObjectList(UEMRPlayerSystemGenerics::GetPlayerSystemGenericsAssetType(), LoadedObjects);

	if (bIsLoaded && LoadedObjects.Num() > 0)
	{
		PlayerSystemGenerics = Cast<UEMRPlayerSystemGenerics>(LoadedObjects[0]);
	}

	if (!PlayerSystemGenerics)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load PlayerSystemGenerics!"));
	}

	Callback.ExecuteIfBound();
}




/*******************************************/
/******************PATIENTS*****************/
/*******************************************/


void UEMRAssetManager::LoadPatients(const FStreamableDelegate& LoadFinishedCallback)
{
	LoadPrimaryAssetsWithType(
	UEMRPatientData::GetPatientAssetType(), 
	TArray<FName>(), 
	FStreamableDelegate::CreateUObject(this, &UEMRAssetManager::OnPatientsLoadFinished, LoadFinishedCallback)
);
}


void UEMRAssetManager::OnPatientsLoadFinished(FStreamableDelegate Callback)
{
	CollectLoadedPatients(LoadedPatients);
	Callback.ExecuteIfBound();
}


bool UEMRAssetManager::CollectLoadedPatients(TArray<const UEMRPatientData*>& OutLoadedPatients)
{
	TArray<UObject*> LoadedObjects;
	const bool bIsLoaded = GetPrimaryAssetObjectList(UEMRPatientData::GetPatientAssetType(), LoadedObjects);

	if (bIsLoaded)
	{
		for (UObject* ObjectLoaded : LoadedObjects)
		{
			OutLoadedPatients.Add(Cast<UEMRPatientData>(ObjectLoaded));
		}
	}

	return bIsLoaded;
}


const UEMRPatientData* UEMRAssetManager::GetRandomPatient() const
{
	if (LoadedPatients.Num() == 0)
	{
		return nullptr;
	}

	const int32 RandomIndex = FMath::RandRange(0, LoadedPatients.Num() - 1);
	return LoadedPatients[RandomIndex];
}


const UEMRPatientData* UEMRAssetManager::GetRandomPatientWithPathology(const FGameplayTag& PathologyTag) const
{
	if (LoadedPatients.Num() == 0 || !PathologyTag.IsValid())
	{
		return nullptr;
	}


	TArray<const UEMRPatientData*> FilteredPatients;
	for (const UEMRPatientData* Patient : LoadedPatients)
	{
		if (Patient && Patient->GetPathologies().HasTagExact(PathologyTag))
		{
			FilteredPatients.Add(Patient);
		}
	}

	
	if (FilteredPatients.Num() == 0)
	{
		return nullptr;
	}
	
	const int32 RandomIndex = FMath::RandRange(0, FilteredPatients.Num() - 1);
	return FilteredPatients[RandomIndex];
}


void UEMRAssetManager::LoadPatientSystemGenerics(const FStreamableDelegate& LoadFinishedCallback)
{
	LoadPrimaryAssetsWithType(
	UEMRPatientSystemGenerics::GetPatientSystemGenericsAssetType(),
	TArray<FName>(),
	FStreamableDelegate::CreateUObject(this, &UEMRAssetManager::OnPatientSystemGenericsLoadFinished, LoadFinishedCallback)
	);
}


void UEMRAssetManager::OnPatientSystemGenericsLoadFinished(FStreamableDelegate Callback)
{
	TArray<UObject*> LoadedObjects;
	const bool bIsLoaded = GetPrimaryAssetObjectList(UEMRPatientSystemGenerics::GetPatientSystemGenericsAssetType(), LoadedObjects);

	if (bIsLoaded && LoadedObjects.Num() > 0)
	{
		PatientSystemGenerics = Cast<UEMRPatientSystemGenerics>(LoadedObjects[0]);
	}

	if (!PatientSystemGenerics)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load PatientSystemGenerics!"));
	}

	Callback.ExecuteIfBound();
}




/*******************************************/
/********************ITEMS******************/
/*******************************************/


void UEMRAssetManager::LoadShopItems(const FStreamableDelegate& LoadFinishedCallback)
{
	LoadPrimaryAssetsWithType(UEMRShopItemData::GetShopItemAssetType(), TArray<FName>(), FStreamableDelegate::CreateUObject(this, &UEMRAssetManager::OnShopItemsLoadFinished, LoadFinishedCallback));
}



bool UEMRAssetManager::CollectLoadedShopItems(TArray<const UEMRShopItemData*>& OutLoadedShopItems)
{
	TArray<UObject*> LoadedObjects;
	const bool bIsLoaded = GetPrimaryAssetObjectList(UEMRShopItemData::GetShopItemAssetType(), LoadedObjects);

	if (bIsLoaded)
	{
		for (UObject* ObjectLoaded : LoadedObjects)
		{
			OutLoadedShopItems.Add(Cast<UEMRShopItemData>(ObjectLoaded));
		}
	}

	return bIsLoaded;
}


const FItemCollection* UEMRAssetManager::GetCombinationForItem(const UEMRShopItemData* Item) const
{
	if (!Item) return nullptr;
	
	return ItemCombinationMap.Find(Item);
}


const FItemCollection* UEMRAssetManager::GetIngredientForItem(const UEMRShopItemData* Item) const
{
	if (!Item) return nullptr;
	
	return ItemIngredientMap.Find(Item);
}


void UEMRAssetManager::OnShopItemsLoadFinished(FStreamableDelegate Callback)
{
	Callback.ExecuteIfBound();
	BuildItemMaps();
}



void UEMRAssetManager::BuildItemMaps()
{
	TArray<const UEMRShopItemData*> LoadedShopItems;
	if (CollectLoadedShopItems(LoadedShopItems))
	{
		for (const UEMRShopItemData* Item : LoadedShopItems)
		{
			if (Item->GetIngredientItems().Num() == 0)
			{
				continue;
			}

			TArray<const UEMRShopItemData*> ItemIngredients;
			for (const TSoftObjectPtr<UEMRShopItemData>& Ingredient : Item->GetIngredientItems())
			{
				const UEMRShopItemData* IngredientItem = Ingredient.LoadSynchronous();
				
				ItemIngredients.Add(IngredientItem);
				AddToCombinationMap(IngredientItem, Item);
			}

			ItemIngredientMap.Add(Item, FItemCollection{ItemIngredients});
		}
	}
}



void UEMRAssetManager::AddToCombinationMap(const UEMRShopItemData* Ingredient, const UEMRShopItemData* CombinationItem)
{
	
	FItemCollection* Combinations = ItemCombinationMap.Find(Ingredient);

	if (Combinations)
	{
		if (!Combinations->Contains(CombinationItem))
		{
			Combinations->AddItem(CombinationItem);
		}	
	}
	else
	{
		ItemCombinationMap.Add(Ingredient, FItemCollection{TArray<const UEMRShopItemData*>{CombinationItem}});
	}
}




/*******************************************/
/******************ECONOMY******************/
/*******************************************/


void UEMRAssetManager::LoadEconomySystemGenerics(const FStreamableDelegate& LoadFinishedCallback)
{
	LoadPrimaryAssetsWithType(
		UEMREconomySystemGenerics::GetEconomySystemGenericsAssetType(),
		TArray<FName>(),
		FStreamableDelegate::CreateUObject(this, &UEMRAssetManager::OnEconomySystemGenericsLoadFinished, LoadFinishedCallback)
		);
}


void UEMRAssetManager::OnEconomySystemGenericsLoadFinished(FStreamableDelegate Callback)
{
	TArray<UObject*> LoadedObjects;
	const bool bIsLoaded = GetPrimaryAssetObjectList(UEMREconomySystemGenerics::GetEconomySystemGenericsAssetType(), LoadedObjects);

	if (bIsLoaded && LoadedObjects.Num() > 0)
	{
		EconomySystemGenerics = Cast<UEMREconomySystemGenerics>(LoadedObjects[0]);
	}

	if (!EconomySystemGenerics)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load EconomySystemGenerics!"));
	}

	Callback.ExecuteIfBound();
}


