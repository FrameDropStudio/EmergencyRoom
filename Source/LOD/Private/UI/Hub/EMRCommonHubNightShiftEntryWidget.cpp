#include "UI/Hub/EMRCommonHubNightShiftEntryWidget.h"

#include "CommonTextBlock.h"
#include "UI/Hub/EMRCommonHubNightShiftListDataObject.h"

void UEMRCommonHubNightShiftEntryWidget::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	Super::OnOwningListDataObjectSet(InOwningListDataObject);

	CachedNightShiftData = Cast<UEMRCommonHubNightShiftListDataObject>(InOwningListDataObject);
	UpdateFromDataObject();
}

void UEMRCommonHubNightShiftEntryWidget::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
	UpdateFromDataObject();
}

void UEMRCommonHubNightShiftEntryWidget::UpdateFromDataObject()
{
	bIsUnlocked = CachedNightShiftData ? CachedNightShiftData->IsUnlocked() : false;

	if (!CommonTextBlock_NightShiftName)
	{
		return;
	}

	const FText NameToShow = CachedNightShiftData
		? CachedNightShiftData->GetDataDisplayName()
		: FText::FromString(TEXT("Night Shift"));

	CommonTextBlock_NightShiftName->SetText(NameToShow);
}
