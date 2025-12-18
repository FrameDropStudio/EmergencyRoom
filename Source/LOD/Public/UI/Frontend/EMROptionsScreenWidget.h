

#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/EMRActivatableWidgetBase.h"
#include "EMROptionsScreenWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMROptionsScreenWidget : public UEMRActivatableWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	
private:
	void OnResetBoundActionTriggered();
	void OnBackBoundActionTriggered();
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Options Screen", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle ResetAction;

	FUIActionBindingHandle ResetActionHandle;
	FUIActionBindingHandle BackActionHandle;
};
