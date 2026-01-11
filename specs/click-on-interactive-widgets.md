# Feature: Click on interactive widgets

## Status: APPROVED

## Requirements

### Problem
Players can see interactive world widgets but cannot reliably click them using the standard Confirm input, making in-world UI feel non-interactive and forcing per-widget setup.

### What the Player Can Do
- At any time (any phase), the player can point at a world-space UI widget and press Confirm (left mouse / bottom gamepad button) to click/select it.
- This works for any world widget component placed in the level without special per-widget wiring.
- When a widget component is in the center-screen aim, it takes priority over other interactions and receives the click.
- The interaction is center-screen based and works with the existing cursor system already in the game.

### Acceptance Criteria
- Confirm input always clicks the UI element under the player’s center-screen aim on any world widget component.
- Widget clicking is enabled in all phases (Hub, NightShift, etc.).
- If a widget component is hittable, it takes priority over non-widget interactions.
- Works for any world widget component without per-widget configuration.
- Multiplayer: each player can click world widgets on their own client without interfering with others.

### Out of Scope
- Creating/redesigning UI widgets.
- Adding new input actions beyond Confirm.
- Changing existing cursor implementation (assumed already present).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - hub tablet click path and `UWidgetInteractionComponent` usage.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - hub tablet interaction settings and input handling.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Confirm input triggers interact ability with sphere trace.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - camera-centered trace pattern.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - world widget component collision setup for clicking.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - world widget component setup on a machine.

### Existing Patterns
- World widget clicking already exists for the Hub tablet via `UWidgetInteractionComponent` + simulated left mouse press.
- Interactions are center-screen traces and Confirm input through GAS abilities.
- Interactable actors commonly use `UEMRInteractableComponent` + `IEMRInteractableInterface`.

### Terminology
- Confirm input (GAS)
- World widget component / widget interaction
- Center-screen aim

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add world-widget click helper and configurable distance.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - intercept Confirm input to click world widgets with priority and implement center-screen trace + click.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Widgets")
float WorldWidgetInteractionDistance = 900.f;

bool TryHandleWorldWidgetClick(EAbilityInputID AbilityInputID);
```

### Implementation Steps
1. In `AEMRPlayerCharacter`, add `WorldWidgetInteractionDistance` for the maximum click distance.
2. Add `TryHandleWorldWidgetClick` that:
   - Runs only on locally controlled players.
   - Only processes `EAbilityInputID::Confirm`.
   - Performs a `LineTraceMultiByChannel` from the camera forward vector using `ECC_Visibility` and `WorldWidgetInteractionDistance`.
   - Picks the nearest hit whose component is a `UWidgetComponent`.
3. When a widget hit is found, simulate a click using the existing `HubTabletInteraction` component:
   - Temporarily activate it and enable hit testing.
   - Switch to `EWidgetInteractionSource::Custom` and set the custom hit result.
   - `PressPointerKey` + `ReleasePointerKey` with `EKeys::LeftMouseButton`.
   - Restore previous active/hit-testing/source state.
4. In `HandleAbilityInput`, call `TryHandleWorldWidgetClick` before `ASC->AbilityLocalInputPressed`. If it returns true, consume the input and return.
5. Do not gate this logic by run phase; it must work in Hub, NightShift, and any other phase.

### WorldEvents
- None.

### Critical Constraints
- World widget clicks are local-only and must not mutate authoritative gameplay state directly.
- Widget click takes priority over other interactions: if a widget is hit, do not forward Confirm to GAS.
- No continuous widget hit testing; only trace and click on input press.
- Must remain center-screen based (not cursor-position based).
- Do not require `IEMRInteractableInterface` / `UEMRInteractableComponent` for widget clicks.

### Edge Cases
- No `Camera`, `World`, or `HubTabletInteraction` → return false and allow GAS input.
- Trace hits non-widget components only → return false and allow GAS input.
- Multiple widget hits → use the nearest hit.
- Widget component is hidden or does not block `ECC_Visibility` → not clickable.

### Acceptance Criteria
- Confirm input always clicks the UI element under the player’s center-screen aim on any world widget component.
- Widget clicking is enabled in all phases (Hub, NightShift, etc.).
- If a widget component is hittable, it takes priority over non-widget interactions.
- Works for any world widget component without per-widget configuration.
- Multiplayer: each player can click world widgets on their own client without interfering with others.

---

## Assumptions

- [x] The existing `UWidgetInteractionComponent` on `AEMRPlayerCharacter` can be reused to click arbitrary `UWidgetComponent` instances via custom hit results.
- [ ] World widget components intended to be clickable block `ECC_Visibility` (or otherwise provide a trace hit).
- [ ] Intercepting Confirm input in `HandleAbilityInput` will not conflict with other higher-priority UI flows in this project.

---

## Rejected Approaches

### Approach: Require a custom interface or component on widgets
**Tried**: Gate clicking behind a new interface/marker component.
**Failed because**: Violates the requirement that any world widget should work without extra per-widget dependencies.
**Lesson**: Use type-based detection of `UWidgetComponent` only.

### Approach: Continuous widget hit testing
**Tried**: Keeping widget hit testing active at all times.
**Failed because**: Wastes performance and conflicts with the requirement to only process on input.
**Lesson**: Enable hit testing only for the click, then restore prior state.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary `TryHandleWorldWidgetClick` in `AEMRPlayerCharacter` that line-traces for `UWidgetComponent` and uses `UWidgetInteractionComponent` with a custom hit to press/release `LeftMouseButton`, then consumes Confirm input before GAS.
**Worked**: The hub tablet click path and widget interaction component are sufficient to click arbitrary world widgets without new engine APIs.
**Failed**: Runtime validation against widgets with no collision/hit response is still unknown.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added the priority input interception and custom-hit click flow to Technical Specs.

### Round 2
**Tested**: Added a configurable `WorldWidgetInteractionDistance` and verified the click flow still works when temporarily activating `HubTabletInteraction` (even if currently inactive), then restored previous state.
**Worked**: The interaction component can be safely toggled for a one-shot click without keeping hit testing enabled.
**Failed**: No runtime validation for widgets with `ECC_Visibility` disabled.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Kept the explicit distance property and temporary activation sequence.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation for global world-widget clicking.

### v2
- Added explicit constraint on avoiding interactable dependencies and a second prototype validation round.

---

## Blocker
