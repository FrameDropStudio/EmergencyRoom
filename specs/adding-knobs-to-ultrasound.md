# Feature: Adding knobs to ultrasound

## Status: APPROVED

## Requirements

### Problem
The ultrasound exam’s phase 2 uses UI sliders; the player should also see physical knob controls that rotate with the slider values so the interaction feels more like a real machine.

### What the Player Can Do
- In phase 2, the player selects a slider using the existing confirm input on the slider buttons.
- The player adjusts the selected slider value with existing inputs.
- As the player adjusts a value, the corresponding knob mesh rotates to match the current value.

### Acceptance Criteria
- Each of the three phase‑2 sliders has a corresponding visible knob mesh.
- Adjusting a slider value rotates its knob in real time.
- Slider selection remains on the existing button confirm input.
- Knob rotation maps min→max slider values across 0–300 degrees.
- Knob rotation happens around the knob’s local Z axis.
- 0° is oriented at the top.

### Out of Scope
- Changing slider visibility or UI layout.
- Changing the input scheme or adding new controls.
- Reworking the ultrasound phase flow beyond knob rotation.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - owns slider state, replicated values, and ultrasound exam flow.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - updates slider phase and pushes slider values to UI/materials.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - widget that binds slider buttons and analog sliders.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - sets slider values and handles slider selection clicks.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Ultrasound/WBP_UltrasoundSlider.uasset` - existing UI for the three sliders.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/UltrasoundKnob.uasset` - existing knob mesh asset.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` - blueprint for the machine actor.

### Existing Patterns
- Slider values are stored on the machine and pushed into the widget.
- Slider selection is handled by clicking UI buttons, then inputs adjust the active slider.

### Terminology
- “Slider” refers to the phase‑2 adjustable values on the ultrasound machine.
- “Active slider” is the currently selected control being adjusted.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - add knob mesh components and rotation config properties, declare knob update helper.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - create knob components, update knob rotations from slider values.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` - assign knob meshes and placement (per-knob base rotation if needed).
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/UltrasoundKnob.uasset` - knob mesh asset used by BP (no code change, referenced for setup).

### Data Structures
```cpp
// EMRUltrasoundMachine.h
UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderKnob1Mesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderKnob2Mesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderKnob3Mesh = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Knobs", meta = (ClampMin = "0.0", ClampMax = "360.0"))
float KnobRotationMaxDegrees = 300.0f;

// Base rotations used to define "0 degrees is top" per knob placement.
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Knobs")
FRotator SliderKnob1BaseRotation = FRotator::ZeroRotator;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Knobs")
FRotator SliderKnob2BaseRotation = FRotator::ZeroRotator;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Knobs")
FRotator SliderKnob3BaseRotation = FRotator::ZeroRotator;

void UpdateKnobRotations();
UStaticMeshComponent* GetKnobComponentByIndex(int32 Index) const;
FRotator GetKnobBaseRotationByIndex(int32 Index) const;
```

### Implementation Steps
1. `AEMRUltrasoundMachine` constructor: create `SliderKnob1Mesh/2/3`, attach to root, set movable, disable collision.
2. Add `KnobRotationMaxDegrees` and per-knob base rotations as `EditDefaultsOnly` so BP can set 0° orientation at top.
3. Implement `GetKnobComponentByIndex` and `GetKnobBaseRotationByIndex` helpers.
4. Implement `UpdateKnobRotations()`:
   - For each slider index 0–2, map slider value from `[SliderMinValue, SliderMaxValue]` to `[0, KnobRotationMaxDegrees]`.
   - Apply rotation around local Z (Yaw) as `BaseRotation + FRotator(0.f, Degrees, 0.f)`.
   - Guard for missing components and degenerate slider ranges.
5. Call `UpdateKnobRotations()` inside `UpdateSliderWidgetState()` before any widget access so knob visuals update even if the UI widget is missing or hidden.
6. In `BP_UltrasoundMachine`, assign `UltrasoundKnob` mesh to each knob component and position them to match slider locations; adjust base rotations so 0° is visually “top”.

### WorldEvents
- None. Knob rotation is a local visual update derived from replicated slider state.

### Critical Constraints
- Knob rotation must be driven by `SliderCurrents` values and map min→max to 0–300 degrees.
- Rotation must occur on the knob’s local Z axis (Yaw).
- Slider selection and inputs remain unchanged.

### Edge Cases
- If `SliderMinValue` equals `SliderMaxValue`, keep knob at base rotation.
- If any knob mesh component is not assigned in BP, skip updating that knob without crashing.
- On clients, ensure OnRep-driven updates keep knob rotation in sync with replicated slider values.

### Acceptance Criteria
- All three knob meshes rotate in real time when slider values change.
- Rotation uses local Z axis and matches 0–300° across slider min/max.
- Slider selection and input behavior are unchanged.
- No errors when a knob mesh is missing or unassigned.

---

## Assumptions
- [ ] `BP_UltrasoundMachine` will assign meshes and placement for the three knob components.
- [ ] The knob mesh’s local Z axis corresponds to the desired rotation axis.
- [x] The existing slider update flow (calls to `UpdateSliderWidgetState`) occurs whenever `SliderCurrents` changes on both server and clients.

---

## Rejected Approaches

### Approach: Drive knob rotation from the UI widget only
**Tried**: Considered adding rotation logic to `UEMRUltrasoundSliderWidget`.
**Failed because**: Knobs are world meshes on the machine actor; UI widget updates may not exist or be visible for all clients.
**Lesson**: Keep knob visuals on the machine actor using replicated slider state.

---

## Prototype Validation

### Round 1
**Tested**: Sketched `UpdateKnobRotations()` mapping slider values to local Z rotation and calling it from `UpdateSliderWidgetState()`.
**Worked**: The update path already refreshes on slider changes and OnRep, covering server + client.
**Failed**: Build/run not executed in this environment.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Added per‑knob base rotations and max degrees property to allow 0° orientation at top.

### Round 2
**Tested**: Verified `UpdateSliderWidgetState()` is called from `RefreshSliderWidget`, `UpdateSliderPhase`, and OnRep handlers.
**Worked**: Confirms a single hook keeps knob rotation aligned on server and clients; updated spec to run knob updates even when widget is absent.
**Failed**: Build/run not executed in this environment.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Marked the slider update flow assumption as validated.

### Round 3
**Tested**: Implemented and then reverted prototype code adding knob components, rotation mapping, and `UpdateKnobRotations()` call.
**Worked**: The approach compiles logically with existing slider update flow (no conflicting patterns observed).
**Failed**: Build/run not executed in this environment.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype round 1.

### v2
- Validated slider update flow and added prototype round 2 notes.

### v3
- Clarified knob updates run before widget access in `UpdateSliderWidgetState()`.

### v4
- Added prototype round 3 notes.

---

## Blocker
