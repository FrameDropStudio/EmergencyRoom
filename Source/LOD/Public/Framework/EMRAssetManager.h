#pragma once

#include "CoreMinimal.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Data/Config/EMRSubsystemConfig.h"
#include "Engine/AssetManager.h"

#include "EMRAssetManager.generated.h"


class UEMREconomySystemGenerics;
class UEMRPlayerSystemGenerics;
class UEMRPatientSystemGenerics;
class UEMRPatientData;
struct FItemCollection;
class UEMRShopItemData;
class UEMRSubsystemConfig;

UCLASS()
class LOD_API UEMRAssetManager : public UAssetManager
{
	GENERATED_BODY()

	
	/*******************************************/
	/******************PLAYER*******************/
	/*******************************************/

public:
	static UEMRAssetManager& Get();
	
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
	

	/*******************************************/
	/******************ITEMS********************/
	/*******************************************/


public:
	void LoadShopItems(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedShopItems(TArray<const UEMRShopItemData*>& OutLoadedShopItems);
	
	void OnShopItemsLoadFinished(FStreamableDelegate Callback);
	
private:

	
	/*******************************************/
	/******************ECONOMY******************/
	/*******************************************/

public:
	void LoadEconomySystemGenerics(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedEconomySystemGenerics(TArray<const UEMREconomySystemGenerics*>& OutLoadedEconomySystemGenerics);

	
private:
	void OnEconomySystemGenericsLoadFinished(FStreamableDelegate Callback);

	UPROPERTY()
	TArray<const UEMREconomySystemGenerics*> LoadedEconomySystemGenerics;
	
	
	/*******************************************/
	/******************SUBSYSTEM****************/
	/*******************************************/

public:
	void LoadSubsystemConfig(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedSubsystemConfig(TArray<const UEMRSubsystemConfig*>& OutLoadedSubsystemConfig);
	
private:
	void OnSubsystemConfigLoadFinished(FStreamableDelegate Callback);

};
