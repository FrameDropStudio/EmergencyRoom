# Feature: Improve IV Stand treatment

## Status: APPROVED

## Requirements

### Problem
The current IV treatment uses a moving decal to indicate the target area, which feels less physical and less believable. The player needs a tangible, surface-following cannula indicator that behaves like a real instrument and visually attaches when placed correctly.

### What the Player Can Do
- Start IV treatment and see a cannula mesh moving across the patient’s skin, conforming to the body surface.
- Click confirm when the cannula reaches the correct spot.
- If the timing is correct, the cannula visibly attaches to the patient and stays in place until the patient leaves the bed.
- If the timing is wrong, the cannula movement pauses for a short, editable duration, then resumes so the player can retry until success or the patient leaves.
- If the player cancels before success, the cannula is removed.
- All players can see the cannula indicator during the treatment.

### Acceptance Criteria
- The decal indicator is fully replaced by a cannula mesh during IV treatment.
- The cannula visibly follows the patient’s skin surface while moving (no obvious floating or clipping).
- The cannula opacity is dim while out of range and fully opaque when in the correct spot (material param `Opacity`).
- On correct confirm, the cannula stops moving and stays attached to the patient until the patient leaves the bed.
- On incorrect confirm, movement pauses for a configurable duration (default 1.0s) and then resumes automatically.
- All connected players can see the cannula and its ready-state opacity changes.
- On cancel before success, the cannula is removed/hidden.

### Out of Scope
- Changing the success timing rules or tolerance logic.
- New input controls or UI.
- New animations or audio unless explicitly requested.
- Changes to patient pathology/treatment rules.
- Creating the cannula mesh or material assets (these will be set in editor).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - current IV stand fields (decal, target socket, offsets, tolerance).
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - decal movement, confirm handling, tolerance check, and treatment flow.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - probe surface-following logic and skin proxy tracing for ultrasound.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - ultrasound skin proxy mesh config fields.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - creation/attachment of ultrasound skin proxy component.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - IV stand confirm/cancel RPC flow.

### Existing Patterns
- Ultrasound probe movement traces against a patient “skin proxy” mesh and aligns to surface normals.
- IV stand logic already handles operator lock, confirm input, and tolerance checks.

### Terminology
- IV Stand / Intravenous Medication = the treatment station.
- Skin proxy = static mesh attached to patient used for surface tracing.
- Target socket = patient socket used as the valid placement region.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - replace decal fields with cannula mesh + opacity/pause settings and new replicated state.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - decal-style cannula movement, pause-on-miss flow, attach-on-success, and opacity updates.

### Data Structures
```cpp
// EMRIntravenousMedicationStand.h (new/updated fields)

UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
TObjectPtr<UStaticMeshComponent> CannulaMesh = nullptr;

UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
FVector CannulaBounds = FVector(15.0f, 15.0f, 0.0f);

UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
float CannulaMoveSpeed = 15.0f;

UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
float TargetToleranceRadius = 8.0f;

UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
FRotator CannulaRotationOffset = FRotator::ZeroRotator;

UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
FVector CannulaLocationOffset = FVector::ZeroVector;

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
float MissPauseDuration = 1.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula")
FName CannulaOpacityParameterName = TEXT("Opacity");

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0", ClampMax = "1.0"))
float CannulaReadyOpacity = 1.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0", ClampMax = "1.0"))
float CannulaDimOpacity = 0.35f;

UPROPERTY(ReplicatedUsing = OnRep_CannulaOffset)
FVector CannulaOffset = FVector::ZeroVector;

UPROPERTY(ReplicatedUsing = OnRep_CannulaActive)
bool bCannulaActive = false;

UPROPERTY(ReplicatedUsing = OnRep_CannulaAttached)
bool bCannulaAttached = false;

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.01"))
float CannulaNetUpdateInterval = 0.1f;

UPROPERTY()
FTimerHandle MissPauseTimer;

UPROPERTY()
bool bCannulaMovementPaused = false;

FVector ServerCannulaOffset = FVector::ZeroVector;
FVector CannulaTargetOffset = FVector::ZeroVector;
float CannulaNetUpdateAccumulator = 0.0f;
bool bHasCannulaTarget = false;

UPROPERTY(Transient)
TObjectPtr<UMaterialInstanceDynamic> CannulaMID = nullptr;

// New helpers
void UpdateCannulaMovement(float DeltaSeconds);
void ApplyCannulaOffset(const FVector& Offset);
void UpdateCannulaVisibility();
void UpdateCannulaOpacity(bool bInRange);
void PickNewCannulaTarget();
bool IsCannulaWithinTolerance() const;
bool IsOffsetWithinTolerance(const FVector& Offset) const;

UFUNCTION()
void OnRep_CannulaOffset();

UFUNCTION()
void OnRep_CannulaActive();

UFUNCTION()
void OnRep_CannulaAttached();

void StartMissPause();
void HandleMissPauseTimer();

void AttachCannulaToPatient();
void DetachCannulaFromPatient();
```

### Implementation Steps
1. **Component swap**: Replace the decal component with a `UStaticMeshComponent` (`CannulaMesh`) on `AEMRIntravenousMedicationStand`. Configure `NoCollision`, `Movable`, and default hidden/visible state like the existing decal flow.
2. **Decal-style movement**: Implement `ApplyCannulaOffset` by copying the previous decal logic: use the target socket transform, `CannulaRotationOffset`, `CannulaLocationOffset`, and `CannulaOffset` to set the cannula world transform (no surface tracing).
3. **Movement loop**: Rename/repurpose decal state into cannula state (`CannulaOffset`, `CannulaTargetOffset`, `bHasCannulaTarget`). Tick on server only and call `UpdateCannulaMovement` when `bCannulaActive` and not paused/complete.
4. **Pause-on-miss**: On failed confirm, call `StartMissPause()` which sets `bCannulaMovementPaused = true`, starts a timer for `MissPauseDuration`, and stops movement updates. When the timer fires, clear pause and allow movement to continue; also clear `bHasCannulaTarget` so a new target is picked.
5. **Opacity feedback**: Create a MID on `CannulaMesh` and set scalar `Opacity` to `CannulaReadyOpacity` or `CannulaDimOpacity`. Update opacity on server each tick and on client in `OnRep_CannulaOffset`, `OnRep_CannulaActive`, and `OnRep_CannulaAttached` to keep all players in sync.
6. **OnRep handling**: In `OnRep_CurrentPatient`, call `ApplyCannulaOffset`, `UpdateCannulaVisibility`, and `UpdateCannulaOpacity`. If `bCannulaAttached` is true, re-run `AttachCannulaToPatient()` to rebind after replication order changes.
7. **Success attach**: On successful confirm, mark `bCannulaAttached = true`, stop movement (`bCannulaActive = false`), and call `AttachCannulaToPatient()` using `KeepWorldTransform`. Keep the cannula visible until `UpdateCurrentPatient` detects the patient left the bed.
8. **Cancel/cleanup**: On cancel or forced stop (`bFromCancel = true`), call `DetachCannulaFromPatient()`, hide the cannula, and reset offsets/targets. Clear pause and completion timers when the patient changes or leaves.
9. **Replication**: Replicate `CannulaOffset`, `bCannulaActive`, and `bCannulaAttached`. Use `CannulaNetUpdateInterval` to throttle offset replication like the existing decal logic.

### WorldEvents
- None added. IV treatment still uses existing gameplay cues and treatment subsystem calls.

### Critical Constraints
- Cannula must use material parameter `Opacity` for ready/dim feedback.
- Cannula is visible to all players (replicated state and OnRep updates).
- Cancel before success removes cannula immediately.
- Success attaches cannula to the patient mesh and keeps it until the bed’s patient changes.
- Server remains authoritative for movement, tolerance checks, and confirmation.

### Edge Cases
- Missing patient mesh or target socket: cannula stays hidden and treatment cannot start.
- Pause timer active when patient leaves: clear pause and hide cannula.
- Late-joining clients: `OnRep_CannulaAttached` + `OnRep_CannulaOffset` must restore correct visibility and opacity.
- `MissPauseDuration <= 0`: treat as no pause (resume immediately).

### Acceptance Criteria
- Cannula mesh replaces the decal and follows the existing decal-style movement (socket + offsets).
- Opacity switches between dim/full using `Opacity` parameter while moving.
- Success attaches cannula to patient until they leave the bed.
- Failure pauses movement for `MissPauseDuration` then resumes.
- Cancel removes cannula immediately.
- All clients see the same cannula state and opacity.

---

## Assumptions
- [ ] Existing IV stand instances do not depend on `NeedleDecal` or decal-only properties; replacing with a cannula mesh will not break serialized assets. (If this is false, add property redirects or keep the decal component hidden.)
- [ ] Cannula material created in editor exposes a scalar `Opacity` parameter.
- [ ] Attaching the cannula component from the stand actor to the patient mesh is safe in networked play.

---

## Rejected Approaches

### Approach: Keep decal and only add cannula on success
**Tried**: Considered leaving the moving decal and spawning the cannula only after success.
**Failed because**: Requirement is to replace the decal with a moving cannula during treatment.
**Lesson**: The cannula must be the only visible placement indicator.

### Approach: Drive readiness with color instead of opacity
**Tried**: Reusing the decal color feedback logic for the cannula.
**Failed because**: Requirement specifies the `Opacity` material parameter instead of color.
**Lesson**: Use scalar opacity values for feedback.

### Approach: Surface-following cannula (ultrasound-style trace)
**Tried**: Projecting the cannula onto the patient surface using the ultrasound proxy trace.
**Failed because**: User feedback indicates it is too hard to tune; keep the original decal-style movement.
**Lesson**: Prefer the established offset movement when surface alignment is unnecessary or brittle.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary surface-trace helper in `EMRIntravenousMedicationStand.cpp` using `GetOrCreateUltrasoundSkinProxyComponent()` plus `LineTraceComponent` and a skeletal-mesh fallback to compute a surface point and rotation.
**Worked**: Access to the skin proxy component and line trace flow is viable; the rotation math mirrors the ultrasound probe approach.
**Failed**: No runtime validation performed (code-only prototype).
**Wrong Assumptions**: None found.
**Spec Changes**: Added explicit surface-trace helpers and parameters to Technical Specs.

### Round 2
**Tested**: Temporarily attached the cannula component to the patient mesh using `AttachToComponent(..., KeepWorldTransform)` from the IV stand actor.
**Worked**: Attaching across actors is supported; the patient mesh is accessible via `ResolvePatientMeshFor(...)`.
**Failed**: No runtime validation performed (code-only prototype).
**Wrong Assumptions**: None found.
**Spec Changes**: Clarified attach-on-success + OnRep reattach handling.

### Round 3
**Tested**: Swapped the cannula placement to use the existing decal-style socket + offset transform (no surface tracing).
**Worked**: Matches the previous IV stand movement logic and avoids additional trace dependencies.
**Failed**: No runtime validation performed (code-only prototype).
**Wrong Assumptions**: None found.
**Spec Changes**: Removed surface-trace parameters and updated placement steps.

---

## Changelog

### v0
- Initial draft from Designer phase.

### v1
- Added cannula surface-trace implementation details, pause-on-miss flow, and attachment rules.

### v2
- Added OnRep reattach step and documented attachment prototype.

### v3
- Switched cannula placement to decal-style movement; removed surface trace requirements.

---

## Blocker

## User Feedback
- Keep the cannula mesh, but do NOT use surface-following; retain the original decal-style movement (socket + offset movement). Surface following is too hard to tune.
