# Feature: fixing-labanalyzer-2

## Status: APPROVED

## Requirements
## Problem
When a LabAnalyzer run completes and the patient has no remaining required lab tests, the patient still keeps the WaitingForLabAnalyzer exam-queue tag and the UnderExam phase tag. This leaves them stuck in the exam flow instead of progressing to treatment.

### What the Player Can Do
- When the LabAnalyzer rotor run finishes for a patient and all required lab tests are completed, the patient flow continues normally (no lingering “waiting for LabAnalyzer” or “under exam” state).
- If LabAnalyzer was the last required exam, the patient proceeds into the treatment flow (WaitingTreatment / moving to a treatment bed) as expected.
- If other required exams remain, the patient has the `WaitingExam` phase tag (and any relevant exam-queue tags), not `UnderExam`.

### Acceptance Criteria
- After LabAnalyzer completion with all required lab tests done, the patient no longer has:
  - `EMR.Patient.ExamQueue.WaitingForLabAnalyzer`
  - `EMR.Patient.Phase.UnderExam`
- If LabAnalyzer was the last required exam, the patient transitions to treatment flow (WaitingTreatment and/or moving to a bed) without getting stuck in exam state.
- If other exams are still required, the patient ends in `EMR.Patient.Phase.WaitingExam` and remains in valid queue state(s) for those remaining exams.

### Out of Scope
- Adding new lab tests, machines, or UI changes.
- Changing overall exam/treatment rules unrelated to LabAnalyzer completion.
- Reworking the entire exam queue architecture.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - LabAnalyzer completion path calls `CompleteExamForPatient` for each completed lab test after spin completes.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Tracks required/completed lab tests and gates when completion is triggered.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Core exam completion logic: removes queue tags, changes phase tags, and transitions to treatment or back to reception.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machines listen to `OnExamCompleted` and may release patients based on `ShouldReleasePatientOnExamCompleted`.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - `TryAssignPatientToBedForExam` is used to send lab-only patients to a bed while still awaiting exam completion.
- `Source/LOD/Public/GAS/EMRTags.h` - Defines patient phase tags and exam-queue tags.

### Existing Patterns
- Exam completion is centralized in `UEMRExamQueueSubsystem::CompleteExamForPatient`, which removes queue tags and updates patient phase tags.
- LabAnalyzer completion triggers `CompleteExamForPatient` per test tag once all required tests are completed.
- “Lab-only remaining” flow uses `TryAssignPatientToBedForExam` during exam completion to pre-assign a bed before all exams are done.

### Terminology
- **ExamQueue tags**: e.g., `EMR.Patient.ExamQueue.WaitingForLabAnalyzer`
- **Patient Phase tags**: e.g., `EMR.Patient.Phase.UnderExam`, `WaitingExam`, `WaitingTreatment`
- **ExamCompleted tags**: e.g., `EMR.Patient.ExamCompleted.LabAnalyzer`
- **LabAnalyzer tests**: individual exam tags under `EMR.Abilities.Exam.LabAnalyzer.*`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - add helper declaration for resolving the queued exam tag used to apply/remove the queue effect.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - implement helper and update `CompleteExamForPatient` to resolve LabAnalyzer queue entries correctly.

### Data Structures
Add a private helper on `UEMRExamQueueSubsystem` to resolve the queue entry tag that should be removed when a LabAnalyzer test completes:

```cpp
private:
    FGameplayTag ResolveQueuedExamTagForPatient(
        AEMRPatient* Patient,
        const FGameplayTag& ExamType,
        const FGameplayTag& QueueTag,
        const FGameplayTag& PreferredExamTag,
        const FGameplayTag& MatchRootTag);
```

Helper behavior (implementation in .cpp):
- Return `PreferredExamTag` if the queue for it exists and contains `Patient`.
- Otherwise, scan `PatientQueueEffects` for an exam tag whose `GetQueueTagForExam(Tag)` equals `QueueTag` and whose tag matches `MatchRootTag` when provided (LabAnalyzer root).
- If still not found, scan `ExamQueueMap` for a queue containing `Patient` where `GetQueueTagForExam(QueueKey)` equals `QueueTag` and `QueueKey` matches `MatchRootTag` when provided.
- Return `FGameplayTag::EmptyTag` if no match is found.

### Implementation Steps
1. **Add helper declaration** in `UEMRExamQueueSubsystem` (private section) and implement it in the .cpp using `PatientQueueEffects`, `ExamQueueMap`, and `GetQueueTagForExam`.
2. **Update `CompleteExamForPatient`**:
   - Keep `ApplyCompletedExamTag(Patient, ExamType)` as-is.
   - Resolve the queue mapping for `ExamType`. If missing and `ExamType.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root)`, fall back to the mapping for `EMRTags::Abilities::Exam::LabAnalyzer::Root` (to get queue + machine tags).
   - Use `ResolveQueuedExamTagForPatient` to determine the actual queue key to remove (preferred mapping tag, matching LabAnalyzer root).
   - Use the resolved queue key to:
     - Remove patient from `ExamQueueMap` for that queue.
     - `RemoveQueueTagFromPatient(Patient, ResolvedQueueExamTag)`.
   - Continue existing flow: `ReleaseExamWaitingSeat`, phase tag update, transition to treatment or reception, `OnExamCompleted` broadcast.
3. Ensure the phase tag is updated to `WaitingExam` when other exams remain (existing behavior), and transitions to treatment when no exams remain (existing behavior) now execute for LabAnalyzer completion because the queue removal no longer early-returns.

### WorldEvents
- **Queue tag removal**: `RemoveQueueTagFromPatient` removes `EMR.Patient.ExamQueue.WaitingForLabAnalyzer` once the correct queue entry is resolved.
- **Phase change**: `ChangePatientPhaseTag` is expected to switch from `UnderExam` to `WaitingExam` when other exams remain.
- **Treatment transition**: `TransitionPatientToTreatment` is triggered when no queue tags remain and required exams are satisfied.
- **Completion signal**: `OnExamCompleted` still broadcasts after completion (no changes to the broadcast pattern).

### Critical Constraints
- Do not remove or change LabAnalyzer per-test completion tags; those are still applied via `ApplyCompletedExamTag`.
- Do not modify data tables or assets; fix must be code-only.
- Preserve existing exam queue behavior for non-LabAnalyzer exams.

### Edge Cases
- Patient flagged as `Leaving`: still remove LabAnalyzer queue tag and release waiting seat, but keep existing early exit to avoid treatment transition.
- Multiple LabAnalyzer tests required: completion of one test should not clear other exam queues; only the resolved queue entry is removed on each completion.
- If the queue mapping for a LabAnalyzer test is missing, fallback to the LabAnalyzer root mapping and resolve the queued exam tag by queue tag.

### Acceptance Criteria
- After a LabAnalyzer run completes with all required lab tests done, the patient no longer has `EMR.Patient.ExamQueue.WaitingForLabAnalyzer` or `EMR.Patient.Phase.UnderExam`.
- If other exams remain, the patient ends in `EMR.Patient.Phase.WaitingExam` with the remaining exam-queue tags intact.
- If LabAnalyzer was the last required exam, the patient transitions to treatment flow without getting stuck.

---

## Assumptions
- [ ] The exam queue mapping table includes a valid entry for `EMR.Abilities.Exam.LabAnalyzer` that maps to `EMR.Patient.ExamQueue.WaitingForLabAnalyzer` and `EMR.Machine.LabAnalyzer`.
- [ ] Patients are queued with either the LabAnalyzer root tag or a LabAnalyzer test tag under `EMR.Abilities.Exam.LabAnalyzer.*`.
- [ ] `PatientQueueEffects` contains a queue effect handle keyed by the same exam tag used in `AddPatientToExamQueue` for each patient.

---

## Rejected Approaches

### Approach: Only complete LabAnalyzer root exam
**Tried**: Considered changing LabAnalyzer completion to call `CompleteExamForPatient` only with the root LabAnalyzer tag.  
**Failed because**: Would skip per-test completion tags (`EMR.Patient.ExamCompleted.LabAnalyzer.*`) that may be used by UI/scoring and existing GAS triggers.  
**Lesson**: Preserve per-test completion tags and fix queue resolution instead of collapsing the exam to a single tag.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary queue-resolution lambda inside `CompleteExamForPatient` to resolve the correct queue key using `PatientQueueEffects`, `ExamQueueMap`, and LabAnalyzer root matching.  
**Worked**: The lambda compiled conceptually with existing members and did not require new dependencies or data tables.  
**Failed**: None observed in the prototype-only code path.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added a dedicated helper method and a LabAnalyzer fallback mapping step in `CompleteExamForPatient`.

### Round 2
**Tested**: Temporarily added a private helper declaration in `EMRExamQueueSubsystem.h` and a stub definition in `.cpp` to confirm access to `ExamQueueMap` and `PatientQueueEffects` from a member function.  
**Worked**: Signature fit the class layout; no access issues to required members.  
**Failed**: None observed in the prototype-only code path.  
**Wrong Assumptions**: None.  
**Spec Changes**: Kept the helper in the Technical Specs as a private non-const member to allow access to existing state.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation notes for LabAnalyzer queue resolution fix.

### v2
- Added a second prototype validation round for the helper method placement and access.

---

## Blocker
