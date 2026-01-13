# Feature: Emergency book

## Status: APPROVED

## Requirements

### Problem
The Emergency Book list is too long because Lab Analyzer exams are shown as many individual items, making the UI harder to scan.

### What the Player Can Do
The player can view Emergency Book entries where Lab Analyzer-related exams are represented by a single localized "Lab Analyzer" label instead of multiple individual Lab Analyzer exam names.

### Acceptance Criteria
- For any pathology entry that includes one or more Lab Analyzer exams, the exams list shows a single localized "Lab Analyzer" label instead of the individual Lab Analyzer exam names.
- Non–Lab Analyzer exams remain listed individually as before.
- If a pathology has only Lab Analyzer exams, the exams list shows only the localized "Lab Analyzer" label.
- The change affects only the Emergency Book display and does not alter gameplay or exam logic.

### Out of Scope
- Changing which exams are required for a pathology.
- Changing any gameplay logic, exam availability, or Lab Analyzer machine behavior.
- Changes to other UI screens outside the Emergency Book.

### Open Questions
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Builds exam list text from gameplay tags (`BuildListText`) and assembles entries for the list.
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Defines `FEmergencyBookEntry` and the list text fields shown in the UI.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookEntryWidget.cpp` - Binds `ExamsText` and `TreatmentsText` to UI text blocks.
- `Source/LOD/Public/GAS/EMRTags.h` + `Source/LOD/Private/GAS/EMRTags.cpp` - Defines Lab Analyzer root and sub-exam gameplay tags.

### Existing Patterns
- Emergency Book builds display text via `BuildListText` using `UEMRLocalizationSubsystem::GetLocalizedList` with the gameplay tag list.

### Terminology
- "Lab Analyzer" exams are under the gameplay tag namespace `EMR.Abilities.Exam.LabAnalyzer.*` with a root tag for Lab Analyzer itself.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Collapse Lab Analyzer exam tags in `BuildListText` for display.
- `Source/LOD/Public/GAS/EMRTags.h` - Reference `EMRTags::Abilities::Exam::LabAnalyzer::Root` (include only; no changes expected).

### Data Structures
// No new structs or classes. Use existing `FGameplayTagContainer` and tag utilities.

### Implementation Steps
1. In `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp`, include `GAS/EMRTags.h`.
2. Update `UEMREmergencyBookWidget::BuildListText` to create a display tag list:
   - Build a `TArray<FGameplayTag>` from `Tags`.
   - Filter any tag that `MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root)`.
   - Insert the Lab Analyzer root tag once at the position of the first Lab Analyzer tag found (preserve relative order of other tags).
3. Use the filtered list for `LocalizationSubsystem->GetLocalizedList(...)` or fallback to `ToStringSimple()` when localization is unavailable.
4. Keep the early return for empty `Tags` to avoid displaying a "none" label in the Emergency Book.

### WorldEvents
// None. This is UI display-only.

### Critical Constraints
- Display-only change: do not mutate `RequiredExams` or any gameplay data.
- Use localized tag text for the Lab Analyzer label.
- Do not alter any non-Lab Analyzer exam display behavior.

### Edge Cases
- `Tags` contains only Lab Analyzer sub-tags → display list becomes a single Lab Analyzer label.
- `Tags` contains both Lab Analyzer and non-Lab Analyzer exams → show non-Lab Analyzer exams plus a single Lab Analyzer label at the position of the first Lab Analyzer exam.
- Localization subsystem missing or tag not found → fallback tag name should still show "LabAnalyzer" (from tag name).
- If Lab Analyzer root tag already appears in `Tags`, it should still only display once.

### Acceptance Criteria
- For any pathology entry that includes one or more Lab Analyzer exams, the exams list shows a single localized "Lab Analyzer" label instead of the individual Lab Analyzer exam names.
- Non–Lab Analyzer exams remain listed individually as before.
- If a pathology has only Lab Analyzer exams, the exams list shows only the localized "Lab Analyzer" label.
- The change affects only the Emergency Book display and does not alter gameplay or exam logic.

---

## Assumptions
- [ ] `EMRTags::Abilities::Exam::LabAnalyzer::Root` is a valid gameplay tag present in localization tables.
- [ ] `BuildListText` is used only for Emergency Book display text (no gameplay logic depends on it).

---

## Rejected Approaches
### Approach: Modify exam requirement data to use only the Lab Analyzer root tag
**Tried**: Not implemented.
**Failed because**: Would change gameplay data and remove the distinction between Lab Analyzer sub-exams outside the Emergency Book.
**Lesson**: Keep the collapse strictly in UI display formatting.

---

## Prototype Validation
### Round 1
**Tested**: Drafted a `BuildListText` filter to remove Lab Analyzer sub-tags and insert the root tag once for display.
**Worked**: Tag filtering with `MatchesTag(LabAnalyzerRoot)` is feasible with existing tag APIs.
**Failed**: Not compiled; no runtime validation.
**Wrong Assumptions**: None found.
**Spec Changes**: Added ordered insertion requirement to preserve display ordering.

### Round 2
**Tested**: Prototyped an ordered insert strategy to place the Lab Analyzer label where the first Lab Analyzer exam appeared.
**Worked**: `LabInsertIndex` approach keeps other tag ordering intact while collapsing Lab Analyzer.
**Failed**: Not compiled; no runtime validation.
**Wrong Assumptions**: None found.
**Spec Changes**: Clarified ordered insertion in Implementation Steps.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.

### v2
- Added Prototype Validation Round 2 with ordered insertion confirmation.

---

## Blocker
