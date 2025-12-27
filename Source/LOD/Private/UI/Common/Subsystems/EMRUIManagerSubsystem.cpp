

#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/AssetManager.h"
#include "GAS/EMRTags.h"
#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "UI/Frontend/Screens/EMRConfirmScreenWidget.h"
#include "UI/Frontend/Utils/EMRFrontendFunctionLibrary.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UEMRUIManagerSubsystem* UEMRUIManagerSubsystem::Get(const UObject* WorldContextObject)
{
	if (GEngine)
	{
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
		if (World)
		{
			if (ULocalPlayer* LocalPlayer = World->GetFirstLocalPlayerFromController())
			{
				return LocalPlayer->GetSubsystem<UEMRUIManagerSubsystem>();
			}
		}
	}

	return nullptr;
}

bool UEMRUIManagerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Outer);
	if (!LocalPlayer)
	{
		return false;
	}

	const UWorld* World = LocalPlayer->GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	TArray<UClass*> FoundClasses;
	GetDerivedClasses(GetClass(), FoundClasses);

	return FoundClasses.IsEmpty();
}

UEMRCommonPrimaryLayoutWidget* UEMRUIManagerSubsystem::CreatePrimaryLayoutWidget(TSubclassOf<UEMRCommonPrimaryLayoutWidget> InWidgetClass)
{
	if (CreatedPrimaryLayout)
	{
		return CreatedPrimaryLayout;
	}

	check(InWidgetClass);

	UEMRCommonPrimaryLayoutWidget* CreatedWidget = CreateWidget<UEMRCommonPrimaryLayoutWidget>(GetLocalPlayer(), InWidgetClass);
	check(CreatedWidget);

	CreatedWidget->AddToViewport();
	CreatedPrimaryLayout = CreatedWidget;

	return CreatedWidget;
}

void UEMRUIManagerSubsystem::RegisterCreatedPrimaryLayoutWidget(UEMRCommonPrimaryLayoutWidget* InCreatedWidget)
{
	check(InCreatedWidget);

	CreatedPrimaryLayout = InCreatedWidget;
}

void UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag, TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> InSoftWidgetClass, TFunction<void(EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*)> AsyncPushStateCallback)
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

				UEMRFrontendCommonActivatableWidgetBase* CreatedWidget = FoundWidgetStack->AddWidget<UEMRFrontendCommonActivatableWidgetBase>(
					LoadedWidgetClass,
					[AsyncPushStateCallback](UEMRFrontendCommonActivatableWidgetBase& CreatedWidgetInstance)
					{
						AsyncPushStateCallback(EAsyncPushWidgetState::OnCreatedBeforePush, &CreatedWidgetInstance);
					}
					);

				AsyncPushStateCallback(EAsyncPushWidgetState::AfterPush, CreatedWidget);
			}
			));
}

void UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync(EConfirmScreenType InScreenType, const FText& InScreenTitle, const FText& InScreenMessage, TFunction<void(EConfirmScreenButtonType)> ButtonClickedCallback)
{
	UConfirmScreenInfoObject* CreatedScreenInfoObject = nullptr;

	switch (InScreenType)
	{
		case EConfirmScreenType::Ok:
		CreatedScreenInfoObject = UConfirmScreenInfoObject::CreateOkScreen(InScreenTitle, InScreenMessage);
			break;

		case EConfirmScreenType::YesNo:
		CreatedScreenInfoObject = UConfirmScreenInfoObject::CreateYesNoScreen(InScreenTitle, InScreenMessage);
			break;

		case EConfirmScreenType::OkCancel:
		CreatedScreenInfoObject = UConfirmScreenInfoObject::CreateOkCancelScreen(InScreenTitle, InScreenMessage);
			break;

		case EConfirmScreenType::Unknown:
			break;

		default:
			break;
	}

	check(CreatedScreenInfoObject);

	PushSoftWidgetToStackAsync(
		EMRTags::UI::WidgetStack::Modal,
		UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(EMRTags::UI::Widgets::ConfirmScreen),
		[CreatedScreenInfoObject, ButtonClickedCallback](EAsyncPushWidgetState InPushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
		{
			if (InPushState == EAsyncPushWidgetState::OnCreatedBeforePush)
			{
				UEMRConfirmScreenWidget* CreatedConfirmScreen = CastChecked<UEMRConfirmScreenWidget>(PushedWidget);
				CreatedConfirmScreen->InitConfirmScreen(CreatedScreenInfoObject, ButtonClickedCallback);
			}
		});
}
