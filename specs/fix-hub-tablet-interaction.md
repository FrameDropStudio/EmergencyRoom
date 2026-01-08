
# Feature: Fix Hub tablet interaction

## Status: APPROVED

## Requirements

### Problem
Players in the Hub cannot interact with hub tablet UI via the interaction ability; the interaction should be immediate and reliable for clients.

### What the Player Can Do
- The player can use the interaction ability to click/activate a hub tablet UI.
- The player can interact with their own tablet or another player’s tablet.
- The interaction only attempts to find the tablet UI when the ability is triggered.
- On ability use, a trace is performed from the center of the screen; if it hits a tablet UI widget, a click is simulated at that hit.
- The trace distance is determined by the interaction distance configured in the editor.

### Acceptance Criteria
- In a networked session, the owning client can reliably click a hub tablet widget using the interaction ability.
- The player can interact with another player’s hub tablet when the ability is used.
- The interaction only triggers when the ability is activated and a trace hits the tablet UI.
- The interaction does not run continuously outside ability activation.
- No ownership or permission checks block interaction between players.

### Out of Scope
- Redesigning the hub tablet UI or adding new UI features.
- Changing overall input mappings or adding new input actions.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - Ability activation path for the hub tablet interaction.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Local widget interaction logic (trace + press/release).
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Hub tablet actor setup (widget component, interactable component).
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Client RPC used to forward hub tablet interaction.
- `Source/LOD/Public/GAS/EMRTags.h` / `Source/LOD/Private/GAS/EMRTags.cpp` - Tag for `EMR.Abilities.HubTabletInteract`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Interaction ability that dispatches gameplay events with hit data.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Existing center-screen trace pattern for interactables.

### Existing Patterns
- Hub tablet uses `UWidgetInteractionComponent` on the player character for click simulation.
- Interactions are gated by run phase and selection-committed state in `AEMRPlayerCharacter`.
- Interactable components emit a gameplay event tag used by GAS to trigger abilities.
- Interaction abilities use local prediction and center-screen traces for interactables.

### Terminology
- “Hub Tablet” = the widget-based device attached to the player in Hub.
- “Run Phase: Hub” = state where hub interactions are allowed.
- “Selection committed / pending travel” = states that disable tablet interaction.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Existing method to adjust behavior (no signature change).
bool AEMRPlayerCharacter::HandleHubTabletInteractInternal(
    AEMRHubTabletActor* TabletActor,
    const FHitResult* HitResultOverride
);
```

### Implementation Steps
1. Update `AEMRPlayerCharacter::HandleHubTabletInteractInternal` to allow interaction with any hub tablet (remove the owned-tablet check).
2. In `HandleHubTabletInteractInternal`, always perform a line trace from the camera center using `HubTabletInteractionDistance` and validate the hit against the target tablet’s `UWidgetComponent`.
3. If `TabletActor` is null, resolve it from the line-trace hit widget’s owner (`AEMRHubTabletActor`) before validating the click target.
4. Temporarily enable `UWidgetInteractionComponent` hit testing only for the click, then restore its previous active/hit-testing state to avoid continuous tracing.
5. Update `AEMRPlayerCharacter::UpdateHubTabletState` so the hub tablet interaction component does not keep hit testing enabled outside ability activation.

### WorldEvents
- None. No new GameplayMessageSubsystem or WorldEvent dispatch is introduced.

### Critical Constraints
- The trace must originate from the player’s camera center and use `HubTabletInteractionDistance`.
- No ownership or permission checks may block interacting with another player’s tablet.
- No continuous widget hit-testing outside ability activation.
- Do not add new input mappings or UI widgets.

### Edge Cases
- Ability fires when `Camera`, `TabletActor`, or `TabletWidgetComponent` is missing → return false, no click.
- Trace hits non-widget or a different widget component → no interaction.
- Run phase not `Hub`, pending travel, or selection committed → no interaction (existing gate).
- Ability invoked on non-local pawn → no local click (existing behavior).
- Trigger event missing target tablet → fall back to trace hit widget owner if valid.

### Acceptance Criteria
- In a networked session, the owning client can reliably click a hub tablet widget using the interaction ability.
- The player can interact with another player’s hub tablet when the ability is used.
- The interaction only triggers when the ability is activated and the trace hits the tablet UI.
- No background/continuous tablet UI traces are running outside ability activation.
- No ownership or permission checks block interaction between players.

---

## Assumptions
- [ ] `UWidgetInteractionComponent` can inject pointer clicks into another player’s tablet widget without reassigning `OwnerPlayer`.
- [ ] Hub tablet widget components block `ECC_Visibility` on all clients (so the client trace can hit them).
- [ ] Server-triggered fallback (`Client_HandleHubTabletInteract`) reaches the owning client if the ability activates only on the server.

---

## Rejected Approaches

### Approach: Keep continuous hit testing enabled
**Tried**: Leaving `bEnableHitTesting` true whenever in Hub phase.
**Failed because**: Violates the requirement that traces only occur when the ability is used.
**Lesson**: Hit testing should be toggled only during the interaction click.

### Approach: Use provided hit result instead of tracing
**Tried**: If `HitResultOverride` is provided, skip the camera trace and click using that hit.
**Failed because**: The requirement states the ability use must always perform the center-screen trace; relying on external hit results can bypass this and may be server-only.
**Lesson**: Always perform the local camera trace on ability activation, then use that hit to drive the click.

---

## Prototype Validation

### Round 1
**Tested**: Removed owned-tablet check, forced line trace from camera center using `HubTabletInteractionDistance`, resolved tablet from hit widget owner when needed, and restored widget interaction state after click. Also disabled continuous hit testing in `UpdateHubTabletState`.
**Worked**: Trace-based click path is feasible and self-contained inside `HandleHubTabletInteractInternal`.
**Failed**: Not validated against real widget interaction with non-owned tablets (needs runtime confirmation).
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit requirement to disable continuous hit testing and restore interaction state after click.

### Round 2
**Tested**: Considered using `HitResultOverride` to bypass tracing and resolve tablet owner from the hit widget.
**Worked**: Fallback path for missing tablet actor is feasible without additional dependencies.
**Failed**: Bypassing the trace conflicts with the requirement to always trace on ability use.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added rejected approach note about avoiding trace bypass.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype notes.

### v2
- Added fallback handling for missing tablet actor and updated prototype notes.

### v3
- Refined rejected approaches and prototype validation notes.

---

## Blocker
