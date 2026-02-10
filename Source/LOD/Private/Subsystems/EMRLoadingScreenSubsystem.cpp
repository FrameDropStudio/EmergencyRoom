


#include "Subsystems/EMRLoadingScreenSubsystem.h"

#include "LocalizationLibrary.h"
#include "Engine/GameInstance.h"
#include "PreLoadScreenManager.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/EMRLoadingScreenInterface.h"
#include "UI/Frontend/EMRLoadingScreenSettings.h"
#include "UI/Frontend/Utils/DebugHelper.h"


bool UEMRLoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UGameInstance* GameInstance = Cast<UGameInstance>(Outer);
	if (!GameInstance)
	{
		return false;
	}

	if (GameInstance->IsDedicatedServerInstance())
	{
		return false;
	}

	TArray<UClass*> FoundClasses;
	GetDerivedClasses(GetClass(), FoundClasses);

	return FoundClasses.IsEmpty();
}


void UEMRLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::OnMapPreloaded);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::OnMapPostLoaded);
}


void UEMRLoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	Super::Deinitialize();
}


UWorld* UEMRLoadingScreenSubsystem::GetTickableGameObjectWorld() const
{
	if (UGameInstance* OwningGameInstance = GetGameInstance())
	{
		return OwningGameInstance->GetWorld();
	}	
	
	return nullptr;
}


void UEMRLoadingScreenSubsystem::Tick(float DeltaTime)
{
	TryUpdateLoadingScreen();
}


ETickableTickType UEMRLoadingScreenSubsystem::GetTickableTickType() const
{
	if (IsTemplate())
	{
		return ETickableTickType::Never;
	}
	
	return ETickableTickType::Conditional;
}


bool UEMRLoadingScreenSubsystem::IsTickable() const
{
	return GetGameInstance() && GetGameInstance()->GetGameViewportClient();
}


TStatId UEMRLoadingScreenSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEMRLoadingScreenSubsystem, STATGROUP_Tickables);
}


void UEMRLoadingScreenSubsystem::OnMapPreloaded(const FWorldContext& WorldContext, const FString& MapName)
{
	if (WorldContext.OwningGameInstance != GetGameInstance())
	{
		return;
	}
	
	SetTickableTickType(ETickableTickType::Conditional);
	
	bIsCurrentlyLoadingMap = true;
	
	TryUpdateLoadingScreen();
}


void UEMRLoadingScreenSubsystem::OnMapPostLoaded(UWorld* LoadedWorld)
{
	if (LoadedWorld && LoadedWorld->GetGameInstance() == GetGameInstance())
	{
		bIsCurrentlyLoadingMap = false;
	}
}


void UEMRLoadingScreenSubsystem::TryUpdateLoadingScreen()
{
	if (IsPreloadScreenActive())
	{
		return;
	}
	
	if (ShouldShowLoadingScreen())
	{
		TryDisplayLoadingScreenIfNone();
		OnLoadingReasonUpdated.Broadcast(CurrentLoadingReason);
	}
	else
	{
		TryRemoveLoadingScreen();
		
		HoldLoadingScreeStartUpTime = -1.f;
		
		NotifyLoadingScreenVisibilityChanged(false);
		
		SetTickableTickType(ETickableTickType::Never);
	}
}


bool UEMRLoadingScreenSubsystem::IsPreloadScreenActive() const
{
	if (FPreLoadScreenManager* PreLoadScreenManager = FPreLoadScreenManager::Get())
	{
		return PreLoadScreenManager->HasValidActivePreLoadScreen();
	}
	
	return false;
}


bool UEMRLoadingScreenSubsystem::ShouldShowLoadingScreen()
{
	const UEMRLoadingScreenSettings* LoadingScreenSettings = GetDefault<UEMRLoadingScreenSettings>();
	
	if (GIsEditor && !LoadingScreenSettings->bShowLoadingScreenInEditor)
	{
		return false;
	}
	
	if (CheckTheNeedToShowLoadingScreen())
	{
		GetGameInstance()->GetGameViewportClient()->bDisableWorldRendering = true;
		
		return true;
	}
	
	CurrentLoadingReason = GetLocalizedText(UIStringTableId, "UI.LoadingScreen.Reason.WaitingTextureStreaming");
	
	// There's no need to show the loading screen. Allow the world to be render to our viewport.
	GetGameInstance()->GetGameViewportClient()->bDisableWorldRendering = false;
	
	const float CurrentTime = FPlatformTime::Seconds();
	
	if (HoldLoadingScreeStartUpTime < 0.f)
	{
		HoldLoadingScreeStartUpTime = CurrentTime;
	}
	
	const float ElapsedTime = CurrentTime - HoldLoadingScreeStartUpTime;
	
	if (ElapsedTime < LoadingScreenSettings->HoldLoadingScreenExtraSeconds)
	{
		return true;
	}
	
	return false;
}


bool UEMRLoadingScreenSubsystem::CheckTheNeedToShowLoadingScreen()
{
	if (bIsCurrentlyLoadingMap)
	{
		CurrentLoadingReason = GetLocalizedText(UIStringTableId, "UI.LoadingScreen.Reason.LoadingLevel");
		return true;
	}
	
	UWorld* OwningWorld = GetGameInstance()->GetWorld();
	
	if (!OwningWorld)
	{
		CurrentLoadingReason = GetLocalizedText(UIStringTableId, "UI.LoadingScreen.Reason.InitializingWorld");
		return true;
	}
	
	if (!OwningWorld->HasBegunPlay())
	{
		CurrentLoadingReason = GetLocalizedText(UIStringTableId, "UI.LoadingScreen.Reason.WorldHasNotBegunPlayYet");
		return true;
	}
	
	if (!OwningWorld->GetFirstPlayerController())
	{
		CurrentLoadingReason = GetLocalizedText(UIStringTableId, "UI.LoadingScreen.Reason.PlayerControllerNotValidYet");
		return true;
	}
	
	return false;
}


void UEMRLoadingScreenSubsystem::TryDisplayLoadingScreenIfNone()
{
	if (CachedCreatedLoadingScreenWidget.IsValid())
	{
		return;
	}	
	
	const UEMRLoadingScreenSettings* LoadingScreenSettings = GetDefault<UEMRLoadingScreenSettings>();
	
	TSubclassOf<UUserWidget> LoadingScreenWidgetClass = LoadingScreenSettings->GetLoadingScreenWidgetClassChecked();
	
	UUserWidget* CreatedWidget = UUserWidget::CreateWidgetInstance(*GetGameInstance(), LoadingScreenWidgetClass, NAME_None);
	
	check(CreatedWidget);
	CachedCreatedLoadingScreenWidget = CreatedWidget->TakeWidget();
	
	GetGameInstance()->GetGameViewportClient()->AddViewportWidgetContent(
		CachedCreatedLoadingScreenWidget.ToSharedRef(),
		1000);
	
	NotifyLoadingScreenVisibilityChanged(true);
}


void UEMRLoadingScreenSubsystem::TryRemoveLoadingScreen()
{
	if (!CachedCreatedLoadingScreenWidget.IsValid())
	{
		return;
	}
	
	GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(CachedCreatedLoadingScreenWidget.ToSharedRef());
	
	CachedCreatedLoadingScreenWidget.Reset();
}


void UEMRLoadingScreenSubsystem::NotifyLoadingScreenVisibilityChanged(bool bIsVisible)
{
	for (ULocalPlayer* ExistingLocalPlayer : GetGameInstance()->GetLocalPlayers())
	{
		if (!ExistingLocalPlayer)
		{
			continue;
		}
		
		if (APlayerController* PC = ExistingLocalPlayer->GetPlayerController(GetGameInstance()->GetWorld()))
		{
			if (PC->Implements<UEMRLoadingScreenInterface>())
			{
				if (bIsVisible)
				{
					IEMRLoadingScreenInterface::Execute_OnLoadingScreenActivated(PC);	
				}
				else
				{
					IEMRLoadingScreenInterface::Execute_OnLoadingScreenDeactivated(PC);
				}
			}
			
			if (APawn* OwningPawn = PC->GetPawn())
			{
				if (OwningPawn->Implements<UEMRLoadingScreenInterface>())
				{
					if (bIsVisible)
					{
						IEMRLoadingScreenInterface::Execute_OnLoadingScreenActivated(OwningPawn);	
					}
					else
					{
						IEMRLoadingScreenInterface::Execute_OnLoadingScreenDeactivated(OwningPawn);
					}
				}
			}
		}
	}
}
