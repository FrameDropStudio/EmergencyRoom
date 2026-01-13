# Feature: No exam logic

## Status: APPROVED

## Requirements

### Problem
Players can mark “No Exam” for patients who actually require exams, allowing treatment without completing required exams, which undermines the intended diagnosis flow.

### What the Player Can Do
- The player can still choose “No Exam” when triaging a patient.
- If a patient reaches treatment without completing all required exams, the team loses money and reputation.

### Acceptance Criteria
- When a patient that has required exams reaches treatment without completing all required exams, the team’s money decreases and reputation decreases.
- When a patient has no required exams, no penalty is applied.
- Penalty amounts are tunable per difficulty tier in the DifficultyTuning data asset.
- The penalty applies once per patient when they reach treatment with missing required exams, regardless of how they got there.

### Out of Scope
- Blocking the “No Exam” action or forcing exam selection.
- New UI feedback or notifications for the penalty.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - “No Exam” selection and submission path that calls `Server_CompleteReceptionTask`.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Stores `bNoExamNeeded` and selected exam tags.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `Server_CompleteReceptionTask` routes patients either to exam queue or directly to treatment.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - `BypassExamQueueToTreatment`, `DoesPatientSatisfyRequiredExams`, and required-exam lookup by pathology.
- `Source/LOD/Private/UI/Machines/Reception/EMRReceptionMachineTaskWidget.cpp` - Validates exam requirements from pathology mappings (good reference pattern).
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Difficulty tuning asset; currently has reputation penalties but no money penalty field.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Provides exam requirements data table used by reception widget.

### Existing Patterns
- Exam requirements are derived from pathology mappings in a data table (used in reception widget and exam queue subsystem).
- Money/reputation changes are applied via gameplay effects with SetByCaller tags (see treatment rewards and reputation penalty in game mode).

### Terminology
- “No Exam” = selecting the exam tag `EMR...Exam.None`.
- “Required exams” = exams derived from patient pathologies.
- “Bypass to treatment” = sending a patient directly to treatment without the exam queue.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - add per-difficulty penalty tuning and getters.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - add penalty helper declaration and per-patient guard set.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - apply penalty on treatment transition and move completed-tag cleanup.

### Data Structures
```cpp
// EMRDifficultyTuningData.h
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetMissingRequiredExamMoneyPenalty(EEMRNightShiftDifficultyTier Difficulty) const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetMissingRequiredExamReputationPenalty(EEMRNightShiftDifficultyTier Difficulty) const;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap MissingRequiredExamMoneyPenalties;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap MissingRequiredExamReputationPenalties;

// EMRExamQueueSubsystem.h
void ApplyMissingRequiredExamPenalty(AEMRPatient* Patient);

UPROPERTY()
TSet<TWeakObjectPtr<AEMRPatient>> PenalizedPatientsWithMissingExams;
```

### Implementation Steps
1. Extend `UEMRDifficultyTuningData` with two new difficulty-scalar maps and getters for missing-exam money/reputation penalties.
2. Add `ApplyMissingRequiredExamPenalty` and `PenalizedPatientsWithMissingExams` to `UEMRExamQueueSubsystem`.
3. Move `RemoveExamCompletedTagsFromPatient(Patient)` from `CompleteExamForPatient` into `TransitionPatientToTreatment` so completion tags are still present for the penalty check.
4. In `TransitionPatientToTreatment`, call `ApplyMissingRequiredExamPenalty` first, then clear completed tags, then run existing treatment transition logic.
5. In `ApplyMissingRequiredExamPenalty`:
   - Early-out if `Patient` is null, NetMode is client, or required exams are satisfied.
   - Get `AEMRNightShiftGameState`, `DifficultyTuning`, and difficulty tier from `CurrentNightShiftDefinition` (fallback to `Calm`).
   - Read penalty amounts from difficulty tuning; if both are zero, return.
   - Load `UEMREconomySystemGenerics` and apply `SpendMoneyEffect` and `RemoveReputationEffect` to Team ASC using SetByCaller magnitudes (negative values).
   - Add patient to `PenalizedPatientsWithMissingExams` to enforce “once per patient”.
6. Clear `PenalizedPatientsWithMissingExams` in `Deinitialize`.

### WorldEvents
- Apply `SpendMoneyEffect` to Team ASC with `EMRTags::SetByCaller::SpendMoney` (negative magnitude).
- Apply `RemoveReputationEffect` to Team ASC with `EMRTags::SetByCaller::RemoveReputation` (negative magnitude).

### Critical Constraints
- Penalty must be applied only on the server (authority/NetMode checks).
- Penalty must only occur when required exams are missing at treatment time.
- Penalty amounts must come from `UEMRDifficultyTuningData` (no hardcoded values).
- Do not block “No Exam” or change UI/UX.
- Avoid false penalties by checking missing exams before completed tags are cleared.

### Edge Cases
- `CurrentNightShiftDefinition` is null: default difficulty tier to `Calm`.
- Difficulty tuning not loaded: treat penalty values as zero.
- Economy config or effects missing: log warning and skip penalty.
- Team ASC missing: log warning and skip penalty.
- Patients with no required exams: no penalty.
- Ensure penalty is applied only once per patient.

### Acceptance Criteria
- When a patient that has required exams reaches treatment without completing all required exams, the team’s money decreases and reputation decreases.
- When a patient has no required exams, no penalty is applied.
- Penalty amounts are tunable per difficulty tier in the DifficultyTuning data asset.
- The penalty applies once per patient when they reach treatment with missing required exams, regardless of how they got there.

---

## Assumptions
- [x] `AEMRNightShiftGameState::GetCurrentNightShiftDefinition()` exposes `DifficultyTier` (validated via prototype).
- [x] `DoesPatientSatisfyRequiredExams` can be used to detect missing required exams before completed tags are cleared (validated via prototype).
- [ ] `UEMREconomySystemGenerics` is loaded at runtime and contains SpendMoney/RemoveReputation effects.
- [ ] `GE_Spend_Money` and `GE_Remove_Reputation` expect negative SetByCaller magnitudes for penalties (pattern inferred from existing code).
- [x] `TransitionPatientToTreatment` remains the only path into the treatment queue (validated via code search).

---

## Rejected Approaches

### Approach: Apply penalty in `TransitionPatientToTreatment` without moving completed-tag removal
**Tried**: Considered checking `DoesPatientSatisfyRequiredExams` inside `TransitionPatientToTreatment`.
**Failed because**: Completion tags are currently removed before transition, which would false-trigger penalties.
**Lesson**: The missing-exam check must occur before completion tags are cleared.

### Approach: Apply penalty only when “No Exam” is selected
**Tried**: Considered checking UI selection state or bypass path only.
**Failed because**: The requirement is “any time a patient reaches treatment with missing required exams,” independent of path.
**Lesson**: Enforcement must live in treatment transition logic.

---

## Prototype Validation

### Round 1
**Tested**: Added difficulty tuning getters/maps, added penalty helper in `UEMRExamQueueSubsystem`, moved completed-tag removal to transition, and applied money/reputation penalties using economy effects; validated via IDE inspections (`get_file_problems`).
**Worked**: No compile/inspection errors; approach is feasible with existing APIs.
**Failed**: None.
**Wrong Assumptions**: None found.
**Spec Changes**: Moved completed-tag cleanup into `TransitionPatientToTreatment` and added a per-patient penalty guard set.

### Round 2
**Tested**: Re-applied prototype changes and re-validated with IDE inspections; confirmed `AddPatientToTreatmentQueue` is only called from `UEMRExamQueueSubsystem` (via `rg` search).
**Worked**: No compile/inspection errors; transition remains the single entry point.
**Failed**: None.
**Wrong Assumptions**: None found.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation (round 1).

### v2
- Prototype validation round 2; confirmed treatment queue entry point.

---

## Blocker
