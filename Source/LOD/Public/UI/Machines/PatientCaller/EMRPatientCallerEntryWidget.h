#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "EMRPatientCallerEntryWidget.generated.h"

class UButton;
class UBorder;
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
    void UpdateSeverityBorder();

    void ClearEntry();

    UFUNCTION()
    void OnCallButtonClicked();


    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI|PatientCaller", meta = (AllowPrivateAccess = true))
    FLinearColor SeverityRedColor = FLinearColor(0.82f, 0.16f, 0.16f, 1.0f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI|PatientCaller", meta = (AllowPrivateAccess = true))
    FLinearColor SeverityYellowColor = FLinearColor(0.93f, 0.83f, 0.12f, 1.0f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI|PatientCaller", meta = (AllowPrivateAccess = true))
    FLinearColor SeverityGreenColor = FLinearColor(0.13f, 0.65f, 0.18f, 1.0f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI|PatientCaller", meta = (AllowPrivateAccess = true))
    FLinearColor SeverityBlackColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.0f);


    UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "EMR|UI|PatientCaller", meta = (AllowPrivateAccess = true))
    TObjectPtr<UBorder> Border_SeverityOutline;
	

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Call;
	

    TWeakObjectPtr<AEMRPatient> Patient;
};
