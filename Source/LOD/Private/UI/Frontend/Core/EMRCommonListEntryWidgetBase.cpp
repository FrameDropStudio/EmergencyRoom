


#include "UI/Frontend/Core/EMRCommonListEntryWidgetBase.h"

#include "CommonTextBlock.h"
#include "Components/ListView.h"
#include "UI/Frontend/Data/EMRListDataObjectBase.h"



void UEMRCommonListEntryWidgetBase::NativeOnListEntryWidgetHovered(bool bWasHovered)
{
	BP_OnListEntryWidgetHovered(bWasHovered, IsListItemSelected());
}

void UEMRCommonListEntryWidgetBase::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	SetVisibility(ESlateVisibility::Visible);

	OnOwningListDataObjectSet(CastChecked<UEMRListDataObjectBase>(ListItemObject));
}


void UEMRCommonListEntryWidgetBase::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	if (CommonTextBlock_SettingDisplayName)
	{
		CommonTextBlock_SettingDisplayName->SetText(InOwningListDataObject->GetDataDisplayName());
	}
	
	if (!InOwningListDataObject->OnListDataModified.IsBoundToObject(this))
	{
		InOwningListDataObject->OnListDataModified.AddUObject(this, &ThisClass::OnOwningListDataObjectModified);
	}
}


void UEMRCommonListEntryWidgetBase::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
}


void UEMRCommonListEntryWidgetBase::SelectThisEntryWidget()
{
	CastChecked<UListView>(GetOwningListView())->SetSelectedItem(GetListItem());
}
