


#include "UI/Frontend/Core/EMRCommonListEntryWidgetBase.h"

#include "CommonInputSubsystem.h"
#include "CommonTextBlock.h"
#include "Components/ListView.h"
#include "UI/Frontend/Data/EMRListDataObjectBase.h"



void UEMRCommonListEntryWidgetBase::NativeOnListEntryWidgetHovered(bool bWasHovered)
{
	bool bIsSelected = false;
	UObject* ListItem = GetListItem();
	if (UListView* OwningListView = Cast<UListView>(GetOwningListView()))
	{
		if (ListItem && OwningListView->GetListItems().Contains(ListItem))
		{
			bIsSelected = OwningListView->IsItemSelected(ListItem);
		}
	}

	BP_OnListEntryWidgetHovered(bWasHovered, bIsSelected);
	
	if (bWasHovered)
	{
		BP_OnToggleEntryWidgetHighlightState(true);
	}
	else
	{
		BP_OnToggleEntryWidgetHighlightState((GetListItem() && IsListItemSelected())? true : false);
	}
}


void UEMRCommonListEntryWidgetBase::NativeOnEntryReleased()
{
	IUserObjectListEntry::NativeOnEntryReleased();
	
	NativeOnListEntryWidgetHovered(false);
}


void UEMRCommonListEntryWidgetBase::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	OnOwningListDataObjectSet(CastChecked<UEMRListDataObjectBase>(ListItemObject));
}


FReply UEMRCommonListEntryWidgetBase::NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent)
{
	UCommonInputSubsystem* CommonInputSubsystem = GetInputSubsystem();
	if (CommonInputSubsystem && CommonInputSubsystem->GetCurrentInputType() == ECommonInputType::Gamepad)
	{
		if (UWidget* WidgetToFocus = BP_GetWidgetToFocusForGamepad())
		{
			if (TSharedPtr<SWidget> SlateWidgetToFocus = WidgetToFocus->GetCachedWidget())
			{
				return FReply::Handled().SetUserFocus(SlateWidgetToFocus.ToSharedRef());	
			}
		}
	}
	
	return Super::NativeOnFocusReceived(InGeometry,InFocusEvent);
}


void UEMRCommonListEntryWidgetBase::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);
	
	BP_OnToggleEntryWidgetHighlightState(bIsSelected);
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
	
	if (!InOwningListDataObject->OnDependencyDataModified.IsBoundToObject(this))
	{
		InOwningListDataObject->OnDependencyDataModified.AddUObject(this, &ThisClass::OnOwningDependencyDataObjectModified);
	}
	
	OnToggleEditableState(InOwningListDataObject->IsDataCurrentlyEditable());
	
	CachedOwningDataObject = InOwningListDataObject;
}


void UEMRCommonListEntryWidgetBase::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
}


void UEMRCommonListEntryWidgetBase::OnOwningDependencyDataObjectModified(UEMRListDataObjectBase* OwningModifiedDependencyData, EOptionsListDataModifyReason ModifyReason)
{
	if (CachedOwningDataObject)
	{
		OnToggleEditableState(CachedOwningDataObject->IsDataCurrentlyEditable());	
	}
}


void UEMRCommonListEntryWidgetBase::OnToggleEditableState(bool bIsEditable)
{
	if (CommonTextBlock_SettingDisplayName)
	{
		CommonTextBlock_SettingDisplayName->SetIsEnabled(bIsEditable);
	}
}


void UEMRCommonListEntryWidgetBase::SelectThisEntryWidget()
{
	CastChecked<UListView>(GetOwningListView())->SetSelectedItem(GetListItem());
}
