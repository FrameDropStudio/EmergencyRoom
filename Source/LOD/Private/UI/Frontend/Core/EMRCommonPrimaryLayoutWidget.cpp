


#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"


UCommonActivatableWidgetContainerBase* UEMRCommonPrimaryLayoutWidget::FindWidgetStackByTag(const FGameplayTag& Intag) const
{
	checkf(RegisteredWidgetStackMap.Contains(Intag), TEXT("Can not find the widget stack by the tag %s"), *Intag.ToString());

	return RegisteredWidgetStackMap.FindRef(Intag);
}


void UEMRCommonPrimaryLayoutWidget::RegisterWidgetStack(FGameplayTag InStackTag, UCommonActivatableWidgetContainerBase* InStack)
{
	if (!IsDesignTime())
	{
		if (!RegisteredWidgetStackMap.Contains(InStackTag))
		{
			RegisteredWidgetStackMap.Add(InStackTag, InStack);
		}
	}
}
