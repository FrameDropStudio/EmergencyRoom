# Feature: fix-xray-machine

## Status: APPROVED

## Requirements

### Problem
After successfully completing an XRay exam, the player is automatically removed from the XRay machine. This breaks the expected flow; the player should remain at the machine and only leave when they explicitly cancel.

### What the Player Can Do
- The player completes an XRay exam and stays at the machine exactly as they are (still locked in the XRay interaction).
- The player leaves the XRay machine only when they press the cancel input.
- The patient continues to leave the table on exam completion as it already does today.

### Acceptance Criteria
- Completing an XRay exam does NOT move or detach the player from the XRay machine.
- Completing an XRay exam does NOT switch the player out of the XRay interaction state.
- Pressing cancel while at the XRay machine ends the interaction and returns the player to normal movement.
- Patient detach/exit flow on exam completion remains unchanged.

### Out of Scope
- Any changes to exam scoring, pathology logic, or how XRay targets are detected.
- Any new UI or VFX work for XRay completion.
- Any changes to patient behavior or timing on leaving the table.

### Open Questions
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- Source/LOD/Private/Interaction/EMRXRayMachine.cpp - Exam completion currently calls StopExam and detaches the patient.
- Source/LOD/Public/Interaction/EMRXRayMachine.h - Declares TryCompleteExam and StopExam behavior.
- Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp - Cancel input triggers Server_RequestXRayExit, which calls StopExam.
- Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp - Exam completion is driven by gameplay event for XRay.
- Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp - XRay machine interaction is initiated via gameplay event.

### Existing Patterns
- XRay exit is explicitly tied to Cancel input via TryHandleXRayCancelInput and Server_RequestXRayExit.
- XRay completion triggers TryCompleteExam, which currently ends the interaction.

### Terminology
-  Operator = player character using the XRay machine (CurrentOperator).
- Cancel input = EAbilityInputID::Cancel in AEMRPlayerCharacter.

---

## Technical Specs

### Affected Files
- Source/LOD/Private/Interaction/EMRXRayMachine.cpp
- Source/LOD/Public/Interaction/EMRXRayMachine.h (no API change, but referenced for function signatures)
- Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp (behavior remains; verify cancel flow still works)

### Data Structures
No new data structures. Modify existing function flow:

`cpp
// EMRXRayMachine.cpp
void AEMRXRayMachine::TryCompleteExam();
void AEMRXRayMachine::StopExam(AEMRPlayerCharacter* Player, bool bFromCancel);
`

Planned behavior change (server authority only):

`cpp
void AEMRXRayMachine::TryCompleteExam()
{
    // ... existing validation and gameplay event dispatch ...

    if (bPatientOnTable && CurrentPatient)
    {
        DetachPatient(CurrentPatient); // keep patient flow unchanged
    }

    // Do NOT call StopExam here; operator stays locked until Cancel input
}
`

### Implementation Steps
1. In AEMRXRayMachine::TryCompleteExam, remove the completion-time call to StopExam(CurrentOperator, false) so the operator stays attached and locked after exam completion.
2. Keep patient detachment in TryCompleteExam as-is to preserve existing patient flow.
3. Verify cancel flow still calls Server_RequestXRayExit ? StopExam(..., true) and returns player to normal movement.
4. Ensure no other code path (e.g., ResetExamState) unintentionally changes the new behavior beyond existing rules.

### WorldEvents
- No new events. Existing gameplay event dispatch remains:
  - Tag: EMR.Abilities.Exam.XRay
  - Target: CurrentPatient
  - OptionalObject: 	his (AEMRXRayMachine)
- **Change**: The completion event no longer triggers operator exit; exit is only via Cancel input.

### Critical Constraints
- Keep server authority: TryCompleteExam and StopExam remain server-only behaviors.
- Do not change patient attach/detach flow on completion.
- Operator exit must only happen on Cancel input or existing reset flows (e.g., assigned patient changes).

### Edge Cases
- If CurrentOperator disconnects or the assigned patient changes, ResetExamState may still call StopExam; this is acceptable and should remain unchanged.
- If completion happens while controller is missing (CompletionPending), operator should still remain attached once completion finalizes.
- If CurrentOperator is null, no operator exit occurs (unchanged behavior).

### Acceptance Criteria
- Completing an XRay exam does NOT move or detach the player from the XRay machine.
- Completing an XRay exam does NOT switch the player out of the XRay interaction state.
- Pressing cancel while at the XRay machine ends the interaction and returns the player to normal movement.
- Patient detach/exit flow on exam completion remains unchanged.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] Cancel input uses Server_RequestXRayExit which calls StopExam and will still function while the operator remains attached after completion.
- [ ] No other system requires StopExam to be called on completion for state cleanup beyond player exit.
- [ ] Keeping CurrentOperator set after completion does not block future machine use (i.e., follow-up flow handles reassignment or reset as needed).

---

## Rejected Approaches

### Approach: Add a new  Completed state and auto-unlock after timeout
**Tried**: Considered adding a completion timer to exit the machine automatically.
**Failed because**: Conflicts with requirement that exit should only happen on Cancel input.
**Lesson**: Keep completion side-effects minimal; do not add new exit mechanisms.

### Approach: Gate StopExam to Cancel-only globally
**Tried**: Temporarily short-circuited StopExam when FromCancel is false.
**Failed because**: Other code paths (e.g., reset flows) legitimately call StopExam without cancel to recover machine state.
**Lesson**: Only remove the completion-time call from TryCompleteExam, do not change StopExam semantics.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed the completion-time StopExam call in TryCompleteExam to validate that the operator can remain attached without compile-time or logical dependency issues in the function body.
**Worked**: TryCompleteExam completes with patient detachment and gameplay event dispatch without requiring StopExam to run.
**Failed**: N/A
**Wrong Assumptions**: N/A
**Spec Changes**: Confirmed that simply removing the completion StopExam call is viable and aligns with requirements.

### Round 2
**Tested**: Temporarily gated StopExam to only run when FromCancel is true to validate whether global cancel-only behavior is safe.
**Worked**: N/A
**Failed**: Identified legitimate non-cancel call sites (e.g., reset flows) that would be broken by changing StopExam globally.
**Wrong Assumptions**: That all non-cancel StopExam calls were safe to ignore.
**Spec Changes**: Added a rejected approach note; kept the change limited to TryCompleteExam only.

---

## Changelog

### v0
- Initial draft with technical specs and validation notes

---

## Blocker
