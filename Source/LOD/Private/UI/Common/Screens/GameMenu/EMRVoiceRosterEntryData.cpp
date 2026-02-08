#include "UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h"

#include "ProximityVoiceLocalPlayerSubsystem.h"

void UEMRVoiceRosterEntryData::Initialize(UProximityVoiceLocalPlayerSubsystem* InVoiceSubsystem, const FProximityVoiceRemotePlayerView& InPlayerView)
{
    VoiceSubsystem = InVoiceSubsystem;
    PlayerId = InPlayerView.PlayerId;
    DisplayName = InPlayerView.DisplayName.IsEmpty() ? FText::FromString(InPlayerView.PlayerId) : InPlayerView.DisplayName;
    bIsTalking = InPlayerView.bIsTalking;
    Volume = FMath::Clamp(InPlayerView.Preference.Volume, 0.0f, 2.0f);
    bMuted = InPlayerView.Preference.bMuted;
}

