go# Feature: Improving LabAnalyzer exam

## Status: APPROVED

## Requirements

### Problem
Right now the LabAnalyzer exam only completes when the player trashes the patient tube, which makes patient flow depend on cleanup instead of the centrifuge finishing the tests.

### What the Player Can Do
- When the centrifuge rotor finishes a run, any patient tube that now has no remaining tests immediately completes the LabAnalyzer exam, and the patient continues their normal flow without needing the tube to be trashed.
- Completion triggers only once per patient.
- The player can still trash a patient tube after completion, but trashing is no longer what completes the exam.
- Tubes that still have remaining tests cannot be trashed (same as today).
- If a tube is abandoned (patient left the hospital), it should be trashable.
- Tubes with no owning patient are ignored for completion.

### Acceptance Criteria
- On rotor run completion, each patient tube is checked; if all required tests are completed and the tube has an owning patient, the patient’s LabAnalyzer exam is marked complete and the patient proceeds in the normal flow.
- Exam completion fires only once per patient, even if the tube is processed again later.
- Trashing a completed patient tube no longer triggers exam completion.
- Tubes with remaining tests remain untrashable.
- Abandoned tubes are trashable regardless of test completion.
- Tubes with no owning patient do not trigger completion.
- Balance tubes are never treated as patient tubes for completion.
- The behavior works with multiple patient tubes in the centrifuge.

### Out of Scope
- Changes to test selection UI, rotor timing, or centrifuge animation.
- New UI/FX feedback beyond existing completion flow.
- Changes to how tubes are spawned or how required tests are assigned.
- Any communication for partial completion beyond existing decal updates.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` — handles centrifuge start/stop and `HandleSpinCompleted`.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` — LabAnalyzer machine interface and state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` — tracks required/completed tests; `AreAllTestsCompleted`, `CanBeTrashed`, owning patient.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` — tube state and accessors.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` — currently triggers exam completion when trashing a tube.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformLabAnalyzerTests.cpp` — completes LabAnalyzer exam tags via `CompleteExamForPatient`.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` — marks exams complete and advances patient flow.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` — listens to `OnExamCompleted` and releases patient.

### Existing Patterns
- Other machines (e.g., Ultrasound) trigger exam completion via gameplay events when the interaction completes, not on cleanup.
- Exam completion flows through `UEMRExamQueueSubsystem::CompleteExamForPatient`, and machines listen for completion.

### Terminology
- “Patient tube” = lab analyzer tube with an owning patient.
- “Balance tube” = non-patient tube for rotor balance.
- “RequiredTests / CompletedTests” = per-tube test tracking.
- “Abandoned tube” = tube whose patient left the hospital.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` — move exam completion trigger to centrifuge spin end and guard it.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` — add completion-notified flag and accessors.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` — initialize/mark completion flag.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` — stop completing exams on trash.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` — fix queue removal for hierarchical exam tags.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h
bool HasTriggeredExamCompletion() const;
void MarkExamCompletionTriggered();

// Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h (private)
bool bExamCompletionTriggered = false;
```

```cpp
// Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp
// In HandleSpinCompleted():
// - mark tests completed
// - if tube has an owning patient, not abandoned, and all tests done:
//   call UEMRExamQueueSubsystem::CompleteExamForPatient for each required test tag
//   then mark completion triggered on tube
```

### Implementation Steps
1. Add a non-replicated completion flag to `AEMRLabAnalyzerTube`, with getter and `MarkExamCompletionTriggered()`.
2. Reset the flag in `AEMRLabAnalyzerTube::InitializeTube`.
3. In `AEMRLabAnalyzerMachine::HandleSpinCompleted`, after `MarkTestsCompleted`, if tube is not balance, not abandoned, has owning patient, and `AreAllTestsCompleted()`:
   - call `CompleteExamForPatient(Patient, TestTag, true)` for each tag in `GetRequiredTests()`
   - call `MarkExamCompletionTriggered()`
4. In `UEMRGameplayAbility_UseLabAnalyzerTube`, remove the gameplay-event completion block for trash; leave trashing only.
5. In `UEMRExamQueueSubsystem::CompleteExamForPatient`, when resolving the queue entry:
   - use `GetExamQueueMapping(ExamType)` to get the mapping that matched by hierarchy
   - remove the patient from `ExamQueueMap` using `Mapping->ExamTag` (not `ExamType`)
   - remove the queue tag using `RemoveQueueTagFromPatient(Patient, Mapping->ExamTag)`
   - release the waiting seat using `Mapping->MachineTypeTag`
6. Ensure tubes with no owning patient do not trigger completion.

### WorldEvents
- `UEMRExamQueueSubsystem::CompleteExamForPatient` is invoked on rotor completion for each completed lab test tag.
- This continues to broadcast `OnExamCompleted` and drive patient flow (Release/Transition) as before.

### Critical Constraints
- Server authoritative only: completion logic must run on the server (same as current spin completion).
- Do not trigger completion from trashing.
- Skip completion for tubes that are abandoned or have no owning patient.
- Only trigger completion once per patient tube.

### Edge Cases
- Multiple patient tubes in one run: each tube evaluates independently.
- Tube already completed in a previous run: no duplicate completion events.
- Queue subsystem missing: no crash; completion is skipped.
- Required tests empty: should not crash; completion only if `AreAllTestsCompleted()` and patient valid.
- Operator not present: completion must still work (no dependency on player input).
- Hierarchical exam tags: queue removal must use the mapping’s exam tag key, not the sub-tag.

### Acceptance Criteria
- On rotor run completion, each patient tube is checked; if all required tests are completed and the tube has an owning patient, the patient’s LabAnalyzer exam is marked complete and the patient proceeds in the normal flow.
- Exam completion fires only once per patient, even if the tube is processed again later.
- Trashing a completed patient tube no longer triggers exam completion.
- Tubes with remaining tests remain untrashable.
- Abandoned tubes are trashable regardless of test completion.
- Tubes with no owning patient do not trigger completion.
- Balance tubes are never treated as patient tubes for completion.
- The behavior works with multiple patient tubes in the centrifuge.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] LabAnalyzer exam completion is currently triggered by trashing the tube via `UEMRGameplayAbility_UseLabAnalyzerTube`.
- [x] `UEMRExamQueueSubsystem::ApplyCompletedExamTag` is idempotent per exam tag.
- [ ] Each patient has a single active LabAnalyzer tube at a time (spawned via `SpawnedTubesByPatient`).
- [ ] Exam queue mapping treats LabAnalyzer test tags as LabAnalyzer exams via hierarchical match.
- [ ] `UEMRExamQueueSubsystem` is available in `HandleSpinCompleted` during play.
- [ ] Exam queue mappings use hierarchical matches such that test tags map to the LabAnalyzer queue tag.

---

## Rejected Approaches

### Approach: Keep completion on trash
**Tried**: Leave exam completion in `UseLabAnalyzerTube` and add extra completion on spin end.  
**Failed because**: Would double-complete or couple patient flow to cleanup, violating the requirement that completion happens when the rotor stops.  
**Lesson**: Completion must move to spin end and trash must only destroy tubes.

### Approach: Send gameplay events from machine using operator ASC
**Tried**: Use `HandleGameplayEvent` on the current operator to trigger lab test abilities.  
**Failed because**: Operator may be null when the rotor finishes; completion must not depend on player presence.  
**Lesson**: Call `UEMRExamQueueSubsystem::CompleteExamForPatient` directly on server.

---

## Prototype Validation

### Round 1
**Tested**: Moved completion trigger to `HandleSpinCompleted`, added tube completion flag, removed completion from trash ability.  
**Worked**: Code paths are valid and compile-time references resolve (tube state, queue subsystem, required tests).  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added explicit guard for tubes with no owning patient and “only once” completion flag.

### Round 2
**Tested**: Re-validated completion-on-spin logic with per-tube flag and trash-only destruction path.  
**Worked**: No additional API access needed beyond `UEMRExamQueueSubsystem::CompleteExamForPatient`.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: None.

### Round 3
**Tested**: Prototyped queue removal using `GetExamQueueMapping(ExamType)` and removing from `ExamQueueMap` via `Mapping->ExamTag`.  
**Worked**: The mapping provides a stable key to remove queue tags and queue entries for hierarchical exam tags.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added explicit queue-removal fix for hierarchical exam tags.

### Round 4
**Tested**: Re-checked queue handle storage and removal using mapping-backed exam keys.  
**Worked**: `RemoveQueueTagFromPatient` is keyed by the original exam tag used when applying the queue effect, so mapping-based removal is required.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation

### v2
- Added Prototype Validation Round 2

### v3
- Added queue-removal fix for hierarchical exam tags in `CompleteExamForPatient`

### v4
- Added Prototype Validation Round 4

---

## Blocker
