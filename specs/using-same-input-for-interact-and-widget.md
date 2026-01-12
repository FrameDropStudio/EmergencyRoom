# Feature: Using same input for interact and widget

## Status: APPROVED

## Requirements

### Problem
Players want a single input (left click) to handle both world widget clicks and interactable actions, but currently this causes the interactable action to fire even when clicking a world widget attached to that interactable.

### What the Player Can Do
- Use left click as the shared interaction input for both world widgets and interactable objects.
- When a world widget component is hit under the crosshair, left click triggers the widget click simulation and always blocks the interactable action behind it.
- When no world widget component is hit, left click triggers the normal interactable action (e.g., seating at the EMRReceptionMachine).

### Acceptance Criteria
- The old Interact key (E) is not used in gameplay after input remap (only left click drives interaction).
- Clicking a world widget component on an interactable (e.g., EMRReceptionMachine screen) only interacts with the widget; the interactable action does not fire.
- The interactable action is blocked whenever a widget component is hit, even if the widget does not handle the click.
- Clicking in the world with no widget hit still triggers the expected interactable action.
- Widget interaction continues to behave exactly as it does now (same click simulation).
- No new interaction prompts or UI changes are introduced.

### Out of Scope
- Changing widget layouts, widget logic, or UI navigation patterns.
- Adding new inputs or new interaction modes beyond the shared left click.
- Redesigning interactable detection logic or adding new gameplay abilities.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Handles ability input, world widget click simulation, and currently prioritizes widget clicks for Confirm input.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares widget interaction functions and fields.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Interact ability trace and event dispatch for interactable actions.
- `Source/LOD/Public/Components/EMRInteractableDetectionComponent.h` - Client-side interactable focus detection (highlighting/target changes).
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Implements interactable targeting logic and trace filtering.

### Existing Patterns
- `AEMRPlayerCharacter::HandleAbilityInput` calls `TryHandleWorldWidgetClick` and returns early when a widget click is handled.
- World widget click is simulated via `UWidgetInteractionComponent` with a custom hit result.
- Interact ability uses a visibility-based sphere sweep and `UEMRInteractableInterface` filtering.

### Terminology
- World widget / WidgetComponent
- Interactable / GA_Interact
- Confirm input
- WidgetInteractionComponent
- EMRReceptionMachine

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// EMRPlayerCharacter.h

UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Widgets")
TArray<EAbilityInputID> WidgetClickPriorityInputs;

bool IsWidgetClickPriorityInput(EAbilityInputID AbilityInputID) const;
```

### Implementation Steps
1. Add `WidgetClickPriorityInputs` to `AEMRPlayerCharacter` (default contains `EAbilityInputID::Confirm`).
2. Add `IsWidgetClickPriorityInput` helper to check whether an input should run widget-hit priority logic. If the array is empty, treat `Confirm` as the default for backward compatibility.
3. Update `TryHandleWorldWidgetClick` to use `IsWidgetClickPriorityInput` instead of hard-coding `Confirm`.
4. Ensure `HandleAbilityInput` still returns early when `TryHandleWorldWidgetClick` returns true (blocks ability activation).
5. In the PlayerCharacter Blueprint (or defaults), add the ability input ID that drives GA_Interact to `WidgetClickPriorityInputs` when left click is remapped.

### WorldEvents
- None. No GameplayMessageSubsystem events or gameplay tags are introduced.

### Critical Constraints
- Widget click simulation must remain unchanged (same pointer key press/release and trace source).
- Interactable ability activation must be blocked whenever a widget component is hit.
- Logic remains client-side only; do not move interaction authority.
- No new input actions or UI prompts are added.

### Edge Cases
- `WidgetClickPriorityInputs` empty: treat as `{Confirm}` to preserve current behavior.
- `WorldWidgetInteraction` inactive or missing: widget priority check returns false and interaction proceeds normally.
- Multiple widget components hit: closest hit wins (existing behavior).

### Acceptance Criteria
- Same as Requirements.

---

## Assumptions
- [ ] The GA_Interact ability is bound to a known `EAbilityInputID` that can be added to `WidgetClickPriorityInputs` in defaults/Blueprint.
- [ ] World widget components that should block interaction are hit by the existing visibility trace.

---

## Rejected Approaches

### Approach: Hard-code Confirm only
**Tried**: Keep widget priority only on `EAbilityInputID::Confirm`.
**Failed because**: Remapping GA_Interact to left click would bypass widget priority when GA_Interact uses a different input ID.
**Lesson**: Widget priority needs to be configurable per input ID.

### Approach: Gate inside GA_Interact
**Tried**: Add a widget hit test in `UEMRGameplayAbility_Interact::ActivateAbility`.
**Failed because**: It duplicates widget-trace logic already centralized in `AEMRPlayerCharacter` and would still allow other abilities on the same input to fire before the check.
**Lesson**: The input gate should happen before ability activation.

---

## Prototype Validation

### Round 1
**Tested**: Added a configurable input list for widget-priority and routed `TryHandleWorldWidgetClick` through it in `AEMRPlayerCharacter`.
**Worked**: Code paths remain local to the player character and return early on widget hits, matching the intended priority.
**Failed**: No runtime compilation or PIE validation performed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Added configurable `WidgetClickPriorityInputs` and fallback behavior when list is empty.

### Round 2
**Tested**: Re-applied the same prototype to confirm no extra includes or subsystem changes are needed.
**Worked**: Change is isolated to `AEMRPlayerCharacter` and uses existing widget trace data without touching GAS abilities.
**Failed**: No runtime compilation or PIE validation performed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Added rejected approach and clarified that gating must happen before ability activation.

---

## Changelog

### v0
- Initial draft.

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation notes.

### v2
- Added a second rejected approach and Round 2 validation notes.

---

## Blocker

