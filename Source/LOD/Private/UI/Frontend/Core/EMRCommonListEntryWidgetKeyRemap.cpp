// 


#include "UI/Frontend/Core/EMRCommonListEntryWidgetKeyRemap.h"

#include "UI/Frontend/Core/EMRCommonButtonBase.h"
#include "UI/Frontend/Data/EMRListDataObjectKeyRemap.h"


void UEMRCommonListEntryWidgetKeyRemap::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	Super::OnOwningListDataObjectSet(InOwningListDataObject);
	
	CachedOwningKeyRemapDataObject = CastChecked<UEMRListDataObjectKeyRemap>(InOwningListDataObject);
	if (!CachedOwningKeyRemapDataObject) return;
	
	CommonButton_RemapKey->SetButtonDisplayImage(CachedOwningKeyRemapDataObject->GetIconFromCurrentKey());
}


void UEMRCommonListEntryWidgetKeyRemap::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
	Super::OnOwningListDataObjectModified(OwningModifiedListData, ModifyReason);
	
	if (CachedOwningKeyRemapDataObject)
	{
		CommonButton_RemapKey->SetButtonDisplayImage(CachedOwningKeyRemapDataObject->GetIconFromCurrentKey());	
	}
}
