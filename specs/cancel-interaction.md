# Feature: Cancel Interaction

## Status: APPROVED

## Requirements

### Problem
Players currently get inconsistent stop behavior when interacting with objects that use the `GA_Interact` flow. They can start these interactions with `GA_Interact`, but stopping may require separate cancel input or context-specific behavior. This breaks the expected "same button to start/stop" interaction model.

### What the Player Can Do
- The player can press `GA_Interact` to start interacting with any object that uses the `GA_Interact` flow.
- While already in an active `GA_Interact` interaction, pressing `GA_Interact` again always stops/cancels that interaction.
- This stop behavior works without aiming back at the object.
- Objects that use `Confirm` input flow are unaffected and keep their existing behavior.
- Future interactable objects that adopt the `GA_Interact` flow automatically follow this same start/stop behavior.

### Acceptance Criteria
- For any currently supported `GA_Interact` machine/object, pressing `GA_Interact` during its active interaction exits it the same as cancel.
- The behavior is independent of camera aim while the interaction is active.
- `Confirm`-flow interactions do not gain this start/stop-on-`GA_Interact` behavior.
- The behavior remains valid when new `GA_Interact` objects are added later (no per-object special-case UX differences required).

### Out of Scope
- Changing how `Confirm`-input interactions work.
- Removing or redesigning dedicated cancel input.
- Redesigning machine gameplay logic beyond how start/stop input is triggered.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Input dispatch (`HandleAbilityInput`) and all current cancel/exit handlers for active machine flows.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares active interaction pointers and helper entry points that define interaction state checks.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Defines the `GA_Interact` initiation path and confirms it only starts machine-tag interactions.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_Interact.h` - Interact ability class identity used for mapping-aware detection.
- `Source/LOD/Public/GAS/EMRGASConfig.h` - Input IDs (`Confirm`, `Cancel`, etc.) used by player input routing.
- `Source/LOD/Private/Components/EMRPlayerWidgetInteractionComponent.cpp` - Confirms widget-click handling is tied to `Confirm`, useful for keeping Confirm-flow separation.

### Existing Patterns
- Current player input uses explicit early-return helper handlers for active states before falling back to GAS ability input press.
- Cancel exits are server-authoritative via dedicated RPCs per active interaction type.
- Reception already includes an interaction-state-based exit path (not purely aim-dependent), showing precedent for state-first cancellation.
- Confirm handling contains machine/widget-specific in-session actions that must remain separate from `GA_Interact` start/stop semantics.

### Terminology
- `GA_Interact` flow: interactions entered via the interact ability/event path.
- `Confirm` flow: interactions/actions triggered through confirm input pathways (often widget/buttons or non-`GA_Interact` actions).
- Active interaction state: player-side “currently interacting” state tracked by active object pointers/seated state.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
private:
    bool IsGAInteractInput(EAbilityInputID AbilityInputID) const;
    bool TryHandleActiveGAInteractCancel();
    bool TryHandleGAInteractStopInput(EAbilityInputID AbilityInputID);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
bool AEMRPlayerCharacter::IsGAInteractInput(EAbilityInputID AbilityInputID) const
{
    const TSubclassOf<UGameplayAbility>* AbilityClass = StartupAbilities.Find(AbilityInputID);
    return AbilityClass
        && AbilityClass->Get()
        && AbilityClass->Get()->IsChildOf(UEMRGameplayAbility_Interact::StaticClass());
}

bool AEMRPlayerCharacter::TryHandleActiveGAInteractCancel()
{
    constexpr EAbilityInputID CancelInput = EAbilityInputID::Cancel;

    if (ActiveXRayMachine.IsValid()) { return TryHandleXRayCancelInput(CancelInput); }
    if (ActiveUltrasoundMachine.IsValid()) { return TryHandleUltrasoundCancelInput(CancelInput); }
    if (ActiveCTScanMachine.IsValid()) { return TryHandleCTScanCancelInput(CancelInput); }
    if (ActiveIVStand.IsValid()) { return TryHandleIVStandCancelInput(CancelInput); }
    if (ActiveOxygenMachine.IsValid()) { return TryHandleOxygenMachineCancelInput(CancelInput); }
    if (ActiveLabAnalyzerMachine.IsValid()) { return TryHandleLabAnalyzerCancelInput(CancelInput); }
    if (bIsSeated && FindSeatedReceptionMachine()) { return TryHandleReceptionCancelInput(CancelInput); }

    return false;
}

bool AEMRPlayerCharacter::TryHandleGAInteractStopInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || !IsGAInteractInput(AbilityInputID))
    {
        return false;
    }

    return TryHandleActiveGAInteractCancel();
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
// inside HandleAbilityInput, right after ASC validity check
if (TryHandleGAInteractStopInput(AbilityInputID))
{
    return;
}

if (AbilityInputID == EAbilityInputID::Cancel && TryHandleActiveGAInteractCancel())
{
    return;
}

// keep existing non-GA cancel paths (oxygen mask, anchored carry item, etc.) unchanged
```

### Implementation Steps
1. Add mapping-aware GA interact input detection helper:
- `IsGAInteractInput(EAbilityInputID AbilityInputID) const`
- Must use the existing `StartupAbilities` mapping and check class lineage against `UEMRGameplayAbility_Interact`.

2. Add centralized active GA flow stop helper:
- `TryHandleActiveGAInteractCancel()`
- Route all current GA-interact machine/session states through this single function by delegating to existing cancel handlers.
- Include reception seated flow and active machine pointers.

3. Add GA re-press stop entry point:
- `TryHandleGAInteractStopInput(EAbilityInputID AbilityInputID)`
- Trigger only when local player and pressed input maps to GA_Interact.

4. Update `HandleAbilityInput` ordering:
- Before confirm-branch/world-widget handling, call `TryHandleGAInteractStopInput` and early return if consumed.
- Route `Cancel` through `TryHandleActiveGAInteractCancel` to share one authoritative GA cancel path.
- Preserve current non-GA cancel handlers and confirm-flow logic for cases where no GA-interact session is active.

5. Scope/future-proof rule:
- Any new GA-interact session introduced later must add its active-state + cancel delegate in `TryHandleActiveGAInteractCancel`.
- Do not add GA-specific stop logic in scattered input branches.

6. Validation requirements:
- Build touched files.
- Runtime verification in PIE for local host + client:
  - Start GA_interact machine, press GA_interact again without aiming, confirm immediate exit.
  - Dedicated cancel still exits as before.
  - Confirm-flow interactions with no active GA session remain unchanged.

### WorldEvents
- No new WorldEvents are introduced.
- No new replicated state is introduced.
- Authority model remains unchanged: stop requests still flow through existing server RPC handlers per machine/session.

### Critical Constraints
- GA re-press stop behavior must apply only to active GA_interact sessions.
- Confirm-flow interactions must not be globally remapped to cancel.
- All gameplay-authoritative stop operations must remain server-side via existing RPC paths.
- No aim target requirement may be introduced for stopping an already-active GA_interact session.
- No Blueprint asset edits are required for this feature.

### Edge Cases
- Player presses GA_interact while active machine and crosshair is on a world widget: must cancel session (not click widget).
- Player presses GA_interact with no active GA_interact session: existing interaction behavior must continue.
- Player presses cancel while active GA_interact session: still exits via same stop path.
- Non-local proxies should not run local-only stop routing.
- Multiple active GA machine pointers should not occur; if they do, cancellation order is deterministic by helper ordering.

### Acceptance Criteria
- Re-pressing GA_interact while in any current GA_interact machine/session exits interaction without requiring aim at the interactable.
- Dedicated cancel input still exits the same GA_interact sessions.
- Confirm-flow interactions remain unchanged when no GA_interact session is active.
- Implementation centralizes GA session stop routing in one helper path to reduce future divergence.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Existing GA_interact stop behavior already exists per machine via dedicated cancel handlers; centralizing call sites is compile-feasible.
- [x] Current GA session activity is represented by `bIsSeated` + `FindSeatedReceptionMachine()` and existing `Active*` pointers.
- [x] `StartupAbilities` is available at runtime for detecting which input ID maps to `UEMRGameplayAbility_Interact`.
- [ ] All present and future GA_interact sessions will maintain active-state tracking that can be surfaced through `AEMRPlayerCharacter`.
- [ ] No machine currently requires GA_interact input for in-session non-cancel actions.

## Rejected Approaches

### Approach: Treat `Confirm` input as GA_interact universally
**Tried**: Prototype consumed all `Confirm` presses as cancel when a GA session was active.
**Failed because**: Input-to-ability mapping is configurable (`StartupAbilities`); `Confirm` is not guaranteed to be GA_interact in all setups, and this risks bleeding into confirm-flow logic.
**Lesson**: Detect GA_interact input by ability mapping, not hard-coded input ID.

### Approach: Require current aim target to match active machine before allowing re-press stop
**Tried**: Keep trace/aim dependency for GA_interact re-press cancellation.
**Failed because**: Directly contradicts requirement to stop without needing to aim back at the interactable.
**Lesson**: Stop routing must be state-driven, not trace-driven.

### Approach: Add new replicated “ActiveGAInteractSession” state
**Tried**: Considered introducing new replicated session markers for stop routing.
**Failed because**: Existing authoritative RPC stop paths + active pointers already provide enough information; replication would add unnecessary coupling/complexity.
**Lesson**: Reuse existing player-local active state and existing server RPC endpoints.

## Prototype Validation

### Round 1
**Tested**: Temporary centralized helper in `AEMRPlayerCharacter` that routed both `Confirm` and `Cancel` to existing GA-machine cancel handlers before normal input flow.
**Worked**: Targeted Rider build for touched player files succeeded, confirming feasibility of early input interception + centralized cancel routing.
**Failed**: Design coupling to `Confirm` as GA_interact input was identified as too rigid for configurable mappings.
**Wrong Assumptions**: `Confirm` can safely be treated as GA_interact input in all configurations.
**Spec Changes**: Added mapping-aware input detection requirement based on `StartupAbilities` + `UEMRGameplayAbility_Interact` instead of hard-coding `Confirm`.

### Round 2
**Tested**: Temporary mapping-aware prototype adding `IsGAInteractInput`, `TryHandleActiveGAInteractCancel`, `TryHandleGAInteractStopInput`, integrated at top of `HandleAbilityInput`; then targeted Rider build.
**Worked**: Build succeeded; mapping-aware approach compiles cleanly and preserves existing per-machine server RPC exits.
**Failed**: Runtime PIE verification (listen server + remote client) still pending.
**Wrong Assumptions**: None newly invalidated at compile stage.
**Spec Changes**: Finalized centralized stop-routing design and removed GA-specific cancel duplication from downstream input-branch logic in the implementation plan.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Added mapping-aware refinement and Prototype Validation Round 2 after second compile-backed prototype.
- `v0.3-note` - `specs/README.md` is not present in this repository; architect output follows established in-repo spec structure.
