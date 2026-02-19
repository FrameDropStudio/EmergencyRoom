# Feature: Fix Reception Widget

## Status: APPROVED

## Requirements

### Problem
After a player validates exams for one patient and then selects a new patient, exam buttons can still appear visually selected from the previous patient. This creates confusion about what is currently selected for the new patient.

### What the Player Can Do
The player can move from one patient to another and always see a clean exam selection state for the newly opened patient detail panel.
When a reception case is validated successfully and the panel is closed/reopened for another patient, the new patient starts with no exam preselected.
The reset behavior matches what the player already experiences when using the cancel/close flow.

### Acceptance Criteria
- After selecting one or more exams for Patient A and validating successfully, opening Patient B shows all exam buttons in their default unselected visual state.
- The "No exam" option is not visually selected when opening a new patient unless the player selects it for that patient.
- Validate stays unavailable until the player makes a fresh choice for the current patient.
- Reset behavior is consistent with the existing cancel/close reset behavior.

### Out of Scope
- Changing exam validation rules or correctness logic.
- Changing server-side reception completion logic.
- Adding new triage UI features beyond fixing stale selection state/reset consistency.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Core exam selection, validate/cancel flow, and reception validation callback handling.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Declares selection state (`SelectedExamTags`, `bNoExamNeeded`) and relevant handlers.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Handles detail panel open/close and calls `ClearPatient()` on close.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - Common UI variant with the same panel open/close + `ClearPatient()` pattern.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Publishes reception validation results consumed by detail widget callback.

### Existing Patterns
- The detail widget already centralizes state reset through `ResetExamSelection()` and `ClearPatient()`.
- On validation failure, the widget explicitly clears button visual selection before reset.
- Both triage main widgets rely on `OnCloseRequested` and then call `ClearPatient()` while collapsing the panel.

### Terminology
- "Reception validation result" = async success/failure callback after `Server_CompleteReceptionTask`.
- "Exam selection" = selected gameplay tags plus corresponding button visual state.
- "No exam" = special mutually exclusive exam choice.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp`

### Data Structures
Use the existing widget state model; no new classes or replicated structures are introduced.

```cpp
// Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp
void UEMRTriagePatientDetailWidget::ResetExamSelection()
{
    SelectedExamTags.Reset();
    bNoExamNeeded = false;

    for (const TPair<FGameplayTag, TObjectPtr<UEMRFrontendCommonButtonBase>>& Pair : ExamButtonMap)
    {
        if (Pair.Value)
        {
            Pair.Value->ClearSelection();
        }
    }

    UpdateExamButtonSelectionState();
}
```

```cpp
// Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp
void UEMRTriagePatientDetailWidget::HandleReceptionValidationResult(AEMRPatient* Patient, bool bSuccess)
{
    if (!ActivePatient.IsValid() || ActivePatient.Get() != Patient)
    {
        return;
    }

    bWaitingValidationResult = false;
    if (bSuccess)
    {
        OnCloseRequested.Broadcast();
        return;
    }

    // ResetExamSelection now owns both logical and visual reset.
    ResetExamSelection();
    UpdateValidateButtonState();
}
```

### Implementation Steps
1. Update `ResetExamSelection()` to clear both selection data (`SelectedExamTags`, `bNoExamNeeded`) and button visual selected state (`ClearSelection()` over `ExamButtonMap`).
2. Keep `UpdateExamButtonSelectionState()` focused on enable/disable logic only.
3. Remove the duplicated button-clear loop from `HandleReceptionValidationResult()` failure path and rely on `ResetExamSelection()` as the single reset source.
4. Verify compile for `EMRTriagePatientDetailWidget.cpp`.
5. Validate in-game flow:
   - select exams on Patient A
   - validate success
   - open Patient B
   - confirm all exam buttons are visually unselected and validate is disabled until a new choice.

### WorldEvents
- No gameplay WorldEvents are added or changed.
- No server-authoritative state mutation path is changed.
- Change is UI-local to button visual reset consistency inside the detail widget.

### Critical Constraints
- Do not modify reception validation authority/RPC flow (`Server_CompleteReceptionTask` and result callback contract remain unchanged).
- Keep reset behavior centralized so all existing reset entry points (`SetPatient`, `ClearPatient`, validation failure, close flow) remain consistent.
- Do not introduce direct gameplay mutations from widget button visual updates.

### Edge Cases
- Validation result arrives for a non-active patient: must remain ignored (existing guard unchanged).
- Closing and reopening panel without selecting exams: all exam buttons remain visually unselected.
- “No exam” previously selected on prior patient: must not appear selected for a newly opened patient.
- Repeated patient switching must not accumulate stale selected button visuals.

### Acceptance Criteria
- After successful validation on Patient A, opening Patient B shows all exam buttons in unselected visual state.
- The "No exam" button is unselected for a fresh patient unless the player selects it.
- Validate button stays disabled on newly opened patient until a new selection is made.
- Validation-failure reset behavior remains unchanged (still clears visuals and logical selection).

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UCommonButtonBase::ClearSelection()` is available in UE 5.7 CommonUI and callable from `UEMRFrontendCommonButtonBase` (validated against `CommonButtonBase.h/.cpp` and compile prototype).
- [x] `ResetExamSelection()` is already called from `SetPatient()` and `ClearPatient()`, so centralizing visual reset here covers success close + patient switch flow.
- [ ] Runtime widget blueprint style still maps selected state to the observed button color in packaged/PIE builds (needs in-editor validation).
- [ ] Both triage entry flows in use at runtime (`EMRTriageMainWidget` / `EMRCommonTriageMainWidget`) route through the same detail widget reset path in the target map setup.

## Rejected Approaches

### Approach: Drive selected visuals in `UpdateExamButtonSelectionState()` via `SetIsSelected(...)`
**Tried**: Prototype added explicit `SetIsSelected` for each exam button on every update.  
**Failed because**: While compile-feasible, it broadens behavior coupling and is unnecessary for the bug; the root issue is missing clear on reset transitions.  
**Lesson**: Prefer minimal, centralized reset fixes over continuously forcing selected visuals each update.

### Approach: Clear visuals only in success callback before closing panel
**Tried**: Considered adding success-only clear logic in `HandleReceptionValidationResult`.  
**Failed because**: It duplicates reset logic and leaves other reset entry points less reliable over time.  
**Lesson**: Keep a single reset authority (`ResetExamSelection`) and make all paths call it.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `EMRTriagePatientDetailWidget.cpp` that set button selected visuals explicitly in `UpdateExamButtonSelectionState()` using `SetIsSelected(...)`.  
**Worked**: Targeted Rider MCP build for `EMRTriagePatientDetailWidget.cpp` succeeded; CommonUI selected-state API is available and compile-safe.  
**Failed**: Approach was broader than required for this bug and not the minimal change path.  
**Wrong Assumptions**: Initial assumption that persistent color required forcing selected state each update was unnecessary.  
**Spec Changes**: Shifted plan to central reset ownership instead of per-update selected-state forcing.

### Round 2
**Tested**: Temporary prototype centralizing `ClearSelection()` inside `ResetExamSelection()` and removing duplicate clear loop from validation-failure handler.  
**Worked**: Targeted Rider MCP build for `EMRTriagePatientDetailWidget.cpp` succeeded; approach is compile-safe and aligns with existing reset call paths (`SetPatient`, `ClearPatient`).  
**Failed**: Runtime/PIE behavior not exercised in this architecture phase.  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Finalized minimal implementation around `ResetExamSelection()` as single logical+visual reset authority.

## Changelog
- v0.1: Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- v0.2: Added Round 2 validation and finalized centralized reset strategy in `ResetExamSelection()`.
- v0.2-note: `specs/README.md` was not present in this repository; existing spec conventions were followed.
