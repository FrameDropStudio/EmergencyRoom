# Feature: Ray tracing

## Status: APPROVED

## Requirements

### Problem
Players cannot control ray tracing from the Video options, and first-run benchmark defaults can leave ray tracing active on low/medium hardware tiers where performance should be prioritized.

### What the Player Can Do
- The player can toggle ray tracing with a single master setting in the Video tab.
- The player can set ray tracing to `On` or `Off` and have that choice saved.
- On first startup after hardware benchmark classification, players on low/medium hardware start with ray tracing defaulted to `Off`.
- The player can still manually turn ray tracing `On` later, even if benchmark tier was low/medium (no hard lock).

### Acceptance Criteria
- A single master ray-tracing option is visible in Video settings.
- The option applies through the existing options workflow and persists across sessions.
- First-run low/medium benchmark defaults result in ray tracing being `Off`.
- The benchmark/default flow does not silently force ray tracing back `On` later.
- No warning/confirmation dialog appears when enabling ray tracing.
- If runtime/hardware does not support ray tracing, the setting is disabled or safely forced `Off` with clear UI behavior.

### Out of Scope
- Per-feature ray-tracing controls (reflections/AO/translucency/etc.).
- Any warning popup/confirmation when enabling ray tracing.
- Broader redesign of unrelated video systems.

### Open Questions (if any)
- None.

---

## User Feedback
- dont forget to use our localization system for the new options texts

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp` - Video tab option definitions and edit-condition patterns.
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h` - Persisted settings API surface for video options.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Immediate apply logic and video-setting application path.
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - First-run hardware benchmark trigger and apply behavior.
- `Config/DefaultEngine.ini` - Ray tracing currently enabled globally by default.
- `Config/DefaultScalability.ini` - Benchmark thresholds and quality-tier policy context.
- `Config/DefaultGame.ini` - Confirms UI string table is configured through `UEMRLocalizationDeveloperSettings` (`UIStringTable=/Game/EmergencyRoom/Localization/ST_UI.ST_UI`).
- `Content/Localization/Game/Game.manifest` - Existing Video options localization key namespace; no ray-tracing keys currently present.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Classes/GameFramework/GameUserSettings.h` - Confirms `ApplyHardwareBenchmarkResults` is virtual in UE 5.7.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Private/Rendering/RayTracingGeometryManager.cpp` - Defines runtime toggle CVar `r.RayTracing.Enable`.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Renderer/Private/DeferredShadingRenderer.cpp` - Confirms `r.RayTracing` is read-only project switch.

### Existing Patterns
- Video options are implemented as `UEMRListDataObject*` entries in `InitVideoCollectionTab()`.
- Settings bind through `SetDataDynamicGetter/Setter` into `UEMRGameUserSettings`.
- Immediate-apply behavior routes through `ApplyImmediateSettingByDataID`.
- Unsupported feature handling uses option edit conditions with disabled reasons and forced fallback values.
- First-run benchmark happens in frontend controller when previous benchmark result is missing.

### Terminology
- `OverallQuality`: user-facing graphics preset tier.
- `ApplyHardwareBenchmarkResults`: first-run hardware-based default assignment.
- `DataID`: option identifier for apply routing.
- `EditCondition`: option availability rule with disabled reason/fallback.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h`
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp`
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp`
- `/Game/EmergencyRoom/Localization/ST_UI` (string table asset update via editor/localization pipeline)

### Localization Keys
- `UI.Options.Tab.Video.Category.Graphics.RayTracing.Name`
- `UI.Options.Tab.Video.Category.Graphics.RayTracing.Description`
- `UI.Options.Tab.Video.Category.Graphics.RayTracing.DisabledReason`
- `UI.Options.Tab.Video.Category.Graphics.RayTracing.On`
- `UI.Options.Tab.Video.Category.Graphics.RayTracing.Off`

### Data Structures
Add a persisted ray tracing preference and one-time benchmark default flag in game user settings.

```cpp
// Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h
public:
    virtual void ApplyHardwareBenchmarkResults() override;

    UFUNCTION()
    bool GetRayTracingEnabled() const;

    UFUNCTION()
    void SetRayTracingEnabled(bool bInRayTracingEnabled);

private:
    void ApplyRayTracingSettings();
    void ApplyRayTracingBenchmarkDefaultIfNeeded();

    UPROPERTY(Config)
    bool bRayTracingEnabled = true;

    UPROPERTY(Config)
    bool bRayTracingBenchmarkDefaultInitialized = false;
```

```cpp
// Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp
void UEMRGameUserSettings::ApplyHardwareBenchmarkResults()
{
    Super::ApplyHardwareBenchmarkResults();
    ApplyRayTracingBenchmarkDefaultIfNeeded();
    ApplyRayTracingSettings();
    SaveSettings();
}

void UEMRGameUserSettings::ApplyRayTracingBenchmarkDefaultIfNeeded()
{
    if (bRayTracingBenchmarkDefaultInitialized)
    {
        return;
    }

    const bool bHasBenchmark = GetLastCPUBenchmarkResult() != -1.f && GetLastGPUBenchmarkResult() != -1.f;
    if (!bHasBenchmark)
    {
        return;
    }

    if (ResolveEffectiveScalabilityLevel(*this) <= 1)
    {
        bRayTracingEnabled = false;
    }

    bRayTracingBenchmarkDefaultInitialized = true;
}
```

```cpp
// Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp
UEMRListDataObjectStringBool* RayTracing = NewObject<UEMRListDataObjectStringBool>();
RayTracing->SetDataID(FName("RayTracing"));
RayTracing->SetDataDisplayName(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.RayTracing.Name"));
RayTracing->SetDescriptionRichText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.RayTracing.Description"));
RayTracing->OverrideTrueDisplayText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.RayTracing.On"));
RayTracing->OverrideFalseDisplayText(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.RayTracing.Off"));
RayTracing->SetDataDynamicGetter(MAKE_OPTIONS_DATA_CONTROL(GetRayTracingEnabled));
RayTracing->SetDataDynamicSetter(MAKE_OPTIONS_DATA_CONTROL(SetRayTracingEnabled));
RayTracing->SetShouldApplySettingsImmediately(true);

FOptionsDataEditConditionDescriptor RayTracingSupportCondition;
RayTracingSupportCondition.SetEditConditionFunction([]() -> bool
{
    return IsRayTracingRuntimeAvailable();
});
RayTracingSupportCondition.SetDisabledRichReason(GetLocalizedText(UIStringTableId, "UI.Options.Tab.Video.Category.Graphics.RayTracing.DisabledReason"));
RayTracingSupportCondition.SetDisabledForcedStringValue(TEXT("False"));
RayTracing->AddEditCondition(RayTracingSupportCondition);
```

### Implementation Steps
1. Extend `UEMRGameUserSettings` with config-backed `bRayTracingEnabled` and `bRayTracingBenchmarkDefaultInitialized`.
2. Add `GetRayTracingEnabled`/`SetRayTracingEnabled` UFUNCTION accessors for options data binding.
3. Add `ApplyRayTracingSettings()` that writes `r.RayTracing.Enable` using `ECVF_SetByGameSetting`.
4. Add runtime-availability helper in `EMRGameUserSettings.cpp` and `EMROptionsDataRegistry.cpp` based on:
   - `GRHISupportsRayTracing`
   - `r.RayTracing` project switch enabled
   - `r.RayTracing.Enable` CVar existence
   - `r.RayTracing.EnableOnDemand` enabled
5. Wire DataID `RayTracing` in `ApplyImmediateSettingByDataID()` so toggling applies immediately.
6. Call `ApplyRayTracingSettings()` from `ApplyVideoSettings()` so persistent apply path includes ray tracing.
7. Override `ApplyHardwareBenchmarkResults()` in `UEMRGameUserSettings` to apply one-time default policy:
   - If effective scalability tier is `0` or `1`, set `bRayTracingEnabled = false`.
   - Mark `bRayTracingBenchmarkDefaultInitialized = true`.
   - Apply and save settings.
8. Call `ApplyRayTracingBenchmarkDefaultIfNeeded()` from `ApplyNonResolutionSettings()` for upgrade safety when benchmark already exists but one-time flag is unset.
9. Add a new Video/Graphics option row in `InitVideoCollectionTab()`:
   - Type: `UEMRListDataObjectStringBool`
   - DataID: `RayTracing`
   - Immediate apply: true
   - Name/description and On/Off labels must come from `GetLocalizedText(UIStringTableId, ...)`
   - Disabled-forced value: `False` when runtime unsupported.
10. Add new keys in the project UI string table (`ST_UI`) for the ray tracing option text and disabled reason.
11. Keep behavior non-authoritative/UI-local (no multiplayer replication/state ownership changes).

### WorldEvents
- No new WorldEvents are introduced.
- This feature only changes local user graphics preference application via `UEMRGameUserSettings` and local CVars.
- No gameplay-authoritative server state is mutated.

### Critical Constraints
- Do not attempt to toggle `r.RayTracing` at runtime; it is a read-only project switch.
- Use `r.RayTracing.Enable` for runtime on/off behavior only when `r.RayTracing.EnableOnDemand` is enabled.
- Benchmark logic must set the default once, not enforce a permanent lock.
- UI widgets must not mutate authoritative gameplay state; this stays in local settings/cvar layer.
- Keep the new option in existing Video tab patterns (`DataID`, dynamic getter/setter, immediate apply, edit condition).
- Use localization system keys for all new option texts; do not hardcode display strings.

### Edge Cases
- `r.RayTracing=0` at project level: option disabled and forced to `Off`.
- Hardware/RHI does not support RT: option disabled and forced to `Off`.
- `r.RayTracing.EnableOnDemand=0`: option disabled and forced to `Off` (no restart-flow warning added by requirement).
- Mixed scalability values (`GetOverallScalabilityLevel() == -1`): benchmark default check must use conservative resolved effective tier.
- Existing users with historical benchmark results: first boot after this feature lands should initialize benchmark default once, then stop mutating it automatically.
- Missing string-table keys: UI may display fallback/missing text; include `ST_UI` key additions in delivery checklist.

### Acceptance Criteria
- Ray tracing option is present as a single master toggle in Video settings.
- Toggling option updates runtime RT state through existing immediate-apply settings flow.
- Option value persists across restarts through config-backed user settings.
- Benchmark-derived low/medium first-run defaults set ray tracing to `Off` once.
- Player can manually re-enable ray tracing after defaulting `Off`.
- No warning popup appears for enabling ray tracing.

## Assumptions
<!-- Developer validates during implementation -->
- [x] UE 5.7 `UGameUserSettings::ApplyHardwareBenchmarkResults()` is virtual and can be overridden in `UEMRGameUserSettings`.
- [x] Runtime ray-tracing on/off must use `r.RayTracing.Enable` (not `r.RayTracing`).
- [x] `r.RayTracing` is read-only project configuration and cannot be used as runtime toggle.
- [x] Adding a new `UEMRListDataObjectStringBool` entry with bool getter/setter binding compiles in current options framework.
- [x] One-time benchmark-default initialization can be safely invoked from both `ApplyHardwareBenchmarkResults()` and `ApplyNonResolutionSettings()` without compile/runtime API conflicts.
- [x] `UEMRListDataObjectStringBool` supports localized ON/OFF labels through `OverrideTrueDisplayText` and `OverrideFalseDisplayText`.
- [x] `UEMRListDataObjectCollection::AddChildListData()` calls `InitDataObject()` immediately, so localized bool label overrides must be configured before adding row to the collection.
- [ ] The new `RayTracing.*` keys are added to `ST_UI` and included in localization gather for all supported languages.
- [ ] Runtime visual behavior when toggling `r.RayTracing.Enable` is smooth enough for this project without restart-only UX.
- [ ] `ResolveEffectiveScalabilityLevel(*this) <= 1` is the correct low/medium cutoff for all benchmark outcomes in this project.

## Rejected Approaches

### Approach: Toggle `r.RayTracing` directly from options
**Tried**: Prototype planning against the project-level `r.RayTracing` CVar.
**Failed because**: UE 5.7 defines `r.RayTracing` as read-only project switch in renderer initialization path.
**Lesson**: Use `r.RayTracing.Enable` for runtime control and gate with `EnableOnDemand`.

### Approach: Force ray tracing off whenever quality tier is low/medium
**Tried**: Considered applying low/medium enforcement in every video-settings apply call.
**Failed because**: Conflicts with requirement that player can manually re-enable later (default only, not lock).
**Lesson**: Apply benchmark-driven default once, then preserve player choice.

### Approach: Hardcode option display text in C++ (`FText::FromString`)
**Tried**: Initial draft snippets used hardcoded ray tracing label/description strings.
**Failed because**: Conflicts with project localization system usage for options text.
**Lesson**: New options must use `GetLocalizedText(UIStringTableId, ...)` keys and corresponding `ST_UI` entries.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype edits in `EMRGameUserSettings.h/.cpp` and `EMROptionsDataRegistry.cpp` implementing a `RayTracing` setting, runtime support checks, immediate-apply path, and benchmark-default hook.
**Worked**: Prototype compiled successfully via Rider MCP targeted build of modified files. API feasibility was validated for: new settings UFUNCTION binding, options row wiring, override of `ApplyHardwareBenchmarkResults`, and setting `r.RayTracing.Enable`.
**Failed**: Runtime/PIE behavior was not validated in this architect pass, so visual transition behavior and benchmark-tier boundary behavior remain implementation-time checks.
**Wrong Assumptions**: Initial assumption that `r.RayTracing` could be runtime-toggled was invalidated by UE source inspection.
**Spec Changes**: Technical design switched to `r.RayTracing.Enable` + `r.RayTracing.EnableOnDemand` gating and explicit one-time benchmark default policy.

### Round 2
**Tested**: Temporary follow-up prototype focused on benchmark-default lifecycle, adding one-time default initialization in both `ApplyHardwareBenchmarkResults()` and `ApplyNonResolutionSettings()` paths.
**Worked**: Targeted Rider MCP build succeeded for `EMRGameUserSettings.h/.cpp`; the migration-safe initialization pattern is compile-feasible and does not require additional framework hooks.
**Failed**: Live behavior across upgrade scenarios (existing saved settings + prior benchmark data) still requires runtime QA validation.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: `ApplyNonResolutionSettings()` benchmark-default call moved from optional to required for upgrade safety.

### Round 3
**Tested**: Localization-focused temporary prototype implementing a full `RayTracing` options row in `EMROptionsDataRegistry.cpp` using `GetLocalizedText(UIStringTableId, ...)` for name/description/disabled reason and `OverrideTrueDisplayText` / `OverrideFalseDisplayText` for On/Off labels, plus runtime support gating.
**Worked**: Targeted Rider MCP build succeeded for `EMROptionsDataRegistry.cpp`; localization API usage and localized bool-label override path are compile-feasible in current options framework.
**Failed**: Runtime rendering/UI behavior and presence of corresponding `ST_UI` keys still require implementation-time validation in editor/game.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: Localization keys and localized bool-label requirements were made explicit in Data Structures, Implementation Steps, Critical Constraints, and Edge Cases.

### Round 4
**Tested**: Follow-up temporary prototype plus source inspection for bool-label override lifecycle (`EMRListDataObjectStringBool` + `EMRListDataObjectCollection::AddChildListData`) to verify ordering requirements for localized On/Off labels.
**Worked**: Targeted Rider MCP build succeeded; code inspection confirmed `InitDataObject()` runs inside `AddChildListData()`, so configuring localized bool labels before collection insertion is a valid and deterministic approach.
**Failed**: No runtime playtest was performed in this architect pass.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: Added explicit assumption/constraint to set localized bool labels before `AddChildListData()` call.

## Changelog
- v0.1: Added full Technical Specs, assumptions, rejected approaches, and Round 1 prototype validation.
- v0.2: Added Round 2 prototype validation and made `ApplyNonResolutionSettings()` benchmark-default initialization mandatory.
- v0.3: Incorporated user feedback requiring localization-system usage for all new ray-tracing option texts and added explicit string-table keys.
- v0.4: Added Round 3/4 localization-focused prototype validation and explicit bool-label initialization ordering constraint.
- v0.1-note: `specs/README.md` is missing in repository; architect pass followed existing in-repo spec conventions.
