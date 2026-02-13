# Feature: fix-weird-bug

## Status: BLOCKED

## Requirements

### Problem
Patients who still need a CT scan after finishing an ultrasound can become idle instead of continuing their exam flow. This breaks expected automatic progression and forces staff to intervene when they should not need to.

### What the Player Can Do
- The player can complete an ultrasound exam and trust that the same patient automatically continues to the next required exam (CT scan) when applicable.
- Patients may remain in multiple exam queues, but progression after each completed exam is deterministic and reliable.
- If the next required machine is occupied, the patient instantly receives a waiting-seat destination instead of idling with no objective.

### Acceptance Criteria
- For pathologies requiring both ultrasound and CT, after ultrasound completion the patient gets a valid deterministic next navigation target and continues flow automatically.
- Patient behavior tree/blackboard always receives usable navigation target data in this scenario (no "no target" idle state).
- Multi-queue behavior is preserved; no hardcoded ultrasound->CT special case is introduced.
- If the relevant next machine is occupied, waiting-seat intent is dispatched immediately.
- Existing exam flows that already work (XRay, ECG, LabAnalyzer, single-exam paths) keep working.
- Multiplayer authority behavior remains correct (server-driven patient state, clients observing consistent movement).

### Out of Scope
- Redesigning exam gameplay mechanics or UI for selecting exams.
- Changing pathology content or required exam design itself.
- Adding new exam types or new machine interactions.

### Open Questions (if any)
- None (resolved by user guidance).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Sends selected exams as `TSet` to array, which can produce non-deterministic ordering.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Reception completion entrypoint that forwards selected exams to queue subsystem.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Adds patients to all exam queues at once and handles exam completion transitions.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machine assignment and navigation intent broadcast logic for queued exams.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Ultrasound completion/attach flow, including AI blackboard reset when patient is attached.
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - Applies navigation messages to blackboard target; if no target actor is present, target is not set.
- `Source/LOD/Private/Subsystems/EMRNavigationIntentSubsystem.cpp` - Navigation message publishing, mapping lookup, and target resolution behavior.
- Content data assets inspected in editor:
  - `DA_SubsystemConfig` points to `DT_ExamQueueMapping` and `DT_NavigationTargetData`.
  - `DT_ExamQueueMapping` has explicit rows for `CTScan`, `Ultrasound`, etc.
  - `DT_NavigationTargetData` includes `MoveToCTScan` and `MoveToUltrasound` mappings.

### Existing Patterns
- Patient movement intent is mainly driven by machine assignment broadcasts (`AEMRBaseMachine::AssignPatient`) rather than by exam-queue-tag transitions.
- Exam queueing currently supports parallel queue membership (patient can be in multiple exam queues simultaneously).
- Ultrasound/CT machines override base release behavior and manually release patients after exam-specific completion flow.
- AI blackboard targeting expects a concrete `TargetActor` in navigation messages to assign movement destination.

### Terminology
- "Exam queue tag": `EMR.Patient.ExamQueue.*` tag indicating waiting status for an exam.
- "Navigation intent message": gameplay message (`EMR.GMS.AI.Navigation.*`) used to drive patient movement target.
- "CurrentPatient / bOccupied": machine-side assignment state that controls whether a machine will assign/broadcast for a patient.
- "Reception selection": exam list submitted from triage UI to start patient exam flow.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h`
  - Add private helper declarations for deterministic machine-exam dispatch, stale assignment cleanup, and LabAnalyzer tag classification.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
  - Implement deterministic next queued **machine** exam resolution (excluding LabAnalyzer tags).
  - Implement stale machine reservation cleanup for a patient after exam completion.
  - Trigger next-intent dispatch immediately when patient still has remaining exam queues after `CompleteExamForPatient`.
  - Ensure waiting-seat dispatch happens immediately when selected next machine exam is currently occupied.
  - Preserve existing LabAnalyzer-only path without routing it through `AEMRBaseMachine` availability checks.

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h (private section)
TArray<FGameplayTag> GetQueuedExamTagsForPatient(AEMRPatient* Patient) const;
FGameplayTag ResolveDeterministicNextMachineQueuedExam(AEMRPatient* Patient) const;
void ClearStaleMachineAssignmentsForPatient(AEMRPatient* Patient, const FGameplayTag& PreserveMachineTag) const;
void DispatchNextQueuedExamIntent(AEMRPatient* Patient, const FGameplayTag& CompletedExamTag, bool bLabOnlyRemaining);
bool IsMachineTypeCurrentlyAvailable(const FGameplayTag& MachineTypeTag) const;
bool IsLabAnalyzerExamTag(const FGameplayTag& ExamTag) const;
```

```cpp
// Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp (inside CompleteExamForPatient)
if (HasAnyQueueTags(Patient) && !bPatientIsLeaving)
{
    ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::WaitingExam);
    DispatchNextQueuedExamIntent(Patient, ExamType, bLabOnlyRemaining);
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp
// Deterministic selection rule for next intent:
// - collect remaining queued exam tags for this patient
// - filter out LabAnalyzer exam tags
// - iterate `CachedExamQueueMappings` (data-table order) and pick first matching queued machine exam
// - fallback to lexicographic sort only among non-lab exam tags if no mapping row matches
```

### Implementation Steps
1. Add deterministic next-queue helper APIs in `UEMRExamQueueSubsystem`.
2. Implement queued-tag collection and deterministic ordering in subsystem C++:
   - Primary order source: `DT_ExamQueueMapping` row order (`CachedExamQueueMappings`).
   - Fallback: lexicographic tag order if no non-lab mapping match is found.
   - Explicitly exclude `EMR.Abilities.Exam.LabAnalyzer.*` tags from machine-next selection.
3. Implement stale machine reservation cleanup:
   - Iterate all `AEMRBaseMachine`.
   - If machine is assigned to patient but is not the selected next machine type, clear reservation via `ClearOccupiedPatient`.
4. Implement immediate next-intent dispatch from `CompleteExamForPatient` when queues remain:
   - Resolve next **non-lab machine** exam tag.
   - If only LabAnalyzer remains (`bLabOnlyRemaining`), skip machine-next dispatch and keep current LabAnalyzer flow (existing bed/waiting seat logic).
   - If selected next machine type has no currently free machine, assign waiting seat immediately.
   - Notify machines for the resolved next machine exam so available machine assignment broadcasts a valid navigation target.
5. Preserve existing multi-queue membership and existing LabAnalyzer special handling.
6. Add focused debug logs (`[ExamQueueDispatch]`) around resolved next exam, machine availability, and stale assignment cleanup for runtime validation.

### WorldEvents
- Publisher: `UEMRExamQueueSubsystem::CompleteExamForPatient` (server)
  - Mutates patient queue/completion tags (server authoritative).
  - Publishes `OnExamCompleted` / `ExamCompletedNativeDelegate` as before.
  - New behavior: after exam completion with remaining queues, explicitly dispatches one deterministic next **machine** intent when applicable.
- Publisher: `UEMRExamWaitingManagerComponent::NotifyQueuedPatient` (server)
  - Sends `EMRTags::Abilities::MoveToSeat` gameplay event when waiting seat is assigned.
- Publisher: `AEMRBaseMachine::AssignPatient` (server)
  - Broadcasts navigation intent message with concrete target actor through `UEMRNavigationIntentSubsystem`.
- Publisher: `AEMRLabAnalyzerMachine::HandlePatientQueuedForExam` (server)
  - Reacts to `OnPatientQueuedForExam` for LabAnalyzer tags and drives LabAnalyzer-specific setup path.
- Subscriber: `AEMRAIController::HandleNavigationIntentMessage` (server AI controller)
  - Writes blackboard target/location/rotation for patient movement.

### Critical Constraints
- Keep all authoritative patient flow mutations on server-only paths.
- Do not introduce hardcoded exam-pair logic (no ultrasound-specific CT shortcut).
- Preserve existing exam queue data-driven mapping (`DT_ExamQueueMapping`, `DT_NavigationTargetData`).
- Maintain multi-queue support; only intent dispatch becomes deterministic per transition.
- Do not bypass existing machine assignment/broadcast pattern in `AEMRBaseMachine`.
- Do not treat `LabAnalyzer` as an `AEMRBaseMachine` flow in availability/dispatch checks.

### Edge Cases
- Completed exam has no remaining queues: existing treatment/reception transitions remain unchanged.
- Remaining next exam has no valid machine mapping: keep existing warning path, do not crash.
- Next machine busy: assign waiting seat immediately and keep queue so machine pulls patient when available.
- Stale reservation exists on another machine from prior pre-assignment: clear stale reservation before next dispatch.
- Leaving patients: no new next-intent dispatch after completion.
- Triage UI exam selection currently uses `TSet`; deterministic post-completion dispatch must not depend on input order from that container.
- Mixed remaining queues containing LabAnalyzer + machine exams: machine-next dispatch must ignore LabAnalyzer tags.

### Acceptance Criteria
- After completing ultrasound for a patient who still requires CT, the subsystem emits a deterministic next dispatch and patient gets a valid movement target (machine or waiting seat).
- If CT machine is occupied at ultrasound completion time, patient immediately receives waiting-seat move event.
- No exam-specific hardcoded branch is introduced.
- Existing single-exam and non-ultrasound multi-exam flows remain behaviorally consistent.

## Assumptions
- [x] `AEMRBaseMachine` API (`GetAssignedPatient`, `ClearOccupiedPatient`, `IsOccupied`, `GetMachineTypeTag`) is sufficient to clear stale reservations without changing machine classes.
- [x] Immediate waiting-seat assignment can be triggered through existing `AssignExamWaitingSeat` -> `UEMRExamWaitingManagerComponent::NotifyQueuedPatient` path.
- [x] Deterministic next-exam resolution can use `CachedExamQueueMappings` order (data-driven) with compile-safe implementation.
- [ ] Designers accept `DT_ExamQueueMapping` row order as the authoritative tie-break when multiple remaining exams are valid candidates.
- [x] `LabAnalyzer` cannot be handled via generic `AEMRBaseMachine` availability checks (`AEMRLabAnalyzerMachine` does not derive from `AEMRBaseMachine`).
- [ ] No hidden blueprint logic depends on multi-machine pre-assignment state remaining untouched after each completion.

## Rejected Approaches

### Approach: Hardcode ultrasound->CT transition
**Tried**: Considered special-case trigger on ultrasound completion that directly targets CT machine.  
**Failed because**: Violates requirement for generic intent system and would regress future exam combinations.  
**Lesson**: Fix must operate at queue/intent orchestration level, not per-exam pair.

### Approach: Rely only on existing exam-queue tags to trigger movement
**Tried**: Evaluate whether queue-tag application alone should dispatch CT movement intent after ultrasound completion.  
**Failed because**: Navigation intent mappings are not queue-tag driven in current data (`DT_NavigationTargetData` only has move intent tags), so no guaranteed new target dispatch occurs after blackboard reset.  
**Lesson**: Explicit next-intent dispatch is required when queues remain.

### Approach: Lexicographic-only next-exam ordering
**Tried**: Use tag-string sort as the sole deterministic tie-break for remaining exam queues.  
**Failed because**: Deterministic but not designer-authored; can produce arbitrary gameplay order unrelated to exam mapping authoring.  
**Lesson**: Use mapping-table order as primary deterministic source and keep lexicographic only as fallback safety.

### Approach: Unified machine dispatch including LabAnalyzer tags
**Tried**: Treat all remaining queued exams uniformly when selecting next dispatch and checking machine availability.  
**Failed because**: `LabAnalyzer` flow is not driven by `AEMRBaseMachine` assignment; this can cause wrong waiting-seat routing in mixed queues.  
**Lesson**: Next-machine dispatch must explicitly exclude LabAnalyzer tags and keep LabAnalyzer on its existing specialized path.

## Prototype Validation

### Round 1
**Tested**: Temporary implementation in `EMRExamQueueSubsystem` adding deterministic next-exam dispatch helpers, stale machine reservation cleanup, and post-completion dispatch call.  
**Worked**: Code compiled successfully (targeted Rider build of `EMRExamQueueSubsystem.h/.cpp`), proving integration feasibility with existing machine APIs and subsystem dependencies.  
**Failed**: Not runtime-validated in PIE yet; only compile-level validation performed in this round.  
**Wrong Assumptions**: Initial assumption that pre-assignment state naturally resolves after completion was invalid; machine reservations can remain stale without explicit cleanup/redispatch.  
**Spec Changes**: Added explicit stale reservation cleanup and immediate next-intent dispatch as mandatory implementation steps.

### Round 2
**Tested**: Temporary variant of the same subsystem prototype where next-exam resolution uses `CachedExamQueueMappings` order (data-table driven) before fallback ordering.  
**Worked**: Compile validation succeeded again with no additional engine/module dependencies; confirms data-driven deterministic selection is feasible without touching machine classes.  
**Failed**: Still no runtime PIE validation in this pass (compile-only).  
**Wrong Assumptions**: Pure lexicographic ordering is unnecessarily arbitrary for gameplay when designer-authored mapping order is available.  
**Spec Changes**: Updated deterministic ordering strategy to mapping-order-first, lexicographic fallback.

### Round 3
**Tested**: Temporary prototype updated to dispatch only non-LabAnalyzer machine exams and to skip machine-next dispatch when `bLabOnlyRemaining` is true; included compile validation.  
**Worked**: Compile validation succeeded; architecture supports mixed queues by separating LabAnalyzer from generic machine-next selection.  
**Failed**: Runtime validation still pending in PIE.  
**Wrong Assumptions**: Previous assumption that all exams share the same machine availability model was invalid; LabAnalyzer is a specialized path.  
**Spec Changes**: Revised helper signatures and dispatch algorithm to be LabAnalyzer-aware and machine-only for next-intent selection.

## Changelog
- v0.1: Designer requirements/context captured.
- v0.2: Architect Round 1 technical design, prototype compile validation, assumptions, and rejected approaches added.
- v0.3: Architect Round 2 refined deterministic ordering (mapping-order-first), additional prototype validation, and updated assumptions.
- v0.4: Architect Round 3 addressed mixed-queue regression by separating LabAnalyzer from machine-next dispatch logic.

## User Feedback
- After implementation, issue is broader than ultrasound->CT:
  - Patient completed CTScan, then moved to exam waiting seat.
  - Patient still had `WaitingForLabAnalyzer`, `WaitingForUltrasound`, and `WaitingForXRay` tags.
  - User observed exam machines were free.

## Blocker
- What was being attempted:
  - Deterministic next-intent dispatch after exam completion for multi-queue patients.
- What went wrong:
  - New dispatch strategy can route to waiting seat despite available exam machines in mixed remaining queues.
- What's missing or incorrect in the spec:
  - Next-exam selection rules were incomplete for mixed queues containing `LabAnalyzer` plus machine-driven exams.
  - Machine availability assumptions were too generic and did not fully account for heterogeneous exam execution paths.
- Which assumption was wrong:
  - Assumption that one generic machine-availability check is valid for all exam tags, including LabAnalyzer.
- Resolution:
  - Updated spec now separates LabAnalyzer from machine-next dispatch selection and keeps LabAnalyzer on existing specialized flow.
