
#include "GAS/EMRAbilitySystemComponent.h"


#include "Attributes/EMRPatientAttributeSet.h"
#include "Abilities/EMRGameplayTypes.h"





UEMRAbilitySystemComponent::UEMRAbilitySystemComponent()
{
	GenericConfirmInputID = static_cast<int32>(EAbilityInputID::Confirm);
	GenericCancelInputID = static_cast<int32>(EAbilityInputID::Cancel);
}




