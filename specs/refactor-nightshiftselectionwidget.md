# Feature: refactor NightShiftSelectionWidget

## Status: APPROVED

## Requirements

### Problem
Players must click each NightShift entry to see key details, which slows decision making and hides important info up front.

### What the Player Can Do
- The player can see each NightShift’s difficulty, reward, and map immediately when the list is shown.
- The player can compare NightShifts without clicking each one.
- Selecting a NightShift still chooses it for confirmation.

### Acceptance Criteria
- Every NightShift entry displays Difficulty, Reward, and Map by default.
- The info is visible as soon as the selection screen opens.
- The previous selection-panel metadata display is removed (no separate “selected info” area).
- Locked/unavailable NightShifts still display Difficulty, Reward, and Map.

### Out of Scope
- Changing how NightShifts are generated or unlocked.
- Altering gameplay rules, rewards, or difficulty data.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - Owns the current Difficulty/Reward/Map text widgets and selection flow.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - Sets metadata display on selection and clears it on refresh/cancel.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h` - Entry widget class where per-item UI can be added.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp` - Populates entry widget from list data.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftListDataObject.h` - Provides NightShift definition and unlock status to entries.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftListDataObject.cpp` - Initializes list data from NightShift definition.
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - NightShift data asset definition (source of all displayed metadata).
- `Content/EmergencyRoom/UI/Hub/WPB_CommonNightShiftSelection.uasset` - UMG layout for the selection screen where the old metadata panel lives.
- `Content/EmergencyRoom/UI/Hub/WBP_CommonNightShiftEntry.uasset` - UMG layout for each list entry, needs new fields for per-entry metadata.
- `Content/EmergencyRoom/Gameplay/NightShift/DA_NightShift_*.uasset` - NightShift data assets that must provide map display text.

### Existing Patterns
- Selection widget updates metadata display via `UpdateMetadataDisplay()` when selection changes.
- Entry widget updates UI from list data in `UpdateFromDataObject()`.

### Terminology
- NightShift = contract/mission offered in hub.
- "Unlocked" = selection allowed (used to gate confirm).

---

## User Feedback
- Use `HospitalLevel` from `UEMRNightShiftDefinition` to derive map display text (asset name is acceptable).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h`
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp`
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h`
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp`
- `Content/EmergencyRoom/UI/Hub/WBP_CommonNightShiftEntry.uasset`
- `Content/EmergencyRoom/UI/Hub/WPB_CommonNightShiftSelection.uasset`

### Data Structures
Add optional bound text blocks on the entry widget for difficulty, reward, and map.

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h
UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UCommonTextBlock> CommonTextBlock_Difficulty = nullptr;

UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UCommonTextBlock> CommonTextBlock_Reward = nullptr;

UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UCommonTextBlock> CommonTextBlock_Map = nullptr;
```

Update the entry widget to format and display NightShift metadata directly from the list data definition.

```cpp
// Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftEntryWidget.cpp
const UEMRNightShiftDefinition* Definition = CachedNightShiftData
	? CachedNightShiftData->GetDefinition()
	: nullptr;

if (CommonTextBlock_Difficulty)
{
	FText DifficultyText;
	if (Definition)
	{
		if (const UEnum* DifficultyEnum = StaticEnum<EEMRNightShiftDifficultyTier>())
		{
			DifficultyText = DifficultyEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->DifficultyTier));
		}
	}
	CommonTextBlock_Difficulty->SetText(DifficultyText);
}

if (CommonTextBlock_Reward)
{
	FText RewardText;
	if (Definition)
	{
		if (const UEnum* RevenueEnum = StaticEnum<EEMRNightShiftRevenuePotential>())
		{
			RewardText = RevenueEnum->GetDisplayNameTextByValue(static_cast<int64>(Definition->RevenuePotential));
		}
	}
	CommonTextBlock_Reward->SetText(RewardText);
}

if (CommonTextBlock_Map)
{
	FText MapText;
	if (Definition)
	{
		const FSoftObjectPath& MapPath = Definition->HospitalLevel.ToSoftObjectPath();
		if (!MapPath.IsNull())
		{
			const FString AssetName = MapPath.GetAssetName();
			MapText = FText::FromString(AssetName);
		}
	}
	CommonTextBlock_Map->SetText(MapText);
}
```

Remove selection-screen metadata bindings and update calls so there is no separate selected-info panel:

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h
// Remove:
// - CommonTextBlock_Difficulty
// - CommonTextBlock_Reward
// - CommonTextBlock_Map
// - UpdateMetadataDisplay(UEMRNightShiftDefinition*)

// Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp
// Remove:
// - UpdateMetadataDisplay(...) definition
// - Calls to UpdateMetadataDisplay(...) in RefreshNightShifts, UpdateSelectionFromItem, OnCancelClicked
```

### Implementation Steps
1. Update `UEMRCommonHubNightShiftEntryWidget` to bind and render Difficulty/Reward/Map using the NightShift definition values (enums + map asset name from `HospitalLevel`).
2. Update `WBP_CommonNightShiftEntry` to add three text blocks bound to the new properties (Difficulty/Reward/Map) and lay them out per design.
3. Remove metadata UI bindings from `UEMRCommonHubNightShiftSelectionWidget` and delete `UpdateMetadataDisplay` usage.
4. Update `WPB_CommonNightShiftSelection` to remove the old metadata panel so the selection screen no longer shows a separate details area.
5. Confirm selection and confirm-button flow are unchanged (only UI presentation moves to entries).

### WorldEvents
- None. This is UI-only and does not mutate gameplay state.

### Critical Constraints
- Difficulty/Reward/Map must be visible on every entry, including locked entries.
- Displayed map text must come from `UEMRNightShiftDefinition.HospitalLevel` (use its asset name).
- No gameplay state changes or new selection logic. UI reads existing NightShift data only.
- The old selection-panel metadata display must be removed from the selection screen.

### Edge Cases
- If a NightShift definition is missing, entry fields show empty text rather than crashing.
- If `HospitalLevel` is null, map text is empty.
- If enum display names are missing, the text remains empty (no fallback strings).

### Acceptance Criteria
- Each list entry shows NightShift difficulty, reward, and map immediately on open.
- Locked entries still show those three fields.
- The selection screen no longer shows a separate metadata panel tied to the selected entry.
- Displayed map text comes from `HospitalLevel` asset name.
- Selecting and confirming a NightShift behaves as before.

---

## Assumptions
- [x] `UEMRCommonHubNightShiftListDataObject` already exposes `GetDefinition()` and is available on entry widgets.
- [x] `UEMRNightShiftDefinition` contains `DifficultyTier`, `RevenuePotential`, and `HospitalLevel` used for display.
- [ ] `WBP_CommonNightShiftEntry` is the UMG blueprint used by `UEMRCommonHubNightShiftEntryWidget` and can be edited to add the new text bindings.
- [ ] `WPB_CommonNightShiftSelection` is the UMG blueprint used by `UEMRCommonHubNightShiftSelectionWidget` and can be edited to remove the metadata panel.

---

## Rejected Approaches

### Approach: Keep selection metadata panel and duplicate info in entries
**Tried**: Leaving the existing selected-info panel while also adding per-entry metadata.
**Failed because**: Requirement explicitly removes the old system and would create redundant, potentially conflicting UI.
**Lesson**: Only one source of NightShift metadata should exist in the selection UI.

---

## Prototype Validation

### Round 1
**Tested**: Moved Difficulty/Reward/Map formatting into `UEMRCommonHubNightShiftEntryWidget::UpdateFromDataObject`, added optional bound text blocks, and removed metadata calls/bindings in selection widget.
**Worked**: Entry widget can read `UEMRNightShiftDefinition` from the list data object and format difficulty/reward from enums.
**Failed**: None.
**Wrong Assumptions**: None.
**Spec Changes**: Map display uses `HospitalLevel` asset name.

---

## Changelog

### v0
- Initial draft.

### v1
- Added Technical Specs, assumptions, and prototype validation round 1.

### v2
- Added user feedback and revised Technical Specs to use `HospitalLevel` asset name for map display.

---

## Blocker
Cleared by user: UMG asset edits will be handled in Unreal Editor.
