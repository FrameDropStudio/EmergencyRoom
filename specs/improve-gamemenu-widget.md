# Feature: Improve GameMenu widget

## Status: APPROVED

## Requirements

### Problem
When playing with a gamepad, the in-game menu’s voice roster controls are hard to use: moving right from center menu buttons can lose focus, entering the volume control currently causes unintended behavior, and back action can close the full menu instead of letting the player step out of slider editing and continue menu navigation.

### What the Player Can Do
- The player can open the game menu and reliably move focus between center action buttons and the voice roster panel using gamepad directional input.
- If the voice roster is empty, moving right from center buttons keeps focus on the current center button.
- When the player moves focus from center buttons into the voice roster, focus lands on the row’s slider control.
- With the slider focused, confirm input explicitly activates slider-edit mode.
- While slider-edit mode is active, the player can use left/right inputs to control slider value.
- While slider-edit mode is active, back input exits slider-edit mode but keeps the game menu open.
- After exiting slider-edit mode, the player can continue navigating to other row controls (such as mute) and back to center buttons.
- Back input from normal menu navigation (outside slider-edit mode) still closes/leaves the game menu as usual.

### Acceptance Criteria
- Pressing right from any center button focuses a valid voice-roster slider when entries exist.
- Pressing right from center buttons does not change focus when the voice roster has no entries.
- Entering voice roster focus does not change slider value until slider-edit mode is activated via confirm.
- Left/right input changes slider value only while slider-edit mode is active.
- Back input during slider-edit mode exits that mode and does not close the game menu.
- After slider-edit mode is exited, gamepad navigation to mute and back to center buttons works.
- Back input in normal (non-edit) menu navigation closes/leaves the game menu.
- Behavior remains correct across repeated game menu open/close cycles.

### Out of Scope
- Changing proximity voice backend behavior (mute/volume networking/subsystem rules).
- Redesigning the visual layout/theme of the game menu.
- Adding new gameplay menu actions beyond fixing gamepad navigation/interaction flow.
- Keyboard/mouse UX redesign beyond preserving existing behavior.

### Open Questions (if any)
- None

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Owns game menu focus handoff, explicit navigation rules, and back-action behavior that currently closes the menu.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - Declares voice-roster focus helpers and UI action binding points that define menu-level interaction boundaries.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp` - Currently consumes left/right and confirm in `NativeOnKeyDown`; this is where slider/mute/back interaction behavior must be corrected.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h` - Defines per-row state flags and widget references relevant to explicit slider-edit mode behavior.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonListEntryWidgetBase.cpp` - Existing project pattern for gamepad focus routing inside list entries (`BP_GetWidgetToFocusForGamepad`) used by option entries.
- `Source/LOD/Private/UI/Frontend/Core/EMRCommonListEntryWidgetScalar.cpp` - Existing slider entry pattern in options screen; precedent for separating focus/selection from value change.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.cpp` - Demonstrates list-view selection/navigation lifecycle and back-action behavior in a mature menu screen.

### Existing Patterns
- Menu-level back action is bound through CommonUI action binding and currently removes the gameplay menu from its widget stack.
- List entries in options use a shared base class to handle gamepad focus targeting rather than ad hoc per-widget routing.
- Options scalar sliders update from slider events after entry selection/focus context is established, rather than from unconditional directional interception.
- `WBP_CAW_GameMenu` and `WBP_CAW_VoiceRosterEntry` event graphs only contain disabled `PreConstruct`/`Construct`/`Tick` nodes; no active Blueprint key-input overrides are present.
- `WBP_CAW_GameMenu` list view uses `WBP_CAW_VoiceRosterEntry` as `EntryWidgetClass` and explicit left navigation back to `CommonButton_MainMenu`.

### Terminology
- `Game Menu` = in-game pause/menu overlay widget (`UEMRGameplayMenuWidget`).
- `Voice roster` = top-right list view of remote players (`CommonListView_VoiceRoster` with `UEMRVoiceRosterEntryWidget` rows).
- `Center buttons` = Main Menu / Options / Bug-Feedback buttons in the middle panel.
- `Back action` = CommonUI default back input currently used to close/deactivate the menu.
- `Slider-edit mode` = explicit interaction state where left/right should modify slider value.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp`
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp`

### Data Structures
Add explicit voice-entry interaction helpers and menu back-routing helpers.

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h
public:
    bool FocusPrimaryVoiceControl();
    bool IsSliderEditModeActive() const;
    bool TryExitSliderEditModeFromBack();

private:
    UFUNCTION()
    void HandleSliderControllerCaptureBegin();

    UFUNCTION()
    void HandleSliderControllerCaptureEnd();

    UPROPERTY(Transient)
    bool bIsSliderEditModeActive = false;
```

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h
private:
    bool TryHandleVoiceRosterBackAction();
    UEMRVoiceRosterEntryWidget* GetFocusedVoiceRosterEntryWidget() const;
```

```cpp
// Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp
void UEMRVoiceRosterEntryWidget::NativeOnInitialized()
{
    ...
    Slider_PlayerVolume->SetStepSize(0.05f);
    Slider_PlayerVolume->IsFocusable = true;
    Slider_PlayerVolume->RequiresControllerLock = true;
    Slider_PlayerVolume->SynchronizeProperties();

    Slider_PlayerVolume->OnControllerCaptureBegin.AddDynamic(this, &ThisClass::HandleSliderControllerCaptureBegin);
    Slider_PlayerVolume->OnControllerCaptureEnd.AddDynamic(this, &ThisClass::HandleSliderControllerCaptureEnd);

    // Wire deterministic gamepad navigation between slider and mute control.
    Slider_PlayerVolume->SetNavigationRuleExplicit(EUINavigation::Right, CommonButton_MuteToggle);
    CommonButton_MuteToggle->SetNavigationRuleExplicit(EUINavigation::Left, Slider_PlayerVolume);
}

bool UEMRVoiceRosterEntryWidget::TryExitSliderEditModeFromBack()
{
    if (!bIsSliderEditModeActive)
    {
        return false;
    }

    // Move focus off slider to end controller capture mode.
    ...
    return true;
}
```

```cpp
// Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp
FReply UEMRGameplayMenuWidget::NativeOnKeyDown(...)
{
    if (bMoveRight && IsCenterButtonsFocused())
    {
        if (FocusVoiceRosterFirstEntry())
        {
            return FReply::Handled();
        }

        // Keep current center button focus when roster has no entries.
        return FReply::Handled();
    }
    ...
}

void UEMRGameplayMenuWidget::OnBackBoundActionTriggered()
{
    if (TryHandleVoiceRosterBackAction())
    {
        return;
    }

    // Existing menu close behavior.
    ...
}
```

### Implementation Steps
1. Extend `UEMRVoiceRosterEntryWidget` with slider-edit state tracking (`bIsSliderEditModeActive`) and helper methods to:
   - Focus slider first when row is entered.
   - Exit slider-edit mode on back by moving focus away from slider.
2. Configure `Slider_PlayerVolume` for gamepad lock behavior:
   - Ensure it is focusable.
   - Enable controller lock mode (`RequiresControllerLock = true`).
   - Bind `OnControllerCaptureBegin/End` to track edit mode.
   - Re-apply controller-lock/focusability settings in `NativeOnListItemObjectSet()` to harden behavior when list entries are recycled/rebound.
3. Add explicit row-level widget navigation links in C++:
   - Slider right -> mute control.
   - Mute control left -> slider.
   - Support both `CommonButton_MuteToggle` and fallback `Button_MuteToggle` variants.
4. Remove direct row-level left/right/confirm interception that currently forces immediate slider changes or mute toggles from `NativeOnKeyDown`; rely on focused widget semantics (slider/button) instead.
5. Update `UEMRGameplayMenuWidget::FocusVoiceRosterFirstEntry()` to focus the first row’s slider (or row fallback if slider is unavailable).
6. Update `UEMRGameplayMenuWidget::NativeOnKeyDown()` so right input from center buttons is consumed when voice roster has no items, preserving current button focus.
7. Add menu-level back interception:
   - If focused voice entry reports active slider-edit mode, back exits slider-edit mode and keeps menu open.
   - Otherwise preserve existing menu-close behavior.
8. Verify existing left navigation from roster area to center buttons remains functional through current `IsVoiceRosterFocused()` + `bMoveLeft` path.
9. Update roster-focus detection to include focused descendants:
   - Use `HasFocusedDescendants()` for list view and entry widgets (not only `HasAnyUserFocus()`), so slider-child focus is treated as roster focus.
10. Update focused-entry resolution to fallback on currently selected list item when direct focus lookup misses:
   - `GetFocusedVoiceRosterEntryWidget()` should return selected entry widget if no direct focused entry is found.

### WorldEvents
- No new gameplay WorldEvents are introduced.
- Voice roster interactions remain UI-local and call existing `UProximityVoiceLocalPlayerSubsystem` APIs (`SetRemotePlayerVolume`, `SetRemotePlayerMuted`).
- No server-authoritative gameplay state mutation path is changed by this feature.

### Critical Constraints
- `OnBackBoundActionTriggered()` must only bypass menu close while slider-edit mode is active on a focused voice entry.
- No direct gameplay state authority changes in UI widgets.
- Keep menu navigation deterministic for gamepad users regardless of roster population size.
- Preserve existing voice subsystem delegate binding/unbinding lifecycle in `UEMRGameplayMenuWidget`.
- Keep implementation isolated to game-menu UI layer; no changes to proximity voice plugin runtime contracts.

### Edge Cases
- Voice roster empty: right from center buttons is consumed; focus remains on current center button.
- Voice roster item exists but slider widget missing in an asset variant: fallback focus target is mute button or row widget.
- Back pressed while voice roster focused but slider-edit mode inactive: normal menu close must still occur.
- Roster refresh while focused entry is rebuilt: helper functions must tolerate stale entry widgets and safely return false.
- Mouse/keyboard interaction remains unchanged where possible; gamepad-specific behavior should not regress pointer flows.
- Slider widget has focus while entry/list does not report `HasAnyUserFocus()`: roster checks must rely on focused descendants to avoid false negatives.

### Acceptance Criteria
- Right from center buttons with non-empty roster focuses first row slider.
- Right from center buttons with empty roster keeps center button focus.
- Slider value does not change until confirm enters slider-edit mode.
- Left/right change slider only during active slider-edit mode.
- Back during slider-edit mode exits edit mode and keeps menu open.
- After exiting edit mode, user can navigate to mute and back to center buttons.
- Back in normal menu navigation closes the game menu.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `USlider` supports controller-lock interaction (`RequiresControllerLock`) and runtime synchronization from C++.
- [x] `USlider` exposes `OnControllerCaptureBegin`/`OnControllerCaptureEnd` delegates usable for edit-mode tracking.
- [x] `UCommonListView::GetEntryWidgetFromItem<T>` can retrieve `UEMRVoiceRosterEntryWidget` for focused-row back interception.
- [x] `SetNavigationRuleExplicit` between `USlider` and mute widgets compiles and can be wired from C++ (no blueprint-only dependency).
- [x] Runtime widget assets use the expected classes and wiring (`WBP_CAW_GameMenu` -> entry class `WBP_CAW_VoiceRosterEntry`) verified via Unreal Python export.
- [x] Runtime widget blueprints do not contain active Blueprint key handling overrides that would supersede C++ menu/entry key behavior.
- [x] Re-applying slider controller-lock settings in `NativeOnListItemObjectSet()` compiles and is feasible.
- [ ] `HasFocusedDescendants()` based focus detection fully resolves slider-focused back/navigation behavior in live gamepad playtest.

## Rejected Approaches

### Approach: Keep row-level `NativeOnKeyDown` volume/mute interception
**Tried**: Continue handling left/right/confirm directly in `UEMRVoiceRosterEntryWidget::NativeOnKeyDown`.  
**Failed because**: This is the source of unintended value changes and confirm-to-mute behavior when the player expects explicit slider edit activation.  
**Lesson**: Let focused controls (slider/button) own interaction semantics; keep row key interception minimal.

### Approach: Rely on Blueprint-authored slider/mute navigation links only
**Tried**: Keep slider-to-mute navigation unspecified in C++ and depend on widget asset setup.  
**Failed because**: It leaves behavior dependent on per-asset configuration drift and does not guarantee deterministic gamepad flow in all variants.  
**Lesson**: Wire critical navigation rules in C++ for this feature path and keep asset variance as fallback only.

### Approach: Detect roster focus using only `HasAnyUserFocus()`
**Tried**: Determine whether roster area is focused only from direct-focus checks on list/entry widgets.  
**Failed because**: Slider-focus can live on child widgets, which can bypass direct-focus checks and cause back handling to close the menu instead of exiting slider edit.  
**Lesson**: Include focused-descendant checks and selected-entry fallback in roster focus resolution.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype edits in game-menu/voice-entry widgets to add slider controller lock state tracking, focused-row back interception, and right-input consumption when roster is empty.  
**Worked**: Prototype compiled successfully using Rider MCP targeted build for modified files; API usage (`RequiresControllerLock`, slider capture delegates, focused entry helpers) is feasible.  
**Failed**: Runtime behavior in-editor was not exercised in this phase, so final navigation polish details remain implementation-time validation points.  
**Wrong Assumptions**: None invalidated in compile-phase prototype.  
**Spec Changes**: Locked in controller-lock based slider-edit model and explicit menu back interception strategy.

### Round 2
**Tested**: Extended temporary prototype to add explicit `SetNavigationRuleExplicit` wiring between slider and mute controls (both common-button and fallback button paths), while retaining back interception and slider-lock model.  
**Worked**: Prototype compiled successfully using Rider MCP targeted build for modified files; explicit C++ navigation wiring is feasible.  
**Failed**: End-to-end runtime focus behavior is still unverified in PIE/gamepad test and remains a Developer validation item.  
**Wrong Assumptions**: Initial assumption that slider<->mute navigation must depend on existing blueprint nav setup was invalidated.  
**Spec Changes**: Updated Implementation Steps and Assumptions to require explicit C++ nav wiring for slider/mute traversal.

### Round 3
**Tested**: Used Unreal Python MCP to export `WBP_CAW_GameMenu` and `WBP_CAW_VoiceRosterEntry` to text, validated event-graph/widget-tree setup, and compile-tested a temporary `HasFocusedDescendants()` + selected-entry fallback focus-resolution patch in `EMRGameplayMenuWidget.cpp`.  
**Worked**: Export confirmed no active Blueprint key-input overrides; list/entry asset wiring is as expected; focused-descendant patch compiles successfully via Rider MCP targeted build.  
**Failed**: PIE runtime inspection is unavailable from current Python bridge session, so behavior confirmation still depends on in-game gamepad playtest.  
**Wrong Assumptions**: Assumption that direct-focus checks (`HasAnyUserFocus`) are sufficient for slider-focused state is likely wrong.  
**Spec Changes**: Added focused-descendant and selected-entry fallback requirements to Implementation Steps/Edge Cases.

### Round 4
**Tested**: Compile-tested a temporary patch that re-applies slider controller-lock/focusability settings in `NativeOnListItemObjectSet()` (in addition to initialization) to cover entry rebind/recycle scenarios.  
**Worked**: Patch compiled successfully via Rider MCP targeted build and does not require asset-side edits.  
**Failed**: Runtime behavior still requires in-game validation because PIE world/session is not available through current bridge context.  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Added list-item-rebind hardening step for slider configuration.

## Changelog
- v0.1: Added initial Technical Specs, assumptions, rejected approach notes, and Round 1 prototype validation.
- v0.2: Added Round 2 prototype findings and made slider<->mute navigation wiring explicit in C++ implementation steps.
- v0.3: Added Round 3 Unreal Python asset-inspection findings and refined focus-detection strategy (`HasFocusedDescendants` + selected-entry fallback).
- v0.4: Added Round 4 prototype findings and slider rebind hardening step (`NativeOnListItemObjectSet` controller-lock re-apply).
- v0.1-note: `specs/README.md` is missing in repository; architecture pass followed existing in-repo spec conventions.


## User Feedback
- The in-editor gamepad behavior is unchanged from before; current C++ changes did not affect runtime behavior. Please inspect actual widget properties/navigation with Unreal Python MCP and adjust the approach.

