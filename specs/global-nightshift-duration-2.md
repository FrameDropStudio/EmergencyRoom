# Feature: Global Nightshift Duration 2

## Status: APPROVED

## Requirements

### Problem
NightShift duration is currently stored on NightShift GameState, which is not available in Hub when the duration is chosen, so the value doesn’t propagate correctly.

### What the Player Can Do
- NightShift duration is controlled globally from `EMRRunRulesData`.
- Changing the duration in `EMRRunRulesData` affects all NightShifts consistently.

### Acceptance Criteria
- The NightShift duration value is removed from NightShift GameState.
- A single duration value in `EMRRunRulesData` drives NightShift timing everywhere it’s needed (Hub start, NightShift runtime, watch display, and special-event scheduling).
- All NightShifts use the same global duration.

### Out of Scope
- Any other RunRules changes beyond the duration value.
- UI redesigns.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRRunRulesData.h` / `.cpp` - run rules data asset (new global duration lives here).
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - sets RemainingTime at NightShift start.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - uses duration for special event scheduling.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - uses duration for watch time display.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - shows duration.

### Existing Patterns
- RunRules data asset provides global run parameters.
- Hub GameMode reads run rules for setup.

### Terminology
- RunRules, NightShift duration, RemainingTimeInNightShift

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRRunRulesData.h` - add global duration property.
- `Source/LOD/Private/Data/EMRRunRulesData.cpp` - no logic change (asset type only).
- `Source/LOD/Public/Subsystems/EMRRunRulesSubsystem.h` - add cached duration + getter.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - load duration from RunRulesData and log it.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - remove duration property + getter.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - remove replication for duration.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - use RunRules duration when starting NightShift.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - use RunRules duration for special-event scheduling.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - use RunRules duration for watch time display.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - display RunRules duration.

### Data Structures
```cpp
// EMRRunRulesData.h
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|RunRules", meta=(ClampMin="1.0"))
float NightShiftDurationSeconds = 600.f;
```

```cpp
// EMRRunRulesSubsystem.h
float GetNightShiftDurationSeconds() const { return NightShiftDurationSeconds; }

UPROPERTY(VisibleDefaultsOnly, Category="EMR|Config")
mutable float NightShiftDurationSeconds = 600.f;
```

### Implementation Steps
1. Add `NightShiftDurationSeconds` to `UEMRRunRulesData` (EditDefaultsOnly, ClampMin=1.0).
2. In `UEMRRunRulesSubsystem::ApplyRunRulesData`, read and clamp the duration into a cached `NightShiftDurationSeconds` field and log it.
3. Expose `GetNightShiftDurationSeconds()` on `UEMRRunRulesSubsystem`.
4. Remove `NightShiftDurationSeconds` from `AEMRNightShiftGameState` (property + getter + replication).
5. In `AEMRHubGameMode::StartNightShift`, set `RemainingTimeInNightShift` to the RunRules duration (fallback to 600 if subsystem missing).
6. In `AEMRNightShiftGameMode::ScheduleSpecialEvent`, use RunRules duration for `ShiftDuration`.
7. In `UEMRPlayerWatchWidget`, use RunRules duration when updating watch time (fallback to 600 if subsystem missing).
8. In `UEMRNightShiftDebugWidget`, show RunRules duration instead of a definition/GameState value.

### WorldEvents
- **Publisher:** `UEMRRunRulesSubsystem` (GameInstance) caches the duration from `UEMRRunRulesData`.
- **Subscribers:** HubGameMode, NightShiftGameMode, Watch UI, Debug UI read from RunRulesSubsystem.

### Critical Constraints
- Duration is editor-only via `EMRRunRulesData`.
- All NightShifts use the same duration.
- No runtime usage of duration on `AEMRNightShiftGameState`.

### Edge Cases
- RunRules data may not be loaded when queried: use fallback value and log.
- Watch UI may initialize before RunRulesSubsystem is ready: use cached duration until it resolves.
- Duration <= 0: clamp to 1.0 to avoid division issues.

### Acceptance Criteria
- Global duration in `EMRRunRulesData` drives NightShift timing across Hub start, watch display, and special-event scheduling.
- `AEMRNightShiftGameState` no longer contains duration state.

---

## Assumptions
- [ ] `UEMRRunRulesSubsystem` is available on client and server when watch/debug UI queries duration.
- [ ] Existing RunRules data assets can be updated to include the new duration field without migration issues.

---

## Rejected Approaches

### Approach: Keep duration in NightShift GameState and set it from Hub
**Tried**: Considered writing the duration into NightShift GameState before travel.  
**Failed because**: Requirement explicitly says remove it from NightShift GameState.  
**Lesson**: Single source of truth must be RunRulesData.

---

## Prototype Validation

### Round 1
**Tested**: Searched for all `NightShiftDurationSeconds` usage points to ensure they can be replaced by RunRulesSubsystem access.  
**Worked**: All call sites are in Hub/NightShift GameModes and UI widgets.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Added explicit fallbacks when RunRulesSubsystem is missing.

---

## Changelog

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype notes.

### v0
- Initial draft

---

## Blocker
This change depends on cleaning up in-progress work from the previous feature `global-nightshift-duration`. That feature added `NightShiftDurationSeconds` to `AEMRNightShiftGameState` and repointed several call sites to it. Those edits are already applied in this workspace, so I must remove/replace them as part of this feature to avoid conflicting sources of truth. If you want me to proceed, confirm that I should override the previous duration work and make RunRulesData the only source of truth.
