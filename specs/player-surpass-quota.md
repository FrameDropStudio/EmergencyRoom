# Feature: Player surpass quota

## Status: APPROVED

## Requirements

### Problem
Players can already meet a cycle’s quota before the last NightShift, but current progression still forces them to complete the remaining NightShifts in that cycle before advancing.

### What the Player Can Do
When players finish a NightShift and their total revenue is already at or above the current cycle quota, the game immediately advances to the next cycle instead of requiring remaining NightShifts in the current cycle.

If this happens during the last cycle, the game immediately unlocks the final mission after that NightShift completion.

Telemetry for that finished NightShift includes whether one or more NightShifts were skipped due to early quota completion.

### Acceptance Criteria
- Finishing a non-final NightShift with `TotalRevenue >= CurrentCycleQuota` advances directly to the next cycle.
- Remaining NightShifts of that cycle are skipped.
- Finishing a NightShift in the last cycle with `TotalRevenue >= CurrentCycleQuota` unlocks final mission immediately.
- Finishing a NightShift without meeting quota follows existing progression/failure behavior.
- Multiplayer clients observe the same authoritative cycle transition and new quota.
- NightShift telemetry records whether early quota completion caused skip behavior for that cycle transition.

### Out of Scope
- Changing economy formulas or balancing values.
- Changing configured `NightShiftsPerCycle` or `MaxCycles`.
- Ending NightShifts early before completion.
- Adding new UI flows specifically for skipped-shift telemetry.

### Open Questions (if any)
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - Core authoritative logic for NightShift completion, cycle advancement, and quota evaluation.
- `Source/LOD/Public/Subsystems/EMRRunRulesSubsystem.h` - Run-rules API and cycle tunables used by GameModes/UI.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - End-of-NightShift flow that invokes run rules and builds/broadcasts telemetry.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Telemetry builder contract and NightShift completion entry points.
- `Source/LOD/Public/Telemetry/EMRGameplayTelemetryTypes.h` - `FEMRNightShiftTelemetryRecord` schema where skip flag/value should be represented.
- `Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp` - CSV header/row serialization path where new telemetry field must be exported.
- `Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h` - Local telemetry writer interface.
- `Source/LOD/Private/Tests/EMRGameplayTelemetryTests.cpp` - Existing telemetry schema/serialization tests to extend for new field.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub-side cycle setup/selection flow after travel.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - Cross-travel run-state cache preserving cycle index/quota/nightshift index.

### Existing Patterns
- Server-authoritative progression is centralized in `UEMRRunRulesSubsystem`.
- NightShift completion currently increments NightShift index first, then only evaluates cycle success at end-of-cycle threshold.
- Telemetry record is built on server in `AEMRNightShiftGameMode`, then sent to clients and written to CSV by `UEMRGameplayTelemetrySubsystem`.
- Run state is mutated in GameState, cached in progression subsystem, then used across Hub/NightShift travel.

### Terminology
- `Cycle`: progression unit composed of multiple NightShifts.
- `NightShift`: one playable contract/run.
- `Quota`: revenue target to validate cycle success.
- `TotalRevenue`: team cumulative revenue used for quota checks.
- `Skipped NightShift`: one or more remaining shifts in a cycle bypassed because quota was already met.
- `Final mission`: terminal progression state unlocked after successful completion of last cycle.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRRunRulesSubsystem.h`
  - Keep public API stable (`HandleNightShiftCompletion` remains `EER_RunPhase`) to avoid broad caller churn.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp`
  - Add early-quota branch in `HandleNightShiftCompletion` so cycle evaluation runs immediately after any NightShift completion when quota is already reached.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
  - Extend telemetry builder signature to include skip context for the just-finished NightShift.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
  - Compute `bSkippedRemainingNightShiftsInCycle` before progression mutation, pass it into telemetry build, then call run-rules completion.
- `Source/LOD/Public/Telemetry/EMRGameplayTelemetryTypes.h`
  - Add telemetry field for skipped-nightshift indicator.
- `Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp`
  - Bump schema version and serialize new skip indicator column in header + row.
- `Source/LOD/Private/Tests/EMRGameplayTelemetryTests.cpp`
  - Extend schema and row-serialization tests for new telemetry column/value.
- `Source/LOD/Private/Tests/EMRCompleteGameFlowRunRulesTests.cpp`
  - Add/update deterministic run-rules test coverage for early quota completion before last shift.

### Data Structures

```cpp
// Source/LOD/Public/Telemetry/EMRGameplayTelemetryTypes.h
USTRUCT(BlueprintType)
struct FEMRNightShiftTelemetryRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="EMR|Telemetry")
    int32 NightShiftNumberInCycle = 0;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Telemetry")
    bool bSkippedRemainingNightShiftsInCycle = false;

    // existing fields...
};
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
FEMRNightShiftTelemetryRecord BuildNightShiftTelemetryRecord(bool bSkippedRemainingNightShiftsInCycle) const;
```

```cpp
// Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp
EER_RunPhase UEMRRunRulesSubsystem::HandleNightShiftCompletion(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return EER_RunPhase::RunFinished;
    }

    RunState->SetRunPhase(EER_RunPhase::InterNightShift);
    RunState->SetRemainingTimeInNightShift(0.f);

    const int32 NewNightShiftIndex = RunState->GetNightShiftIndexInCycle() + 1;
    RunState->SetNightShiftIndexInCycle(NewNightShiftIndex);

    const bool bReachedCycleQuota = RunState->GetTotalRevenue() >= RunState->GetCurrentCycleQuota();
    if (bReachedCycleQuota)
    {
        RunState->SetRunPhase(EER_RunPhase::EndOfCycle);
        EvaluateEndOfCycle(RunState);
        return RunState->GetRunPhase();
    }

    if (NewNightShiftIndex < NightShiftsPerCycle)
    {
        RunState->SetRunPhase(EER_RunPhase::Hub);
        return EER_RunPhase::Hub;
    }

    RunState->SetRunPhase(EER_RunPhase::EndOfCycle);
    EvaluateEndOfCycle(RunState);
    return RunState->GetRunPhase();
}
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp
void AEMRNightShiftGameMode::HandleNightShiftFinished()
{
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    UEMRRunRulesSubsystem* RunRules = GetRunRulesSubsystem();

    bool bSkippedRemainingNightShiftsInCycle = false;
    if (RunGS && RunRules)
    {
        const int32 CompletedNightShiftIndex = RunGS->GetNightShiftIndexInCycle() + 1;
        bSkippedRemainingNightShiftsInCycle =
            RunGS->GetTotalRevenue() >= RunGS->GetCurrentCycleQuota() &&
            CompletedNightShiftIndex < RunRules->GetNightShiftsPerCycle();
    }

    const FEMRNightShiftTelemetryRecord TelemetryRecord =
        BuildNightShiftTelemetryRecord(bSkippedRemainingNightShiftsInCycle);
    BroadcastNightShiftTelemetryToClients(TelemetryRecord);

    if (RunRules)
    {
        RunRules->HandleNightShiftCompletion(RunGS);
    }

    // existing flow...
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp
constexpr int32 TelemetrySchemaVersion = 3;

// Header addition
// "skipped_remaining_nightshifts_in_cycle"

// Row addition
Columns.Add(Record.bSkippedRemainingNightShiftsInCycle ? TEXT("1") : TEXT("0"));
```

### Implementation Steps
1. Update `UEMRRunRulesSubsystem::HandleNightShiftCompletion` with early-quota completion branch before the existing `NewNightShiftIndex < NightShiftsPerCycle` hub-return branch.
2. Extend telemetry payload (`FEMRNightShiftTelemetryRecord`) with `bSkippedRemainingNightShiftsInCycle`.
3. In `AEMRNightShiftGameMode::HandleNightShiftFinished`, compute skip flag before calling run-rules completion and pass it to `BuildNightShiftTelemetryRecord`.
4. Update telemetry schema serialization (`TelemetrySchemaVersion`, CSV header, CSV row) to include skip field.
5. Update automation tests:
   - Telemetry schema/row serialization assertions for new column.
   - Run-rules completion test path for early quota completion before last shift.
6. Verify compile/build.

### WorldEvents
- Publisher: `AEMRNightShiftGameMode`
  - Signal: `Client_ReceiveNightShiftTelemetry(const FEMRNightShiftTelemetryRecord&)`
  - Subscriber: `AEMRPlayerController` -> `UEMRGameplayTelemetrySubsystem::WriteNightShiftTelemetryLocal`
  - Authority: server publishes; clients consume.
- Publisher: `AEMRNightShiftGameState`
  - Signal: replicated `LastNightShiftTelemetryRecord` (`OnRep_LastNightShiftTelemetryRecord`)
  - Subscriber: local listeners via `OnNightShiftTelemetryPublished`
  - Authority: server mutates, clients observe replicated state.
- Publisher: `AEMRNightShiftGameState`
  - Signal: `SetRunPhase`/replicated phase change resulting from run-rules completion
  - Subscriber: Hub/NightShift UI systems and progression cache sync points.

### Critical Constraints
- All progression mutations remain server-authoritative (`HasAuthority()` paths only).
- No client-side cycle advancement logic.
- Keep existing gameplay framework ownership unchanged:
  - Rules in `UEMRRunRulesSubsystem`
  - NightShift orchestration in `AEMRNightShiftGameMode`
  - Replicated state in `AEMRNightShiftGameState`
- Telemetry field must be deterministic for the just-finished shift and computed before run-state mutation to next cycle.
- Do not regress current failure path (`RunFinished`) and final-mission unlock path.

### Edge Cases
- `TotalRevenue == CurrentCycleQuota` counts as success and can trigger early cycle completion.
- Quota reached on the nominal last NightShift should not mark skip flag true.
- Last cycle + quota reached before last shift must still unlock final mission immediately.
- If `RunRulesSubsystem` is unavailable in NightShift finish path, telemetry skip flag defaults to `false` and existing completion flow remains safe.
- Existing CSV files with older schema are backed up by current header-mismatch migration logic before writing schema v3.

### Acceptance Criteria
- Early quota after any completed NightShift transitions cycle immediately without requiring remaining shifts.
- Final mission unlocks immediately when last-cycle quota is met early.
- Telemetry record and CSV include `skipped_remaining_nightshifts_in_cycle` with `1` only when one or more shifts were skipped due to early quota completion.
- No regressions to run-failure behavior when quota is not reached.
- Multiplayer clients stay in sync with server progression state.

## Assumptions
- [x] `AEMRNightShiftGameMode::HandleNightShiftFinished` is authoritative and is the single source where end-of-shift telemetry is built before run-rules mutation (validated by prototype compile + call-path inspection).
- [x] Extending `FEMRNightShiftTelemetryRecord` and CSV schema/header/row is low-risk and compiles with current telemetry test harness (validated by prototype compile).
- [ ] Run-rules data (`NightShiftsPerCycle`) is always loaded before first real NightShift completion in production sessions; if not, default fallback values could affect skip-flag correctness.
- [ ] Automation run-rules tests can deterministically exercise `NightShiftsPerCycle > 1` without additional test-only hooks.

## Rejected Approaches

### Approach: Build telemetry only after `HandleNightShiftCompletion`
**Tried**: Considered moving telemetry creation to after run-rules progression mutation to avoid extra skip-context computation.  
**Failed because**: After progression, cycle index/quota/nightshift index may already represent the next cycle, which can corrupt telemetry attribution for the just-finished shift.  
**Lesson**: Telemetry for completed shift must be captured before progression mutation.

### Approach: Change `HandleNightShiftCompletion` to return a rich result struct
**Tried**: Prototype changed return type to a struct containing phase + skip metadata.  
**Failed because**: It increases API surface and test/callsite churn for a need that can be solved by local pre-completion computation in GameMode.  
**Lesson**: Keep run-rules public API stable; compute telemetry-only context near telemetry emission point.

## Prototype Validation

### Round 1
**Tested**: Prototype added early-quota branch in run-rules completion, telemetry skip flag in payload/CSV schema, and telemetry tests updates; compiled touched files using Rider `build_project`.  
**Worked**: Build completed successfully with prototype edits; no compile-time blockers found for early-cycle completion path or telemetry field threading.  
**Failed**: Rider environment reports limited diagnostics, so this phase did not provide deep compiler message detail or runtime PIE verification.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked on minimal-surface design: keep run-rules return type unchanged, compute telemetry skip flag pre-mutation in GameMode.

### Round 2
**Tested**: Alternative prototype changed `HandleNightShiftCompletion` return type to a structured result to carry skip metadata; updated tests/call sites and compile-checked.  
**Worked**: Build completed successfully, proving API-change approach is technically feasible.  
**Failed**: Approach adds unnecessary coupling/churn versus the minimal-surface design.  
**Wrong Assumptions**: Initial assumption that richer return type would meaningfully simplify downstream logic was invalidated.  
**Spec Changes**: Explicitly rejected return-type refactor and retained stable run-rules API design.

## Changelog
- `v0.1` (Design)
  - Captured finalized Requirements and Context Notes.
- `v0.2` (Architect Round 1)
  - Added complete Technical Specs, assumptions, rejected approaches, and first prototype validation.
- `v0.3` (Architect Round 2)
  - Validated and rejected rich-return API alternative; finalized minimal-surface implementation plan.
