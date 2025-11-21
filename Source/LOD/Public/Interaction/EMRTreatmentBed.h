// AEMRTreatmentBed.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EMRTreatmentBed.generated.h"

class UEMRPatientUIController;
class UWidgetComponent;
class UArrowComponent;
class AEMRPatient;
class UEMRTreatmentSubsystem;

UCLASS()
class LOD_API AEMRTreatmentBed : public AActor
{
	GENERATED_BODY()

public:
	AEMRTreatmentBed();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Bed state
	UFUNCTION(BlueprintPure, Category = "EMR|Treatment")
	bool IsOccupied() const { return GetCurrentPatient() != nullptr; }

	UFUNCTION(BlueprintPure, Category = "EMR|Treatment")
	AEMRPatient* GetCurrentPatient() const { return CurrentPatient; }

	
	// Bed operations
	UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
	void AssignPatient(AEMRPatient* Patient);

	UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
	void ReleasePatient();
	
	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	FVector GetPatientWaitPointLocation() const;

	UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
	FRotator GetPatientWaitPointRotation() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
	TObjectPtr<USceneComponent> BedRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
	TObjectPtr<UArrowComponent> PatientPositionMarker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
	TObjectPtr<UStaticMeshComponent> BedMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UWidgetComponent> TreatmentScreenComponent;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
	TSubclassOf<UUserWidget> TreatmentScreenWidgetClass;

	
private:
	void UpdateScreenDisplay();

	UFUNCTION()
	void OnRep_CurrentPatient();
	
	UPROPERTY(ReplicatedUsing = OnRep_CurrentPatient)
	TObjectPtr<AEMRPatient> CurrentPatient;

	UPROPERTY()
	TObjectPtr<UEMRTreatmentSubsystem> TreatmentSubsystem;

	UPROPERTY()
	TObjectPtr<UEMRPatientUIController> PatientUIController;
	
};
