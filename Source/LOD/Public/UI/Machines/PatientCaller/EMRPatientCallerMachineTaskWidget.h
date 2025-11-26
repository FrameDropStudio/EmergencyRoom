#pragma once

#include "CoreMinimal.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "EMRPatientCallerMachineTaskWidget.generated.h"

class UTileView;
class UEMRPatientCallerEntryWidget;
class UEMRPatientCallerEntryItem;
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

    /** Tile view that displays waiting patient folders. */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTileView> TileView_PatientList;

    /** Button to manually close the widget. */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Close;

private:
    void RefreshPatientEntries();
    void ClearPatientEntries();
    void HandleEntryWidgetGenerated(UUserWidget& Widget);
    void HandleEntryWidgetReleased(UUserWidget& Widget);
    void CloseWidget();

	UFUNCTION()
    void OnCloseButtonClicked();
	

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
    TArray<TObjectPtr<UObject>> PatientEntryItems;
};
