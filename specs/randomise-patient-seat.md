# Feature: Randomise patient seat

## Status: APPROVED

## Requirements

### Problem
Patients assigned to reception seats currently appear to follow a predictable order, which makes patient flow feel repetitive and less natural.

### What the Player Can Do
The player sees patients who are sent to reception take a random available seat, rather than always the same seat order.
This applies whenever a patient is assigned to reception seating, including newly spawned patients and patients sent back to reception during gameplay.
If only one reception seat is available, that seat is used.
If no reception seat is available, patient behavior remains consistent with current game behavior.

### Acceptance Criteria
- Any reception-seat assignment chooses randomly among free reception seats when multiple are available.
- Random seat assignment applies to both:
  - patients entering from spawn flow, and
  - patients reassigned to reception during later flow.
- Seat reservation/occupancy rules remain valid (no double assignment to the same seat at the same time).
- Patient movement to assigned reception seats still works as before.
- Existing exam/treatment progression logic remains unchanged apart from seat choice randomness.

### Out of Scope
- Changing exam-waiting or treatment-waiting seat assignment logic.
- Changing spawn rates, queue timing, or difficulty pacing.
- Changing reception seat count, placement, navigation setup, or animations.

### Open Questions (if any)
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Core reception seat assignment currently iterates seats in order via first-free selection.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Public reception waiting-room API used by multiple systems.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Spawn pipeline (immediate + automatic) reserves reception seats before activating patients.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Declares `FindAvailableSeat(...)` seat selection entry for spawn flow.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Return-to-reception flow also requests reception seats (`ApplyReturnToReceptionTag`), so scope includes non-spawn assignment.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Uses assigned seat payload (or requests one if missing) and dispatches movement intent.

### Existing Patterns
- Seat assignment is server-authoritative and reserves seat state before movement.
- Patient navigation to seat is event-driven (`MoveToSeat`) with seat reference payload.
- Reception waiting manager owns queue + seat reservation lifecycle.
- If no seat is available, existing queue/fallback behavior is preserved rather than forced assignment.

### Terminology
- `Reception seat assignment`: any assignment through reception waiting-room manager, not only initial spawn.
- `Immediate spawn` / `Automatic spawn`: two spawn paths that both assign reception seats.
- `Return to reception`: exam queue flow that sends patients back to reception and assigns seats.
- `MoveToSeat`: gameplay event used to move patient to assigned seat.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h`
  - Add random free-seat selector API and a helper declaration to assign queued reception patients using the same selection policy.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
  - Implement random free-seat selection from currently free registered reception seats.
  - Update `RequestSeatForPatient(...)` to use random selection.
  - Add queue-drain helper that assigns queued reception patients to random free seats while preserving oldest-patient-first queue order.
  - Use queue-drain helper from seat-freeing entry points (`RegisterSeat`, `ReleaseSeat`) so all reception seat assignment paths are covered.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`
  - Update spawn seat selection (`FindAvailableSeat`) to use the same random free-seat selector so both immediate and automatic spawn paths are randomized.

### Data Structures
No new classes, replicated fields, GameplayTags, or asset references are required.

```cpp
// Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h
UFUNCTION(BlueprintPure, Category = "EMR|WaitingRoom")
UEMRWaitingSeatComponent* FindRandomFreeSeat() const;

void TryAssignQueuedPatientsToFreeSeats();
```

```cpp
// Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp
UEMRWaitingSeatComponent* UEMRWaitingRoomManagerComponent::FindRandomFreeSeat() const
{
    TArray<UEMRWaitingSeatComponent*> FreeSeats;
    FreeSeats.Reserve(RegisteredSeats.Num());

    for (UEMRWaitingSeatComponent* Seat : RegisteredSeats)
    {
        if (Seat && Seat->IsFree())
        {
            FreeSeats.Add(Seat);
        }
    }

    if (FreeSeats.IsEmpty())
    {
        return nullptr;
    }

    return FreeSeats[FMath::RandRange(0, FreeSeats.Num() - 1)];
}
```

```cpp
// Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp
bool UEMRWaitingRoomManagerComponent::RequestSeatForPatient(AActor* Patient, UEMRWaitingSeatComponent*& OutSeat)
{
    ...
    if (UEMRWaitingSeatComponent* Seat = FindRandomFreeSeat())
    {
        OutSeat = Seat;
        return AssignSpecificSeatToPatient(Seat, Patient);
    }
    ...
}
```

```cpp
// Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp
void UEMRWaitingRoomManagerComponent::TryAssignQueuedPatientsToFreeSeats()
{
    while (FEMRWaitingPatientEntry* QueuedEntry = FindOldestQueuedEntry())
    {
        UEMRWaitingSeatComponent* FreeSeat = FindRandomFreeSeat();
        if (!FreeSeat)
        {
            break;
        }

        if (!AssignSeatToQueuedEntry(*QueuedEntry, FreeSeat))
        {
            break;
        }
    }
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp
UEMRWaitingSeatComponent* UEMRNightShiftSpawnSubsystem::FindAvailableSeat(UEMRWaitingRoomManagerComponent& Manager) const
{
    if (!Manager.HasFreeSeat())
    {
        return nullptr;
    }

    return Manager.FindRandomFreeSeat();
}
```

### Implementation Steps
1. Add `FindRandomFreeSeat() const` to `UEMRWaitingRoomManagerComponent` public API.
2. Add internal helper `TryAssignQueuedPatientsToFreeSeats()` to the waiting-room manager.
3. Implement `FindRandomFreeSeat()` in waiting-room manager cpp:
   - collect free seats from `RegisteredSeats`,
   - return `nullptr` if none,
   - otherwise pick one with `FMath::RandRange`.
4. Replace free-seat selection logic in `RequestSeatForPatient(...)` so reception assignment uses `FindRandomFreeSeat()` instead of first-match iteration.
5. In `RegisterSeat(...)` and `ReleaseSeat(...)`, replace single queued-seat assignment callsites with `TryAssignQueuedPatientsToFreeSeats()`:
   - preserve queue order by always taking `FindOldestQueuedEntry()`,
   - randomize seat choice per assignment using `FindRandomFreeSeat()`,
   - continue until no queued patient without seat or no free seat remains.
6. Update `UEMRNightShiftSpawnSubsystem::FindAvailableSeat(...)` to call `FindRandomFreeSeat()` so both spawn modes are aligned with reception randomization.
7. Keep existing reservation lifecycle and delegates unchanged (`AssignSpecificSeatToPatient`, `AssignSeatToQueuedEntry`, `OnSeatAssigned`, `OnSeatReleased`, `OnPatientCalled`).
8. Build touched files, then full project in Developer phase.

### WorldEvents
- No new gameplay events or gameplay message channels are introduced.
- Existing event flow remains unchanged:
  - `MoveToSeat` gameplay event still carries the assigned seat object.
  - Waiting manager delegates (`OnSeatAssigned`, `OnSeatReleased`, `OnPatientCalled`) are unchanged.
- Only seat selection policy changes (first free -> random free) on authoritative server paths.

### Critical Constraints
- Random seat selection must apply only to reception waiting-room assignment; exam-waiting and treatment-waiting managers remain unchanged.
- Seat state transitions and occupancy safety must remain unchanged (`Free -> Reserved -> Occupied` lifecycle).
- Assignment remains server authoritative; no client-side seat randomization.
- Existing no-seat behavior (queue/fallback) must remain exactly as current behavior.
- Avoid hard-coded seat references or editor-only configuration dependencies.
- Queued reception patients must still be assigned immediately when free seats exist; randomization must not leave free seats idle while queue entries remain.

### Edge Cases
- Exactly one free reception seat: that seat is selected.
- No free reception seats: assignment returns false / queues patient as currently implemented.
- Patient already has an existing waiting-room entry: preserve existing behavior (do not re-randomize).
- `FindRandomFreeSeat()` returns a seat but reservation fails due to race/state change before `AssignSpecificSeatToPatient`: existing failure handling remains in place.
- `RegisteredSeats` contains null/stale pointers: random selection filters invalid entries as part of free-seat collection.
- Multiple free seats + multiple queued patients: helper must continue assigning until one side is exhausted.

### Acceptance Criteria
- Reception seat assignment from spawn (immediate and automatic) is randomized among free reception seats.
- Reception seat assignment from non-spawn flows (e.g., return-to-reception) is randomized among free reception seats.
- Reception queued-entry assignments (triggered by seat registration/release) also use random free-seat selection when multiple seats are free.
- No double reservation/occupancy regressions are introduced.
- Existing movement/event flow to assigned seat remains functional.
- Exam waiting and treatment waiting seat behavior remains unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Reception reassignment paths (including exam-return flow) call `UEMRWaitingRoomManagerComponent::RequestSeatForPatient(...)`.
- [x] Night-shift spawn seat selection for both immediate and automatic spawn modes goes through `UEMRNightShiftSpawnSubsystem::FindAvailableSeat(...)`.
- [x] Random seat selection via `FMath::RandRange` compiles and integrates without additional module dependencies.
- [x] Queued reception entries are represented by `FEMRWaitingPatientEntry` with `Seat == nullptr`, allowing safe loop-based queue draining.
- [ ] No gameplay automation tests in this repo assert deterministic "first seat" assignment ordering for reception seats.
- [ ] No gameplay logic depends on exactly one queued-patient assignment per seat-release/registration event tick.

## Rejected Approaches

### Approach: Randomize only in spawn subsystem
**Tried**: Considered changing only `UEMRNightShiftSpawnSubsystem::FindAvailableSeat(...)`.  
**Failed because**: Non-spawn reception assignments (for example return-to-reception) still use deterministic `RequestSeatForPatient(...)`, violating feature scope.  
**Lesson**: Randomization must be centered in waiting-room manager assignment, with spawn aligned to that policy.

### Approach: Shuffle `RegisteredSeats` order globally
**Tried**: Considered mutating `RegisteredSeats` order to make existing first-free logic appear random.  
**Failed because**: Reordering introduces hidden side effects on any code depending on registration order and makes behavior harder to reason about/debug.  
**Lesson**: Keep registration order stable; select randomly from a filtered free-seat set at assignment time.

### Approach: Randomize queued assignment by replacing released seat with one random seat only
**Tried**: Prototype considered assigning a queued patient to a random free seat at release/register time without iterating remaining queued/free pairs.  
**Failed because**: It can leave other free seats unassigned while queued patients still exist (behavioral regression in queue utilization).  
**Lesson**: Queue handling needs a drain loop that continues pairing oldest queued patient with random free seat until capacity is exhausted.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added `FindRandomFreeSeat()` in `UEMRWaitingRoomManagerComponent`, updated `RequestSeatForPatient(...)` to use it, and changed `UEMRNightShiftSpawnSubsystem::FindAvailableSeat(...)` to call `FindRandomFreeSeat()`.  
**Worked**: Rider MCP targeted build succeeded for:
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h`
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`  
**Failed**: Runtime/PIE behavior validation was not executed during architect phase.  
**Wrong Assumptions**: Assumed this was sufficient for "any assignment" scope without explicitly handling queued-entry assignment paths.  
**Spec Changes**: Established shared waiting-room random selector and spawn integration baseline.

### Round 2
**Tested**: Extended prototype with queue-drain helper `TryAssignQueuedPatientsToFreeSeats()` and replaced single queued assignment callsites in `RegisterSeat(...)` and `ReleaseSeat(...)`, while keeping spawn/random request changes.  
**Worked**: Rider MCP targeted build succeeded again for:
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h`
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`  
**Failed**: Runtime/PIE validation still pending; architect pass confirms compile feasibility only.  
**Wrong Assumptions**: Round 1 assumption that request+spawn changes alone covered all assignment flows was invalidated.  
**Spec Changes**: Added queued-assignment randomization design with a drain loop to avoid idle free seats and fully satisfy "any reception assignment" scope.

## Changelog
- `v0.1` - Created DRAFT spec with finalized Requirements and Context Notes.
- `v0.2` - Architect Round 1: added full Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 from compile-backed prototype.
- `v0.3` - Architect Round 2: expanded design to include queued reception assignment randomization via queue-drain helper, added Prototype Validation Round 2, and refined constraints/edge cases accordingly.
- `v0.4` - Marked spec READY after architecture approval gate.
- `v0.5` - Marked spec APPROVED to start development.
