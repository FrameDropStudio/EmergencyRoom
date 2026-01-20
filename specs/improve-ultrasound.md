# Feature: Improve Ultrasound

## Status: APPROVED

## Requirements

### Problem
The ultrasound exam’s slider phase is confusing and unfinishable because current UI does not allow slider selection via confirm input, and the sliders themselves cannot be clicked.

### What the Player Can Do
- The player selects a slider using the existing confirm input by clicking a button associated with that slider.
- The selected slider can be adjusted via the ultrasound slider input.
- Each slider is represented by a visible bar (no numeric value required).
- Each slider has a hidden target value; when the player matches it, that slider locks and stops moving.
- When all three sliders are locked at their target values, the monitor noise reaches zero and the exam completes.

### Acceptance Criteria
- Each slider has a button that can be activated with confirm input.
- Clicking a slider’s button makes that slider active.
- Adjusting input visibly changes the active slider’s bar position.
- Each slider locks (no further movement) once its target value is reached.
- When all three sliders are locked, noise amount becomes 0 and the exam completes successfully.
- The slider phase is now beatable with standard inputs.

### Out of Scope
- Changes to the probe movement phase.
- Any new pathology logic or data table changes unrelated to slider targets.
- Displaying numeric values for slider positions.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Slider state, targets, noise calculation, completion logic.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Slider phase update, target checking, exam completion.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - Current widget uses buttons for slider selection.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Button click handlers for active slider.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Slider adjust input handling sent to machine.

### Existing Patterns
- `AnalogSlider` usage in other UI (e.g., `EMRCommonListEntryWidgetScalar`, `EMRTriagePatientCard`) shows how slider bars are handled without numeric readout.

### Terminology
- “Slider phase” = the post-probe phase where three values must be matched.
- “NoiseAmount” = screen material parameter tied to slider error.
- “Active slider” = the slider index currently receiving input.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Add slider state getters and a helper to determine locked sliders.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Lock/snap slider values when targets are reached and push slider state updates to the widget.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - Bind analog sliders and expose a UI refresh method.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Update slider bars from machine state and keep analog sliders display-only.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Ultrasound/WBP_UltrasoundSlider.uasset` - Add analog slider bars and bind them to the widget class while keeping the existing buttons for selection.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h
UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
FVector GetSliderCurrents() const { return SliderCurrents; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
FVector GetSliderTargets() const { return SliderTargets; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
float GetSliderMinValue() const { return SliderMinValue; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
float GetSliderMaxValue() const { return SliderMaxValue; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
int32 GetActiveSliderIndex() const { return ActiveSliderIndex; }

bool IsSliderLocked(int32 Index) const;
```

```cpp
// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
bool AEMRUltrasoundMachine::IsSliderLocked(int32 Index) const
{
    const float Current = GetSliderValueByIndex(SliderCurrents, Index);
    const float Target = GetSliderValueByIndex(SliderTargets, Index);
    return FMath::Abs(Current - Target) <= SliderTolerance;
}
```

```cpp
// Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h
class UAnalogSlider;

UCLASS()
class LOD_API UEMRUltrasoundSliderWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    void InitializeForMachine(AEMRUltrasoundMachine* InMachine);
    void UpdateFromMachine();

protected:
    virtual void NativeConstruct() override;

private:
    TWeakObjectPtr<AEMRUltrasoundMachine> OwningMachine;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider1 = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider2 = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider3 = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UAnalogSlider> AnalogSlider_Slider1 = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UAnalogSlider> AnalogSlider_Slider2 = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UAnalogSlider> AnalogSlider_Slider3 = nullptr;
};
```

### Implementation Steps
1. Add slider state getters and `IsSliderLocked` to `AEMRUltrasoundMachine` so UI can read current values and lock status.
2. In `AEMRUltrasoundMachine::UpdateSliderPhase`, when the active slider is within `SliderTolerance`, snap its current value to its target and ignore further adjustment input for that slider. After applying input, re-check and snap to target if it crossed into tolerance.
3. Ensure `SliderNoiseAmount` is recomputed and `UpdateScreenMaterial()` is called whenever a slider value changes or is snapped so noise reaches 0 when all sliders are locked.
4. Add `UpdateFromMachine()` to `UEMRUltrasoundSliderWidget` to:
   - Pull min/max and current values from the machine.
   - Call `SetMinValue`, `SetMaxValue`, and `SetValue` on each `UAnalogSlider`.
   - Set analog sliders to display-only (disable input) while keeping buttons active for selection.
5. In `AEMRUltrasoundMachine`, add a small helper (e.g., `UpdateSliderWidgetState`) and call it from:
   - `RefreshSliderWidget()` after `InitializeForMachine`.
   - `UpdateSliderWidgetOwner()` after ownership change.
   - `OnRep_Sliders()` and `OnRep_ActiveSlider()` so clients see updated bars and selection immediately.
   - In `UpdateSliderWidgetOwner()`, after `InitWidget()`, re-call `InitializeForMachine(this)` and `UpdateFromMachine()` to ensure the widget keeps its machine reference.
6. Update `WBP_UltrasoundSlider` to include three `UAnalogSlider` widgets named to match bindings, with existing slider buttons retained for confirm input selection.

### WorldEvents
- No new WorldEvent dispatches. Existing exam completion uses `EMRTags::Abilities::Exam::Ultrasound` via `TryCompleteExam()` and remains unchanged.

### Critical Constraints
- Slider values remain server-authoritative; only server mutates `SliderCurrents` and `SliderTargets`.
- UI does not directly mutate slider state; it only selects the active slider via existing button clicks.
- No numeric readouts; progress is conveyed only by the slider bars.

### Edge Cases
- If the widget is not initialized when a slider value changes, `UpdateFromMachine()` must no-op safely.
- When a slider snaps to its target, subsequent adjustment input must not move it off-target.
- When all three sliders are snapped to targets, `SliderNoiseAmount` must resolve to 0.0 (no residual noise).
- `UWidgetComponent::InitWidget()` may rebuild the widget; rebind the machine reference after ownership changes.

### Acceptance Criteria
- The slider widget shows three analog bars reflecting `SliderCurrents`.
- Clicking each slider button selects it and allows adjustment via input.
- When a slider value reaches its target (within tolerance), it snaps to the target and ignores further adjustments.
- With all sliders snapped to targets, `NoiseAmount` is 0 and the exam completes as before.

---

## Assumptions
- [x] `Content/EmergencyRoom/UI/Gameplay/Machine/Ultrasound/WBP_UltrasoundSlider.uasset` is the widget class referenced by the ultrasound machine and can be edited to add `UAnalogSlider` bindings. (confirmed by user)
- [x] `UAnalogSlider` supports `SetMinValue`, `SetMaxValue`, and `SetValue` (validated by existing usage in other widgets).
- [ ] Slider adjustment input is already wired through `IA_Ultrasound_Sliders` and does not need remapping.

---

## Rejected Approaches

### Approach: Directly clicking/dragging the sliders
**Tried**: Considered using the analog slider itself for confirm input selection.
**Failed because**: The slider widgets are not clickable in this exam context; selection must be driven by buttons.
**Lesson**: Keep the existing button interaction and treat sliders as display-only bars.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added a snap-to-target check in `UpdateSliderPhase` using existing `SliderTargets`, `SliderCurrents`, and `SliderTolerance`.
**Worked**: The logic can be implemented without new replicated state; existing helper functions are sufficient.
**Failed**: Not applicable (prototype was removed).
**Wrong Assumptions**: None.
**Spec Changes**: Added explicit snap-to-target requirement and helper `IsSliderLocked` to formalize the behavior.

### Round 2
**Tested**: Temporarily re-initialized the slider widget inside `UpdateSliderWidgetOwner()` after `InitWidget()` to ensure the widget retains its machine reference.
**Worked**: Confirms that re-binding is feasible where ownership changes can re-create the widget.
**Failed**: Not applicable (prototype was removed).
**Wrong Assumptions**: None.
**Spec Changes**: Added explicit rebind step in `UpdateSliderWidgetOwner()` and a related edge case note.

### Round 3
**Tested**: Temporarily implemented `UpdateFromMachine()` in `UEMRUltrasoundSliderWidget` to push min/max/current values into `UAnalogSlider` bars and triggered it from `OnRep_Sliders`.
**Worked**: The widget can read machine values and update analog sliders through existing API.
**Failed**: Not applicable (prototype was removed).
**Wrong Assumptions**: None.
**Spec Changes**: Kept the display-only analog slider update flow; no structural changes required.

### Round 4
**Tested**: Temporarily ignored adjustment input when the active slider is already within tolerance.
**Worked**: Locking logic can be enforced in `UpdateSliderPhase` without new replicated state.
**Failed**: Not applicable (prototype was removed).
**Wrong Assumptions**: None.
**Spec Changes**: Reinforced the “lock ignores input” requirement in implementation steps.

---

## Changelog

### v0
- Initial draft
- Added Technical Specs for slider locking and analog slider bars
- Documented prototype validation (Round 1)

### v1
- Clarified widget rebind after `InitWidget()` ownership changes
- Documented prototype validation (Round 2)

### v2
- Marked widget asset binding assumption as confirmed by user
- Documented prototype validation (Rounds 3–4)

---

## Blocker
Cleared. User confirmed the widget asset was updated in the Unreal Editor.
