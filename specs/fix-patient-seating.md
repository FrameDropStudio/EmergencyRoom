# Feature: Fix patient seating

## Status: APPROVED

## Requirements

### Problem
Patients can enter seated animation correctly, but they do not always exit it when a new task pulls them away from a seat.  
This creates visibly wrong behavior (patient appears seated while moving or doing another activity), which breaks readability for gameplay decisions.

### What the Player Can Do
The player can observe that patients:
- Sit only while they are actually in a seated context (reception waiting, exam waiting, treatment waiting, toilet use).
- Stand up as soon as they leave that seated context for another task.
- Move and act with non-seated visuals when redirected (for example to snack machine, reception call, exam/treatment destination, or exit flow).
- Return to seated visuals only when they reach a valid seat/toilet again.

### Acceptance Criteria
- A patient never remains in seated animation while navigating to a new non-seated destination.
- Reception waiting patient called to reception exits seated animation before movement.
- Reception waiting patient sent to snack machine exits seated animation before movement and does not stay seated at snack machine.
- Reception waiting patient sent to toilet exits seated animation before movement, then can re-enter seated state only on toilet arrival.
- Exam waiting patient called to machine exits seated animation before movement.
- Treatment waiting patient called to treatment destination exits seated animation before movement.
- Any queue/seat release path clears seated state for that patient.
- If a patient returns to a waiting seat after another activity, seated animation applies again only on valid seat arrival.
- Behavior is consistent for host and clients (no client seeing stale seated state after reroute).

### Out of Scope
- Creating new animation assets or reauthoring animation content.
- Redesigning queue priority, routing logic, or trip selection rules.
- Adding new seated gameplay contexts beyond current ones (reception/exam waiting/treatment waiting/toilet).

### Open Questions (if any)
None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Owns authoritative patient seated state/tag (`SetSeatedAnimationState`, `ClearSeatedAnimationState`).
- `Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.cpp` - AnimInstance directly reflects `IsSeated` + seated tag; stale gameplay state appears immediately in visuals.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp` - Applies seated state on waiting-seat arrival (`ApplyPatientWaitingSeatArrival`).
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Reception waiting seat release currently clears seated state.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp` - Exam waiting seat release currently clears seated state.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp` - Treatment waiting seat release currently clears seated state.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Good reference flow: clears seated when trip starts/ends, sets seated on toilet arrival.
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp` - Snack trip start/finish and deferred-call flow; currently routes patient but does not clear seated state when leaving seat.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Call flow defers during toilet/snack trips and triggers waiting manager call/release logic.
- `Source/LOD/Private/Environment/EMRWaitingSeatComponent.cpp` - Seat lifecycle (`Reserved`, `Occupied`, `ReleaseSeat`) that determines when seated visuals should be active.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Transitions from reception/exam waiting toward exam machines; uses seat release helpers.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Transitions from waiting states toward treatment targets; uses seat release helpers.
- `Source/LOD/Private/GAS/EMRTags.cpp` / `Source/LOD/Public/GAS/EMRTags.h` - Existing patient seat animation context tags.

### Existing Patterns
- Seated visuals are controlled by authoritative patient state (`AEMRPatient`) and consumed by AnimInstance.
- Waiting seat arrival sets seated state in `SnapToTarget`; leaving-seat transitions should clear seated state in manager/subsystem flows.
- Toilet trip already follows the expected stand-then-move pattern and can be used as baseline behavior for other reroutes.
- Routing is event/message driven via navigation intents; many redirects happen outside waiting-manager release paths.

### Terminology
- `Waiting seat`: `UEMRWaitingSeatComponent` used in reception/exam/treatment waiting areas.
- `Seated state`: `AEMRPatient` replicated `bIsSeated` + `SeatedAnimationTag`.
- `Trip`: temporary reroute activity (toilet/snack) managed by dedicated subsystem state.
- `Call patient`: reception flow that releases seat and sends patient to reception machine.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp`
  - Clear stale seated animation state before dispatching snack-trip navigation so seated visuals cannot persist while walking to/using snack machine.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp`
  - Reference only (no code change): existing seat-arrival hook remains the authoritative re-seat path after patient returns from snack trip.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
  - Reference only (no code change): existing seat release remains the authoritative unseat path for reception-call transitions.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp`
  - Reference only (no code change): existing exam waiting seat release already clears seated state.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp`
  - Reference only (no code change): existing treatment waiting seat release already clears seated state.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp`
  - Reference only (no code change): trip start/end seated clearing already matches expected behavior.

### Data Structures
No new classes, replicated fields, or GameplayTags are required.

```cpp
// Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp
void UEMRSnackMachineSubsystem::StartSnackTrip(AEMRPatient* Patient, AEMRSnackMachineActor* Machine)
{
    if (!Patient || !Machine)
    {
        return;
    }

    // Ensure any waiting-seat seated loop is cleared before rerouting to snack machine.
    Patient->ClearSeatedAnimationState();

    FEMRSnackTripState& State = TripStates.FindOrAdd(Patient);
    State.bTripActive = true;
    State.bAtMachine = false;
    State.AssignedMachine = Machine;

    ...
    NavigationSubsystem->BroadcastNavigationIntent(
        Patient,
        EMRTags::GMS::AI::Navigation::MoveToSnackMachine,
        Machine,
        ApproachTransform.GetLocation(),
        ApproachTransform.GetRotation().Rotator(),
        EMRTags::Machine::SnackMachine);
}
```

### Implementation Steps
1. In `UEMRSnackMachineSubsystem::StartSnackTrip`, clear seated animation state before trip state mutation and before broadcasting `MoveToSnackMachine` navigation intent.
2. Keep all existing waiting-manager seat release clears unchanged (reception/exam/treatment); they already cover non-snack reroutes.
3. Keep toilet trip seated transitions unchanged; they are already correct and should remain behaviorally consistent.
4. Validate no duplicate or conflicting seated-state mutation is introduced in client-only code paths; server remains authoritative.
5. Build the touched file and then full project in Developer phase.

### WorldEvents
- No new Gameplay Message channels or gameplay event tags are introduced.
- Existing event/message paths remain:
  - `EMRTags::GMS::AI::Navigation::MoveToSnackMachine` from snack subsystem.
  - `EMRTags::Abilities::MoveToSeat` when returning to waiting seat.
- State mutation points (server-authoritative):
  - `StartSnackTrip`: clear seated state before movement to snack machine.
  - `EMRBTTask_SnapToTarget` waiting-seat arrival: re-apply seated state on seat arrival.
  - Waiting manager `ReleaseSeat*`: clear seated state on seat release/call transitions.

### Critical Constraints
- All seated-state mutations must execute on authority only (`AEMRPatient::ClearSeatedAnimationState` already enforces this).
- Client code must not infer/unset seated state locally.
- Returning from snack/toilet to waiting seat must continue to rely on seat-arrival logic (`SnapToTarget`) for reseating.
- Feature scope is animation-state correctness only; no queue priority/routing behavior changes.

### Edge Cases
- Patient is selected for snack trip while currently seated in reception waiting seat.
  - Must immediately clear seated state before snack routing.
- Patient is selected for snack trip but was not seated (already in transient movement state).
  - Clear call must be no-op and not affect routing.
- Deferred reception call during snack trip.
  - Patient remains unseated during snack trip; upon call, existing waiting-manager release path still clears safely.
- Patient returns from snack trip to waiting seat.
  - Seated state should only reappear after valid waiting-seat arrival snap.

### Acceptance Criteria
- Reception-to-snack reroute never leaves patient in seated loop while moving.
- Snack-machine arrival does not show stale waiting-seat seated animation.
- Reception/exam/treatment/toilet seat-exit behavior remains unchanged and correct.
- Host and remote clients observe consistent stand/sit transitions during snack reroute.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRSnackMachineSubsystem::StartSnackTrip` is the authoritative entry point for snack trip routing (`MoveToSnackMachine`) and runs before navigation intent dispatch.
- [x] Snack trip candidates come from reception waiting entries with valid `UEMRWaitingSeatComponent` (`TryStartRandomSnackTrip` requires `Entry.Seat`).
- [x] Reception/exam/treatment waiting manager release paths already clear patient seated state.
- [x] Toilet trip start/end already clears seated state and does not require additional changes for this bug.
- [x] C++ callsite audit shows `MoveToSnackMachine` is emitted only from `UEMRSnackMachineSubsystem::StartSnackTrip`.
- [ ] No external Blueprint-only flow sets `MoveToSnackMachine` without going through `StartSnackTrip`.

## Rejected Approaches

### Approach: Clear seated state in `AEMRAIController::HandleNavigationIntentMessage`
**Tried**: Architectural review only (no code committed).
**Failed because**: AIController would become an implicit global mutator for patient animation state, including unrelated navigation intents and non-authoritative edge scenarios.
**Lesson**: Keep seated-state ownership in explicit gameplay systems that initiate reroutes, not in generic message-consumption layer.

### Approach: Animation-only fix in `UEMRPatientAnimInstance` (force unseat on movement speed)
**Tried**: Architectural review only (no code committed).
**Failed because**: This hides stale replicated state visually without fixing authoritative gameplay state; can diverge between simulated proxies and server truth.
**Lesson**: Correct authoritative patient state transitions, then let AnimInstance remain a pure consumer.

## Prototype Validation

### Round 1
**Tested**: Added temporary `Patient->ClearSeatedAnimationState();` at the beginning of `UEMRSnackMachineSubsystem::StartSnackTrip` and built `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp`.
**Worked**: File-level build succeeded; change compiles cleanly with existing includes and authority guards.
**Failed**: No runtime PIE validation in architect phase (spec-stage limitation).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Technical plan narrowed to a focused server-side snack reroute fix with no new tags/data structures.

### Round 2
**Tested**: Repeated prototype cycle on the same insertion point (`StartSnackTrip`) after re-reading full spec; rebuilt the same file and re-audited `MoveToSnackMachine` callsites in C++.
**Worked**: Prototype compiles again; callsite audit confirms no alternate C++ emitter bypassing this path.
**Failed**: Cannot prove absence of Blueprint-only emitters from text search (binary assets).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Clarified affected-files list to separate true code-change file from reference-only files and added explicit callsite-audit assumption.

## Changelog
- v0.1 (Architect Round 1)
  - Added full Technical Specs focused on authoritative unseat transition for snack reroutes.
  - Recorded validated assumptions from code/prototype review.
  - Documented rejected alternatives to avoid UI/AI-layer state hacks.
  - Added Prototype Validation Round 1 notes.
- v0.2 (Architect Round 2)
  - Re-validated prototype on final patch point and repeated compile validation.
  - Added explicit C++ callsite audit assumption for `MoveToSnackMachine`.
  - Refined affected-files scope to highlight single-file implementation with reference-only dependencies.
  - Added Prototype Validation Round 2 notes.
