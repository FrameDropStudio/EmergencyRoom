# Feature: Change utlrasound exam

## Status: APPROVED

## Requirements

### Problem
In the ultrasound exam's second phase, slider selection depends on clicking a world-space widget. You want to remove that widget interaction and let the player select sliders directly on the machine, while preserving current slider behavior and adding local audio feedback.

### What the Player Can Do
- When the ultrasound exam is in the slider phase, the player can press their confirm input while aiming at a slider knob mesh to activate that slider.
- Once a slider is active, the player can adjust it with the existing slider adjust inputs, and the slider mesh/indicator react the same as before.
- The player still can confirm-click other world widgets during ultrasound as they do now.

### Acceptance Criteria
- The slider widget is no longer required or used during the ultrasound exam.
- Pressing confirm while aiming at a slider knob mesh activates the correct slider (1/2/3).
- Slider adjustment, indicator feedback, and screen noise behavior remain unchanged.
- Confirm continues to work with world widgets during ultrasound (no regression).
- A local sound plays when a slider is selected.
- A local sound plays when a slider reaches its target value, once per slider per pathology.

### Out of Scope
- New UI widgets or on-screen prompts.
- Changes to slider tuning (min/max, tolerance, adjust speed).
- Changes to probe movement or pathology progression.
- Networked/replicated audio (audio is local only).

### Open Questions (if any)
- None.

---

## Context Notes
### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Defines slider components, active slider state, and widget component reference.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Slider phase logic, active slider selection, widget init/update, knob/indicator updates.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - Widget used for selecting sliders.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Widget click handlers call `Server_SetUltrasoundActiveSlider`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input routes to `TryHandleWorldWidgetClick` during ultrasound.

### Existing Patterns
- Confirm input triggers a world widget line trace and clicks the closest `UWidgetComponent`.
- Slider selection happens via `AEMRUltrasoundMachine::SetActiveSlider` on the server.
- Slider visuals (knobs/indicators) update from `UpdateSliderWidgetState()` and `UpdateSliderIndicatorState()`.

### Terminology
- 'Slider phase' = second ultrasound phase after probe lock.
- 'Active slider' = the slider index used by adjust input to change values.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h`
  - Remove slider widget component/class members and widget helper methods.
  - Add audio properties and local-only state for target reached sounds.
  - Add helper to map knob components to slider indices.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp`
  - Remove widget setup/update calls.
  - Configure knob meshes for trace interaction.
  - Implement local audio hooks and per-pathology target-reached tracking.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
  - Declare ultrasound slider selection handler.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
  - Add confirm input handling to select slider via knob trace while keeping world widget clicks.

### Data Structures
```cpp
// EMRUltrasoundMachine.h
class USoundBase;
class UPrimitiveComponent;

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
int32 GetActiveSliderIndex() const { return ActiveSliderIndex; }

int32 GetSliderKnobIndexForComponent(const UPrimitiveComponent* Component) const;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio")
TObjectPtr<USoundBase> SliderSelectedSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio")
TObjectPtr<USoundBase> SliderTargetReachedSound = nullptr;

UPROPERTY(Transient)
TArray<bool> SliderTargetReachedPlayed;

// EMRPlayerCharacter.h
bool TryHandleUltrasoundSliderSelect(EAbilityInputID AbilityInputID);
```

### Implementation Steps
1) Remove slider widget usage from `AEMRUltrasoundMachine`:
   - Delete `SliderWidgetComponent`, `SliderWidgetClass`, `CachedSliderWidget`, and widget helper methods.
   - Remove widget includes and calls from `BeginPlay`, `OnRep_CurrentOperator`, `OnRep_ProbeLocked`, `OnRep_Sliders`, and `OnRep_ActiveSlider`.
   - Update `UpdateSliderWidgetState()` to only update knobs and indicators (no widget update).
2) Configure slider knob meshes for confirm traces:
   - In constructor, set `SliderKnob*Mesh` collision to `QueryOnly`.
   - Set collision responses to ignore all, then block the trace channel used for confirm (reuse `WorldWidgetInteractionTraceChannel`, default `ECC_Visibility`).
3) Add knob-to-index helper on the machine:
   - `GetSliderKnobIndexForComponent` returns 0/1/2 when the hit component matches a knob mesh, otherwise `INDEX_NONE`.
4) Add local audio properties and state on the machine:
   - `SliderSelectedSound` and `SliderTargetReachedSound` as editor-set assets.
   - `SliderTargetReachedPlayed` reset when `ActivePathologyTag` changes and when the exam resets (`ResetExamState`, `RandomizeSliderValues`, or equivalent).
5) Play selection sound when the server accepts a new active slider:
   - In `SetActiveSlider`, after changing `ActiveSliderIndex`, call `PlayLocalSliderSelectSound()` when `Player->IsLocallyControlled()` (listen server / standalone).
   - In `OnRep_ActiveSlider`, call `PlayLocalSliderSelectSound()` when `CurrentOperator` is locally controlled (client).
6) Play target-reached sound once per slider per pathology:
   - Add `HandleLocalSliderTargetReachedSounds()` that checks `IsSliderLocked(Index)` and `SliderTargetReachedPlayed[Index]`.
   - Call it after slider value updates (`OnRep_Sliders` on clients, and `UpdateSliderPhase` on authority for listen/standalone).
7) Implement slider selection on confirm input in `AEMRPlayerCharacter`:
   - Add `TryHandleUltrasoundSliderSelect` that line-traces from the camera using `WorldWidgetInteractionDistance` and `WorldWidgetInteractionTraceChannel`.
   - Iterate `LineTraceMultiByChannel` hits in order and pick the first hit that maps to a knob on `ActiveUltrasoundMachine`.
   - Call `Server_SetUltrasoundActiveSlider` with that index and return true.
   - In `HandleAbilityInput`, when confirm is pressed and ultrasound exam is active, call `TryHandleUltrasoundSliderSelect` first; if it returns false, continue to `TryHandleWorldWidgetClick` so widget interaction still works.

### WorldEvents
- No new WorldEvents. Slider selection remains server-authoritative via existing RPCs.

### Critical Constraints
- Do not mutate authoritative slider state on clients.
- No widget component used for ultrasound sliders.
- Audio is local only (no replicated cues).
- Keep existing slider behavior and thresholds unchanged.

### Edge Cases
- No active ultrasound machine or camera: confirm does nothing for sliders and falls through to existing widget logic.
- Knob hit but probe not locked: server rejects `SetActiveSlider` and no sound plays.
- Sound assets are null: no audio plays, no errors.
- Pathology change or exam reset: target-reached sound flags reset.

### Acceptance Criteria
- Slider selection via knob meshes works in slider phase.
- World widget confirm clicks still function during ultrasound.
- Slider widget component is removed from the machine.
- Selection sound plays on the local operator only when selection is accepted.
- Target-reached sound plays once per slider per pathology for the local operator only.

---

## Assumptions
- [ ] Ultrasound machine blueprints tolerate removal of the widget component without requiring asset edits here.
- [ ] Slider knob meshes can be set to query collision without gameplay side effects.
- [ ] `WorldWidgetInteractionTraceChannel` remains valid for knob selection (defaults to `ECC_Visibility`).
- [ ] Sound assets will be assigned on the machine blueprint defaults.

---

## Rejected Approaches

### Approach: Keep widget component hidden and reuse widget clicks
**Tried**: Considered keeping the widget component but hiding it and still routing selection through it.
**Failed because**: The requirement explicitly removes widget usage; this keeps widget coupling and adds hidden dependency.
**Lesson**: Selection should be driven by physical meshes, not UI widgets.

### Approach: Make each knob an interactable actor/component
**Tried**: Considered adding `UEMRInteractableComponent` to each knob to reuse interaction flow.
**Failed because**: Adds actor/component proliferation and diverges from how ultrasound currently handles slider input; also requires additional gameplay events.
**Lesson**: A simple local trace on the active machine is lower coupling and fits existing input flow.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary knob trace selection in `AEMRPlayerCharacter`, knob collision query in `AEMRUltrasoundMachine`, and local sound hooks in `SetActiveSlider`/`OnRep_ActiveSlider` plus per-slider target reached detection.
**Worked**: Code paths compile logically with existing access to `ActiveUltrasoundMachine`, camera trace setup, and server RPC for slider activation.
**Failed**: Not run in-engine; listen-server vs client sound handling still requires runtime validation.
**Wrong Assumptions**: None observed in code review.
**Spec Changes**: Added explicit local-only sound handling split between authority (listen/standalone) and clients, and per-pathology reset behavior.

### Round 2
**Tested**: Temporarily removed widget refresh/update calls from `BeginPlay`, `OnRep_CurrentOperator`, and `UpdateSliderWidgetState` to confirm no compile-time dependency on widget state for slider logic.
**Worked**: Slider indicator/knob updates remain self-contained after widget calls removed.
**Failed**: No runtime validation of UI removal or blueprint component impact.
**Wrong Assumptions**: None observed in code review.
**Spec Changes**: Clarified removal of `CachedSliderWidget` and widget helper methods.

---

## Changelog

### v0
- Initial draft.

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation notes.

### v2
- Clarified widget removal scope and added second prototype validation round.

---

## Blocker

