# Feature: Refactor the patient spawn

## Status: APPROVED

## Requirements

### Problem
The current patient pool/spawn flow is unstable for players: spawning can freeze the game, patients sometimes fail to appear, and reused patients can retain leftover status that should have been cleared. The gameplay logic and patient data definitions must remain the same, but the spawn experience should be reliable and clean.

### What the Player Can Do
- In Night Shift gameplay, patients arrive consistently at the intended cadence and max-concurrent limits without visible freezes or missing spawns.
- Each newly spawned patient behaves like a fresh patient: correct identity (name/age/blood), correct pathology data, and no residual state from a prior patient.
- Phase transitions (Hub <-> Night Shift) continue to control spawning as they do today: no patient spawning or pooling while in Hub.
- If no waiting seats are available, spawning waits and resumes as soon as a seat is free.
- Immediate-spawn actions still result in a patient appearing promptly once a seat is available.

### Acceptance Criteria
- Starting a Night Shift always builds the pool and spawns patients without freezes or prolonged stalls.
- Patients do not silently fail to spawn during a Night Shift; arrivals follow the current gameplay rules and resume once seats free up.
- A pooled patient reused for a new spawn has no leftover gameplay state from its previous life (no lingering phase/treatment/pathology tags or effects, no retained identity).
- Patient identity and pathology logic remains unchanged and still comes from the existing data assets.
- Hub gameplay remains free of any patient pool or spawn activity.

### Out of Scope
- Changing patient gameplay logic, difficulty tuning, or spawn rates.
- Redesigning patient AI behaviors, waiting room logic, or movement abilities.
- Modifying patient data assets (pathologies, identity pools) or creating new ones.
- UI/UX redesign beyond the spawn stability issues.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Pool interface (initialize, acquire, release, prewarm).
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Pool implementation, patient data selection, deactivate/reset.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Spawn request queue and public API (start/stop, immediate spawn).
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Tick-based spawn logic, request pumping, waiting room seat assignment.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Patient initialization and reset APIs.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Applies patient data, tags, abilities, and clears state on pooling.
- `Source/LOD/Public/Characters/Patient/EMRPatientData.h` - Patient data asset (pathologies, GAS effects, identity pool link).
- `Source/LOD/Public/Characters/Patient/EMRPatientIdentityPoolData.h` - Identity pool data (names, ages, blood types).
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Waiting room seat assignment/queue API.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Seat reservation/queue behavior and queued patient notification.
- `Source/LOD/Public/Environment/EMRWaitingSeatComponent.h` - Seat state (Free/Reserved/Occupied).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Consumes MoveToSeat gameplay event and reserves seat if needed.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Prewarms pool and starts spawning for Night Shift.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Starts/stops spawning on run phase changes.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Stops spawning when leaving Night Shift.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Returns patients to pool, clears leaving tag, notifies spawn subsystem.
- `Source/LOD/Private/Framework/EMRAssetManager.cpp` - Loads patient data assets and subsystem config.

### Existing Patterns
- Night Shift spawning is server-authoritative and tick-driven; it queues requests and pumps them until max concurrent patients.
- The pool prewarms to the Night Shift max concurrent size and stores inactive patients at a remote location.
- Patients are initialized from `EMRPatientData` (identity, GAS effects, pathology tags) and reset via `ResetForPooling`.
- Waiting room manager queues patients without seats and later notifies them via a MoveToSeat gameplay event when a seat frees up.

### Terminology
- Night Shift, Hub, Run Phase
- Waiting Room Manager/Seat
- Patient Entry Point
- MoveToSeat gameplay event
- Patient Data assets (`EMRPatientData`)
- Patient Identity Pool (`EMRPatientIdentityPoolData`)

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Add activation-friendly acquire API and expose activation helper.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Implement activation path and full cleanup on release (including waiting room removal).
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Cache waiting room manager/entry point and add seat-aware helpers.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Gate spawn on seat availability, reserve seat before activation, requeue on failure.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Expose seat availability queries for spawn gating.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Implement seat availability queries.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Expand ResetForPooling to clear any remaining patient-specific state.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Implement extended cleanup for pooled reuse.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Ensure pool is built only for Night Shift and torn down on exit.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Explicitly clear pool on Hub entry (safety).
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Keep release path intact; rely on pool cleanup for full reset.

### Data Structures
```cpp
// EMRWaitingRoomManagerComponent.h
UFUNCTION(BlueprintPure, Category = "EMR|WaitingRoom")
bool HasFreeSeat() const;

UFUNCTION(BlueprintPure, Category = "EMR|WaitingRoom")
UEMRWaitingSeatComponent* FindFirstFreeSeat() const;

// EMRPatientPoolSubsystem.h
AEMRPatient* AcquirePatient(bool bActivate = true);
void ActivatePatient(AEMRPatient& Patient, const FTransform& SpawnTransform);

// EMRNightShiftSpawnSubsystem.h
UEMRWaitingRoomManagerComponent* GetWaitingRoomManager() const;
UEMRWaitingSeatComponent* FindAvailableSeat(UEMRWaitingRoomManagerComponent& Manager) const;

UPROPERTY()
TWeakObjectPtr<UEMRWaitingRoomManagerComponent> CachedWaitingRoomManager;

UPROPERTY()
TWeakObjectPtr<AEMRPatientEntryPoint> CachedEntryPoint;

FDelegateHandle WaitingRoomSeatReleasedHandle;
void HandleSeatReleased(UEMRWaitingSeatComponent* Seat);
```

### Implementation Steps
1. Waiting room availability API
   - Add `HasFreeSeat()` and `FindFirstFreeSeat()` to `UEMRWaitingRoomManagerComponent` by scanning `RegisteredSeats`.

2. Pool activation and cleanup
   - Change `AcquirePatient` to support acquiring without activation (`bActivate = false`).
   - Add `ActivatePatient(AEMRPatient&, const FTransform&)` to unhide, enable collision, set transform, and flush dormancy.
   - In `ReleasePatient`, before `ResetForPooling`, locate the waiting room manager and call `RemovePatientFromQueue(Patient)` to release any reserved seat/queue entry.
   - Keep `ResetForPooling` as the single cleanup point and extend it to clear any remaining patient-specific state (loose tags if any, dynamic treatment attachments, transient components, identity fields, patience effects).

3. Spawn subsystem seat gating
   - Cache the waiting room manager on first lookup and reuse it per spawn.
   - In `TrySpawnPatient`, if a waiting room manager exists and there is no free seat, return false so the request stays queued.
   - When a seat is available:
     - Acquire patient from pool with `bActivate = false`.
     - Reserve the seat with `AssignSpecificSeatToPatient(Seat, Patient)`; if reservation fails, release the patient back to the pool and return false.
     - Activate patient via `ActivatePatient` using the computed spawn transform.
     - Fire the MoveToSeat gameplay event with `OptionalObject = Seat`.
   - Keep existing `OnSpawnRequestReady` delegates firing only on successful spawn.

4. React to seats freeing up
   - When spawning starts, bind `HandleSeatReleased` to the waiting room manager `OnSeatReleased` delegate.
   - In `HandleSeatReleased`, call `PumpQueue()` if spawning is enabled so queued requests are processed immediately.
   - Unbind delegate in `StopNightShiftSpawning`.

5. Night Shift only pool lifecycle
   - Ensure pool prewarm happens only when entering Night Shift (already in `EMRNightShiftGameMode`).
   - On Night Shift end or Hub entry, call `InitializePool(0)` or a new `ShutdownPool()` to destroy pooled patients so the Hub has no active pool state.

### WorldEvents
- `UEMRNightShiftSpawnSubsystem::OnSpawnRequestReady` / `OnSpawnRequestReady_BP` fires after a successful spawn.
- `UAbilitySystemComponent::HandleGameplayEvent` with `EMRTags::Abilities::MoveToSeat` is sent when a spawned patient should move to their reserved seat.
- `UEMRWaitingRoomManagerComponent::OnSeatReleased` triggers immediate re-pump of the spawn queue.
- `UEMRWaitingRoomManagerComponent::OnSeatAssigned` continues to broadcast seat reservations (useful for UI/debug).

### Critical Constraints
- All spawning/pool mutations remain server-authoritative; never spawn or activate patients on clients.
- Do not spawn a patient into the world unless a waiting seat is reserved (unless no waiting room manager exists).
- Pool is built only for Night Shift maps; Hub never prewarms or spawns patients.
- Patient identity and pathology logic (via `EMRPatientData` and `EMRPatientIdentityPoolData`) must remain unchanged.
- Every patient released to the pool is fully reset to a pre-spawn state.

### Edge Cases
- Waiting room manager missing: log a warning and fall back to current behavior (spawn without a manager) to avoid hard-locking the Night Shift.
- Seat reservation race: if `AssignSpecificSeatToPatient` fails after a seat was found, release patient to pool and requeue request.
- Patient data assets not loaded: keep existing warning behavior; spawn can still proceed but should be clearly logged.

### Acceptance Criteria
- Spawn queue does not advance when no seats are free, and resumes immediately when a seat is released.
- Patients never appear in the world without a reserved waiting seat.
- Reused patients have no leftover tags/effects/identity from previous spawns.
- Hub map has no active pool or spawning behavior.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRWaitingRoomManagerComponent::AssignSpecificSeatToPatient` can be used by the spawn subsystem to reserve a seat before the MoveToSeat event fires.
- [x] `EMRGameplayAbility_MoveToWaitingSeat` accepts `OptionalObject` seat and will move the patient without re-queuing.
- [ ] Night Shift maps always contain exactly one waiting room manager.
- [ ] Pool prewarm always happens before spawning begins in Night Shift.
- [ ] `ReleasePatient` is the only path back to the pool, so centralized cleanup is sufficient.

---

## Rejected Approaches

### Approach: Spawn patient immediately and let the waiting room manager queue them
**Tried**: Use `RequestSeatForPatient` as today and allow patients to exist without seats.
**Failed because**: Violates the requirement that spawning must wait until a seat is free; also risks active patients lingering in the queue.
**Lesson**: Seat availability must be checked and reserved before activation.

---

## Prototype Validation

### Round 1
**Tested**: Adding seat-availability helpers on the waiting room manager and reserving a seat with `AssignSpecificSeatToPatient` before activating a patient.
**Worked**: The manager can reserve seats directly, and MoveToSeat can use the reserved seat via `OptionalObject` on the gameplay event.
**Failed**: None observed during prototype edits.
**Wrong Assumptions**: None found.
**Spec Changes**: Added seat gating helpers, pre-activation reservation, and release-to-pool on reservation failure.

### Round 2
**Tested**: Introducing `AcquirePatient(bool bActivate)` plus `ActivatePatient` in the pool and swapping the spawn flow to acquire inactive patients then activate with the final spawn transform.
**Worked**: The pool API can separate acquisition from activation without affecting patient data initialization or AI restart behavior.
**Failed**: None observed during prototype edits.
**Wrong Assumptions**: None found.
**Spec Changes**: Clarified the activation split in pool/spawn responsibilities.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, seat-gated spawn flow, pool activation/reset plan, assumptions, and prototype notes

### v2
- Added prototype round 2 and clarified pool activation split

---

## Blocker

