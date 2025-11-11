
#include "EMRAssetManager.h"

#include "Data/EMREconomySystemGenerics.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Data/Patient/EMRPatientData.h"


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


