


#include "UI/Frontend/EMRActivatableWidgetBase.h"
#include "UI/Frontend/EMRFrontendPlayerController.h"


AEMRFrontendPlayerController* UEMRActivatableWidgetBase::GetOwningFrontendPlayerController()
{
	if (!CachedOwningFrontendPC.IsValid())
	{
		CachedOwningFrontendPC = GetOwningPlayer<AEMRFrontendPlayerController>();
	}

	return CachedOwningFrontendPC.IsValid()? CachedOwningFrontendPC.Get(): nullptr;
}
