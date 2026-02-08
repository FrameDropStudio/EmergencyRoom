#include "UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "ProximityVoiceLocalPlayerSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"

void UEMRVoiceRosterEntryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);
    ResolveNamedWidgetsByName();

    if (Slider_PlayerVolume)
    {
        Slider_PlayerVolume->SetMinValue(0.0f);
        Slider_PlayerVolume->SetMaxValue(2.0f);
        DefaultSliderBarColor = Slider_PlayerVolume->GetSliderBarColor();
        DefaultSliderHandleColor = Slider_PlayerVolume->GetSliderHandleColor();
        Slider_PlayerVolume->OnValueChanged.RemoveAll(this);
        Slider_PlayerVolume->OnValueChanged.AddDynamic(this, &ThisClass::HandleVolumeChanged);
    }

    if (CommonButton_MuteToggle)
    {
        CommonButton_MuteToggle->OnClicked().RemoveAll(this);
        CommonButton_MuteToggle->OnClicked().AddUObject(this, &ThisClass::HandleMuteClicked);
    }
    else if (Button_MuteToggle)
    {
        Button_MuteToggle->OnClicked.RemoveAll(this);
        Button_MuteToggle->OnClicked.AddDynamic(this, &ThisClass::HandleMuteClicked);
    }

    RefreshSliderFocusFeedback();
}

void UEMRVoiceRosterEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

    CachedEntryData = Cast<UEMRVoiceRosterEntryData>(ListItemObject);
    ApplyEntryData();
}

void UEMRVoiceRosterEntryWidget::NativeOnEntryReleased()
{
    IUserObjectListEntry::NativeOnEntryReleased();
    CachedEntryData = nullptr;
    bIsSelectedEntry = false;
    bIsInFocusPath = false;
    bWasSliderFeedbackActive = false;
    RefreshSelectionState(false);
    RefreshSliderFocusFeedback();
}

void UEMRVoiceRosterEntryWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
    IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);
    bIsSelectedEntry = bIsSelected;
    RefreshSelectionState(bIsSelected);
    RefreshSliderFocusFeedback();
}

void UEMRVoiceRosterEntryWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
    Super::NativeOnAddedToFocusPath(InFocusEvent);
    bIsInFocusPath = true;
    RefreshSliderFocusFeedback();
}

void UEMRVoiceRosterEntryWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
    Super::NativeOnRemovedFromFocusPath(InFocusEvent);
    bIsInFocusPath = false;
    RefreshSliderFocusFeedback();
}

FReply UEMRVoiceRosterEntryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    const FKey PressedKey = InKeyEvent.GetKey();
    const FKey VirtualAcceptKey = EKeys::Virtual_Gamepad_Accept.GetVirtualKey();
    if (PressedKey == EKeys::Gamepad_DPad_Left || PressedKey == EKeys::Gamepad_LeftStick_Left || PressedKey == EKeys::Left)
    {
        AdjustVolume(-0.05f);
        return FReply::Handled();
    }

    if (PressedKey == EKeys::Gamepad_DPad_Right || PressedKey == EKeys::Gamepad_LeftStick_Right || PressedKey == EKeys::Right)
    {
        AdjustVolume(0.05f);
        return FReply::Handled();
    }

    if (PressedKey == EKeys::Gamepad_FaceButton_Bottom || PressedKey == EKeys::Enter || PressedKey == VirtualAcceptKey)
    {
        ToggleMute();
        return FReply::Handled();
    }

    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UEMRVoiceRosterEntryWidget::HandleVolumeChanged(float InValue)
{
    if (bApplyingVolume || !CachedEntryData || !CachedEntryData->GetVoiceSubsystem() || CachedEntryData->GetPlayerId().IsEmpty())
    {
        return;
    }

    const float ClampedValue = FMath::Clamp(InValue, 0.0f, 2.0f);
    CachedEntryData->SetVolume(ClampedValue);
    CachedEntryData->GetVoiceSubsystem()->SetRemotePlayerVolume(CachedEntryData->GetPlayerId(), ClampedValue);
}

void UEMRVoiceRosterEntryWidget::HandleMuteClicked()
{
    ToggleMute();
}

void UEMRVoiceRosterEntryWidget::ResolveNamedWidgetsByName()
{
    if (!WidgetTree)
    {
        return;
    }

    if (!Text_PlayerName)
    {
        Text_PlayerName = WidgetTree->FindWidget<UTextBlock>(TEXT("Text_PlayerName"));
    }

    if (!Slider_PlayerVolume)
    {
        Slider_PlayerVolume = WidgetTree->FindWidget<USlider>(TEXT("Slider_PlayerVolume"));
    }

    if (!CommonButton_MuteToggle)
    {
        CommonButton_MuteToggle = WidgetTree->FindWidget<UEMRFrontendCommonButtonBase>(TEXT("CommonButton_MuteToggle"));
    }

    if (!Button_MuteToggle)
    {
        Button_MuteToggle = WidgetTree->FindWidget<UButton>(TEXT("Button_MuteToggle"));
    }

    if (!Text_MuteLabel)
    {
        Text_MuteLabel = WidgetTree->FindWidget<UTextBlock>(TEXT("Text_MuteLabel"));
    }

    if (!Border_TalkingState)
    {
        Border_TalkingState = WidgetTree->FindWidget<UBorder>(TEXT("Border_TalkingState"));
    }

    if (!Border_RowCard)
    {
        Border_RowCard = WidgetTree->FindWidget<UBorder>(TEXT("Border_RowCard"));
    }
}

void UEMRVoiceRosterEntryWidget::ApplyEntryData()
{
    ResolveNamedWidgetsByName();

    if (!CachedEntryData)
    {
        return;
    }

    if (Text_PlayerName)
    {
        Text_PlayerName->SetText(CachedEntryData->GetDisplayName());
    }

    if (Slider_PlayerVolume)
    {
        bApplyingVolume = true;
        Slider_PlayerVolume->SetValue(CachedEntryData->GetVolume());
        bApplyingVolume = false;
    }

    RefreshMuteLabel();
    RefreshTalkingState(CachedEntryData->IsTalking());
}

void UEMRVoiceRosterEntryWidget::RefreshMuteLabel() const
{
    if (!CachedEntryData)
    {
        return;
    }

    const FText MuteText = CachedEntryData->IsMuted() ? FText::FromString(TEXT("Unmute")) : FText::FromString(TEXT("Mute"));
    if (CommonButton_MuteToggle)
    {
        CommonButton_MuteToggle->SetButtonText(MuteText);
    }

    if (Text_MuteLabel)
    {
        Text_MuteLabel->SetText(MuteText);
    }
}

void UEMRVoiceRosterEntryWidget::RefreshTalkingState(bool bIsTalking) const
{
    if (!Border_TalkingState)
    {
        return;
    }

    Border_TalkingState->SetBrushColor(bIsTalking
        ? FLinearColor(0.12f, 0.82f, 0.28f, 1.0f)
        : FLinearColor(0.22f, 0.22f, 0.22f, 1.0f));
}

void UEMRVoiceRosterEntryWidget::RefreshSelectionState(bool bIsSelected) const
{
    if (!Border_RowCard)
    {
        return;
    }

    Border_RowCard->SetBrushColor(bIsSelected
        ? FLinearColor(0.09f, 0.20f, 0.29f, 0.98f)
        : FLinearColor(0.04f, 0.11f, 0.16f, 0.95f));
}

void UEMRVoiceRosterEntryWidget::RefreshSliderFocusFeedback()
{
    if (!Slider_PlayerVolume)
    {
        return;
    }

    const bool bSliderFeedbackActive = bIsSelectedEntry && bIsInFocusPath;

    Slider_PlayerVolume->SetSliderBarColor(bSliderFeedbackActive ? FocusedSliderBarColor : DefaultSliderBarColor);
    Slider_PlayerVolume->SetSliderHandleColor(bSliderFeedbackActive ? FocusedSliderHandleColor : DefaultSliderHandleColor);
    Slider_PlayerVolume->SetRenderScale(bSliderFeedbackActive ? FVector2D(1.05f, 1.05f) : FVector2D(1.0f, 1.0f));

    if (bSliderFeedbackActive && !bWasSliderFeedbackActive && SliderFocusSound)
    {
        UGameplayStatics::PlaySound2D(this, SliderFocusSound);
    }

    bWasSliderFeedbackActive = bSliderFeedbackActive;
}

void UEMRVoiceRosterEntryWidget::AdjustVolume(float Delta)
{
    if (!CachedEntryData || !CachedEntryData->GetVoiceSubsystem())
    {
        return;
    }

    const float NewVolume = FMath::Clamp(CachedEntryData->GetVolume() + Delta, 0.0f, 2.0f);
    CachedEntryData->SetVolume(NewVolume);
    if (Slider_PlayerVolume)
    {
        bApplyingVolume = true;
        Slider_PlayerVolume->SetValue(NewVolume);
        bApplyingVolume = false;
    }

    CachedEntryData->GetVoiceSubsystem()->SetRemotePlayerVolume(CachedEntryData->GetPlayerId(), NewVolume);
}

void UEMRVoiceRosterEntryWidget::ToggleMute()
{
    if (!CachedEntryData || !CachedEntryData->GetVoiceSubsystem() || CachedEntryData->GetPlayerId().IsEmpty())
    {
        return;
    }

    CachedEntryData->SetMuted(!CachedEntryData->IsMuted());
    CachedEntryData->GetVoiceSubsystem()->SetRemotePlayerMuted(CachedEntryData->GetPlayerId(), CachedEntryData->IsMuted());
    RefreshMuteLabel();
}
