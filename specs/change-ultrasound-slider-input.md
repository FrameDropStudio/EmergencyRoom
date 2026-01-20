# Feature: Change ultrasound slider input

## Status: APPROVED

## Requirements

### Problem
When the ultrasound probe is locked (phase 2), the player should adjust sliders with W/S without accidentally moving the probe, and slider input should only apply during phase 2.

### What the Player Can Do
- While the probe is locked, the player can use W to increase slider values and S to decrease them.
- While the probe is locked, W/S no longer move the probe.
- If the probe is not locked, slider adjustment input is ignored.

### Acceptance Criteria
- A BlueprintPure getter exposes whether the probe is locked.
- Slider adjust input is ignored unless the probe is locked.
- W/S probe movement does not occur during phase 2 (probe locked).

### Out of Scope
- Input asset changes (key bindings, IMC updates).
- Any gameplay behavior changes outside ultrasound phase 2 input gating.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Add `IsProbeLocked()` inline getter.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Gate slider adjust input and W/S probe movement.

### Existing Patterns
- Ultrasound input handling is already routed through `AEMRPlayerCharacter` handlers and server RPCs.

### Terminology
- "Probe locked" = phase 1 completed; phase 2 is active.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Add `IsProbeLocked()` BlueprintPure inline getter.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Gate slider adjust input and disable probe W/S movement during phase 2.

### Data Structures
```cpp
UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
bool IsProbeLocked() const { return bProbeLocked; }
```

### Implementation Steps
1. In `AEMRUltrasoundMachine` public section, add `IsProbeLocked()` BlueprintPure inline getter returning `bProbeLocked`.
2. In `AEMRPlayerCharacter::HandleUltrasoundAdjustInputTriggered`, early-out by calling `ResetUltrasoundAdjustInput()` if:
   - no active ultrasound machine, or
   - active machine is present but `!IsProbeLocked()`.
3. In `AEMRPlayerCharacter::HandleUltrasoundMoveForwardStarted/Completed` and `HandleUltrasoundMoveBackwardStarted/Completed`:
   - If an active ultrasound machine exists and `IsProbeLocked()` returns true, return immediately (do not update move axis).

### WorldEvents
- None. Input gating only.

### Critical Constraints
- Do not change input assets; only code gating.
- W/S must not move the probe during phase 2.
- Slider adjust input must only be accepted when probe is locked.

### Edge Cases
- Active ultrasound machine is null: ignore slider adjust input and ensure axis resets.
- Probe lock state changes mid-input: handlers should respect `IsProbeLocked()` each trigger.

### Acceptance Criteria
- `IsProbeLocked()` exists and is BlueprintPure.
- `HandleUltrasoundAdjustInputTriggered` ignores input unless probe is locked.
- W/S probe movement handlers early-out when probe is locked.

---

## Assumptions
- [x] `bProbeLocked` reflects the phase transition and is safe to expose via a BlueprintPure getter.
- [ ] Gating W/S in move handlers is sufficient to prevent probe movement during phase 2.

---

## Rejected Approaches

### Approach: Gate slider input on server only
**Tried**: Considered only server-side gating via `SetSliderAdjustInput`.  
**Failed because**: Requirement is to ignore input locally and prevent probe movement via W/S when locked.  
**Lesson**: Input gating needs to happen at the client input handlers.

---

## Prototype Validation

### Round 1
**Tested**: Temporary `IsProbeLocked()` getter and input gating in `EMRPlayerCharacter` handlers.  
**Worked**: Confirmed call sites compile with the new getter and gate logic is straightforward.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: Added explicit early-out locations for W/S handlers and adjust input gating.

### Round 2
**Tested**: Re-applied getter + gating to re-validate placement in move and adjust handlers.  
**Worked**: Confirmed no additional call sites needed beyond the specified handlers.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None.

---

## Changelog

### v0
- Added Technical Specs for probe-locked gating of W/S and slider adjust input.

---

## Blocker
