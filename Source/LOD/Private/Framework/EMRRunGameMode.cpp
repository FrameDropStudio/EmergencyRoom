#include "Framework/EMRRunGameMode.h"

#include "GameMapsSettings.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Data/EMREconomySystemGenerics.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRRunGameState.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "GAS/EMRTags.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"

AEMRRunGameMode::AEMRRunGameMode()
{
	GameStateClass = AEMRRunGameState::StaticClass();
	bUseSeamlessTravel = true;
}


void AEMRRunGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log, TEXT("[GameMode] BeginPlay - HasAuthority: %s"), HasAuthority() ? TEXT("YES") : TEXT("NO"));

    if (!HasAuthority())
    {
        return;
    }

    UEMRAssetManager& AssetManager = UEMRAssetManager::Get();
    AssetManager.LoadPatients(FStreamableDelegate());
    AssetManager.LoadShopItems(FStreamableDelegate());
    AssetManager.LoadEconomySystemGenerics(FStreamableDelegate());
    AssetManager.LoadSubsystemConfig(FStreamableDelegate());

    bool bRestoredRun = false;
    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        if (ProgressionSubsystem->ApplyToGameState(GetRunGameState()))
        {
            UE_LOG(LogTemp, Log, TEXT("[GameMode] BeginPlay - Restored run from ProgressionSubsystem"));
            bRestoredRun = true;
        }
    }

    if (bRestoredRun)
    {
        HandleRestoredRunState();
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[GameMode] BeginPlay - Starting new run"));
        StartNewRun();
    }
}


AEMRRunGameState* AEMRRunGameMode::GetRunGameState() const
{
    return GetGameState<AEMRRunGameState>();
}


UEMRRunProgressionSubsystem* AEMRRunGameMode::GetRunProgressionSubsystem() const
{
    if (!GetGameInstance())
    {
        return nullptr;
    }

    return GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>();
}


void AEMRRunGameMode::SyncRunStateToSubsystem()
{
    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->CacheFromGameState(GetRunGameState());
    }
}


/*-------------------------------------------------
	Run initialization
--------------------------------------------------*/

void AEMRRunGameMode::StartNewRun()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] StartNewRun"));

	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] StartNewRun: Run GameState is null"));
		return;
	}


    // Reset run flags
    RunGS->SetRunFailed(false);
    RunGS->SetFinalMissionUnlocked(false);

    if (UWorld* World = GetWorld())
    {
        if (UEMRPatientPoolSubsystem* PatientPoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
        {
        	if (DefaultPatientBlueprintClass)
        	{
        		PatientPoolSubsystem->SetPatientClass(DefaultPatientBlueprintClass);
        	}
        	
            PatientPoolSubsystem->InitializePool(InitialPatientPoolSize);
        }
    }

    // Initialize first cycle
    SetupCycle(/*CycleIndex=*/0);

    // We start in the Hub phase
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Entering Hub phase"));
    RunGS->SetRunPhase(EER_RunPhase::Hub);

    PrepareNextNightShiftSelection();

    SyncRunStateToSubsystem();
}


void AEMRRunGameMode::SetupCycle(int32 CycleIndex)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] SetupCycle %d"), CycleIndex);

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        return;
    }

    // Retrieve total revenue from the team ASC
    const float CurrentTotalRevenue = RunGS->GetTotalRevenue();

    // Determine the quota for this cycle
    float CycleQuota = CurrentTotalRevenue + 20000.f * (CycleIndex + 1);
    if (DefaultCycleQuotas.IsValidIndex(CycleIndex))
    {
        CycleQuota = DefaultCycleQuotas[CycleIndex];
    }

    RunGS->SetCurrentCycleInfo(CycleIndex, CycleQuota, CurrentTotalRevenue);

    // Reset NightShift index inside this cycle
    RunGS->SetNightShiftIndexInCycle(0);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Cycle %d quota set to %.2f"), CycleIndex, CycleQuota);

    SyncRunStateToSubsystem();
}


/*-------------------------------------------------
	NightShift selection & start
--------------------------------------------------*/

void AEMRRunGameMode::PrepareNextNightShiftSelection()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] PrepareNextNightShiftSelection - Starting"));

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMode] PrepareNextNightShiftSelection - No GameState!"));
        return;
    }

    TArray<UEMRNightShiftDefinition*> LoadedNightShifts;

	// Load all NightShifts from the pool.
	for (const TSoftObjectPtr<UEMRNightShiftDefinition>& SoftNightShift : NightShiftDefinitionsPool)
	{
		if (UEMRNightShiftDefinition* NightShift = SoftNightShift.LoadSynchronous())
		{
			LoadedNightShifts.Add(NightShift);
		}
	}

    UE_LOG(LogTemp, Log, TEXT("[GameMode] PrepareNextNightShiftSelection - Loaded %d NightShifts from pool"), LoadedNightShifts.Num());

    if (LoadedNightShifts.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMode] PrepareNextNightShiftSelection: no NightShift definitions in pool"));
        RunGS->SetAvailableNextNightShifts({});
        SyncRunStateToSubsystem();
        return;
    }

    // Filter out the last offered selection if requested to avoid immediate repeats.
    TArray<UEMRNightShiftDefinition*> AvailableNightShifts = LoadedNightShifts;
    if (bAvoidRepeatingLastSelection && LastNightShiftSelection.Num() > 0)
    {
        AvailableNightShifts.RemoveAll([this](const UEMRNightShiftDefinition* Candidate)
        {
            return LastNightShiftSelection.ContainsByPredicate([Candidate](const TWeakObjectPtr<UEMRNightShiftDefinition>& Last)
            {
                return Last.IsValid() && Last.Get() == Candidate;
            });
        });

        // If we removed everything, fall back to the full list so we always propose something.
        if (AvailableNightShifts.Num() == 0)
        {
            AvailableNightShifts = LoadedNightShifts;
        }
    }

    // Compute how many unique revenue potentials are available to guarantee one of each.
    TSet<EEMRNightShiftRevenuePotential> UniquePotentials;
    for (const UEMRNightShiftDefinition* NightShift : LoadedNightShifts)
    {
        if (NightShift)
        {
            UniquePotentials.Add(NightShift->RevenuePotential);
        }
    }

    const int32 RequiredByPotential = UniquePotentials.Num();
    const int32 TargetSelectionCount = FMath::Clamp(FMath::Max(NightShiftsOfferedPerSelection, RequiredByPotential), 1, LoadedNightShifts.Num());

    auto BuildBuckets = [](const TArray<UEMRNightShiftDefinition*>& Source)
    {
        TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> Buckets;
        for (UEMRNightShiftDefinition* NightShift : Source)
        {
            if (NightShift)
            {
                Buckets.FindOrAdd(NightShift->RevenuePotential).Add(NightShift);
            }
        }
        return Buckets;
    };

    auto GetRandomFromBucket = [](const TArray<UEMRNightShiftDefinition*>& Bucket) -> UEMRNightShiftDefinition*
    {
        if (Bucket.Num() == 0)
        {
            return nullptr;
        }

        const int32 Index = FMath::RandRange(0, Bucket.Num() - 1);
        return Bucket[Index];
    };

    const TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> PreferredBuckets = BuildBuckets(AvailableNightShifts);
    const TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> FallbackBuckets  = BuildBuckets(LoadedNightShifts);

    TArray<UEMRNightShiftDefinition*> Selection;
    Selection.Reserve(TargetSelectionCount);

    // First, guarantee one NightShift per revenue potential when possible.
    const EEMRNightShiftRevenuePotential OrderedPotentials[] = {EEMRNightShiftRevenuePotential::Low, EEMRNightShiftRevenuePotential::Medium, EEMRNightShiftRevenuePotential::High, EEMRNightShiftRevenuePotential::VeryHigh};
    for (EEMRNightShiftRevenuePotential Potential : OrderedPotentials)
    {
        const TArray<UEMRNightShiftDefinition*>* PotentialBucket = PreferredBuckets.Find(Potential);
        const TArray<UEMRNightShiftDefinition*>* FallbackBucket   = FallbackBuckets.Find(Potential);

        const TArray<UEMRNightShiftDefinition*>* SelectedBucket = (PotentialBucket && PotentialBucket->Num() > 0)
                ? PotentialBucket
                : FallbackBucket;

        if (SelectedBucket && SelectedBucket->Num() > 0)
        {
            if (UEMRNightShiftDefinition* Candidate = GetRandomFromBucket(*SelectedBucket))
            {
                if (!Selection.Contains(Candidate))
                {
                    Selection.Add(Candidate);
                }
            }
        }
    }

    // Fill the remaining slots up to the target count, preferring non-repeated NightShifts.
    TArray<UEMRNightShiftDefinition*> RemainingPreferred = AvailableNightShifts;
    RemainingPreferred.RemoveAll([&Selection](const UEMRNightShiftDefinition* Candidate)
    {
        return Selection.Contains(Candidate);
    });

    auto PullFromPool = [&Selection, &GetRandomFromBucket](TArray<UEMRNightShiftDefinition*>& Pool) -> bool
    {
        if (Pool.Num() == 0)
        {
            return false;
        }

        if (UEMRNightShiftDefinition* Candidate = GetRandomFromBucket(Pool))
        {
            Selection.Add(Candidate);
            Pool.Remove(Candidate);
            return true;
        }

        return false;
    };

    while (Selection.Num() < TargetSelectionCount && PullFromPool(RemainingPreferred))
    {
        // keep pulling until target is met or the pool is empty
    }

    if (Selection.Num() < TargetSelectionCount)
    {
        // Use the full pool (including previously offered) if we still need more.
        TArray<UEMRNightShiftDefinition*> RemainingFallback = LoadedNightShifts;
        RemainingFallback.RemoveAll([&Selection](const UEMRNightShiftDefinition* Candidate)
        {
            return Selection.Contains(Candidate);
        });

        while (Selection.Num() < TargetSelectionCount && PullFromPool(RemainingFallback))
        {
            // keep pulling until target is met or the pool is empty
        }
    }

    // Remember the last selection to avoid immediate re-rolls next time.
    LastNightShiftSelection.Reset();
    for (UEMRNightShiftDefinition* Chosen : Selection)
    {
        LastNightShiftSelection.Add(Chosen);
    }

    UE_LOG(LogTemp, Log, TEXT("[GameMode] PrepareNextNightShiftSelection - Setting %d NightShifts in GameState"), Selection.Num());
    RunGS->SetAvailableNextNightShifts(Selection);
    RunGS->SetNightShiftSelectionLocked(false);

    SyncRunStateToSubsystem();
    
    const TArray<UEMRNightShiftDefinition*> AvailableNightShifts = RunGS->GetAvailableNextNightShifts();
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] PrepareNextNightShiftSelection - Complete. GameState now has %d available NightShifts"),
        AvailableNightShifts.Num());
}



//Called from server-side when players have selected a NightShift from the hub UI.
void AEMRRunGameMode::StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift)
{
    if (!HasAuthority())
    {
        return;
    }

    if (!SelectedNightShift)
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: SelectedNightShift is null"));
        return;
    }

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: RunGameState is null"));
        return;
    }

    const TArray<UEMRNightShiftDefinition*> OfferedNightShifts = RunGS->GetAvailableNextNightShifts();
    if (!OfferedNightShifts.Contains(SelectedNightShift))
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: %s not in current offers"), *SelectedNightShift->GetName());
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Selection accepted: %s"), *SelectedNightShift->GetName());

    StartNightShift(SelectedNightShift);
}


void AEMRRunGameMode::StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] StartNightShift %s"), NightShiftDefinition ? *NightShiftDefinition->GetName() : TEXT("nullptr"));

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS || !NightShiftDefinition)
    {
        return;
    }

    RunGS->SetCurrentNightShiftDefinition(NightShiftDefinition);
    RunGS->SetNightShiftOvertimeActive(false);
    RunGS->SetRunPhase(EER_RunPhase::InNightShift);

    const float NightShiftDuration = NightShiftDefinition->ExpectedDurationSeconds > 0.f
        ? NightShiftDefinition->ExpectedDurationSeconds
        : DefaultNightShiftDurationSeconds;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] NightShift duration %.2fs"), NightShiftDuration);
    RunGS->SetRemainingTimeInNightShift(NightShiftDuration);

    SyncRunStateToSubsystem();

    StartNightShiftRuntimeSystems(NightShiftDefinition);

    const bool bTravelTriggered = TravelToNightShiftLevel(NightShiftDefinition);
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Travel triggered: %s"), bTravelTriggered ? TEXT("YES") : TEXT("NO"));
}


bool AEMRRunGameMode::TravelToNightShiftLevel(UEMRNightShiftDefinition* NightShiftDefinition)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] TravelToNightShiftLevel requested"));
    if (!NightShiftDefinition)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Travel aborted: null definition"));
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        return false;
    }

    UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem();
    if (ProgressionSubsystem)
    {
        ProgressionSubsystem->SetPendingNightShiftForTravel(NightShiftDefinition);
        ProgressionSubsystem->CacheFromGameState(GetRunGameState());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] ProgressionSubsystem not found"));
    }

    if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
    {
        SpawnSubsystem->StopNightShiftSpawning();
    }

    const FSoftObjectPath LevelPath = NightShiftDefinition->HospitalLevel.ToSoftObjectPath();
    const FString LevelLongName = LevelPath.GetLongPackageName();

    if (LevelLongName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Travel aborted: invalid level for %s"), *NightShiftDefinition->GetName());
        return false;
    }

    const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);

    const FString ClientTravelURL = SanitizedLevelLongName;
    const FString ServerTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
        ? SanitizedLevelLongName + TEXT("&listen")
        : SanitizedLevelLongName + TEXT("?listen");

    RunGS->SetPendingTravelURL(ClientTravelURL);
    NotifyControllersOfPendingTravel(ClientTravelURL);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] ServerTravel -> %s"), *ServerTravelURL);
    World->ServerTravel(ServerTravelURL, true);
    return true;
}


bool AEMRRunGameMode::TravelToHubLevel()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] TravelToHubLevel requested"));

    UWorld* World = GetWorld();
    AEMRRunGameState* RunGS = GetRunGameState();
    if (!World || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] TravelToHubLevel aborted: missing World or GameState"));
        return false;
    }
	

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->ClearPendingNightShiftForTravel();
        ProgressionSubsystem->CacheFromGameState(RunGS);
    }

	
	const FSoftObjectPath LevelPath = HubLevel.ToSoftObjectPath();
	const FString LevelLongName = LevelPath.GetLongPackageName();

	if (LevelLongName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Travel aborted: invalid level for %s"), *HubLevel->GetName());
		return false;
	}

	const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);

	const FString ClientTravelURL = SanitizedLevelLongName;
	const FString ServerTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
		? SanitizedLevelLongName + TEXT("&listen")
		: SanitizedLevelLongName + TEXT("?listen");

	RunGS->SetPendingTravelURL(ClientTravelURL);
	NotifyControllersOfPendingTravel(ClientTravelURL);

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] ServerTravel -> %s"), *ServerTravelURL);
	World->ServerTravel(ServerTravelURL, true);
	return true;
}


void AEMRRunGameMode::NotifyControllersOfPendingTravel(const FString& TravelURL)
{
    if (TravelURL.IsEmpty())
    {
        return;
    }

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(It->Get()))
        {
            if (EMRPC->IsLocalController())
            {
                UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Local controller %s already travelling with ServerTravel"), *EMRPC->GetName());
                continue;
            }

            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Notifying remote controller %s of travel %s"), *EMRPC->GetName(), *TravelURL);
            EMRPC->ClientTravel(TravelURL, TRAVEL_Relative, true, FGuid());
        }
    }
}

/*-------------------------------------------------
        NightShift end / cycle evaluation
--------------------------------------------------*/

void AEMRRunGameMode::HandleNightShiftOvertimeStarted()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        return;
    }

    if (RunGS->IsInNightShiftOvertime())
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] HandleNightShiftOvertimeStarted"));

    RunGS->SetNightShiftOvertimeActive(true);
}

void AEMRRunGameMode::NotifyNightShiftFinished()
{
    if (!HasAuthority())
    {
        return;
    }

    HandleNightShiftFinished();
}


void AEMRRunGameMode::HandleNightShiftFinished()
{
    if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = GetWorld()->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
    {
        SpawnSubsystem->StopNightShiftSpawning();
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] HandleNightShiftFinished"));

        AEMRRunGameState* RunGS = GetRunGameState();
        if (!RunGS)
        {
                return;
        }

    RunGS->SetNightShiftOvertimeActive(false);

    RunGS->ClearPendingTravelURL();

    RunGS->SetRunPhase(EER_RunPhase::InterNightShift);

    RunGS->SetRemainingTimeInNightShift(0.f);

	// Move to next NightShift index inside the current cycle
    const int32 PrevNightShiftIndex = RunGS->GetNightShiftIndexInCycle();
    const int32 NewNightShiftIndex  = PrevNightShiftIndex + 1;
    RunGS->SetNightShiftIndexInCycle(NewNightShiftIndex);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] NightShift index advanced to %d"), NewNightShiftIndex);

    // If we still have NightShifts left in this cycle, we simply prepare a new selection in the hub
    if (NewNightShiftIndex < NightShiftsPerCycle)
    {
        RunGS->SetRunPhase(EER_RunPhase::Hub);
        PrepareNextNightShiftSelection();
    }
    else
	{
        RunGS->SetRunPhase(EER_RunPhase::EndOfCycle);
        EvaluateEndOfCycle();
    }

    SyncRunStateToSubsystem();

    const bool bTravelTriggered = TravelToHubLevel();
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Travel to Hub triggered: %s"), bTravelTriggered ? TEXT("YES") : TEXT("NO"));
}


void AEMRRunGameMode::EvaluateEndOfCycle()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] EvaluateEndOfCycle"));

	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

	const int32 CycleIndex        = RunGS->GetCurrentCycleIndex();
	const float TotalRevenue      = RunGS->GetTotalRevenue();
	const float CurrentCycleQuota = RunGS->GetCurrentCycleQuota();

	if (TotalRevenue < CurrentCycleQuota)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Cycle failed: revenue %.2f / quota %.2f"), TotalRevenue, CurrentCycleQuota);
		HandleRunFailed();
		return;
	}

    const int32 NextCycleIndex = CycleIndex + 1;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Cycle success -> %d"), NextCycleIndex);

    if (NextCycleIndex >= MaxCycles)
    {
            HandleFinalMissionUnlocked();
    }
    else
	{
		// Move to next cycle
		SetupCycle(NextCycleIndex);

        // Back to hub for new NightShift selection
        RunGS->SetRunPhase(EER_RunPhase::Hub);
        PrepareNextNightShiftSelection();
    }

    SyncRunStateToSubsystem();
}


void AEMRRunGameMode::HandleRunFailed()
{
    UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Run failed"));

        AEMRRunGameState* RunGS = GetRunGameState();
        if (!RunGS)
        {
            return;
        }

    if (UWorld* World = GetWorld())
    {
        if (UEMRPatientPoolSubsystem* PatientPoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
        {
            PatientPoolSubsystem->InitializePool(0);
        }
    }

    RunGS->ClearPendingTravelURL();

    RunGS->SetRunFailed(true);
    RunGS->SetRunPhase(EER_RunPhase::RunFinished);

    SyncRunStateToSubsystem();

	// TODO: here you can trigger:
	// - end-of-run recap UI
	// - transition back to a menu / lobby map
	// - kill players, cinematic, etc.
}


void AEMRRunGameMode::HandleFinalMissionUnlocked()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Final mission unlocked"));

	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

    RunGS->ClearPendingTravelURL();

    RunGS->SetFinalMissionUnlocked(true);
    RunGS->SetRunPhase(EER_RunPhase::MissionFinal);

    SyncRunStateToSubsystem();

	// TODO:
	// - Expose a special "final mission" contract in the hub
}

void AEMRRunGameMode::HandleRestoredRunState()
{
    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        return;
    }

    switch (RunGS->GetRunPhase())
    {
    case EER_RunPhase::Hub:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Resuming in Hub phase"));
        
        // If NightShifts are already prepared (travel from Hub), skip preparation
        const TArray<UEMRNightShiftDefinition*> RestoredNightShifts = RunGS->GetAvailableNextNightShifts();
        if (RestoredNightShifts.Num() > 0)
        {
            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] NightShifts already prepared (%d), skipping"),
                RestoredNightShifts.Num());
        }
        else
        {
            // Otherwise (load from save), prepare now
            PrepareNextNightShiftSelection();
        }
        break;

    case EER_RunPhase::InNightShift:
    {
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Resuming active NightShift"));
        if (UEMRNightShiftDefinition* ActiveDefinition = RunGS->GetCurrentNightShiftDefinition())
        {
            StartNightShiftRuntimeSystems(ActiveDefinition);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Missing NightShiftDefinition while resuming"));
            PrepareNextNightShiftSelection();
        }
        break;
    }

    default:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Resuming phase %d"), static_cast<int32>(RunGS->GetRunPhase()));
        break;
    }
}


void AEMRRunGameMode::StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition)
{
    if (!NightShiftDefinition)
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        if (UEMRPatientPoolSubsystem* PatientPoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
        {
            if (DefaultPatientBlueprintClass)
            {
                PatientPoolSubsystem->SetPatientClass(DefaultPatientBlueprintClass);
            }

            PatientPoolSubsystem->PrewarmForNightShift(NightShiftDefinition);
        }

        if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
        {
            if (!SpawnSubsystem->StartNightShiftSpawning(NightShiftDefinition))
            {
                UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][GameMode] Failed to start spawn subsystem for %s"), *NightShiftDefinition->GetName());
            }
        }
    }
}

void AEMRRunGameMode::HandlePatientOutOfPatience(AEMRPatient* Patient)
{
    if (!Patient || !HasAuthority())
    {
        return;
    }

    UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
    if (ASC && ASC->HasMatchingGameplayTag(EMRTags::Patient::Phase::Leaving))
    {
        return;
    }

    UGameInstance* GameInstance = GetGameInstance();
    if (!GameInstance)
    {
        return;
    }

    ApplyReputationPenaltyForPatientLeaving(Patient);

    if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
    {
        ExamQueueSubsystem->RemovePatientFromAllQueues(Patient);
    }

    if (UEMRTreatmentSubsystem* TreatmentSubsystem = GameInstance->GetSubsystem<UEMRTreatmentSubsystem>())
    {
        TreatmentSubsystem->HandlePatientAbandonment(Patient);
    }
}

void AEMRRunGameMode::ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const UEMRPatientData* PatientData = Patient->GetPatientData();
    const float ReputationPenaltyAmount = PatientData ? PatientData->GetFullReputationReward() : 0.f;
    if (ReputationPenaltyAmount <= 0.f)
    {
        return;
    }

    AEMRRunGameState* RunGameState = World->GetGameState<AEMRRunGameState>();
    UAbilitySystemComponent* TeamASC = RunGameState ? RunGameState->GetAbilitySystemComponent() : nullptr;
    if (!TeamASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMode] Team ASC not available for reputation penalty"));
        return;
    }

    TArray<const UEMREconomySystemGenerics*> LoadedEconomy;
    if (!UEMRAssetManager::Get().CollectLoadedEconomySystemGenerics(LoadedEconomy) || LoadedEconomy.Num() <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMode] EconomySystemGenerics not loaded for penalty"));
        return;
    }

    const UEMREconomySystemGenerics* EconomyConfig = LoadedEconomy[0];
    if (!EconomyConfig)
    {
        return;
    }

    const TSubclassOf<UGameplayEffect> RemoveReputationEffect = EconomyConfig->GetRemoveReputationEffect();
    if (!RemoveReputationEffect)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMode] Missing RemoveReputation config"));
        return;
    }

    FGameplayEffectContextHandle ReputationPenaltyContext = TeamASC->MakeEffectContext();
    ReputationPenaltyContext.AddSourceObject(Patient);

    FGameplayEffectSpecHandle PenaltySpecHandle = TeamASC->MakeOutgoingSpec(RemoveReputationEffect, 1.0f, ReputationPenaltyContext);
    if (PenaltySpecHandle.IsValid())
    {
        PenaltySpecHandle.Data->SetSetByCallerMagnitude(EMRTags::SetByCaller::RemoveReputation, -ReputationPenaltyAmount);
        TeamASC->ApplyGameplayEffectSpecToSelf(*PenaltySpecHandle.Data.Get());
    }
}
