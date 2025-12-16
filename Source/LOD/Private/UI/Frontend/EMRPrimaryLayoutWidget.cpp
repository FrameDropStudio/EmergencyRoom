


#include "UI/Frontend/EMRPrimaryLayoutWidget.h"


UCommonActivatableWidgetContainerBase* UEMRPrimaryLayoutWidget::FindWidgetStackByTag(const FGameplayTag& Intag) const
{
	checkf(RegisteredWidgetStackMap.Contains(Intag), TEXT("Can not find the widget stack by the tag %s"), *Intag.ToString());

	return RegisteredWidgetStackMap.FindRef(Intag);
}


void UEMRPrimaryLayoutWidget::RegisterWidgetStack(FGameplayTag InStackTag, UCommonActivatableWidgetContainerBase* InStack)
{
	if (!IsDesignTime())
	{
		if (!RegisteredWidgetStackMap.Contains(InStackTag))
		{
			RegisteredWidgetStackMap.Add(InStackTag, InStack);
		}
	}
}
