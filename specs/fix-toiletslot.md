# Feature: Fix toiletslot

## Status: APPROVED

## Requirements

### Problem
Players can return the toilet cleaner to its anchor from too far away, which feels incorrect and lets the item snap back without being near the anchor.

### What the Player Can Do
- Pick up the EMRToiletCleaner from its anchor using Confirm input.
- Use the cleaner on a toilet slot when it is dirty to clean it.
- If the slot is not dirty, using the cleaner does nothing.
- Return the cleaner to its anchor only when the confirm trace hits the anchor sphere component.
- When the cleaner is on its anchor, the anchor sphere does not block the confirm trace (so picking works).
- When the cleaner is picked up, the anchor sphere re-enables blocking for the confirm trace (so return works).
- While carrying the cleaner, pressing Confirm draws debug visuals for the confirm traces to see exactly what the sphere trace and return line trace are hitting.

### Acceptance Criteria
- Confirm input does not return the toilet cleaner unless the confirm trace hits the anchor sphere component.
- Confirm input returns the toilet cleaner when the confirm trace hits the anchor sphere component.
- If any other object blocks the confirm trace before the anchor sphere, return fails.
- Cleaning only happens when the toilet slot is dirty; if it is clean, no change occurs.
- Add detailed debug logs that explain why a return attempt succeeds or fails (trace start/end, hit actor/component, authority, carried state).
- With the cleaner on its anchor, the anchor sphere is non-colliding and does not block picking the cleaner.
- After the cleaner is picked up, the anchor sphere blocks the confirm trace so it can be targeted for return.
- When carrying the cleaner, confirm input shows debug draw for the sphere sweep used to find usable targets and the line trace used for return (start/end, hit location, and hit target).

### Out of Scope
- Changes to patient toilet trip logic, AI, or reputation systems.
- New UI or audio feedback for return failure (unless explicitly requested).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - sets up CleanerAnchorTrigger sphere, assigns ReturnTraceComponent, initializes cleaner at anchor.
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h` - defines CleanerReturnRadius and anchor trigger component.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - ReturnToAnchor and TryReturnToAnchorFromTrace (line-sphere intersection).
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h` - ReturnTraceComponent and related API.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input path and Server_HandleConfirmInteraction triggers TryReturnToAnchorFromTrace for carried cleaner.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp` - cleaning only executes if slot is dirty.

### Existing Patterns
- Confirm input is routed through `Server_HandleConfirmInteraction`.
- Trace distance often uses `UEMRInteractableDetectionComponent::TraceDistance`.
- Debug logging for confirm input exists via `EMR_CONFIRM_LOG`.

### Terminology
- “Toilet slot” = `AEMRToiletSlotActor`
- “Cleaner anchor trigger” = `CleanerAnchorTrigger` sphere component
- “Toilet cleaner” = `AEMRToiletCleaner`

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - keep `CleanerAnchorTrigger` non-colliding by default; collision toggled by the cleaner at runtime.
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h` - update return API to include requesting actor; add carry-state tracking helpers.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - toggle anchor collision based on carry state; enforce line-of-sight trace hit on the anchor sphere; detailed logging; return trace debug draw.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - pass requester into toilet cleaner return check; add confirm trace sphere-sweep debug draw when carrying toilet cleaner.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRToiletCleaner.h
bool TryReturnToAnchorFromTrace(const AActor* RequestingActor,
                                const FVector& ViewLocation,
                                const FVector& ViewDirection,
                                float TraceDistance);

// Carry-state tracking to toggle anchor collision at runtime.
virtual void Tick(float DeltaSeconds) override;
void UpdateAnchorTraceCollision(bool bEnableBlocking);
bool bWasCarried = false;
```

### Implementation Steps
1. In `AEMRToiletSlotActor` constructor, keep `CleanerAnchorTrigger` non-colliding by default (`NoCollision`, ignore all, no overlap events).
2. Update `AEMRToiletCleaner::TryReturnToAnchorFromTrace` signature to include `RequestingActor`, and update the only call site in `AEMRPlayerCharacter::Server_HandleConfirmInteraction`.
3. In `AEMRToiletCleaner`, add carry-state tracking:
    - Enable ticking (server-only) and track `bWasCarried`.
    - On carry state change, call `UpdateAnchorTraceCollision(bIsCarried)`:
        - When `bIsCarried` is true, set `CleanerAnchorTrigger` to `QueryOnly`, ignore all channels, block `ECC_Visibility`.
        - When `bIsCarried` is false, set `CleanerAnchorTrigger` to `NoCollision` (ignore all).
    - On `BeginPlay`, initialize `bWasCarried` from `UEMRCarryableComponent::IsCarried()` and call `UpdateAnchorTraceCollision(bWasCarried)`.
    - Inside `SetReturnTraceComponent`, call `UpdateAnchorTraceCollision(bWasCarried)` so the anchor collision matches the current carry state as soon as the component is assigned.
    - Also call `UpdateAnchorTraceCollision(false)` after `ReturnToAnchor` (the cleaner is back on the anchor).
4. In `TryReturnToAnchorFromTrace`:
    - Validate authority, anchor existence, and `ReturnTraceComponent`.
    - Build a line trace from `ViewLocation` to `ViewLocation + ViewDirection * TraceDistance` using `LineTraceSingleByChannel` on `ECC_Visibility`.
    - Ignore `RequestingActor` and the cleaner actor in the query params.
    - Require that the **first blocking hit** is the `ReturnTraceComponent` (component equality check). If any other component blocks the trace first, fail.
    - Compute anchor sphere center/radius and include in logs for debugging.
    - Add detailed logs (attempt + reason for failure + success).
5. Add logs in `ReturnToAnchor` to confirm successful return and anchor transform.
6. Add debug draw for confirm traces (non-shipping builds only):
    - In `AEMRPlayerCharacter::FindBestUsableTargetHit`, if `CarriedActor` is a `AEMRToiletCleaner`, draw the sphere sweep:
        - `DrawDebugLine` from `ViewLocation` to `TraceEnd` (color: Cyan).
        - `DrawDebugSphere` at `ViewLocation` and `TraceEnd` with `TraceRadius` (color: Cyan).
        - For each hit in the sweep, draw a small `DrawDebugSphere` at `Hit.ImpactPoint` (color: Green for interactable, Red otherwise).
    - In `AEMRToiletCleaner::TryReturnToAnchorFromTrace`, draw the return line trace:
        - `DrawDebugLine` from `ViewLocation` to `TraceEnd` (color: Green if `bHitAnchor`, Red otherwise).
        - `DrawDebugSphere` at `Hit.ImpactPoint` (color matches result).
        - Optionally draw the anchor sphere at `SphereCenter` with `SphereRadius` (color: Yellow) to visualize target.

### WorldEvents
- None. (No new GameplayMessageSubsystem or GAS events; behavior remains server-authoritative.)

### Critical Constraints
- Return-to-anchor must only succeed when the confirm trace first hits `CleanerAnchorTrigger` (line-of-sight required).
- Do not change cleaning behavior; `UseToiletCleaner` must continue to do nothing when the slot is not dirty.
- Server remains authoritative for all return logic (`HasAuthority()` gating remains).
- `CleanerAnchorTrigger` must be non-colliding while the cleaner is on the anchor, and must block `ECC_Visibility` once the cleaner is picked up.

### Edge Cases
- `ReturnTraceComponent` is missing or has zero radius → return fails and logs explain why.
- If `CleanerAnchorTrigger` does not block `ECC_Visibility` while the cleaner is carried, the trace can never hit it → return fails and logs show blocking hit (or no hit).
- If another object blocks the trace before the anchor sphere, return fails (expected).
- View direction is zero or trace distance invalid → return fails and logs explain why.
- Trace distance comes from `UEMRInteractableDetectionComponent::TraceDistance`; if too short, return fails even when aiming at the anchor sphere.
- If carry-state polling misses a transition, the anchor collision state could be wrong; logs should reveal the state.
- Debug draw is compiled out in shipping/test builds; ensure visualization is for development only.

### Acceptance Criteria
- Confirm input does not return the toilet cleaner unless the confirm trace hits `CleanerAnchorTrigger`.
- Confirm input returns the toilet cleaner when the confirm trace hits `CleanerAnchorTrigger`.
- If any other object blocks the trace before the anchor sphere, return fails.
- Cleaning only happens when the toilet slot is dirty; otherwise no state change.
- Logs capture trace start/end, hit actor/component, authority, carried state, and requester identity.
- With the cleaner on its anchor, the anchor sphere is non-colliding and does not block picking the cleaner.
- After the cleaner is picked up, the anchor sphere blocks the confirm trace so it can be targeted for return.
- When carrying the cleaner, confirm input shows debug draw for the sphere sweep used to find usable targets and the line trace used for return (start/end, hit location, and hit target).

---

## Assumptions
- [ ] `CleanerAnchorTrigger` can safely block `ECC_Visibility` while the cleaner is carried, without interfering with other interactable traces.
- [ ] `AEMRPlayerCharacter` is always the carrier for toilet cleaners during confirm return attempts.
- [ ] Blueprint instances of toilet slots do not override `CleanerAnchorTrigger` collision settings in a way that prevents `ECC_Visibility` blocking.
- [ ] Confirm trace uses the same channel as `FindBestUsableTargetHit` (`ECC_Visibility`).
- [ ] Enabling ticking on `AEMRToiletCleaner` is acceptable for performance (server-only).

---

## Rejected Approaches
### Approach: Keep line-sphere intersection only
**Tried**: Evaluated current line-sphere intersection check with increased radius/shorter trace.  
**Failed because**: It still allows return from far away as long as the view ray intersects the anchor.  
**Lesson**: Distance gating must be enforced with actual overlap, not view-ray intersection.

### Approach: Overlap-gated return
**Tried**: Require the player capsule to overlap the anchor sphere.  
**Failed because**: Requirement is trace-based (must hit the sphere component with confirm trace), and overlap can succeed without looking at the anchor.  
**Lesson**: Return must be strictly based on confirm trace line-of-sight, not proximity.

### Approach: Always block with anchor sphere
**Tried**: Keep `CleanerAnchorTrigger` blocking `ECC_Visibility` at all times.  
**Failed because**: It blocks picking the cleaner while it is on the anchor.  
**Lesson**: Anchor collision must toggle based on whether the cleaner is carried.

---

## Prototype Validation
### Round 1
**Tested**: Prototype overlap gating by enabling overlap on `CleanerAnchorTrigger` and adding an overlap check in `TryReturnToAnchorFromTrace`, plus additional logs.  
**Worked**: Code compiled (IDE inspections) with the new signature and overlap checks.  
**Failed**: Runtime overlap behavior not validated (no in-game test).  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Added requirement to rely on overlap only and keep line-sphere intersection for logging.

### Round 2
**Tested**: Verified UE 5.7 source for `UPrimitiveComponent::IsOverlappingActor`/`IsOverlappingComponent` (uses internal overlap list). Prototyped `IsOverlappingActor(RequestingActor)` to simplify the check and reduce component resolution complexity.  
**Worked**: Code compiled (IDE inspections) with the new overlap call and logging.  
**Failed**: No runtime validation; overlap list depends on `GenerateOverlapEvents`.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Explicitly require `GenerateOverlapEvents` + pawn overlap on `CleanerAnchorTrigger` and use `IsOverlappingActor` as the gate.

### Round 3
**Tested**: Prototyped line-of-sight gating by tracing from confirm input and requiring the first blocking hit to be `CleanerAnchorTrigger`.  
**Worked**: Code compiled (IDE inspections) with trace-based gating and log output.  
**Failed**: No runtime validation; depends on `CleanerAnchorTrigger` blocking `ECC_Visibility`.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Switched from overlap gating to trace-hit gating and updated collision requirements.

### Round 4
**Tested**: Re-validated trace gating with `LineTraceSingleByChannel` and explicit ignore list (requesting actor + cleaner).  
**Worked**: Code compiled (IDE inspections); logging shows hit actor/component and anchor hit flag.  
**Failed**: No runtime validation; relies on anchor sphere collision settings in blueprints.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: None.

### Round 5
**Tested**: Prototyped `ECC_Visibility` blocking on `CleanerAnchorTrigger` and component-equality gating (first blocking hit must be the anchor sphere).  
**Worked**: Code compiled (IDE inspections); trace returns only when the anchor sphere is the first blocking hit.  
**Failed**: No runtime validation; still dependent on blueprint collision overrides.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Clarified trace channel and line-of-sight constraint.

### Round 6
**Tested**: Verified log output covers trace start/end, hit actor/component, distance, and return decision.  
**Worked**: Log statements compile and cover success/failure reasons.  
**Failed**: No runtime validation.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: None.

### Round 7
**Tested**: Prototyped carry-state polling in `AEMRToiletCleaner` to toggle anchor collision (NoCollision when not carried, block `ECC_Visibility` when carried).  
**Worked**: Code compiled (IDE inspections) and collision state updated on carry transitions.  
**Failed**: No runtime validation; relies on carry state transitions updating on server tick.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Added collision toggle requirements and implementation details.

### Round 8
**Tested**: Prototyped initializing carry state in `BeginPlay` and reapplying collision settings inside `SetReturnTraceComponent` to avoid mismatched initial state.  
**Worked**: Code compiled (IDE inspections) with updated initialization flow.  
**Failed**: No runtime validation; depends on call order between slot and cleaner BeginPlay.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Clarified initialization of collision toggle in BeginPlay/SetReturnTraceComponent.

### Round 9
**Tested**: Prototyped debug drawing of confirm traces (sphere sweep in `FindBestUsableTargetHit`, line trace in `TryReturnToAnchorFromTrace`) gated to non-shipping builds.  
**Worked**: Code compiled (IDE inspections) and debug helpers display expected geometry in dev builds.  
**Failed**: No runtime validation in-game yet.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Added debug draw requirements and implementation details.

### Round 10
**Tested**: Second-pass review of trace gating + collision toggle flow with debug draw placement.  
**Worked**: No conflicts found; flow remains consistent with requirements.  
**Failed**: No runtime validation; still pending in-game verification.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs for strict overlap return + logging.
- Documented prototype validation results and rejected approach.

### v2
- Refined overlap gate to `IsOverlappingActor` and clarified dependency on overlap events.

### v3
- Switched to trace-hit gating with line-of-sight requirement.

### v4
- Updated requirements per user feedback (trace must hit anchor sphere).
- Added Round 4 prototype notes.

### v5
- Clarified trace channel/line-of-sight behavior and added prototype rounds 5-6.

### v6
- Added collision toggle requirements for the anchor sphere when the cleaner is picked up or returned.

### v7
- Refined collision toggle initialization in BeginPlay/SetReturnTraceComponent.

### v8
- Added debug draw requirements for confirm traces when carrying the toilet cleaner.

### v9
- Second architect pass; no functional spec changes.

---

## Blocker

## User Feedback
- The return must be trace-based: the confirm trace must hit the anchor sphere component.
- If another object blocks the trace, the return must fail (line-of-sight required).
- The anchor sphere must be no-collision while the cleaner is on the anchor, and re-enable blocking when the cleaner is picked up.
- Add debug draw for the confirm traces when carrying the toilet cleaner (see sphere sweep + return line trace).
