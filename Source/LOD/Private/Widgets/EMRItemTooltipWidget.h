
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRItemTooltipWidget.generated.h"


class UEMRShopItemData;
class UTextBlock;
class UImage;

UCLASS()
class LOD_API UEMRItemTooltipWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetItemToolTip(const UEMRShopItemData* Item);
	void SetPrice(const float NewPrice);
	
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_ItemIcon;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_ItemTitle;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_ItemPrice;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_ItemDescription;
};
