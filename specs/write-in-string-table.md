# Feature: Write in String Table

## Status: APPROVED

## Requirements

### Problem
Localization source text authored by the team can appear to revert after play sessions, which breaks trust in the localization workflow and risks showing outdated text in game.

### What the Player Can Do
The player sees the exact localized text authored in configured string tables, with no runtime code overriding those entries.
If a localization key is missing, the player sees the existing missing-entry behavior from Unreal/string-table lookup rather than a hardcoded replacement injected by runtime code.

### Acceptance Criteria
- Runtime code does not modify entries in any localization string table (`ST_GameplayTags_Remake`, `ST_UI`, or any configured replacement) during game startup, play, or reload.
- Gameplay-tag localization reads from configured assets but performs no runtime string-table writes.
- Missing string-table keys are not auto-created or overwritten by gameplay code.
- Current lookup behavior remains functional for existing valid keys.
- If no definitive runtime write path is found during implementation, targeted diagnostics may be added to investigate reversion points, but no new missing-key logs are added once runtime string-table writes are removed.

### Out of Scope
- Creating a new localization pipeline.
- Bulk rewriting localization content.
- Changing localization authoring tools outside what is needed to stop runtime mutation.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp` - includes runtime write path via `RegisterRuntimeStringTableEntries()` and `FStringTableRegistry::Internal_SetLocTableEntry(...)`.
- `Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h` - declares the runtime registration function tied to gameplay-tag localization flow.
- `Source/LOD/Public/Subsystems/EMRLocalizationDeveloperSettings.h` - defines the `Localization Settings` editor category and configured string-table references.
- `Source/LOD/Private/Subsystems/EMRLocalizationDeveloperSettings.cpp` - maps configured string-table soft references into runtime table IDs.
- `Config/DefaultGame.ini` - binds `GameplayTagStringTable` and `UIStringTable` to `ST_GameplayTags_Remake` / `ST_UI`.
- `Config/DefaultEditor.ini` - contains Unreal Localization target settings (editor localization config, not runtime gameplay lookup logic).

### Existing Patterns
- UI text retrieval consistently uses `FText::FromStringTable` read-only access.
- Gameplay-tag localization currently performs a read flow plus a runtime write/injection step, which conflicts with the requirement that runtime must never modify string tables.

### Terminology
- `ST_GameplayTags_Remake` = gameplay tag localization string table.
- `ST_UI` = UI localization string table.
- `Localization Settings` = project developer settings used to select localization assets.

---

## User Feedback
- "We should never modify any string table during runtime."
- "If there is a missing key we should do nothing, we should let the string table tell us that there is a missing entry."
- "If you don't find any clear problem then you can add logs to find it."
- "Should not add logs for missing keys after removing runtime string table writes."

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h`

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h
private:
    void LoadLocalizationTable();
    FGameplayTag ResolveLocalizationTag(const FGameplayTag& Tag) const;
```

```cpp
// Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp
void UEMRLocalizationSubsystem::LoadLocalizationTable()
{
    // Keep DataTable cache loading and string-table availability checks.
    // Do not mutate string table entries at runtime.
}

FText UEMRLocalizationSubsystem::GetLocalizedTag(const FGameplayTag& Tag) const
{
    // If Tag -> LocalizationKey exists:
    // return FText::FromStringTable(GameplayTagsStringTableId, *LocalizationKey);
    // without runtime source-string injection or missing-key replacement logic.
}
```

### Implementation Steps
1. Remove runtime string-table mutation path from localization subsystem:
- Remove `RegisterRuntimeStringTableEntries()` declaration from `EMRLocalizationSubsystem.h`.
- Remove `RegisterRuntimeStringTableEntries()` definition from `EMRLocalizationSubsystem.cpp`.
- Remove hardcoded `RuntimeGameplayTagEntries` table and related helper types/includes used only for runtime injection.
2. Update localization loading flow in `LoadLocalizationTable()`:
- Keep existing checks for configured `GameplayTagsStringTableId` and table existence.
- Remove the branch that invokes runtime entry registration.
3. Update missing-key behavior in `GetLocalizedTag()`:
- Keep DataTable mapping lookup (`Tag -> LocalizationKey`).
- For mapped keys, return `FText::FromStringTable(GameplayTagsStringTableId, *LocalizationKey)` directly.
- Remove custom "missing key" override branch that replaces result with `[MISSING_LOCALIZATION: ...]`.
- Do not add new missing-key logging.
4. Keep non-string-table edge behavior unchanged:
- If tag mapping is missing from the localization DataTable, keep existing fallback for unresolved tags.
5. Validate by compile/build after code change.

### WorldEvents
- No WorldEvents are added or modified.
- No gameplay-authoritative replicated state is changed.
- This feature is read-path localization behavior only.

### Critical Constraints
- Runtime must never call APIs that mutate string-table entries (`Internal_SetLocTableEntry` or equivalent).
- `ST_GameplayTags_Remake` and `ST_UI` remain selected via existing developer settings/config only.
- No new missing-key logs are introduced after removing runtime write behavior.
- Existing localization consumers keep using the same subsystem/public API.

### Edge Cases
- If `GameplayTagsStringTableId` is unset or points to a missing table, keep existing error reporting behavior.
- If `LocalizationKey` exists but entry is absent in string table, subsystem must return engine/string-table default missing-entry behavior (no custom replacement injection).
- If tag is missing from DataTable mapping, existing fallback behavior for unresolved tags remains unchanged.

### Acceptance Criteria
- No runtime code in project mutates configured string tables.
- `UEMRLocalizationSubsystem` no longer injects hardcoded entries into `GameplayTagsStringTableId`.
- For mapped keys, localization text is read directly from string table at runtime.
- Missing string-table entries are handled by default string-table behavior, not custom replacement text.
- Project builds successfully after change.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRLocalizationSubsystem::RegisterRuntimeStringTableEntries()` is the only runtime C++ path currently mutating gameplay-tag string-table entries.
- [x] Disabling runtime write behavior compiles cleanly for `EMRLocalizationSubsystem.cpp`.
- [x] Returning direct `FText::FromStringTable(...)` for mapped keys (without custom missing-key replacement) compiles cleanly.
- [ ] Existing UI/UX can accept Unreal default missing string-table entry behavior for mapped-but-missing keys.
- [ ] No blueprint/editor utility script outside `Source/` mutates these string tables at runtime.

## Rejected Approaches

### Approach: Keep runtime injection but guard behind a bool/config
**Tried**: Prototype thought experiment with conditional writes.
**Failed because**: Requirement is absolute: no runtime string-table mutation.
**Lesson**: Any runtime write path violates feature intent even if disabled by default.

### Approach: Keep custom missing-key replacement text
**Tried**: Preserve `[MISSING_LOCALIZATION: ...]` branch while removing writes.
**Failed because**: User requested to let string table behavior surface missing entries without extra replacement logic.
**Lesson**: For mapped keys, retrieval path must be read-only and transparent.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `EMRLocalizationSubsystem.cpp` where `RegisterRuntimeStringTableEntries()` was made no-op.
**Worked**: Targeted build of `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp` succeeded (Rider MCP build).
**Failed**: None.
**Wrong Assumptions**: None.
**Spec Changes**: Locked architecture around full removal of runtime string-table injection path.

### Round 2
**Tested**: Temporary prototype removing custom missing-key replacement branch in `GetLocalizedTag()` while keeping direct `FText::FromStringTable(...)` lookup for mapped keys.
**Worked**: Targeted build of `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp` succeeded (Rider MCP build).
**Failed**: None.
**Wrong Assumptions**: None.
**Spec Changes**: Confirmed the no-runtime-write + no-custom-missing-key-replacement plan is technically feasible without API changes.

## Changelog
- v0.1 (Architect Round 1): Added technical spec to remove runtime string-table writes and align missing-key behavior with default string-table lookup behavior.
- v0.2 (Architect Round 2): Validated direct string-table lookup path without custom missing-key replacement and finalized implementation plan.
