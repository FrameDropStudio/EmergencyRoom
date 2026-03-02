# Feature: Keybind Widget

## Status: APPROVED

## Requirements

### Problem
During active play sessions, players need a constant, reliable reminder of important controls without having to open menus. The reminder must always reflect their real current bindings.

### What the Player Can Do
- The player sees a persistent keybind helper on screen during game sessions.
- The helper is shown in every session context except the main menu.
- The helper shows a curated set of important actions chosen in editor configuration (not chosen by players at runtime).
- The helper supports both keyboard/mouse and gamepad bindings.
- If the player changes a keybind in Options > Controls, the helper updates to the new binding.
- The player can hide/show the helper through a Gameplay settings toggle.

### Acceptance Criteria
- Keybind helper is visible in all non-main-menu session states.
- The shown actions match the editor-configured action list.
- Keyboard/mouse and gamepad bindings are supported and displayed correctly.
- If current input method changes, displayed bindings stay correct for that input method.
- Remap and reset-to-default actions in Options > Controls are reflected by the helper in-session.
- A Gameplay setting can hide/show the helper, and changing it applies immediately during session.
- The hide/show preference persists through normal settings save/load behavior.
- The helper is not displayed in the main menu.

### Out of Scope
- Letting players choose the action list at runtime.
- Creating new bindable gameplay actions.
- Redesigning the full Options/Controls system.
- Building a broader tutorial/help framework beyond this helper.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp` - Builds Gameplay and Controls tabs; existing pattern for adding Gameplay toggles and controls remap entries.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Applies immediate option changes by DataID (`ApplyImmediateSettingByDataID`) and contains an existing show/hide HUD-like toggle pattern (`ShowFPSCounter`).
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h` - Declares persistent gameplay settings fields/getters/setters and apply methods.
- `Source/LOD/Private/UI/Frontend/Data/EMRListDataObjectKeyRemap.cpp` - Key remap writes to Enhanced Input user settings and saves.
- `Source/LOD/Private/UI/Frontend/Core/EMRCommonListEntryWidgetKeyRemap.cpp` - Existing remap/reset UI flow and list-data refresh.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - In-session path to open Options while playing.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Ensures persistent in-session HUD root via `EMR.UI.WidgetStack.GameHud`.
- `Source/LOD/Private/UI/Frontend/Core/EMRCommonActionTextWidget.cpp` - Existing reusable pattern that resolves and updates displayed bound key text from CommonInput action data.

### Existing Patterns
- Settings toggles in Gameplay tab use `UEMRListDataObjectStringBool` with dynamic getter/setter and immediate apply.
- Remap data comes from active `UEnhancedInputUserSettings` key profile and notifies UI through list-data modified delegates.
- In-session persistent UI is pushed to tagged CommonUI stacks, especially `GameHud`.
- Bound key display already has an existing widget pattern (`UEMRCommonActionTextWidget`) that tracks input/method updates.

### Terminology
- **Game session**: any runtime play context outside main menu.
- **GameHud stack**: `EMR.UI.WidgetStack.GameHud`, for persistent gameplay HUD-layer widgets.
- **Controls tab**: Options section that owns key remapping.
- **Gameplay tab**: Options section for toggles like Show FPS Counter (relevant pattern for helper visibility toggle).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Common/Screens/GameHud/EMRGameplayKeybindHelperWidget.h` (new)
- `Source/LOD/Private/UI/Common/Screens/GameHud/EMRGameplayKeybindHelperWidget.cpp` (new)
- `Source/LOD/Public/UI/Frontend/EMRFrontendDeveloperSettings.h`
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h`
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp`
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_KeybindHelper.uasset` (new, editor)
- `Config/DefaultGame.ini` (if class assignment is committed via config)

### Data Structures
Add a gameplay helper widget that resolves key text from live Enhanced Input mappings.

```cpp
// Source/LOD/Public/UI/Common/Screens/GameHud/EMRGameplayKeybindHelperWidget.h
USTRUCT(BlueprintType)
struct FEMRGameplayKeybindEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Keybind Helper")
    FText DisplayLabel = FText::GetEmpty();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Keybind Helper")
    TObjectPtr<UInputAction> InputAction = nullptr;
};

UCLASS(Abstract, BlueprintType)
class LOD_API UEMRGameplayKeybindHelperWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    UFUNCTION()
    void HandleControlMappingsRebuilt();

    void HandleInputMethodChanged(ECommonInputType NewInputType);
    void RefreshDisplayedBindings();
    FKey ResolveFirstKeyForCurrentInput(const UInputAction* InInputAction) const;
    FText BuildSummaryText() const;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Keybind Helper", meta = (AllowPrivateAccess = true))
    TArray<FEMRGameplayKeybindEntry> KeybindEntries;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_KeybindSummary = nullptr;
};
```

```cpp
// Source/LOD/Public/UI/Frontend/EMRFrontendDeveloperSettings.h
UPROPERTY(Config, EditAnywhere, Category = "EMR|Gameplay UI")
TSoftClassPtr<UEMRGameplayKeybindHelperWidget> GameplayKeybindHelperWidgetClass;

UPROPERTY(Config, EditAnywhere, Category = "EMR|Gameplay UI")
int32 GameplayKeybindHelperZOrder = 4200;
```

```cpp
// Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h
UFUNCTION()
bool GetShowKeybindHelper() const { return bShowKeybindHelper; }

UFUNCTION()
void SetShowKeybindHelper(bool bInShowKeybindHelper);

void ApplyShowKeybindHelper();

UPROPERTY(Config)
bool bShowKeybindHelper;

UPROPERTY(Transient)
TArray<TObjectPtr<UEMRGameplayKeybindHelperWidget>> ActiveKeybindHelperWidgets;
```

```cpp
// Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp
UEMRGameUserSettings::UEMRGameUserSettings()
{
    ...
    bShowKeybindHelper = true;
}

void UEMRGameUserSettings::ApplyImmediateSettingByDataID(const FName& DataID)
{
    ...
    if (IsID(TEXT("ShowKeybindHelper")))
    {
        ApplyShowKeybindHelper();
        return;
    }
}

void UEMRGameUserSettings::ApplyGameplaySettings()
{
    ...
    ApplyShowKeybindHelper();
}

void UEMRGameUserSettings::ApplyShowKeybindHelper()
{
    // Create/remove helper widgets for local AEMRPlayerController instances only.
}
```

```cpp
// Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp
UEMRListDataObjectStringBool* ShowKeybindHelper = NewObject<UEMRListDataObjectStringBool>();
ShowKeybindHelper->SetDataID(FName("ShowKeybindHelper"));
ShowKeybindHelper->SetDataDisplayName(FText::FromString(TEXT("Show keybind helper")));
ShowKeybindHelper->SetDescriptionRichText(FText::FromString(TEXT("Display the on-screen keybind helper during gameplay sessions.")));
ShowKeybindHelper->SetTrueAsDefaultValue();
ShowKeybindHelper->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetShowKeybindHelper));
ShowKeybindHelper->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetShowKeybindHelper));
ShowKeybindHelper->SetShouldApplySettingsImmediately(true);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerController.cpp
void AEMRPlayerController::BeginPlay()
{
    ...
    if (UEMRGameUserSettings* Settings = UEMRGameUserSettings::Get())
    {
        Settings->ApplyShowKeybindHelper();
    }
}
```

### Implementation Steps
1. Add `UEMRGameplayKeybindHelperWidget` (new C++ class) with editor-configurable `KeybindEntries` (`DisplayLabel + InputAction`), and an optional bound text block to render summary lines.
2. In helper widget, subscribe to:
   - `UCommonInputSubsystem::OnInputMethodChangedNative` (current input type changes).
   - `UEnhancedInputLocalPlayerSubsystem::ControlMappingsRebuiltDelegate` (keybind remap/reset changes).
3. Implement key resolution using `QueryKeysMappedToAction` and filter keys with `CommonUI::IsKeyValidForInputType` for current input type.
4. Implement fallback resolution order:
   - first key matching current input type
   - first mapped key if no type match
   - localized/unbound text when no mapping exists
5. Extend `UEMRFrontendDeveloperSettings` with helper widget class and z-order settings so designers can assign the helper blueprint in editor/config.
6. Extend `UEMRGameUserSettings`:
   - add `bShowKeybindHelper` (`Config`) and getter/setter
   - add `ApplyShowKeybindHelper()` and active widget tracking
   - call `ApplyShowKeybindHelper()` from `ApplyGameplaySettings()`
   - handle `ShowKeybindHelper` in `ApplyImmediateSettingByDataID`
7. In `ApplyShowKeybindHelper()`, only create/update widgets for local `AEMRPlayerController` instances (prevents main-menu display).
8. Add a Gameplay-tab toggle entry in `EMROptionsDataRegistry.cpp` (`ShowKeybindHelper`) with immediate-apply behavior.
9. Call `ApplyShowKeybindHelper()` from `AEMRPlayerController::BeginPlay()` so the helper appears when entering a session even if the setting was enabled before travel.
10. Create `WBP_CAW_KeybindHelper` (child of `UEMRGameplayKeybindHelperWidget`) and configure `KeybindEntries` in editor.
11. Assign `GameplayKeybindHelperWidgetClass` in Frontend Developer Settings (or `DefaultGame.ini`) to that blueprint.

### WorldEvents
- No new authoritative gameplay WorldEvents are introduced.
- This feature is client-local UI/settings only.
- Cross-system signals used:
  - `ControlMappingsRebuiltDelegate` (publisher: Enhanced Input local subsystem, subscriber: keybind helper widget, local client thread)
  - `OnInputMethodChangedNative` (publisher: CommonInput subsystem, subscriber: keybind helper widget, local client thread)

### Critical Constraints
- Do not derive displayed keys from static `FCommonInputActionDataBase` rows; this does not reflect runtime remaps.
- Helper visibility and content updates must remain client-local and must not mutate authoritative gameplay state.
- Helper must never be spawned for frontend/main-menu controller types.
- The action list must remain editor-configurable (no hardcoded action list in C++).
- Feature must continue to work when remaps are changed from the in-session Options screen.

### Edge Cases
- Entry has no `InputAction`: show label with `Unbound` and do not crash.
- Input action has no current mapping for active input type: fallback to first mapped key, else `Unbound`.
- Player switches between keyboard/mouse and gamepad during session: helper refreshes immediately.
- Player remaps an action or resets to default while helper is visible: helper refreshes immediately from rebuilt mappings.
- Setting toggled off while helper is visible: widget is removed/hidden in the same frame path as immediate apply.
- Travel from session to main menu: helper widgets are removed with session world/controller and not recreated in frontend.

### Acceptance Criteria
- In Hub/NightShift session contexts, helper appears when `ShowKeybindHelper = true`.
- In frontend/main menu contexts, helper does not appear.
- Each displayed entry matches editor-configured list order and labels.
- Keyboard/mouse and gamepad key displays switch correctly with current input method.
- Remapping and reset-to-default from Options > Controls updates helper keys without restarting session.
- Toggling `ShowKeybindHelper` in Gameplay options applies immediately and persists after restart.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEnhancedInputLocalPlayerSubsystem::QueryKeysMappedToAction` and `CommonUI::IsKeyValidForInputType` are available in this module and compile for widget-side key resolution.
- [x] `ControlMappingsRebuiltDelegate` dynamic binding (`AddUniqueDynamic`/`RemoveDynamic`) is compile-valid from `UUserWidget`.
- [x] `FCommonInputActionDataBase::GetCurrentInputTypeInfo()` returns static data-table keys (not remapped runtime keys), so ActionRow-only display is insufficient for this feature.
- [ ] `AEMRPlayerController` is the only local gameplay-session controller class in all non-main-menu runtime paths.
- [ ] `MapPlayerKey` / reset flows always trigger `ControlMappingsRebuiltDelegate` in live runtime after Options remap operations.
- [ ] Designers will assign `GameplayKeybindHelperWidgetClass` and configure `KeybindEntries` in editor for shipped builds.

## Rejected Approaches

### Approach: Reuse `UEMRCommonActionTextWidget` with `ActionRow` only
**Tried**: Investigated using existing `ActionRow` flow (`SetInputAction`) for helper display.  
**Failed because**: CommonUI row path resolves keys from static `FCommonInputActionDataBase` entries, not live Enhanced Input remaps.  
**Lesson**: Helper must resolve from `UInputAction` + live subsystem mappings, not from table-row defaults.

### Approach: Build helper data from Options-screen key-remap list objects
**Tried**: Considered reusing `UEMRListDataObjectKeyRemap` objects directly for gameplay helper data.  
**Failed because**: Those objects are lifecycle-scoped to Options screen construction and are not a stable gameplay HUD data source.  
**Lesson**: Helper should query Enhanced Input subsystem directly and remain independent of Options screen object lifetime.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-only code in `EMRCommonActionTextWidget.cpp` using `QueryKeysMappedToAction` + `CommonUI::IsKeyValidForInputType` key filtering.  
**Worked**: Targeted Rider MCP build succeeded; API surface is available and compile-safe in `LOD`.  
**Failed**: Runtime behavior was not exercised in PIE for this round.  
**Wrong Assumptions**: None invalidated during compile prototype.  
**Spec Changes**: Confirmed viability of direct `UInputAction` + subsystem query strategy for key display.

### Round 2
**Tested**: Temporary compile-only dynamic binding/unbinding to `ControlMappingsRebuiltDelegate` from widget code (`AddUniqueDynamic` / `RemoveDynamic`).  
**Worked**: Targeted Rider MCP build succeeded; delegate subscription model is compile-safe for helper refresh updates.  
**Failed**: Live event timing after remap was not runtime-tested in this phase.  
**Wrong Assumptions**: Initial assumption that delegate binding might require non-widget owner types was invalidated.  
**Spec Changes**: Locked in delegate-driven refresh path for remap updates.

## Changelog
- v0.1: Added initial Technical Specs with session-only spawn strategy, gameplay toggle integration, assumptions, rejected approaches, and Round 1 prototype validation.
- v0.2: Refined helper refresh design around `ControlMappingsRebuiltDelegate`, added Round 2 prototype validation, and finalized implementation ordering.
- v0.3: Updated spec defaults so helper is enabled by default (`bShowKeybindHelper = true` / options default true) to match the requested always-visible behavior.
- v0.3-note: `specs/README.md` is not present in repository; existing in-repo spec conventions were followed.
