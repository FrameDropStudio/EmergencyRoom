
# Feature: Add logic to MainMenu Buttons

## Status: APPROVED

## Requirements

### Problem
Players can see the main menu buttons but they do not perform their intended actions yet, which blocks core menu flow like hosting a lobby, opening options, or quitting.

### What the Player Can Do
- The player can click **Lobby** to start hosting a lobby session and enter the lobby flow.
- The player can click **Options** to open the Options screen.
- The player can click **Credits** or **Report Bug** and remain on the main menu (no action yet).
- The player can click **Quit** to see a confirmation prompt; choosing **Yes** exits the game, choosing **No** closes the prompt and returns to the main menu.
- If the player clicks **Lobby** again while a host attempt is already in progress, nothing happens.

### Acceptance Criteria
- Lobby starts the hosting flow when clicked and does not crash or stall the menu.
- While hosting is already in progress, additional Lobby clicks are ignored.
- Options opens the Options screen reliably from the main menu.
- Credits and Report Bug perform no action and do not error.
- Quit shows a Yes/No confirmation; Yes exits the game, No dismisses the prompt and returns to main menu.
- Confirmation title/message are sourced from the string table using the existing project format (same pattern used elsewhere).
- The main menu remains stable and responsive before and after each button interaction.

### Out of Scope
- Implementing Credits or Report Bug screens/flows.
- Visual/layout changes to the main menu or options UI.
- Changes to lobby gameplay rules beyond initiating the host flow.

### Open Questions (if any)
- Which exact string table keys should be used for the Quit confirmation title and message?
- Which widget stack tag should the Options screen be pushed onto (to be set in the editor)?
- Which Options screen widget class should be assigned in the editor?

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - main menu widget class with button handler declarations.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - button binding setup; handlers currently empty.
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - declares `HostLobbySession(APlayerController* OwningPC)`.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - hosting flow implementation.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - UI stack push API + confirm screen API.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - confirm screen push implementation.
- `Source/LOD/Public/UI/Frontend/Utils/EMRFrontendFunctionLibrary.h` - widget class lookup by gameplay tag.
- `Source/LOD/Public/GAS/EMRTags.h` - UI tags for widget stacks and widget types (Frontend, Modal, OptionsScreen, ConfirmScreen).
- `Config/DefaultGame.ini` - `FrontendWidgetMap` includes MainMenu, OptionsScreen, ConfirmScreen mappings.

### Existing Patterns
- Frontend UI screens bind `OnClicked()` in `NativeOnInitialized()`.
- UI navigation uses `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` with `UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(...)`.
- Confirmation prompts use `PushConfirmScreenToModalStackAsync(EConfirmScreenType::YesNo, ...)` with a callback and localized text keys.

### Terminology
- “Frontend” = menu/UI flow outside gameplay.
- “WidgetStack::Frontend / WidgetStack::Modal” = stack tags for screen placement.
- “Confirm Screen” = shared Yes/No/Ok modal prompt.
- “Options Screen” = frontend widget mapped in developer settings.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - add editable properties for options navigation and quit confirmation string keys.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - implement Lobby/Options/Quit handlers and lobby-host gating.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_CAW_MainMenu.uasset` - set editable properties (options stack tag/class, quit confirm string keys) in editor.

### Data Structures
```cpp
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendMainMenuScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    UEMRFrontendMainMenuScreenWidget(const FObjectInitializer& ObjectInitializer);
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleLobbyButtonClicked();
    UFUNCTION() void HandleOptionsButtonClicked();
    UFUNCTION() void HandleCreditsButtonClicked();
    UFUNCTION() void HandleReportBugButtonClicked();
    UFUNCTION() void HandleQuitButtonClicked();

    UPROPERTY(EditDefaultsOnly, Category = "EMR|MainMenu|Options", meta = (Categories = "EMR.UI.WidgetStack"))
    FGameplayTag OptionsScreenStackTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|MainMenu|Options")
    TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> OptionsScreenWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|MainMenu|Quit")
    FString QuitConfirmTitleKey;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|MainMenu|Quit")
    FString QuitConfirmMessageKey;
};
```

### Implementation Steps
1. Update `UEMRFrontendMainMenuScreenWidget` header with editable properties for options stack tag/class and quit confirmation string table keys.
2. Implement a constructor to set a safe default for `OptionsScreenStackTag` (e.g., `EMRTags::UI::WidgetStack::Frontend`) while still allowing editor overrides.
3. In `HandleLobbyButtonClicked`, get `UEMRLobbySessionSubsystem`, ignore clicks when state is `Creating` or `Hosting`, otherwise call `HostLobbySession(GetOwningPlayer())`.
4. In `HandleOptionsButtonClicked`, early-return if the stack tag is invalid or the widget class is null; otherwise push the options widget via `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync`.
5. In `HandleQuitButtonClicked`, call `PushConfirmScreenToModalStackAsync(EConfirmScreenType::YesNo, ...)` using `GetLocalizedText(UIStringTableId, <Key>)`; on `Confirmed`, call `UGameplayStatics::QuitGame`.
6. In the main menu Blueprint, set `OptionsScreenStackTag`, `OptionsScreenWidgetClass`, `QuitConfirmTitleKey`, and `QuitConfirmMessageKey` to the desired values.

### WorldEvents
- None. UI triggers subsystem calls but does not dispatch WorldEvents directly.

### Critical Constraints
- Use `GetLocalizedText(UIStringTableId, Key)` for confirm title/message keys (same string table format used elsewhere).
- Do not add behavior for Credits or Report Bug buttons.
- Ignore Lobby clicks while a host attempt is already in progress (state `Creating` or `Hosting`).
- Options screen navigation must use the editable stack tag and widget class set in the editor.
- UI should only call into subsystems/PC; do not mutate authoritative state directly in the widget.

### Edge Cases
- Missing `UEMRUIManagerSubsystem` or `UEMRLobbySessionSubsystem`: safely no-op.
- Invalid options stack tag or null options widget class: do not push; remain on main menu.
- Empty quit confirm string keys: show confirm with empty title/message (no crash).
- No owning player: hosting and quitting safely no-op.

### Acceptance Criteria
- Lobby button calls `HostLobbySession` and ignores repeated clicks while hosting is already in progress.
- Options button pushes the options screen using the editor-configured stack tag and widget class.
- Quit button shows a Yes/No confirm with localized title/message from string table keys and quits on Yes.
- Credits and Report Bug buttons remain no-ops.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRLobbySessionSubsystem::HostLobbySession` and `GetLobbySessionState` exist and are callable from UI.
- [x] `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` and `PushConfirmScreenToModalStackAsync` exist and accept the required parameters.
- [x] `GetLocalizedText(UIStringTableId, Key)` is the standard localization helper for UI string tables.
- [ ] `WBP_CAW_MainMenu` exposes the new editable properties and can set stack tag/class + string keys in the editor.
- [ ] The desired quit confirm string table keys exist in `/Game/EmergencyRoom/Localization/ST_UI`.
- [ ] `OptionsScreenWidgetClass` is assigned in the Blueprint and points to a valid activatable widget.

---

## Rejected Approaches

### Approach: Hardcode OptionsScreen tag lookup
**Tried**: Use `UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(EMRTags::UI::Widgets::OptionsScreen)` directly in code.  
**Failed because**: Requirement calls for editable widget class and stack tag in the main menu widget.  
**Lesson**: Keep options navigation data-driven via editor-configured properties.

---

## Prototype Validation

### Round 1
**Tested**: Added constructor + properties and implemented Lobby/Options/Quit handlers using `UEMRLobbySessionSubsystem`, `UEMRUIManagerSubsystem`, and `GetLocalizedText` patterns.  
**Worked**: Code shape and API usage align with existing UI patterns; required functions and enums exist.  
**Failed**: No compile/run in this environment.  
**Wrong Assumptions**: None found during the prototype.  
**Spec Changes**: Added editable properties for options navigation and quit confirm keys; defined host-in-progress gating as `Creating` or `Hosting`.

### Round 2
**Tested**: Re-applied the handler implementations and constructor defaults to validate no hidden dependencies or missing includes.  
**Worked**: Includes and call sites remain consistent with existing UI code; no new dependencies discovered.  
**Failed**: No compile/run in this environment.  
**Wrong Assumptions**: None found during the prototype.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1)

### v2
- Added Prototype Validation (Round 2)

---

## Blocker
