// 

#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRCommonActivatableWidgetBase.h"
#include "EMRKeyRemapScreenWidget.generated.h"

class UCommonRichTextBlock;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRKeyRemapScreenWidget : public UEMRCommonActivatableWidgetBase
{
	GENERATED_BODY()
	
public:
	
protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	
private:
	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonRichTextBlock> CommonRichTextBlock_RemapMessage;
	//***** Bound Widgets *****//
	
};
