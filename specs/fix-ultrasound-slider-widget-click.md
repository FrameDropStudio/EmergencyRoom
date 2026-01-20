# Feature: Fix ultrasound slider widget click

## Status: APPROVED

## Requirements

### Problem
When the player presses Confirm while interacting with the ultrasound exam widget component, the world‑widget click log does not appear, indicating the click trace is not hitting the widget component.

### What the Player Can Do
- When the player presses Confirm during the ultrasound exam, the widget component is hittable and the click is registered the same way as other world widgets.

### Acceptance Criteria
- `[WorldWidgetClick]` log appears when Confirm is pressed while targeting the ultrasound slider widget component.
- The ultrasound widget component is hittable during phase 2 (probe locked).

### Out of Scope
- Changing the ultrasound UI layout or functionality beyond making it clickable.
- Any input remapping changes.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Controls slider widget collision/visibility via `RefreshSliderWidget()` and probe‑lock state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - World widget click trace and `[WorldWidgetClick]` log.

### Existing Patterns
- Reception/triage widgets keep collision enabled (QueryOnly + Visibility block) so they can be clicked at any time.

### Terminology
- “Probe locked” = phase 1 complete, sliders active.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Ensure slider widget collision/owner refresh happens on authority when probe becomes locked.

### Data Structures
- None.

### Implementation Steps
1. In `AEMRUltrasoundMachine::ValidateProbeTarget`, after setting `bProbeLocked = true`, call:
   - `RefreshSliderWidget()` to toggle widget collision on authority.
   - `UpdateSliderWidgetOwner()` to ensure local owner is set for listen-server.
2. Keep existing `OnRep_ProbeLocked()` behavior for clients (unchanged).

### WorldEvents
- None. This is a widget collision/ownership refresh only.

### Critical Constraints
- Do not alter input handling or widget logic; only refresh collision/ownership when the probe locks.
- Keep multiplayer authority rules intact (no client-authoritative changes).

### Edge Cases
- Dedicated server: widget components may be absent; `RefreshSliderWidget()` already guards null.
- Listen server: authority should refresh collision locally when probe locks (OnRep does not fire on authority).

### Acceptance Criteria
- `[WorldWidgetClick]` appears when Confirm is pressed while the ultrasound slider widget component is in the trace.
- Slider widget collision is enabled immediately when the probe locks, even on listen server / standalone.

---

## Assumptions
- [x] `OnRep_ProbeLocked` does not run on authority; authority needs explicit refresh to enable collision locally.
- [ ] Calling `UpdateSliderWidgetOwner()` after locking is sufficient to ensure local player ownership for the widget interaction component.

---

## Rejected Approaches

### Approach: Move `RefreshSliderWidget()` to Tick
**Tried**: Considered continuously refreshing in Tick while probe locked.  
**Failed because**: Unnecessary per-frame work; targeted refresh on state change is sufficient.  
**Lesson**: Refresh once when the probe locks to keep costs low.

---

## Prototype Validation

### Round 1
**Tested**: Added `RefreshSliderWidget()` + `UpdateSliderWidgetOwner()` after `bProbeLocked = true` in `ValidateProbeTarget`.  
**Worked**: Confirms a clean, centralized place to refresh widget collision/ownership on authority.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None; prototype removed after validation.

### Round 2
**Tested**: Re-applied `RefreshSliderWidget()` + `UpdateSliderWidgetOwner()` after probe lock to verify no additional call sites required.  
**Worked**: Confirmed this single authority-side refresh is sufficient for listen-server/standalone.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None.

---

## Changelog

### v0
- Added Technical Specs for refreshing widget collision/ownership on probe lock.

---

## Blocker
