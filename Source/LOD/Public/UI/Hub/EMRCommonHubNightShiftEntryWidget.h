#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonListEntryWidgetBase.h"
#include "EMRCommonHubNightShiftEntryWidget.generated.h"

class UCommonTextBlock;
class UEMRCommonHubNightShiftListDataObject;

UCLASS()
class LOD_API UEMRCommonHubNightShiftEntryWidget : public UEMRFrontendCommonListEntryWidgetBase
{
	GENERATED_BODY()

public:
	bool IsUnlocked() const { return bIsUnlocked; }

protected:
	virtual void OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject) override;
	virtual void OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason) override;

private:
	void UpdateFromDataObject();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> CommonTextBlock_NightShiftName = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UEMRCommonHubNightShiftListDataObject> CachedNightShiftData;

	bool bIsUnlocked = false;
};
