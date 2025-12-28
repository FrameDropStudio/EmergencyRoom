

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
			APlayerController* ContextPC = nullptr;
			if (const UUserWidget* UserWidget = Cast<UUserWidget>(WorldContextObject))
			{
				ContextPC = UserWidget->GetOwningPlayer();
			}
			else if (const APlayerController* AsPC = Cast<APlayerController>(WorldContextObject))
			{
				ContextPC = const_cast<APlayerController*>(AsPC);
			}

			ULocalPlayer* LocalPlayer = ContextPC ? ContextPC->GetLocalPlayer() : nullptr;
			if (!LocalPlayer)
			{
				LocalPlayer = World->GetFirstLocalPlayerFromController();
			}

			if (LocalPlayer)
			{
				UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] UIManager Get: LocalPlayer=%s World=%s"),
					*GetNameSafe(LocalPlayer),
					*GetNameSafe(World));
				UEMRUIManagerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEMRUIManagerSubsystem>();
				if (!Subsystem)
				{
					UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] UIManager Get failed: no subsystem on local player %s"), *GetNameSafe(LocalPlayer));
				}
				return Subsystem;
			}
			UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] UIManager Get failed: no LocalPlayer for World=%s"), *GetNameSafe(World));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] UIManager Get failed: no World from context."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] UIManager Get failed: GEngine is null."));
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

UEMRCommonPrimaryLayoutWidget* UEMRUIManagerSubsystem::EnsurePrimaryLayout(APlayerController* CurrentPC, TSubclassOf<UEMRCommonPrimaryLayoutWidget> InWidgetClass)
{
	const bool bHasExistingLayout = IsValid(CreatedPrimaryLayout);
	const bool bIsInViewport = bHasExistingLayout ? CreatedPrimaryLayout->IsInViewport() : false;
	const APlayerController* ExistingOwner = bHasExistingLayout ? CreatedPrimaryLayout->GetOwningPlayer() : nullptr;
	const ULocalPlayer* SubsystemLocalPlayer = GetLocalPlayer();
	const ULocalPlayer* CurrentPCLocalPlayer = CurrentPC ? CurrentPC->GetLocalPlayer() : nullptr;
	const UWorld* CurrentWorld = GetWorld();
	const ENetMode CurrentNetMode = CurrentWorld ? CurrentWorld->GetNetMode() : NM_Standalone;

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout - Existing=%s InViewport=%s OwningPlayer=%s CurrentPC=%s"),
		bHasExistingLayout ? *CreatedPrimaryLayout->GetName() : TEXT("None"),
		bIsInViewport ? TEXT("true") : TEXT("false"),
		*GetNameSafe(ExistingOwner),
		*GetNameSafe(CurrentPC));
	UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] EnsurePrimaryLayout called. InWidgetClass=%s CurrentPC=%s"),
		*GetNameSafe(InWidgetClass),
		*GetNameSafe(CurrentPC));
	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][InputTrace] EnsurePrimaryLayout locals: SubsystemLP=%s CurrentPCLP=%s NetMode=%d World=%s"),
		*GetNameSafe(SubsystemLocalPlayer),
		*GetNameSafe(CurrentPCLocalPlayer),
		static_cast<int32>(CurrentNetMode),
		*GetNameSafe(CurrentWorld));
	if (bHasExistingLayout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][InputTrace] EnsurePrimaryLayout existing layout owner: Layout=%s LayoutOwner=%s LayoutOwnerLP=%s"),
			*CreatedPrimaryLayout->GetName(),
			*GetNameSafe(ExistingOwner),
			*GetNameSafe(ExistingOwner ? ExistingOwner->GetLocalPlayer() : nullptr));
	}

	if (!CurrentPC)
	{
		UE_LOG(LogTemp, Error, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout: CurrentPC is null"));
		return CreatedPrimaryLayout;
	}

	if (!InWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout: InWidgetClass is null"));
		return CreatedPrimaryLayout;
	}

	const bool bNeedsRebuild = !bHasExistingLayout || !bIsInViewport || ExistingOwner != CurrentPC;
	if (!bNeedsRebuild)
	{
		return CreatedPrimaryLayout;
	}

	if (bHasExistingLayout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout rebuilding PrimaryLayout: %s"), *CreatedPrimaryLayout->GetName());
		CreatedPrimaryLayout->RemoveFromParent();
	}

	UEMRCommonPrimaryLayoutWidget* CreatedWidget = CreateWidget<UEMRCommonPrimaryLayoutWidget>(CurrentPC, InWidgetClass);
	if (!CreatedWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout: CreateWidget failed"));
		CreatedPrimaryLayout = nullptr;
		return nullptr;
	}

	CreatedWidget->AddToViewport();
	RegisterCreatedPrimaryLayoutWidget(CreatedWidget);

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] EnsurePrimaryLayout created and added to viewport: %s"), *CreatedWidget->GetName());
	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][InputTrace] EnsurePrimaryLayout created: Layout=%s Owner=%s OwnerLP=%s"),
		*CreatedWidget->GetName(),
		*GetNameSafe(CreatedWidget->GetOwningPlayer()),
		*GetNameSafe(CreatedWidget->GetOwningPlayer() ? CreatedWidget->GetOwningPlayer()->GetLocalPlayer() : nullptr));

	return CreatedPrimaryLayout;
}

void UEMRUIManagerSubsystem::RegisterCreatedPrimaryLayoutWidget(UEMRCommonPrimaryLayoutWidget* InCreatedWidget)
{
	check(InCreatedWidget);

	UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PrimaryLayout registered: %s"), *InCreatedWidget->GetName());
	CreatedPrimaryLayout = InCreatedWidget;
}


UEMRCommonPrimaryLayoutWidget* UEMRUIManagerSubsystem::GetPrimaryLayoutWidget() const
{
	return CreatedPrimaryLayout;
}


void UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag, TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> InSoftWidgetClass, TFunction<void(EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*)> AsyncPushStateCallback)
{
	check(!InSoftWidgetClass.IsNull());

	if (!CreatedPrimaryLayout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PushSoftWidgetToStackAsync called without a CreatedPrimaryLayout. StackTag=%s Class=%s"),
			*InWidgetStackTag.ToString(), *InSoftWidgetClass.ToSoftObjectPath().ToString());
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] PushSoftWidgetToStackAsync missing PrimaryLayout. StackTag=%s Class=%s"),
			*InWidgetStackTag.ToString(), *InSoftWidgetClass.ToSoftObjectPath().ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] PushSoftWidgetToStackAsync using PrimaryLayout=%s InViewport=%s OwningPlayer=%s StackTag=%s"),
			*CreatedPrimaryLayout->GetName(),
			CreatedPrimaryLayout->IsInViewport() ? TEXT("true") : TEXT("false"),
			*GetNameSafe(CreatedPrimaryLayout->GetOwningPlayer()),
			*InWidgetStackTag.ToString());
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][InputTrace] PushSoftWidgetToStackAsync layout info: Layout=%s LayoutOwner=%s LayoutOwnerLP=%s"),
			*CreatedPrimaryLayout->GetName(),
			*GetNameSafe(CreatedPrimaryLayout->GetOwningPlayer()),
			*GetNameSafe(CreatedPrimaryLayout->GetOwningPlayer() ? CreatedPrimaryLayout->GetOwningPlayer()->GetLocalPlayer() : nullptr));
		UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] PushSoftWidgetToStackAsync start. StackTag=%s Class=%s PrimaryLayout=%s"),
			*InWidgetStackTag.ToString(),
			*InSoftWidgetClass.ToSoftObjectPath().ToString(),
			*CreatedPrimaryLayout->GetName());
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
				if (!FoundWidgetStack)
				{
					UE_LOG(LogTemp, Error, TEXT("[EMRUI][UIManager] Missing widget stack container for tag %s on PrimaryLayout %s"),
						*InWidgetStackTag.ToString(),
						*CreatedPrimaryLayout->GetName());
					return;
				}

				UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Found widget stack: %s"), *FoundWidgetStack->GetName());

				APlayerController* LayoutOwner = CreatedPrimaryLayout ? CreatedPrimaryLayout->GetOwningPlayer() : nullptr;
				UEMRFrontendCommonActivatableWidgetBase* CreatedWidget = FoundWidgetStack->AddWidget<UEMRFrontendCommonActivatableWidgetBase>(
					LoadedWidgetClass,
					[AsyncPushStateCallback, LayoutOwner](UEMRFrontendCommonActivatableWidgetBase& CreatedWidgetInstance)
					{
						if (LayoutOwner)
						{
							CreatedWidgetInstance.SetOwningPlayer(LayoutOwner);
						}
						AsyncPushStateCallback(EAsyncPushWidgetState::OnCreatedBeforePush, &CreatedWidgetInstance);
					}
					);

				UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] Push result for stack %s: %s"),
					*InWidgetStackTag.ToString(),
					CreatedWidget ? *CreatedWidget->GetName() : TEXT("None"));
				if (CreatedWidget)
				{
					UE_LOG(LogTemp, Warning, TEXT("[EMRUI][InputTrace] PushSoftWidgetToStackAsync created widget owner: Widget=%s Owner=%s OwnerLP=%s"),
						*CreatedWidget->GetName(),
						*GetNameSafe(CreatedWidget->GetOwningPlayer()),
						*GetNameSafe(CreatedWidget->GetOwningPlayer() ? CreatedWidget->GetOwningPlayer()->GetLocalPlayer() : nullptr));
				}

				AsyncPushStateCallback(EAsyncPushWidgetState::AfterPush, CreatedWidget);
			}
			));
}

void UEMRUIManagerSubsystem::RemoveWidgetFromStack(const FGameplayTag& InWidgetStackTag, UEMRFrontendCommonActivatableWidgetBase* WidgetToRemove)
{
	if (!WidgetToRemove)
	{
		return;
	}

	if (!CreatedPrimaryLayout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] RemoveWidgetFromStack called without a CreatedPrimaryLayout. StackTag=%s Widget=%s"),
			*InWidgetStackTag.ToString(),
			*WidgetToRemove->GetName());
		return;
	}

	UCommonActivatableWidgetContainerBase* FoundWidgetStack = CreatedPrimaryLayout->FindWidgetStackByTag(InWidgetStackTag);
	if (!FoundWidgetStack)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][UIManager] RemoveWidgetFromStack missing widget stack for tag %s"), *InWidgetStackTag.ToString());
		return;
	}
	
	WidgetToRemove->DeactivateWidget();
	FoundWidgetStack->RemoveWidget(*WidgetToRemove);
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
