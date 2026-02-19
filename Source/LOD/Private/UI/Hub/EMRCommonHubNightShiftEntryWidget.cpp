#include "UI/Hub/EMRCommonHubNightShiftEntryWidget.h"

#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Data/EMRNightShiftDefinition.h"
#include "UI/Hub/EMRCommonHubNightShiftListDataObject.h"

void UEMRCommonHubNightShiftEntryWidget::OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject)
{
	Super::OnOwningListDataObjectSet(InOwningListDataObject);

	CachedNightShiftData = Cast<UEMRCommonHubNightShiftListDataObject>(InOwningListDataObject);
	UpdateFromDataObject();
	UpdateSelectionBorder(IsListItemSelected());
}

void UEMRCommonHubNightShiftEntryWidget::OnOwningListDataObjectModified(UEMRListDataObjectBase* OwningModifiedListData, EOptionsListDataModifyReason ModifyReason)
{
	UpdateFromDataObject();
}

void UEMRCommonHubNightShiftEntryWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
	Super::NativeOnItemSelectionChanged(bIsSelected);
	UpdateSelectionBorder(bIsSelected);
	BP_OnEntryVisualStateChanged(bIsUnlocked, bIsSelected);
}

void UEMRCommonHubNightShiftEntryWidget::UpdateFromDataObject()
{
	bIsUnlocked = CachedNightShiftData ? CachedNightShiftData->IsUnlocked() : false;

	const FText NameToShow = CachedNightShiftData
		? CachedNightShiftData->GetDataDisplayName()
		: FText::FromString(TEXT("Night Shift"));

	if (CommonTextBlock_NightShiftName)
	{
		CommonTextBlock_NightShiftName->SetText(NameToShow);
	}

	const UEMRNightShiftDefinition* Definition = CachedNightShiftData
		? CachedNightShiftData->GetDefinition()
		: nullptr;

	if (CommonTextBlock_Difficulty)
	{
		FText DifficultyText;
		if (Definition)
		{
			if (const UEnum* DifficultyEnum = StaticEnum<EEMRNightShiftDifficultyTier>())
			{
				DifficultyText = DifficultyEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->DifficultyTier));
			}
		}
		CommonTextBlock_Difficulty->SetText(DifficultyText);
	}

	if (CommonTextBlock_Reward)
	{
		FText RewardText;
		if (Definition)
		{
			if (const UEnum* RevenueEnum = StaticEnum<EEMRNightShiftRevenuePotential>())
			{
				RewardText = RevenueEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->RevenuePotential));
			}
		}
		CommonTextBlock_Reward->SetText(RewardText);
	}

	if (CommonTextBlock_Map)
	{
		FText MapText;
		if (Definition)
		{
			const FSoftObjectPath& MapPath = Definition->HospitalLevel.ToSoftObjectPath();
			if (!MapPath.IsNull())
			{
				const FString AssetName = MapPath.GetAssetName();
				MapText = FText::FromString(AssetName);
			}
		}
		CommonTextBlock_Map->SetText(MapText);
	}

	BP_OnEntryVisualStateChanged(bIsUnlocked, IsListItemSelected());
}

void UEMRCommonHubNightShiftEntryWidget::UpdateSelectionBorder(bool bIsSelected)
{
	if (!Border_Selection)
	{
		return;
	}

	Border_Selection->SetBrushColor(bIsSelected ? BorderColorSelected : BorderColorUnselected);
}
