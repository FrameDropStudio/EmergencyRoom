


#include "UI/Frontend/EMRGameUserSettings.h"


UEMRGameUserSettings::UEMRGameUserSettings()
	: OverallVolume(1.f)
{
	
}


UEMRGameUserSettings* UEMRGameUserSettings::Get()
{
	if (GEngine)
	{
		return CastChecked<UEMRGameUserSettings>(GEngine->GetGameUserSettings());
	}
	
	return nullptr;
}


void UEMRGameUserSettings::SetOverallVolume(float InVolume)
{
	OverallVolume = InVolume;
	
	// The actual logic for controlling the volume goes here
}
