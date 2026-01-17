# Feature: Fix XRay Exam

## Status: APPROVED

## Requirements

### Problem
Players who remain seated at the XRay machine between patients can’t complete the next XRay exam because target sockets stop being detectable.

### What the Player Can Do
- The player can interact with the XRay machine and stay seated even when no patient is assigned.
- If the player stays seated, the machine auto-readies for the next patient; when the patient arrives, the XRay exam becomes usable without re-interacting.
- The XRay head position stays where the player left it when the patient changes.

### Acceptance Criteria
- A player can enter and remain on the XRay machine with no patient assigned.
- If a patient arrives while the player remains seated, the exam auto-readies and sockets are detectable for the new patient without re-interaction.
- Target sockets and exam progress are based on the new patient (no stale data).
- XRay head position does not reset when the patient changes.
- Leaving/canceling XRay interaction behaves as it does today.

### Out of Scope
- New UI, prompts, or feedback when no patient is assigned.
- New exam types or redesigning the XRay flow.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - XRay machine state, socket targets, patient attach/detach, operator persistence.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay machine state fields (required sockets, found sockets, cached mesh).
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Patient assignment/release from exam queue.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - Interaction ability that starts/stops XRay exam.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Completes exam via exam queue.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Queueing and completion flow for XRay patients.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Client begin/end XRay exam and input mapping.

### Existing Patterns
- Machines subscribe to exam-queue events and assign/release patients via the base machine.
- XRay exam is driven by a GameplayEvent-triggered ability; machine toggles operator state.
- XRay target sockets are built from pathology data and validated during tick on the server.

### Terminology
- CurrentOperator, CurrentPatient
- ExamQueue / WaitingForXRay
- Target sockets / pathology-derived targets

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - allow standby interaction without a patient, keep operator across patient changes, refresh sockets for new patient, preserve head offsets when operator stays seated.

### Data Structures
```cpp
// EMRXRayMachine.cpp
void AEMRXRayMachine::Tick(float DeltaSeconds)
{
    ...
    if (CachedAssignedPatient.Get() != CurrentPatient)
    {
        const bool bKeepOperator = (CurrentOperator != nullptr) || bKeepOperatorAfterCompletion;
        ResetExamState(bKeepOperator);
        bKeepOperatorAfterCompletion = false;
        CachedAssignedPatient = CurrentPatient;
        RefreshMonitorCaptureTargets();

        if (bKeepOperator && CurrentPatient)
        {
            RefreshRequiredSockets();
        }
    }
    ...
}

void AEMRXRayMachine::TryStartExam(AEMRPlayerCharacter* Player)
{
    ...
    if (!CurrentPatient)
    {
        CurrentOperator = Player;
        CachedOperatorController = Cast<AEMRPlayerController>(Player->GetController());
        SeatOperator(Player);
        Player->Client_BeginXRayExam(this, ExamInputMappingContext);
        RefreshMonitorCaptureTargets();
        return;
    }
    ...
}

void AEMRXRayMachine::ResetExamState(bool bKeepOperator)
{
    ...
    if (!bKeepOperator)
    {
        XAxisOffset = 0.0f;
        YAxisOffset = 0.0f;
    }
    ApplyAxisOffsets();
    ...
}
```

### Implementation Steps
1. Update `AEMRXRayMachine::Tick` patient-change handling to keep the operator if they are seated and refresh required sockets for the newly assigned patient.
2. Update `AEMRXRayMachine::TryStartExam` to allow entering standby when no patient is assigned (seat operator, start exam input, but skip socket checks).
3. Update `AEMRXRayMachine::ResetExamState` to preserve X/Y head offsets when keeping the operator, while still clearing per-exam socket state.
4. Verify logs remain informative (no new warnings for the standby case).

### WorldEvents
- No new WorldEvents. Existing XRay gameplay event dispatch in `TryCompleteExam` remains unchanged (`EMRTags::Abilities::Exam::XRay`).

### Critical Constraints
- Keep all authoritative state changes on the server (only in server tick / server RPC flow).
- Do not require a re-interaction when a new patient is assigned and the operator remains seated.
- Preserve XRay head offsets when the operator is kept between patients.
- Do not add UI feedback or new gameplay tags.

### Edge Cases
- Operator enters standby with no patient: sockets remain empty and no validation runs.
- Patient assigned while operator is seated: sockets refresh exactly once on patient change and are based on the new patient mesh.
- Patient mesh missing or lacks required sockets: log warnings and stay idle (no crash).
- Operator cancels while no patient assigned: unseat and return to normal input mapping (current behavior preserved).

### Acceptance Criteria
- A player can enter and remain on the XRay machine with no patient assigned.
- If a patient arrives while the player remains seated, the exam auto-readies and sockets are detectable for the new patient without re-interaction.
- Target sockets and exam progress are based on the new patient (no stale data).
- XRay head position does not reset when the patient changes.
- Leaving/canceling XRay interaction behaves as it does today.

---

## Assumptions
- [x] `AEMRXRayMachine::Tick` is the single authoritative place where patient changes are detected and state reset is performed.
- [x] `TryStartExam` is the only server entry point for seating the operator on the XRay machine.
- [ ] Calling `RefreshRequiredSockets()` immediately after a new patient assignment is safe for all patient variants (mesh/components ready by that time).
- [ ] Allowing standby interaction with no patient does not conflict with any UI or interaction gating rules.

---

## Rejected Approaches

### Approach: Force re-interaction on patient change
**Tried**: Considered keeping current logic and requiring the player to re-interact when the next patient arrives.
**Failed because**: Conflicts with requirement that the machine auto-readies when the player stays seated.
**Lesson**: Operator state must persist across patient swaps.

### Approach: Re-trigger `Client_BeginXRayExam` on patient assignment
**Tried**: Considered re-sending the begin-exam input mapping when a new patient arrives.
**Failed because**: The input mapping is already active for a seated operator; re-triggering would be redundant and could cause flicker or duplicate state changes.
**Lesson**: Preserve the existing interaction session and only refresh per-patient socket data.

---

## Prototype Validation

### Round 1
**Tested**: Patched `Tick`, `TryStartExam`, and `ResetExamState` to (1) keep operator if seated, (2) allow standby with no patient, (3) refresh sockets on patient change, and (4) preserve head offsets when keeping operator.
**Worked**: Code changes compile logically without new dependencies; control flow aligns with existing server-authoritative patterns.
**Failed**: No failures observed in static validation.
**Wrong Assumptions**: None identified in the prototype.
**Spec Changes**: Added explicit logic for auto-ready on patient change and conditional head-offset reset.

### Round 2
**Tested**: Re-applied the standby/auto-ready patch and verified `SeatOperator` has no dependency on `CurrentPatient`, so seating without a patient is safe.
**Worked**: Operator seating and input mapping remain independent of patient state in the current implementation.
**Failed**: No failures observed in static validation.
**Wrong Assumptions**: None identified in the prototype.
**Spec Changes**: None (confirmed existing Technical Specs).

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (Round 1).

### v2
- Added Prototype Validation (Round 2).

---

## Blocker
