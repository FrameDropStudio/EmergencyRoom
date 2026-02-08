#include "UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/UserWidget.h"
#include "Components/Border.h"
#include "Components/ListView.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "CommonListView.h"
#include "Engine/LocalPlayer.h"
#include "GAS/EMRTags.h"
#include "GameFramework/PlayerController.h"
#include "ICommonInputModule.h"
#include "InputCoreTypes.h"
#include "ProximityVoiceLocalPlayerSubsystem.h"
#include "Subsystems/EMRLobbySessionSubsystem.h"
#include "UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"

UEMRGameplayMenuWidget::UEMRGameplayMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    OptionsScreenStackTag = EMRTags::UI::WidgetStack::GameMenu;
    GameMenuStackTag = EMRTags::UI::WidgetStack::GameMenu;
}

void UEMRGameplayMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // Widgets created from editor Python tooling may not appear in the Bind Widgets panel.
    // Resolve them by name so runtime behavior does not depend on Blueprint variable metadata.
    if (WidgetTree)
    {
        if (!Border_LocalMicActivityDot)
        {
            Border_LocalMicActivityDot = WidgetTree->FindWidget<UBorder>(TEXT("Border_LocalMicActivityDot"));
        }

        if (!Text_LocalMicStatusLabel)
        {
            Text_LocalMicStatusLabel = WidgetTree->FindWidget<UTextBlock>(TEXT("Text_LocalMicStatusLabel"));
        }

        if (!CommonListView_VoiceRoster)
        {
            CommonListView_VoiceRoster = WidgetTree->FindWidget<UCommonListView>(TEXT("CommonListView_VoiceRoster"));
        }

        if (!ScrollBox_VoiceRoster)
        {
            ScrollBox_VoiceRoster = WidgetTree->FindWidget<UScrollBox>(TEXT("ScrollBox_VoiceRoster"));
        }

        if (!Text_VoiceRosterHint)
        {
            Text_VoiceRosterHint = WidgetTree->FindWidget<UTextBlock>(TEXT("Text_VoiceRosterHint"));
        }
    }

    if (CommonListView_VoiceRoster && CommonButton_MainMenu)
    {
        CommonButton_MainMenu->SetNavigationRuleExplicit(EUINavigation::Right, CommonListView_VoiceRoster);
    }

    if (CommonListView_VoiceRoster && CommonButton_Options)
    {
        CommonButton_Options->SetNavigationRuleExplicit(EUINavigation::Right, CommonListView_VoiceRoster);
    }

    if (CommonListView_VoiceRoster && CommonButton_BugFeedback)
    {
        CommonButton_BugFeedback->SetNavigationRuleExplicit(EUINavigation::Right, CommonListView_VoiceRoster);
        CommonButton_BugFeedback->SetNavigationRuleExplicit(EUINavigation::Down, CommonListView_VoiceRoster);
    }

    if (CommonListView_VoiceRoster && CommonButton_MainMenu)
    {
        CommonListView_VoiceRoster->SetNavigationRuleExplicit(EUINavigation::Left, CommonButton_MainMenu);
    }

    if (CommonListView_VoiceRoster && CommonButton_BugFeedback)
    {
        CommonListView_VoiceRoster->SetNavigationRuleExplicit(EUINavigation::Up, CommonButton_BugFeedback);
    }

    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Initialized. MainMenu=%s Options=%s BugFeedback=%s"),
        *GetNameSafe(CommonButton_MainMenu),
        *GetNameSafe(CommonButton_Options),
        *GetNameSafe(CommonButton_BugFeedback));

    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Voice widgets. List=%s ScrollFallback=%s MicDot=%s"),
        *GetNameSafe(CommonListView_VoiceRoster),
        *GetNameSafe(ScrollBox_VoiceRoster),
        *GetNameSafe(Border_LocalMicActivityDot));

    auto BindFocusDebug = [this](UEMRFrontendCommonButtonBase* Button, const TCHAR* Label)
    {
        if (!Button)
        {
            UE_LOG(LogTemp, Warning, TEXT("[GameMenu] %s button is missing for focus logging."), Label);
            return;
        }

        Button->OnFocusReceived().AddLambda([this, Button, Label]()
        {
            UE_LOG(LogTemp, Log, TEXT("[GameMenu] Focus received: %s (%s)"), Label, *GetNameSafe(Button));
        });

        Button->OnFocusLost().AddLambda([this, Button, Label]()
        {
            UE_LOG(LogTemp, Log, TEXT("[GameMenu] Focus lost: %s (%s)"), Label, *GetNameSafe(Button));
        });

        Button->OnHovered().AddLambda([this, Button, Label]()
        {
            UE_LOG(LogTemp, Log, TEXT("[GameMenu] Hovered: %s (%s)"), Label, *GetNameSafe(Button));
        });

        Button->OnUnhovered().AddLambda([this, Button, Label]()
        {
            UE_LOG(LogTemp, Log, TEXT("[GameMenu] Unhovered: %s (%s)"), Label, *GetNameSafe(Button));
        });
    };

    BindFocusDebug(CommonButton_MainMenu, TEXT("MainMenu"));
    BindFocusDebug(CommonButton_Options, TEXT("Options"));
    BindFocusDebug(CommonButton_BugFeedback, TEXT("BugFeedback"));

    BackActionHandle = RegisterUIActionBinding(FBindUIActionArgs(ICommonInputModule::GetSettings().GetDefaultBackAction(),
        true,
        FSimpleDelegate::CreateUObject(this, &ThisClass::OnBackBoundActionTriggered)));

    if (CommonButton_MainMenu)
    {
        CommonButton_MainMenu->OnClicked().RemoveAll(this);
        CommonButton_MainMenu->OnClicked().AddUObject(this, &ThisClass::HandleMainMenuClicked);
    }

    if (CommonButton_Options)
    {
        CommonButton_Options->OnClicked().RemoveAll(this);
        CommonButton_Options->OnClicked().AddUObject(this, &ThisClass::HandleOptionsClicked);
    }

    if (CommonButton_BugFeedback)
    {
        CommonButton_BugFeedback->OnClicked().RemoveAll(this);
        CommonButton_BugFeedback->OnClicked().AddUObject(this, &ThisClass::HandleBugFeedbackClicked);
    }
}

void UEMRGameplayMenuWidget::NativeOnActivated()
{
    Super::NativeOnActivated();

    if (CommonButton_MainMenu)
    {
        if (APlayerController* OwningPlayer = GetOwningPlayer())
        {
            CommonButton_MainMenu->SetUserFocus(OwningPlayer);
        }
        CommonButton_MainMenu->SetFocus();
        UE_LOG(LogTemp, Log, TEXT("[GameMenu] Activated -> focus set to MainMenu (%s)."), *GetNameSafe(CommonButton_MainMenu));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMenu] Activated -> MainMenu button missing; focus not set."));
    }

    BindVoiceDelegates();
}

void UEMRGameplayMenuWidget::NativeOnDeactivated()
{
    UnbindVoiceDelegates();
    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Deactivated."));
    Super::NativeOnDeactivated();
}


UWidget* UEMRGameplayMenuWidget::NativeGetDesiredFocusTarget() const
{
    if (CommonButton_MainMenu)
    {
        UE_LOG(LogTemp, Log, TEXT("[GameMenu] Desired focus target: MainMenu (%s)."), *GetNameSafe(CommonButton_MainMenu));
        return CommonButton_MainMenu;
    }

    UE_LOG(LogTemp, Warning, TEXT("[GameMenu] Desired focus target fallback: none (MainMenu missing)."));
    return Super::NativeGetDesiredFocusTarget();
}

FReply UEMRGameplayMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    const FKey PressedKey = InKeyEvent.GetKey();

    const bool bMoveRight = PressedKey == EKeys::Gamepad_DPad_Right
        || PressedKey == EKeys::Gamepad_LeftStick_Right
        || PressedKey == EKeys::Right;

    if (bMoveRight && IsCenterButtonsFocused())
    {
        if (FocusVoiceRosterFirstEntry())
        {
            return FReply::Handled();
        }
    }

    const bool bMoveLeft = PressedKey == EKeys::Gamepad_DPad_Left
        || PressedKey == EKeys::Gamepad_LeftStick_Left
        || PressedKey == EKeys::Left;

    if (bMoveLeft && IsVoiceRosterFocused() && CommonButton_MainMenu)
    {
        if (APlayerController* OwningPlayer = GetOwningPlayer())
        {
            CommonButton_MainMenu->SetUserFocus(OwningPlayer);
        }
        CommonButton_MainMenu->SetFocus();
        return FReply::Handled();
    }

    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

TArray<FProximityVoiceRemotePlayerView> UEMRGameplayMenuWidget::GetVoiceRemotePlayers() const
{
    if (UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem())
    {
        return VoiceSubsystem->GetRemotePlayersView();
    }

    return TArray<FProximityVoiceRemotePlayerView>();
}

bool UEMRGameplayMenuWidget::IsLocalMicActivityDetected() const
{
    if (UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem())
    {
        return VoiceSubsystem->IsLocalMicActive();
    }

    return false;
}

void UEMRGameplayMenuWidget::SetRemotePlayerVoiceVolume(const FString& RemotePlayerId, float InVolume)
{
    if (UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem())
    {
        VoiceSubsystem->SetRemotePlayerVolume(RemotePlayerId, InVolume);
    }
}

void UEMRGameplayMenuWidget::SetRemotePlayerVoiceMuted(const FString& RemotePlayerId, bool bMuted)
{
    if (UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem())
    {
        VoiceSubsystem->SetRemotePlayerMuted(RemotePlayerId, bMuted);
    }
}

UProximityVoiceLocalPlayerSubsystem* UEMRGameplayMenuWidget::ResolveVoiceSubsystem() const
{
    if (const APlayerController* OwningPlayer = GetOwningPlayer())
    {
        if (ULocalPlayer* LocalPlayer = OwningPlayer->GetLocalPlayer())
        {
            return LocalPlayer->GetSubsystem<UProximityVoiceLocalPlayerSubsystem>();
        }
    }

    return nullptr;
}

void UEMRGameplayMenuWidget::BindVoiceDelegates()
{
    UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem();
    if (!VoiceSubsystem)
    {
        return;
    }

    if (!VoiceRosterChangedHandle.IsValid())
    {
        VoiceRosterChangedHandle = VoiceSubsystem->OnVoiceRosterChanged().AddUObject(this, &ThisClass::HandleVoiceRosterChanged);
    }

    if (!VoiceMicActivityChangedHandle.IsValid())
    {
        VoiceMicActivityChangedHandle = VoiceSubsystem->OnLocalMicActivityChanged().AddUObject(this, &ThisClass::HandleLocalMicActivityChanged);
    }

    HandleVoiceRosterChanged();
    HandleLocalMicActivityChanged(VoiceSubsystem->IsLocalMicActive());
}

void UEMRGameplayMenuWidget::UnbindVoiceDelegates()
{
    UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem();
    if (!VoiceSubsystem)
    {
        return;
    }

    if (VoiceRosterChangedHandle.IsValid())
    {
        VoiceSubsystem->OnVoiceRosterChanged().Remove(VoiceRosterChangedHandle);
        VoiceRosterChangedHandle.Reset();
    }

    if (VoiceMicActivityChangedHandle.IsValid())
    {
        VoiceSubsystem->OnLocalMicActivityChanged().Remove(VoiceMicActivityChangedHandle);
        VoiceMicActivityChangedHandle.Reset();
    }
}

void UEMRGameplayMenuWidget::HandleVoiceRosterChanged()
{
    RebuildVoiceRosterWidgets();
    BP_OnVoiceRosterUpdated();
}

void UEMRGameplayMenuWidget::HandleLocalMicActivityChanged(bool bIsMicActive)
{
    UpdateLocalMicActivityDot(bIsMicActive);
    BP_OnLocalMicActivityChanged(bIsMicActive);
}

void UEMRGameplayMenuWidget::RebuildVoiceRosterWidgets()
{
    if (!CommonListView_VoiceRoster && !ScrollBox_VoiceRoster)
    {
        return;
    }

    VoiceRosterItems.Reset();

    UProximityVoiceLocalPlayerSubsystem* VoiceSubsystem = ResolveVoiceSubsystem();
    if (!VoiceSubsystem)
    {
        if (CommonListView_VoiceRoster)
        {
            CommonListView_VoiceRoster->ClearListItems();
            CommonListView_VoiceRoster->RequestRefresh();
        }

        if (Text_VoiceRosterHint)
        {
            Text_VoiceRosterHint->SetText(FText::FromString(TEXT("Voice subsystem unavailable")));
            Text_VoiceRosterHint->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        return;
    }

    const TArray<FProximityVoiceRemotePlayerView> RemotePlayers = VoiceSubsystem->GetRemotePlayersView();
    TArray<UObject*> ListItems;
    ListItems.Reserve(RemotePlayers.Num());

    for (const FProximityVoiceRemotePlayerView& PlayerView : RemotePlayers)
    {
        UEMRVoiceRosterEntryData* EntryData = NewObject<UEMRVoiceRosterEntryData>(this);
        EntryData->Initialize(VoiceSubsystem, PlayerView);
        VoiceRosterItems.Add(EntryData);
        ListItems.Add(EntryData);
    }

    if (CommonListView_VoiceRoster)
    {
        CommonListView_VoiceRoster->SetListItems(ListItems);
        CommonListView_VoiceRoster->RequestRefresh();

        if (ListItems.Num() > 0)
        {
            CommonListView_VoiceRoster->NavigateToIndex(0);
            CommonListView_VoiceRoster->SetSelectedIndex(0);
        }
    }

    // Temporary compatibility path if the old ScrollBox is still in a map/widget variant.
    if (ScrollBox_VoiceRoster)
    {
        ScrollBox_VoiceRoster->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (RemotePlayers.IsEmpty())
    {
        if (Text_VoiceRosterHint)
        {
            Text_VoiceRosterHint->SetText(FText::FromString(TEXT("No remote players connected")));
            Text_VoiceRosterHint->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
    }
    else if (Text_VoiceRosterHint)
    {
        Text_VoiceRosterHint->SetVisibility(ESlateVisibility::Collapsed);
    }
}

bool UEMRGameplayMenuWidget::FocusVoiceRosterFirstEntry()
{
    if (!CommonListView_VoiceRoster || VoiceRosterItems.IsEmpty())
    {
        return false;
    }

    CommonListView_VoiceRoster->SetSelectedIndex(0);
    CommonListView_VoiceRoster->NavigateToIndex(0);

    UObject* FirstItem = VoiceRosterItems[0];
    if (UUserWidget* FirstEntryWidget = CommonListView_VoiceRoster->GetEntryWidgetFromItem<UUserWidget>(FirstItem))
    {
        if (APlayerController* OwningPlayer = GetOwningPlayer())
        {
            FirstEntryWidget->SetUserFocus(OwningPlayer);
        }

        FirstEntryWidget->SetFocus();
        return true;
    }

    if (APlayerController* OwningPlayer = GetOwningPlayer())
    {
        CommonListView_VoiceRoster->SetUserFocus(OwningPlayer);
    }

    CommonListView_VoiceRoster->SetFocus();
    return true;
}

bool UEMRGameplayMenuWidget::IsCenterButtonsFocused() const
{
    const UEMRFrontendCommonButtonBase* MainMenuButton = CommonButton_MainMenu.Get();
    const UEMRFrontendCommonButtonBase* OptionsButton = CommonButton_Options.Get();
    const UEMRFrontendCommonButtonBase* BugFeedbackButton = CommonButton_BugFeedback.Get();

    if (APlayerController* OwningPlayer = GetOwningPlayer())
    {
        return (MainMenuButton && MainMenuButton->HasUserFocus(OwningPlayer))
            || (OptionsButton && OptionsButton->HasUserFocus(OwningPlayer))
            || (BugFeedbackButton && BugFeedbackButton->HasUserFocus(OwningPlayer));
    }

    return (MainMenuButton && MainMenuButton->HasAnyUserFocus())
        || (OptionsButton && OptionsButton->HasAnyUserFocus())
        || (BugFeedbackButton && BugFeedbackButton->HasAnyUserFocus());
}

bool UEMRGameplayMenuWidget::IsVoiceRosterFocused() const
{
    if (CommonListView_VoiceRoster && CommonListView_VoiceRoster->HasAnyUserFocus())
    {
        return true;
    }

    if (!CommonListView_VoiceRoster)
    {
        return false;
    }

    for (UEMRVoiceRosterEntryData* Item : VoiceRosterItems)
    {
        if (!Item)
        {
            continue;
        }

        if (UUserWidget* EntryWidget = CommonListView_VoiceRoster->GetEntryWidgetFromItem<UUserWidget>(Item))
        {
            if (EntryWidget->HasAnyUserFocus())
            {
                return true;
            }
        }
    }

    return false;
}

void UEMRGameplayMenuWidget::UpdateLocalMicActivityDot(bool bIsMicActive)
{
    if (Border_LocalMicActivityDot)
    {
        Border_LocalMicActivityDot->SetBrushColor(bIsMicActive
            ? FLinearColor(0.12f, 0.82f, 0.28f, 1.0f)
            : FLinearColor(0.28f, 0.28f, 0.28f, 1.0f));
    }

    if (Text_LocalMicStatusLabel)
    {
        Text_LocalMicStatusLabel->SetText(bIsMicActive
            ? FText::FromString(TEXT("Mic Active"))
            : FText::FromString(TEXT("Mic Idle")));
    }
}

void UEMRGameplayMenuWidget::HandleMainMenuClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[GameMenu] MainMenu clicked. OwnerPC=%s"), *GetNameSafe(GetOwningPlayer()));

    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        if (!UIManagerSubsystem->GetPrimaryLayoutWidget())
        {
            UE_LOG(LogTemp, Warning, TEXT("[GameMenu] MainMenu click: PrimaryLayoutWidget is null; confirm screen may not appear."));
        }

        UE_LOG(LogTemp, Log, TEXT("[GameMenu] MainMenu click: pushing confirm screen (Title='%s', Message='%s')."),
            *MainMenuConfirmTitle.ToString(),
            *MainMenuConfirmMessage.ToString());

        UIManagerSubsystem->PushConfirmScreenToModalStackAsync(
            EConfirmScreenType::YesNo,
            MainMenuConfirmTitle,
            MainMenuConfirmMessage,
            [this](EConfirmScreenButtonType ClickedButtonType)
            {
                UE_LOG(LogTemp, Log, TEXT("[GameMenu] Confirm result: %d"), static_cast<int32>(ClickedButtonType));

                if (ClickedButtonType != EConfirmScreenButtonType::Confirmed)
                {
                    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Confirm canceled."));
                    return;
                }

                if (UEMRLobbySessionSubsystem* LobbySessionSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbySessionSubsystem>() : nullptr)
                {
                    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Returning to frontend via LobbySessionSubsystem."));
                    LobbySessionSubsystem->ReturnToFrontend(GetOwningPlayer());
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("[GameMenu] LobbySessionSubsystem missing; cannot return to frontend."));
                }
            });
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMenu] MainMenu click: UIManagerSubsystem missing; confirm not pushed."));
    }
}

void UEMRGameplayMenuWidget::HandleOptionsClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Options clicked. StackTagValid=%d ClassNull=%d"),
        OptionsScreenStackTag.IsValid() ? 1 : 0,
        OptionsScreenWidgetClass.IsNull() ? 1 : 0);

    if (OptionsScreenWidgetClass.IsNull() || !OptionsScreenStackTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMenu] Options click ignored: invalid stack tag or widget class."));
        return;
    }

    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        if (!UIManagerSubsystem->GetPrimaryLayoutWidget())
        {
            UE_LOG(LogTemp, Warning, TEXT("[GameMenu] Options click: PrimaryLayoutWidget is null; options may not appear."));
        }

        UE_LOG(LogTemp, Log, TEXT("[GameMenu] Options click: pushing Options screen."));
        UIManagerSubsystem->PushSoftWidgetToStackAsync(
            OptionsScreenStackTag,
            OptionsScreenWidgetClass,
            [](EAsyncPushWidgetState InPushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
            {
                UE_LOG(LogTemp, Log, TEXT("[GameMenu] Options push state=%d widget=%s"),
                    static_cast<int32>(InPushState),
                    *GetNameSafe(PushedWidget));
            });
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[GameMenu] Options click: UIManagerSubsystem missing; options not pushed."));
    }
}

void UEMRGameplayMenuWidget::HandleBugFeedbackClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Bug/Feedback clicked (no-op)."));
}

void UEMRGameplayMenuWidget::OnBackBoundActionTriggered()
{
    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Back action triggered; removing menu from stack. Tag=%s"), *GameMenuStackTag.ToString());
	
    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        UIManagerSubsystem->RemoveWidgetFromStack(GameMenuStackTag, this);
    }
}
