#pragma once

#include "CoreMinimal.h"
#include "EMRShopItemData.h"
#include "EMRShopTypes.generated.h"

class UEMRShopItemData;

USTRUCT(BlueprintType)
struct FShoppingCartEntry
{
        GENERATED_BODY()

        UPROPERTY()
        TObjectPtr<UEMRShopItemData> Item = nullptr;

        UPROPERTY()
        int32 Quantity = 1;

        int32 GetTotalPrice() const
        {
        	return Item ? Item->GetItemPrice() * Quantity : 0;
        }
};


UCLASS()
class UEMRShoppingCartPayload : public UObject
{
        GENERATED_BODY()

public:
        void SetEntries(const TArray<FShoppingCartEntry>& InEntries)
        {
        	Entries = InEntries;
        }

        const TArray<FShoppingCartEntry>& GetEntries() const
        {
        	return Entries;
        }

        int32 ComputeTotalCost() const;

private:
        UPROPERTY()
        TArray<FShoppingCartEntry> Entries;
};
