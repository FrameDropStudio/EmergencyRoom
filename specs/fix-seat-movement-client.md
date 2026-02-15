# Feature: fix-seat-movement-client

## Status: APPROVED

## Requirements

### Problem
In listen-server games, host seating transitions are smooth, but client players still see seat/unseat glitches. This makes interaction quality inconsistent and can make machine usage feel unreliable for clients.

### What the Player Can Do
The client player can sit and stand smoothly in every in-game seating context.
When the client seats, their local transition appears stable and clean.
When the client unseats, they return to normal control cleanly without visual glitches.

### Acceptance Criteria
- In listen-server + client sessions, client local view is smooth for every seat/unseat flow in game that uses player seated state.
- Covered contexts include:
  - Reception machine
  - X-ray machine
  - Lab analyzer machine
  - Hub player slot seating
- No visible jitter, snap-back, or transition artifacts for clients during seat/unseat.
- Repeated seat/unseat cycles remain stable.
- Host behavior remains correct and is not regressed.
- Existing gameplay behavior remains intact (seat, use, cancel/exit, movement restore).

### Out of Scope
- Dedicated server validation or dedicated-server-specific fixes.
- Adding new seating systems or new seatable interactions.
- Broader camera redesign beyond fixing seat/unseat client smoothness.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Central seat state + local camera transition behavior (`SetIsSeated`, `OnRep_IsSeated`, transition blend logic).
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Seat/camera transition API and transition state fields used by all seat flows.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Reception seat/unseat authoritative flow.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - X-ray operator seat/unseat authoritative flow.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Lab analyzer operator seat/unseat authoritative flow.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Hub seating/unseating uses the same player seated-state pipeline.

### Existing Patterns
- Seat/unseat state is server-authoritative and replicated to clients.
- Machines/slots set seat transform, attach/detach, then toggle `SetIsSeated`.
- Player local camera transition is triggered by seated-state changes.
- A local instant-transition request API exists and is called before seat toggles in current seat flows.

### Terminology
- `SetIsSeated` / `bIsSeated`: authoritative seated-state toggle that drives local/replicated seat presentation.
- `RequestInstantSeatedCameraTransition`: local request flag for next seated camera transition.
- `SeatedPlayer` / `CurrentOperator`: machine-side seated actor pointers.
- `SeatPoint` / `SeatExitPoint` / `SeatAttachComponent`: seat entry/exit/attach anchors.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
  - In `OnRep_IsSeated`, set the local instant seat-camera transition request before invoking seated camera transition handling.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
  - No API additions required; existing transient request flag and transition methods are reused.

### Data Structures
```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::OnRep_IsSeated()
{
    if (IsLocallyControlled())
    {
        bInstantSeatedCameraTransitionRequested = true;
    }

    CancelActiveMontagesForSeatedChange();
    RefreshSeatedRenderState();
    HandleSeatedCameraStateChanged();
    ...
}
```

```cpp
// Existing flow reused unchanged
float AEMRPlayerCharacter::ResolveSeatedCameraBlendDuration()
{
    const float Duration = bInstantSeatedCameraTransitionRequested ? 0.f : SeatedCameraBlendDuration;
    bInstantSeatedCameraTransitionRequested = false;
    return Duration;
}
```

### Implementation Steps
1. Update `AEMRPlayerCharacter::OnRep_IsSeated()` to request instant camera transition on locally controlled client replicas.
2. Keep existing seat entry/exit machine and hub callsites unchanged (`RequestInstantSeatedCameraTransition()` remains for host/local authority paths).
3. Ensure camera transition ordering remains:
   - set local request flag
   - call `HandleSeatedCameraStateChanged()`
   - consume request in `ResolveSeatedCameraBlendDuration()`
4. Validate compile for `EMRPlayerCharacter.cpp` and full project build in developer phase.
5. Runtime validation target: listen-server with one remote client across reception, x-ray, lab analyzer, and hub seat/unseat loops.

### WorldEvents
- No new WorldEvents are introduced.
- Existing gameplay state remains server-authoritative via replicated `bIsSeated` transitions.
- No new RPCs or replicated properties are required.

### Critical Constraints
- Gameplay-authoritative seat state must remain server-owned (no client-side authoritative fixes).
- Fix must apply only as local presentation handling on clients when replicated seat state arrives.
- Dedicated server behavior is not expanded or relied upon for acceptance.
- Existing seat interaction flow and movement enable/disable behavior must remain unchanged.

### Edge Cases
- Rapid seat/unseat toggles where `OnRep_IsSeated` fires while a previous camera transition is active.
- Late replication update while locally controlled client is reconnecting possession.
- Seat contexts that share `SetIsSeated` but do not explicitly call machine helpers (hub seating still covered through replication path).
- Missing seat camera socket remains governed by existing `CanUseSeatedCameraSocket` guard.

### Acceptance Criteria
- In listen-server sessions, remote client local camera transitions for seat/unseat are instant/smooth in reception, x-ray, lab analyzer, and hub seat flows.
- No regression of host-local seat/unseat smoothness.
- No regression in seat gameplay behavior (attach/detach, control rotation, movement restore).
- Repeated client seat/unseat cycles do not reintroduce visual stutter.

## Assumptions
- [x] `OnRep_IsSeated` executes on owning clients when server changes `bIsSeated`.
- [x] Existing transition request flag (`bInstantSeatedCameraTransitionRequested`) can be safely set from `OnRep_IsSeated` before `HandleSeatedCameraStateChanged()`.
- [x] Current in-game seat/unseat contexts route through `SetIsSeated` (reception, x-ray, lab analyzer, hub slot).
- [ ] Client-visible glitch is primarily caused by replicated path using non-zero `SeatedCameraBlendDuration`.
- [ ] No additional client seat/unseat contexts outside current `SetIsSeated` callsites are required for this feature scope.

## Rejected Approaches

### Approach: Add new owner-client RPC before each seat toggle
**Tried**: Considered a dedicated client RPC from machines/slot to set the instant transition flag.
**Failed because**: Adds extra network messages and ordering sensitivity versus replication; unnecessary because `OnRep_IsSeated` already defines the client transition point.
**Lesson**: Fix the replicated transition handling at the consumer point (`OnRep`) rather than per-caller RPC fanout.

### Approach: Add new replicated transition token/counter property
**Tried**: Considered replicating an owner-only token to signal instant transitions.
**Failed because**: Duplicates semantics already represented by `bIsSeated` replication and increases state complexity.
**Lesson**: Keep design minimal and leverage existing replicated state transition callback.

### Approach: Force `SeatedCameraBlendDuration = 0` globally
**Tried**: Considered hard-setting camera blend duration to zero for every seated transition path.
**Failed because**: It changes host/local non-replicated behavior globally and removes designer tuning flexibility even when smooth blending is desired elsewhere.
**Lesson**: Apply instant override only for replicated owning-client transitions that currently miss the request flag.

## Prototype Validation

### Round 1
**Tested**: Temporary patch in `OnRep_IsSeated` that sets `bInstantSeatedCameraTransitionRequested = true` for locally controlled clients before camera-state handling.
**Worked**: File-level build for `EMRPlayerCharacter.cpp` succeeded.
**Failed**: Runtime PIE/network behavior was not validated in architect phase.
**Wrong Assumptions**: None invalidated in compile-only prototype.
**Spec Changes**: Locked technical direction to centralized client replicated-path fix in `OnRep_IsSeated`, avoiding multi-file machine changes.

### Round 2
**Tested**: Fresh prototype pass re-applying the same `OnRep_IsSeated` local-owner instant-request patch after rereading specs and callsites.
**Worked**: Rebuild succeeded again for `EMRPlayerCharacter.cpp`; callsite audit confirmed all current seat/unseat contexts use `SetIsSeated`.
**Failed**: Runtime listen-server + client validation still pending for developer phase.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Tightened assumptions to explicitly bind full-seat scope to current `SetIsSeated` callsites; added rejected global-blend-zero approach rationale.

## Changelog
- **v0.1 (Architect Round 1)**: Added technical specs, constraints, assumptions, rejected approaches, and prototype validation for replicated client seat transition fix.
- **v0.1-note**: `specs/README.md` is missing in repository; used existing spec structure conventions.
- **v0.2 (Architect Round 2)**: Revalidated compile feasibility, confirmed current full-seat scope via `SetIsSeated` callsite audit, and refined assumptions/rejected approaches.
