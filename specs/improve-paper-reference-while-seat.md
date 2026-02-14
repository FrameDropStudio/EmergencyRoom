# Feature: improve-paper-reference-while-seat

## Status: APPROVED

## Requirements

### Problem
When the player is carrying a reference paper and presses Cancel while seated at an interaction station, the current behavior can unseat the player instead of returning the carried paper to its anchor. This creates an unintended action and breaks expected item-handling flow.

### What the Player Can Do
The player can press Cancel to return a carried anchored paper/item to its anchor first, even if they are currently seated or in another cancel-capable interaction context.
If no anchored carried item is in hand, Cancel keeps its normal behavior (such as unseating or exiting the current interaction).

### Acceptance Criteria
- Pressing Cancel while carrying a reference paper returns that paper to its anchor.
- In the same situation, the player is not unseated by that same Cancel press.
- Cancel behavior remains unchanged when the player is not carrying an anchored item.
- The behavior applies through a generic anchored-item rule (not reference-paper-specific), so future anchored carried items benefit automatically.
- The feature works in multiplayer with authoritative game-state behavior preserved.

### Out of Scope
- Changing key bindings or adding a new input action.
- Redesigning seat systems or machine interaction flows.
- Reworking anchor placement rules for carried items.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - central Cancel routing and priority chain (`TryHandleActiveGAInteractCancel`, `TryHandleReceptionCancelInput`, `TryHandleAnchoredCarryItemCancelInput`).
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - declarations for cancel handlers and server RPCs used by the input flow.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - generic anchored-item contract (`EMRReturnToAnchor`, `EMRIsCarriedBy`, trace-return variant).
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - reference paper implementation of anchored return behavior.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - another anchored item implementation showing reusable interface pattern.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - another anchored item implementation confirming shared anchored-return behavior.

### Existing Patterns
- Cancel input is handled through a sequence of `TryHandle...CancelInput` methods that consume input by returning `true`.
- Anchored item return is already generic via `UEMRAnchoredCarryItemInterface` + server-authoritative RPC (`Server_RequestAnchoredCarryItemReturn`), not tied to a single item class.
- Seated reception unseat is currently triggered by Cancel handling in the active interaction cancel chain.

### Terminology
- Anchored carry item: a carriable object that can be returned to a fixed anchor.
- Return to anchor: placing the carried anchored item back to its predefined position.
- Seated reception machine: the seated interaction context currently tied to unseat-on-cancel behavior.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::HandleAbilityInput(EAbilityInputID AbilityInputID)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }

    // New priority gate: anchored carry items consume Cancel before any active interaction cancel logic.
    if (AbilityInputID == EAbilityInputID::Cancel && TryHandleAnchoredCarryItemCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleGAInteractStopInput(AbilityInputID))
    {
        return;
    }

    if (AbilityInputID == EAbilityInputID::Cancel && TryHandleActiveGAInteractCancel())
    {
        return;
    }

    // ...existing flow remains unchanged
}
```

### Implementation Steps
1. In `AEMRPlayerCharacter::HandleAbilityInput`, add an early `Cancel`-only priority check that calls `TryHandleAnchoredCarryItemCancelInput(AbilityInputID)` before `TryHandleGAInteractStopInput(...)`.
2. Keep `TryHandleAnchoredCarryItemCancelInput` generic and interface-based (`UEMRAnchoredCarryItemInterface`), with no class-specific check for reference paper.
3. Keep `TryHandleActiveGAInteractCancel` behavior unchanged for machine/reception cancels; it should run only if anchored-carry cancel did not consume input.
4. Preserve existing server-authoritative return path (`Server_RequestAnchoredCarryItemReturn` -> `EMRReturnToAnchor`) and existing reception unseat path.
5. Remove the later redundant anchored-cancel call in `HandleAbilityInput` (currently after oxygen-mask cancel) so priority is defined in exactly one place.

### WorldEvents
- No new WorldEvents, gameplay tags, or message-bus events are introduced.
- Existing authoritative state mutations remain unchanged:
  - Anchored item return: `Server_RequestAnchoredCarryItemReturn` -> `IEMRAnchoredCarryItemInterface::EMRReturnToAnchor`.
  - Seat cancel/unseat: existing reception cancel flow remains intact when anchored-carry priority does not consume input.

### Critical Constraints
- Do not hardcode `EMRPathologyReferencePaperActor` or any specific actor class in cancel routing.
- Cancel priority for anchored carry must rely only on `UEMRAnchoredCarryItemInterface`.
- Server authority remains the only source of gameplay state mutation (no client-side direct unseat/return state mutation).
- Keep behavior unchanged for players not carrying anchored items.
- Preserve multiplayer behavior for host/client.

### Edge Cases
- Player is seated at reception and carrying anchored item: Cancel should return item, not unseat.
- Player is seated but not carrying anchored item: Cancel should still unseat as before.
- Player carries non-anchored items: no anchored priority should trigger.
- Invalid or stale carried actor pointer on client: anchored priority check should safely return false and allow existing cancel flow.
- Future anchored item classes implementing `UEMRAnchoredCarryItemInterface` should automatically inherit this priority behavior.

### Acceptance Criteria
- While carrying `EMRPathologyReferencePaperActor`, pressing Cancel returns it to anchor and does not unseat the player in reception seat flow.
- While carrying any anchored item implementing `UEMRAnchoredCarryItemInterface`, Cancel prioritizes return-to-anchor over other cancel actions.
- Without anchored carried item, existing cancel behaviors (including reception unseat) remain unchanged.
- No direct class coupling to reference paper exists in input routing.
- Compilation succeeds for modified gameplay module code.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Prioritizing anchored-cancel in `HandleAbilityInput` compiles cleanly with current `AEMRPlayerCharacter` input flow.
- [x] Existing `TryHandleAnchoredCarryItemCancelInput` already enforces generic interface-based behavior and server-authoritative return.
- [ ] Runtime behavior for GA-interact stop input (non-Cancel) remains unchanged in all machine flows.
- [ ] No hidden feature relies on the previous ordering where reception cancel consumed input before anchored return.

## Rejected Approaches

### Approach: Hardcode reference-paper checks in player cancel routing
**Tried**: Considered checking specifically for `AEMRPathologyReferencePaperActor` before unseat.  
**Failed because**: Violates low-coupling requirement and does not scale to future anchored items.  
**Lesson**: Use anchored interface contract, not actor class checks.

### Approach: Put anchored priority inside `TryHandleActiveGAInteractCancel`
**Tried**: Prototype moved anchored check to the top of `TryHandleActiveGAInteractCancel()`.  
**Failed because**: That function is also used by GA-interact stop handling, so this widens behavior beyond explicit Cancel input and may introduce side effects.  
**Lesson**: Priority should be enforced at the actual Cancel entry point in `HandleAbilityInput`.

## Prototype Validation

### Round 1
**Tested**: Prototype patch adding anchored return priority at the top of `TryHandleActiveGAInteractCancel()`.  
**Worked**: Targeted build for `EMRPlayerCharacter.cpp` succeeded.  
**Failed**: Design risk identified: this path is shared with GA-interact stop handling and is broader than explicit Cancel input semantics.  
**Wrong Assumptions**: Initial assumption that `TryHandleActiveGAInteractCancel` is Cancel-only was incorrect.  
**Spec Changes**: Moved proposed priority insertion point from `TryHandleActiveGAInteractCancel` to `HandleAbilityInput` Cancel branch.

### Round 2
**Tested**: Prototype patch adding early Cancel-only anchored priority gate in `HandleAbilityInput` before `TryHandleGAInteractStopInput`, and removing the later redundant anchored-cancel check in the same function.  
**Worked**: Targeted build for `EMRPlayerCharacter.cpp` succeeded; ordering achieves intended precedence with a single priority gate and without modifying machine/reception cancel handlers.  
**Failed**: Runtime PIE/multiplayer behavior not validated during architect phase.  
**Wrong Assumptions**: None newly invalidated.  
**Spec Changes**: Finalized implementation steps and constraints around single-point cancel priority ordering.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, assumptions, edge cases, and prototype validation Round 1.
- `v0.3` - Completed second architect pass, refined cancel-priority insertion point, and finalized Technical Specs for review.
- `v0.3-note` - `specs/README.md` is not present in this repository; spec format follows existing files under `specs/`.
