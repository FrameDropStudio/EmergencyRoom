
#include "Widgets/EMROverheadResourceBarWidget.h"

#include "EMRHUDResourceBarWidget.h"
#include "GAS/Attributes/EMRPatientAttributeSet.h"



void UEMROverheadResourceBarWidget::BindToAbilitySystemComponent(UAbilitySystemComponent* InAbilitySystemComponent)
{
	if (!InAbilitySystemComponent || !HealthBar || !ManaBar )
	{
		return;
	}

}
