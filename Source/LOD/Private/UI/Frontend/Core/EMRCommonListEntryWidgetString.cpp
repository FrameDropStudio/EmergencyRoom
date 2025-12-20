


#include "UI/Frontend/Core/EMRCommonListEntryWidgetString.h"

#include "UI/Frontend/Core/EMRCommonRotator.h"
#include "UI/Frontend/Core/EMRCommonButtonBase.h"
#include "UI/Frontend/Data/EMRListDataObjectString.h"


void UEMRCommonListEntryWidgetString::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	Super::OnOwningListDataObjectSet(InOwningListDataObject);
	
	CachedOwningStringDataObject = CastChecked<UEMRListDataObjectString>(InOwningListDataObject);
	
	CommonRotator_AvailableOptions->PopulateTextLabels(CachedOwningStringDataObject->GetAvailableOptionsTextArray());
	CommonRotator_AvailableOptions->SetSelectedOptionByText(CachedOwningStringDataObject->GetCurrentDisplayText());
}


void UEMRCommonListEntryWidgetString::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	CommonButton_PreviousOption->OnClicked().AddUObject(this, &ThisClass::OnPreviousOptionButtonClicked);
	CommonButton_NextOption->OnClicked().AddUObject(this, &ThisClass::OnNextOptionButtonClicked);
	
	CommonRotator_AvailableOptions->OnClicked().AddLambda([this](){ SelectThisEntryWidget(); });
}


void UEMRCommonListEntryWidgetString::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
	if (CachedOwningStringDataObject)
	{
		CommonRotator_AvailableOptions->SetSelectedOptionByText(CachedOwningStringDataObject->GetCurrentDisplayText());
	}
}


void UEMRCommonListEntryWidgetString::OnPreviousOptionButtonClicked()
{
	if (CachedOwningStringDataObject)
	{
		CachedOwningStringDataObject->BackToPreviousOption();
	}	
	
	SelectThisEntryWidget();
}


void UEMRCommonListEntryWidgetString::OnNextOptionButtonClicked()
{
	if (CachedOwningStringDataObject)
	{
		CachedOwningStringDataObject->AdvanceToNextOption();
	}	
	
	SelectThisEntryWidget();
}
