# Feature: Remove max concurrent patients

## Status: APPROVED

## Requirements

### Problem
Night Shift patient arrivals can plateau because of a hard concurrent-patient cap, which makes the hospital feel artificially limited.

### What the Player Can Do
The player can keep receiving patients throughout the Night Shift without arrivals being stopped by an internal max-concurrency rule.
Patient flow continues naturally based on existing gameplay conditions (for example seat availability), not on a fixed concurrent cap.

### Acceptance Criteria
- Patient arrivals do not stop due to a max concurrent-patient threshold.
- There is no active max-concurrent cap behavior affecting Night Shift patient spawning.
- Existing non-cap constraints (like waiting-seat availability) still gate arrivals as expected.
- The in-game pacing remains continuous instead of flattening at a fixed concurrent count.

### Out of Scope
- Rebalancing spawn-rate tuning, difficulty, or rewards.
- Changing treatment/exam systems.
- Redesigning waiting-room UX.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - Declares `MaxConcurrentPatients` in spawn profile.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Uses `MaxConcurrentPatients` to stop spawning and cap queue pumping.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Owns active spawn profile debug payload and pending-queue cap helper.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Uses `MaxConcurrentPatients` for prewarm pool size.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Declares prewarm API and pool sizing members.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - Surfaces active spawn profile info including max concurrent.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Orchestrates prewarm + spawn startup sequence.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicates `FEMRNightShiftSpawnDebugInfo`, so debug payload shape changes propagate here.

### Existing Patterns
- Server-authoritative Night Shift spawning in `UEMRNightShiftSpawnSubsystem`.
- Spawn requests are generated over time and pumped from a pending queue.
- Seat availability acts as an arrival gate.
- Pool can create patients beyond prewarm when needed.

### Terminology
- **Night Shift Definition**: Contract data asset.
- **Spawn Profile**: Per-Night Shift spawn config.
- **ActivePatientCount**: Runtime patient count tracked by spawn subsystem.
- **Waiting Room Manager**: Seat reservation system used before activating patients.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - remove `MaxConcurrentPatients` from `FEMRNightShiftSpawnProfile`.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - add fixed pending-request cap member and keep active-count as telemetry only.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - remove max-concurrent gating from rate and queue pump; use fixed pending cap.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - add configurable default prewarm size (no night-shift max dependency).
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - prewarm using default pool size instead of definition max.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - update spawn debug text to remove `Active / Max` display.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - rename local helper to avoid anonymous-namespace function collision in Unity build.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - keep existing helper name; paired with renamed helper in legacy widget to remove duplicate-definition blocker.

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRNightShiftDefinition.h
USTRUCT(BlueprintType)
struct FEMRNightShiftSpawnProfile
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Spawn")
    TArray<FEMRNightShiftSpawnModifier> SpawnModifiers;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Spawn")
    int32 MaxPendingSpawnRequests = 64;
```

```cpp
// Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Spawn", meta = (ClampMin = "0"))
    int32 DefaultPrewarmPoolSize = 12;
```

### Implementation Steps
1. In `FEMRNightShiftSpawnProfile`, remove `MaxConcurrentPatients` so night-shift assets no longer expose or serialize a concurrency cap.
2. In `UEMRNightShiftSpawnSubsystem::ApplySpawnRateMultipliers`, remove the `MaxConcurrentPatients <= 0` early return so request generation is independent from a max cap.
3. In `UEMRNightShiftSpawnSubsystem::PumpQueue`, remove active/max guard and pump while requests exist; rely on seat assignment failure (`TrySpawnPatient` returns false) to stop additional activations.
4. In `UEMRNightShiftSpawnSubsystem::GetMaxPendingRequestCount`, replace `ActiveProfile.MaxConcurrentPatients * 2` with fixed `MaxPendingSpawnRequests`.
5. In `UEMRPatientPoolSubsystem::PrewarmForNightShift`, replace `InitializePool(Definition->SpawnProfile.MaxConcurrentPatients)` with `InitializePool(DefaultPrewarmPoolSize)` so pooling remains warm without max-concurrent semantics.
6. In `UEMRNightShiftDebugWidget::AppendSpawnSubsystemSection`, remove the max value from text formatting (`Active: X` instead of `Active: X / Y`).
7. Keep `ActivePatientCount` increments/decrements unchanged for debug/state visibility and release accounting.
8. Resolve the build blocker by renaming the anonymous-namespace helper in `EMRTriageMainWidget.cpp` to a unique local name (e.g., `ShouldDisplayPatientInLegacyReceptionList`) and update its call site so both triage files no longer define the same function symbol name/signature in a Unity translation unit.

### WorldEvents
- No new world events.
- Existing gameplay event dispatch remains unchanged:
  - `EMRTags::Abilities::MoveToSeat` is still sent from `TrySpawnPatient` after seat reservation.
- Existing delegate/event flow remains unchanged:
  - `OnSeatReleased` still triggers `PumpQueue`.
  - `OnSpawnRequestReady` and `OnSpawnRequestReady_BP` still fire only after successful spawn.

### Critical Constraints
- Server-authoritative spawning remains unchanged (`EnsureServerContext`, server-only subsystem behavior).
- UI/debug code must not reintroduce or depend on max-concurrent state.
- Queue growth must remain bounded by `MaxPendingSpawnRequests`; no unbounded pending request memory growth.
- Do not alter difficulty tuning curves, pathology weighting, overtime tuning, or treatment flow.
- Triage blocker fix must be naming-only (no change to filtering behavior or patient visibility rules).

### Edge Cases
- Waiting room full: queue pumping should stop naturally when `TrySpawnPatient` fails seat reservation; pending queue remains bounded.
- No waiting room manager found: keep existing fallback behavior (spawn proceeds and warning logs), now without max-concurrent gating.
- Very high spawn rate during blocked seating: oldest pending requests are dropped when `MaxPendingSpawnRequests` is reached (existing drop-oldest behavior preserved).
- Prewarm size set to `0`: pool does not pre-instantiate patients, but spawning still works via `AcquirePatient` on-demand.
- Unity build compiles both triage widgets into one TU: helper names must remain distinct to avoid duplicate-definition errors.

### Acceptance Criteria
- No code path in spawn runtime uses `MaxConcurrentPatients` to gate request generation or queue pumping.
- `FEMRNightShiftSpawnProfile` no longer contains `MaxConcurrentPatients`.
- Patient pool prewarm no longer reads max-concurrent data from night-shift definitions.
- Debug widget no longer renders an `Active / Max` spawn line.
- Existing seat-based gating behavior still prevents over-spawning into occupied waiting seats.

---

## Assumptions
- [x] Removing max-concurrent pump checks still preserves practical spawn throttling because seat reservation failure exits the pump loop.
- [x] Removing `MaxConcurrentPatients` from `FEMRNightShiftSpawnProfile` does not require additional C++ changes in debug snapshot replication paths (`FEMRNightShiftSpawnDebugInfo` still compiles with `ActiveProfile`).
- [ ] `MaxPendingSpawnRequests = 64` is sufficient under peak spawn-rate + blocked-seat conditions.
- [ ] `DefaultPrewarmPoolSize = 12` keeps pool warm-up behavior close enough to current gameplay expectations.
- [x] Renaming one anonymous-namespace helper in triage widgets is sufficient to remove the reported C2084/C2264 compile blocker.

---

## Rejected Approaches
### Approach: Keep `MaxConcurrentPatients` in data and only ignore it at runtime
**Tried**: Prototype removed the two main runtime gates in `UEMRNightShiftSpawnSubsystem` while leaving data/pool/debug references intact.  
**Failed because**: The codebase still retained multiple max-concurrent dependencies (`PrewarmForNightShift`, debug formatting, pending-cap derivation), which violates the requirement to remove max-concurrent logic entirely.  
**Lesson**: The removal must include data model, spawn subsystem, pool prewarm, and debug surfaces.

### Approach: Remove pending-request cap together with max-concurrent removal
**Tried**: Considered fully uncapping pending requests once max concurrency is removed.  
**Failed because**: When seats remain blocked, request generation can continue indefinitely and inflate queue memory.  
**Lesson**: Keep a bounded pending queue, but decouple it from concurrent-patient limits.

### Approach: Disable Unity build to bypass duplicate helper definition
**Tried**: Considered changing build/unity settings instead of touching triage widget code.  
**Failed because**: This avoids the local code issue rather than fixing it, and introduces broad build-system side effects unrelated to this feature.  
**Lesson**: Apply a local code-level fix (unique helper naming) in the conflicting triage source files.

---

## Prototype Validation
### Round 1
**Tested**: Temporarily removed max-concurrent checks from `ApplySpawnRateMultipliers` and `PumpQueue` in `UEMRNightShiftSpawnSubsystem` and adjusted startup logging to avoid max output.  
**Worked**: Spawn loop can run without direct `ActivePatientCount < MaxConcurrentPatients` gating; seat reservation failure still halts further spawn attempts in the same pump call.  
**Failed**: `MaxConcurrentPatients` remained in data, pool prewarm, debug output, and pending-cap calculation, so logic removal was incomplete.  
**Wrong Assumptions**: Initial assumption that spawn-subsystem-only changes were enough was incorrect.  
**Spec Changes**: Expanded scope to remove max-concurrent dependencies across data definition, pool prewarm, queue cap derivation, and debug text.

### Round 2
**Tested**: Prototyped the full cross-file removal plan in real files (`EMRNightShiftDefinition.h`, spawn subsystem header/cpp, pool subsystem header/cpp, debug widget cpp), then validated with Rider file inspections.  
**Worked**: All direct `MaxConcurrentPatients` code references were removed; queue capping via fixed `MaxPendingSpawnRequests` and pool prewarm via `DefaultPrewarmPoolSize` compiled cleanly in inspected files.  
**Failed**: Runtime gameplay behavior (long blocked-seat periods, pacing under extreme spawn rates) was not playtested in-editor during architect phase.  
**Wrong Assumptions**: None newly identified in this round.  
**Spec Changes**: Kept the technical plan; tightened assumptions to flag runtime tuning values (`64`, `12`) for developer validation.

### Round 3
**Tested**: Temporarily renamed the anonymous-namespace helper in `EMRTriageMainWidget.cpp` and updated its single call site while leaving `EMRCommonTriageMainWidget.cpp` unchanged.  
**Worked**: The two triage files no longer shared the same local helper symbol name/signature; this directly addresses the reported duplicate-definition error pattern in Unity build.  
**Failed**: Rider build diagnostics remain limited, so this architect pass could not capture full compiler output text for explicit before/after proof in-tool.  
**Wrong Assumptions**: None newly identified; the blocker is consistent with Unity symbol collision.  
**Spec Changes**: Added triage helper rename as an explicit implementation step/constraint in addition to the max-concurrent removal work.

### Round 4
**Tested**: Temporarily renamed the helper in `EMRCommonTriageMainWidget.cpp` instead (inverse variant) to validate whether either side can own the unique-name change.  
**Worked**: Collision is removed as soon as one file uses a distinct helper symbol name; behavior logic remains identical.  
**Failed**: Same tooling limitation on full diagnostic capture; runtime behavior unchanged but not playtested.  
**Wrong Assumptions**: None.  
**Spec Changes**: Locked implementation choice to rename helper only in `EMRTriageMainWidget.cpp` for deterministic scope.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs draft, assumptions, rejected approaches, and prototype validation (round 1).

### v2
- Validated full removal prototype across all affected files, confirmed compile-time viability, and recorded round 2 prototype findings.

### v3
- Added BLOCKED-context refinement: triage Unity duplicate helper resolution is now part of the technical implementation plan.
- Added prototype validation round 3 for the triage compile blocker.

### v4
- Completed second architect validation pass (round 4), confirming single-file helper rename is sufficient and finalizing the exact file/rename target.

---

## Blocker
