# Feature: fix-ultrasound-exam-2

## Status: APPROVED

## Requirements

### Problem
When the ultrasound exam starts, confirm input no longer activates the ultrasound widget buttons. The player must be able to use confirm (mouse or gamepad) to interact with the widget during the exam, and then use slider input actions after selecting a button.

### What the Player Can Do
- Use confirm input (mouse or gamepad) to select any of the three ultrasound slider buttons while the exam is active.
- After a button is selected, use the slider input action to adjust that slider.
- Confirm input is consumed by the ultrasound widget while the exam is active.
- Confirm can still select a different slider even while one is active.

### Acceptance Criteria
- Confirm input works during the ultrasound exam for both mouse and gamepad.
- Confirm input is consumed by the ultrasound widget while the exam is active.
- Clicking/selecting a button switches control to slider input actions for adjustment.
- All three buttons respond to confirm during the exam.
- Non-exam interaction behavior remains unchanged.

### Out of Scope
- Redesigning the ultrasound UI or adding new buttons.
- Changing the ultrasound IMC bindings or adding new input actions.
- Modifying other machines or unrelated UI flows.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp - Exam start/stop flow; sets widget owner and initializes slider widget during exam.
- Source/LOD/Public/Interaction/EMRUltrasoundMachine.h - Exam input mapping context and widget component definitions.
- Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp - Button click handlers for ultrasound sliders.
- Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h - Widget base class and bound button references.
- Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp - Triage UI focus logic (preferred focus + activation).
- Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h - Preferred focus interface usage.
- Source/LOD/Private/Interaction/EMRReceptionMachine.cpp - Reception widget component collision setup and detail panel toggling.
- Content/EmergencyRoom/Inputs/Ultrasound/IMC_UltrasoundExam.uasset - Ultrasound exam input mapping context asset.

### Existing Patterns
- Triage widget sets preferred focus in NativeOnActivated() via a focus interface.
- Reception triage panel toggles widget component collision and visibility when opened/closed.
- Ultrasound machine sets widget owner on exam start and uses a world-space widget component with collision enabled.

### Terminology
- "Operator" = player operating the ultrasound machine.
- "Exam" = ultrasound exam gameplay state.
- "SliderWidget" = ultrasound UI with three buttons.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - consume confirm during ultrasound exam and route it to world widget click.

### Data Structures
```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::HandleAbilityInput(EAbilityInputID AbilityInputID)
{
    // ...
    if (AbilityInputID == EAbilityInputID::Confirm)
    {
        if (bUltrasoundExamActive)
        {
            TryHandleWorldWidgetClick(EAbilityInputID::Confirm);
            return; // consume confirm during exam
        }
    }
    // ...
}
```

### Implementation Steps
1. In `HandleAbilityInput`, when `AbilityInputID == Confirm` and `bUltrasoundExamActive`, call `TryHandleWorldWidgetClick(Confirm)` and return to consume confirm during exam.
2. Verify buttons respond to confirm during exam and slider adjust input still works after selection.

### WorldEvents
- None. Input handling only; no new gameplay events or replicated state changes.

### Critical Constraints
- Confirm input must be consumed by the ultrasound widget while the exam is active (no gameplay ability confirm during exam).
- Confirm must work for both mouse and gamepad.
- Non-exam behavior must remain unchanged.

### Edge Cases
- If the widget component collision channel does not match `WorldWidgetInteractionTraceChannel`, confirm will not register; verify collision/trace channel setup.
- If the camera/trace does not hit the widget (e.g., off-screen), confirm is still consumed (no fallback to gameplay confirm).

### Acceptance Criteria
- Confirm input works during ultrasound exam for mouse and gamepad.
- Confirm is consumed by the widget during exam (no gameplay ability confirm side effects).
- Selecting a button activates slider adjust input without blocking confirm from selecting another slider.
- Non-exam interaction flow is unchanged.

---

## Assumptions
- [x] `IMC_UltrasoundExam` includes the same confirm input action asset used by `GameplayAbilityInputActions[EAbilityInputID::Confirm]`.
- [ ] `WorldWidgetInteractionTraceChannel` matches the ultrasound widget component collision response.

---

## Rejected Approaches

### Approach: Keep gameplay IMC active during exam
**Tried**: Considered leaving `GameplayInputMappingContext` active so confirm keeps firing.  
**Failed because**: It would also re-enable other gameplay actions during exam, which violates "confirm consumed by widget" and risks unintended interactions.  
**Lesson**: Use a dedicated exam confirm action or consume confirm at the input handler level.

### Approach: Rely on CommonUI focus for gamepad confirm
**Tried**: Considered moving focus to the ultrasound widget to let CommonUI handle confirm.  
**Failed because**: The ultrasound widget is used via world-space `UWidgetInteractionComponent`; focus handling is not reliable for world widgets.  
**Lesson**: Route confirm through world widget interaction for consistent mouse + gamepad support.

### Approach: Add a new ultrasound-specific confirm input action
**Tried**: Considered adding a dedicated `UltrasoundConfirmInputAction`.  
**Failed because**: The existing confirm action is already mapped in `IMC_UltrasoundExam`, so a new action is unnecessary and could introduce double-clicks.  
**Lesson**: Reuse the existing confirm action and consume it during the exam.

---

## Prototype Validation

### Round 1
**Tested**: Confirm action already mapped in `IMC_UltrasoundExam`; update spec to consume confirm in `HandleAbilityInput` during exam.  
**Worked**: Confirms the minimal change approach; no new input action needed.  
**Failed**: Runtime behavior not verified in editor.  
**Wrong Assumptions**: None found yet.  
**Spec Changes**: Removed the new action/binding approach and kept only confirm consumption in `HandleAbilityInput`.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1)

### v2
- Refined input binding to avoid double-clicks when confirm action assets overlap

### v3
- Simplified to consume existing confirm input during exam (no new input action)

---

## Blocker
