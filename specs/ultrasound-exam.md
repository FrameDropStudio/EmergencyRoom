# Feature: Ultrasound exam

## Status: APPROVED

## Requirements

### Problem
The ultrasound probe is currently attached to the player’s hand and drives arm IK/physics, which makes the probe feel constrained to the character. The exam should use a free probe that moves independently, without driving the player’s arm.

### What the Player Can Do
- Start and run the ultrasound exam exactly as before.
- Move a free, unattached probe using the ultrasound input controls.
- See the probe move independently of the player’s character mesh, while the player’s arm/hand remains unaffected.
- Continue to use the probe with surface‑aligned rotation against the patient mesh.

### Acceptance Criteria
- The probe mesh is not attached to any player skeletal mesh socket during the ultrasound exam.
- Player arm/hand IK/physics for ultrasound is disabled; the player’s arm does not follow the probe.
- Ultrasound input moves the probe mesh directly; probe rotation aligns to the patient surface as before.
- All other ultrasound exam behaviors (locking to patient, target snap/lock, sliders, exam completion, multiplayer replication) remain unchanged.

### Out of Scope
- New exam mechanics, new UI, or changes to target/slider logic.
- Changes to ultrasound inputs or gameplay ability flow beyond what is needed to detach the probe and disable arm tracking.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Declares probe components and attach/detach behavior.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Implements `AttachProbeToOperator`, `DetachProbe`, `ApplyProbeTransform`, `UpdateProbePosition`, and operator hand targeting.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Holds ultrasound hand target state and physics settings used by the probe.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Ultrasound exam start/end and hand target updates.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` and `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Reads ultrasound hand target values for animation/IK.

### Existing Patterns
- Probe mesh is currently attached to the player mesh on exam start and detached on end.
- Probe movement is updated on the server and replicated via `ProbeWorldLocation/Rotation`.
- Player arm tracking is driven by `UpdateOperatorHandTarget()` with `SetUltrasoundHandTarget()`.

### Terminology
- “Probe” = `ProbeMesh` on `AEMRUltrasoundMachine`
- “Operator” = the player performing the exam
- “Ultrasound exam” = machine-driven exam flow with probe move + sliders

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Remove probe attach to operator and operator hand targeting; keep probe transform replication.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Disable ultrasound arm physics during exam start/end.

### Data Structures
```cpp
// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
void AEMRUltrasoundMachine::TryStartExam(AEMRPlayerCharacter* Player)
{
    ...
    CurrentOperator = Player;
    LockOperator(Player);
    Player->Client_BeginUltrasoundExam(this, ExamInputMappingContext);

    // Probe remains free; no attach to operator.
    RefreshSliderWidget();
    UpdateSliderWidgetOwner();
    ...
}

void AEMRUltrasoundMachine::OnRep_CurrentOperator()
{
    RefreshSliderWidget();
    UpdateSliderWidgetOwner();

    if (CachedPreviousOperator.IsValid() && CachedPreviousOperator.Get() != CurrentOperator)
    {
        CachedPreviousOperator->ClearUltrasoundHandTarget();
    }

    if (!CurrentOperator)
    {
        DetachProbe();
    }

    CachedPreviousOperator = CurrentOperator;
}

void AEMRUltrasoundMachine::OnRep_ProbeTransform()
{
    ApplyProbeTransform();
}

void AEMRUltrasoundMachine::DetachProbe()
{
    if (!ProbeMesh)
    {
        return;
    }

    // Only detach if it was attached to a player mesh.
    USceneComponent* AttachParent = ProbeMesh->GetAttachParent();
    const AActor* ParentOwner = AttachParent ? AttachParent->GetOwner() : nullptr;
    if (ParentOwner && ParentOwner->IsA<AEMRPlayerCharacter>())
    {
        ProbeMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    }
}

void AEMRUltrasoundMachine::ApplyProbeTransform()
{
    if (!ProbeMesh)
    {
        return;
    }

    // Skip only if still attached to the operator (should not happen after change).
    if (CurrentOperator && CurrentOperator->IsLocallyControlled())
    {
        USkeletalMeshComponent* PlayerMesh = CurrentOperator->GetPlayerMeshComponentForSeating();
        if (!PlayerMesh)
        {
            PlayerMesh = CurrentOperator->GetMesh();
        }

        if (PlayerMesh && ProbeMesh->GetAttachParent() == PlayerMesh)
        {
            return;
        }
    }

    ProbeMesh->SetWorldLocationAndRotation(ProbeWorldLocation, ProbeWorldRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void AEMRUltrasoundMachine::UpdateOperatorHandTarget()
{
    // No-op: arm IK/physics removed for ultrasound probe.
}

// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::Client_BeginUltrasoundExam_Implementation(AEMRUltrasoundMachine* Machine, UInputMappingContext* ExamIMC)
{
    ...
    if (WorldWidgetInteraction)
    {
        WorldWidgetInteraction->SetActive(true);
        WorldWidgetInteraction->bEnableHitTesting = true;
    }

    // Do not start ultrasound arm physics.
}

void AEMRPlayerCharacter::Client_EndUltrasoundExam_Implementation(AEMRUltrasoundMachine* Machine)
{
    ResetUltrasoundMoveInput();
    ResetUltrasoundAdjustInput();

    // Do not stop ultrasound arm physics (never started).
    ClearUltrasoundHandTarget();
    ...
}
```

### Implementation Steps
1. In `AEMRUltrasoundMachine::TryStartExam`, remove the call to `AttachProbeToOperator` so the probe stays free.
2. In `AEMRUltrasoundMachine::OnRep_CurrentOperator`, remove any probe attachment or operator hand targeting updates; keep only widget ownership updates and detach on operator exit.
3. In `AEMRUltrasoundMachine::OnRep_ProbeTransform`, remove `UpdateOperatorHandTarget` so probe replication does not drive player IK.
4. Update `AEMRUltrasoundMachine::DetachProbe` to only detach when the probe is actually attached to a player mesh (avoid detaching from the machine root).
5. Update `AEMRUltrasoundMachine::ApplyProbeTransform` to always apply world transform unless the probe is still attached to the operator (defensive).
6. Make `UpdateOperatorHandTarget` a no-op (or remove all call sites) so player arm targets are never updated by ultrasound.
7. In `AEMRPlayerCharacter::Client_BeginUltrasoundExam_Implementation`, remove `BeginUltrasoundArmPhysics()`.
8. In `AEMRPlayerCharacter::Client_EndUltrasoundExam_Implementation`, remove `EndUltrasoundArmPhysics()` and keep the existing input reset and cleanup.

### WorldEvents
- No new WorldEvents. Existing ultrasound gameplay event (`EMRTags::Abilities::Exam::Ultrasound`) remains unchanged.

### Critical Constraints
- Probe movement remains authoritative on the server and replicates via `ProbeWorldLocation/ProbeWorldRotation`.
- Probe continues to align/rotate based on patient surface (no changes to `TraceProbeSurface` or `MakeProbeSurfaceRotation`).
- No changes to ultrasound exam flow, slider logic, or gameplay ability triggers.
- UI and input mappings remain unchanged aside from removing arm physics.

### Edge Cases
- If the probe is still attached to a player mesh (e.g., leftover from older state), `DetachProbe` must safely detach it without breaking the default machine root attachment.
- Local operator must still see probe movement updates; `ApplyProbeTransform` must not early-return in the detached probe case.
- On operator disconnect or exam cancel, probe should keep its last world transform with no arm/IK updates.

### Acceptance Criteria
- The probe mesh is never attached to the player’s skeletal mesh during ultrasound.
- Player arm IK/physics does not activate when the ultrasound exam starts.
- Probe movement and rotation still update against patient surface and replicate correctly.
- Slider phase, target lock, and exam completion behave exactly as before.

---

## Assumptions
- [ ] `bUltrasoundExamActive` and related hand target values are only consumed by animation/IK and not gameplay logic.
- [ ] `ProbeMesh` remains attached to the machine root by default and should not be detached when no player attachment exists.
- [ ] `USceneComponent::GetAttachParent()` and owner checks are sufficient to detect player attachment safely.

---

## Rejected Approaches

### Approach: Keep arm IK/physics while detaching the probe
**Tried**: Considered leaving `BeginUltrasoundArmPhysics` active with a detached probe.  
**Failed because**: Requirement explicitly removes player physics/IK linkage during ultrasound.  
**Lesson**: Any arm-follow behavior must be disabled, not just decoupled from the probe mesh.

### Approach: Keep probe attached and only offset with input
**Tried**: Considered leaving `AttachProbeToOperator` and driving relative offsets.  
**Failed because**: The probe would still be linked to the character mesh, contradicting “free probe” intent.  
**Lesson**: Attachment itself is the coupling; it must be removed.

---

## Prototype Validation

### Round 1
**Tested**: Removed operator probe attachment, removed operator hand target updates, disabled ultrasound arm physics start/end, and guarded `DetachProbe` to only detach when attached to a player.  
**Worked**: Code changes applied cleanly; no Unreal API conflicts found in the touched functions.  
**Failed**: No in-editor runtime validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added DetachProbe guard and ApplyProbeTransform defensive rule to preserve local probe updates.

### Round 2
**Tested**: Re-applied the same detachment/IK removal changes to validate consistency and confirm no hidden dependencies on arm targets.  
**Worked**: No additional dependencies on ultrasound hand targets were found outside animation updates.  
**Failed**: No in-editor runtime validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (Round 1).

### v2
- Added Prototype Validation (Round 2) with no spec changes.

---

## Blocker
