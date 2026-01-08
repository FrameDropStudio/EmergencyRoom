# Feature: Fix Hub widget interactions

## Status: APPROVED

## Requirements

### Problem
Players must use the general interact input to click the hub tablet, making it hard to remap and manage separately from other interactions.

### What the Player Can Do
- In the Hub, the player uses a dedicated HubTabletInteract input to click any widget within the Night Shift selection tablet UI.
- The general interact input no longer triggers tablet clicks.
- Tablet interaction only works in the Hub phase and before selection is committed or travel begins.
- After Confirm is clicked and travel to the Night Shift map begins, the tablet is hidden and no longer interactive.

### Acceptance Criteria
- HubTabletInteract input clicks any clickable widget element on the tablet (entries, buttons, etc.).
- GA_Interact input does not trigger tablet interaction.
- Interact + center aim over non-clickable tablet areas does nothing.
- Tablet behavior and gating (Hub phase, pending travel, selection committed) remain unchanged.
- Works in multiplayer (each player’s tablet is independent).
- After Confirm and travel starts, tablet is hidden and interaction is disabled.

### Out of Scope
- Changing Night Shift offer logic, progression, rewards, or confirm/cancel rules.
- Redesigning the tablet or Night Shift UI visuals.
- Adding new inputs beyond the existing HubTabletInteract input.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - input handling, tablet click logic.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - HubTabletInteractInput config.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - tablet click ability entrypoint.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - general interact ability (should no longer drive tablet).
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - tablet widget component and interaction tag.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - selection behavior, confirm handling.

### Existing Patterns
- Hub tablet interaction uses `UWidgetInteractionComponent` to simulate clicks.
- Hub input routing uses `EAbilityInputID` mappings in the player character.

### Terminology
- Hub phase / RunPhase Hub
- Pending travel URL
- Night Shift selection committed
- Hub tablet / tablet widget component
- Night Shift selection widget

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - expose owned hub tablet for ability activation.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - implement owned tablet accessor.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - remove gameplay-event trigger and resolve tablet from player when activated by input.
- `Content/EmergencyRoom/Characters/Player/BP_Player_Base.uasset` - ensure GA_HubTabletInteract is granted with input ID matching `HubTabletInteractInput`.
- `Content/EmergencyRoom/Characters/Player/BP_PlayerController.uasset` (or input owner BP) - ensure an InputAction is mapped to the `EAbilityInputID` used by `HubTabletInteractInput`.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(BlueprintPure, Category = "EMR|Hub|Tablet")
AEMRHubTabletActor* GetOwnedHubTablet() const;
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp
UEMRGameplayAbility_HubTabletInteract::UEMRGameplayAbility_HubTabletInteract()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
    // Remove gameplay-event trigger so GA_Interact no longer activates this ability.
}

// In ActivateAbility():
// - If TriggerEventData provides a TabletActor + HitResult, use it (future-proof).
// - Otherwise resolve TabletActor from the local player via GetOwnedHubTablet().
// - Call HandleHubTabletInteract / HandleHubTabletInteractWithHit as before.
```

### Implementation Steps
1. Add `GetOwnedHubTablet()` to `AEMRPlayerCharacter` that returns the owned hub tablet (wrap `ResolveOwnedHubTablet()`).
2. In `UEMRGameplayAbility_HubTabletInteract`, remove the gameplay-event trigger (`AbilityTriggers`) tied to `EMRTags::Abilities::HubTabletInteract`.
3. Remove the now-unused `EMRTags.h` include from `EMRGameplayAbility_HubTabletInteract.cpp`.
4. Update `ActivateAbility()` to:
   - Use `TriggerEventData` tablet + hit result when provided.
   - Otherwise resolve the owned tablet from `AEMRPlayerCharacter` and call `HandleHubTabletInteract()` (which performs the existing hit test + click).
5. In editor assets:
   - Ensure GA_HubTabletInteract is granted in `BP_Player_Base` with input ID matching `HubTabletInteractInput`.
   - Ensure the input action mapping exists for that input ID so `HandleAbilityInput` routes to GAS.
6. Verify GA_Interact input no longer activates tablet interaction.

### WorldEvents
- `EMRTags::Abilities::HubTabletInteract` gameplay events are no longer used to activate the tablet ability.
- No new world events introduced.

### Critical Constraints
- Tablet interaction remains local-client only; no authoritative state change from UI.
- Existing hub gating (RunPhase Hub, pending travel, selection committed) must remain enforced by `HandleHubTabletInteract`.
- No new input types; only remap via `HubTabletInteractInput`.

### Edge Cases
- Ability activated outside Hub or without a valid tablet actor: do nothing.
- Missing input mapping or ability grant: ability won’t activate (treat as setup issue).
- If a future gameplay event triggers the ability with a hit result, it should still work.

### Acceptance Criteria
- HubTabletInteract input clicks any clickable widget element on the tablet (entries, buttons, etc.).
- GA_Interact input does not trigger tablet interaction.
- Interact + center aim over non-clickable tablet areas does nothing.
- Tablet behavior and gating (Hub phase, pending travel, selection committed) remain unchanged.
- Works in multiplayer (each player’s tablet is independent).
- After Confirm and travel starts, tablet is hidden and interaction is disabled.

---

## Assumptions
- [x] `AEMRPlayerCharacter` can expose the owned hub tablet without breaking encapsulation.
- [ ] GA_HubTabletInteract is granted in `BP_Player_Base` and bound to the input ID defined by `HubTabletInteractInput`.
- [ ] An InputAction is mapped to that input ID in the player input setup.

---

## Rejected Approaches

### Approach: Keep GA_Interact gameplay-event trigger and also add input activation
**Tried**: Allowing both GA_Interact events and input to activate GA_HubTabletInteract.
**Failed because**: GA_Interact would still activate the tablet, which violates the requirement to stop using GA_Interact for this interaction.
**Lesson**: Remove the gameplay-event trigger entirely and rely on input-only activation.

### Approach: Reintroduce direct click logic in `HandleAbilityInput`
**Tried**: Intercepting `HubTabletInteractInput` and simulating widget clicks in `AEMRPlayerCharacter`.
**Failed because**: It bypasses the ability system and duplicates logic that already works inside GA_HubTabletInteract.
**Lesson**: Keep click logic in GA_HubTabletInteract and activate it via input.

---

## Prototype Validation

### Round 1
**Tested**: Exposing `GetOwnedHubTablet()` and using it to resolve the tablet when GA_HubTabletInteract activates without TriggerEventData; removing the gameplay-event trigger in the ability constructor.
**Worked**: Ability can resolve the owned tablet locally and reuse existing click logic without GA_Interact.
**Failed**: None observed in code-level prototyping.
**Wrong Assumptions**: None.
**Spec Changes**: Added input-only activation path and tablet accessor requirement.

### Round 2
**Tested**: Removing the `EMRTags.h` include after deleting AbilityTriggers; confirming the ability still resolves owned tablet and uses existing click logic.
**Worked**: No new dependencies are required once activation is input-only.
**Failed**: None observed in code-level prototyping.
**Wrong Assumptions**: None.
**Spec Changes**: Added include cleanup step.

---

## Changelog

### v1
- Added Technical Specs for input-only tablet activation and editor binding requirements.

### v2
- Added include cleanup and second prototype validation pass.

---

## Blocker
