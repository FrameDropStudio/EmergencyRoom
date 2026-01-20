# Feature: Improving ultrasound exam

## Status: APPROVED

## Requirements

### Problem
The ultrasound probe sometimes snaps to a patient’s arm when the player is scanning along the torso side, which breaks precise control and feels like the probe is “teleporting” off the intended body surface.

### What the Player Can Do
- During the first phase of the ultrasound exam, the player can move the probe smoothly across the patient’s body surface with WASD.
- The player can intentionally move from torso to shoulder to arm without abrupt, unintended snapping.
- When the player moves the probe along the side of the torso, the probe stays on the intended nearby surface unless the player clearly moves toward the arm.

### Acceptance Criteria
- Moving the probe along the torso sides no longer causes automatic snap/teleport to the arm.
- The player can deliberately move the probe from torso to shoulder to arm with controlled input.
- Probe movement across the body surface remains continuous and responsive to WASD input.
- Target socket detection and progression still behave as they do today (no regressions to exam flow).
- The precision change applies to the proxy-mesh trace (not the skeletal-mesh fallback).

### Out of Scope
- Changes to exam phases, slider gameplay, or target selection logic.
- New animations or changes to patient/character rigs.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Probe surface tracing and position updates (`TraceProbeSurface`, `UpdateProbePosition`).
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Probe tracing tunables (trace distance, sweep radius, offsets, axes).
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Creates/updates the ultrasound skin proxy mesh used for probe tracing.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Sends ultrasound move input to the machine during the exam.

### Existing Patterns
- Probe movement uses a local offset plane relative to `PatientAttachComponent`, then traces against the ultrasound skin proxy component (sweep then line trace).
- If no proxy exists, it falls back to skeletal mesh closest-point collision.
- Probe position is derived from trace impact point + surface normal offset.

### Terminology
- Ultrasound skin proxy (static mesh used for probe surface tracing)
- Probe surface trace (sweep/line trace against proxy)
- Target socket (pathology target used to validate success)

---

## User Feedback
- Probe no longer snaps to the arm, but movement on the patient’s side still feels not fluid (stutter/jitter near the torso side).
- Player should still be able to move from torso to shoulder to arm intentionally; improve surface tracing precision/continuity on the proxy mesh.
- Latest attempt made the probe “move everywhere” and feel worse than before.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Add smoothing tunables and transient smoothing state.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Smooth probe contact point/normal for fluid movement while keeping line-first trace.

### Data Structures
```cpp
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
float ProbeSurfacePositionInterpSpeed = 14.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
float ProbeSurfaceNormalInterpSpeed = 12.0f;

FVector SmoothedProbeContactPoint = FVector::ZeroVector;
FVector SmoothedProbeSurfaceNormal = FVector::UpVector;

// Inside UpdateProbePosition after SurfaceHit is resolved:
const FVector RawContactPoint = SurfaceHit.ImpactPoint;
const FVector RawSurfaceNormal = SurfaceNormal.GetSafeNormal();

LastProbeContactPoint = RawContactPoint;
LastProbeSurfaceNormal = RawSurfaceNormal;
if (!bHasProbeSurfaceHit)
{
    SmoothedProbeContactPoint = RawContactPoint;
    SmoothedProbeSurfaceNormal = RawSurfaceNormal;
}
else
{
    if (ProbeSurfacePositionInterpSpeed > 0.0f)
    {
        SmoothedProbeContactPoint = FMath::VInterpTo(
            SmoothedProbeContactPoint,
            RawContactPoint,
            DeltaSeconds,
            ProbeSurfacePositionInterpSpeed);
    }
    else
    {
        SmoothedProbeContactPoint = RawContactPoint;
    }

    if (ProbeSurfaceNormalInterpSpeed > 0.0f)
    {
        SmoothedProbeSurfaceNormal = FMath::VInterpTo(
            SmoothedProbeSurfaceNormal,
            RawSurfaceNormal,
            DeltaSeconds,
            ProbeSurfaceNormalInterpSpeed).GetSafeNormal();
    }
    else
    {
        SmoothedProbeSurfaceNormal = RawSurfaceNormal;
    }
}

bHasProbeSurfaceHit = true;

const FVector UsedContactPoint = SmoothedProbeContactPoint;
const FVector UsedNormal = SmoothedProbeSurfaceNormal.IsNearlyZero()
    ? RawSurfaceNormal
    : SmoothedProbeSurfaceNormal;
const FVector NewLocation = UsedContactPoint + UsedNormal * ProbeSurfaceOffset;
const FRotator NewRotation = MakeProbeSurfaceRotation(AnchorTransform, UsedNormal);
```

### Implementation Steps
1. Revert `TraceProbeSurface` to anchor-normal line-first + sweep fallback (no dynamic trace direction).
2. Add smoothing tunables (`ProbeSurfacePositionInterpSpeed`, `ProbeSurfaceNormalInterpSpeed`) in the header.
3. Track smoothed contact point/normal and use them when computing `ProbeWorldLocation`/`ProbeWorldRotation`.
4. Keep target validation using raw `LastProbeContactPoint` to avoid gameplay regressions.
5. Reset smoothed values in `ResetExamState` and `ResetExamForNextPathology`.

### WorldEvents
- None. (No WorldEvents or gameplay messages are emitted for probe surface tracing.)

### Critical Constraints
- Only adjust the proxy-mesh trace behavior; do not change the skeletal-mesh fallback path.
- Do not alter exam flow, target detection logic, or slider behavior.
- Keep probe movement continuous (no teleporting or snapping caused by larger-volume traces).
- Maintain precise tracing; avoid enlarging sweep volume beyond existing settings.

### Edge Cases
- Proxy mesh missing: fallback closest-point-on-skeletal-mesh logic remains as-is.
- Smoothing disabled (interp speed = 0): use raw contact point/normal directly.
- Line trace fails due to gaps/holes: sweep fallback should still provide a hit when possible.
- No hits from either trace: keep current probe transform (no forced movement).

### Acceptance Criteria
- Moving along torso sides no longer snaps to the arm.
- Player can intentionally move from torso to shoulder to arm with controlled input.
- Probe movement remains smooth and responsive with no exam flow regressions.
- Only proxy-mesh tracing behavior is adjusted.

---

## Assumptions
- [ ] Proxy mesh collision supports complex line tracing and returns accurate hit points for torso surfaces.
- [ ] Smoothing the contact point/normal improves side-of-body fluidity without breaking target detection.
- [ ] Sweep fallback is still necessary for edge cases where line trace fails.

---

## Rejected Approaches

### Approach: Exclude arms from tracing via collision filtering
**Tried**: Not implemented; considered filtering arm geometry out of the trace.
**Failed because**: Requirement explicitly allows probing the arms when the player moves there.
**Lesson**: Precision should come from trace size/order, not geometry exclusion.

### Approach: Use closest-point-on-collision for proxy mesh
**Tried**: Considered switching proxy tracing to `GetClosestPointOnCollision`.
**Failed because**: It provides an approximate normal derived from the query point direction, which may misalign probe rotation and diverge from current surface-trace behavior.
**Lesson**: Keep surface-normal fidelity by using component traces; improve precision by reducing trace volume/order.

### Approach: Trace along last surface normal
**Tried**: Implemented dynamic trace direction using `LastProbeSurfaceNormal`.
**Failed because**: User reports probe movement became unstable and “moved everywhere.”
**Lesson**: Keep trace direction anchored to the patient reference frame; stabilize with smoothing instead.

---

## Prototype Validation

### Round 1
**Tested**: Reordered `TraceProbeSurface` to line-trace first, sweep fallback second on proxy mesh.
**Worked**: Code compiles logically (uses existing includes and APIs) and preserves current control flow.
**Failed**: Runtime behavior not validated in-engine yet.
**Wrong Assumptions**: None found.
**Spec Changes**: Locked in line-first trace order with sweep fallback; no changes to fallback path.

### Round 2
**Tested**: Re-applied line-first trace ordering to validate no additional dependencies are required.
**Worked**: Change remains localized to `EMRUltrasoundMachine.cpp` with no header or asset changes.
**Failed**: Runtime behavior not validated in-engine yet.
**Wrong Assumptions**: None found.
**Spec Changes**: No spec changes beyond documenting the additional validation.

### Round 3
**Tested**: Prototype dynamic trace direction using last surface normal with anchor-normal fallback.
**Worked**: Localized change within `TraceProbeSurface` with existing member state (`LastProbeSurfaceNormal`, `bHasProbeSurfaceHit`).
**Failed**: Runtime behavior not validated in-engine yet.
**Wrong Assumptions**: None found.
**Spec Changes**: Updated Technical Specs and assumptions to include dynamic trace direction and fallback.

### Round 4
**Tested**: Re-reviewed trace-direction fallback logic for cases where last normal is invalid or diverges from anchor normal.
**Worked**: Logic remains self-contained with no header changes or new dependencies.
**Failed**: Runtime behavior not validated in-engine yet.
**Wrong Assumptions**: None found.
**Spec Changes**: No changes beyond documenting the additional validation.

### Round 5
**Tested**: Designed smoothing of probe contact point/normal while keeping anchor-normal tracing.
**Worked**: Uses existing hit data; adds minimal state and tunable interp speeds.
**Failed**: Runtime behavior not validated in-engine yet.
**Wrong Assumptions**: None found.
**Spec Changes**: Updated Technical Specs, assumptions, and rejected the last-normal tracing approach.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation notes.

### v2
- Added additional rejected approach and Round 2 prototype validation notes.

### v3
- Added user feedback, dynamic trace direction approach, and Round 3 prototype validation notes.

### v4
- Added Round 4 prototype validation notes.

### v5
- Reworked Technical Specs to use smoothing and reverted dynamic trace direction.

---

## Blocker
