#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "EMRShoppingCartEntryWidget.generated.h"

class UTextBlock;
class UButton;

UCLASS()
class LOD_API UEMRShoppingCartEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

private:
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_ItemName;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_Quantity;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_TotalPrice;

	UPROPERTY(meta = (BindWidget))
	UButton* Button_Remove;

	UFUNCTION()
	void OnRemoveClicked();
};
