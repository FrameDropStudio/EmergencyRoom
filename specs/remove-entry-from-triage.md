# Feature: remove entry from triage

## Status: APPROVED

## Requirements

### Problem
After the player validates exams in the triage detail view, the patient still appears in the triage list, which makes it unclear whether the triage action completed.

### What the Player Can Do
- The player selects a patient in the triage list to view details.
- When the player validates the exams for that patient, the patient’s entry disappears from the triage list only after the server confirms the validation.
- The triage detail panel closes only after server confirmation.
- The list stays accurate and synchronized for all players who can see it (replicated).

### Acceptance Criteria
- Validating exams for a patient removes that patient from the triage list after server confirmation.
- The removal is replicated to all relevant clients.
- The triage detail panel closes only after server confirmation.
- If server validation fails, the triage list and panel remain unchanged.
- The removal happens only after a valid validation action (patient exists and at least one exam is selected).
- The triage list updates to reflect the change promptly.
- No other triage list entries are affected.

### Out of Scope
- Changing which exams are required or how exams are validated.
- Changing patient movement or the rest of the exam/treatment pipeline.
- UI redesign or visual changes to the triage widgets.

### Open Questions
- None.

---

## User Feedback
- The patient entry is removed after validation, but the triage detail panel remains visible.
- The panel should close using the same logic as the close button when server confirmation happens.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Validate click sends `Server_CompleteReceptionTask` and closes the panel.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Exposes active patient and close delegate.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Builds patient list from waiting room manager and refreshes on waiting room events.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageMainWidget.h` - Declares refresh/event handlers.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Owns waiting patients list and broadcasts `OnPatientCalled` when entries are removed.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Public API for removing patients from queue.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `Server_CompleteReceptionTask` adds patient to exam queue and clears reception occupancy.

### Existing Patterns
- Triage list refreshes on `OnSeatAssigned`, `OnSeatReleased`, and `OnPatientCalled`.
- Detail panel closes via `OnCloseRequested` multicast.
- Waiting room manager removal triggers `OnPatientCalled` for listeners.

### Terminology
- “Waiting room manager” = `UEMRWaitingRoomManagerComponent`
- “Triage list” = `EMRTriageMainWidget` patient cards
- “Triage detail” = `EMRTriagePatientDetailWidget`

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Remove patient from waiting room queue after successful reception task completion (server-authoritative).
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Ensure `OnPatientCalled` is broadcast when removing a patient who had a reserved seat (listen-server UI needs this signal).
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Do not close panel immediately on validate; wait for server-confirmed removal event.

### Data Structures
```cpp
// EMRPlayerController.cpp (private helper in anonymous namespace)
static UEMRWaitingRoomManagerComponent* FindWaitingRoomManager(const UWorld* World);

// EMRPlayerController.cpp (existing server RPC, updated)
void AEMRPlayerController::Server_CompleteReceptionTask_Implementation(
    AEMRPatient* Patient,
    const TArray<FGameplayTag>& Exams,
    bool bNoExamNeeded);
```

### Implementation Steps
1. Add `FindWaitingRoomManager` helper in `EMRPlayerController.cpp` using `TActorIterator<AEMRWaitingRoomArea>` to locate the first `UEMRWaitingRoomManagerComponent` in the current world. Include `Environment/EMRWaitingRoomArea.h`, `Environment/EMRWaitingRoomManagerComponent.h`, and `EngineUtils.h`.
2. In `Server_CompleteReceptionTask_Implementation`, after successful validation and queue insertion/bypass, call `WaitingRoomManager->RemovePatientFromQueue(Patient)`. Log a warning if the manager is missing or the patient is not in the queue. This is the server confirmation point that drives replication.
3. In `UEMRWaitingRoomManagerComponent::RemovePatientFromQueue`, broadcast `OnPatientCalled` after `ReleaseSeat` when the patient had a seat, so listen-server UI receives the same close signal as clients.
4. In `EMRTriagePatientDetailWidget::HandleValidateClicked`, remove the immediate `OnCloseRequested.Broadcast()` call so the panel only closes in response to `UEMRWaitingRoomManagerComponent::OnPatientCalled` (already handled by `EMRTriageMainWidget`).

### WorldEvents
- **Server**: `Server_CompleteReceptionTask_Implementation` removes the patient from the waiting room queue via `UEMRWaitingRoomManagerComponent::RemovePatientFromQueue`.
- **Server (listen host)**: `RemovePatientFromQueue` broadcasts `OnPatientCalled` even when a seat is released so server-hosted UI can close the panel.
- **Replication**: `WaitingPatients` replicates; `OnRep_WaitingPatients` broadcasts `OnPatientCalled` for removed entries on clients.
- **Client UI**: `EMRTriageMainWidget::OnPatientCalled` refreshes patient cards and closes the detail panel if it matches the active patient.

### Critical Constraints
- Removal must be server-authoritative; no client-only list manipulation.
- The triage detail panel must close only after server confirmation (waiting room removal event).
- If validation fails on the server, no UI changes occur.

### Edge Cases
- Waiting room manager not found: log and leave UI unchanged.
- Patient not present in waiting room queue: log and leave UI unchanged.
- Validation request missing patient or exams: existing server checks abort without side effects.
- Listen-server UI relies on server `OnPatientCalled` (since `OnRep` does not fire on the server).

### Acceptance Criteria
- Validating exams removes the patient entry only after server confirmation.
- Removal and list refresh replicate to all clients.
- Triage detail panel closes only after server confirmation.
- Failed validation leaves list and panel unchanged.
- Other entries remain unaffected.

---

## Assumptions
- [ ] `UEMRWaitingRoomManagerComponent::OnPatientCalled` will always fire on clients when a patient is removed from the waiting room queue (via replication or server broadcast).
- [ ] `EMRTriageMainWidget::OnPatientCalled` is always bound while the triage UI is active, so the panel will close on confirmation.
- [ ] `Server_CompleteReceptionTask_Implementation` is the only server entry point for validating triage exams from `EMRTriagePatientDetailWidget`.
- [ ] `RemovePatientFromQueue` runs on the server for triage validation and is safe to broadcast `OnPatientCalled` after `ReleaseSeat` without side effects.

---

## Rejected Approaches

### Approach: Close panel immediately on validate click
**Tried**: Keep current behavior in `EMRTriagePatientDetailWidget`.
**Failed because**: Requirement says panel closes only after server confirmation.
**Lesson**: UI feedback must be driven by authoritative server state.

### Approach: Client-only removal of triage list entry
**Tried**: Remove UI entry on validate click without server roundtrip.
**Failed because**: Requirement demands replicated, server-confirmed removal.
**Lesson**: Waiting room queue is authoritative and must drive UI.

### Approach: Add a new client RPC to close panel and update list
**Tried**: Explicit client confirmation RPC from `Server_CompleteReceptionTask`.
**Failed because**: Existing waiting room replication and `OnPatientCalled` already provide the needed signal.
**Lesson**: Prefer existing event channels over new bespoke RPCs.

### Approach: Close panel on `OnSeatReleased` by scanning the waiting list
**Tried**: Use `OnSeatReleased` to check if the active patient is still in the queue and close panel if not.
**Failed because**: Requires extra state checks every seat change and still misses listen-server `OnPatientCalled` semantics for other systems.
**Lesson**: Emitting the correct removal event once is simpler and more consistent.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added server-side removal of the patient from the waiting room queue in `Server_CompleteReceptionTask_Implementation`, plus removed the immediate panel close in `EMRTriagePatientDetailWidget::HandleValidateClicked`.
**Worked**: Code-level wiring is straightforward and uses existing waiting room events; no new RPCs required.
**Failed**: Not compiled or run.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Confirmed the design relies on `OnPatientCalled` for list refresh and panel close.

### Round 2
**Tested**: Repeated prototype with waiting room removal in `Server_CompleteReceptionTask_Implementation` and delayed panel close.
**Worked**: Verified no additional dependencies are required beyond waiting room includes and `TActorIterator`.
**Failed**: Not compiled or run.
**Wrong Assumptions**: None discovered.
**Spec Changes**: None.

### Round 3
**Tested**: Added `OnPatientCalled.Broadcast(Patient)` after `ReleaseSeat` in `UEMRWaitingRoomManagerComponent::RemovePatientFromQueue`.
**Worked**: Provides the same removal event for listen-server UI when a patient had a reserved seat.
**Failed**: Not compiled or run.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Updated Technical Specs to include waiting room manager change.

### Round 4
**Tested**: Verified that `OnRep_WaitingPatients` already broadcasts `OnPatientCalled` for removed entries on clients; server-side broadcast fills the gap for listen server.
**Worked**: Confirms no additional RPCs are needed.
**Failed**: Not compiled or run.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Clarified WorldEvents and Edge Cases.

---

## Changelog

### v0
- Initial draft.

### v1
- Added technical specs and prototype validation (round 1).

### v2
- Added prototype validation (round 2).

### v3
- Added listen-server panel close fix via waiting room manager event.

---

## Blocker
