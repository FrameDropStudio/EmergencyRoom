// 


#include "UI/Frontend/Core/EMRCommonListEntryWidgetKeyRemap.h"

#include "UI/Frontend/Core/EMRCommonButtonBase.h"
#include "UI/Frontend/Data/EMRListDataObjectKeyRemap.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRCommonListEntryWidgetKeyRemap::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	CommonButton_RemapKey->OnClicked().AddUObject(this, &ThisClass::OnRemapKeyButtonClicked);
	CommonButton_ResetKeyBinding->OnClicked().AddUObject(this, &ThisClass::OnResetKeyBindingButtonClicked);
}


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


void UEMRCommonListEntryWidgetKeyRemap::OnRemapKeyButtonClicked()
{
	Debug::Print(TEXT("RemapKeyButtonClicked"));	
}


void UEMRCommonListEntryWidgetKeyRemap::OnResetKeyBindingButtonClicked()
{
	Debug::Print(TEXT("ResetKeyBindingButtonClicked"));
}
