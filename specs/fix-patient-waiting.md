# Feature: fix-patient-waiting

## Status: APPROVED

## Requirements

### Problem
When downstream care is full, a patient can be advanced from reception in a way that frees their reception seat too early. This causes another patient to use that same reception seat while the first patient is still effectively blocked, creating visible overlap/invalid seating behavior.

### What the Player Can Do
- The player can process a patient at reception, and that patient keeps their reception seat while blocked.
- A patient leaves their reception seat only when they are actually assigned to another valid destination seat in the care flow.
- Valid destination seats include:
  - exam machine/bed seats,
  - treatment machine/bed seats,
  - exam waiting-area seats,
  - treatment waiting-area seats.
- The player never sees two patients sharing one reception seat.

### Acceptance Criteria
- If no valid downstream destination seat is available, the patient remains in their reception seat.
- The reception seat is not freed for another patient until the current patient is assigned to another valid destination seat.
- Once assigned to another valid destination seat, the reception seat is freed normally.
- Existing normal flow still works when downstream capacity exists.
- No two patients can occupy the same reception seat at the same time.

### Out of Scope
- Changing queue priority/order logic.
- Balancing spawn rate or overall pacing.
- Reworking exam/treatment system design beyond this seat-release rule.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Reception completion currently removes patient from reception queue unconditionally.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Owns reception waiting entries, seat reservation/release, and patient call semantics.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Spawning depends on free reception seats and listens to seat release.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Calls only seated reception patients and moves them to the reception machine.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Exam flow may queue patients with or without waiting seats depending on capacity.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Treatment flow similarly assigns bed/waiting seat or queues.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp` - Exam waiting manager supports “queued with no seat” state.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp` - Treatment waiting manager supports “queued with no seat” state.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Triage list reflects reception waiting manager state/events.

### Existing Patterns
- Waiting managers keep a patient in queue with `Seat = null` when no seat is free, then assign later.
- Patient movement is triggered by server-side gameplay events/tags and navigation intents.
- Reception UI refreshes from waiting-manager events (`OnSeatAssigned`, `OnSeatReleased`, `OnPatientCalled`).

### Terminology
- Reception waiting area / reception seat
- Exam waiting area / treatment waiting area
- `CallWaitingPatient`
- Patient phases like `WaitingInReception`, `WaitingExam`, `WaitingTreatment`
- `MoveToSeat`

---

## User Feedback
- "It works but now when player gives an exam to a patient and he has no place to go, the patient folder on the ReceptionMachine stays, it should be removed like it is intended when player give exam to a patient."

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp`
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp`
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp`
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp`

### Data Structures
```cpp
// EMRExamQueueSubsystem.h (private)
bool ReleaseReceptionSeatIfPresent(AEMRPatient* Patient) const;

// EMRTreatmentSubsystem.h (private)
bool ReleaseReceptionSeatIfPresent(AEMRPatient* Patient) const;
```

```cpp
// EMRExamWaitingManagerComponent.cpp (file-local helper)
namespace
{
    bool ReleaseReceptionSeatIfPresent(UWorld* World, AActor* Patient);
}

// EMRTreatmentWaitingManagerComponent.cpp (file-local helper)
namespace
{
    bool ReleaseReceptionSeatIfPresent(UWorld* World, AActor* Patient);
}
```

Helper behavior contract (all four helpers):
- Iterate all `AEMRWaitingRoomArea` actors.
- For each manager, check `GetSeatForPatient(Patient)`.
- If patient owns a reception seat, call `RemovePatientFromQueue(Patient)` and return true.
- If patient is not found in reception queue, return false (no warning spam).

### Implementation Steps
1. **Stop unconditional reception-seat release at reception completion**
   - In `AEMRPlayerController::Server_CompleteReceptionTask_Implementation`, remove the unconditional call to `WaitingRoomManager->RemovePatientFromQueue(Patient)`.
   - Keep existing exam/treatment routing and `ReceptionMachine->ClearOccupiedPatient(Patient)` behavior.

2. **Release reception seat on exam waiting-seat assignment**
   - In `UEMRExamWaitingManagerComponent::AssignSpecificSeatToPatient` and `AssignSeatToQueuedEntry`, after destination seat reservation succeeds, call file-local `ReleaseReceptionSeatIfPresent(GetWorld(), Patient)`.
   - This covers both immediate seat assignment and deferred seat assignment when a seat frees later.

3. **Release reception seat on treatment waiting-seat assignment**
   - Mirror step 2 in `UEMRTreatmentWaitingManagerComponent::AssignSpecificSeatToPatient` and `AssignSeatToQueuedEntry`.

4. **Release reception seat on direct exam-machine assignment (no waiting seat)**
   - In `UEMRExamQueueSubsystem::GetNextPatientForMachine` (and `GetNextPatientFromExamQueue` for safety), when a patient is selected for machine service, call `ReleaseReceptionSeatIfPresent(Patient)` before returning the patient.

5. **Release reception seat on direct treatment-bed assignment**
   - In `UEMRTreatmentSubsystem::TryAssignPatientToBedForExam` and `AssignPatientToBed`, once bed assignment is confirmed, call `ReleaseReceptionSeatIfPresent(Patient)`.

6. **Keep behavior server-authoritative and idempotent**
   - No client-side seat ownership changes.
   - All release helpers must be no-op safe if patient is already removed from reception queue.

7. **Close reception patient folder immediately after validation**
   - In `UEMRTriagePatientDetailWidget::HandleValidateClicked`, after `Server_CompleteReceptionTask(...)` succeeds locally (RPC dispatch), close the detail panel by broadcasting `OnCloseRequested`.
   - This decouples folder close behavior from `OnPatientCalled`, so UI closes even when patient intentionally remains seated in reception because no downstream seat is available.

### WorldEvents
- `UEMRWaitingRoomManagerComponent::RemovePatientFromQueue` remains the single path that mutates reception waiting-seat occupancy.
- Existing delegates continue to propagate UI/state changes:
  - `OnSeatReleased` (reception seat now truly free)
  - `OnPatientCalled` (used by triage UI refresh/close behavior)
- No new gameplay tags/events are introduced; only timing of existing reception seat release changes.

### Critical Constraints
- Reception seat must only be released after downstream assignment is concrete:
  - exam waiting seat,
  - treatment waiting seat,
  - exam machine slot selection,
  - treatment bed assignment.
- Do not release reception seat on “queue intent only” (patient queued with no downstream seat).
- Preserve server-authoritative flow (`GameInstanceSubsystem` + manager components on server).
- Preserve spawn backpressure behavior in `UEMRNightShiftSpawnSubsystem` (free reception seats drive spawn).

### Edge Cases
- Patient already removed from reception queue when release helper runs → no-op.
- Multiple waiting-room managers in world → helper scans all and releases only where patient is actually seated.
- Destination seat assigned later (deferred from queued state) → manager assignment path still releases reception seat.
- Lab analyzer/direct machine pathways without waiting seat still release reception seat when machine/bed assignment becomes concrete.
- If reception manager is missing, downstream assignment still succeeds; release helper returns false and logs at verbose/warning only where needed.
- Reception detail panel closes on Validate even when reception seat remains occupied (no downstream seat yet).

### Acceptance Criteria
- Completing reception task while all downstream seats are full does not free the patient’s reception seat.
- A new patient cannot be assigned to that same reception seat until downstream assignment occurs for the current patient.
- As soon as current patient gets downstream seat/bed/machine assignment, reception seat is released and can be reused.
- Triage list refresh still works (no stuck stale entries).
- Spawn system respects remaining occupied reception seats (no overlap regressions).

---

## Assumptions
- [x] `GetSeatForPatient` reliably indicates whether a patient still owns a reception waiting seat (validated in prototype).
- [x] Releasing reception seat from downstream assignment points is compile-safe in manager/subsystem contexts (validated in prototype).
- [ ] All machine dequeue paths that represent concrete exam-machine assignment are routed through `GetNextPatientForMachine` or `GetNextPatientFromExamQueue`.
- [ ] No external Blueprint-only flow forcibly removes reception entries outside these code paths.
- [x] Closing the panel through `OnCloseRequested` from `HandleValidateClicked` is compile-safe and consistent with existing close flow.

---

## Rejected Approaches

### Approach: Keep release in PlayerController with immediate downstream check only
**Tried**: Prototype check in `Server_CompleteReceptionTask` using current subsystem state.
**Failed because**: It cannot handle deferred assignments (patient queued with no seat now, seat assigned later).
**Lesson**: Release ownership must happen at assignment points, not only at reception completion time.

### Approach: Release reception seat on phase-tag change (`WaitingExam` / `WaitingTreatment`)
**Tried**: Design analysis only.
**Failed because**: Phase can change before concrete destination seat exists.
**Lesson**: Gameplay phase is not a reliable proxy for physical seat handover.

### Approach: Free reception seat immediately and reserve it with an extra lock structure
**Tried**: Design analysis only.
**Failed because**: Adds duplicate state and race risk versus existing `WaitingPatients` ownership model.
**Lesson**: Reuse the existing reception manager as the single source of truth.

---

## Prototype Validation

### Round 1
**Tested**: Prototype in `EMRPlayerController.cpp` that conditionally releases reception seat only when immediate downstream seat/bed exists.
**Worked**: C++ integration was feasible without broad API changes; Rider inspections showed no compile errors in touched file.
**Failed**: Did not solve deferred-seat scenario (downstream seat assigned later).
**Wrong Assumptions**: “Immediate availability check at reception completion is sufficient.”
**Spec Changes**: Moved release timing from reception completion to downstream assignment points.

### Round 2
**Tested**: Prototype in `EMRExamWaitingManagerComponent.cpp` that releases reception seat inside waiting-seat assignment functions.
**Worked**: Assignment-coupled release compiles cleanly and naturally handles deferred assignment.
**Failed**: Only covered exam waiting manager by itself; needed mirrored treatment manager + machine/bed assignment paths.
**Wrong Assumptions**: “Waiting-seat assignment alone covers all downstream destination types.”
**Spec Changes**: Added release hooks for treatment waiting manager, direct exam-machine assignment, and direct treatment-bed assignment.

### Round 3
**Tested**: Prototype in `EMRTriagePatientDetailWidget.cpp` adding `OnCloseRequested.Broadcast()` right after `Server_CompleteReceptionTask(...)`.
**Worked**: Compiles cleanly; directly addresses panel persistence when patient remains in reception seat.
**Failed**: N/A.
**Wrong Assumptions**: “Panel closure can remain coupled to reception queue removal.”
**Spec Changes**: Added explicit UI close step in Implementation Steps.

### Round 4
**Tested**: Prototype variant calling `HandleCloseClicked()` after `Server_CompleteReceptionTask(...)` to validate reuse of existing close path.
**Worked**: Compiles cleanly; functionally equivalent close semantics.
**Failed**: N/A.
**Wrong Assumptions**: None beyond Round 3.
**Spec Changes**: Confirmed preferred implementation remains explicit `OnCloseRequested` broadcast for clarity at validation point.

---

## Changelog

### v0
- Initial draft from design phase.

### v1
- Added first technical plan focused on reception-completion-time gating.
- Added Prototype Validation Round 1.

### v2
- Refined to assignment-time seat handover (waiting seats + machine/bed assignment paths).
- Added explicit helper contracts, edge cases, assumptions, and rejected approaches.
- Added Prototype Validation Round 2.

### v3
- Captured user-reported blocker: reception patient folder remains open after validate when patient cannot move downstream yet.
- Added technical step to close triage detail panel immediately after validation RPC dispatch.
- Added Prototype Validation Rounds 3 and 4 for UI close behavior.

---

## Blocker
- None.
