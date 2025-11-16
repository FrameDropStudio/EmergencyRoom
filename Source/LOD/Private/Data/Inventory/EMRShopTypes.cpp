#include "EMRShopTypes.h"

#include "Data/Inventory/EMRShopItemData.h"

int32 UEMRShoppingCartPayload::ComputeTotalCost() const
{
        int32 TotalCost = 0;
        for (const FShoppingCartEntry& Entry : Entries)
        {
                if (!Entry.Item || Entry.Quantity <= 0)
                {
                        continue;
                }

                TotalCost += Entry.Item->GetItemPrice() * Entry.Quantity;
        }

        return TotalCost;
}
