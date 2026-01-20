# Feature: Log world widget trace details

## Status: APPROVED

## Requirements

### Problem
Current confirm-input logs show the world widget trace misses entirely. We need deeper trace diagnostics and widget component state logs to see why hits are not occurring.

### What the Player Can Do
- When the player presses Confirm, logs show trace start/end and all hit components (including non‑widgets).
- When the slider widget refreshes, logs show its world location, bounds, visibility, and collision state/response.

### Acceptance Criteria
- `TryHandleWorldWidgetClick` logs trace start/end and every hit component name + distance.
- `RefreshSliderWidget` logs widget world location, bounds extent, visibility, collision enabled, and visibility‑channel response.
- Logs are emitted when probe locks and when confirm is pressed.

### Out of Scope
- Fixing the click behavior (logging only).

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - world widget trace and confirm input logging.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - slider widget refresh / collision toggling.

### Existing Patterns
- `[WorldWidgetClick]` logs in `TryHandleWorldWidgetClick`.
- `[UltrasoundPhase2]` logs in ultrasound widget refresh.

### Terminology
- “TraceStart/TraceEnd” = line trace endpoints for world widget interaction.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Add trace start/end and per‑hit component logging.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Add slider widget world state logging after refresh.

### Data Structures
- None.

### Implementation Steps
1. In `AEMRPlayerCharacter::TryHandleWorldWidgetClick`:
   - Log `TraceStart` and `TraceEnd` vectors.
   - After line trace, log `bHit` and `HitResults.Num()`.
   - For each `HitResult`, log component name, actor name, distance, and whether the component is a `UWidgetComponent`.
2. In `AEMRUltrasoundMachine::RefreshSliderWidget`:
   - After `InitWidget()` and visibility/collision setup, log:
     - World location of `SliderWidgetComponent`.
     - Component bounds (origin and box extent).
     - `GetVisibleFlag()` and `IsVisible()` (if available) or `GetHiddenInGame()`.
     - `GetCollisionEnabled()` and response to `ECC_Visibility`.

### WorldEvents
- None. Logging only.

### Critical Constraints
- Do not change gameplay behavior.
- Logs should run only on Confirm input and widget refresh (no per‑tick spam).

### Edge Cases
- Trace hits only non‑widget components (should still log them).
- Widget component exists but `GetUserWidgetObject()` is null (log should still show component state).

### Acceptance Criteria
- Trace logs show start/end and all hit components.
- Widget refresh logs show world location, bounds, visibility, and collision state/response.

---

## Assumptions
- [x] `TryHandleWorldWidgetClick` is the sole path for world widget confirm clicks.
- [ ] Logging component bounds and collision response is acceptable for debugging.

---

## Rejected Approaches

### Approach: Draw debug lines only
**Tried**: Considered `DrawDebugLine` without logging hit details.  
**Failed because**: We need explicit component and collision info in logs.  
**Lesson**: Logs provide persistent evidence without requiring visual capture.

---

## Prototype Validation

### Round 1
**Tested**: Temporary logs for trace start/end and hit count in `TryHandleWorldWidgetClick`.  
**Worked**: Confirmed trace parameters can be logged without side effects.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None; prototype removed after validation.

---

## Changelog

### v0
- Added Technical Specs for trace and widget state logging.

---

## Blocker
