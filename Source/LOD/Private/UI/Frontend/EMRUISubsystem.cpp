


#include "UI/Frontend/EMRUISubsystem.h"

#include "Engine/AssetManager.h"
#include "UI/Frontend/DebugHelper.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "UI/Frontend/EMRActivatableWidgetBase.h"
#include "UI/Frontend/EMRPrimaryLayoutWidget.h"


UEMRUISubsystem* UEMRUISubsystem::Get(const UObject* WorldContextObject)
{
	if (GEngine)
	{
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);

		if (World)
		{
			return UGameInstance::GetSubsystem<UEMRUISubsystem>(World->GetGameInstance());
		}

		return nullptr;
	}

	return nullptr;
}


bool UEMRUISubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance())
	{
		TArray<UClass*> FoundClasses;
		GetDerivedClasses(GetClass(), FoundClasses);

		return FoundClasses.IsEmpty();
	}
	
	return false;
}


void UEMRUISubsystem::RegisterCreatedPrimaryLayoutWidget(UEMRPrimaryLayoutWidget* InCreatedWidget)
{
	check(InCreatedWidget);
	
	CreatedPrimaryLayout = InCreatedWidget;

	Debug::Print(TEXT("Primary Layout Widget registered"));
}


void UEMRUISubsystem::PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag, TSoftClassPtr<UEMRActivatableWidgetBase> InSoftWidgetClass, TFunction<void(EAsyncPushWidgetState, UEMRActivatableWidgetBase*)> AsyncPushStateCallback)
{
	check(!InSoftWidgetClass.IsNull());

	UAssetManager::Get().GetStreamableManager().RequestAsyncLoad(
		InSoftWidgetClass.ToSoftObjectPath(),
		FStreamableDelegate::CreateLambda(
			[InSoftWidgetClass, this, InWidgetStackTag, AsyncPushStateCallback]()
			{
				UClass* LoadedWidgetClass = InSoftWidgetClass.Get();
				check(LoadedWidgetClass && CreatedPrimaryLayout);

				UCommonActivatableWidgetContainerBase* FoundWidgetStack = CreatedPrimaryLayout->FindWidgetStackByTag(InWidgetStackTag);
				check(FoundWidgetStack);

				UEMRActivatableWidgetBase* CreatedWidget = FoundWidgetStack->AddWidget<UEMRActivatableWidgetBase>(
					LoadedWidgetClass,
					[AsyncPushStateCallback](UEMRActivatableWidgetBase& CreatedWidgetInstance)
					{
						AsyncPushStateCallback(EAsyncPushWidgetState::OnCreatedBeforePush, &CreatedWidgetInstance);
					}
					);

				AsyncPushStateCallback(EAsyncPushWidgetState::AfterPush, CreatedWidget);
			}
			));
}
