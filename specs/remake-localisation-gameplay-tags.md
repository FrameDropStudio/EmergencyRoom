# Feature: Remake localisation gameplay tags

## Status: APPROVED

## Requirements

### Problem
The current gameplay-tag localization content is outdated and overly broad, which makes key medical UI text harder to maintain and less reliable for player-facing readability.

### What the Player Can Do
- The player can read clear, human-readable, localization-ready labels on the triage patient card for:
  - blood type
  - symptoms
  - pathologies
- The player can read clear, human-readable, localization-ready labels on the patient folder for:
  - blood type
  - patient type
  - symptoms
  - pathologies
- The player can read clear, human-readable, localization-ready labels on pathology reference papers for:
  - each pathology
  - required exams per pathology
  - required treatments per pathology

### Acceptance Criteria
- A new gameplay-tag localization dataset exists that contains only the tags needed by current player-facing features that already depend on this system.
- Existing features that currently use gameplay-tag localization continue to work with no behavior loss:
  - triage patient card
  - patient folder
  - pathology reference papers
- Triage patient card displays readable localized text for blood type, symptoms, and pathologies.
- Patient folder displays readable localized text for blood type, patient type, symptoms, and pathologies.
- Pathology reference papers display readable localized text for pathologies, required exams, and required treatments.
- The associated string table provides human-readable source strings for all included keys.
- The feature changes localization content, not core diagnosis/treatment gameplay logic.

### Out of Scope
- Localizing every gameplay tag in the whole project.
- Reworking GAS tag architecture.
- Changing pathology-to-exam or pathology-to-treatment gameplay rules.
- UI redesign beyond text content needed by existing consumers.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp` - Loads gameplay-tag localization DataTable and String Table, and serves all tag text lookups.
- `Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h` - API used by existing UI consumers.
- `Source/LOD/Public/Data/EMRTagsLocalizationTable.h` - Row schema for gameplay tag -> localization key mapping.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` - Player-visible triage card usage (blood type, symptoms, pathologies).
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - Triage card text widget bindings.
- `Source/LOD/Private/UI/Patient/EMRPatientFolderWidget.cpp` - Player folder usage (blood type, patient type, symptoms, pathologies).
- `Source/LOD/Private/UI/Reference/EMRPathologyReferencePaperWidget.cpp` - Reference paper usage (pathologies, required exams, required treatments).
- `Source/LOD/Public/UI/Reference/EMRPathologyReferencePaperWidget.h` - Reference paper display contract.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - Pathology->required exams tag source schema.
- `Source/LOD/Public/Data/EMRTreatmentForPathologyMapping.h` - Pathology->treatments tag source schema.
- `Content/EmergencyRoom/Localization/DT_Localization_GameplayTags.uasset` - Existing gameplay-tag localization mapping asset.
- `Content/EmergencyRoom/Localization/ST_GameplayTags.uasset` - Existing gameplay-tag string table asset.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Core/Public/Internationalization/StringTableRegistry.h` - Confirms public runtime API for string table entry injection (`Internal_SetLocTableEntry`).
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Core/Public/Internationalization/StringTableCore.h` - Confirms table entry API contract and key type (`FTextKey`).

### Existing Patterns
- All listed UI consumers get tag labels through `UEMRLocalizationSubsystem`.
- Localization flow is tag -> localization key (DataTable) -> localized/source text (String Table).
- Missing entries fall back to readable tag-leaf text in subsystem/widget fallback paths.
- Reference paper content is built from pathology mapping DataTables and localized per tag.

### Terminology
- `Blood type`: patient blood group gameplay tags shown in triage and folder UI.
- `Patient type`: patient classification gameplay tags shown in folder UI.
- `Pathology`: diagnosis gameplay tags shown in triage/folder and used in reference papers.
- `Symptoms`: symptom gameplay tags shown in triage/folder.
- `Required exams` / `Required treatments`: mapped requirement tags shown on pathology reference papers.
- `Gameplay-tag localization mapping`: the tag-to-localization-key table consumed by `UEMRLocalizationSubsystem`.

---

## User Feedback
- "I don't want you to add all the LabAnalyzer ones because we won't use them."

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h`
- `Content/EmergencyRoom/Localization/DT_Localization_GameplayTags_Remake.uasset` (new)
- `Content/EmergencyRoom/Localization/ST_GameplayTags_Remake.uasset` (new)
- `Saved/TagLocalizationAudit.json` (generated verification artifact, not shipped)

### Data Structures
```cpp
// Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp
namespace
{
	struct FEMRRuntimeStringTableEntry
	{
		const TCHAR* Key;
		const TCHAR* SourceString;
	};

	static const FEMRRuntimeStringTableEntry RuntimeGameplayTagEntries[] =
	{
		{ TEXT("Treatment_IntravenousMedication"), TEXT("Intravenous Medication") },
		{ TEXT("Treatment_OralMedication"), TEXT("Oral Medication") },
		{ TEXT("Pathology_LeftAnkleSprain"), TEXT("Left Ankle Sprain") },
		{ TEXT("Pathology_LeftArmFracture"), TEXT("Left Arm Fracture") },
		{ TEXT("Pathology_LeftKneeDislocation"), TEXT("Left Knee Dislocation") },
		{ TEXT("Pathology_LeftLegFracture"), TEXT("Left Leg Fracture") },
		{ TEXT("Pathology_LeftShoulderDislocation"), TEXT("Left Shoulder Dislocation") },
		{ TEXT("Pathology_RightAnkleSprain"), TEXT("Right Ankle Sprain") },
		{ TEXT("Pathology_RightArmFracture"), TEXT("Right Arm Fracture") },
		{ TEXT("Pathology_RightKneeDislocation"), TEXT("Right Knee Dislocation") },
		{ TEXT("Pathology_RightLegFracture"), TEXT("Right Leg Fracture") },
		{ TEXT("Pathology_RightShoulderDislocation"), TEXT("Right Shoulder Dislocation") },
	};
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp
void UEMRLocalizationSubsystem::RegisterRuntimeStringTableEntries() const
{
	if (GameplayTagsStringTableId.IsNone())
	{
		return;
	}

	if (!FStringTableRegistry::Get().FindStringTable(GameplayTagsStringTableId))
	{
		return;
	}

	for (const FEMRRuntimeStringTableEntry& Entry : RuntimeGameplayTagEntries)
	{
		FStringTableRegistry::Get().Internal_SetLocTableEntry(
			GameplayTagsStringTableId,
			FTextKey(Entry.Key),
			Entry.SourceString
		);
	}
}
```

### Implementation Steps
1. Generate required tag inventory by union of:
- `UEMRPatientData` assets under `/Game/EmergencyRoom/Characters/AI/Patient/Pathologies` (`type`, `pathologies`, `symptoms`)
- `DA_PatientIdentityPool` blood types
- `DT_ExamRequiredForPathologyMapping` pathology and required exam tags
- `DT_TreatmentForPathology` pathology and treatment tags
2. Apply explicit exclusion list from user feedback:
- exclude `EMR.Abilities.Exam.LabAnalyzer.*` tags from the remake localization dataset
- keep existing runtime fallback behavior for these excluded tags if they are ever encountered
3. Create new DataTable asset:
- duplicate `/Game/EmergencyRoom/Localization/DT_Localization_GameplayTags`
- save as `/Game/EmergencyRoom/Localization/DT_Localization_GameplayTags_Remake`
- replace its rows with scoped tags after exclusions (95 from audit + feedback)
4. Create new StringTable asset:
- duplicate `/Game/EmergencyRoom/Localization/ST_GameplayTags`
- save as `/Game/EmergencyRoom/Localization/ST_GameplayTags_Remake`
5. Populate new DT rows:
- reuse existing keys from old DT for mapped tags
- generate deterministic new keys for remaining missing tags:
  - `EMR.Abilities.Treatment.IntravenousMedication` -> `Treatment_IntravenousMedication`
  - `EMR.Abilities.Treatment.OralMedication` -> `Treatment_OralMedication`
  - `EMR.Patient.Pathology.Left*`/`Right*` -> `Pathology_Left*`/`Pathology_Right*`
6. Update localization subsystem defaults:
- `GameplayTagLocalizationTable` default path -> `DT_Localization_GameplayTags_Remake`
- `GameplayTagsStringTableId` default path -> `ST_GameplayTags_Remake`
7. Add runtime registration in localization subsystem:
- when loading localization cache, ensure new keys missing from duplicated string table are registered via `Internal_SetLocTableEntry`
- source strings use the human-readable values listed in `RuntimeGameplayTagEntries`
8. Keep existing fallback behavior unchanged:
- unresolved tags still use `GetFallbackTagName`
- no caller-side changes in triage card, patient folder, or pathology reference paper widgets
9. Save generated audit to `Saved/TagLocalizationAudit.json` for traceability (non-shipping artifact)

### WorldEvents
- No WorldEvents are added or changed.
- No gameplay-authoritative state mutation is introduced.
- Changes are limited to localization content resolution at UI rendering time.

### Critical Constraints
- Preserve all existing `UEMRLocalizationSubsystem` consumers (triage patient card, patient folder, pathology reference papers) without API changes.
- Keep gameplay logic and data mappings unchanged (diagnosis, exams, treatments).
- Use a scoped localization dataset (required tags only) rather than a full-tag import.
- Respect user scope decision: do not add `EMR.Abilities.Exam.LabAnalyzer.*` entries to the remake localization dataset.
- Ensure new missing tags render as human-readable strings through string-table-backed resolution path (asset key or runtime key injection), not only raw fallback where avoidable.
- Keep subsystem fallback path as final safety net.

### Edge Cases
- If new assets fail to load, subsystem logs error and falls back to existing tag leaf behavior.
- If duplicated string table does not contain generated keys, runtime key registration guarantees readable source strings for those keys.
- If a future gameplay tag appears in mappings but is absent from remake DT, UI still degrades gracefully through existing fallback logic.
- If excluded `EMR.Abilities.Exam.LabAnalyzer.*` tags are encountered, they intentionally render through existing fallback behavior (not explicit remake table entries).
- If localization gather pipeline later requires translating runtime-injected keys, they must be migrated into the `ST_GameplayTags_Remake` asset entries.

### Acceptance Criteria
- `DT_Localization_GameplayTags_Remake` exists and contains only tags required by triage card, patient folder, and pathology reference papers.
- `DT_Localization_GameplayTags_Remake` excludes `EMR.Abilities.Exam.LabAnalyzer.*` by explicit user decision.
- `ST_GameplayTags_Remake` exists and is the table used by `UEMRLocalizationSubsystem`.
- Existing mapped tags resolve through string table keys as before.
- Previously missing in-scope tags (12 after LabAnalyzer exclusion) resolve to human-readable strings via generated keys and runtime string-table registration.
- Triage patient card, patient folder, and pathology reference paper continue to show readable labels for all relevant tags.

## Assumptions
<!-- Developer validates during implementation -->
- [x] DataTable replacement via `DataTableFunctionLibrary.fill_data_table_from_json_string` is reliable for `FEMRGameplayTagLocalizationEntry` rows.
- [x] Duplicating `UStringTable` assets via `AssetTools.duplicate_asset` is supported in editor scripting.
- [x] Runtime string table entry injection through `FStringTableRegistry::Internal_SetLocTableEntry` compiles and can be invoked from `UEMRLocalizationSubsystem`.
- [ ] Runtime-injected entries are acceptable for downstream localization pipeline in the current project workflow.
- [ ] No other production UI path depends on old localization rows outside this feature scope.

## Rejected Approaches

### Approach: Keep old DT and filter at runtime in subsystem
**Tried**: Leaving full DT asset unchanged and filtering tags in code during load.
**Failed because**: Does not create a new curated localization dataset asset as requested and keeps long-term content debt.
**Lesson**: Curated content must live in authored assets, not only transient runtime filters.

### Approach: Rely only on fallback tag-leaf rendering for missing required tags
**Tried**: Keeping missing tags out of new DT and using existing fallback behavior.
**Failed because**: Produces readable strings but not string-table-backed entries for those required tags.
**Lesson**: Missing required tags need deterministic localization keys plus source strings to stay localization-ready.

### Approach: Modify old `ST_GameplayTags` in place
**Tried**: Reusing existing table directly and editing it as the primary asset.
**Failed because**: Requirement asks for remade assets and we need a scoped, explicit replacement set.
**Lesson**: Create dedicated remake assets and point subsystem defaults to them.

## Prototype Validation

### Round 1
**Tested**: Editor-scripted duplication of `DT_Localization_GameplayTags` and `ST_GameplayTags`, replacement of DT rows via JSON fill, and cleanup; temporary compile prototype for runtime string-table entry injection.
**Worked**: DT duplication + JSON refill succeeded (`fill_data_table_from_json_string` true); ST duplication succeeded; prototype C++ injection compiled successfully with Rider build.
**Failed**: Initial assumption that existing DT already covered all required tags was false (18 required tags missing from old mapping).
**Wrong Assumptions**: Required tag coverage was complete in legacy localization content.
**Spec Changes**: Added deterministic key generation + runtime string-table entry registration for the 18 missing required tags.

### Round 2
**Tested**: Deterministic key generation collision check against existing keys; full 101-row DT synthesis prototype using generated/migrated keys.
**Worked**: No duplicate keys; no key collisions with existing `ST_GameplayTags`; full DT synthesis succeeded with 101 rows and saved/deleted cleanly.
**Failed**: None.
**Wrong Assumptions**: None introduced in this round.
**Spec Changes**: Simplified runtime registration algorithm to unconditional `Internal_SetLocTableEntry` for the generated key set, removing unnecessary table-entry existence checks.

### Round 3
**Tested**: Post-feedback rescoping to exclude `EMR.Abilities.Exam.LabAnalyzer.*`, then re-ran count and key-collision validation.
**Worked**: Scoped set is 95 tags (from 101), with 12 missing in-scope tags; generated keys still have zero duplicates and zero collisions with existing string-table keys.
**Failed**: None.
**Wrong Assumptions**: Previous assumption that all required exam tags should be explicitly remade is no longer valid given user scope feedback.
**Spec Changes**: Removed LabAnalyzer entries from remake dataset and runtime injection list; preserved fallback behavior for those excluded tags.

### Round 4
**Tested**: Full DataTable synthesis prototype for the post-feedback scope (95 rows) using deterministic keys.
**Worked**: `fill_data_table_from_json_string` succeeded; synthesized table exported as 95 rows and cleanup succeeded.
**Failed**: None.
**Wrong Assumptions**: None introduced in this round.
**Spec Changes**: Locked scoped row count and acceptance criteria to the feedback-approved no-LabAnalyzer scope.

## Changelog
- v0.1 (Architect Round 1): Added full technical spec, assumptions, rejected approaches, and prototype validation outcomes.
- v0.2 (Architect Round 2): Validated key strategy and full-table synthesis; simplified runtime entry registration behavior.
- v0.3 (Architect Round 3): Incorporated user feedback to exclude LabAnalyzer exam tags and revalidated counts/collisions.
- v0.4 (Architect Round 4): Validated full post-feedback 95-row DT synthesis flow.
