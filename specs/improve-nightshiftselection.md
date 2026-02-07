# Feature: Improve NightShiftSelection

## Status: BLOCKED

## Requirements

### Problem
In the Hub phase, the tablet NightShift selection UI currently feels visually weak, reducing readability and perceived quality during a key decision moment.

### What the Player Can Do
The player can open the Hub tablet and choose a NightShift exactly as today, but with a new, higher-quality visual style tailored to this feature.
The player can clearly read each offer's core info (name, difficulty, reward, map), identify current focus/selection state, and confirm or cancel without any behavior change.
The player can experience purposeful UI motion (entry transitions, selection feedback, button state changes) that improves clarity without slowing interaction.

### Acceptance Criteria
- The NightShift selection UI has a distinct new visual style (not just minor tweaks of existing Hub tablet styles).
- Overall widget footprint/size on the tablet remains unchanged.
- Existing logic and flow remain unchanged: offer list population, selection, confirm/cancel, commit lock behavior.
- Existing data remains present and legible for every entry: NightShift name, difficulty, reward, and map.
- Visual state clarity is improved for: idle, hover/focus, selected, disabled/locked, and committed/confirm-disabled states.
- UI animations/transitions are present and intentional (e.g., entry reveal, selection emphasis, button feedback), and do not break responsiveness.
- Mouse and gamepad navigation/focus behavior remain fully functional.

### Out of Scope
- Any gameplay/system logic changes (selection authority, availability rules, GAS, replication, progression, travel).
- Any redesign outside `WPB_CommonNightShiftSelection` and `WBP_CommonNightShiftEntry` usage context.
- Any change to the physical screen-space/world-space size budget of this tablet UI.

### Open Questions (if any)
- None. Visual direction is intentionally delegated to implementation, as long as logic and size constraints are preserved.

---

## Context Notes

### Relevant Files
- `Content/EmergencyRoom/UI/Hub/WPB_CommonNightShiftSelection.uasset` - Main tablet selection widget blueprint; primary target for layout polish and transitions.
- `Content/EmergencyRoom/UI/Hub/WBP_CommonNightShiftEntry.uasset` - Entry widget blueprint; primary target for per-offer visual redesign and state animations.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - Declares binding contract (list, confirm, cancel) that visuals must preserve.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - Implements selection/confirm/cancel/GameState update logic that must remain untouched behavior-wise.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h` - Declares text widgets and selection-border state hooks used by visuals.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp` - Populates entry fields and selection state updates; defines core data-to-UI behavior.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftListDataObject.h` - Entry data contract (`Definition`, `IsUnlocked`, `OfferIndex`) relied on by UI.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftListDataObject.cpp` - Display-name fallback and initialization behavior.
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - Authoritative fields surfaced in UI (display name, difficulty, revenue potential, map).
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Confirms world-space tablet context and fixed footprint expectations.

### Existing Patterns
- List-driven CommonUI pattern: data object -> list entry widget; maintain this contract.
- Confirm button gating: enabled only for valid unlocked selection and when selection is not committed.
- Selection data comes from replicated GameState (with subsystem fallback), refreshed on delegates.
- Entry visuals react to selection through `NativeOnItemSelectionChanged` and hover via list callbacks.
- Base CommonUI classes already provide interaction/focus lifecycle; redesign should layer visuals on top.

### Terminology
- Hub phase: pre-run phase where players choose next NightShift.
- NightShift offer: one selectable contract in the list.
- Selection committed: state that locks further selection changes.
- Hub tablet: in-world tablet screen where this widget is displayed.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h`
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp`
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h`
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp`
- `Content/EmergencyRoom/UI/Hub/WBP_CommonNightShiftEntry.uasset`
- `Content/EmergencyRoom/UI/Hub/WPB_CommonNightShiftSelection.uasset`
- `Content/EmergencyRoom/UI/Frontend/Styles/Text/Hub/*` (only if new text style assets are required by the redesign)
- `Content/EmergencyRoom/UI/Frontend/Styles/Button/Hub/*` (only if new button style assets are required by the redesign)

### Data Structures
No gameplay data model changes are required. Add UI-only C++ hooks so Blueprint can animate state transitions without changing logic.

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h
UFUNCTION(BlueprintImplementableEvent, Category = "EMR|NightShift|UI", meta = (DisplayName = "On Entry Visual State Changed"))
void BP_OnEntryVisualStateChanged(bool bInUnlocked, bool bInSelected);
```

```cpp
// Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp
void UEMRCommonHubNightShiftEntryWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
    Super::NativeOnItemSelectionChanged(bIsSelected);
    UpdateSelectionBorder(bIsSelected);
    BP_OnEntryVisualStateChanged(bIsUnlocked, bIsSelected);
}

void UEMRCommonHubNightShiftEntryWidget::UpdateFromDataObject()
{
    ...
    BP_OnEntryVisualStateChanged(bIsUnlocked, IsListItemSelected());
}
```

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h
UFUNCTION(BlueprintImplementableEvent, Category = "EMR|NightShift|UI", meta = (DisplayName = "On Confirm Availability Changed"))
void BP_OnConfirmAvailabilityChanged(bool bCanConfirm, bool bInSelectionCommitted);
```

```cpp
// Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp
void UEMRCommonHubNightShiftSelectionWidget::UpdateConfirmState(bool bHasUnlockedSelection)
{
    const bool bCanConfirm = bHasUnlockedSelection && SelectedNightShift != nullptr && !bSelectionCommitted;
    if (CommonButton_Confirm)
    {
        CommonButton_Confirm->SetIsEnabled(bCanConfirm);
    }
    BP_OnConfirmAvailabilityChanged(bCanConfirm, bSelectionCommitted);
}
```

### Implementation Steps
1. Add BlueprintImplementableEvent hooks in the two C++ widgets to expose entry and confirm state changes to UMG animations.
2. Keep all existing gameplay calls and data flow untouched (list population, selection resolution, confirm RPC trigger, committed lock handling).
3. Redesign `WBP_CommonNightShiftEntry` visuals while preserving bound widget names used by C++ (`CommonTextBlock_NightShiftName`, `CommonTextBlock_Difficulty`, `CommonTextBlock_Reward`, `CommonTextBlock_Map`, `Border_Selection`).
4. Build entry state animation set in UMG:
   - Intro reveal when entry appears.
   - Hover/focus highlight.
   - Selected emphasis.
   - Locked appearance when `bInUnlocked == false`.
5. Redesign `WPB_CommonNightShiftSelection` shell visuals while preserving bound widget names used by C++ (`CommonListView_NightShifts`, `CommonButton_Confirm`, optional `CommonButton_Cancel`).
6. Add confirmation button transition response driven by `BP_OnConfirmAvailabilityChanged` to visually distinguish enabled, disabled, and committed states.
7. Validate input and behavior parity in Hub tablet context:
   - Mouse hover/select/confirm/cancel.
   - Gamepad focus/navigation/select.
   - Committed-state disables confirm as before.

### WorldEvents
- No new WorldEvent/gameplay event publishers are added.
- Existing authoritative path remains unchanged:
  - `OnConfirmClicked()` -> `AEMRPlayerController::Server_SelectNightShiftByIndex(SelectedOfferIndex)` -> GAS gameplay event pipeline.
- UI-only events introduced in this feature are Blueprint visual callbacks and do not mutate replicated gameplay state.

### Critical Constraints
- No gameplay logic changes in selection validation, offer source, commitment, replication, GAS, or travel.
- Preserve current widget footprint on the world-space tablet (no draw-size or effective screen-area increase).
- Preserve all C++ bind widget contracts in both UMG blueprints.
- Preserve CommonUI focus behavior and list navigation compatibility for keyboard/gamepad.
- Maintain server-authoritative behavior for NightShift selection (UI remains presentation/input only).

### Edge Cases
- `UEMRNightShiftDefinition` missing/null: existing fallback text paths remain intact; redesign must not hide fallback text.
- GameState updates list while widget open: animations must tolerate `ClearListItems()` + repopulation without stale references.
- Selection committed while player is interacting: confirm visuals must immediately transition to disabled/committed state.
- Locked entries remain visible but cannot result in valid confirm action.
- Optional cancel button may be absent (`BindWidgetOptional`): redesign must not depend on it existing.

### Acceptance Criteria
- Distinct new style is applied to both selection container and entry widgets.
- Existing list and confirm/cancel logic behavior remains identical from player perspective.
- Entry UI clearly communicates idle/hover-selected/locked states.
- Confirm button clearly communicates unavailable vs available vs committed states.
- Widget footprint remains unchanged on the Hub tablet.
- No regressions in mouse/gamepad focus and selection interactions.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `BlueprintImplementableEvent` hooks can be added without requiring Blueprint implementation in all assets.
- [x] Calling these hooks from `NativeOnItemSelectionChanged` and `UpdateConfirmState` compiles cleanly in this module.
- [ ] Existing Hub UMG assets can be redesigned without breaking required bind widget names.
- [ ] UMG animations can be layered on list entry updates without introducing input/focus regressions.
- [ ] World-space tablet readability improves at current tablet draw size with no footprint increase.

## Rejected Approaches

### Approach: Full C++-driven visual styling
**Tried**: Considered hard-coding additional Slate/brush/text style changes directly in C++ widgets.  
**Failed because**: It increases coupling and slows visual iteration for a style-centric feature.  
**Lesson**: Keep logic in C++, keep look/motion in UMG, and expose only small state hooks to bridge both cleanly.

### Approach: C++-hardcoded locked-state text dimming
**Tried**: Prototyped direct `SetRenderOpacity` writes for locked entries in `UpdateFromDataObject()`.  
**Failed because**: It works technically but over-constrains art direction and duplicates what should be a Blueprint animation/style concern.  
**Lesson**: Keep C++ responsible for state signaling, and let UMG own the final locked-state visual treatment.

## Prototype Validation

### Round 1
**Tested**: Added temporary BlueprintImplementableEvent state hooks in entry and selection C++ widgets, then built the project.  
**Worked**: Project build passed and hook integration compiled with no required gameplay-path changes.  
**Failed**: None during compile validation.  
**Wrong Assumptions**: None found in this round.  
**Spec Changes**: Added C++ hook strategy to Technical Specs and marked initial assumptions as validated.

### Round 2
**Tested**: Added temporary hardcoded locked-state text dimming in entry C++, then built the project.  
**Worked**: Build passed and direct dimming logic is feasible.  
**Failed**: Approach failed maintainability/design-flexibility goals for a visual-iteration feature.  
**Wrong Assumptions**: Assumption that locked-state styling should live in C++ was wrong.  
**Spec Changes**: Reinforced Blueprint-first styling and animation ownership; retained C++ only for state hooks.

## Changelog
- v0.1: Initial technical spec drafted with C++ hook + UMG redesign plan and Round 1 prototype validation.
- v0.2: Added Round 2 prototype findings and explicitly rejected C++-hardcoded visual styling for locked state.

## Blocker
- What I was trying to do:
  - Apply the full editor-side visual redesign for `WBP_CommonNightShiftEntry` and `WPB_CommonNightShiftSelection` (layout polish, animations, and richer state visuals) via Unreal MCP/Python.
- What went wrong:
  - The available typed UMG mutation tools are schema-mismatched in this environment (`add_text_block_to_widget`/related calls fail with `Missing 'blueprint_name' parameter` while the exposed tool signature does not accept that field).
  - Unreal Python bridge can safely mutate some CDO-exposed properties (for example entry border colors), but does not expose practical widget-tree editing and animation authoring operations needed for the full redesign in this session.
- What's missing/incorrect in the spec for current automation:
  - The spec assumes editor APIs can author/modify widget hierarchy and animation tracks programmatically. This capability is not fully available through the current MCP bridge/tooling.
- Wrong assumption:
  - Assumption that full UMG visual/animation redesign is executable end-to-end through currently exposed editor MCP/Python operations was false.
