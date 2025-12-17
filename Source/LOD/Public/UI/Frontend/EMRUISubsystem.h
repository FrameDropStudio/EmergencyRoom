

#pragma once

#include "CoreMinimal.h"
#include "EMRActivatableWidgetBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EMRUISubsystem.generated.h"

class UEMRCommonButtonBase;
class UEMRActivatableWidgetBase;
class UEMRPrimaryLayoutWidget;
struct FGameplayTag;

enum class EAsyncPushWidgetState : uint8
{
	OnCreatedBeforePush,
	AfterPush
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnButtonDescriptionTextUpdatedDelegate, UEMRCommonButtonBase*, BroadcastingButton, FText, DescriptionText);
/**
 * 
 */
UCLASS()
class LOD_API UEMRUISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UEMRUISubsystem* Get(const UObject* WorldContextObject);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	UFUNCTION(BlueprintCallable)
	void RegisterCreatedPrimaryLayoutWidget(UEMRPrimaryLayoutWidget* InCreatedWidget);

	void PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag, TSoftClassPtr<UEMRActivatableWidgetBase> InSoftWidgetClass, TFunction<void(EAsyncPushWidgetState, UEMRActivatableWidgetBase*)> AsyncPushStateCallback);

	UPROPERTY(BlueprintAssignable)
	FOnButtonDescriptionTextUpdatedDelegate OnButtonDescriptionTextUpdated;
	
private:
	UPROPERTY(Transient)
	UEMRPrimaryLayoutWidget* CreatedPrimaryLayout;
};
