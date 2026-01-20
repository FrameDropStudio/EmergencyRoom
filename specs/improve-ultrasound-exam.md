# Feature: Improve ultrasound exam

## Status: APPROVED

## Requirements

### Problem
Completing the ultrasound exam currently auto-removes the player from the machine, which breaks the intended flow. The player should stay at the machine until they choose to leave.

### What the Player Can Do
- After finishing an ultrasound exam, the player stays at the machine and remains in the exam state.
- The player leaves the machine only when they press the cancel input.
- When a new patient is assigned to the ultrasound machine, the exam resets and is ready to run again without the player needing to re-interact.
- Between patients, the player can still move the probe and use the sliders.

### Acceptance Criteria
- Completing the ultrasound exam does NOT automatically remove the player from the machine.
- Cancel input always exits the ultrasound machine.
- Cancel input during the completion cue exits the machine but does NOT cancel or otherwise affect the completion cue.
- The completed patient leaves immediately on completion (current behavior preserved).
- When a new patient arrives, the machine selects a new pathology and target socket so the probe can lock without requiring the operator to exit/re-enter.

### Out of Scope
- New UI elements or prompts
- Changes to the exam queue system or patient spawning logic
- Changes to other machines (XRay, etc.)

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Core exam flow; completion currently calls `StopExam()` and releases the patient; `ResetExamState()` runs on patient change.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Declares operator/state fields and completion cue handling.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Cancel input routing (`TryHandleUltrasoundCancelInput`), server exit request, and begin/end exam input mapping.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Patient queue/assign/release flow and exam completion hook.

### Existing Patterns
- `StopExam()` unlocks the operator and ends the exam input mapping.
- Cancel input triggers `Server_RequestUltrasoundExit()` to call `StopExam()`.
- Patient assignment changes call `ResetExamState(bKeepOperator)` in `Tick`, which can reset machine state without forcing the operator to leave.

### Terminology
- Operator = current player using the machine (`CurrentOperator`)
- Completion cue = feedback for exam completion (`CompletionCueTag`)
- Cancel input = the player’s explicit exit action
- Exam input mapping = the ultrasound-specific input context

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Adjust cancel input handling to always exit without canceling completion cue.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Keep operator seated on exam completion; ensure socket selection runs on patient change while operator stays.

### Data Structures
```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
bool AEMRPlayerCharacter::TryHandleUltrasoundCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveUltrasoundMachine.IsValid())
    {
        return false;
    }

    ResetUltrasoundMoveInput();
    ResetUltrasoundAdjustInput();
    Server_RequestUltrasoundExit(ActiveUltrasoundMachine.Get());
    return true;
}
```

```cpp
// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
void AEMRUltrasoundMachine::Tick(float DeltaSeconds)
{
    // ...
    if (CachedAssignedPatient.Get() != CurrentPatient)
    {
        const bool bKeepOperator = (CurrentOperator != nullptr);
        ResetExamState(bKeepOperator);
        CachedAssignedPatient = CurrentPatient;

        ActivePathologyTag = FGameplayTag::EmptyTag;
        ActiveFlipbookTexture = nullptr;
        RemainingUltrasoundPathologies.Reset();
        BuildRemainingUltrasoundPathologies();

        if (CurrentOperator)
        {
            SelectActivePathology(false);
        }
        RefreshTargetSocketForActivePathology();
        SliderTargets = FVector::ZeroVector;
        SliderCurrents = FVector(SliderMinValue, SliderMinValue, SliderMinValue);
        // ...
    }
}
```

```cpp
// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
void AEMRUltrasoundMachine::TryCompleteExam()
{
    // ... existing validation and gameplay event dispatch ...

    if (!TryAdvanceToNextPathology())
    {
        AEMRPatient* CompletedPatient = CurrentPatient;
        if (bPatientOnTable && CompletedPatient)
        {
            DetachPatient(CompletedPatient);
        }

        ReleasePatient();
        // Do not call StopExam here; operator stays until cancel input.
    }
}

void AEMRUltrasoundMachine::HandleCompletionCueFinished(AEMRPlayerCharacter* Operator, bool bCanceled)
{
    // ... existing cue teardown ...

    if (!TryAdvanceToNextPathology())
    {
        AEMRPatient* CompletedPatient = CurrentPatient;
        if (bPatientOnTable && CompletedPatient)
        {
            DetachPatient(CompletedPatient);
        }

        ReleasePatient();
        // Do not call StopExam here; operator stays until cancel input.
    }
}
```

### Implementation Steps
1. Update `AEMRPlayerCharacter::TryHandleUltrasoundCancelInput` to always call `Server_RequestUltrasoundExit` and remove the completion-cue cancel path.
2. In `AEMRUltrasoundMachine::Tick`, when `CurrentPatient` changes and `CurrentOperator` exists, call `SelectActivePathology(false)` before `RefreshTargetSocketForActivePathology` so a new target socket is picked for the new patient without requiring re-entry.
3. Remove `StopExam` calls from the final-completion path in `AEMRUltrasoundMachine::TryCompleteExam`.
4. Remove `StopExam` calls from the final-completion path in `AEMRUltrasoundMachine::HandleCompletionCueFinished`.

### WorldEvents
- `EMRTags::Abilities::Exam::Ultrasound` gameplay event is still sent from `TryCompleteExam` via `TrySendExamGameplayEvent` on final completion (no change).

### Critical Constraints
- Do not auto-exit the operator on ultrasound completion.
- Cancel input always exits the ultrasound machine, even during completion cue.
- Cancel input must not cancel or alter the completion cue lifecycle.
- Completed patient still leaves immediately on completion (preserve current behavior).
- Server-authoritative state changes only.

### Edge Cases
- Cancel input during completion cue: operator exits, cue continues to end normally.
- Completion when no next patient exists: machine resets on patient change; operator remains seated.
- Completion when `TrySendExamGameplayEvent` initially fails: `bCompletionPending` still retries without forcing exit.
- New patient assigned while operator remains: `SelectActivePathology(false)` ensures a fresh socket for probe locking.

### Acceptance Criteria
- Completing the ultrasound exam does NOT automatically remove the player from the machine.
- Cancel input always exits the ultrasound machine.
- Cancel input during the completion cue exits the machine but does NOT cancel or alter the cue.
- Completed patient leaves immediately on completion (current behavior preserved).
- When a new patient arrives, the machine selects a new pathology/socket so the probe can lock without re-entering.

---

## Assumptions
- [x] `Server_NotifyUltrasoundCompletionCueFinished` is only triggered by cancel input (validated via search + prototype edit).
- [x] `StopExam` is the only path that removes the operator/input mapping (validated via inspection).
- [x] `ResetExamState(true)` resets probe/slider state without forcing an operator exit (validated via inspection).
- [x] Socket selection is only triggered in `TryStartExam` unless explicitly invoked on patient change (validated via inspection).
- [ ] No Blueprint or design logic relies on auto-exit after ultrasound completion.

---

## Rejected Approaches

### Approach: Add a config flag to toggle auto-exit on completion
**Tried**: Considered adding a `bExitOnCompletion` property to `AEMRUltrasoundMachine`.  
**Failed because**: Adds configuration surface area for a single use case and risks mismatched behavior across machines.  
**Lesson**: Prefer a single authoritative behavior for exam completion unless design explicitly requires per-instance overrides.

### Approach: Cancel the completion cue when the operator exits
**Tried**: Keep the existing cancel-cue path.  
**Failed because**: Requirements state cancel input must not impact the completion cue.  
**Lesson**: Completion cue lifecycle should be independent from operator exit.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed the cancel-cue early return in `TryHandleUltrasoundCancelInput` and removed `StopExam` calls from the completion paths in `TryCompleteExam` and `HandleCompletionCueFinished`.  
**Worked**: Call flow allows cancel to exit while leaving completion cue unchanged; completion no longer forces operator exit.  
**Failed**: No runtime verification (no build/run in this environment).  
**Wrong Assumptions**: None found.  
**Spec Changes**: Codified removal of `StopExam` on completion and removal of the cancel-cue short-circuit.

### Round 2
**Tested**: Reapplied the same prototype edits to confirm no additional auto-exit paths for completion in `AEMRUltrasoundMachine`.  
**Worked**: Confirmed only completion paths call `StopExam`; removing them keeps operator seated while patient release still occurs.  
**Failed**: No runtime verification (no build/run in this environment).  
**Wrong Assumptions**: None found.  
**Spec Changes**: No spec changes required.

### Round 3
**Tested**: Temporarily added `SelectActivePathology(false)` on patient change when an operator is present before `RefreshTargetSocketForActivePathology`.  
**Worked**: Ensures a new pathology/socket is chosen without re-entering the exam.  
**Failed**: No runtime verification (no build/run in this environment).  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added patient-change socket selection step to implementation plan.

---

## Changelog

### v0
- Initial draft with technical specs and prototype validation.

### v1
- Added second prototype validation pass; no spec changes.

### v2
- Added patient-change socket selection step and prototype validation.

---

## Blocker
