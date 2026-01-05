go# Feature: Create main menu widget class

## Status: APPROVED

## Requirements

### Problem
The player needs a proper main menu screen in the frontend UI that presents core menu choices, even if those choices do not perform actions yet.

### What the Player Can Do
- The player can see a main menu screen with five distinct menu buttons: Lobby, Options, Credits, Report Bug, and Quit.
- The player can click each of these buttons; for now, clicking does not change game state or navigate to other screens.

### Acceptance Criteria
- The main menu screen displays exactly five visible, enabled, clickable buttons: Lobby, Options, Credits, Report Bug, Quit.
- Clicking any of the five buttons produces no gameplay or navigation changes (no errors, no crashes).
- The main menu screen can be opened and closed without UI errors.
- All visual/cosmetic presentation (layout, text, styling, animations) is handled in the Blueprint.

### Out of Scope
- Implementing any actual actions for the five buttons (navigation, quitting, opening screens, etc.).
- Visual redesign or layout changes beyond what is handled in the Blueprint.

### Open Questions
- Do the button labels need to be localized or match existing text style conventions?

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h` - Base class for frontend activatable widgets; main menu should derive from this.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonButtonBase.h` - Common button base used across frontend UI; main menu buttons should use this type.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Example screen widget with multiple bound CommonButtons.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Shows pattern for binding buttons in `NativeOnInitialized`.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.h` - Existing MainMenu screen folder and activatable widget pattern.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.cpp` - Example screen lifecycle hooks.

### Existing Patterns
- Frontend screens subclass `UEMRFrontendCommonActivatableWidgetBase` and bind widgets via `UPROPERTY(meta = (BindWidget))`.
- Button click handlers are typically bound in `NativeOnInitialized()` with `OnClicked().AddUObject(...)`.

### Terminology
- “Frontend” = menu/UI flow before gameplay.
- “CommonButton” = `UEMRFrontendCommonButtonBase` in UMG/Blueprint.
- “ActivatableWidget” = `UEMRFrontendCommonActivatableWidgetBase`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - new C++ widget class for the main menu screen.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - button binding setup and empty handlers.
- `Content/**/WBP_MainMenu.uasset` - reparent the existing Blueprint to the new C++ class (path to be confirmed).

### Data Structures
```cpp
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendMainMenuScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleLobbyButtonClicked();
    UFUNCTION() void HandleOptionsButtonClicked();
    UFUNCTION() void HandleCreditsButtonClicked();
    UFUNCTION() void HandleReportBugButtonClicked();
    UFUNCTION() void HandleQuitButtonClicked();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Lobby;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Options;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Credits;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_ReportBug;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Quit;
};
```

### Implementation Steps
1. Add `UEMRFrontendMainMenuScreenWidget` header and source files in the MainMenu screen folder, matching the existing frontend widget conventions.
2. Implement `NativeOnInitialized()` to bind each button's `OnClicked()` to its corresponding empty handler, using null checks and `RemoveAll(this)` prior to `AddUObject`.
3. Implement empty handler methods for all five buttons (no gameplay or navigation logic).
4. Reparent `WBP_MainMenu` to `UEMRFrontendMainMenuScreenWidget` in the editor.
5. Ensure the Blueprint exposes `CommonButton_Lobby`, `CommonButton_Options`, `CommonButton_Credits`, `CommonButton_ReportBug`, `CommonButton_Quit` with matching names and types.
6. Build the module to confirm the new class compiles.

### WorldEvents
- None. This screen does not dispatch or mutate WorldEvents.

### Critical Constraints
- Do not add gameplay logic, navigation, or state mutations in this screen.
- Keep all five buttons enabled and clickable; any visual behavior remains in Blueprint.
- The widget must derive from `UEMRFrontendCommonActivatableWidgetBase`.

### Edge Cases
- If any bound button is missing in the Blueprint, the widget must not crash; the handler simply won't be bound.
- If `WBP_MainMenu` is not reparented, the new class will not be used and the feature is incomplete.

### Acceptance Criteria
- The new C++ class compiles and can be used as a parent for `WBP_MainMenu`.
- `WBP_MainMenu` is reparented to `UEMRFrontendMainMenuScreenWidget`.
- The five buttons are enabled and clickable with no gameplay or navigation side effects.
- No runtime errors occur when opening/closing the main menu screen.

---

## Assumptions
- [ ] `WBP_MainMenu` exists in `Content/` and can be reparented in the editor.
- [ ] `WBP_MainMenu` exposes five `UEMRFrontendCommonButtonBase` widgets with exact names: `CommonButton_Lobby`, `CommonButton_Options`, `CommonButton_Credits`, `CommonButton_ReportBug`, `CommonButton_Quit`.
- [ ] The `LOD` module already includes all required UI dependencies for CommonUI widgets used in the new class.

---

## Rejected Approaches

### Approach: Leave WBP_MainMenu as a Blueprint-only class
**Tried**: Considered not adding a C++ parent class.
**Failed because**: The feature explicitly requires a new C++ class to reparent the Blueprint.
**Lesson**: Follow established frontend screen patterns by adding a C++ base.

---

## Prototype Validation

### Round 1
**Tested**: Drafted `UEMRFrontendMainMenuScreenWidget` header/cpp with five bound buttons and empty handlers, following existing frontend screen patterns.
**Worked**: Includes and binding pattern align with `UEMRFrontendLobbyScreenWidget` conventions; no missing types identified in code review.
**Failed**: No compile was run in this environment.
**Wrong Assumptions**: None found during the prototype.
**Spec Changes**: Added explicit binding pattern and widget name requirements.

### Round 2
**Tested**: Re-checked header/cpp layout against frontend screen conventions and repeated the binding pattern prototype to verify the exact names and access qualifiers.
**Worked**: The class shape and `BindWidget` fields align with existing screen widgets using `UEMRFrontendCommonButtonBase`.
**Failed**: No compile was run in this environment.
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
