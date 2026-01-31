# Feature: Add Escape Option

## Status: APPROVED

## Requirements

### Problem
Players need a way to open an in-game menu without pausing gameplay, using a remappable input action.

### What the Player Can Do
- Press a designated InputAction (chosen in editor and remappable like other inputs) to open/close the in-game menu.
- See a menu built as an `EMRFrontendCommonActivatableWidgetBase` with exactly three buttons: Main Menu, Options, Bug/Feedback.
- Choose Main Menu to see a confirmation prompt; confirming returns that player to the main menu.
- Choose Options to open `EMROptionsScreenWidget`, behaving the same way as in Frontend.
- Choose Bug/Feedback and nothing happens (no navigation or crash).

### Acceptance Criteria
- The same remappable InputAction toggles the menu open/closed during gameplay.
- The game is not paused when the menu is open.
- The menu widget derives from `UEMRFrontendCommonActivatableWidgetBase` and shows only the three buttons requested.
- Main Menu triggers a confirm dialog; confirming returns only the local player to main menu.
- If it’s not possible to keep clients in-session when the host returns to main menu, it’s acceptable that all clients return to main menu.
- Options opens `EMROptionsScreenWidget` with the same behavior as in Frontend.
- Bug/Feedback is a no-op and does not cause errors.
- The confirmation dialog appears as a modal UI overlay (player-facing behavior).
- The menu is allowed to open even if other modal screens are already open.

### Out of Scope
- Implementing bug/feedback submission.
- Adding new options features or modifying options behavior.
- Broad UI re-design beyond the new menu widget.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - defines input action properties and mapping context references.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - binds Enhanced Input actions and mapping contexts.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - references primary layout and widget stack tag.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - ensures primary layout and manages HUD UI.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - APIs for pushing widgets and confirm screens.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - widget stack and confirm logic.
- `Source/LOD/Public/UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h` - registers widget stacks by gameplay tag.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - button binding pattern and options/confirm fields.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - options push + confirm dialog pattern.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.h` - options screen class.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.cpp` - options lifecycle and back handling.
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp` - derives remappable key list from Enhanced Input mappable keys.
- `Source/LOD/Public/UI/Frontend/Screens/EMRConfirmScreenWidget.h` - confirm screen types.
- `Source/LOD/Private/UI/Frontend/Screens/EMRConfirmScreenWidget.cpp` - confirm screen behavior.
- `Source/LOD/Public/GAS/EMRTags.h` - widget stack tags (Frontend, GameMenu, GameHud, Modal).
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - `ReturnToFrontend` flow used for main menu travel.

### Existing Patterns
- Frontend screens subclass `UEMRFrontendCommonActivatableWidgetBase` and bind `UEMRFrontendCommonButtonBase` in `NativeOnInitialized`.
- Options screen is pushed via `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync`.
- Confirmation dialogs use `UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync`.
- Returning to main menu from lobby uses `UEMRLobbySessionSubsystem::ReturnToFrontend` after confirm.

### Terminology
- **Widget Stacks**: `EMRTags::UI::WidgetStack::{Frontend, GameMenu, GameHud, Modal}`
- **Confirm Screen**: `UEMRConfirmScreenWidget` with `EConfirmScreenType` and `EConfirmScreenButtonType`
- **Primary Layout**: `UEMRCommonPrimaryLayoutWidget` managed by `UEMRUIManagerSubsystem`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` (new)
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` (new)
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`

### Data Structures
```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRGameplayMenuWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION()
    void HandleMainMenuClicked();

    UFUNCTION()
    void HandleOptionsClicked();

    UFUNCTION()
    void HandleBugFeedbackClicked();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_MainMenu = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Options = nullptr;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_BugFeedback = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Options", meta = (Categories = "EMR.UI.WidgetStack"))
    FGameplayTag OptionsScreenStackTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Options")
    TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> OptionsScreenWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|MainMenu")
    FText MainMenuConfirmTitle;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|MainMenu")
    FText MainMenuConfirmMessage;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> ToggleGameMenuInputAction = nullptr;

void HandleToggleGameMenuInput(const FInputActionValue& InputActionValue);
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
private:
    void ToggleGameplayMenu();
    void ShowGameplayMenu();
    void HideGameplayMenu();

    UEMRFrontendCommonActivatableWidgetBase* GetActiveGameMenuWidget() const;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
    FGameplayTag GameMenuStackTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
    TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> GameMenuWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<UEMRFrontendCommonActivatableWidgetBase> ActiveGameMenuWidget = nullptr;

    int32 GameMenuPushId = 0;
```

### Implementation Steps
1. **Add gameplay menu widget class**
   - Create `UEMRGameplayMenuWidget` deriving from `UEMRFrontendCommonActivatableWidgetBase`.
   - Default `OptionsScreenStackTag` to `EMRTags::UI::WidgetStack::GameMenu` in the constructor.
   - Bind three buttons in `NativeOnInitialized` and hook their click handlers.
   - **Main Menu**: call `UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync` (Yes/No). On confirm, call `UEMRLobbySessionSubsystem::ReturnToFrontend(GetOwningPlayer())`.
   - **Options**: call `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` using `OptionsScreenStackTag` + `OptionsScreenWidgetClass`.
   - **Bug/Feedback**: no-op.
2. **Add toggle logic to player controller**
   - Add `GameMenuStackTag` and `GameMenuWidgetClass` properties, defaulting the tag to `EMRTags::UI::WidgetStack::GameMenu`.
   - Add `ActiveGameMenuWidget` and `GameMenuPushId` for async safety.
   - Implement `ToggleGameplayMenu`:
     - Ensure local controller.
     - Ensure primary layout via `UEMRUIManagerSubsystem::EnsurePrimaryLayout` with `PrimaryLayoutWidgetClass` (if valid).
     - If `GetActiveGameMenuWidget()` returns a widget → remove that widget from the stack (this closes Options first, then menu on the next toggle).
     - Otherwise → `ShowGameplayMenu`.
   - Implement `ShowGameplayMenu`:
     - Validate `GameMenuWidgetClass` and `GameMenuStackTag`.
     - Use `PushSoftWidgetToStackAsync` to create/push the menu, store `ActiveGameMenuWidget` on `AfterPush` only if `GameMenuPushId` matches.
   - Implement `HideGameplayMenu`:
     - Deactivate widget if active, remove from stack via `UEMRUIManagerSubsystem::RemoveWidgetFromStack`, clear pointer, increment `GameMenuPushId`.
   - Implement `GetActiveGameMenuWidget` by reading `UEMRUIManagerSubsystem::GetPrimaryLayoutWidget()->FindWidgetStackByTag(GameMenuStackTag)->GetActiveWidget()` and casting to `UEMRFrontendCommonActivatableWidgetBase`.
3. **Bind InputAction on player character**
   - Add `ToggleGameMenuInputAction` property (EditDefaultsOnly).
   - In `SetupPlayerInputComponent`, bind `ToggleGameMenuInputAction` to `HandleToggleGameMenuInput` on `ETriggerEvent::Started`.
   - Implement `HandleToggleGameMenuInput` to call `AEMRPlayerController::ToggleGameplayMenu` for local controller only.
4. **Editor wiring (non-code)**
   - Assign `ToggleGameMenuInputAction` on the player character blueprint and add it to `GameplayInputMappingContext` with **Player Mappable** metadata (so it appears in Options remap).
   - Assign `GameMenuWidgetClass` on the player controller blueprint.
   - Create a widget BP derived from `UEMRGameplayMenuWidget` with three bound buttons and set confirm texts + options class.
   - Ensure the primary layout includes a stack registered for `EMRTags::UI::WidgetStack::GameMenu` and the modal stack for confirm screens.

### WorldEvents
- None. This feature is UI-only and does not mutate gameplay state via WorldEvents.

### Critical Constraints
- Must not pause the game when opening the menu.
- Use `EMR.UI.WidgetStack.GameMenu` for the gameplay menu and the **Modal** stack for confirm screens.
- The same InputAction must toggle open/close and be remappable via the Options screen.
- Menu must be allowed to open even if other modal screens are already open (no blocking logic).

### Edge Cases
- `GameMenuWidgetClass` unset or `GameMenuStackTag` invalid → ignore input.
- UI manager or primary layout missing → no crash, just no menu.
- Rapid toggle input → prevent stale async push via `GameMenuPushId`.
- Options screen class unset → ignore Options click.
- Toggle while Options screen is active → remove active widget first, revealing menu.
- Host returns to main menu → session likely ends for all clients (acceptable fallback).

### Acceptance Criteria
- The same remappable InputAction toggles the menu open/closed during gameplay.
- The game is not paused when the menu is open.
- The menu widget derives from `UEMRFrontendCommonActivatableWidgetBase` and shows only the three buttons requested.
- Main Menu triggers a confirm dialog; confirming returns only the local player to main menu.
- If it’s not possible to keep clients in-session when the host returns to main menu, it’s acceptable that all clients return to main menu.
- Options opens `EMROptionsScreenWidget` with the same behavior as in Frontend.
- Bug/Feedback is a no-op and does not cause errors.
- The confirmation dialog appears as a modal UI overlay (player-facing behavior).
- The menu is allowed to open even if other modal screens are already open.

---

## Assumptions
- [x] `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` accepts `(FGameplayTag, TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase>)` as used in existing screens.
- [x] `EMRTags::UI::WidgetStack::GameMenu` exists and is valid.
- [x] `UCommonActivatableWidgetContainerBase::GetActiveWidget` is available in UE 5.7 for GameMenu stack inspection.
- [ ] Primary layout widget registers a `GameMenu` stack tag at runtime.
- [ ] `UEMRLobbySessionSubsystem::ReturnToFrontend` is safe to call from gameplay maps (Night Shift/Hub) to return to the frontend map.
- [ ] The new InputAction is configured as **Player Mappable** so Options remapping picks it up.
- [ ] The gameplay menu widget blueprint is created with bound buttons and assigned via `GameMenuWidgetClass`.

---

## Rejected Approaches
### Approach: Pause the game when menu opens
**Tried**: Considered calling `SetPause` / pausing the world when menu activates.  
**Failed because**: Requirement explicitly says the game must not pause.  
**Lesson**: The menu must be a UI overlay only; gameplay continues.

### Approach: Reuse Frontend widget stack
**Tried**: Considered pushing the gameplay menu to `EMR.UI.WidgetStack.Frontend`.  
**Failed because**: Frontend stack is intended for main menu/lobby flow; gameplay menu should live in `GameMenu` to avoid mixing flows.  
**Lesson**: Use the dedicated GameMenu stack and keep frontend flow separate.

---

## Prototype Validation
### Round 1
**Tested**: Included `EMRUIManagerSubsystem`, `EMRFrontendCommonActivatableWidgetBase`, and `EMRTags` in a scratch `.cpp` to confirm the `PushSoftWidgetToStackAsync` signature and `EMRTags::UI::WidgetStack::GameMenu` availability.  
**Worked**: Header includes and function signature usage matched existing UI patterns.  
**Failed**: No runtime validation performed (no build/run in this environment).  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Added explicit use of `GameMenu` stack + async push guard (`GameMenuPushId`).

### Round 2
**Tested**: Included `Widgets/CommonActivatableWidgetContainer.h` in a scratch `.cpp` and called `GetActiveWidget()` to validate active-widget inspection for toggle behavior.  
**Worked**: `GetActiveWidget()` is present and usable for stack inspection.  
**Failed**: No runtime validation performed (no build/run in this environment).  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Toggle now removes the currently active GameMenu widget first (Options closes before menu).

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype validation notes.

### v2
- Refined toggle behavior to close the active widget on the GameMenu stack first and added Round 2 prototype validation.

---

## Blocker
