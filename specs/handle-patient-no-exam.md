# Feature: handle-patient-no-exam

## Status: APPROVED

## Requirements

### Problem
After a patient is sent to exams that do not satisfy their required pathology exams, they return to reception but are not reinserted into the actionable reception workflow. The player cannot assign more exams, which blocks progression for that patient.

### What the Player Can Do
- The player can still assign any exam (including wrong exams) and can still choose "no exam."
- If required exams are still missing after completed exams, the patient returns to reception and is re-added to the same reception waiting queue flow used for normal patients.
- The player can select that returned patient again in reception UI and assign additional exams.
- If no waiting seat is free in the reception waiting area, the returned patient still goes to the reception machine and waits there (not blocked by seat availability).
- The player can repeat reassignment as many times as needed until required exams are satisfied.

### Acceptance Criteria
- A patient returned for missing required exams is reinserted into the reception waiting queue behavior.
- That patient appears again in the reception actionable list/folder flow and can be selected for exam reassignment.
- If no reception waiting seat is available, the patient still waits at the reception machine and remains reassignable.
- Wrong-exam assignment remains allowed (punishment loop preserved).
- No special visual indicator is required for returned patients.
- There is no reassignment-cycle limit for a patient.
- Once required exams are satisfied, the patient proceeds through normal treatment flow.

### Out of Scope
- Changing pathology-to-required-exam data/rules.
- Changing exam success/failure economics or punishment balancing.
- Adding a special returned-patient visual marker.
- Imposing any cap/limit on reassignment attempts.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Returns unsatisfied patients to reception and broadcasts `OnPatientSentBackToReception`.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Declares `OnPatientSentBackToReception`; no current subscribers.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - Reception list built from waiting-room queue entries.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Legacy reception list flow with same queue-driven card refresh.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Exam selection / validate logic for reception.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server reception completion entry point.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Waiting queue + seat assignment behavior (including queued-without-seat entries).
- `Source/LOD/Private/UI/Patient/EMRPatientFolderWidget.cpp` - Existing patient-folder widget behavior.
- `Source/LOD/Private/UI/Machines/TreatmentBed/EMRTreatmentScreenWidget.cpp` - Existing embedding pattern for patient folder widget.

### Existing Patterns
- Reception actionable list is queue-driven (`GetWaitingPatients()`), then filtered by patient phase tags.
- UI entries bind through `UEMRPatientUIController` and refresh on phase changes.
- Exam assignment is server-authoritative via `Server_CompleteReceptionTask`.
- Return-to-reception already emits a subsystem event; integration point exists but is unused.

### Terminology
- **No Exam**: `EMRTags::Abilities::Exam::None` / `bNoExamNeeded`.
- **Returned phase**: `EMRTags::Patient::Phase::WaitingInReception`.
- **Reception queue behavior**: Waiting-room manager entries with/without seats.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
  - Reinsert returned patients into reception waiting flow, with seat-vs-machine routing.
  - Remove stale reception waiting entries when patient is reassigned to exam/treatment.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h`
  - Add a list-change delegate for queue mutations that do not emit seat/call delegates.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
  - Broadcast list-change delegate on server queue-without-seat insertions and on client `OnRep_WaitingPatients`.
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h`
  - Add waiting-list-changed callback declaration.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp`
  - Bind/unbind to waiting-list-changed delegate and refresh list on callback.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageMainWidget.h`
  - Add waiting-list-changed callback declaration.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp`
  - Bind/unbind to waiting-list-changed delegate and refresh list on callback.

### Data Structures
```cpp
// EMRWaitingRoomManagerComponent.h
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEMRWaitingPatientsChangedSignature);

UPROPERTY(BlueprintAssignable, Category = "EMR|WaitingRoom")
FEMRWaitingPatientsChangedSignature OnWaitingPatientsChanged;
```

```cpp
// EMRCommonTriageMainWidget.h
UFUNCTION()
void HandleWaitingPatientsChanged();

// EMRTriageMainWidget.h
UFUNCTION()
void HandleWaitingPatientsChanged();
```

```cpp
// EMRExamQueueSubsystem.cpp (file-local helpers)
static UEMRWaitingRoomManagerComponent* FindReceptionWaitingManager(UWorld* World);
static bool RemovePatientFromReceptionQueue(UWorld* World, AEMRPatient* Patient);
static void SendPatientToReceptionMachine(UEMRExamQueueSubsystem* Subsystem, AEMRPatient* Patient);
```

```cpp
// EMRExamQueueSubsystem.cpp (return-to-reception branch)
UEMRWaitingSeatComponent* AssignedSeat = nullptr;
ReceptionManager->RemovePatientFromQueue(Patient);
ReceptionManager->RequestSeatForPatient(Patient, AssignedSeat);

if (AssignedSeat)
{
    FGameplayEventData EventData;
    EventData.EventTag = EMRTags::Abilities::MoveToSeat;
    EventData.Target = Patient;
    EventData.OptionalObject = AssignedSeat;
    ASC->HandleGameplayEvent(EventData.EventTag, &EventData);
}
else
{
    SendPatientToReceptionMachine(this, Patient);
}
```

### Implementation Steps
1. Add `OnWaitingPatientsChanged` delegate to `UEMRWaitingRoomManagerComponent`.
2. Broadcast `OnWaitingPatientsChanged`:
   - server side when `RequestSeatForPatient` inserts a patient with `Seat = nullptr`,
   - client side at the end of `OnRep_WaitingPatients` (after existing delta broadcasts).
3. In `UEMRExamQueueSubsystem::AddPatientToExamQueue` and `BypassExamQueueToTreatment`, remove the patient from reception waiting queue (if present) before continuing.
4. In `UEMRExamQueueSubsystem::ApplyReturnToReceptionTag`:
   - ensure the patient has a fresh reception waiting entry (`RemovePatientFromQueue` then `RequestSeatForPatient`),
   - if a seat is assigned, dispatch `EMRTags::Abilities::MoveToSeat` with that seat in `OptionalObject`,
   - if no seat is assigned, route patient to closest reception machine using navigation intent and occupy machine only when free or already assigned to this patient.
5. In both triage main widgets (`Common` + legacy):
   - bind `OnWaitingPatientsChanged` in `ResolveWaitingRoomManager`,
   - unbind in `NativeDestruct`,
   - refresh cards in `HandleWaitingPatientsChanged`.
6. Keep existing phase filtering (`WaitingExam`, `UnderExam`, etc.) unchanged so incorrect-assignment punishment loop is preserved.

### WorldEvents
- Server state mutation:
  - `CompleteExamForPatient` -> `SendPatientBackToReception` -> `ChangePatientPhaseTag(WaitingInReception)`.
  - `RequestSeatForPatient` mutates `WaitingPatients` (replicated array).
- Server-to-AI routing:
  - Seat path: `ASC->HandleGameplayEvent(EMR.Abilities.MoveToSeat)` -> waiting-seat GA -> navigation intent to seat approach.
  - No-seat path: `NavigationIntentSubsystem->BroadcastNavigationIntent(...MoveToReception...)`.
- Replication/UI:
  - `WaitingPatients` replication triggers `OnRep_WaitingPatients`.
  - `OnRep_WaitingPatients` emits `OnWaitingPatientsChanged`.
  - Triage widgets refresh reception card list from `GetWaitingPatients()`.

### Critical Constraints
- All queue/phase mutations remain server-authoritative.
- UI widgets do not mutate authoritative gameplay state directly; they only react to replicated waiting list + phase tags.
- Returned patients must stay reassignable with unlimited cycles; no cap logic added.
- Wrong exams remain assignable; no validation tightening introduced.
- Both triage widget variants must remain behaviorally aligned.

### Edge Cases
- Reception waiting manager missing: patient still gets phase/tag update; fallback routing to reception machine still attempted.
- Reception machine not found: patient remains queued in reception waiting list (if inserted), avoiding hard lock in assignment UI.
- Reception machine occupied by another patient during no-seat fallback: do not overwrite occupancy unless unoccupied or already assigned to same patient.
- Stale reception queue entry already exists when patient returns: remove then reinsert to normalize state and ensure list-change replication.
- Queue insertion with `Seat = nullptr` must still trigger UI refresh via `OnWaitingPatientsChanged`.

### Acceptance Criteria
- Returned patient is present again in reception list and can be reassigned exams.
- Seat available path routes returned patient to reception waiting seat behavior.
- No-seat path routes returned patient to reception machine and keeps them reassignable.
- Behavior works for both `UEMRCommonTriageMainWidget` and `UEMRTriageMainWidget`.
- Reassignment loop remains unlimited and preserves wrong-exam punishment.

---

## Assumptions
- [x] `UEMRWaitingRoomManagerComponent::WaitingPatients` replication already drives client-side `OnRep_WaitingPatients`.
- [x] `UEMRGameplayAbility_MoveToWaitingSeat` supports receiving the seat via `TriggerEventData->OptionalObject`.
- [x] `RequestSeatForPatient` safely handles existing entries (including `Seat = nullptr`) without duplicate queue insertion.
- [ ] There is a single effective reception waiting-area manager in runtime maps (or the first found manager is the intended one).
- [ ] Returning a patient to reception machine when no seat is free is acceptable even if another patient is currently being processed at reception.

---

## Rejected Approaches

### Approach: Refresh triage UI from `UEMRExamQueueSubsystem::OnPatientSentBackToReception`
**Tried**: Prototype-bound both triage widgets to `OnPatientSentBackToReception` and refreshed list on callback.  
**Failed because**: Delegate is emitted in server-side subsystem flow; it does not reliably drive client UI updates in host/client sessions.  
**Lesson**: List refresh must be driven by replicated waiting-list changes (or client-side replicated signals), not server-only subsystem delegates.

### Approach: No waiting-queue reinsertion, only move patient back to reception machine
**Tried**: Considered preserving current machine-navigation-only return behavior and avoiding waiting-list mutation.  
**Failed because**: Reception actionable list is built from waiting manager entries; without reinsertion, player cannot reassign exams reliably.  
**Lesson**: Reception UI actionability must stay coupled to waiting manager membership.

---

## Prototype Validation

### Round 1
**Tested**: Temporary code in `EMRExamQueueSubsystem.cpp`, `EMRCommonTriageMainWidget.*`, and `EMRTriageMainWidget.*` to requeue returns and refresh triage on `OnPatientSentBackToReception`.  
**Worked**: Requeue + seat/machine routing was compile-valid; triage callbacks compiled in both widget variants.  
**Failed**: Client-update path was not robust because refresh relied on server-side subsystem delegate emission.  
**Wrong Assumptions**: Assumed `OnPatientSentBackToReception` was sufficient as a client UI trigger in multiplayer.  
**Spec Changes**: Added waiting-manager replicated list-change signal requirement.

### Round 2
**Tested**: Temporary code adding `OnWaitingPatientsChanged` to waiting manager + triage bindings, and return-flow reinsertion/seat-vs-machine routing in `EMRExamQueueSubsystem.cpp`.  
**Worked**: All touched files were inspection-clean (`get_file_problems` returned no errors); design covers seat and no-seat paths while preserving current exam validation loop.  
**Failed**: Runtime PIE/standalone behavior not executed in this architect pass.  
**Wrong Assumptions**: None newly identified.  
**Spec Changes**: Finalized implementation around replicated waiting-list change notifications and deterministic reinsert normalization.

---

## Changelog

### v0
- Initial draft.

### v1
- Added first technical design and prototype round 1.
- Captured multiplayer UI-refresh gap as rejected approach.

### v2
- Added final technical specs with replicated waiting-list change signal.
- Added prototype round 2 validation and finalized assumptions/constraints.

---

## Blocker
- None.
