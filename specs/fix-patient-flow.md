# Feature: fix-patient-flow

## Status: APPROVED

## Requirements

### Problem
After completing an exam, a patient can go to a waiting seat for one blocked exam even when another required exam is already available. This causes unnecessary waiting and breaks expected patient behavior.

### What the Player Can Do
- When a patient finishes an exam and still has required exams pending, the patient evaluates all remaining required exams.
- If one or more remaining non-lab exams are available, the patient goes directly to one of those exams instead of sitting in a waiting seat.
- If multiple remaining non-lab exams are available, the patient chooses the nearest available one.
- LabAnalyzer exams remain special: they are always handled last relative to other pending exams.
- If all eligible remaining exams are unavailable, the patient goes to a waiting seat.
- If a patient is already moving toward a chosen exam, they keep that destination and do not switch to another exam mid-path.

### Acceptance Criteria
- Scenario: required exams are `Ultrasound`, `CTScan`, `XRay`; after `Ultrasound`, `CTScan` is occupied and `XRay` is free. Result: patient goes to `XRay`, not to waiting seat.
- If `CTScan` and `XRay` are both free after `Ultrasound`, patient goes to whichever is closer.
- If only LabAnalyzer remains alongside unavailable other exams, patient follows the existing LabAnalyzer-last behavior.
- If all remaining eligible exams are occupied, patient goes to waiting seat.
- While patient is en route to a selected exam, destination does not change even if another exam becomes free.
- Existing behavior when no exams remain (transition to next phase) is preserved.

### Out of Scope
- Changing pathology-to-exam requirements.
- Adding new exam types or machines.
- UI redesign.
- Reworking treatment flow beyond exam routing decisions.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Core post-exam routing, next-exam selection, machine availability, waiting-seat assignment.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Public surface and helper declarations for exam flow logic.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machine assignment and patient navigation intent dispatch.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp` - Exam waiting seat queue/reservation behavior.
- `Source/LOD/Public/Environment/EMRExamWaitingManagerComponent.h` - Waiting entry structure and machine-type filtering.
- `Source/LOD/Private/Subsystems/EMRNavigationIntentSubsystem.cpp` - Navigation intent publication used for patient movement.
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - AI consumption of navigation intent to drive movement targets.
- `Source/LOD/Private/Tests/EMRPatientFlowAllActionsTests.cpp` - Existing end-to-end patient flow tests (baseline).

### Existing Patterns
- Exam and phase state are tag-driven through `UEMRExamQueueSubsystem`.
- Machine routing uses navigation intents/messages, not direct movement calls.
- Waiting seats are per-machine-type waiting managers.
- Current non-lab next-exam selection is deterministic by configured mapping order; LabAnalyzer is already treated specially in flow decisions.

### Terminology
- `ExamTag`: tag for an exam type.
- `MachineTypeTag`: tag for machine category.
- `QueueTag`: tag indicating queued exam state.
- `WaitingExam`: patient phase for pending exams.
- `Exam waiting seat`: seat reserved through exam waiting manager.

### Additional Discovered Files
- `Source/LOD/Private/Subsystems/EMRNavigationIntentSubsystem.cpp` - Current `FindClosestMachine` resolves nearest machine but does not filter occupancy, which matters for "nearest available" behavior.
- `Source/LOD/Public/Data/EMRExamQueueMapping.h` - Mapping row order in data table defines existing deterministic exam ordering used as fallback.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - Machine occupancy/assigned-patient API used to prevent mid-path reroutes.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
- `Source/LOD/Private/Tests/EMRPatientFlowAllActionsTests.cpp`

### Data Structures
```cpp
// Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp
namespace
{
    AEMRBaseMachine* FindClosestAvailableMachineForPatient(
        const UWorld* World,
        const AActor* OriginActor,
        const FGameplayTag& MachineTypeTag,
        const AEMRPatient* Patient);
}
```

### Implementation Steps
1. Add nearest-available exam resolution helper in `EMRExamQueueSubsystem.cpp` anonymous namespace.
- Gather patient queued exams with existing `GetQueuedExamTagsForPatient`.
- Exclude LabAnalyzer tags unless `bLabOnlyRemaining` is true.
- For each non-lab exam, resolve machine tag and nearest available machine where availability is `!IsOccupied()` or occupied by the same patient.
- Choose candidate with smallest distance to patient actor.
- If no available non-lab machine exists, fall back to current deterministic order (`ResolveDeterministicNextMachineQueuedExam`) so waiting-seat behavior remains intact.

2. Integrate new resolver in `DispatchNextQueuedExamIntent`.
- Replace direct use of deterministic-only selection with nearest-available candidate selection logic (keeping deterministic resolver as fallback).
- Preserve existing LabAnalyzer special handling: `bLabOnlyRemaining` short-circuit remains authoritative.
- Keep existing seat assignment behavior:
  - if selected machine unavailable -> `AssignExamWaitingSeat`
  - if machine assigned -> `ReleaseExamWaitingSeat` then broadcast navigation intent.

3. Prevent mid-path exam reroute in `GetNextPatientForMachine`.
- Before assigning dequeued patient to a machine, check if patient is already assigned to another machine type.
- If patient already has another machine assignment, skip assignment from this machine call and keep queue intact.
- Continue to allow assignment when:
  - patient has no machine assignment, or
  - patient assignment is already for this machine type.

4. Preserve LabAnalyzer-last semantics.
- Non-lab exam selection and availability checks run before any LabAnalyzer routing.
- Existing LabAnalyzer bed/seat logic remains unchanged (`TryAssignPatientToBedForExam`, `AssignExamWaitingSeat` for LabAnalyzer machine).

5. Add/extend automation coverage in `EMRPatientFlowAllActionsTests.cpp`.
- Add a targeted test case for multi-exam branching after exam completion:
  - patient with at least two pending non-lab exams.
  - one non-lab machine occupied, another non-lab machine free.
  - assert selected/assigned machine is the free one.
- Add targeted test for tie case where two non-lab machines are free at different distances:
  - assert nearest machine is selected.
- Add targeted test for no-reroute lock:
  - patient assigned to machine A.
  - machine B queries queue.
  - assert patient is not reassigned to B while still assigned to A.

### WorldEvents
- No new replicated actor classes or net RPC flows are introduced.
- Existing authoritative state mutations remain in server-owned subsystem flow:
  - `UEMRExamQueueSubsystem` publishes movement via `UEMRNavigationIntentSubsystem::BroadcastNavigationIntent(...)`.
  - `AEMRBaseMachine::AssignPatient(...)` sets machine occupancy/assigned patient.
  - `UEMRExamWaitingManagerComponent::RequestSeatForPatient(...)` assigns waiting seats and emits `EMRTags::Abilities::MoveToSeat` gameplay event.
- Publisher/subscriber map stays unchanged:
  - Publisher: `UEMRExamQueueSubsystem` and `AEMRBaseMachine`
  - Subscriber: `AEMRAIController` through gameplay message subsystem
  - Authority side: server-driven patient assignment and navigation intent.

### Critical Constraints
- LabAnalyzer exams must remain lower priority than pending non-lab exams.
- Nearest selection must consider only available machines, not just nearest machine by tag.
- If patient already has an assigned machine target, that assignment cannot be replaced by another exam machine until released.
- Do not remove patient from other exam queues prematurely; queue membership must still reflect remaining required exams.
- Keep all existing phase/tag transitions (`WaitingExam`, `UnderExam`, treatment transition) unchanged unless directly required by routing fix.

### Edge Cases
- Two queued exams map to same machine type tag: nearest resolution should still return a valid exam tag for that machine type without duplicate assignment churn.
- No machine actor exists for one queued exam tag: skip it for availability choice and continue evaluating other queued exams.
- Patient actor invalid during dispatch: return early with no assignment changes.
- Patient in leaving phase: existing leaving guards continue to prevent new exam routing.
- All non-lab exams blocked and lab also pending: patient should continue waiting behavior; lab flow remains unchanged.
- Machine becomes free while patient already assigned elsewhere: assignment lock prevents reroute.

### Acceptance Criteria
- When completed exam leaves multiple pending non-lab exams, patient selects an available one before any waiting-seat fallback.
- If two pending non-lab exams are both available, selected exam corresponds to nearest available machine.
- If all pending non-lab exams are unavailable, waiting-seat assignment still occurs.
- LabAnalyzer-only pending flow remains unchanged compared to current behavior.
- Patient already assigned to one exam machine is not reassigned to another exam machine mid-path.
- Existing transition to treatment/reception when no queue tags remain is unchanged.

## Assumptions
- [x] `AEMRBaseMachine::GetAssignedPatient()` and `IsOccupied()` together are sufficient to model "patient already committed to another machine" without new patient-state tags.
- [x] Distance from patient actor location to machine actor location is acceptable for "nearest exam" selection.
- [x] Existing deterministic resolver should be retained as fallback ordering when no available non-lab machine exists.
- [x] Machine-type comparisons in lock checks must allow hierarchical tag matching in both directions (`A.MatchesTag(B)` or `B.MatchesTag(A)`).
- [ ] Data table row order in exam queue mapping is stable enough to keep deterministic fallback behavior predictable.
- [ ] Automation test map setup includes enough machine actors to validate nearest-vs-occupied branching deterministically.

## Rejected Approaches

### Approach: Keep deterministic mapping order only (ignore runtime availability)
**Tried**: Follow existing `ResolveDeterministicNextMachineQueuedExam` output directly.  
**Failed because**: Reproduces the bug where patient waits for blocked exam even when another pending exam is free.  
**Lesson**: Runtime machine availability must participate in next exam selection.

### Approach: Use `UEMRNavigationIntentSubsystem::FindClosestMachine` as-is for nearest exam
**Tried**: Evaluate nearest machine by type using existing helper directly.  
**Failed because**: It does not filter occupied machines, so it can select a blocked target and still trigger waiting-seat path incorrectly.  
**Lesson**: "Nearest" must be computed across *available* machines only.

### Approach: Remove patient from all non-selected exam queues while moving
**Tried**: Considered clearing alternate queue membership to prevent reroute.  
**Failed because**: Breaks required-exam tracking and risks missing remaining exams if movement/assignment is interrupted.  
**Lesson**: Preserve queue membership; enforce movement lock at assignment stage instead.

### Approach: Introduce a new replicated "exam movement lock" gameplay tag/state on patient
**Tried**: Considered adding new replicated patient state to lock exam destination during travel.  
**Failed because**: Adds unnecessary replication/state complexity for a problem already representable by machine assignment (`CurrentPatient` on `AEMRBaseMachine`).  
**Lesson**: Reuse existing authoritative assignment data instead of creating new replicated state.

## Prototype Validation

### Round 1
**Tested**: Temporary compile prototype in `EMRExamQueueSubsystem.cpp` adding nearest-available non-lab exam selection in `DispatchNextQueuedExamIntent`, with availability filtered by machine occupancy and assigned patient.  
**Worked**: Targeted Rider MCP build succeeded after adding selection logic; existing includes/types and subsystem dependencies support this approach.  
**Failed**: Prototype did not yet enforce "no mid-path reassignment" in `GetNextPatientForMachine`, leaving a reroute risk.  
**Wrong Assumptions**: Initial assumption that dispatch-side selection alone prevents reroute was incorrect; machine pull path can still reassign unless explicitly guarded.  
**Spec Changes**: Added explicit assignment-lock step in `GetNextPatientForMachine` and corresponding assumptions/acceptance criteria.

### Round 2
**Tested**: Temporary compile prototype combining:
- nearest-available non-lab selection in `DispatchNextQueuedExamIntent`
- assignment lock in `GetNextPatientForMachine` that skips patients already assigned to a different machine type
- bidirectional hierarchical machine-tag comparison for lock checks  
**Worked**: Targeted Rider MCP build succeeded; implementation is feasible without changing public headers by keeping helper logic in `EMRExamQueueSubsystem.cpp` anonymous namespace.  
**Failed**: Runtime multiplayer/PIE verification was not executed during architect phase; behavior is compile-validated only.  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Refined Technical Specs to prefer cpp-local helpers (no public API surface expansion) and documented hierarchical lock-match requirement.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Refined specs after Round 2 combined prototype (nearest-available + no-reroute lock), updated assumptions/rejected approaches, and kept helper design cpp-local.

## User Feedback
- Runtime behavior issue after implementation:
  - patient does not always choose a clear destination after completing an exam
  - at initial exam assignment, if the first exam is occupied the patient appears to go to waiting seat
- Requested action: add detailed routing logs to diagnose decision path.
