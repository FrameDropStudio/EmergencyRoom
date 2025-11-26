#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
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
class LOD_API UEMRPatientCallerEntryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
	
    void InitializeEntry(AEMRPatient* InPatient, UEMRPatientUIController* InUIController);

    void ResetEntry();

    /** Broadcast when the call button is clicked. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|UI|PatientCaller")
    FOnPatientCallRequested OnPatientCallRequested;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|PatientCaller")
    TSubclassOf<UEMRPatientFolderWidget> PatientFolderWidgetClass;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRPatientFolderWidget> PatientFolderWidget;

    UPROPERTY()
    TObjectPtr<UEMRPatientUIController> UIController;

private:
    void BuildLayout();
    void ClearEntry();

    UFUNCTION()
    void OnCallButtonClicked();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UHorizontalBox> RootBox;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USizeBox> FolderSlot;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Call;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CallLabel;

    TWeakObjectPtr<AEMRPatient> Patient;
};

