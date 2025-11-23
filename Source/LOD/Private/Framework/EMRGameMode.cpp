
#include "Framework/EMRGameMode.h"

#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRRunGameState.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"


AEMRGameMode::AEMRGameMode()
{
	GameStateClass = AEMRRunGameState::StaticClass();
}


void AEMRGameMode::BeginPlay()
{
        Super::BeginPlay();

        if (HasAuthority())
        {
                // Try to restore data from a previous level travel (Hub <-> NightShift)
                if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
                {
                        if (ProgressionSubsystem->ApplyToGameState(GetRunGameState()))
                        {
                                return;
                        }
                }

                StartNewRun();
        }
}


AEMRRunGameState* AEMRGameMode::GetRunGameState() const
{
        return GetGameState<AEMRRunGameState>();
}

UEMRRunProgressionSubsystem* AEMRGameMode::GetRunProgressionSubsystem() const
{
        if (!GetGameInstance())
        {
                return nullptr;
        }

        return GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>();
}

void AEMRGameMode::SyncRunStateToSubsystem()
{
        if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
        {
                ProgressionSubsystem->CacheFromGameState(GetRunGameState());
        }
}


/*-------------------------------------------------
	Run initialization
--------------------------------------------------*/

void AEMRGameMode::StartNewRun()
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		UE_LOG(LogTemp, Warning, TEXT("StartNewRun: Run GameState is null"));
		return;
	}

	// Reset run flags
	RunGS->SetRunFailed(false);
	RunGS->SetFinalMissionUnlocked(false);

        // Initialize first cycle
        SetupCycle(/*CycleIndex=*/0);

        // We start in the Hub phase
        RunGS->SetRunPhase(EER_RunPhase::Hub);

        PrepareNextNightShiftSelection();

        SyncRunStateToSubsystem();
}


void AEMRGameMode::SetupCycle(int32 CycleIndex)
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

	// Retrieve total revenue from the team ASC
	const float CurrentTotalRevenue = RunGS->GetTotalRevenue();

	// Determine the quota for this cycle
	float CycleQuota = 0.f;
	if (DefaultCycleQuotas.IsValidIndex(CycleIndex))
	{
		CycleQuota = DefaultCycleQuotas[CycleIndex];
	}
	else
	{
		// Fallback: naive scaling in case the array is too short
		CycleQuota = CurrentTotalRevenue + 20000.f * (CycleIndex + 1);
	}

	RunGS->SetCurrentCycleInfo(CycleIndex, CycleQuota, CurrentTotalRevenue);

        // Reset NightShift index inside this cycle
        RunGS->SetNightShiftIndexInCycle(0);

        SyncRunStateToSubsystem();
}


/*-------------------------------------------------
	NightShift selection & start
--------------------------------------------------*/

void AEMRGameMode::PrepareNextNightShiftSelection()
{
        AEMRRunGameState* RunGS = GetRunGameState();
        if (!RunGS)
        {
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

        if (LoadedNightShifts.Num() == 0)
        {
                UE_LOG(LogTemp, Warning, TEXT("PrepareNextNightShiftSelection: no NightShift definitions in pool"));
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
        TSet<EEMRRevenuePotential> UniquePotentials;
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
                TMap<EEMRRevenuePotential, TArray<UEMRNightShiftDefinition*>> Buckets;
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

        const TMap<EEMRRevenuePotential, TArray<UEMRNightShiftDefinition*>> PreferredBuckets = BuildBuckets(AvailableNightShifts);
        const TMap<EEMRRevenuePotential, TArray<UEMRNightShiftDefinition*>> FallbackBuckets  = BuildBuckets(LoadedNightShifts);

        TArray<UEMRNightShiftDefinition*> Selection;
        Selection.Reserve(TargetSelectionCount);

        // First, guarantee one NightShift per revenue potential when possible.
        const EEMRRevenuePotential OrderedPotentials[] = {EEMRRevenuePotential::Low, EEMRRevenuePotential::Medium, EEMRRevenuePotential::High, EEMRRevenuePotential::VeryHigh};
        for (EEMRRevenuePotential Potential : OrderedPotentials)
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

        RunGS->SetAvailableNextNightShifts(Selection);

        SyncRunStateToSubsystem();
}



//Called from server-side when players have selected a NightShift from the hub UI.
void AEMRGameMode::Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!SelectedNightShift)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_StartNightShiftFromSelection: SelectedNightShift is null"));
		return;
	}

	StartNightShift(SelectedNightShift);
}


void AEMRGameMode::StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition)
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS || !NightShiftDefinition)
	{
		return;
	}

        RunGS->SetCurrentNightShiftDefinition(NightShiftDefinition);

        RunGS->SetRunPhase(EER_RunPhase::InNightShift);

	// Setup NightShift timer
	const float NightShiftDuration = NightShiftDefinition->ExpectedDurationSeconds > 0.f
		? NightShiftDefinition->ExpectedDurationSeconds
		: DefaultNightShiftDurationSeconds;

        RunGS->SetRemainingTimeInNightShift(NightShiftDuration);

        SyncRunStateToSubsystem();

	// TODO: You can start a timer here to automatically call Server_NotifyNightShiftFinished
	// after NightShiftDuration seconds if you want the GameModeRun to control time directly.

	// TODO: Level travel to the hospital map
	// Example (basic, no seamless travel handling here):
	// if (NightShiftDefinition->HospitalLevel.IsValid())
	// {
	//     FString LevelPath = NightShiftDefinition->HospitalLevel.ToSoftObjectPath().GetAssetName();
	//     GetWorld()->ServerTravel(LevelPath);
	// }
}



/*-------------------------------------------------
	NightShift end / cycle evaluation
--------------------------------------------------*/

void AEMRGameMode::Server_NotifyNightShiftFinished()
{
	if (!HasAuthority())
	{
		return;
	}

	HandleNightShiftFinished();
}


void AEMRGameMode::HandleNightShiftFinished()
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

        RunGS->SetRunPhase(EER_RunPhase::InterNightShift);

        RunGS->SetRemainingTimeInNightShift(0.f);

	// Move to next NightShift index inside the current cycle
        const int32 PrevNightShiftIndex = RunGS->GetNightShiftIndexInCycle();
        const int32 NewNightShiftIndex  = PrevNightShiftIndex + 1;
        RunGS->SetNightShiftIndexInCycle(NewNightShiftIndex);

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
}


void AEMRGameMode::EvaluateEndOfCycle()
{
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
		// Not enough revenue: run fails
		HandleRunFailed();
		return;
	}

        // Cycle success
        const int32 NextCycleIndex = CycleIndex + 1;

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


void AEMRGameMode::HandleRunFailed()
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

        RunGS->SetRunFailed(true);
        RunGS->SetRunPhase(EER_RunPhase::RunFinished);

        SyncRunStateToSubsystem();

	// TODO: here you can trigger:
	// - end-of-run recap UI
	// - transition back to a menu / lobby map
	// - kill players, cinematic, etc.
}


void AEMRGameMode::HandleFinalMissionUnlocked()
{
	AEMRRunGameState* RunGS = GetRunGameState();
	if (!RunGS)
	{
		return;
	}

        RunGS->SetFinalMissionUnlocked(true);
        RunGS->SetRunPhase(EER_RunPhase::MissionFinal);

        SyncRunStateToSubsystem();

	// TODO:
	// - Expose a special "final mission" contract in the hub
}

