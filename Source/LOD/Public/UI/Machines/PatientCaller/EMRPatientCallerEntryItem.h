#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "EMRPatientCallerEntryItem.generated.h"

class UEMRPatientUIController;
class AEMRPatient;

/** Simple data container used by the patient caller tile view. */
UCLASS()
class LOD_API UEMRPatientCallerEntryItem : public UObject
{
    GENERATED_BODY()

public:
    void Initialize(AEMRPatient* InPatient, UEMRPatientUIController* InController);

    AEMRPatient* GetPatient() const { return Patient.Get(); }
    UEMRPatientUIController* GetUIController() const { return UIController; }

    void Cleanup();

private:
    UPROPERTY()
    TWeakObjectPtr<AEMRPatient> Patient;

    UPROPERTY()
    TObjectPtr<UEMRPatientUIController> UIController;
};

