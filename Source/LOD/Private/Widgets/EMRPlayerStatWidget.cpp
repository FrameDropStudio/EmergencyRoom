

#include "EMRPlayerStatWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GAS/EMRAbilitySystemComponent.h"

void UEMRPlayerStatWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IconTexture)
	{
		Image_Icon->SetBrushFromTexture(IconTexture);
	}
}




void UEMRPlayerStatWidget::NativeConstruct()
{
	Super::NativeConstruct();

	NumberFormatingOptions.MaximumFractionalDigits = 0;
	
	APawn* OwnerPawn = GetOwningPlayerPawn();
	if (!OwnerPawn) { return; }
	
	OwnerAbilitySystemComponent = Cast<UEMRAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerPawn));
	if (!OwnerAbilitySystemComponent) { return; }

	bool bFound;
	const float AttributeValue = OwnerAbilitySystemComponent->GetGameplayAttributeValue(Attribute, bFound);
	if (!bFound) { return; }

	SetAttributeValue(AttributeValue);

	OwnerAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UEMRPlayerStatWidget::OnAttributeChanged);
}




void UEMRPlayerStatWidget::OnAttributeChanged(const FOnAttributeChangeData& AttributeData)
{
	SetAttributeValue(AttributeData.NewValue);
}




void UEMRPlayerStatWidget::SetAttributeValue(const float NewValue)
{
	TextBlock_AttributeValue->SetText(FText::AsNumber(NewValue, &NumberFormatingOptions));
}
