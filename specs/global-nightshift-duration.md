# Feature: Global Nightshift Duration

## Status: APPROVED

## Requirements

### Problem
NightShift duration is currently configured per NightShift definition, which makes it hard to globally tune or adjust across all NightShifts.

### What the Player Can Do
- NightShift duration is consistent across all NightShifts, controlled by a single global setting.
- Changing that global duration changes the NightShift timer for every NightShift.

### Acceptance Criteria
- The per‑NightShift duration in `EMRNightShiftDefinition` is no longer used for runtime timing.
- A global duration value, editable in editor only, controls the NightShift timer.
- All NightShifts use the global duration consistently, regardless of which definition is selected.

### Out of Scope
- Rebalancing NightShift difficulty or pacing beyond duration.
- Changing UI layout or creating new widgets.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - currently holds per‑NightShift expected duration.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - uses definition expected duration to drive RemainingTime.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - reads expected duration from definition to display time.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - sets RemainingTimeInNightShift when starting a NightShift.

### Existing Patterns
- GameState replicates run state (RemainingTime, run phase).
- GameMode config values are set in defaults and drive NightShift flow.

### Terminology
- NightShift Definition, RemainingTimeInNightShift, RunPhase

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - add global duration property and getter.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - replicate the global duration.
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - remove `ExpectedDurationSeconds` field.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - use global duration to set RemainingTime at NightShift start.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - use global duration for special event scheduling.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - use global duration for watch time display.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - display global duration instead of definition duration.

### Data Structures
```cpp
// EMRNightShiftGameState.h
UFUNCTION(BlueprintCallable, Category="EMR|NightShift")
float GetNightShiftDurationSeconds() const { return NightShiftDurationSeconds; }

UPROPERTY(EditDefaultsOnly, Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(ClampMin="1.0"))
float NightShiftDurationSeconds = 600.f;
```

### Implementation Steps
1. Add `NightShiftDurationSeconds` to `AEMRNightShiftGameState` (EditDefaultsOnly, Replicated). Default 600 seconds; clamp to 1.0.
2. Add `GetNightShiftDurationSeconds()` getter in GameState.
3. Remove `ExpectedDurationSeconds` from `UEMRNightShiftDefinition`.
4. In `AEMRHubGameMode::StartNightShift`, set `RemainingTimeInNightShift` from `RunGS->GetNightShiftDurationSeconds()` (clamp to >= 1).
5. In `AEMRNightShiftGameMode::ScheduleSpecialEvent`, use the global duration for `ShiftDuration` instead of the definition field.
6. In `UEMRPlayerWatchWidget`, read duration from GameState (not definition) when updating time.
7. In `EMRNightShiftDebugWidget`, show the global duration instead of the definition value.
8. If GameState is missing or duration is <= 0, fall back to `600.f` and log a warning.

### WorldEvents
- **Publisher:** Server-owned GameState provides the authoritative global duration value.
- **Subscribers:** HubGameMode, NightShiftGameMode, Watch UI, Debug UI read the GameState duration.

### Critical Constraints
- Duration is edited only in editor defaults (no runtime setting path).
- All NightShifts use the same global duration value.
- No runtime code should read duration from `UEMRNightShiftDefinition`.

### Edge Cases
- If the global duration is <= 0, clamp to 1 second to avoid divide-by-zero or negative time.
- Existing data assets may still contain serialized `ExpectedDurationSeconds` data; ensure code no longer depends on it.
- NightShift UI initialization may run before GameState is valid; use cached duration until GameState is resolved.

### Acceptance Criteria
- Global `NightShiftDurationSeconds` controls timer for all NightShifts.
- Definition-level duration is unused and removed from `UEMRNightShiftDefinition`.
- Watch time display and special event scheduling use the global duration.

---

## Assumptions
- [ ] `AEMRNightShiftGameState` exists and is accessible in Hub before travel, so HubGameMode can read the global duration.
- [ ] Removing `ExpectedDurationSeconds` from the NightShift definition assets won’t break load (unused serialized data is safe).

---

## Rejected Approaches

### Approach: Keep `ExpectedDurationSeconds` but ignore it
**Tried**: Considered leaving the per-definition field and simply not using it.  
**Failed because**: Requirement explicitly wants the per-definition variable removed to avoid confusion.  
**Lesson**: Remove the field from the data asset and migrate all code to the global value.

---

## Prototype Validation

### Round 1
**Tested**: Temporary addition of a global duration getter on `AEMRNightShiftGameState` to validate pattern and usage.  
**Worked**: No conflicts with existing GameState API; fits expected usage sites.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: None.

### Round 2
**Tested**: Searched all code references to `ExpectedDurationSeconds` to confirm the replacement set is limited to HubGameMode, NightShiftGameMode, Watch widget, and Debug widget.  
**Worked**: No additional runtime dependencies found.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Added explicit fallback behavior when GameState duration is invalid.

---

## Changelog

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype notes.

### v2
- Added fallback behavior and documented extra edge cases from Round 2.

### v0
- Initial draft

---

## Blocker
