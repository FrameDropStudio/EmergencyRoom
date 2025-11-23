
#include "Framework/EMRGameMode.h"

#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRRunGameState.h"


AEMRGameMode::AEMRGameMode()
{
	GameStateClass = AEMRRunGameState::StaticClass();
}


void AEMRGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		StartNewRun();
	}
}


AEMRRunGameState* AEMRGameMode::GetRunGameState() const
{
	return GetGameState<AEMRRunGameState>();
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
		return;
	}

	// Simple random selection with replacement check
	TArray<UEMRNightShiftDefinition*> Selection;

	const int32 NightShiftOffered = FMath::Clamp(NightShiftsOfferedPerSelection, 1, LoadedNightShifts.Num());
	TArray<int32> AlreadyUsedIndex;

	for (int32 i = 0; i < NightShiftOffered; ++i)
	{
		int32 RandomIndex = 0;
		// Avoid picking the same NightShift twice
		do 
		{
			RandomIndex = FMath::RandRange(0, LoadedNightShifts.Num() - 1);
		}
		while (AlreadyUsedIndex.Contains(RandomIndex) && AlreadyUsedIndex.Num() < LoadedNightShifts.Num());

		AlreadyUsedIndex.Add(RandomIndex);
		Selection.Add(LoadedNightShifts[RandomIndex]);
	}

	RunGS->SetAvailableNextNightShifts(Selection);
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
	if (NewNightShiftIndex < 3)
	{
		RunGS->SetRunPhase(EER_RunPhase::Hub);
		PrepareNextNightShiftSelection();
	}
	else
	{
		RunGS->SetRunPhase(EER_RunPhase::EndOfCycle);
		EvaluateEndOfCycle();
	}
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

	if (NextCycleIndex >= 3)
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

	// TODO:
	// - Expose a special "final mission" contract in the hub
}

