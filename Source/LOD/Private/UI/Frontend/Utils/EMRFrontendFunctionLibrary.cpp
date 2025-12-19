// 


#include "UI/Frontend/Utils/EMRFrontendFunctionLibrary.h"

#include "UI/Frontend/EMRFrontendDeveloperSettings.h"


TSoftClassPtr<UEMRCommonActivatableWidgetBase> UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(UPARAM(meta = (Categories = "EMR.UI.Widgets")) FGameplayTag InWidgetTag)
{
	const UEMRFrontendDeveloperSettings* FrontendDeveloperSettings = GetDefault<UEMRFrontendDeveloperSettings>();
	if (!FrontendDeveloperSettings) return nullptr;
	
	checkf(FrontendDeveloperSettings->FrontendWidgetMap.Contains(InWidgetTag), TEXT("Could not find the corresponding widget under the tag %s"), *InWidgetTag.ToString());

	return FrontendDeveloperSettings->FrontendWidgetMap.FindRef(InWidgetTag);
}
