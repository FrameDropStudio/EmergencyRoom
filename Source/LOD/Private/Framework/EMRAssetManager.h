
#pragma once

#include "CoreMinimal.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Engine/AssetManager.h"

#include "EMRAssetManager.generated.h"


class UEMREconomySystemGenerics;
class UEMRPlayerSystemGenerics;
class UEMRPatientSystemGenerics;
class UEMRPatientData;
struct FItemCollection;
class UEMRShopItemData;

UCLASS()
class LOD_API UEMRAssetManager : public UAssetManager
{
	GENERATED_BODY()

	
	/*******************************************/
	/******************PLAYER*******************/
	/*******************************************/

public:
	static UEMRAssetManager& Get();
	
	UEMRPlayerSystemGenerics* GetPlayerSystemGenerics() const { return PlayerSystemGenerics; }
	void LoadPlayerSystemGenerics(const FStreamableDelegate& LoadFinishedCallback);
	
private:
	void OnPlayerSystemGenericsLoadFinished(FStreamableDelegate Callback);
	
	UPROPERTY()
	TObjectPtr<UEMRPlayerSystemGenerics> PlayerSystemGenerics = nullptr;

	

	
	/*******************************************/
	/******************PATIENTS*****************/
	/*******************************************/

public:
	void LoadPatients(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedPatients(TArray<const UEMRPatientData*>& OutLoadedPatients);
	const UEMRPatientData* GetRandomPatient() const;
	const UEMRPatientData* GetRandomPatientWithPathology(const FGameplayTag& PathologyTag) const;

	UEMRPatientSystemGenerics* GetPatientSystemGenerics() const { return PatientSystemGenerics; }
	void LoadPatientSystemGenerics(const FStreamableDelegate& LoadFinishedCallback);
	
private:
	void OnPatientsLoadFinished(FStreamableDelegate Callback);
	void OnPatientSystemGenericsLoadFinished(FStreamableDelegate Callback);
	
	UPROPERTY()
	TArray<const UEMRPatientData*> LoadedPatients;
	
	UPROPERTY()
	TObjectPtr<UEMRPatientSystemGenerics> PatientSystemGenerics;



	/*******************************************/
	/******************ITEMS********************/
	/*******************************************/


public:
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
	/******************ECONOMY******************/
	/*******************************************/

public:
	UEMREconomySystemGenerics* GetEconomySystemGenerics() const { return EconomySystemGenerics; }
	void LoadEconomySystemGenerics(const FStreamableDelegate& LoadFinishedCallback);
	
private:
	void OnEconomySystemGenericsLoadFinished(FStreamableDelegate Callback);
	
	UPROPERTY()
	TObjectPtr<UEMREconomySystemGenerics> EconomySystemGenerics = nullptr;
};
