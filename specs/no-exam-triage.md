# Feature: No exam triage

## Status: APPROVED

## Requirements

### Problem
Some pathologies require no exams, but the triage detail panel currently forces the player to pick at least one exam, blocking the “no exam” flow to treatments.

### What the Player Can Do
- On the triage patient detail panel, the player can explicitly choose “No exam” for a patient.
- “No exam” is always shown alongside the other exam buttons (same visibility behavior as existing exam buttons).
- When “No exam” is selected, the player can validate and send the patient directly to treatment without choosing any exam.
- Selecting “No exam” is visually clear and behaves predictably alongside other exam options.
- “No exam” is never auto‑selected by default.
- Selecting an exam disables the “No exam” option; selecting “No exam” disables all exam options.

### Acceptance Criteria
- A “No exam” option exists in the triage patient detail panel and is always shown like other exam buttons.
- “No exam” is never auto‑selected by default.
- If “No exam” is selected, the Validate action is enabled and completes the triage flow without exams.
- “No exam” and specific exams cannot be selected at the same time (mutually exclusive).
- When any exam is selected, the “No exam” button is disabled.
- When “No exam” is selected, all exam buttons are disabled.
- The panel still blocks validation if there is no patient selected.

### Out of Scope
- Changing pathology/exam requirement data tables.
- Adding new exam types or changing exam machine gameplay.
- Reworking reception machine logic or UI beyond shared behavior patterns.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Triage detail widget bindings and button declarations.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Current exam selection/validation logic; always passes `bNoExamNeeded=false`.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - `Server_CompleteReceptionTask` signature includes `bNoExamNeeded`.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server flow already supports bypassing exams when `bNoExamNeeded` is true.
- `Source/LOD/Public/UI/Machines/Reception/EMRReceptionMachineTaskWidget.h` - Reception widget already supports “none/no exam” state.
- `Source/LOD/Private/UI/Machines/Reception/EMRReceptionMachineTaskWidget.cpp` - Pattern for toggling “None”, disabling other exams, and validating.
- `Source/LOD/Public/GAS/EMRTags.h` - `EMRTags::Abilities::Exam::None` tag is defined.

### Existing Patterns
- Reception machine uses a “None” selection that clears other exams, disables other exam buttons, and passes `bNoExamNeeded` into `Server_CompleteReceptionTask`.

### Terminology
- “Exam” = gameplay tags under `EMRTags::Abilities::Exam::*`.
- “No exam / None” = `EMRTags::Abilities::Exam::None`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - add No Exam button binding and state fields.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - implement No Exam selection, button enable/disable rules, and validation flow.

### Data Structures
```cpp
// UI/Machines/Triage/EMRTriagePatientDetailWidget.h
class UEMRTriagePatientDetailWidget : public UCommonUserWidget
{
    ...
private:
    void HandleNoExamClicked();
    ...

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_NoExam = nullptr;

    UPROPERTY()
    bool bNoExamNeeded = false;
};
```

```cpp
// UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp (key behavior)
void UEMRTriagePatientDetailWidget::HandleValidateClicked()
{
    if (!bNoExamNeeded && SelectedExamTags.Num() == 0) { ... }
    const TArray<FGameplayTag> ExamTags = bNoExamNeeded
        ? TArray<FGameplayTag>{EMRTags::Abilities::Exam::None}
        : SelectedExamTags.Array();
    PC->Server_CompleteReceptionTask(ActivePatient.Get(), ExamTags, bNoExamNeeded);
}
```

### Implementation Steps
1. Add `CommonButton_NoExam` binding and `HandleNoExamClicked()` to `UEMRTriagePatientDetailWidget`.
2. Track `bNoExamNeeded` state; reset it when patient changes or panel clears.
3. Bind `CommonButton_NoExam->OnClicked()` in `NativeConstruct` and unbind in `NativeDestruct`.
4. Update selection logic:
   - `HandleNoExamClicked` toggles `bNoExamNeeded`; when enabled, clear `SelectedExamTags`.
   - `ToggleExamSelection` returns early if `bNoExamNeeded` is true.
5. Update visual/interaction rules in `UpdateExamButtonSelectionState()`:
   - No‑exam button: selected when `bNoExamNeeded`, enabled only when `SelectedExamTags` is empty.
   - Exam buttons: disabled when `bNoExamNeeded` is true.
6. Update `UpdateValidateButtonState()` to enable Validate when `bNoExamNeeded` is true or at least one exam is selected, and only if a patient is active.
7. Update `HandleValidateClicked()` to pass `bNoExamNeeded` into `Server_CompleteReceptionTask`.

### WorldEvents
- Client UI -> Server RPC: `Server_CompleteReceptionTask(Patient, ExamTags, bNoExamNeeded)`.
- Server -> Exam queue bypass handled by existing `Server_CompleteReceptionTask` logic when `bNoExamNeeded` is true.

### Critical Constraints
- “No exam” is never auto‑selected by default.
- “No exam” and exam selections are mutually exclusive:
  - Selecting any exam disables the “No exam” button.
  - Selecting “No exam” disables all exam buttons.
- The triage panel must still block validation if there is no active patient.
- Do not modify exam requirement data tables or add new exam types.

### Edge Cases
- `CommonButton_NoExam` not bound in the UMG asset: ensure widget name/type matches; otherwise the button remains inert.
- Active patient becomes invalid before validation: `HandleValidateClicked` must early‑out safely.
- UI focus/interaction: No exam button should follow same input handling as other Common buttons.

### Acceptance Criteria
- The triage detail panel shows a “No exam” button like other exam buttons.
- “No exam” is never auto‑selected by default.
- Selecting “No exam” disables all exam buttons; selecting any exam disables “No exam”.
- Validate is enabled when `bNoExamNeeded` is true or at least one exam is selected (and a patient is active).
- Validation with “No exam” sends the patient directly to treatment via existing server logic.

---

## Assumptions
- [ ] The triage detail UMG widget contains a `UEMRFrontendCommonButtonBase` named `CommonButton_NoExam`.
- [ ] `UCommonButtonBase::SetIsSelected` and `SetIsEnabled` update visuals as expected for these buttons.

---

## Rejected Approaches

### Approach: Auto‑select “No exam” based on pathology requirements
**Tried**: Considered using pathology requirements to auto‑toggle “No exam”.  
**Failed because**: Requirement explicitly says “No exam” should never be auto‑selected by default.  
**Lesson**: Keep selection explicitly player‑driven.

---

## Prototype Validation

### Round 1
**Tested**: Added `CommonButton_NoExam` binding, `bNoExamNeeded` state, mutual‑exclusion logic, and updated validation flow in `EMRTriagePatientDetailWidget`.  
**Worked**: The logic is consistent with the reception widget’s “None” pattern and the existing server RPC supports `bNoExamNeeded`.  
**Failed**: Not compiled or run.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added `CommonButton_NoExam` and `bNoExamNeeded` to Technical Specs and constraints.

### Round 2
**Tested**: Re‑validated button enable/disable logic to ensure “No exam” is disabled when any exam is selected, and exam buttons are disabled when “No exam” is selected.  
**Worked**: The intended mutual‑exclusion behavior is achievable using `SetIsEnabled` on the common buttons.  
**Failed**: Not compiled or run.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft.

### v1
- Added Technical Specs, Assumptions, and Prototype Validation (Round 1).

### v2
- Added Prototype Validation (Round 2).

---

## Blocker
