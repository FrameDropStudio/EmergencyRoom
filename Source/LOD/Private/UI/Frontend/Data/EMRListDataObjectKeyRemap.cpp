


#include "UI/Frontend/Data/EMRListDataObjectKeyRemap.h"

#include "CommonInputBaseTypes.h"
#include "CommonInputSubsystem.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRListDataObjectKeyRemap::InitKeyRemapData(UEnhancedInputUserSettings* InOwningInputUserSettings, UEnhancedPlayerMappableKeyProfile* InKeyProfile, ECommonInputType InDesiredInputKeyType, const FPlayerKeyMapping& InOwningPlayerKeyMapping)
{
	CachedOwningEIUserSettings = InOwningInputUserSettings;
	CachedOwningKeyProfile = InKeyProfile;
	CachedDesiredInputKeyType = InDesiredInputKeyType;
	CachedOwningMappingName = InOwningPlayerKeyMapping.GetMappingName();
	CachedOwningMappableKeySlot = InOwningPlayerKeyMapping.GetSlot();
}


FSlateBrush UEMRListDataObjectKeyRemap::GetIconFromCurrentKey() const
{
	check(CachedOwningEIUserSettings);
	
	UCommonInputSubsystem* CommonInputSubsystem = UCommonInputSubsystem::Get(CachedOwningEIUserSettings->GetLocalPlayer());
	check(CommonInputSubsystem)
	
	FSlateBrush OutBrush;
	const bool bHasFoundBrush = UCommonInputPlatformSettings::Get()->TryGetInputBrush(
		OutBrush,
		GetOwningKeyMapping()->GetCurrentKey(),
		CachedDesiredInputKeyType,
		CommonInputSubsystem->GetCurrentGamepadName()
		);
	
	if (!bHasFoundBrush)
	{
		Debug::Print(TEXT("Unable to find an icon for the key ") +
			GetOwningKeyMapping()->GetCurrentKey().ToString() + 
			TEXT(" Empty brush was applied.")
			);
	}
	
	return OutBrush;
}


FPlayerKeyMapping* UEMRListDataObjectKeyRemap::GetOwningKeyMapping() const
{
	check(CachedOwningKeyProfile)
	
	FMapPlayerKeyArgs KeyArgs;
	KeyArgs.MappingName = CachedOwningMappingName;
	KeyArgs.Slot = CachedOwningMappableKeySlot;
	
	return CachedOwningKeyProfile->FindKeyMapping(KeyArgs);
}
