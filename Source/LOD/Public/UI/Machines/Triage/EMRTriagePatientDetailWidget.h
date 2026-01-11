#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "EMRTriagePatientDetailWidget.generated.h"

class UEMRTriagePatientCard;
class UEMRFrontendCommonButtonBase;
class UEMRPatientUIController;
class AEMRPatient;

DECLARE_MULTICAST_DELEGATE(FOnTriagePatientDetailClosed);

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriagePatientDetailWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	void SetPatient(AEMRPatient* InPatient);
	void ClearPatient();

	AEMRPatient* GetActivePatient() const { return ActivePatient.Get(); }

	FOnTriagePatientDetailClosed OnCloseRequested;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void HandleCloseClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRTriagePatientCard> Widget_TriagePatientCard = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Close = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_CTScan = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_XRay = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Ultrasound = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_LabAnalyzer = nullptr;

	UPROPERTY()
	TObjectPtr<UEMRPatientUIController> ActiveUIController = nullptr;

	TWeakObjectPtr<AEMRPatient> ActivePatient;
};
