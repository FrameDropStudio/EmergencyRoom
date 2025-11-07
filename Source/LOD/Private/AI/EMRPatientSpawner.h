
#pragma once

#include "CoreMinimal.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Actor.h"
#include "EMRPatientSpawner.generated.h"

class AEMRPatient;
class APlayerStart;

UCLASS()
class AEMRPatientSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AEMRPatientSpawner();
	
protected:
	virtual void BeginPlay() override;

private:
	void SpawnNewPatients(const int32 Amount);
	const APlayerStart* GetNextPatientSpawnSpot();

	void SpawnNewPatientWave();
	AEMRPatient* GetNextAvailablePatient() const;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	FGenericTeamId SpawnerTeamID;

	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	TObjectPtr<AActor> Goal;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Spawn")
	TArray<TObjectPtr<AEMRPatient>> PatientPool;

	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	TSubclassOf<AEMRPatient> PatientClass;

	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	TArray<TObjectPtr<APlayerStart>> PatientSpawnSpots;

	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	int32 PatientPerWave = 5;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Spawn")
	float WaveSpawningRate = 5.0f;
	
	int32 NextPatientSpawnSpotIndex = -1;

	FTimerHandle SpawnIntervalTimerHandle;
};
