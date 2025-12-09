#pragma once

#include "CoreMinimal.h"
#include "EMRItemData.h"
#include "EMRShopTypes.generated.h"

class UEMRItemData;

USTRUCT(BlueprintType)
struct FShoppingCartEntry
{
    GENERATED_BODY()

    UPROPERTY()
    TObjectPtr<UEMRItemData> Item = nullptr;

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
