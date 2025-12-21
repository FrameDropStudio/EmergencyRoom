


#include "UI/Frontend/Core/EMRCommonListView.h"

#include "Editor/WidgetCompilerLog.h"
#include "UI/Frontend/Data/EMRDataListEntryMapping.h"
#include "UI/Frontend/Core/EMRCommonListEntryWidgetBase.h"
#include "UI/Frontend/Data/EMRListDataObjectBase.h"
#include "UI/Frontend/Data/EMRListDataObjectCollection.h"


UUserWidget& UEMRCommonListView::OnGenerateEntryWidgetInternal(UObject* Item, TSubclassOf<UUserWidget> DesiredEntryClass, const TSharedRef<STableViewBase>& OwnerTable)
{
	if (IsDesignTime())
	{
		return Super::OnGenerateEntryWidgetInternal(Item, DesiredEntryClass, OwnerTable);
	}
	
	if (TSubclassOf<UEMRCommonListEntryWidgetBase> FoundWidgetClass = DataListEntryMapping->FindEntryWidgetClassByDataObject(CastChecked<UEMRListDataObjectBase>(Item)))
	{
		return GenerateTypedEntry<UEMRCommonListEntryWidgetBase>(FoundWidgetClass, OwnerTable);	
	}
	
	return Super::OnGenerateEntryWidgetInternal(Item, DesiredEntryClass, OwnerTable);
}


bool UEMRCommonListView::OnIsSelectableOrNavigableInternal(UObject* FirstSelectedItem)
{
	return !FirstSelectedItem->IsA<UEMRListDataObjectCollection>();
}


#if WITH_EDITOR
void UEMRCommonListView::ValidateCompiledDefaults(class IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledDefaults(CompileLog);
	
	if (!DataListEntryMapping)
	{
		CompileLog.Error(FText::FromString(TEXT("The variable DataListEntryMapping has no valid data asset assigned ")
			+ GetClass()->GetName()
			+ TEXT(" need a valid data asset to function properly.")));
	}
}
#endif
