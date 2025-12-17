

#pragma once

#include "CoreMinimal.h"
#include "EMRActivatableWidgetBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EMRUISubsystem.generated.h"

class UEMRActivatableWidgetBase;
class UEMRPrimaryLayoutWidget;
struct FGameplayTag;

enum class EAsyncPushWidgetState : uint8
{
	OnCreatedBeforePush,
	AfterPush
};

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

	
private:
	UPROPERTY(Transient)
	UEMRPrimaryLayoutWidget* CreatedPrimaryLayout;
};
