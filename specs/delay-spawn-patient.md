# Feature: Delay spawn patient

## Status: APPROVED

## Requirements

### Problem
At the start of a NightShift, patients can begin arriving immediately, which gives little or no setup time for players to prepare workstations and coordination. This creates early pressure before the run is actually established.

### What the Player Can Do
Players can start a NightShift and get a guaranteed preparation window before the first automatic patient arrival.
The length of that preparation window can be tuned per NightShift difficulty tier, so easier tiers can give more setup time and harder tiers can reduce it.

### Acceptance Criteria
- When a NightShift begins, no automatically generated patient is spawned before the configured initial delay elapses.
- The initial spawn delay is configurable by difficulty tier (`Calm`, `Standard`, `Intensifying`, `Critical`, `Catastrophic`).
- Different difficulty tiers can use different delay values.
- If a delay for a tier is set to `0`, first automatic spawn behavior is effectively immediate (no added wait).
- Once the first automatic spawn is allowed, ongoing automatic spawning behavior continues as usual for the rest of the NightShift.
- The delay is applied only at NightShift start (not as a recurring runtime reset mechanic).
- The behavior is authoritative and consistent for multiplayer sessions.

### Out of Scope
- Changes to any manual spawn request path.
- Changes to spawn-rate curves, patient composition, or ongoing spawn pacing after the first allowed automatic spawn.
- UI/UX additions (countdown widgets, new HUD prompts, etc.).
- Changes to non-NightShift game modes.
- Rework of treatment-delay systems (oxygen/IV) beyond reusing their tuning pattern as reference.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Starts runtime systems and triggers spawn subsystem start when NightShift begins.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Also starts/stops spawn subsystem on run-phase transitions and authority begin-play recovery paths.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Declares NightShift spawn lifecycle, queue generation, and debug surface where first-spawn delay behavior would be controlled.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Current spawn flow (start/reset/tick/generate/pump) and tuning refresh logic; currently no explicit initial delay gate.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Defines per-difficulty scalar map pattern used for gameplay tuning values.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Holds the `DifficultyTuning` soft reference used by runtime systems.
- `Source/LOD/Private/Subsystems/EMRSubsystemConfig.cpp` - Runtime loading/preload path for DifficultyTuning asset used by subsystems.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Example of per-difficulty delay retrieval from tuning at runtime.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Another existing pattern for per-difficulty completion-delay lookup and timer gating.

### Existing Patterns
- Difficulty-tier tuning is centralized in `UEMRDifficultyTuningData` using maps keyed by `EEMRNightShiftDifficultyTier`.
- Runtime systems read tuning through `UEMRSubsystemConfig` and cache/preload the data asset.
- NightShift spawning is server-authoritative in `UEMRNightShiftSpawnSubsystem` and driven in `Tick` via request generation accumulators and queue pumping.
- NightShift lifecycle can trigger spawn start from both GameMode startup flow and GameState phase/recovery flow.

### Terminology
- `NightShift`: active gameplay run in hospital map.
- `Difficulty tier`: `Calm`, `Standard`, `Intensifying`, `Critical`, `Catastrophic`.
- `DifficultyTuning`: primary data asset containing per-tier balancing values.
- `InNightShift`: authoritative run phase where spawn systems are active.
- `Automatic spawn request`: subsystem-generated request created by spawn accumulators/modifiers.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h`
  - Add a new per-difficulty scalar map and getter for initial automatic spawn delay.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h`
  - Add runtime state to gate automatic request generation until an initial delay expires.
  - Add private helper to compute/apply delay once per NightShift start context.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`
  - Implement delay lookup from difficulty tuning at start.
  - Apply time gate in `Tick` for automatic generators only (`GenerateBaseRequests` and `GenerateModifierRequests`).
  - Keep queue pumping and immediate/manual request path unchanged.

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRDifficultyTuningData.h
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetInitialAutomaticSpawnDelaySeconds(EEMRNightShiftDifficultyTier Difficulty) const;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap InitialAutomaticSpawnDelaySeconds;
```

```cpp
// Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h
private:
void RefreshInitialAutomaticSpawnDelay();

float InitialAutomaticSpawnDelayRemainingSeconds = 0.0f;
bool bInitialAutomaticSpawnDelayActive = false;

TWeakObjectPtr<const UEMRNightShiftDefinition> DelayAppliedDefinition;
int32 DelayAppliedCycleIndex = INDEX_NONE;
int32 DelayAppliedNightShiftIndex = INDEX_NONE;
```

```cpp
// Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp
void UEMRNightShiftSpawnSubsystem::Tick(float DeltaTime)
{
    // Existing authority and tuning refresh logic unchanged.

    // New: while active, consume delay time and block only automatic generators.
    if (bInitialAutomaticSpawnDelayActive)
    {
        InitialAutomaticSpawnDelayRemainingSeconds = FMath::Max(InitialAutomaticSpawnDelayRemainingSeconds - DeltaTime, 0.0f);
        if (InitialAutomaticSpawnDelayRemainingSeconds <= 0.0f)
        {
            bInitialAutomaticSpawnDelayActive = false;
        }
    }

    if (!bInitialAutomaticSpawnDelayActive)
    {
        GenerateBaseRequests(DeltaTime);
        GenerateModifierRequests(DeltaTime);
    }

    // Existing queue pump/immediate behavior remains.
    PumpQueue();
}
```

### Implementation Steps
1. Extend `UEMRDifficultyTuningData` with `InitialAutomaticSpawnDelaySeconds` mapped by `EEMRNightShiftDifficultyTier` and expose a pure getter.
2. In `UEMRNightShiftSpawnSubsystem`, add internal delay-state fields and helper method `RefreshInitialAutomaticSpawnDelay()`.
3. During `StartNightShiftSpawning`, after runtime reset/tuning refresh, resolve configured delay from current definition difficulty.
4. Apply delay only once for one NightShift start context (definition + cycle index + nightshift index), so runtime subsystem restarts in the same shift do not reintroduce the delay.
5. In `Tick`, decrement remaining delay and block only automatic generation methods while delay is active.
6. Keep `RequestImmediateSpawn` behavior and queue pumping unchanged so this feature does not alter manual/immediate path semantics.
7. Add log lines for delay activation/completion to support verification in existing NightShift spawn logs.

### WorldEvents
- No new WorldEvent contract is introduced.
- Existing spawn request publication remains unchanged:
  - Publisher: `UEMRNightShiftSpawnSubsystem`
  - Signals: `OnSpawnRequestReady()` and `OnSpawnRequestReady_BP`
  - Authority: server-side only spawning logic (`EnsureServerContext()`)
- New behavior is internal gating of automatic request generation before requests are enqueued.

### Critical Constraints
- Automatic spawn delay logic must remain server-authoritative.
- Delay must gate only automatic generators (`GenerateBaseRequests` and `GenerateModifierRequests`), not immediate/manual request path.
- Delay must apply only at NightShift start, not every runtime restart in the same active shift.
- Existing spawn multipliers and special-event multipliers must remain unchanged after delay expires.
- Do not require UI changes or client-authored state.

### Edge Cases
- Difficulty tuning asset missing/not yet loaded at start: default delay is treated as `0.0f` and spawn remains functional.
- Difficulty tier entry missing in map: getter fallback is `0.0f`.
- Delay configured negative in data: clamp to `0.0f` before use.
- Subsystem restart during same shift: delay must not reapply (context key check).
- Immediate/manual request during delay window: request behavior remains unchanged by this feature.

### Acceptance Criteria
- Automatic patient requests are not generated until configured delay elapses at NightShift start.
- Per-tier values from `DifficultyTuning` control delay duration.
- Delay of `0` results in unchanged immediate automatic generation behavior.
- After delay, ongoing automatic spawn flow matches current system behavior.
- No regression in server-authoritative spawn ownership.

## Assumptions
- [x] `UEMRNightShiftSpawnSubsystem::StartNightShiftSpawning` executes in server context (validated by existing guard and prototype compile path).
- [x] `AEMRNightShiftGameState` provides stable `CycleIndex`/`NightShiftIndexInCycle` during one active shift and can be used as a context key.
- [ ] No gameplay path intentionally relies on immediate/manual spawn requests during the startup window.
- [x] Adding one new scalar map in `UEMRDifficultyTuningData` follows existing tuning-asset extension pattern.

## Rejected Approaches

### Approach: Block `PumpQueue()` during startup delay
**Tried**: Prototype considered blocking queue pumping entirely while delay is active.
**Failed because**: It would also delay non-automatic/immediate requests and alter existing queue semantics.
**Lesson**: Gate request generation, not queue consumption, to keep behavior scoped.

### Approach: Put delay setting on `UEMRNightShiftDefinition`
**Tried**: Considered adding per-definition delay directly to the NightShift asset.
**Failed because**: Requirement explicitly asks for per-difficulty tuning in `DifficultyTuning`, and codebase pattern centralizes coarse difficulty scalars there.
**Lesson**: Keep coarse balancing values in `UEMRDifficultyTuningData`.

### Approach: Extend replicated spawn debug payload for delay state
**Tried**: Prototype variant added delay fields into `FEMRNightShiftSpawnDebugInfo`.
**Failed because**: It expands replicated debug payload for a feature that does not require new client-visible debug data.
**Lesson**: Keep implementation surface minimal unless debugging requirements explicitly demand new replicated fields.

## Prototype Validation

### Round 1
**Tested**: Added per-tier initial delay map in `DifficultyTuning`; added spawn-subsystem automatic-delay gate with NightShift context key; compile-validated touched files.
**Worked**: Prototype compiled successfully via Rider `build_project` on touched files; gating approach cleanly isolates automatic generators.
**Failed**: No runtime PIE verification executed in this phase.
**Wrong Assumptions**: Assumed `specs/README.md` existed; repository has no such file.
**Spec Changes**: Anchored spec format to existing `specs/*.md` conventions and kept manual/immediate spawn path explicitly unchanged.

### Round 2
**Tested**: Re-prototyped with minimal scope (no debug-struct expansion), keeping changes strictly to `DifficultyTuning` and spawn-subsystem runtime gating.
**Worked**: Prototype compiled successfully via Rider `build_project`; confirmed the core implementation does not require debug payload or extra framework file changes.
**Failed**: No runtime PIE verification executed in this phase.
**Wrong Assumptions**: None newly identified in this round.
**Spec Changes**: Narrowed implementation scope to avoid replicated debug-structure growth.

## Changelog
- `v0.1` (Architect Round 1)
  - Added full Technical Specs sections.
  - Added assumptions, rejected approaches, and first prototype validation results.
- `v0.2` (Architect Round 2)
  - Validated minimal-surface variant through second prototype compile.
  - Documented and rejected debug-payload expansion approach.
  - Finalized implementation scope to three C++ files.
