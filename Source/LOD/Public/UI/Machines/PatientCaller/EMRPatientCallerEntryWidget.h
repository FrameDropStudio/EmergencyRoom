#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "EMRPatientCallerEntryWidget.generated.h"

class UButton;
class UHorizontalBox;
class USizeBox;
class UTextBlock;
class UEMRPatientFolderWidget;
class UEMRPatientUIController;
class AEMRPatient;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPatientCallRequested, AEMRPatient*, Patient);

/**
 * Row widget showing a patient's folder with a call-to-reception button.
 */
UCLASS()
class LOD_API UEMRPatientCallerEntryWidget : public UUserWidget, public IUserObjectListEntry
{
    GENERATED_BODY()

public:
	
    void InitializeEntry(AEMRPatient* InPatient, UEMRPatientUIController* InUIController);

    void ResetEntry();

    /** Broadcast when the call button is clicked. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|UI|PatientCaller")
    FOnPatientCallRequested OnPatientCallRequested;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UEMRPatientFolderWidget> Widget_PatientFolderWidget;
	
protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
 
    UPROPERTY()
    TObjectPtr<UEMRPatientUIController> UIController;

private:
    void ClearEntry();

    UFUNCTION()
    void OnCallButtonClicked();

	
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Call;
	

    TWeakObjectPtr<AEMRPatient> Patient;
};
