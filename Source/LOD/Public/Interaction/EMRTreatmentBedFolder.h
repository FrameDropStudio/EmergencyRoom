#pragma once

#include "CoreMinimal.h"
#include "Shop/EMRItemActor.h"
#include "Characters/Patient/EMRPatient.h"
#include "Interfaces/EMRFirstPersonCarryViewInterface.h"

#include "EMRTreatmentBedFolder.generated.h"

class UWidgetComponent;
class UEMRTriagePatientCard;
class UEMRPatientUIController;
class UEMRFixedPlacementComponent;
class UUserWidget;

UCLASS()
class LOD_API AEMRTreatmentBedFolder : public AEMRItemActor, public IEMRFirstPersonCarryViewInterface
{
	GENERATED_BODY()

public:
	AEMRTreatmentBedFolder();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetAssignedPatient(AEMRPatient* Patient);
	void ClearAssignedPatient();

	UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
	void SetAnchorTransform(const FTransform& InTransform);

	UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
	void ReturnToAnchor();

protected:
	virtual void BeginPlay() override;

private:
	void RefreshPatientCardWidget();
	UEMRTriagePatientCard* ResolvePatientCardWidget();
	void SetFolderEnabled(bool bEnabled);

	virtual bool GetFirstPersonCarryWidgetSettings_Implementation(FEMRFirstPersonCarryWidgetSettings& OutSettings) const override;
	virtual void UpdateFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;
	virtual void ResetFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;


	UFUNCTION()
	void OnRep_AssignedPatient();

	UPROPERTY(VisibleAnywhere, Category = "EMR|Treatment")
	TObjectPtr<UWidgetComponent> PatientCardWidgetComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Treatment")
	TSubclassOf<UUserWidget> PatientCardWidgetClass;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Treatment")
	TObjectPtr<UEMRFixedPlacementComponent> FixedPlacementComponent = nullptr;

	UPROPERTY(ReplicatedUsing = OnRep_AssignedPatient)
	TObjectPtr<AEMRPatient> AssignedPatient = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UEMRPatientUIController> PatientCardUIController = nullptr;

	TWeakObjectPtr<UEMRTriagePatientCard> CachedPatientCardWidget;
	TWeakObjectPtr<AEMRPatient> CachedPatientCardPatient;

	UPROPERTY(Transient)
	TObjectPtr<UEMRPatientUIController> FirstPersonPatientCardUIController = nullptr;

	TWeakObjectPtr<AEMRPatient> FirstPersonCachedPatient;

};
