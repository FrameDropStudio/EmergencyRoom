
#include "Widgets/EMRHUDResourceBarWidget.h"

#include "AbilitySystemComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UEMRHUDResourceBarWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (ProgressBar)
	{
		ProgressBar->SetFillColorAndOpacity(BarColor);
		ProgressBar->SetVisibility(bProgressBarVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);	
	}
	
	if (ValueText)
	{
		ValueText->SetFont(ValueTextFont);
		ValueText->SetVisibility(bValueTextVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);	
	}
}




void UEMRHUDResourceBarWidget::InitializeAndBindToAttributes(UAbilitySystemComponent* InAbilitySystemComponent, const FGameplayAttribute& Attribute, const FGameplayAttribute& MaxAttribute)
{
	if (!InAbilitySystemComponent)
	{
		return;
	}
	
	bool bIsValueFound;
	bool bIsMaxValueFound;
	const float AttributeValue = InAbilitySystemComponent->GetGameplayAttributeValue(Attribute, bIsValueFound);
	const float AttributeMaxValue = InAbilitySystemComponent->GetGameplayAttributeValue(MaxAttribute, bIsMaxValueFound);

	if (bIsValueFound && bIsMaxValueFound)
	{
		SetResourceBarValues(AttributeValue, AttributeMaxValue);
		
		// Bind function callback that will be called when linked-attribute value changes
		InAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UEMRHUDResourceBarWidget::OnAttributeValueChanged);
		InAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(MaxAttribute).AddUObject(this, &UEMRHUDResourceBarWidget::OnAttributeMaxValueChanged);
	}
}




void UEMRHUDResourceBarWidget::SetResourceBarValues(const float InAttributeValue, const float InAttributeMaxValue)
{
	if (!ProgressBar || !ValueText) { return; }

	
	CachedValue = InAttributeValue;
	CachedMaxValue = InAttributeMaxValue;
	
	if (InAttributeMaxValue <= KINDA_SMALL_NUMBER) { return; }
	
	
	const float ClampedValue = FMath::Clamp(InAttributeValue, 0.f, InAttributeMaxValue);
	const float NewPercent = ClampedValue / InAttributeMaxValue;
	ProgressBar->SetPercent(NewPercent);

	// Format values to remove decimals
	const int32 InAttributeValueFormatted = FMath::RoundToInt(InAttributeValue);
	const int32 InAttributeMaxValueFormatted = FMath::RoundToInt(InAttributeMaxValue);
	
	static const FText LabelFormat = INVTEXT("{0}/{1}");
	
	ValueText->SetText(FText::Format(LabelFormat, FText::AsNumber(InAttributeValueFormatted), FText::AsNumber(InAttributeMaxValueFormatted)));
}




void UEMRHUDResourceBarWidget::OnAttributeValueChanged(const FOnAttributeChangeData& AttributeData)
{
	SetResourceBarValues(AttributeData.NewValue, CachedMaxValue);
}




void UEMRHUDResourceBarWidget::OnAttributeMaxValueChanged(const FOnAttributeChangeData& AttributeData)
{
	SetResourceBarValues(CachedValue, AttributeData.NewValue);
}
