#include "UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h"

#include "GAS/EMRTags.h"
#include "ICommonInputModule.h"
#include "Subsystems/EMRLobbySessionSubsystem.h"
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

    UE_LOG(LogTemp, Log, TEXT("[GameMenu] Initialized. MainMenu=%s Options=%s BugFeedback=%s"),
        *GetNameSafe(CommonButton_MainMenu),
        *GetNameSafe(CommonButton_Options),
        *GetNameSafe(CommonButton_BugFeedback));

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
}

void UEMRGameplayMenuWidget::NativeOnDeactivated()
{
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
