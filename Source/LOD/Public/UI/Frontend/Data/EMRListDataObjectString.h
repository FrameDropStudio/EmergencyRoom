

#pragma once

#include "CoreMinimal.h"
#include "EMRListDataObjectValue.h"
#include "EMRListDataObjectString.generated.h"

/**
 * 
 */
UCLASS()
class LOD_API UEMRListDataObjectString : public UEMRListDataObjectValue
{
	GENERATED_BODY()
	
public:
	void AddDynamicOption(const FString& InStringValue, const FText& InDisplayText);
	
	void AdvanceToNextOption();
	void BackToPreviousOption();
	
	void OnRotatorInitiatedValueChanged(const FText& InNewSelectedText);
	
	const TArray<FText>& GetAvailableOptionsTextArray() const { return AvailableOptionsTextArray; }
	const FText& GetCurrentDisplayText() const { return CurrentDisplayText; }
	
protected:
	virtual void OnDataObjectInitialized() override;
	virtual bool CanResetBackToDefaultValue() const override;
	virtual bool TryResetBackToDefaultValue() override;
	
	bool TrySetDisplayTextFromStringValue(const FString& InStringValue);
	
	FString CurrentStringValue;
	FText CurrentDisplayText;
	TArray<FString> AvailableOptionsStringArray;
	TArray<FText> AvailableOptionsTextArray;
};