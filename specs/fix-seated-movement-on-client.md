# Feature: Fix seated movement on client

## Status: APPROVED

## Requirements

### Problem
Seated interactions feel jittery when the player rotates the camera, especially for clients. This makes seated machines feel unstable and visually unpleasant.

### What the Player Can Do
- When seated at any machine that has a seat mesh, the player can rotate the camera and the seat follows smoothly.
- The local player’s camera stays aligned with the seated character/seat without noticeable offset or desync.
- Other players observing a seated player see a smoother seat rotation, even if it is slightly delayed.

### Acceptance Criteria
- On a listen server, rotating the camera while seated produces smooth, continuous seat movement with no visible stutter.
- On connected clients, seated movement is visibly smoother than today and no longer appears to step or jitter.
- The local player’s camera remains tightly aligned with the seated character/seat (no visible drift or lag).
- Remote observers may see minor smoothing/lag if it improves overall smoothness.
- No regressions to entering/exiting seats or seated machine interactions.

### Out of Scope
- Adding new seats, animations, or camera transition behaviors.
- Changing input sensitivity, camera speed, or general character movement.
- Broad networking changes unrelated to seated movement.

### Open Questions
- None.

---

## User Feedback
- After implementing the smoothing spec, a client who seats spins indefinitely. This is worse than before and must be fixed.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Seated state toggles, camera transitions, and player yaw updates that drive seat rotation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Seated flags and camera transition fields.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Seat mesh yaw offset computed and replicated.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Seat mesh fields and replication properties.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Seat mesh yaw offset computed on server tick; client tick returns early.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Seat mesh fields and replication properties.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Seat mesh yaw offset computed on server tick; tick enabled when seat follow is active.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Seat mesh fields and replication properties.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Hub seating flow (no seat mesh rotation).

### Existing Patterns
- Seat flow attaches player to a seat/lock component, sets control rotation, calls `SetIsSeated(true)`, and disables movement.
- Seat mesh rotation is driven by `SeatMeshYawOffset` (replicated) which is applied directly in `ApplySeatMeshYawOffset()` on clients.

### Terminology
- `SeatMeshYawOffset` = replicated yaw delta for seat mesh rotation.
- `bSeatMeshFollowYaw` = whether a seat mesh should rotate with the operator.
- `SeatedPlayer` / `CurrentOperator` = seated pawn for each machine.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - add smoothing properties and updated function signature.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - smooth seat mesh yaw on all net modes; enable tick for clients.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - add smoothing properties and updated function signature.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - smooth seat mesh yaw before client early-return.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - add smoothing properties and updated function signature.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - smooth seat mesh yaw on all net modes.

### Data Structures
Add per-machine smoothing fields (same pattern across Reception/XRay/LabAnalyzer):

```cpp
// .h
private:
    void UpdateSeatMeshYawFromPlayer(float DeltaSeconds);

    // Use a machine-specific category (e.g., EMR|Machine|Reception, EMR|XRay|Seat, EMR|LabAnalyzer|Seat)
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception", meta = (ClampMin = "0.0"))
    float SeatYawInterpSpeed = 12.0f;

    UPROPERTY(Transient)
    float SeatMeshYawOffsetSmoothed = 0.0f;

    UPROPERTY(Transient)
    bool bSeatMeshYawInitialized = false;

    UPROPERTY(Transient)
    float SeatMeshInitialControlYaw = 0.0f;
```

Update seat mesh application to use the smoothed value:

```cpp
void AEMRReceptionMachine::ApplySeatMeshYawOffset()
{
    if (!SeatMesh || !bSeatMeshAttachCached)
    {
        return;
    }

    FRotator NewRotation = SeatMeshBaseWorldRotation;
    NewRotation.Yaw = FMath::UnwindDegrees(SeatMeshBaseWorldRotation.Yaw + SeatMeshYawOffsetSmoothed);
    SeatMesh->SetWorldRotation(NewRotation, false, nullptr, ETeleportType::None);
}
```

Set the initial control yaw when attaching the seat:

```cpp
void AEMRReceptionMachine::AttachSeatMeshToPlayer(AEMRPlayerCharacter* Player)
{
    // existing setup...
    SeatMeshInitialPlayerYaw = Player->GetActorRotation().Yaw;
    SeatMeshInitialControlYaw = Player->GetController()
        ? Player->GetControlRotation().Yaw
        : SeatMeshInitialPlayerYaw;
    // reset smoothing state
    SeatMeshYawOffsetSmoothed = 0.0f;
    bSeatMeshYawInitialized = false;
}
```

Shared smoothing logic (replicated to each machine class):

```cpp
void AEMRReceptionMachine::UpdateSeatMeshYawFromPlayer(float DeltaSeconds)
{
    if (!bSeatMeshFollowYaw || !SeatMesh || !SeatedPlayer) // XRay/LabAnalyzer use CurrentOperator
    {
        return;
    }

    const bool bHasController = (SeatedPlayer->GetController() != nullptr);
    const float CurrentControlYaw = bHasController
        ? SeatedPlayer->GetControlRotation().Yaw
        : SeatedPlayer->GetActorRotation().Yaw;
    const float TargetOffset = FMath::FindDeltaAngleDegrees(SeatMeshInitialControlYaw, CurrentControlYaw);

    if (HasAuthority())
    {
        SeatMeshYawOffset = TargetOffset; // replicated target
    }

    const bool bLocallyControlled = SeatedPlayer->IsLocallyControlled();
    const float DesiredOffset = bLocallyControlled ? TargetOffset : SeatMeshYawOffset;
    const bool bInstant = bLocallyControlled || SeatYawInterpSpeed <= 0.0f;

    if (!bSeatMeshYawInitialized || bInstant)
    {
        SeatMeshYawOffsetSmoothed = DesiredOffset;
        bSeatMeshYawInitialized = true;
    }
    else
    {
        const float Delta = FMath::FindDeltaAngleDegrees(SeatMeshYawOffsetSmoothed, DesiredOffset);
        const float Step = Delta * FMath::Clamp(DeltaSeconds * SeatYawInterpSpeed, 0.0f, 1.0f);
        SeatMeshYawOffsetSmoothed = FMath::UnwindDegrees(SeatMeshYawOffsetSmoothed + Step);
    }

    ApplySeatMeshYawOffset();
}
```

### Implementation Steps
1. Add smoothing fields (`SeatYawInterpSpeed`, `SeatMeshYawOffsetSmoothed`, `bSeatMeshYawInitialized`) and update `UpdateSeatMeshYawFromPlayer` signature in each machine header.
2. Add `SeatMeshInitialControlYaw` (transient) and set it in `AttachSeatMeshToPlayer` using `Player->GetControlRotation().Yaw` (fallback to actor yaw if no controller).
3. In each machine’s `AttachSeatMeshToPlayer` / `DetachSeatMeshToOriginal`, reset smoothing state (`SeatMeshYawOffsetSmoothed = 0.0f; bSeatMeshYawInitialized = false;`).
4. Update `ApplySeatMeshYawOffset` in each machine to use the smoothed value.
5. Modify `UpdateSeatMeshYawFromPlayer` in each machine to:
   - Compute `TargetOffset` from the seated player’s control rotation (fallback to actor yaw if no controller).
   - Set `SeatMeshYawOffset` on the server only (replicated target).
   - Smooth toward `DesiredOffset` on clients and non-local observers.
   - Use instant updates when the seated player is locally controlled.
   - Remove the `IsNearlyEqual` early return so smoothing completes even when the target offset is stable.
6. Reception: enable ticking on clients when a seat mesh is active (set tick enabled based on `bSeatMeshFollowYaw`, not authority).
7. XRay: call `UpdateSeatMeshYawFromPlayer(DeltaSeconds)` before the early client return in `Tick`.
8. LabAnalyzer: remove the `HasAuthority()` guard around `UpdateSeatMeshYawFromPlayer` in `Tick` (still server-only updates for target).

### WorldEvents
- None. Seat mesh smoothing is visual-only and does not dispatch gameplay events.

### Critical Constraints
- Local seated player must see immediate (no-lag) seat rotation to keep camera alignment.
- Server remains authoritative for the replicated target (`SeatMeshYawOffset`).
- Do not change seat attach/detach flow or interaction gating.
- Do not remove `SeatMeshYawOffset` replication; it is the authoritative target for non-local clients.
- Avoid feedback loops where seat rotation affects the input source used to compute the next target offset.

### Edge Cases
- Seat mesh missing or not cached: guard and early-out (unchanged).
- `SeatedPlayer` / `CurrentOperator` null: skip updates and keep seat at base rotation.
- Interp speed set to `0.0f`: treat as instant updates.
- Client joins mid-seat: smoothing should converge from the replicated target without snapping.
- First update after attach: seed smoothed offset to the desired value to avoid initial drift.
- Controller missing (during possession changes): fallback to actor yaw when computing `TargetOffset`.

### Acceptance Criteria
- Host and clients observe smooth seat rotation while seated.
- Local player sees no visible lag between camera rotation and seat rotation.
- Remote observers see smooth seat rotation with minor acceptable lag.
- Seat enter/exit flow remains unchanged.

---

## Assumptions
- [ ] `SeatMeshYawOffset` is only used for seat mesh visuals (no gameplay logic depends on it).
- [ ] `SeatedPlayer->IsLocallyControlled()` is valid for detecting the local seated player on clients for these machines.
- [ ] Enabling client tick for seat mesh smoothing will not conflict with other machine tick behaviors.
- [ ] `GetControlRotation()` reflects the player’s intended camera yaw while seated and is not altered by seat mesh rotation.

---

## Rejected Approaches

### Approach: Remove replication and compute seat yaw purely from player rotation on all clients
**Tried**: Evaluated using local player rotation for all clients without `SeatMeshYawOffset` replication.
**Failed because**: Risks inconsistencies if a client does not have an up-to-date seated player rotation (relevancy edge cases).
**Lesson**: Keep server as authoritative target, but smooth locally for visuals.

### Approach: Use actor yaw as the client-side source of truth
**Tried**: Client tick computed `TargetOffset` from `GetActorRotation().Yaw` while the seat mesh also rotated locally.
**Failed because**: Caused a feedback loop when the seated pawn was attached to the seat mesh, resulting in indefinite spinning.
**Lesson**: Local updates must use a rotation source that is not affected by seat mesh rotation (control rotation).

---

## Prototype Validation

### Round 1
**Tested**: Prototyped smoothing variables and interpolation logic in `EMRReceptionMachine` (header + cpp) to verify API usage and angle math.
**Worked**: `FindDeltaAngleDegrees` + `UnwindDegrees` interpolation compiles with existing includes and patterns.
**Failed**: Not run-time tested (prototype was reverted after validation).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Noted that client tick must be enabled for smoothing; `OnRep_SeatMeshYawOffset` must avoid snapping.

### Round 2
**Tested**: Prototyped the same smoothing/tick changes in `EMRXRayMachine` to confirm `CurrentOperator` usage and moving seat updates before the client early-return.
**Worked**: Signature changes and tick ordering compile cleanly with existing includes; no additional dependencies needed.
**Failed**: Not run-time tested (prototype was reverted after validation).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Confirmed the need to run `UpdateSeatMeshYawFromPlayer` on clients even when other machine logic is server-only.

### Round 3
**Tested**: Swapped the yaw source to `GetControlRotation().Yaw` in `EMRReceptionMachine` to confirm API availability and angle math feasibility.
**Worked**: `GetControlRotation()` is available on `AEMRPlayerCharacter` and compiles without new includes.
**Failed**: Not run-time tested (prototype was reverted after validation).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Updated the target-offset source to control rotation to avoid seat-mesh feedback loops.

### Round 4
**Tested**: Repeated the yaw-source prototype in `EMRXRayMachine` to confirm the same control-rotation API path works across machine classes.
**Worked**: The same `GetControlRotation()` usage pattern applies cleanly in XRay machine code.
**Failed**: Not run-time tested (prototype was reverted after validation).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Locked the spec to use control-rotation-based target offsets for all seat-mesh machines.

---

## Changelog

### v0
- Initial draft

### v1
- Added context notes and full technical specs
- Documented prototype validation round 1

### v2
- Clarified per-machine categories and operator naming
- Added guidance to remove the early return to allow smoothing to complete

### v3
- Added control-rotation based target offset and initial control yaw caching
- Documented the feedback-loop issue from client spinning

### v4
- Added second prototype round for XRay
- Finalized blocker resolution strategy across all seat-mesh machines

---

## Blocker
