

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
				UEMRUIManagerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEMRUIManagerSubsystem>();
				if (!Subsystem)
				{
					UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Failed to get UI manager subsystem from local player"));
				}
				return Subsystem;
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
	if (IsValid(CreatedPrimaryLayout))
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PrimaryLayout already created: %s"), *CreatedPrimaryLayout->GetName());
		return CreatedPrimaryLayout;
	}

	if (!InWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: InWidgetClass is null"));
		return nullptr;
	}

	ULocalPlayer* LP = GetLocalPlayer();
	UWorld* World = GetWorld();
	if (!LP || !World)
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: Missing LocalPlayer/World"));
		return nullptr;
	}

	APlayerController* PC = LP->GetPlayerController(World);
	if (!PC)
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: Missing PlayerController"));
		return nullptr;
	}

	UEMRCommonPrimaryLayoutWidget* CreatedWidget = CreateWidget<UEMRCommonPrimaryLayoutWidget>(PC, InWidgetClass);

	if (!InWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: InWidgetClass is null"));
		return nullptr;
	}

	// Vérifier que la classe est bien chargée
	if (!InWidgetClass->IsValidLowLevel())
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: InWidgetClass is not valid"));
		return nullptr;
	}

	// Vérifier l'héritage
	if (!InWidgetClass->IsChildOf(UEMRCommonPrimaryLayoutWidget::StaticClass()))
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: InWidgetClass does not inherit from UEMRCommonPrimaryLayoutWidget"));
		return nullptr;
	}

	UE_LOG(LogTemp, Warning, TEXT("CreatePrimaryLayoutWidget: Creating widget of class %s"), *InWidgetClass->GetName());
	
	if (!CreatedWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("CreatePrimaryLayoutWidget: CreateWidget failed"));
		return nullptr;
	}

	CreatedWidget->AddToViewport();
	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PrimaryLayout created and added to viewport: %s"), *CreatedWidget->GetName());

	CreatedPrimaryLayout = CreatedWidget;
	return CreatedPrimaryLayout;
}


void UEMRUIManagerSubsystem::RegisterCreatedPrimaryLayoutWidget(UEMRCommonPrimaryLayoutWidget* InCreatedWidget)
{
	check(InCreatedWidget);

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PrimaryLayout registered: %s"), *InCreatedWidget->GetName());
	CreatedPrimaryLayout = InCreatedWidget;
}


void UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag, TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> InSoftWidgetClass, TFunction<void(EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*)> AsyncPushStateCallback)
{
	check(!InSoftWidgetClass.IsNull());

	if (!CreatedPrimaryLayout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PushSoftWidgetToStackAsync called without a CreatedPrimaryLayout. StackTag=%s Class=%s"),
			*InWidgetStackTag.ToString(), *InSoftWidgetClass.ToSoftObjectPath().ToString());
	}

	UAssetManager::Get().GetStreamableManager().RequestAsyncLoad(
		InSoftWidgetClass.ToSoftObjectPath(),
		FStreamableDelegate::CreateLambda(
			[InSoftWidgetClass, this, InWidgetStackTag, AsyncPushStateCallback]()
			{
				UClass* LoadedWidgetClass = InSoftWidgetClass.Get();
				if (!LoadedWidgetClass)
				{
					UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Failed to load widget class for stack %s"),
						*InWidgetStackTag.ToString());
					return;
				}

				if (!CreatedPrimaryLayout)
				{
					UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Missing PrimaryLayout when pushing widget %s to stack %s"),
						*LoadedWidgetClass->GetName(), *InWidgetStackTag.ToString());
					return;
				}

				UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Loaded widget class: %s for stack %s"),
					*LoadedWidgetClass->GetName(), *InWidgetStackTag.ToString());

				UCommonActivatableWidgetContainerBase* FoundWidgetStack = CreatedPrimaryLayout->FindWidgetStackByTag(InWidgetStackTag);
				check(FoundWidgetStack);

				UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Found widget stack: %s"), *FoundWidgetStack->GetName());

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
