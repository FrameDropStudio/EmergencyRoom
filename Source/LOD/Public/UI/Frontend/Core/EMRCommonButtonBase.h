

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "EMRCommonButtonBase.generated.h"

class UCommonTextBlock;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonButtonBase : public UCommonButtonBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	void SetButtonText(FText InText);
	
	UFUNCTION(BlueprintCallable)
	FText GetButtonDisplayText() const;
private:
	virtual void NativePreConstruct() override;

	virtual void NativeOnCurrentTextStyleChanged() override;

	virtual void NativeOnHovered() override;
	virtual void NativeOnUnhovered() override;
	
	//*** Bound Widgets ***//
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_ButtonText;
	//*** Bound Widgets ***//

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Button", meta = (AllowPrivateAccess = true))
	FText ButtonDisplayText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Button", meta = (AllowPrivateAccess = true))
	FText ButtonDescriptionText;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Button", meta = (AllowPrivateAccess = true))
	bool bUseUpperCaseForButtonText = false;
};
