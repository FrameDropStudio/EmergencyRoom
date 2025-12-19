


#include "UI/Frontend/Core/EMRCommonActivatableWidgetBase.h"

#include "UI/Frontend/EMRFrontendPlayerController.h"


AEMRFrontendPlayerController* UEMRCommonActivatableWidgetBase::GetOwningFrontendPlayerController()
{
	if (!CachedOwningFrontendPC.IsValid())
	{
		CachedOwningFrontendPC = GetOwningPlayer<AEMRFrontendPlayerController>();
	}

	return CachedOwningFrontendPC.IsValid()? CachedOwningFrontendPC.Get(): nullptr;
}
