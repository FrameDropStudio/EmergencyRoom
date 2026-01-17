# Feature: Fix error in XRay exam

## Status: APPROVED

## Requirements

### Problem
When a player finishes an XRay exam and another patient is waiting for XRay, the completed patient stays on the table and does not continue their flow. This blocks the intended patient progression.

### What the Player Can Do
- After completing an XRay exam, the patient who was scanned gets off the table and continues to their next phase (treatment, reception, or leaving), the same as when no one is waiting.
- A waiting patient is only assigned to the XRay machine after the previous exam is fully completed and the previous patient has left the table.

### Acceptance Criteria
- Completing an XRay exam always results in the scanned patient leaving the table and resuming their AI movement and flow.
- A waiting patient is not assigned to the machine until the previous exam is fully completed and the previous patient has left the table.
- This works whether or not another patient is waiting for XRay.
- No regressions to the current behavior when no patient is waiting.

### Out of Scope
- Changes to the XRay exam gameplay, UI, or input mapping.
- Changes to queue logic for other exam types (CT, Ultrasound, etc.).
- New animations or montage work beyond existing behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - XRay exam flow, patient attach/detach, completion logic, and state reset.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay machine state and components, including operator and patient handling.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Gameplay event for exam completion and call into exam queue.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - CompleteExamForPatient behavior, queue transitions, and OnExamCompleted broadcast.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - OnExamCompleted handling, ReleasePatient, and assigning next patient.

### Existing Patterns
- Exam completion uses a gameplay event tag for XRay, handled by a server-only ability that calls ExamQueueSubsystem::CompleteExamForPatient.
- ExamQueueSubsystem broadcasts OnExamCompleted; machines listen and release current patient, then assign next if available.
- XRay machine attaches patient to table and detaches on completion; uses cached transform to restore position.

### Terminology
- "Exam queue" = waiting list per exam type (XRay/CT/etc.).
- "CurrentPatient" = patient assigned to the machine.
- "OnExamCompleted" = subsystem event used by machines to release and reassign.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - add a release gating hook and move `ReleasePatient` to protected for subclass control.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - gate `OnExamCompleted` auto-release through the hook.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - override the release gating hook for XRay.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - detach the completed patient and release after detachment.

### Data Structures
```cpp
// EMRBaseMachine.h (protected)
virtual bool ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const;

UFUNCTION(BlueprintCallable, Category = "EMR|Machine")
void ReleasePatient(); // moved from private to protected

// EMRBaseMachine.cpp
bool AEMRBaseMachine::ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const
{
    return true;
}

// EMRXRayMachine.h (protected)
virtual bool ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const override;

// EMRXRayMachine.cpp
bool AEMRXRayMachine::ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const
{
    return !ExamTag.MatchesTagExact(EMRTags::Abilities::Exam::XRay);
}
```

### Implementation Steps
1. In `AEMRBaseMachine`, add `ShouldReleasePatientOnExamCompleted` (default true) and move `ReleasePatient` to protected.
2. In `AEMRBaseMachine::OnExamCompleted`, call `ShouldReleasePatientOnExamCompleted` before `ReleasePatient`.
3. In `AEMRXRayMachine`, override `ShouldReleasePatientOnExamCompleted` to return false for XRay exam tags.
4. In `AEMRXRayMachine::TryCompleteExam`, capture `CompletedPatient` before dispatching the gameplay event. On success:
   - Set `bKeepOperatorAfterCompletion = true`.
   - If `bPatientOnTable`, call `DetachPatient(CompletedPatient)` (use the captured pointer).
   - Call `ReleasePatient()` after detachment to allow the next patient assignment.
   - Log using `CompletedPatient` to avoid referencing a potentially swapped `CurrentPatient`.

### WorldEvents
- `UEMRExamQueueSubsystem::OnExamCompleted` still broadcasts for XRay, but `AEMRXRayMachine` defers the auto-release until after detaching the completed patient.
- `AEMRXRayMachine::TryCompleteExam` continues to dispatch `EMRTags::Abilities::Exam::XRay` gameplay events to trigger `UEMRGameplayAbility_PerformXRay`.

### Critical Constraints
- All changes must remain server-authoritative (`HasAuthority()` checks stay intact).
- Only XRay machines defer auto-release; other exam machines keep existing behavior.
- A waiting patient must not be assigned until after the completed patient is detached from the table.
- No changes to exam queue logic, UI, or input mapping.

### Edge Cases
- If the gameplay event dispatch fails, `bCompletionPending` remains true and no release occurs.
- If `CompletedPatient` is null (should be guarded by early return), skip detachment and release.
- Patients in `Leaving` phase still complete and detach before release.
- Multiple queued patients should continue to be assigned sequentially after each detach.

### Acceptance Criteria
- Completing an XRay exam always results in the scanned patient leaving the table and resuming their AI movement and flow.
- A waiting patient is not assigned to the machine until the previous exam is fully completed and the previous patient has left the table.
- This works whether or not another patient is waiting for XRay.
- No regressions to the current behavior when no patient is waiting.

---

## Assumptions
- [x] `AEMRBaseMachine::OnExamCompleted` is the only automatic release path for exam machines (validated by code search).
- [ ] Moving `ReleasePatient` to protected does not break Blueprint access or existing subclass expectations.
- [ ] `DetachPatient` immediately restores movement so the patient can resume pathing without extra delay.
- [ ] Deferring release in XRay does not introduce timing issues with other machine types.

---

## Rejected Approaches

### Approach: Delay or modify `UEMRExamQueueSubsystem::OnExamCompleted` for XRay
**Tried**: Considered gating the broadcast in the subsystem based on exam type.  
**Failed because**: It couples queue logic to machine-specific behavior and risks impacting all exam machines.  
**Lesson**: Release timing should be controlled at the machine level, not inside the shared queue subsystem.

---

## Prototype Validation

### Round 1
**Tested**: Added a release-gating hook in `AEMRBaseMachine`, overrode it in `AEMRXRayMachine`, and updated `TryCompleteExam` to detach the completed patient before calling `ReleasePatient()`.  
**Worked**: The hook cleanly bypassed base auto-release for XRay, and the completed patient could be detached using a captured pointer.  
**Failed**: No runtime/compile validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Adopted a hook-based deferral and a captured `CompletedPatient` pointer for detachment/logging.

### Round 2
**Tested**: Re-applied the hook-based patch and verified `ReleasePatient` usage sites via search; set `bKeepOperatorAfterCompletion` before release.  
**Worked**: No other exam machines depended on private access to `ReleasePatient`, and the ordering keeps the operator seated for the next patient.  
**Failed**: No runtime/compile validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Confirmed ordering and logging based on `CompletedPatient` to avoid stale `CurrentPatient`.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approach, and prototype validation.

---

## Blocker
