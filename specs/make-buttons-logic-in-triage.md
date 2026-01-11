# Feature: Make Buttons logic in Triage

## Status: APPROVED

## Requirements

### Problem
Players can open the triage patient detail panel but the exam buttons and validate/close actions do not actually do anything, so they cannot assign exams to a patient from triage.

### What the Player Can Do
- When the triage patient detail panel is open, the player can toggle any number of exam buttons for that patient.
- When the player clicks Validate, the selected exams are assigned to the patient and the detail panel closes.
- When the player clicks Close, the detail panel closes without assigning any exams.

### Acceptance Criteria
- Clicking any exam button toggles its selected state (multiple can be selected).
- Validate is disabled when no exam is selected; enabled when at least one exam is selected.
- Clicking Validate assigns all currently selected exams to the patient.
- After Validate succeeds, the detail panel hides.
- Clicking Close always hides the detail panel and does not assign exams.
- If the player reopens the same patient, the selection state is reset (no exams preselected).
- No exam button is disabled or preselected by default.

### Out of Scope
- Changing which exams are available or adding new exams.
- Changing how patients are selected or how the triage panel is shown.
- UI visual redesign beyond current selection feedback.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Detail panel widget with exam buttons + validate/close.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Current close-button logic only.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageMainWidget.h` - Manages opening/closing the triage detail panel.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Shows panel on list item click, hides panel on close.
- `Source/LOD/Public/UI/Machines/Reception/EMRReceptionMachineTaskWidget.h` - Example exam-selection UX (button toggles + validate).
- `Source/LOD/Private/UI/Machines/Reception/EMRReceptionMachineTaskWidget.cpp` - Implementation of selection/validate flow.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Exam queue system API (add patient to exams).
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Exam queue behavior.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Server RPC used by reception to submit exams.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `Server_CompleteReceptionTask` implementation.
- `Source/LOD/Public/GAS/EMRTags.h` - Exam-related gameplay tags.

### Existing Patterns
- Reception machine task widget tracks selected exams, validates on a button click, then calls a server RPC to push exams into the exam queue.
- Triage main widget uses `OnCloseRequested` to hide the detail panel and clears patient binding.

### Terminology
- "Exam queue" = the system that receives exam tags for a patient via `UEMRExamQueueSubsystem`.
- "Reception machine" = existing UI flow for selecting exams (pattern to mirror).
- "Triage detail panel" = `UEMRTriagePatientDetailWidget` shown on the `AEMRReceptionMachine` widget component.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Add exam selection state, button handlers, and helper methods.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Bind exam buttons, track selection, submit to exam queue, and update validate enabled state.

### Data Structures
```cpp
// UEMRTriagePatientDetailWidget.h (private)
void HandleValidateClicked();
void HandleCTScanClicked();
void HandleXRayClicked();
void HandleUltrasoundClicked();
void HandleLabAnalyzerClicked();

void ToggleExamSelection(const FGameplayTag& ExamTag);
void ResetExamSelection();
void UpdateExamButtonSelectionState();
void UpdateValidateButtonState();

UPROPERTY()
TMap<FGameplayTag, TObjectPtr<UEMRFrontendCommonButtonBase>> ExamButtonMap;

UPROPERTY()
TSet<FGameplayTag> SelectedExamTags;
```

### Implementation Steps
1. Add selection state and helper methods to `UEMRTriagePatientDetailWidget`.
2. In `NativeConstruct`, bind exam button clicks (CTScan, XRay, Ultrasound, LabAnalyzer), bind Validate and Close, build `ExamButtonMap`, reset selection, and disable Validate initially.
3. In `NativeDestruct`, unbind all button delegates and clear selection state.
4. In `SetPatient`, reset selection and update Validate state after binding patient data.
5. In `ClearPatient`, reset selection and disable Validate.
6. In each exam button handler, call `ToggleExamSelection` with the appropriate tag:
   - `EMRTags::Abilities::Exam::CTScan`
   - `EMRTags::Abilities::Exam::XRay`
   - `EMRTags::Abilities::Exam::Ultrasound`
   - `EMRTags::Abilities::Exam::LabAnalyzer::Root`
7. `ToggleExamSelection` updates `SelectedExamTags`, calls `UpdateExamButtonSelectionState` (use `SetIsSelected`) and `UpdateValidateButtonState`.
8. `HandleValidateClicked`:
   - If no active patient or no selections, do nothing.
   - Cast `GetOwningPlayer()` to `AEMRPlayerController` and call `Server_CompleteReceptionTask(ActivePatient, SelectedTags, false)`.
   - Broadcast `OnCloseRequested` to hide the panel via `UEMRTriageMainWidget`.

### WorldEvents
- Client UI triggers `AEMRPlayerController::Server_CompleteReceptionTask` with selected exam tags.
- Server uses `UEMRExamQueueSubsystem::AddPatientToExamQueue`, applying queue and phase tags and assigning waiting seats; reception machine clears occupied patient as part of the existing flow.

### Critical Constraints
- UI must not mutate authoritative gameplay state directly; use server RPC.
- Validate remains disabled if no exams are selected.
- Selection state resets whenever the panel is opened or closed.
- No exams are preselected or disabled by default.

### Edge Cases
- Active patient is null (ignore exam/validate clicks).
- Owning player controller is not `AEMRPlayerController` (log and abort validate).
- Any bound button is missing (skip binding without crashing).

### Acceptance Criteria
- Clicking any exam button toggles its selected state (multiple can be selected).
- Validate is disabled when no exam is selected; enabled when at least one exam is selected.
- Clicking Validate assigns all currently selected exams to the patient.
- After Validate succeeds, the detail panel hides.
- Clicking Close always hides the detail panel and does not assign exams.
- If the player reopens the same patient, the selection state is reset (no exams preselected).
- No exam button is disabled or preselected by default.

---

## Assumptions
- [x] `UCommonButtonBase::SetIsSelected(bool)` exists in UE 5.7 and is safe to call for CommonUI buttons.
- [x] Lab analyzer selection maps to `EMRTags::Abilities::Exam::LabAnalyzer::Root` (matches reception machine widget).
- [ ] `Server_CompleteReceptionTask` is acceptable for triage use and its reception-machine side effects are desired.

---

## Rejected Approaches

### Approach: Add a new triage-specific server RPC
**Tried**: Considered adding a new `Server_SubmitTriageExams` RPC on the player controller.
**Failed because**: Existing `Server_CompleteReceptionTask` already performs the required exam queue assignment and keeps logic centralized.
**Lesson**: Prefer reusing established exam queue entrypoints unless a triage-specific side effect is required.

---

## Prototype Validation

### Round 1
**Tested**: Temporary selection state + button bindings in `UEMRTriagePatientDetailWidget`, calling `Server_CompleteReceptionTask` and updating `SetIsSelected` / `SetIsEnabled`.
**Worked**: Verified `SetIsSelected` exists in UE 5.7 CommonUI headers; exam tags are available in `EMRTags`; server RPC signature matches.
**Failed**: Not compiled; UI styling relies on widget style to visually show selected state.
**Wrong Assumptions**: None found.
**Spec Changes**: Locked in use of `SetIsSelected` for selection feedback and `Server_CompleteReceptionTask` for queue submission.

### Round 2
**Tested**: Temporary calls to `SetIsSelected` and `SetIsEnabled` on `UEMRFrontendCommonButtonBase` in `NativeConstruct`.
**Worked**: Confirmed CommonUI button API usage mirrors existing widgets and can be invoked without additional includes.
**Failed**: Not compiled.
**Wrong Assumptions**: None found.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and prototype validation (Round 1).

### v2
- Revalidated CommonUI button API usage (Round 2).

---

## Blocker
