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
	UEMREconomySystemGenerics* GetEconomySystemGenerics() const { return EconomySystemGenerics; }
	void LoadEconomySystemGenerics(const FStreamableDelegate& LoadFinishedCallback);
	
private:
	void OnEconomySystemGenericsLoadFinished(FStreamableDelegate Callback);
	
	UPROPERTY()
	TObjectPtr<UEMREconomySystemGenerics> EconomySystemGenerics = nullptr;

	/*******************************************/
	/******************SUBSYSTEM****************/
	/*******************************************/

public:
	UEMRSubsystemConfig* GetSubsystemConfig() const { return SubsystemConfig; }
	void LoadSubsystemConfig(const FStreamableDelegate& LoadFinishedCallback);
	bool CollectLoadedSubsystemConfig(TArray<const UEMRSubsystemConfig*>& OutLoadedSubsystemConfig);
	
private:
	void OnSubsystemConfigLoadFinished(FStreamableDelegate Callback);
	
	UPROPERTY()
	TObjectPtr<UEMRSubsystemConfig> SubsystemConfig = nullptr;
};
