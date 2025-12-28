#include "UI/Hub/DEPRECATEDEMRHubNightShiftSelectionWidget.h"

#include "Components/Button.h"
#include "Components/ListView.h"
#include "Components/TextBlock.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRNightShiftGameState.h"
#include "TimerManager.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "UI/Hub/DEPRECATEDEMRHubNightShiftEntryWidget.h"
#include "Characters/Player/EMRPlayerController.h"


void UDEPRECATEDEMRHubNightShiftSelectionWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (ListView_NightShifts)
    {
        ListView_NightShifts->OnItemSelectionChanged().RemoveAll(this);
        ListView_NightShifts->OnItemSelectionChanged().AddUObject(this, &ThisClass::HandleSelectionChanged);
    }

    if (Button_Confirm)
    {
        Button_Confirm->OnClicked.RemoveAll(this);
        Button_Confirm->OnClicked.AddDynamic(this, &ThisClass::OnConfirmClicked);
    }
	

    RefreshNightShifts();
    BindToGameStateUpdates();
}

void UDEPRECATEDEMRHubNightShiftSelectionWidget::NativeDestruct()
{
    if (ListView_NightShifts)
    {
        ListView_NightShifts->OnItemSelectionChanged().RemoveAll(this);
    }

    if (Button_Confirm)
    {
        Button_Confirm->OnClicked.RemoveAll(this);
    }

    UnbindFromGameStateUpdates();

    Super::NativeDestruct();
}

void UDEPRECATEDEMRHubNightShiftSelectionWidget::RefreshNightShifts()
{
    if (!ListView_NightShifts)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftSelection] RefreshNightShifts - ListView is null!"));
        return;
    }
	
    ListView_NightShifts->ClearListItems();

    bool bHasProgression = false;
    TArray<UEMRHubNightShiftEntryObject*> Entries;

    // Prefer the replicated GameState data for UI on both clients and listen servers.
    BuildEntriesFromGameState(Entries, bHasProgression);


    // Fall back to the cached subsystem data only if we couldn't read from the GameState yet.
    if (Entries.Num() == 0)
    {
        BuildEntriesFromSubsystem(Entries, bHasProgression);
        UE_LOG(LogTemp, Log, TEXT("[NightShiftSelection] Entries from Subsystem: %d"), Entries.Num());
    }

    for (UEMRHubNightShiftEntryObject* Entry : Entries)
    {
        ListView_NightShifts->AddItem(Entry);
    }


    SelectedNightShift = nullptr;
    SelectedOfferIndex = INDEX_NONE;
    UpdateMetadataDisplay(nullptr);
    UpdateConfirmState(false);
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::BuildEntriesFromSubsystem(TArray<UEMRHubNightShiftEntryObject*>& OutEntries, bool& bOutHasProgression)
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    UEMRRunProgressionSubsystem* ProgressionSubsystem = World->GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>();
    if (!ProgressionSubsystem)
    {
        return;
    }

    bOutHasProgression = ProgressionSubsystem->HasCachedState();

    TArray<UEMRNightShiftDefinition*> CachedNightShifts;
    ProgressionSubsystem->GetCachedNextNightShifts(CachedNightShifts);

    for (int32 Index = 0; Index < CachedNightShifts.Num(); ++Index)
    {
        UEMRNightShiftDefinition* Definition = CachedNightShifts[Index];
        if (!Definition)
        {
            continue;
        }

        UEMRHubNightShiftEntryObject* EntryObject = NewObject<UEMRHubNightShiftEntryObject>(this);
        EntryObject->Init(Definition, bOutHasProgression, Index);
        OutEntries.Add(EntryObject);
    }
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::BuildEntriesFromGameState(TArray<UEMRHubNightShiftEntryObject*>& OutEntries, bool bSubsystemHasProgression)
{
    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* RunGS = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftSelection] BuildEntriesFromGameState - No NightShiftGameState found!"));
        return;
    }
	

    if (const UGameInstance* GameInstance = World->GetGameInstance())
    {
        if (const UEMRRunProgressionSubsystem* ProgressionSubsystem = GameInstance->GetSubsystem<UEMRRunProgressionSubsystem>())
        {
            bSubsystemHasProgression = ProgressionSubsystem->HasCachedState();
        }
    }

    const TArray<UEMRNightShiftDefinition*>& AvailableNightShifts = RunGS->GetAvailableNextNightShifts();


    for (int32 Index = 0; Index < AvailableNightShifts.Num(); ++Index)
    {
        UEMRNightShiftDefinition* Definition = AvailableNightShifts[Index];
        if (!Definition)
        {
            UE_LOG(LogTemp, Warning, TEXT("[NightShiftSelection] BuildEntriesFromGameState - NightShift at index %d is null!"), Index);
            continue;
        }
    	
        const bool bUnlocked = bSubsystemHasProgression || RunGS->GetRunPhase() == EER_RunPhase::Hub;

        UEMRHubNightShiftEntryObject* EntryObject = NewObject<UEMRHubNightShiftEntryObject>(this);
        EntryObject->Init(Definition, bUnlocked, Index);
        OutEntries.Add(EntryObject);
    }
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::HandleSelectionChanged(UObject* SelectedItem)
{
    UpdateSelectionFromItem(SelectedItem);
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::UpdateSelectionFromItem(UObject* SelectedItem)
{
    UEMRHubNightShiftEntryObject* EntryObject = Cast<UEMRHubNightShiftEntryObject>(SelectedItem);
    const bool bIsUnlockedSelection = EntryObject && EntryObject->bUnlocked;

    SelectedNightShift = bIsUnlockedSelection ? EntryObject->Definition : nullptr;
    SelectedOfferIndex = bIsUnlockedSelection ? EntryObject->OfferIndex : INDEX_NONE;

    UpdateMetadataDisplay(SelectedNightShift);
    UpdateConfirmState(bIsUnlockedSelection);
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::UpdateMetadataDisplay(UEMRNightShiftDefinition* Definition)
{
    if (Text_Difficulty)
    {
        FText DifficultyText;
        if (Definition)
        {
            if (const UEnum* DifficultyEnum = StaticEnum<EEMRNightShiftDifficultyTier>())
            {
                DifficultyText = DifficultyEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->DifficultyTier));
            }
        }
        Text_Difficulty->SetText(DifficultyText);
    }

    if (Text_Reward)
    {
        FText RewardText;
        if (Definition)
        {
            if (const UEnum* RevenueEnum = StaticEnum<EEMRNightShiftRevenuePotential>())
            {
                RewardText = RevenueEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->RevenuePotential));
            }
        }
        Text_Reward->SetText(RewardText);
    }

	if (Text_Map)
	{
		FText MapText;
        
		if (Definition)
		{
			const FSoftObjectPath& MapPath = Definition->HospitalLevel.ToSoftObjectPath();
            
			if (!MapPath.IsNull())
			{
				const FString AssetName = MapPath.GetAssetName();
				MapText = FText::FromString(AssetName);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[NightShiftSelection] HospitalLevel path is null for: %s"), *Definition->GetName());
			}
		}
        
		Text_Map->SetText(MapText);
	}
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::UpdateConfirmState(bool bHasUnlockedSelection)
{
    if (Button_Confirm)
    {
        Button_Confirm->SetIsEnabled(bHasUnlockedSelection && SelectedNightShift != nullptr);
    }
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::OnConfirmClicked()
{
    if (!SelectedNightShift || SelectedOfferIndex == INDEX_NONE)
    {
        return;
    }

    if (AEMRPlayerController* OwningPC = GetOwningPlayer<AEMRPlayerController>())
    {
        OwningPC->Server_SelectNightShiftByIndex(SelectedOfferIndex);
    }
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::OnCancelClicked()
{
    SelectedNightShift = nullptr;
    SelectedOfferIndex = INDEX_NONE;

    if (ListView_NightShifts)
    {
        ListView_NightShifts->ClearSelection();
    }

    UpdateMetadataDisplay(nullptr);
    UpdateConfirmState(false);
}


void UDEPRECATEDEMRHubNightShiftSelectionWidget::BindToGameStateUpdates()
{
    UnbindFromGameStateUpdates();

    AEMRNightShiftGameState* RunGS = ResolveNightShiftGameState();
    if (!RunGS)
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(GameStateBindingRetryHandle, this, &ThisClass::BindToGameStateUpdates, 0.2f, false);
        }
        return;
    }

    CachedNightShiftGameState = RunGS;
    GameStateDelegateHandle = RunGS->OnNextNightShiftsAvailableChanged().AddUObject(this, &ThisClass::OnGameStateNightShiftsUpdated);
    RunGS->OnNightShiftSelectionLockedChanged().AddUObject(this, &ThisClass::OnGameStateSelectionLockChanged);

    OnGameStateSelectionLockChanged();
}

void UDEPRECATEDEMRHubNightShiftSelectionWidget::UnbindFromGameStateUpdates()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(GameStateBindingRetryHandle);
    }

    if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
    {
        if (GameStateDelegateHandle.IsValid())
        {
            RunGS->OnNextNightShiftsAvailableChanged().Remove(GameStateDelegateHandle);
        }

        RunGS->OnNightShiftSelectionLockedChanged().RemoveAll(this);
    }

    GameStateDelegateHandle.Reset();
    CachedNightShiftGameState.Reset();
}

AEMRNightShiftGameState* UDEPRECATEDEMRHubNightShiftSelectionWidget::ResolveNightShiftGameState() const
{
    UWorld* World = GetWorld();
    return World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
}

void UDEPRECATEDEMRHubNightShiftSelectionWidget::OnGameStateNightShiftsUpdated()
{
    RefreshNightShifts();
}

void UDEPRECATEDEMRHubNightShiftSelectionWidget::OnGameStateSelectionLockChanged()
{
    const bool bLocked = CachedNightShiftGameState.IsValid() ? CachedNightShiftGameState->IsNightShiftSelectionLocked() : false;
    if (Button_Confirm)
    {
        Button_Confirm->SetIsEnabled(!bLocked && SelectedNightShift != nullptr);
    }
}
