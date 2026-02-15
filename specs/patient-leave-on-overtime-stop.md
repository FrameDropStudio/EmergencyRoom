# Feature: patient-leave-on-overtime-stop

## Status: APPROVED

## Requirements

### Problem
When overtime is manually stopped, the shift ends but patient flow keeps running in the background. This breaks player expectation: after choosing to stop overtime, hospital activity should clearly wind down toward shift end.

### What the Player Can Do
When the player interacts with the overtime stop terminal:
- The player can end overtime as they do now.
- All currently active patients are ordered to leave the hospital.
- New patient arrivals stop.
- Patient departures triggered by this overtime-stop sequence are visually staged over a short window instead of all leaving at once.
- Patients leaving because of this overtime-stop sequence do not reduce team reputation.
- These overtime-stop departures are excluded from telemetry leave counts.

### Acceptance Criteria
- Interacting with the overtime stop terminal during overtime triggers a hospital wind-down behavior where active patients leave.
- New patient arrivals stop as soon as overtime stop is accepted.
- Active patients are instructed to leave in a staged wave that lasts the first half of the shutdown period between terminal interaction and NightShift end.
- No reputation loss is applied for patients leaving due to overtime-stop wind-down.
- Overtime-stop-triggered departures are not counted in telemetry leave metrics.
- Existing overtime-stop outcome (ending the current NightShift) still occurs.

### Out of Scope
- Changes to terminal interaction UX (prompt text, interaction timing feel, animation style).
- Rebalancing reputation/economy systems outside this specific overtime-stop leave behavior.
- Redesign of normal patience-based departures outside overtime-stop wind-down.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp` - Overtime terminal interactability and event-tag emission entry point.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp` - Server-authoritative ability path currently calling NightShift finish.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Shift finish flow, spawn shutdown, telemetry accumulation, and reputation penalty behavior.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Exposed game-mode hooks for overtime finish and patient out-of-patience handling.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Runtime spawn control (`StartNightShiftSpawning` / `StopNightShiftSpawning`).
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Existing abandonment path that marks patients as leaving and sends them to exit.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Exit overlap path that releases leaving patients back to pool.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Patience depletion route that delegates to game mode for leave handling.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Pool release and cleanup behavior for patients exiting active gameplay.

### Existing Patterns
- Overtime stop is initiated via gameplay event tag from interactable terminal and handled by a server-only gameplay ability.
- NightShift finish already stops spawn subsystem and then transitions to shift completion/travel flow with a configured delay.
- Patient leave behavior already routes through leaving phase + treatment/navigation/exit systems.
- Reputation loss and telemetry "left by patience" counting currently happen in the game mode leave path, so overtime-stop departures need a distinct neutral path.

### Terminology
- **NightShift**: active hospital gameplay run.
- **Overtime**: post-time-expiry continuation state during NightShift.
- **Overtime stop terminal**: in-world interactable used to end overtime/NightShift.
- **Patient leaving**: patient transitions to `Leaving` phase and exits through hospital exit flow.
- **Shutdown period**: time from overtime-stop interaction to NightShift end.
- **Patience leave telemetry**: the `PatientsLeftByPatience*` counters and `RegisterPatientLeftWithoutPay` stats.

### Additional Discovered Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Contains `RegisterPatientLeftWithoutPay` stats path that must stay untouched for overtime-stop departures.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Confirms leaving-tag patients are returned to pool only when they reach exits.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - `GetPatientData()` can be used to filter active runtime patients from pooled/inactive shells.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
enum class EEMRPatientLeaveReason : uint8
{
    OutOfPatience,
    OvertimeStopShutdown
};

void HandlePatientDeparture(AEMRPatient* Patient, EEMRPatientLeaveReason Reason);
void ScheduleOvertimeStopPatientDepartures();
void DispatchNextOvertimeStopPatientDeparture();

FTimerHandle OvertimeStopDepartureTimerHandle;
TArray<TWeakObjectPtr<AEMRPatient>> OvertimeStopDepartureQueue;
int32 OvertimeStopDepartureIndex = 0;
```

### Implementation Steps
1. Refactor patient leave handling in `AEMRNightShiftGameMode`.
- Move current logic in `HandlePatientOutOfPatience` into a shared internal method that takes a leave reason.
- Keep current out-of-patience behavior unchanged:
  - calls `RegisterPatientLeftWithoutPay()`
  - increments `PatientsLeftByPatienceBeforeOvertime/AfterOvertime`
  - applies reputation penalty with `ApplyReputationPenaltyForPatientLeaving`.
- Add a neutral overtime-stop leave reason path that:
  - does not call `RegisterPatientLeftWithoutPay()`
  - does not increment `PatientsLeftByPatience*`
  - does not call `ApplyReputationPenaltyForPatientLeaving`.
- Keep shared cleanup behavior for both reasons:
  - remove from waiting room queue
  - remove from exam queues
  - call `UEMRTreatmentSubsystem::HandlePatientAbandonment`
  - clear machine occupancy
  - remove patient key from telemetry `SpawnTimestampByPatient`.

2. Start overtime-stop departure staging in `BeginNightShiftFinish`.
- Preserve existing finish flow ordering (authority guard, pending guard, stop spawning, pool reduction, delayed finish timer).
- Immediately after spawn stop and before delayed completion, gather active patients for forced departure.
- Active patient selection:
  - iterate world `AEMRPatient` actors
  - include only valid actors with non-null `GetPatientData()` (exclude pooled shells/reset actors)
  - skip actors already in `Patient::Phase::Leaving` to avoid duplicate leave orders.

3. Stage departures across half of shutdown period.
- Compute `StagingWindowSeconds = NightShiftEndDelaySeconds * 0.5f`.
- If no patients are queued, do nothing.
- If staging window is zero or near-zero, dispatch all queued departures immediately.
- Otherwise:
  - dispatch first departure immediately
  - schedule a repeating timer with `Interval = max(StagingWindowSeconds / QueueCount, 0.05f)`
  - each tick dispatch one patient using neutral overtime-stop leave reason
  - clear timer once queue is exhausted.

4. Keep shutdown deterministic and safe across lifecycle.
- In `CompleteNightShiftFinish` and `EndPlay`, clear overtime-stop departure timer and reset queue/index.
- Ensure repeated overtime-stop triggers cannot double-schedule departures (reuse existing `bNightShiftFinishPending` guard).

5. Telemetry behavior.
- Do not add new telemetry fields.
- Overtime-stop-forced departures remain excluded from patience-leave counters and from `RegisterPatientLeftWithoutPay`.
- Existing telemetry for revenue/reputation/exams/treatments remains unchanged.

### WorldEvents
- No new replicated actors, RPCs, or GAS abilities.
- Server-authoritative event chain:
  - Publisher: `UEMRGameplayAbility_StopNightShift` -> `AEMRNightShiftGameMode::NotifyNightShiftFinished()`
  - Publisher: `AEMRNightShiftGameMode` staged timer dispatches neutral leave orders
  - Subscribers/systems affected:
    - `UEMRExamQueueSubsystem` (`RemovePatientFromAllQueues`)
    - `UEMRTreatmentSubsystem` (`HandlePatientAbandonment` -> sets leaving phase and sends navigation intent to exit)
    - `AEMRHospitalExit` (returns leaving patients to pool on overlap).
- All state mutations remain on server and replicate through existing actor/component replication paths.

### Critical Constraints
- Overtime-stop patient departures must not reduce reputation.
- Overtime-stop patient departures must not increment `PatientsLeftByPatience*` telemetry fields.
- Overtime-stop patient departures must not call `RegisterPatientLeftWithoutPay`.
- Spawning must stop as soon as overtime-stop finish begins.
- Departure staging must fit within the first half of the shutdown period between interaction and final NightShift finish.
- Existing out-of-patience behavior must remain unchanged.

### Edge Cases
- `NightShiftEndDelaySeconds <= 0`: all forced departures dispatch immediately.
- Queue contains invalid/destroyed patient pointer at timer tick: skip safely and continue.
- Patient already in leaving phase when staged dispatch fires: shared leave handler should remain idempotent and avoid duplicate penalties/counts.
- No hospital exits available: patient receives leave order and navigation intent fallback behavior remains existing (warning path in treatment subsystem).
- Very high patient counts: minimum timer interval clamp (`0.05f`) prevents pathological zero-interval timer behavior.

### Acceptance Criteria
- During overtime, interacting with overtime stop terminal stops further patient spawning immediately.
- Active patients are ordered to leave over a staged wave that completes within half of `NightShiftEndDelaySeconds`.
- Forced overtime-stop departures do not change team reputation.
- Forced overtime-stop departures do not contribute to patience-leave telemetry counters (`before`, `after`, `total`) and do not increment left-without-pay stats.
- NightShift still ends and travels to hub using existing finish flow.

## Assumptions
- [x] Pooled/inactive patient actors can be excluded by checking `AEMRPatient::GetPatientData() == nullptr`.
- [x] The only place that increments patience-leave telemetry counters and left-without-pay stats is the current game-mode out-of-patience path.
- [x] Existing `bNightShiftFinishPending` guard is sufficient to prevent duplicate overtime-stop scheduling.
- [ ] No downstream analytics pipeline depends on overtime-stop departures being included in patience-leave counters.
- [ ] Staging interval clamp (`0.05s`) is acceptable for maximum expected active patient counts.

## Rejected Approaches

### Approach: Reuse `HandlePatientOutOfPatience` unchanged for overtime stop
**Tried**: Considered calling current out-of-patience method for every patient when overtime stop starts.  
**Failed because**: It always adds patience-leave telemetry and reputation penalty, violating requirements.  
**Lesson**: Overtime-stop departures need a distinct neutral reason path.

### Approach: Disable telemetry accumulator globally during shutdown
**Tried**: Considered disabling `bTelemetryAccumulatorActive` before forcing departures.  
**Failed because**: It would suppress unrelated telemetry that should still be captured during shutdown and does not address left-without-pay game-state stat increments.  
**Lesson**: Exclude only overtime-stop departure events, not all telemetry.

### Approach: Dispatch all leave orders in one frame
**Tried**: Immediate bulk leave dispatch at overtime-stop trigger.  
**Failed because**: Violates staging requirement ("half of shutdown period").  
**Lesson**: Timer-driven sequencing is required.

### Approach: Drive forced departures from patient pool subsystem
**Tried**: Use pool subsystem internals to obtain active runtime patients.  
**Failed because**: Active tracking internals are private and pool focus is reuse lifecycle, not authority flow logic.  
**Lesson**: GameMode should iterate world patients directly for this authority-level shutdown behavior.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `EMRNightShiftGameMode` adding staged overtime-stop departure queue, timer dispatch, and shared leave handler with reason flags.  
**Worked**: Targeted Rider build succeeded for modified `EMRNightShiftGameMode.h/.cpp`; compile confirmed feasibility of timer-driven queue and reason-based branching without touching other modules.  
**Failed**: Initial queue approach risked including pooled shells until filtering by `GetPatientData()`.  
**Wrong Assumptions**: Assuming every `AEMRPatient` actor in world is actively in hospital was incorrect because pooled shells also exist.  
**Spec Changes**: Added explicit active-patient filtering rule (`GetPatientData()` + leaving-tag skip), plus lifecycle cleanup requirements for timer/queue reset.

### Round 2
**Tested**: Fresh temporary prototype using explicit leave-reason enum, leaving-tag skip during queue build, half-window timer interval formula, and timer cleanup in both `CompleteNightShiftFinish` and `EndPlay`.  
**Worked**: Targeted Rider build succeeded again for modified `EMRNightShiftGameMode.h/.cpp`; compile confirms the refined design can stay local to NightShift game mode without touching ability or subsystem APIs.  
**Failed**: Runtime PIE/network behavior was not exercised during architect phase (compile-only validation).  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Kept explicit reason-based leave API and documented cleanup points and interval formula as mandatory implementation details.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Completed second architect validation pass and refined prototype-backed implementation details.
