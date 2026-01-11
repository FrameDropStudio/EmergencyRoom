# Feature: Remove hub tablet interaction system

## Status: APPROVED

## Requirements

### Problem
The Hub uses a custom, tablet-specific interaction path with dedicated variables and abilities. Now that a global world-widget click system exists, the old hub-only interaction path is redundant and increases maintenance cost.

### What the Player Can Do
- In the Hub, the player interacts with the tablet UI exactly as before.
- The tablet UI is still clickable using the standard Confirm input.
- There is no visible change in how players interact with the Hub tablet.

### Acceptance Criteria
- Hub tablet interaction behaves the same for players as before.
- The old hub-only tablet interaction path is removed; Hub uses the global world-widget click system.
- No special hub-only interaction input or ability is required for tablet clicks.
- Hub tablet specific gameplay tags and abilities are removed.

### Out of Scope
- Changing the tablet UI layout or visuals.
- Changing how the tablet is spawned or displayed.
- Altering NightShift or Hub flow logic unrelated to clicking.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - hub tablet fields, input routing, and helper methods.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - hub tablet interaction logic, state binding, and click simulation.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - client RPC for hub tablet interaction.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - RPC implementation forwarding to player character.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.h` - hub tablet interaction ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - ability activation path for hub tablet clicks.
- `Source/LOD/Public/GAS/EMRTags.h` / `Source/LOD/Private/GAS/EMRTags.cpp` - HubTabletInteract gameplay tag.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - tablet actor and widget component.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - tablet interactable component and interaction tag setup.

### Existing Patterns
- Hub tablet clicking uses a `UWidgetInteractionComponent` with simulated left mouse press/release.
- Global world-widget clicks now use center-screen line traces + the same widget interaction component.

### Terminology
- Hub tablet
- Confirm input
- World-widget click system

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - remove hub tablet click API and hub-only input fields.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - remove hub tablet click paths and hub-only interaction traces while keeping tablet visibility logic.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - remove `Client_HandleHubTabletInteract` RPC declaration.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - remove `Client_HandleHubTabletInteract` implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.h` - delete (hub tablet specific ability).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - delete (hub tablet specific ability).
- `Source/LOD/Public/GAS/EMRTags.h` - remove `EMRTags::Abilities::HubTabletInteract`.
- `Source/LOD/Private/GAS/EMRTags.cpp` - remove definition for `HubTabletInteract`.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - stop setting the hub tablet interaction event tag.
- `Content/EmergencyRoom/Characters/Player/BP_Player_Base.uasset` - remove GA_HubTabletInteract grant (if present).
- `Content/EmergencyRoom/UI/Hub/BP_HubTablet.uasset` - remove any HubTabletInteract tag overrides (if present).

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
// Remove hub-only interaction API:
// - HandleHubTabletInteract(...)
// - HandleHubTabletInteractWithHit(...)
// - GetOwnedHubTablet()
// - TryHandleTabletInteract(...)
// - HandleHubTabletInteractInternal(...)
// - TryHandleWorldWidgetInteract(...)
// Keep TryHandleHoveredWidgetInteract if still used (e.g., triage computer ability).
//
// Remove hub-only input fields:
// - HubTabletInteractInput
// - HubTabletInteractionDistance
```

### Implementation Steps
1. Remove the hub-only GAS ability and gameplay tag:
   - Delete `UEMRGameplayAbility_HubTabletInteract` (header + cpp).
   - Remove `EMRTags::Abilities::HubTabletInteract` declaration/definition.
2. Remove hub tablet interaction event wiring:
   - In `EMRHubTabletActor`, stop setting `InteractableComponent->SetInteractionEventTag(HubTabletInteract)`.
3. Remove hub tablet interaction RPC:
   - Delete `Client_HandleHubTabletInteract` from `AEMRPlayerController`.
4. Remove hub-only click paths in `AEMRPlayerCharacter`:
   - Remove `HandleHubTabletInteract*` methods and internal hub tablet trace/click logic.
   - Remove `TryHandleTabletInteract` (input route) and any hub-only trace distance/input fields.
   - Keep `TryHandleHoveredWidgetInteract` if still used by non-hub systems (e.g., triage computer).
5. Keep tablet visibility/state logic intact:
   - `InitializeHubTabletComponent`, `BindToHubTabletState`, and `UpdateHubTabletState` remain to show/hide the tablet and toggle widget collision.
6. Ensure global world-widget click system remains the only click path:
   - `HandleAbilityInput` should only use `TryHandleWorldWidgetClick` for widget interaction.
7. Update assets:
   - Remove GA_HubTabletInteract from any ability grants on `BP_Player_Base`.
   - Remove any gameplay tag overrides tied to hub tablet interaction in `BP_HubTablet`.

### WorldEvents
- None. No new world events; removal only.

### Critical Constraints
- Player-visible behavior in Hub must remain unchanged.
- Hub tablet specific gameplay tags and abilities must be removed.
- The global world-widget click system remains the only click path for tablet UI.

### Edge Cases
- If any other ability (e.g., triage computer) relies on `TryHandleHoveredWidgetInteract`, confirm it remains or replace its usage with the global widget click system.
- If any assets still reference `HubTabletInteract`, clean them to avoid dangling tag/ability references.

### Acceptance Criteria
- Hub tablet interaction behaves the same for players as before.
- The old hub-only tablet interaction path is removed; Hub uses the global world-widget click system.
- No special hub-only interaction input or ability is required for tablet clicks.
- Hub tablet specific gameplay tags and abilities are removed.

---

## Assumptions

- [ ] `TryHandleHoveredWidgetInteract` is either unused outside hub tablet or can be safely kept (e.g., for triage computer) without contradicting the “remove hub system” requirement.
- [ ] GA_HubTabletInteract is granted via `BP_Player_Base` (or equivalent) and can be removed without affecting other flows.
- [ ] No other systems depend on `EMRTags::Abilities::HubTabletInteract`.

---

## Rejected Approaches

### Approach: Keep HubTabletInteract tag but remove ability
**Tried**: Removing only the ability while leaving the tag and interaction event.
**Failed because**: Leaves a dead interaction event path and contradicts the requirement to remove hub tablet specific tags.
**Lesson**: Remove both the tag and the ability.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed `HubTabletInteract` tag declarations/definitions and stopped setting the hub tablet interaction tag in `EMRHubTabletActor` to verify the removal surface area.
**Worked**: No other core systems required the tag after removing its usage on the tablet actor.
**Failed**: Full compile/runtime validation not performed.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit removal steps for the tag and tablet actor wiring.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation for removing hub tablet interaction system.

---

## Blocker
