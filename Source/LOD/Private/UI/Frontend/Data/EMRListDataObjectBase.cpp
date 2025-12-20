


#include "UI/Frontend/Data/EMRListDataObjectBase.h"

#include "UI/Frontend/EMRGameUserSettings.h"


void UEMRListDataObjectBase::InitDataObject()
{
	OnDataObjectInitialized();
}


void UEMRListDataObjectBase::OnDataObjectInitialized()
{
	
}


void UEMRListDataObjectBase::NotifyListDataModified(UEMRListDataObjectBase* ModifiedListData, EOptionsListDataModifyReason ModifiedReason)
{
	OnListDataModified.Broadcast(ModifiedListData, ModifiedReason);
	
	if (bShouldApplySettingsImmediately)
	{
		UEMRGameUserSettings::Get()->ApplySettings(true);
	}
}
