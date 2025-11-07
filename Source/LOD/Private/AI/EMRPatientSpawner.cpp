
#include "AI/EMRPatientSpawner.h"

#include "AI/EMRPatient.h"
#include "GameFramework/PlayerStart.h"

AEMRPatientSpawner::AEMRPatientSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEMRPatientSpawner::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(SpawnIntervalTimerHandle, this,	&AEMRPatientSpawner::SpawnNewPatientWave, WaveSpawningRate, true);
	}
}

void AEMRPatientSpawner::SpawnNewPatients(const int32 Amount)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || !IsValid(PatientClass))
	{
		return;
	}

	for (int32 MinionSpawned = 0; MinionSpawned < Amount; ++MinionSpawned)
	{
		const APlayerStart* NextSpawnSpot = GetNextPatientSpawnSpot();
		const FTransform MinionSpawnSpotTransform = NextSpawnSpot ? NextSpawnSpot->GetTransform() : GetActorTransform();
		
		
		AEMRPatient* NewMinion = World->SpawnActorDeferred<AEMRPatient>(PatientClass, MinionSpawnSpotTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!IsValid(NewMinion))
		{
			continue;
		}
		
		NewMinion->SetGenericTeamId(SpawnerTeamID);
		NewMinion->FinishSpawning(MinionSpawnSpotTransform);
		NewMinion->SetGoal(Goal);
		
		PatientPool.Add(NewMinion);
	}
}

const APlayerStart* AEMRPatientSpawner::GetNextPatientSpawnSpot()
{
	if (PatientSpawnSpots.IsEmpty())
	{
		return nullptr;
	}

	++NextPatientSpawnSpotIndex;

	if (NextPatientSpawnSpotIndex >= PatientSpawnSpots.Num())
	{
		NextPatientSpawnSpotIndex = 0;
	}

	return PatientSpawnSpots[NextPatientSpawnSpotIndex];
}




void AEMRPatientSpawner::SpawnNewPatientWave()
{
	for (int32 MinionSpawned = 0; MinionSpawned < PatientPerWave; ++MinionSpawned)
	{
		AEMRPatient* AvailableMinion = GetNextAvailablePatient();
		if (!IsValid(AvailableMinion))
		{
			const int32 MinionRemaining = PatientPerWave - MinionSpawned;
			SpawnNewPatients(MinionRemaining);
			break;
		}

		const APlayerStart* NextSpawnSpot = GetNextPatientSpawnSpot();
		const FTransform MinionSpawnSpotTransform = NextSpawnSpot ? NextSpawnSpot->GetTransform() : GetActorTransform();

		
		AvailableMinion->SetActorTransform(MinionSpawnSpotTransform);
		AvailableMinion->Activate();
	}
}

AEMRPatient* AEMRPatientSpawner::GetNextAvailablePatient() const
{
	for (AEMRPatient* Minion : PatientPool)
	{
		if (Minion->IsActive() || !Minion->IsReadyToRespawn())
		{
			continue;
		}

		return Minion;
	}

	// No minion available in the pool
	return nullptr;
}



