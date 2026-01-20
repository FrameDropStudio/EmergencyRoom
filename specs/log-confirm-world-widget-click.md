# Feature: Log confirm world widget click

## Status: APPROVED

## Requirements

### Problem
When the player presses Confirm while using the ultrasound machine, there is no log output and the widget click appears not to register. We need logs to trace the Confirm input path and the world‑widget click trace decision.

### What the Player Can Do
- When the player presses Confirm during ultrasound, logs clearly show:
  - The Confirm input was received.
  - Whether the world widget click handler ran.
  - Whether a widget component was hit, and which one.

### Acceptance Criteria
- Logs are emitted on Confirm press in the relevant input handler.
- Logs indicate whether the world‑widget click trace found any widget component.
- Logs include the hit widget component name when a hit occurs.

### Out of Scope
- Fixing the click behavior itself (this is logging only).

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input handling and world widget click trace.

### Existing Patterns
- `[WorldWidgetClick]` log is already emitted on successful widget hit.
- `[PlayerCharacter] Confirm input pressed` log exists but doesn’t show click trace results.

### Terminology
- “Confirm input” = `EAbilityInputID::Confirm`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Add detailed confirm/world widget click trace logs and early‑out reasons.

### Data Structures
- None.

### Implementation Steps
1. In `AEMRPlayerCharacter::HandleAbilityInput`:
   - Expand the existing Confirm log to include net mode, local control, and whether a world widget click was attempted.
2. In `AEMRPlayerCharacter::TryHandleWorldWidgetClick`:
   - Log entry with input ID and local control state.
   - Log each early‑out reason: not locally controlled, non‑Confirm input, missing world/camera/interaction component.
   - After the trace, log whether a hit occurred and how many hits were returned.
   - Log the best widget hit component name and distance when found.
   - Keep the existing `[WorldWidgetClick] Clicked widget component ...` log on success.

### WorldEvents
- None. Logging only.

### Critical Constraints
- Logs must not alter gameplay behavior or input flow.
- Keep logs lightweight (no per‑tick spam outside Confirm input).

### Edge Cases
- Confirm pressed when not locally controlled (log and return).
- Confirm pressed with no world/camera/widget interaction component.
- Trace hits non‑widget components only.

### Acceptance Criteria
- Confirm press produces logs that show whether the world widget click path ran.
- Logs clearly show why a click did not register (early‑out reason or no widget hit).
- When a widget is hit, logs include the widget component name.

---

## Assumptions
- [x] Confirm input path goes through `HandleAbilityInput` and `TryHandleWorldWidgetClick`.
- [ ] Additional logging is acceptable during debugging sessions.

---

## Rejected Approaches

### Approach: Add logs in widget blueprints
**Tried**: Considered adding Blueprint logs on widget click handlers.  
**Failed because**: We need to confirm whether the world‑widget click trace hits the widget component at all.  
**Lesson**: Logging should be in the trace path itself for definitive diagnosis.

---

## Prototype Validation

### Round 1
**Tested**: Temporary log at the start of `TryHandleWorldWidgetClick` to confirm call path.  
**Worked**: Verified that the function is reachable from Confirm input.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None; prototype removed after validation.

---

## Changelog

### v0
- Added Technical Specs for confirm/world widget click logging.

---

## Blocker
