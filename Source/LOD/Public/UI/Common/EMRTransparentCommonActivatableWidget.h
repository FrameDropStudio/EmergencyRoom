#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRTransparentCommonActivatableWidget.generated.h"

class UWidget;

DECLARE_MULTICAST_DELEGATE(FOnTransparentActivatableWidgetDeactivated);

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTransparentCommonActivatableWidget : public UEMRFrontendCommonActivatableWidgetBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "EMR|UI")
	void SetFocusTargetWidget(UWidget* InFocusTargetWidget);

	UFUNCTION(BlueprintCallable, Category = "EMR|UI")
	UWidget* GetFocusTargetWidget() const;

	FOnTransparentActivatableWidgetDeactivated OnTransparentWidgetDeactivated;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

private:
	UWidget* ResolvePreferredFocusWidget() const;
	void ApplyFocusToTarget();

	TWeakObjectPtr<UWidget> FocusTargetWidget;
};
