
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "EMRInventoryItemDragDropOp.generated.h"


class UEMRItemWidget;
class UEMRInventoryItemSlotWidget;

UCLASS()
class LOD_API UEMRInventoryItemDragDropOp : public UDragDropOperation
{
	GENERATED_BODY()

public:
	void SetDraggedItem(UEMRInventoryItemSlotWidget* DraggedItem);

private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TSubclassOf<UEMRItemWidget> DragVisualClass;
};
