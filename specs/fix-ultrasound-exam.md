# Feature: Fix Ultrasound Exam

## Status: APPROVED

## Requirements

### Problem
Ultrasound exam visuals are incorrect for Metahuman operators because the code sometimes uses the default mesh instead of the configured mesh, and the IK target data is derived in AnimBP in a way that is not thread-safe.

### What the Player Can Do
- Operate the ultrasound machine with Metahuman characters and see the probe and arm/hand alignment match the intended pose.
- See consistent, correct ultrasound arm/hand IK that other players also observe during the exam.

### Acceptance Criteria
- Ultrasound uses the configured mesh component (by name or tag) for both operator and patient where appropriate, matching the XRay pattern.
- The ultrasound arm/hand IK target data is provided by code and consumed safely by the AnimBP (no unsafe runtime lookups in AnimBP).
- All players observe the operator's ultrasound arm/hand IK correctly aligned with the probe during the exam.

### Out of Scope
- Changes to ultrasound exam rules, success conditions, or slider mini-game behavior.
- Changes to non-ultrasound exams.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Core ultrasound exam flow; attaches probe and validates targets; uses mesh lookups.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Patient mesh selection settings (name/tag) and cached mesh logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Stores ultrasound hand target location/rotation and arm physics behavior.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Exposes ultrasound target getters for AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - AnimInstance copies ultrasound target values into anim variables.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Reference implementation for resolving mesh by component name/tag.

### Existing Patterns
- XRay resolves patient mesh via configurable component name/tag before falling back to `GetMesh()`.
- AnimInstance pulls ultrasound target data from PlayerCharacter per-tick.

### Terminology
- "Operator" = player running the ultrasound machine.
- "Probe" = ultrasound tool attached to operator.
- "Target socket" = patient socket used to validate probe placement.
- "Ultrasound hand target" = transform used for hand/arm IK alignment.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add component-space ultrasound target getters and state fields.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Compute component-space targets in `SetUltrasoundHandTarget`; use configured mesh for ultrasound arm physics.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Add new BlueprintReadOnly anim variables for component-space target data.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Populate new anim variables per-tick.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Use configured player mesh for bone/profile validation in `TryStartExam`.
- Content (editor): Player AnimBP that drives ultrasound IK (remove `GetOwningComponent` + inverse transforms, use component-space variables directly).

### Data Structures

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
FVector GetUltrasoundHandTargetLocationCS() const { return UltrasoundHandTargetLocationCS; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
FRotator GetUltrasoundHandTargetRotationCS() const { return UltrasoundHandTargetRotationCS; }

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
FVector UltrasoundHandTargetLocationCS = FVector::ZeroVector;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
FRotator UltrasoundHandTargetRotationCS = FRotator::ZeroRotator;

void SetUltrasoundHandTarget(const FVector& WorldLocation, const FRotator& WorldRotation);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::SetUltrasoundHandTarget(const FVector& WorldLocation, const FRotator& WorldRotation)
{
    bUltrasoundExamActive = true;
    UltrasoundHandTargetLocation = WorldLocation;
    UltrasoundHandTargetRotation = WorldRotation;

    USkeletalMeshComponent* PlayerMesh = GetPlayerMeshComponentForSeating();
    if (!PlayerMesh)
    {
        PlayerMesh = GetMesh();
    }

    if (PlayerMesh)
    {
        const FTransform MeshTransform = PlayerMesh->GetComponentTransform();
        UltrasoundHandTargetLocationCS = MeshTransform.InverseTransformPosition(WorldLocation);
        UltrasoundHandTargetRotationCS = MeshTransform.InverseTransformRotation(WorldRotation.Quaternion()).Rotator();
    }
    else
    {
        UltrasoundHandTargetLocationCS = WorldLocation;
        UltrasoundHandTargetRotationCS = WorldRotation;
    }
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h
UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
FVector UltrasoundHandTargetLocationCS = FVector::ZeroVector;

UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
FRotator UltrasoundHandTargetRotationCS = FRotator::ZeroRotator;
```

### Implementation Steps
1. Add component-space ultrasound target fields + getters to `AEMRPlayerCharacter`.
2. Update `SetUltrasoundHandTarget` to compute component-space target location/rotation using the operator mesh component (`GetPlayerMeshComponentForSeating`, fallback `GetMesh`).
3. Update `ClearUltrasoundHandTarget` to reset the new component-space fields.
4. Update `BeginUltrasoundArmPhysics` and `EndUltrasoundArmPhysics` to use the configured player mesh component (fallback to `GetMesh` if missing).
5. Update `AEMRUltrasoundMachine::TryStartExam` to validate bones/physics profile on the configured operator mesh (fallback `GetMesh`).
6. Add new component-space variables to `UEMRPlayerAnimInstance` and populate them from PlayerCharacter in `NativeUpdateAnimation`.
7. Editor: Update the player AnimBP ultrasound IK graph to use `UltrasoundHandTargetLocationCS` / `UltrasoundHandTargetRotationCS` directly (remove `GetOwningComponent` + inverse transform nodes).
8. Multiplayer verification: host and client both see correct ultrasound arm/hand IK during an active exam.

### WorldEvents
- No new GameplayEvents. Existing `EMR.Abilities.Exam.Ultrasound` flow remains unchanged.
- Replication path to document: `ProbeWorldLocation/ProbeWorldRotation` replicate -> `OnRep_ProbeTransform` -> `UpdateOperatorHandTarget` -> `SetUltrasoundHandTarget` (component-space values updated on each client).

### Critical Constraints
- Always prefer the configured player mesh component for ultrasound operator behavior (metahuman support); do not rely on `GetMesh()` alone.
- AnimBP must not use `GetOwningComponent` or other unsafe runtime queries in the anim graph; it should read component-space values directly.
- Component-space conversion must use the same mesh component that owns the AnimInstance.
- Do not alter ultrasound exam logic, tags, or completion flow.

### Edge Cases
- Configured player mesh component is missing: fall back to `GetMesh()`; if still null, keep existing early-return warnings and abort exam start.
- Arm root bone/profile missing on the chosen mesh: keep existing warning + abort start.
- On clients, `CurrentOperator` may be null when probe transforms replicate; guard in `UpdateOperatorHandTarget` (existing behavior).
- If AnimBP is not updated, IK alignment will be incorrect (explicit editor step required).

### Acceptance Criteria
- Probe attaches to the configured operator mesh during ultrasound exam.
- Ultrasound arm/hand IK uses component-space targets without `GetOwningComponent` in AnimBP.
- Host and all clients see correct operator arm/hand IK alignment during the exam.

---

## Assumptions
- [ ] PlayerCharacter blueprint sets `PlayerMeshComponent` to the Metahuman skeletal mesh component used by the AnimBP.
- [ ] `GetPlayerMeshComponentForSeating` returns the mesh component that owns `UEMRPlayerAnimInstance` for all player variants.
- [ ] The player AnimBP is updated in editor to use component-space variables (`UltrasoundHandTargetLocationCS` / `UltrasoundHandTargetRotationCS`).
- [x] `FTransform::InverseTransformPosition` and `InverseTransformRotation` convert world -> component space as required for IK (validated in UE 5.7 source).
- [ ] `OnRep_ProbeTransform` updates are frequent enough for smooth IK on remote clients.

---

## Rejected Approaches

### Approach: Keep AnimBP inverse transforms using `GetOwningComponent`
**Tried**: Current setup in the AnimBP.
**Failed because**: `GetOwningComponent` is not thread-safe in anim graph evaluation.
**Lesson**: Precompute component-space IK targets on the game thread and expose them as anim variables.

### Approach: Replicate component-space IK targets from server
**Tried**: Considered adding new replicated fields for component-space targets.
**Failed because**: Adds replication cost and duplicates data that each client can compute locally from replicated probe transforms and local mesh.
**Lesson**: Use the existing replicated probe transform and compute component-space targets locally per client.

---

## Prototype Validation

### Round 1
**Tested**: Temporary code to add component-space ultrasound target fields to `AEMRPlayerCharacter` and `UEMRPlayerAnimInstance`, computing component-space values via `GetComponentTransform().InverseTransformPosition/Rotation`.
**Worked**: API signatures exist in UE 5.7; component-space conversion is straightforward and can be computed on the game thread before AnimBP use.
**Failed**: No runtime build available to execute the prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Added component-space target fields and AnimBP update requirement.

### Round 2
**Tested**: Temporary helper to resolve the operator mesh via `GetPlayerMeshComponentForSeating` with fallback to `GetMesh`, wired into ultrasound start and arm physics flow.
**Worked**: Call sites can use the configured mesh component without additional dependencies.
**Failed**: No runtime build available to execute the prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Explicitly require configured mesh usage in ultrasound start/arm physics paths.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation.

### v2
- Added assumption about AnimInstance ownership of the configured mesh component.

---

## Blocker

