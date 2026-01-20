# Feature: Fix widget component Ultrasound

## Status: APPROVED

## Requirements

### Problem
Players cannot use Confirm to interact with the ultrasound slider widget, even though other world widgets (reception/triage) work. Confirm input should always enable world‑widget interaction for any player.

### What the Player Can Do
- Any player can press Confirm to click any world‑space widget component (including ultrasound sliders), regardless of being in an exam.
- Interaction behavior is consistent across all world widgets.

### Acceptance Criteria
- Pressing Confirm while aiming at any world widget triggers a click (including ultrasound slider widget).
- Confirm input is always registered for world‑widget clicks for any player.
- Reception/triage interactions remain unchanged.

### Out of Scope
- Adding new input actions or remapping controls.
- Adding restrictions based on exam state (may be added later).
- Changing ultrasound slider logic or UI visuals.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input routing and `TryHandleWorldWidgetClick`.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - World widget interaction settings and input mapping contexts.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Slider widget visibility/collision via `RefreshSliderWidget`.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Slider widget component and exam input mapping context.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Working widget component setup for Confirm interaction.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Slider button click handlers.

### Existing Patterns
- World‑widget clicks are handled by `AEMRPlayerCharacter::TryHandleWorldWidgetClick` using a visibility trace and `UWidgetInteractionComponent`.
- Confirm input is routed through ability input bindings (`GameplayAbilityInputActions`) and then used to trigger world‑widget clicks.
- Reception/triage widgets use `UWidgetComponent` with visibility collision and are clickable via this system.

### Terminology
- “Confirm input” = `EAbilityInputID::Confirm`.
- “World widget interaction” = `UWidgetInteractionComponent` on the player.
- “Slider widget” = `SliderWidgetComponent` on `AEMRUltrasoundMachine`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - Change parent to CommonUI activatable base and use common buttons.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Bind common button clicks to existing slider handlers.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Ultrasound/WBP_UltrasoundSlider.uasset` - Rebuild widget to use the new parent class and common buttons.

### Data Structures
```cpp
// EMRUltrasoundSliderWidget.h
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRUltrasoundSliderWidget.generated.h"

class UEMRFrontendCommonButtonBase;

UCLASS()
class LOD_API UEMRUltrasoundSliderWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    void InitializeForMachine(AEMRUltrasoundMachine* InMachine);

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void HandleSlider1Clicked();

    UFUNCTION()
    void HandleSlider2Clicked();

    UFUNCTION()
    void HandleSlider3Clicked();

private:
    void HandleSliderClicked(int32 SliderIndex);

    TWeakObjectPtr<AEMRUltrasoundMachine> OwningMachine;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider1 = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider2 = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Slider3 = nullptr;
};
```

### Implementation Steps
1. Update `UEMRUltrasoundSliderWidget` to inherit from `UEMRFrontendCommonActivatableWidgetBase` (same parent as `UEMRCommonTriageMainWidget`).
2. Replace `UButton` bindings with `UEMRFrontendCommonButtonBase` and bind `OnClicked()` to the existing slider handlers.
3. Update `WBP_UltrasoundSlider` to use the new C++ class as parent and swap its buttons to `EMRFrontendCommonButtonBase` instances named `CommonButton_Slider1/2/3`.
4. Ensure `AEMRUltrasoundMachine::SliderWidgetClass` points to the updated `WBP_UltrasoundSlider` (no code change if already set).

### WorldEvents
- None. UI-only change; no gameplay event dispatch or replicated state changes.

### Critical Constraints
- Do not change IMC flow or input mappings.
- Use the CommonUI button class `UEMRFrontendCommonButtonBase` for slider buttons (match triage pattern).
- Do not change ultrasound slider logic or widget visuals.

### Edge Cases
- `WBP_UltrasoundSlider` is not updated to the new parent class: bindings will fail and clicks won’t fire.
- Missing button bindings in the widget: log warnings and no slider clicks (current behavior).

### Acceptance Criteria
- Pressing Confirm while aiming at any world widget triggers a click (including ultrasound slider widget).
- Reception/triage world-widget interactions behave exactly as before.

---

## Assumptions
- [ ] We can update `WBP_UltrasoundSlider` assets in the editor to change parent class and button types.
- [ ] `UEMRFrontendCommonButtonBase::OnClicked()` behaves consistently with `UButton::OnClicked()` for world widget interaction.

---

## Rejected Approaches

### Approach: Force slider widget collision on regardless of exam state
**Tried**: Enabled `ECollisionEnabled::QueryOnly` unconditionally in `RefreshSliderWidget`.  
**Failed because**: Did not resolve the interaction issue.  
**Lesson**: The issue likely lives in widget class/parent/button types, not collision gating.

---

## Prototype Validation

### Round 1
**Tested**: Reviewed `UEMRCommonTriageMainWidget` to mirror its CommonUI parent and `UEMRFrontendCommonButtonBase` usage.  
**Worked**: Confirms the project’s CommonUI button class and activatable base to copy for ultrasound widget.  
**Failed**: No runtime execution performed in this environment.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Shifted to rebuilding ultrasound slider widget with CommonUI parent/buttons.

### Round 2
**Tested**: Reviewed `UEMRFrontendCommonButtonBase` API and existing usage patterns.  
**Worked**: Confirms `OnClicked()` is used consistently across CommonUI widgets and is compatible with current ultrasound click handlers.  
**Failed**: No runtime execution performed in this environment.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approach, and prototype validation (Round 1).

### v2
- Updated specs to focus on ultrasound widget collision gating instead of IMC flow based on user feedback.

### v3
- Updated specs to rebuild ultrasound slider widget using CommonUI parent and common buttons (triage pattern).

### v4
- Unblocked after editor asset update; ready for development.

---

## Blocker
Resolved: `WBP_UltrasoundSlider` updated in editor (parent class + common buttons).

## User Feedback
Confirm is mapped in all IMCs; do not change IMC flow. The issue happens even outside the ultrasound exam: players cannot interact with the ultrasound machine’s world widget component, while reception machine widgets work for non‑exam players. This suggests the bug is unrelated to IMCs and is specific to the ultrasound widget setup/interaction path.

Latest feedback: The collision change did not fix the issue. User wants a new ultrasound slider widget rebuilt by copying the triage widget approach, changing the parent class and replacing buttons with the common button type used by triage.
