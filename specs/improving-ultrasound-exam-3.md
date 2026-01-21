# Feature: Improving ultrasound exam

## Status: DRAFT

## Requirements

### Problem
Players need clear, immediate visual feedback that each ultrasound slider has been correctly set, without guessing which sliders are already done.

### What the Player Can Do
When performing the ultrasound exam, the player sees a small round 3D indicator next to each slider on the machine. As a slider reaches its target value, its indicator visibly changes to a “done” state so the player knows it is complete. Indicators are always visible on the machine and persist their current state even if the operator exits mid-round. When a pathology round completes and the machine advances, the indicators reset to the “off” state.

### Acceptance Criteria
- Each slider has a visible nearby 3D indicator on the ultrasound machine at all times.
- When a slider reaches its target value, its indicator changes to the “done” state.
- Indicators accurately reflect slider completion state for all players (replicated).
- Indicators persist if the operator exits mid-round.
- Indicators reset to “off” when the pathology round completes and the exam advances.
- Off/done colors are editable in the editor (defaults: grey for off, green for done).

### Out of Scope
- Changing slider mechanics, targets, or probe movement.
- Adding new audio/haptics or screen UI changes.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Declares slider components and slider state values/targets/tolerance.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Updates slider values, locks, and calls `UpdateSliderWidgetState()`.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` - Likely where machine meshes/components are assembled.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Ultrasound/WBP_UltrasoundSlider.uasset` - Slider widget layout and visuals.

### Existing Patterns
- Ultrasound screen uses a dynamic material instance updated in `UpdateScreenMaterial()` based on slider values.
- Slider completion is inferred by `IsSliderLocked()` using `SliderTolerance`.

### Terminology
- “Slider” = the three adjustable parameters on the ultrasound machine.
- “Slider target” = the goal value a slider must reach to be considered complete.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - add indicator components, editor settings, and helper methods.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - create indicator components, initialize dynamic materials, and update indicator colors when slider state changes/reset.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` - assign indicator mesh/material assets and position indicators near sliders.

### Data Structures
```cpp
// EMRUltrasoundMachine.h (new fields)
UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderIndicator1Mesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderIndicator2Mesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
TObjectPtr<UStaticMeshComponent> SliderIndicator3Mesh = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Indicators")
TObjectPtr<UMaterialInterface> SliderIndicatorMaterial = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Indicators")
FName SliderIndicatorEmissiveParamName = TEXT("EmissiveColor");

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Indicators")
FLinearColor SliderIndicatorOffColor = FLinearColor(0.1f, 0.1f, 0.1f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Indicators")
FLinearColor SliderIndicatorDoneColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);

// EMRUltrasoundMachine.h (new helpers)
void InitializeSliderIndicatorMaterials();
void UpdateSliderIndicatorState();
UStaticMeshComponent* GetSliderIndicatorComponentByIndex(int32 Index) const;

UPROPERTY(Transient)
TArray<TObjectPtr<UMaterialInstanceDynamic>> SliderIndicatorMIDs;
```

### Implementation Steps
1. Add three indicator `UStaticMeshComponent` members (one per slider) and create them in the constructor. Attach each indicator to its corresponding slider knob mesh (not root). Set `NoCollision` and `Movable`.
2. Add editor-exposed indicator settings: material override, emissive parameter name, and off/done colors (Category `EMR|Ultrasound|Indicators`).
3. Implement `InitializeSliderIndicatorMaterials()` to create dynamic material instances for each indicator mesh (using override if set, otherwise component material).
4. Implement `UpdateSliderIndicatorState()`:
   - If `CurrentPatient` is null or `ActivePathologyTag` is invalid, force all indicators to Off.
   - Otherwise, for each slider, call `IsSliderLocked(Index)` and set emissive color to Off/Done.
5. Call `InitializeSliderIndicatorMaterials()` and `UpdateSliderIndicatorState()` in `BeginPlay`.
6. Call `UpdateSliderIndicatorState()` from `UpdateSliderWidgetState()` and `OnRep_ActivePathology()`.
7. In `ResetExamForNextPathology()` (server), call `UpdateSliderWidgetState()` after `RandomizeSliderValues()` so indicators reset immediately in listen-server scenarios.
8. In `BP_UltrasoundMachine`, assign a small round mesh to each indicator component, set the emissive material/MI, and position them beside each slider knob.

### WorldEvents
- None. Indicator updates are visual-only and derived from replicated slider state.

### Critical Constraints
- Indicator state must be derived from replicated `SliderCurrents`/`SliderTargets` using `IsSliderLocked`.
- Do not change slider logic, targets, or probe movement.
- All editor-exposed properties must be under parent category `EMR`.

### Edge Cases
- No patient or no active pathology: indicators show Off state.
- Missing indicator mesh or material: skip updates safely (no crash).
- Material lacks the emissive parameter: color change is a no-op.

### Acceptance Criteria
- Each slider has a visible nearby 3D indicator on the ultrasound machine at all times.
- When a slider reaches its target value, its indicator changes to the “done” state.
- Indicators accurately reflect slider completion state for all players (replicated).
- Indicators persist if the operator exits mid-round.
- Indicators reset to “off” when the pathology round completes and the exam advances.
- Off/done colors are editable in the editor (defaults: grey for off, green for done).

---

## Assumptions
- [x] Slider completion can be inferred by `IsSliderLocked(Index)` using `SliderTolerance`.
- [ ] `BP_UltrasoundMachine` can assign three indicator meshes and place them beside the slider knobs.
- [ ] The indicator material uses a vector parameter matching `SliderIndicatorEmissiveParamName` (default `EmissiveColor`).

---

## Rejected Approaches

### Approach: UI-only indicator in `WBP_UltrasoundSlider`
**Tried**: Considered adding completion markers to the slider widget.  
**Failed because**: Requirement is for 3D indicators visible on the machine and to all players, not UI-only.  
**Lesson**: Visual feedback must live on the 3D actor and be driven by replicated state.

### Approach: Replicate explicit indicator booleans
**Tried**: Considered replicating three explicit “done” flags.  
**Failed because**: Slider currents/targets already replicate and can deterministically compute done state on clients.  
**Lesson**: Prefer derived visual state over additional replicated fields.

---

## Prototype Validation

### Round 1
**Tested**: Added indicator components, dynamic material creation, and `UpdateSliderIndicatorState()` tied to `UpdateSliderWidgetState()`/`OnRep_ActivePathology`.  
**Worked**: API usage aligns with existing patterns (`CreateDynamicMaterialInstance`, `SetVectorParameterValue`). No new includes required.  
**Failed**: Not compiled or run in-editor.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit off-state when no active pathology and a listen-server reset hook in `ResetExamForNextPathology()`.

### Round 2
**Tested**: Re-verified call sites for indicator updates, including `OnRep_ActivePathology()` and `ResetExamForNextPathology()` to ensure off-state resets even if slider values don’t change.  
**Worked**: Update flow remains localized to `UpdateSliderWidgetState()` and OnRep handlers; no new dependencies.  
**Failed**: Not compiled or run in-editor.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

### Round 3
**Tested**: Verified that indicator components can be attached to their respective slider knob meshes in the constructor and still use dynamic material instances.  
**Worked**: `SetupAttachment(SliderKnobXMesh)` matches existing component patterns; transform inheritance handles indicator placement.  
**Failed**: Not compiled or run in-editor.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Updated implementation to attach indicator components to knob meshes.

---

## Changelog

### v0
- Initial draft.

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation.

### v2
- Added prototype validation round 2 notes.

### v3
- Updated indicators to attach to slider knob meshes.

---

## User Feedback
- Attach slider indicators to their corresponding slider knob meshes.

---

## Blocker
