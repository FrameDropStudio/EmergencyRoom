
#pragma once

#include "CoreMinimal.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Engine/AssetManager.h"
#include "EMRAssetManager.generated.h"


class UEMRPatientData;
struct FItemCollection;
class UEMRShopItemData;

UCLASS()
class LOD_API UEMRAssetManager : public UAssetManager
{
	GENERATED_BODY()


public:
	static UEMRAssetManager& Get();

	/*******************************************/
	/******************ITEMS********************/
	/*******************************************/
	
	void LoadShopItems(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedShopItems(TArray<const UEMRShopItemData*>& OutLoadedShopItems);

	const FItemCollection* GetCombinationForItem(const UEMRShopItemData* Item) const;
	const FItemCollection* GetIngredientForItem(const UEMRShopItemData* Item) const;

private:
	void OnShopItemsLoadFinished(FStreamableDelegate Callback);
	void BuildItemMaps();
	void AddToCombinationMap(const UEMRShopItemData* Ingredient, const UEMRShopItemData* CombinationItem);

	UPROPERTY()
	TMap<const UEMRShopItemData*, FItemCollection> ItemCombinationMap;

	UPROPERTY()
	TMap<const UEMRShopItemData*, FItemCollection> ItemIngredientMap;



	/*******************************************/
	/******************PATIENTS*****************/
	/*******************************************/

public:
	void LoadPatients(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedPatients(TArray<const UEMRPatientData*>& OutLoadedPatients);
    

	const UEMRPatientData* GetRandomPatient() const;

	const UEMRPatientData* GetRandomPatientWithPathology(const FGameplayTag& PathologyTag) const;

private:
	void OnPatientsLoadFinished(FStreamableDelegate Callback);
    
	UPROPERTY()
	TArray<const UEMRPatientData*> LoadedPatients;
};
