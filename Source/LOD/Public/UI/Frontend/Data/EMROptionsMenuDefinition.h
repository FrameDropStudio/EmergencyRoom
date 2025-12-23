#pragma once

#include "CoreMinimal.h"
#include "CommonNumericTextBlock.h"
#include "Engine/DataAsset.h"
#include "Input/CommonInputTypeEnum.h"
#include "EMROptionsMenuDefinition.generated.h"

UENUM(BlueprintType)
enum class EEMROptionEditConditionType : uint8
{
	Always,
	NotInEditor,
	DataValueEquals,
	DataValueNotEquals
};

UENUM(BlueprintType)
enum class EEMROptionEditConditionForcedValueSource : uint8
{
	None,
	CustomString,
	MaxResolution
};

USTRUCT(BlueprintType)
struct FEMROptionEditConditionDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	EEMROptionEditConditionType ConditionType = EEMROptionEditConditionType::Always;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "ConditionType == EEMROptionEditConditionType::DataValueEquals || ConditionType == EEMROptionEditConditionType::DataValueNotEquals"))
	FName DependentDataID;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "ConditionType == EEMROptionEditConditionType::DataValueEquals || ConditionType == EEMROptionEditConditionType::DataValueNotEquals"))
	FString ComparisonValue;

	UPROPERTY(EditAnywhere, Category = "Options")
	FText DisabledReason;

	UPROPERTY(EditAnywhere, Category = "Options")
	EEMROptionEditConditionForcedValueSource ForcedValueSource = EEMROptionEditConditionForcedValueSource::None;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "ForcedValueSource == EEMROptionEditConditionForcedValueSource::CustomString"))
	FString ForcedValue;
};

USTRUCT(BlueprintType)
struct FEMROptionStringOptionDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	FString Value;

	UPROPERTY(EditAnywhere, Category = "Options")
	FText DisplayText;
};

USTRUCT(BlueprintType)
struct FEMROptionIntegerOptionDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	int32 Value = 0;

	UPROPERTY(EditAnywhere, Category = "Options")
	FText DisplayText;
};

USTRUCT(BlueprintType)
struct FEMROptionKeyRemapQueryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	FKey KeyToMatch;

	UPROPERTY(EditAnywhere, Category = "Options")
	bool bMatchBasicKeyTypes = true;
};

UCLASS(Abstract, BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionEntryDefinition : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	FName DataID;

	UPROPERTY(EditAnywhere, Category = "Options")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (MultiLine = "true"))
	FText DescriptionRichText;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (MultiLine = "true"))
	FText DisabledRichText;

	UPROPERTY(EditAnywhere, Category = "Options")
	TSoftObjectPtr<UTexture2D> SoftDescriptionImage;

	UPROPERTY(EditAnywhere, Category = "Options")
	bool bApplySettingsImmediately = false;

	UPROPERTY(EditAnywhere, Category = "Options")
	bool bHasDefaultValue = false;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "bHasDefaultValue"))
	FString DefaultValue;

	UPROPERTY(EditAnywhere, Category = "Options")
	FString GetterFunctionName;

	UPROPERTY(EditAnywhere, Category = "Options")
	FString SetterFunctionName;

	UPROPERTY(EditAnywhere, Category = "Options")
	TArray<FName> DependencyDataIDs;

	UPROPERTY(EditAnywhere, Category = "Options")
	TArray<FEMROptionEditConditionDefinition> EditConditions;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionCollectionDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Instanced, Category = "Options")
	TArray<TObjectPtr<UEMROptionEntryDefinition>> Children;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionStringDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	TArray<FEMROptionStringOptionDefinition> Options;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionStringBoolDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	bool bOverrideTrueDisplayText = false;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "bOverrideTrueDisplayText"))
	FText TrueDisplayText;

	UPROPERTY(EditAnywhere, Category = "Options")
	bool bOverrideFalseDisplayText = false;

	UPROPERTY(EditAnywhere, Category = "Options", meta = (EditCondition = "bOverrideFalseDisplayText"))
	FText FalseDisplayText;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionStringEnumDefinition : public UEMROptionStringDefinition
{
	GENERATED_BODY()
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionStringIntegerDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	TArray<FEMROptionIntegerOptionDefinition> Options;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionScalarDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	TRange<float> DisplayValueRange = TRange<float>(0.f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Options")
	TRange<float> OutputValueRange = TRange<float>(0.f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Options")
	float SliderStepSize = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Options")
	ECommonNumericType DisplayNumericType = ECommonNumericType::Number;

	UPROPERTY(EditAnywhere, Category = "Options")
	FCommonNumberFormattingOptions NumberFormattingOptions;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionResolutionDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	bool bInitResolutionValues = true;
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class LOD_API UEMROptionKeyRemapDefinition : public UEMROptionEntryDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Options")
	ECommonInputType DesiredInputType = ECommonInputType::MouseAndKeyboard;

	UPROPERTY(EditAnywhere, Category = "Options")
	FEMROptionKeyRemapQueryDefinition Query;
};

UCLASS(BlueprintType)
class LOD_API UEMROptionsMenuDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Instanced, Category = "Options")
	TArray<TObjectPtr<UEMROptionCollectionDefinition>> Tabs;
};
