# Feature: Improving ultrasond exam

## Status: APPROVED

## Requirements

### Problem
The ultrasound sliders always start at the same baseline, so solving the noise is predictable and feels less like tuning. The player should have a more varied starting state while keeping a clear, fair path to fully removing noise.

### What the Player Can Do
- When a patient is assigned to the ultrasound machine, the three sliders appear at random starting values.
- When the exam advances to a new pathology, the sliders are randomized again.
- The player adjusts each slider to find its correct target value.
- Each slider reaching its target removes roughly one third of the total noise.
- When all three sliders are at their targets, the noise is fully removed and the exam can finish as normal.

### Acceptance Criteria
- On patient assignment and on pathology advance, all three sliders start at random values within the allowed range.
- Target values are also randomized and are not within a small tolerance of the starting values (no free progress). The minimum distance between start and target is 0.2 * (SliderMaxValue - SliderMinValue).
- The system sets a target value per slider so that each slider's adjustment contributes an equal share (one third) toward removing the total noise.
- Reaching a single slider's target visibly reduces the noise by about one third of its starting amount.
- The overall noise amount always starts at 1.0.
- When all three sliders are at target, the noise amount is 0 and existing completion flow works.

### Out of Scope
- Changes to probe movement, targeting, or completion cues.
- New UI elements or slider interaction controls.
- Changes to pathology selection logic beyond slider setup.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp - Slider targets/currents are set when patient assignment changes and when advancing pathologies; noise is computed here.
- Source/LOD/Public/Interaction/EMRUltrasoundMachine.h - Slider state is replicated and exposed to UI; min/max/tolerance live here.
- Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp - UI reads current slider values from the machine.
- Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h - Widget bindings for the three sliders.
- Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp - Player input routes slider adjustments to the machine.

### Existing Patterns
- Slider targets/currents are stored in SliderTargets and SliderCurrents and replicated with OnRep_Sliders.
- Noise amount is derived from the average absolute distance between current and target values (ComputeSliderNoise()).
- Slider values are set/reset in Tick() when the assigned patient changes, and in ResetExamForNextPathology().

### Terminology
- SliderCurrents = current slider values shown to the player.
- SliderTargets = hidden correct values used to compute noise.
- NoiseAmount = material parameter driven by slider error.

---

## Technical Specs

### Affected Files
- Source/LOD/Public/Interaction/EMRUltrasoundMachine.h - add min distance config, new slider start/delta state, helper declarations.
- Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp - implement slider randomization helper, update assignment/pathology init, update ComputeSliderNoise, reset new state when clearing exam.

### Data Structures
```cpp
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Sliders", meta = (ClampMin = "0.0", ClampMax = "1.0"))
float SliderTargetMinDistanceFactor = 0.2f;

void RandomizeSliderValues();
float GetMinSliderTargetDistance() const;
float PickRandomSliderTarget(float StartValue) const;

FVector SliderStartValues = FVector::ZeroVector;
FVector SliderInitialDeltas = FVector::ZeroVector;
```

### Implementation Steps
1. Add SliderTargetMinDistanceFactor to EMRUltrasoundMachine (default 0.2) to scale minimum start->target distance by slider range; clamp factor to 0..1 when computing.
2. Add SliderStartValues and SliderInitialDeltas as private state; clear them in ResetExamState when the exam is reset.
3. Implement RandomizeSliderValues() to:
   - Randomize SliderStartValues within [SliderMinValue, SliderMaxValue] and set SliderCurrents to the same.
   - Pick per-slider targets with |target - start| >= SliderTargetMinDistanceFactor * range.
   - Store SliderInitialDeltas = abs(target - start) for each slider.
   - Set SliderNoiseAmount = 1.0f and bSliderNoiseSmoothingActive = false.
4. Replace the slider init blocks in the patient-assigned Tick() path and ResetExamForNextPathology() with RandomizeSliderValues().
5. Update ComputeSliderNoise() to compute average normalized error per slider:
   - error_i = clamp(abs(current - target) / max(initialDelta_i, KINDA_SMALL_NUMBER), 0..1)
   - noise = (error_1 + error_2 + error_3) / 3.
6. Keep TryCompleteExam and slider locking logic unchanged; completion still depends on SliderCurrents vs SliderTargets within SliderTolerance.

### WorldEvents
- No new world events. Existing ultrasound completion gameplay event stays unchanged.

### Critical Constraints
- Only the server mutates SliderCurrents/Targets/Noise; clients only read replicated values.
- Minimum target distance must be based on SliderMaxValue - SliderMinValue.
- SliderNoiseAmount must start at 1.0 when sliders are randomized.
- Randomization must run on patient assignment and on pathology advance.

### Edge Cases
- If SliderMaxValue <= SliderMinValue, fall back to sane defaults and avoid division by zero in ComputeSliderNoise().
- If the start value is near min/max, choose the target from the valid interval on the other side.
- Clamp or guard against SliderTargetMinDistanceFactor outside 0..1 to avoid invalid ranges.

### Acceptance Criteria
- Patient assignment and pathology advance both randomize slider starts and targets.
- |target - start| >= SliderTargetMinDistanceFactor * (SliderMaxValue - SliderMinValue) for each slider.
- SliderNoiseAmount starts at 1.0 and drops to ~2/3 when one slider reaches target while the others remain at start.
- SliderNoiseAmount reaches 0 when all three sliders reach their targets.
- Existing completion flow and UI updates continue to function (no new widgets or input changes).

---

## Assumptions
- [ ] SliderMinValue and SliderMaxValue define a non-zero range in gameplay (guarded, but unverified).
- [ ] Changing the noise formula only affects the ultrasound screen material and has no downstream gameplay logic.
- [ ] SliderTargets are only used for completion checks and can remain server-authoritative.

---

## Rejected Approaches

### Approach: Force targets to extremes to guarantee full noise
**Tried**: Considered setting targets at min/max so initial error sums to full range.  
**Failed because**: Removes randomness and produces predictable patterns; also locks targets to edges.  
**Lesson**: Use normalized per-slider progress so noise starts at 1.0 regardless of randomized starts/targets.

---

## Prototype Validation

### Round 1
**Tested**: Added RandomizeSliderValues(), min-distance target selection, and normalized noise computation.  
**Worked**: Helper logic integrates cleanly with patient assignment and pathology reset; noise can start at 1.0 and each slider contributes 1/3.  
**Failed**: ResetExamState did not reset SliderStartValues/SliderInitialDeltas; stale data could leak into noise math.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added explicit reset of new slider state in ResetExamState and guard rails for zero-range values.

### Round 2
**Tested**: ResetExamState slider state reset, clamped min distance factor, delta clamps for zero-length protection.  
**Worked**: Prevents stale deltas and divide-by-zero; min-distance scaling remains consistent.  
**Failed**: None observed.  
**Wrong Assumptions**: None.  
**Spec Changes**: Clarified factor clamp and reset steps in Implementation Steps.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Round 1 prototype notes, and assumptions.

### v2
- Clarified min distance factor clamping and slider state reset; added Round 2 notes.

---

## Blocker
