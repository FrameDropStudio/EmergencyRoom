#pragma once

#include "CoreMinimal.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "EMRPatientCallerMachineTaskWidget.generated.h"

class UVerticalBox;
class UEMRPatientCallerEntryWidget;
class UEMRWaitingRoomManagerComponent;
class AEMRPatient;

/**
 * Machine task widget that lets the staff call waiting patients to the reception desk.
 */
UCLASS()
class LOD_API UEMRPatientCallerMachineTaskWidget : public UEMRBaseMachineTaskWidget
{
    GENERATED_BODY()

public:
    UEMRPatientCallerMachineTaskWidget();

    virtual void InitializeMachineWidget(AEMRPatient* Patient) override;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|PatientCaller")
    TSubclassOf<UEMRPatientCallerEntryWidget> PatientEntryWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|PatientCaller")
    int32 MaxDisplayedPatients = 0;

    /** Container that will receive one entry per seated patient. */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UVerticalBox> Box_PatientList;

private:
    void RefreshPatientEntries();
    void ClearPatientEntries();

    UEMRWaitingRoomManagerComponent* ResolveWaitingRoomManager();
    bool IsReceptionOccupied() const;

    UFUNCTION()
    void OnSeatAssigned(class UEMRWaitingSeatComponent* Seat, AActor* PatientActor);

    UFUNCTION()
    void OnSeatReleased(class UEMRWaitingSeatComponent* Seat);

    UFUNCTION()
    void OnPatientCalled(AActor* PatientActor);

    UFUNCTION()
    void OnCallPatientRequested(AEMRPatient* Patient);

    UPROPERTY()
    TWeakObjectPtr<UEMRWaitingRoomManagerComponent> WaitingRoomManager;

    UPROPERTY()
    TArray<TObjectPtr<UEMRPatientCallerEntryWidget>> ActiveEntries;
};

