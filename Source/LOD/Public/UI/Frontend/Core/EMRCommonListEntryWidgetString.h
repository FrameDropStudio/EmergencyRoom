

#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRCommonListEntryWidgetBase.h"
#include "EMRCommonListEntryWidgetString.generated.h"

class UEMRCommonRotator;
class UEMRCommonButtonBase;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonListEntryWidgetString : public UEMRCommonListEntryWidgetBase
{
	GENERATED_BODY()
	
private:
	//***** Bound Widgets *****//
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
	TObjectPtr<UEMRCommonButtonBase> CommonButton_PreviousOption;
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
	TObjectPtr<UEMRCommonButtonBase> CommonButton_NextOption;
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
	TObjectPtr<UEMRCommonRotator> CommonRotator_AvailableOptions;
	//***** Bound Widgets *****//
};
