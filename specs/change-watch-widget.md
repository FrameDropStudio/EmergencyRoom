# Feature: Change Watch Widget

## Status: APPROVED

## Requirements

### Problem
Players only need to know the current hour on the watch, but the display shows hours and minutes, which adds unnecessary detail.

### What the Player Can Do
When the player looks at the watch, they see only the current hour with a leading zero plus an AM/PM indicator.

### Acceptance Criteria
- The watch time display shows a single hour value (01–12) with an AM/PM indicator.
- Minutes are not visible anywhere in the watch time readout.
- The AM/PM indicator updates correctly as time progresses.
- Any separator/colon is handled by the widget layout (not by code).

### Out of Scope
- Changes to how time progresses in the game.
- Changes to other watch readouts (e.g., revenue, quota, reputation).
- New time formats beyond hour + AM/PM.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - Formats and updates the watch time display.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - Declares bound text fields for hours, minutes, and optional period.
- `Content/EmergencyRoom/UI/Gameplay/WBP_PlayerWatch.uasset` - UMG layout for the watch widget (contains the time text bindings).
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Creates and attaches the watch widget component.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares watch widget component/class references.

### Existing Patterns
- Watch time is driven by the Night Shift run state and updated in the widget tick.
- Time text updates only when cached values change.
- AM/PM support exists via an optional period text field.

### Terminology
- “Night Shift” / “Run” state: the game’s timed shift progression.
- “Watch widget”: the UMG widget class used on the player’s watch.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - Make minutes text binding optional so the widget can omit it.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - Format hours with leading zero, clear minutes, and keep AM/PM updates.
- `Content/EmergencyRoom/UI/Gameplay/WBP_PlayerWatch.uasset` - Hide/remove minutes text and ensure AM/PM text block is present/visible.

### Data Structures
```cpp
// Source/LOD/Public/UI/EMRPlayerWatchWidget.h
UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UTextBlock> Text_TimeMinutes;

// Text_TimePeriod already exists and remains optional.
```

```cpp
// Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp
void UEMRPlayerWatchWidget::UpdateWatchTime(float RemainingSeconds, float TotalDurationSeconds)
{
    if (!Text_TimeHours)
    {
        return;
    }

    const float ClampedDuration = FMath::Max(TotalDurationSeconds, 1.f);
    const float ClampedRemaining = FMath::Clamp(RemainingSeconds, 0.f, ClampedDuration);
    const float ElapsedSeconds = ClampedDuration - ClampedRemaining;
    const float NightSeconds = (ElapsedSeconds / ClampedDuration) * (12.f * 3600.f);

    const int32 TotalSeconds = (FMath::FloorToInt((20.f * 3600.f) + NightSeconds)) % (24 * 3600);
    const int32 Hour24 = TotalSeconds / 3600;
    const int32 Hour12 = (Hour24 % 12) == 0 ? 12 : (Hour24 % 12);
    const bool bIsPM = Hour24 >= 12;

    const bool bForcePeriodUpdate = (CachedHour == INDEX_NONE);

    if (CachedHour != Hour12)
    {
        CachedHour = Hour12;
        Text_TimeHours->SetText(FText::FromString(FString::Printf(TEXT("%02d"), Hour12)));
    }

    if (Text_TimeMinutes)
    {
        Text_TimeMinutes->SetText(FText::GetEmpty());
    }

    if (Text_TimePeriod && (bForcePeriodUpdate || bCachedIsPM != bIsPM))
    {
        bCachedIsPM = bIsPM;
        Text_TimePeriod->SetText(FText::FromString(bIsPM ? TEXT("PM") : TEXT("AM")));
    }
}
```

### Implementation Steps
1. Update `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` to mark `Text_TimeMinutes` as `BindWidgetOptional`.
2. Update `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp`:
   - Only require `Text_TimeHours` in `UpdateWatchTime`.
   - Format `Hour12` with a leading zero using `FString::Printf(TEXT("%02d"), Hour12)`.
   - Clear minutes text if the minutes widget exists.
3. Update `Content/EmergencyRoom/UI/Gameplay/WBP_PlayerWatch.uasset`:
   - Remove or hide the minutes text block.
   - Add/verify a `Text_TimePeriod` text block for AM/PM and keep it visible.
   - Add a static separator in the layout if desired (handled in editor).

### WorldEvents
- None. This is a UI-only change; no new GameplayMessage or delegate dispatch is added.

### Critical Constraints
- Do not change how time is calculated or progresses.
- Hour display must always be two digits (01–12).
- Minutes must not be visible; if the minutes text block exists, it must be cleared/hidden.
- AM/PM must update correctly without requiring a minutes text block to exist.

### Edge Cases
- `Text_TimeMinutes` removed in UMG: hours still update and no null access occurs.
- `Text_TimePeriod` missing: hours still update, AM/PM is skipped safely.
- Shift duration changes: existing clamping logic prevents divide-by-zero.
- Hour boundaries (12 AM/PM): hour remains “12” and uses correct AM/PM.

### Acceptance Criteria
- The watch time display shows a single hour value (01–12) with an AM/PM indicator.
- Minutes are not visible anywhere in the watch time readout.
- The AM/PM indicator updates correctly as time progresses.
- Any separator/colon is handled by the widget layout (not by code).

---

## Assumptions
- [x] `UEMRPlayerWatchWidget::UpdateWatchTime` is the sole formatter for the watch time display.
- [ ] `WBP_PlayerWatch` contains a `Text_TimePeriod` text block or will be updated in editor to add it.
- [ ] Removing/hiding the minutes text block does not break the desired layout (designer/editor validation).

---

## Rejected Approaches

### Approach: Keep minutes as a required binding and only hide in layout
**Tried**: Considered leaving `Text_TimeMinutes` as required and relying solely on UMG visibility.  
**Failed because**: If the minutes text is removed in the editor, `BindWidget` will fail and hours will no longer update.  
**Lesson**: Minutes must be optional at the C++ level to avoid binding failures when the widget is simplified.

---

## Prototype Validation

### Round 1
**Tested**: Adjusted `UpdateWatchTime` to format hours with `%02d`, allow missing minutes, and clear minutes text.  
**Worked**: The code compiled via project build (diagnostics limited) and the logic is valid in-place.  
**Failed**: None observed.  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed the need to make minutes optional and avoid gating updates on minutes.

### Round 2
**Tested**: Marked `Text_TimeMinutes` as `BindWidgetOptional` and applied the final `UpdateWatchTime` logic from the specs.  
**Worked**: The code compiled via project build (diagnostics limited) with the optional binding change.  
**Failed**: None observed.  
**Wrong Assumptions**: None.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and prototype validation round 1.

### v2
- Added prototype validation round 2 (optional minutes binding verified).

---

## Blocker
