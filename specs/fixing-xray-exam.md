# Feature: Fixing XRay exam

## Status: APPROVED

## Requirements

### Problem
In multiplayer, the XRay exam/treatment flow only fully works for the host. When a client completes the exam, the patient does not transition correctly (tags/queue not updated). When a client cancels, the player leaves the machine but the patient’s state does not match host behavior.

### What the Player Can Do
- Any player (host or client) can complete the XRay exam, and completion fully registers.
- After completion, the patient leaves the table and transitions to the correct next step (treatment or another queue) based on existing exam rules.
- If a client cancels the XRay exam, the player exits the machine but the patient remains on the table until the exam succeeds or the patient’s patience reaches 0 (matching host behavior).
- If a patient’s patience reaches 0 mid-exam, they leave immediately.
- All players see the same updated patient state (phase/tags/queue) after client completion or cancel.

### Acceptance Criteria
- In multiplayer, a non-host client completes the XRay exam: the patient receives the XRay completion tag(s), is removed from the exam queue, and transitions appropriately.
- In multiplayer, a non-host client cancels the XRay exam: the player exits the machine, and the patient remains on the table; exam progression/tags remain unchanged until success or patience reaches 0.
- If patience reaches 0 mid-exam, the patient leaves immediately for all players.
- Host completion/cancel behavior remains unchanged.

### Out of Scope
- Changes to XRay exam mechanics (target detection, dot behavior, input mapping).
- New UI, animations, VFX, or audio.
- Changes to exam requirement data tables or non-XRay exam logic.
- New UI/log updates.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - XRay exam flow; completion/cancel handling and patient attach/detach.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - machine state and operator replication.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - completes exam and updates exam queue on authority.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformXRay.h` - XRay exam ability trigger tag and effect refs.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - SendGameplayEvent routes gameplay events to PlayerState ASC.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - applies completion tags and transitions patient to treatment/next step.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - XRay input handling and server RPCs.

### Existing Patterns
- XRay completion uses gameplay events (EMR.Abilities.Exam.XRay) to trigger abilities.
- Exam queue subsystem owns patient queue tags and transitions after completion.

### Terminology
- Operator: the player currently using the XRay machine.
- Exam queue: patient waiting lists managed by the ExamQueue subsystem.
- Completion tag: tag applied to mark an exam as finished.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - add forward declaration for `FGameplayEventData` and a private helper signature for dispatching the exam gameplay event through the operator ASC.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - send the XRay completion event via the operator ASC and only detach the patient after the event is dispatched.

### Data Structures
```cpp
// EMRXRayMachine.h (forward decls)
struct FGameplayEventData;

// EMRXRayMachine.h (private)
bool TrySendExamGameplayEvent(AEMRPlayerCharacter* Operator, const FGameplayEventData& EventData);

// EMRXRayMachine.cpp
bool AEMRXRayMachine::TrySendExamGameplayEvent(AEMRPlayerCharacter* Operator, const FGameplayEventData& EventData)
{
    if (!Operator)
    {
        return false;
    }

    UAbilitySystemComponent* OperatorASC = Operator->GetAbilitySystemComponent();
    if (!OperatorASC)
    {
        return false;
    }

    FGameplayEventData EventPayload = EventData;
    if (!IsValid(EventPayload.Instigator))
    {
        EventPayload.Instigator = Operator;
    }

    OperatorASC->HandleGameplayEvent(EventPayload.EventTag, &EventPayload);
    return true;
}
```

### Implementation Steps
1. Add a forward declaration for `FGameplayEventData` in `EMRXRayMachine.h`.
2. Add `TrySendExamGameplayEvent` private helper declaration to `AEMRXRayMachine`.
3. Implement the helper in `EMRXRayMachine.cpp` using `AEMRPlayerCharacter::GetAbilitySystemComponent()` and `HandleGameplayEvent`.
4. Update `TryCompleteExam`:
   - Keep the existing PlayerController null check and pending behavior.
   - Build `FGameplayEventData` with:
     - `EventTag = EMRTags::Abilities::Exam::XRay`
     - `Target = CurrentPatient`
     - `OptionalObject = this`
     - `EventMagnitude = 1.0f`
   - Call `TrySendExamGameplayEvent(CurrentOperator, EventData)`.
   - If it returns false, set `bCompletionPending = true` and return without detaching the patient.
   - If it succeeds, set `bCompletionPending = false`, then detach the patient (if on table) and proceed as before.

### WorldEvents
- Server: `AEMRXRayMachine::TryCompleteExam` dispatches `EMR.Abilities.Exam.XRay` to the operator ASC with `FGameplayEventData` (Target = patient, OptionalObject = machine, EventMagnitude = 1.0).
- Server: `UEMRGameplayAbility_PerformXRay` consumes the event and calls `UEMRExamQueueSubsystem::CompleteExamForPatient`, which applies completion tags and transitions the patient (replicated to clients).
- Server: `AEMRPlayerCharacter::Server_RequestXRayExit` -> `AEMRXRayMachine::StopExam` unseats operator only; patient remains attached until success or patience reaches 0.

### Critical Constraints
- All gameplay-authoritative changes remain server-side (`HasAuthority()`).
- Do not add new UI or logging behaviors.
- Canceling the XRay exam must not detach the patient.
- Patient still leaves immediately when patience reaches 0 (no new blocking behavior).

### Edge Cases
- Operator ASC not ready: keep patient on table, set `bCompletionPending`, retry on tick when ready.
- Operator becomes null before completion: treat as pending; do not detach patient.
- Patient already leaving due to patience 0: allow existing leave behavior to proceed without blocking.

### Acceptance Criteria
- Client completion triggers `UEMRGameplayAbility_PerformXRay` on the server and the exam queue/treatment flow updates correctly.
- Client cancel unseats the operator while the patient stays on the table until success or patience reaches 0.
- Host behavior remains unchanged.

---

## Assumptions
- [ ] `AEMRPlayerCharacter::GetAbilitySystemComponent()` returns a valid server ASC while the operator is active.
- [ ] `UEMRGameplayAbility_PerformXRay` is granted to player ASCs and is triggered by `EMR.Abilities.Exam.XRay`.
- [ ] `TryCompleteExam` is only executed on the server (authority).

---

## Rejected Approaches

### Approach: Directly complete the exam inside the machine
**Tried**: Considered calling `UEMRExamQueueSubsystem::CompleteExamForPatient` directly from `AEMRXRayMachine`.
**Failed because**: It bypasses the existing GAS exam completion ability and would skip ability-driven effects.
**Lesson**: Keep the GAS event flow; fix the event dispatch target instead.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily routed `TryCompleteExam` to dispatch the gameplay event via the operator ASC (`HandleGameplayEvent`) instead of the player controller.
**Worked**: `AEMRPlayerCharacter::GetAbilitySystemComponent()` and `UAbilitySystemComponent::HandleGameplayEvent` are accessible in `EMRXRayMachine.cpp` with existing includes.
**Failed**: No runtime build/test executed in this pass.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added a helper to dispatch the event via the operator ASC and gated patient detachment on successful event dispatch.

### Round 2
**Tested**: Added a forward declaration for `FGameplayEventData`, added `TrySendExamGameplayEvent`, and updated `TryCompleteExam` to detach only after the event dispatch succeeds.
**Worked**: The helper compiles in place with existing includes; forward declaration avoids extra header dependencies.
**Failed**: No runtime build/test executed in this pass.
**Wrong Assumptions**: None identified.
**Spec Changes**: Clarified header forward declaration requirement.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation.

### v2
- Added forward declaration requirement and second prototype validation.

---

## Blocker
