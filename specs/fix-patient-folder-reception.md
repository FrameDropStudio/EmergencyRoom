# Feature: fix-patient-folder-reception

## Status: APPROVED

## Requirements

### Problem
After the player validates exams for a patient at reception, that patient’s folder can remain in the reception list when downstream exam/treatment seats are full. This makes it look like triage wasn’t completed, even though the patient should stay physically seated at reception until a slot opens.

### What the Player Can Do
- The player selects a patient from the reception triage list and validates exams.
- Once validation is accepted, that patient is removed from the reception list.
- This removal happens even if no exam/treatment seat is currently available.
- The patient can still remain physically seated at reception while waiting for downstream availability.
- Other patients in the list remain unchanged.

### Acceptance Criteria
- Validating a patient removes that patient’s folder from the reception main list.
- Removal also works when all exam/treatment seats are occupied.
- The patient may remain on the reception seat after validation (no forced movement change).
- The list remains synchronized for all players.
- If validation is invalid/rejected, the patient folder is not removed.
- No unrelated patient folders are removed.

### Out of Scope
- Changing exam/treatment seat allocation logic.
- Changing patient movement/navigation behavior.
- Redesigning reception/triage UI visuals.
- Changing pathology/exam requirement rules.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - Builds and refreshes reception patient cards from waiting-room entries.
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h` - Declares triage list refresh/event handlers tied to waiting-room signals.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Legacy/parallel triage list widget with equivalent patient-card refresh flow.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageMainWidget.h` - Declarations for legacy/parallel triage list behavior.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Validate button dispatches `Server_CompleteReceptionTask` and closes details.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server reception completion routes patient into exam/treatment flow.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Owns reception waiting entries, including queued-without-seat cases, and emits list-driving events.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Public waiting-room API and delegates (`OnSeatAssigned`, `OnSeatReleased`, `OnPatientCalled`).
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Sets patient phase to `WaitingExam/UnderExam` while a patient can still remain in reception waiting entries when no downstream seat exists.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Sets patient phase to `WaitingTreatment` / treatment phases.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp` - Emits `OnPhaseChanged` when replicated patient phase tags change.

### Existing Patterns
- Reception list UI refresh is event-driven from waiting-room manager delegates.
- Reception validation is server-authoritative via `Server_CompleteReceptionTask`.
- Waiting managers support patients queued without a free seat (`Seat = null`) and assign later.
- Patient phase transitions are propagated through replicated ASC tags and can be observed via `UEMRPatientUIController::OnPhaseChanged`.

### Terminology
- "Reception main widget" = `UEMRCommonTriageMainWidget`
- "Patient folder/card entry" = one patient item shown in the reception triage list
- "Reception waiting manager" = `UEMRWaitingRoomManagerComponent`
- "Downstream seats" = exam/treatment waiting seats or treatment/exam assignment destinations

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h`
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp`
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageMainWidget.h`
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp`

### Data Structures
```cpp
// EMRCommonTriageMainWidget.h
UFUNCTION()
void HandlePatientPhaseChanged(FGameplayTag NewPhase);

// EMRTriageMainWidget.h
UFUNCTION()
void HandlePatientPhaseChanged(FGameplayTag NewPhase);
```

```cpp
// EMRCommonTriageMainWidget.cpp (file-local helper)
namespace
{
    bool ShouldDisplayPatientInReceptionList(const AEMRPatient* Patient);
}

// EMRTriageMainWidget.cpp (file-local helper)
namespace
{
    bool ShouldDisplayPatientInReceptionList(const AEMRPatient* Patient);
}
```

Helper behavior:
- Return `false` for patients with non-reception phases (`WaitingExam`, `UnderExam`, `WaitingTreatment`, `UnderTreatment`, `WaitingToPay`, `Paying`, `Paid`, `Leaving`).
- Return `true` for reception-phase/unknown patients (including missing ASC) to avoid hiding fresh arrivals unexpectedly.

### Implementation Steps
1. Add `HandlePatientPhaseChanged(FGameplayTag)` handlers to both triage list widgets.
2. In both `RefreshPatientCards()` implementations:
   - Filter waiting-room entries through `ShouldDisplayPatientInReceptionList`.
   - After `UIController->BindToPatient(Patient)`, bind `UIController->OnPhaseChanged` to `HandlePatientPhaseChanged`.
3. In both `ClearPatientCards()` implementations, unbind `OnPhaseChanged` before card cleanup.
4. In both `HandlePatientPhaseChanged()` implementations, call `RefreshPatientCards()`.
5. Do not modify waiting-room seat ownership/removal logic; this feature is UI visibility only.

### WorldEvents
- **Server**: `Server_CompleteReceptionTask` moves patient into exam/treatment systems.
- **Server state mutation**: Exam/treatment subsystems apply non-reception phase tags (`WaitingExam`, `WaitingTreatment`, etc.).
- **Replication**: Patient phase tags replicate through ASC.
- **Client/UI**: `UEMRPatientUIController::OnPhaseChanged` fires; triage list widget refreshes and removes the corresponding folder entry from display.

### Critical Constraints
- Do not mutate authoritative waiting-room state from UI.
- Patient can remain physically seated at reception while hidden from triage list.
- Visibility decision must be phase-driven (authoritative replicated state), not purely client-local optimistic removal.
- Keep behavior consistent in both triage list widget variants to avoid map/widget-specific regressions.

### Edge Cases
- Missing patient ASC: keep entry visible (fail-open) to avoid accidental disappearance.
- Validation rejected/invalid: no phase transition => entry remains visible.
- Downstream seats full: patient remains seated but phase still transitions to waiting exam/treatment => entry is hidden.
- Patient later returns to reception phase: entry is eligible to show again on refresh.

### Acceptance Criteria
- Validated patient folders disappear from reception list even when downstream seats are full.
- Patient physical seating behavior remains unchanged.
- Rejected validation keeps patient folder visible.
- Other list entries are unaffected.
- Behavior is consistent for both `UEMRCommonTriageMainWidget` and `UEMRTriageMainWidget`.

---

## Assumptions
- [x] `UEMRExamQueueSubsystem::AddPatientToExamQueue` applies `WaitingExam` immediately after reception validation.
- [x] `UEMRPatientUIController::OnPhaseChanged` can be bound from triage list widgets and receives replicated phase transitions.
- [ ] Both `UEMRCommonTriageMainWidget` and `UEMRTriageMainWidget` can be active in real game flows and should stay behaviorally aligned.
- [ ] No external system depends on showing non-reception-phase patients inside the reception list.

---

## Rejected Approaches

### Approach: Remove patient from waiting-room queue at validation time
**Tried**: Reusing the old removal behavior in reception completion.
**Failed because**: It reintroduces the seat overlap bug when no downstream seat exists.
**Lesson**: Queue ownership and list visibility must be decoupled.

### Approach: Client-only optimistic hide on Validate click
**Tried**: Hide entry immediately from UI without waiting for authoritative state.
**Failed because**: Rejected/failed validation would still hide the folder incorrectly.
**Lesson**: Visibility changes should follow replicated server state.

### Approach: Add new server RPC/delegate just for folder removal
**Tried**: Introduce a bespoke triage completion event channel.
**Failed because**: Existing replicated patient phase tags already encode the exact state transition needed.
**Lesson**: Prefer existing replicated semantics over new message pathways.

---

## Prototype Validation

### Round 1
**Tested**: Temporary phase-based filter + `OnPhaseChanged` binding in `EMRCommonTriageMainWidget` (header/cpp), including unbind in cleanup and refresh on phase change.
**Worked**: Code compiles at file-inspection level (Rider `get_file_problems` reported no errors) and cleanly supports hiding entries while keeping waiting-room ownership untouched.
**Failed**: Not runtime-tested in PIE/standalone.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Added mirrored implementation requirement for `EMRTriageMainWidget` to avoid divergence.

### Round 2
**Tested**: Mirrored temporary implementation in `EMRTriageMainWidget` (header/cpp) with the same filter/delegate lifecycle and refresh callback.
**Worked**: File-level validation passed in Rider with no compile/inspection errors; design remains localized to UI list logic.
**Failed**: Not runtime-tested in PIE/standalone.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Kept design unchanged; confirmed no extra subsystem/API changes are needed.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype validation round 1.
- Defined phase-driven folder visibility as the selected solution.

### v2
- Added prototype validation round 2 on `EMRTriageMainWidget` parity path.
- Confirmed two-widget rollout without extra architecture changes.

---

## Blocker
- None.
