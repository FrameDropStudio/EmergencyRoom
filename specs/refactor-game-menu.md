# Feature: Refactor Game Menu

## Status: APPROVED

## Requirements

### Problem
Players can open the gameplay menu and see voice controls, but the current voice roster interaction is not aligned with the controller/gamepad behavior quality of the Options screen. This makes per-player proximity voice adjustment less reliable during gameplay.

### What the Player Can Do
- The player can open the gameplay menu and navigate `Main Menu`, `Options`, `Bug/Feedback`, and the voice roster smoothly with a gamepad.
- The player can move through remote-player voice rows and adjust each player's proximity voice volume using the same analog-slider interaction style as Options scalar entries.
- The player can mute/unmute each remote player from the same row.
- The player sees clear status messaging when no remote players are present or voice is unavailable.

### Acceptance Criteria
- Voice roster interaction matches Options scalar-entry controller behavior (focus, selection, and slider interaction model).
- Voice roster shows only remote players.
- Volume behavior remains unchanged from current design, including range and stepping behavior.
- Per-player volume changes immediately affect that remote player's voice level.
- Per-player mute toggle works for each listed remote player.
- Navigation between left menu buttons and voice roster remains stable and gamepad-friendly.
- Existing menu actions (`Main Menu`, `Options`, `Bug/Feedback`) remain accessible and functional.

### Out of Scope
- Adding local-player voice row support.
- Changing proximity voice backend/network systems.
- Adding new bug/feedback flow functionality.
- Broad visual redesign unrelated to controller UX parity and roster refactor.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - Declares gameplay menu buttons, roster list binding, focus helpers, and voice hooks.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Implements roster rebuild, focus/navigation transfers, and key handling.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h` - Declares per-row controls and slider/mute interaction API.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp` - Implements current row slider behavior, mute action, and focus/edit-mode handling.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h` - Data object for remote-player voice row state.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.cpp` - Populates row data from proximity-voice subsystem view.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonListView.h` - Project list view abstraction used in controller-friendly frontend screens.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonListView.cpp` - Entry generation/selectability behavior for mapped list data.
- `Source/LOD/Public/UI/Frontend/Core/EMRCommonListEntryWidgetScalar.h` - Scalar options row type that uses `UAnalogSlider`.
- `Source/LOD/Private/UI/Frontend/Core/EMRCommonListEntryWidgetScalar.cpp` - Canonical analog-slider binding and update behavior.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.h` - Options screen owner of frontend list view.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.cpp` - Canonical options list selection/navigation setup.
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_VoiceRosterEntry.uasset` - Current gameplay voice row widget using standard slider.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_CAW_OptionsScreen.uasset` - Reference screen using `EMRFrontendCommonListView`.
- `Content/EmergencyRoom/UI/Frontend/Screens/Options/ListEntries/WBP_ListEntry_Scalar.uasset` - Reference scalar-entry UI/interaction pattern.

### Existing Patterns
- Controller-focused list UX in frontend uses `UEMRFrontendCommonListView` and consistent selection/hover callbacks.
- Scalar adjustment rows in Options use `UAnalogSlider`.
- Gameplay menu currently relies on explicit cross-panel navigation rules and manual focus transfer.

### Terminology
- `Voice roster`: list of remote players with per-player voice controls.
- `Scalar entry`: options row type with analog slider behavior.
- `Frontend common list`: `UEMRFrontendCommonListView`, the project's list-view abstraction used for robust gamepad navigation.

### Additional Discovered Files
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonListEntryWidgetBase.h` - Required base class for entries generated through `UEMRFrontendCommonListView` mapping.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonListEntryWidgetBase.cpp` - Gamepad focus handoff and selection/highlight behavior for frontend list entries.
- `Source/LOD/Public/UI/Frontend/Data/EMRListDataObjectBase.h` - Required data-object base class for frontend list-view items.
- `Source/LOD/Public/UI/Frontend/Data/EMRDataListEntryMapping.h` - Data asset contract mapping list data classes to entry widget classes.
- `Content/EmergencyRoom/UI/Frontend/Core/DA_DataListEntryMapping.uasset` - Shared mapping asset currently used by options entries; must include voice roster mapping.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftEntryWidget.h` - Existing project example of custom entry inheriting frontend list entry base.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftListDataObject.h` - Existing project example of list-view item inheriting `UEMRListDataObjectBase`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp`
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.cpp`
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp`
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_GameMenu.uasset`
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_VoiceRosterEntry.uasset`
- `Content/EmergencyRoom/UI/Frontend/Core/DA_DataListEntryMapping.uasset`

### Data Structures
```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h
UCLASS()
class LOD_API UEMRVoiceRosterEntryData : public UEMRListDataObjectBase
{
    GENERATED_BODY()
public:
    void Initialize(UProximityVoiceLocalPlayerSubsystem* InVoiceSubsystem, const FProximityVoiceRemotePlayerView& InPlayerView);
    // existing getters/setters unchanged
};
```

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRVoiceRosterEntryWidget : public UEMRFrontendCommonListEntryWidgetBase
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void OnOwningListDataObjectSet(UEMRListDataObjectBase* InOwningListDataObject) override;
    virtual void NativeOnEntryReleased() override;
    virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UAnalogSlider> Slider_PlayerVolume = nullptr;
};
```

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h
UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonListView> CommonListView_VoiceRoster = nullptr;
```

### Implementation Steps
1. Convert voice roster list item model to frontend-list compatible data.
   - Change `UEMRVoiceRosterEntryData` base class to `UEMRListDataObjectBase`.
   - In `Initialize(...)`, set `DataID` from `PlayerId`, set `DataDisplayName`, and call `InitDataObject()`.
   - Keep existing voice-specific transient fields (`VoiceSubsystem`, `Volume`, `bMuted`, `bIsTalking`) and behavior.
2. Convert voice roster entry widget to frontend-list compatible entry.
   - Change `UEMRVoiceRosterEntryWidget` base class to `UEMRFrontendCommonListEntryWidgetBase`.
   - Replace list-item setup flow from `NativeOnListItemObjectSet(UObject*)` to `OnOwningListDataObjectSet(UEMRListDataObjectBase*)`.
   - Preserve current per-row behaviors: volume update, mute toggle, talking indicator, selected-state visuals, slider-edit-mode back handling.
3. Replace roster slider with analog slider.
   - In C++, change `Slider_PlayerVolume` type from `USlider` to `UAnalogSlider`.
   - Keep current min/max/step (`0.0`..`2.0`, step `0.05`) and capture callbacks.
   - In `WBP_CAW_VoiceRosterEntry`, replace row slider widget class with `AnalogSlider` while keeping variable name `Slider_PlayerVolume` for bind stability.
4. Switch gameplay menu roster list to frontend list view.
   - Change `CommonListView_VoiceRoster` C++ property type to `UEMRFrontendCommonListView`.
   - In widget lookup fallback, use `FindWidget<UEMRFrontendCommonListView>(TEXT("CommonListView_VoiceRoster"))`.
   - Preserve existing button/list explicit navigation rules and key handling logic.
5. Configure frontend list mapping for voice rows.
   - Update `DA_DataListEntryMapping` to include:
     - key: `UEMRVoiceRosterEntryData`
     - value: `WBP_CAW_VoiceRosterEntry`
   - In `WBP_CAW_GameMenu`, ensure `CommonListView_VoiceRoster` is of class `EMRFrontendCommonListView` and has `DA_DataListEntryMapping` assigned.
6. Align row gamepad focus behavior with options-style entry behavior.
   - In `WBP_CAW_VoiceRosterEntry`, implement/verify `BP_GetWidgetToFocusForGamepad` to return `Slider_PlayerVolume`.
   - Implement/verify `BP_OnToggleEntryWidgetHighlightState` to keep row highlight behavior consistent when selected/hovered.
7. Regression validation pass.
   - Validate list rebuild flow on voice roster updates still uses remote players only.
   - Validate `Back` behavior: when slider capture/edit mode is active, back exits slider edit first; otherwise closes menu as today.

### WorldEvents
- No new gameplay-authoritative world events are introduced.
- Voice volume/mute mutations remain local-player UI actions forwarded to `UProximityVoiceLocalPlayerSubsystem`:
  - `SetRemotePlayerVolume(RemotePlayerId, Volume)`
  - `SetRemotePlayerMuted(RemotePlayerId, bMuted)`
- Network authority model is unchanged because this feature is UI-side preference control for remote voice playback.

### Critical Constraints
- Do not change volume semantics: range and stepping must remain unchanged from current behavior.
- Voice roster must continue listing remote players only.
- `Main Menu`, `Options`, and `Bug/Feedback` button behavior must remain intact.
- `UEMRFrontendCommonListView` requires list items derived from `UEMRListDataObjectBase`; using plain `UObject` items is invalid.
- `UEMRFrontendCommonListView` mapped entries must derive from `UEMRFrontendCommonListEntryWidgetBase`.
- Do not add authoritative gameplay state mutations from widget code.

### Edge Cases
- Voice subsystem unavailable: roster clears and hint message remains visible; no crashes.
- Empty remote roster: list remains navigable without focus traps; hint text shown.
- Remote roster updates while menu is open: list refreshes and selects index 0 when available.
- Mapping asset missing key for `UEMRVoiceRosterEntryData`: entry generation falls back and may break intended behavior; treat as configuration error.
- `WBP_CAW_VoiceRosterEntry` not migrated to `AnalogSlider`: bind mismatch with C++ `UAnalogSlider` pointer can cause null slider path.

### Acceptance Criteria
- `CommonListView_VoiceRoster` is an `EMRFrontendCommonListView` in game menu blueprint and works with populated remote-player items.
- Each voice row uses `AnalogSlider` and supports gamepad-style scalar interaction comparable to Options scalar rows.
- Volume slider remains `0.0`..`2.0` with step `0.05`.
- Voice roster shows only remote players.
- Mute/unmute and volume updates continue applying immediately via `UProximityVoiceLocalPlayerSubsystem`.
- Menu navigation between left buttons and roster remains stable for keyboard/gamepad.

## Assumptions
- [x] `UEMRFrontendCommonListView` enforces `UEMRListDataObjectBase` items and mapped entry widget classes.
- [x] `DA_DataListEntryMapping` is editable and can map additional data classes (validated by reading existing map entries via Unreal Python bridge).
- [x] `UAnalogSlider` supports existing slider APIs used by current row logic (`SetMinValue`, `SetMaxValue`, `SetStepSize`, `SetValue`, capture delegates).
- [ ] `WBP_CAW_GameMenu` can be safely migrated from `CommonListView` to `EMRFrontendCommonListView` without requiring layout reconstruction.
- [ ] Existing row visuals/highlight behavior will remain acceptable after switching row base class to `UEMRFrontendCommonListEntryWidgetBase`.

## Rejected Approaches

### Approach: Keep `UCommonListView` and only replace slider
**Tried**: Considered limiting scope to `UAnalogSlider` migration only.  
**Failed because**: Requirement explicitly asks for `EMRFrontendCommonListView` parity with Options behavior.  
**Lesson**: Slider migration alone does not satisfy architecture parity requirement.

### Approach: Swap list view class only, keep existing voice data/widget types
**Tried**: Prototype planning for direct `UCommonListView` -> `UEMRFrontendCommonListView` replacement without data/entry inheritance changes.  
**Failed because**: `UEMRFrontendCommonListView` uses `CastChecked<UEMRListDataObjectBase>` and mapped entry classes derived from `UEMRFrontendCommonListEntryWidgetBase`.  
**Lesson**: Both list item and row widget types must migrate to frontend-list contracts.

### Approach: New dedicated gameplay list-view subclass to bypass mapping
**Tried**: Considered introducing another custom list view to avoid touching shared mapping/data contracts.  
**Failed because**: Adds unnecessary parallel UI framework path and increases maintenance/coupling versus existing Options pattern.  
**Lesson**: Reuse existing frontend list architecture instead of creating another one-off list path.

## Prototype Validation

### Round 1
**Tested**: Temporary C++ migration of voice roster stack to frontend-list contracts:
- `UEMRVoiceRosterEntryData` -> `UEMRListDataObjectBase`
- `UEMRVoiceRosterEntryWidget` -> `UEMRFrontendCommonListEntryWidgetBase`
- `UEMRGameplayMenuWidget` list pointer -> `UEMRFrontendCommonListView`  
**Worked**: Targeted Rider build succeeded for modified gameplay menu + voice roster files.  
**Failed**: Runtime behavior and Blueprint mapping were not validated in this round.  
**Wrong Assumptions**: Initial assumption that list-view class swap alone would be enough was invalid.  
**Spec Changes**: Added mandatory data-model inheritance migration, entry-widget base migration, and mapping-asset update steps.

### Round 2
**Tested**: Temporary C++ migration of row slider field from `USlider` to `UAnalogSlider` in `UEMRVoiceRosterEntryWidget`.  
**Worked**: Targeted Rider build succeeded; existing slider API calls/capture callbacks remained compile-compatible.  
**Failed**: Full runtime focus behavior parity still requires Blueprint-side migration and in-game validation.  
**Wrong Assumptions**: Assumption that `UAnalogSlider` would require entirely different delegate wiring was incorrect; it inherits slider behavior and adds `OnAnalogCapture`.  
**Spec Changes**: Locked-in analog slider migration as low-risk C++ change, with explicit Blueprint migration steps.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added complete Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 + Round 2.
