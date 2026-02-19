// 


#include "UI/Frontend/Core/EMRCommonListEntryWidgetScalar.h"

#include "AnalogSlider.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "UI/Frontend/Data/EMRListDataObjectScalar.h"


void UEMRCommonListEntryWidgetScalar::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	AnalogSlider_SettingSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::OnSliderValueChanged);
	AnalogSlider_SettingSlider->OnMouseCaptureBegin.AddUniqueDynamic(this, &ThisClass::OnSliderMouseCapturedBegin);
	AnalogSlider_SettingSlider->OnMouseCaptureEnd.AddUniqueDynamic(this, &ThisClass::OnSliderMouseCapturedEnd);
	AnalogSlider_SettingSlider->OnControllerCaptureEnd.AddUniqueDynamic(this, &ThisClass::OnSliderControllerCapturedEnd);
}


void UEMRCommonListEntryWidgetScalar::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	Super::OnOwningListDataObjectSet(InOwningListDataObject);
	
	CachedOwningScalarDataObject = CastChecked<UEMRListDataObjectScalar>(InOwningListDataObject);
	
	CommonNumericTextBlock_SettingValue->SetNumericType(CachedOwningScalarDataObject->GetDisplayNumericType());
	CommonNumericTextBlock_SettingValue->FormattingSpecification = CachedOwningScalarDataObject->GetNumberFormattingOptions();
	CommonNumericTextBlock_SettingValue->SetCurrentValue(CachedOwningScalarDataObject->GetCurrentValue());
	
	AnalogSlider_SettingSlider->SetMinValue(CachedOwningScalarDataObject->GetDisplayValueRange().GetLowerBoundValue());
	AnalogSlider_SettingSlider->SetMaxValue(CachedOwningScalarDataObject->GetDisplayValueRange().GetUpperBoundValue());
	AnalogSlider_SettingSlider->SetStepSize(CachedOwningScalarDataObject->GetSliderStepSize());
	AnalogSlider_SettingSlider->SetValue(CachedOwningScalarDataObject->GetCurrentValue());
}


void UEMRCommonListEntryWidgetScalar::OnSliderValueChanged(float Value)
{
	if (CachedOwningScalarDataObject)
	{
		CachedOwningScalarDataObject->SetCurrentValueFromSlider(Value);
	}	
}


void UEMRCommonListEntryWidgetScalar::OnSliderMouseCapturedBegin()
{
	SelectThisEntryWidget();
}

void UEMRCommonListEntryWidgetScalar::OnSliderMouseCapturedEnd()
{
	if (CachedOwningScalarDataObject && CachedOwningScalarDataObject->GetDataID() == FName(TEXT("ResolutionScale")))
	{
		if (UEMRGameUserSettings* Settings = UEMRGameUserSettings::Get())
		{
			Settings->ApplySettings(true);
		}
	}
}

void UEMRCommonListEntryWidgetScalar::OnSliderControllerCapturedEnd()
{
	OnSliderMouseCapturedEnd();
}


void UEMRCommonListEntryWidgetScalar::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
	Super::OnOwningListDataObjectModified(OwningModifiedListData, ModifyReason);
	
	if (CachedOwningScalarDataObject)
	{
		CommonNumericTextBlock_SettingValue->SetCurrentValue(CachedOwningScalarDataObject->GetCurrentValue());
		AnalogSlider_SettingSlider->SetValue(CachedOwningScalarDataObject->GetCurrentValue());
	}
}


