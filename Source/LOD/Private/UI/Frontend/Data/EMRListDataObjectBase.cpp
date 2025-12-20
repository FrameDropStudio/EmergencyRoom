


#include "UI/Frontend/Data/EMRListDataObjectBase.h"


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
}
