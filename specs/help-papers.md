# Feature: Help papers

## Status: APPROVED

## Requirements

### Problem
Players currently cannot reliably know which exams and treatments correspond to each pathology while treating patients, causing uncertainty and avoidable mistakes during care flow.

### What the Player Can Do
- The player can read an in-world reference paper that lists each pathology with the exams required for that pathology.
- The player can read a separate in-world reference paper that lists each pathology with the treatments required for that pathology.
- In multiplayer, every player can see these two reference papers during gameplay.
- Players do not need to interact with the papers; they are passive visual references only.

### Acceptance Criteria
- Two distinct helper papers exist as world-widget references.
- One paper presents pathology-to-required-exams mappings.
- One paper presents pathology-to-required-treatments mappings.
- Each paper shows all mapped pathologies and associated entries from authored mapping data.
- Displayed labels use localized text when available, with fallback to readable tag-derived text when localization is missing.
- Papers are visible to all players in multiplayer.
- Papers are non-interactable (no click/use/input behavior).
- Paper contents are static during runtime.

### Out of Scope
- Automatic placement of papers in the level (you will place them manually).
- Changing diagnosis/treatment gameplay rules.
- Adding new pathologies, exams, or treatments content.
- Making papers interactive, movable, or player-owned.
- Runtime refresh/update behavior for paper content.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Central source for exam/treatment mapping data table references used by gameplay systems.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Builds pathology-to-required-exams cache from `GetExamRequirementsFromPathologyTable()`.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Builds pathology-to-treatments cache from `GetTreatmentsFromPathologyMappingTable()`.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - Defines row schema for pathology and `RequiredExams`.
- `Source/LOD/Public/Data/EMRTreatmentForPathologyMapping.h` - Defines row schema for pathology and `Treatments`.
- `Source/LOD/Public/Subsystems/EMRLocalizationSubsystem.h` - Existing subsystem to convert gameplay tags into player-facing localized text.
- `Source/LOD/Private/Subsystems/EMRLocalizationSubsystem.cpp` - Uses `DT_Localization_GameplayTags` and fallback tag-name formatting.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Existing non-interactive world widget component setup pattern.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Example of interactive vs non-interactive world-widget collision setup.
- `Source/LOD/Private/Components/EMRPlayerWidgetInteractionComponent.cpp` - Confirms widget interaction depends on widget collision/hit-testing.
- `Content/EmergencyRoom/Gameplay/Machine/DT_ExamRequiredForPathologyMapping.uasset` - Authored exam mapping asset.
- `Content/EmergencyRoom/Gameplay/Treatment/DT_TreatmentForPathology.uasset` - Authored treatment mapping asset.
- `Source/LOD/Public/Framework/EMRAssetManager.h` - Provides `CollectLoadedSubsystemConfig` and `LoadSubsystemConfig` used to obtain mapping tables in runtime code.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Existing pattern for deferred config availability via `LoadSubsystemConfig` callback and retry.

### Existing Patterns
- Mapping data is loaded through `UEMRSubsystemConfig` and cached in subsystem `TMap<FGameplayTag, FGameplayTagContainer>`.
- Display-only world widgets use `UWidgetComponent` with `EWidgetSpace::World`, `SetDrawAtDesiredSize(true)`, and `SetCollisionEnabled(ECollisionEnabled::NoCollision)`.
- Gameplay tag names are typically resolved through `UEMRLocalizationSubsystem`.
- Multiplayer-visible reference actors can be map-placed and derive read-only UI from shared data assets locally on each client.
- For soft-loaded config, systems retry via `UEMRAssetManager::LoadSubsystemConfig(FStreamableDelegate::CreateUObject(...))`.

### Terminology
- `Pathology`: gameplay tag under `EMR.Patient.Pathology.*`.
- `Required Exams`: exam ability tags mapped per pathology in `DT_ExamRequiredForPathologyMapping`.
- `Required Treatments`: treatment ability tags mapped per pathology in `DT_TreatmentForPathology`.
- `World Widget`: `UWidgetComponent` rendered in 3D world space.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Reference/EMRPathologyReferencePaperWidget.h` (new)
- `Source/LOD/Private/UI/Reference/EMRPathologyReferencePaperWidget.cpp` (new)
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` (new)
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` (new)
- `Content/EmergencyRoom/UI/Gameplay/WBP_PathologyReferencePaperBase.uasset` (new)
- `Content/EmergencyRoom/UI/Gameplay/WBP_PathologyReferencePaper_Exams.uasset` (new)
- `Content/EmergencyRoom/UI/Gameplay/WBP_PathologyReferencePaper_Treatments.uasset` (new)
- `Content/EmergencyRoom/Gameplay/Reference/BP_PathologyReferencePaper_Exams.uasset` (new)
- `Content/EmergencyRoom/Gameplay/Reference/BP_PathologyReferencePaper_Treatments.uasset` (new)

### Data Structures

```cpp
UENUM(BlueprintType)
enum class EEMRPathologyReferencePaperType : uint8
{
    Exams,
    Treatments
};

USTRUCT(BlueprintType)
struct LOD_API FEMRPathologyReferenceRowView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Reference")
    FText PathologyLabel;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Reference")
    TArray<FText> RequirementLabels;
};
```

```cpp
UCLASS(Abstract, BlueprintType)
class LOD_API UEMRPathologyReferencePaperWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Reference")
    void InitializePaper(EEMRPathologyReferencePaperType InPaperType);

protected:
    virtual void NativeConstruct() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Reference")
    EEMRPathologyReferencePaperType PaperType = EEMRPathologyReferencePaperType::Exams;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Title = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_Body = nullptr;

    UFUNCTION(BlueprintImplementableEvent, Category = "EMR|Reference", meta = (DisplayName = "On Reference Rows Built"))
    void BP_OnReferenceRowsBuilt(const TArray<FEMRPathologyReferenceRowView>& Rows);

private:
    void BuildRowsAndRefresh();
    void RequestSubsystemConfigIfNeeded();
    void HandleSubsystemConfigLoaded();
    bool ResolveMappingTables(UDataTable*& OutExamTable, UDataTable*& OutTreatmentTable) const;
    FText LocalizeTag(const FGameplayTag& Tag) const;

    bool bConfigLoadRequested = false;
};
```

```cpp
UCLASS()
class LOD_API AEMRPathologyReferencePaperActor : public AActor
{
    GENERATED_BODY()

public:
    AEMRPathologyReferencePaperActor();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<USceneComponent> Root = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<UWidgetComponent> PaperWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reference")
    EEMRPathologyReferencePaperType PaperType = EEMRPathologyReferencePaperType::Exams;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reference")
    TSubclassOf<UUserWidget> PaperWidgetClass;
};
```

### Implementation Steps
1. Add new reference widget C++ class (`UEMRPathologyReferencePaperWidget`) that builds a static list of rows from the two existing mapping tables in `UEMRSubsystemConfig`.
2. In widget build path:
- Get `UEMRLocalizationSubsystem` and localize pathology/exam/treatment tags.
- Fallback to last segment of gameplay tag string when localization entry is missing.
- Sort by pathology tag string and per-row requirement tag string for deterministic paper ordering.
3. Implement deferred config loading:
- First try `UEMRAssetManager::Get().CollectLoadedSubsystemConfig(...)`.
- If unavailable, call `LoadSubsystemConfig` once (guarded by `bConfigLoadRequested`) with delegate and rebuild once loaded.
- Keep paper content static after successful initial build.
4. Add new world actor (`AEMRPathologyReferencePaperActor`) containing `UWidgetComponent` configured as display-only:
- `EWidgetSpace::World`
- `SetDrawAtDesiredSize(true)`
- `SetCollisionEnabled(ECollisionEnabled::NoCollision)`
- `SetGenerateOverlapEvents(false)`
- `SetWindowFocusable(false)`
5. In actor `BeginPlay`, ensure widget class is applied and call `InitializePaper(PaperType)` on widget instance.
6. Create widget blueprints in editor:
- `WBP_PathologyReferencePaperBase` derived from `UEMRPathologyReferencePaperWidget` with readable title/body presentation.
- `WBP_PathologyReferencePaper_Exams` and `WBP_PathologyReferencePaper_Treatments` children with default `PaperType` and title styling.
7. Create actor blueprints in editor:
- `BP_PathologyReferencePaper_Exams` and `BP_PathologyReferencePaper_Treatments` derived from `AEMRPathologyReferencePaperActor` with matching widget class and paper type.
8. Developer places both actor blueprints manually in level (out of scope for this feature automation).

### WorldEvents
- No gameplay WorldEvents are introduced.
- Feature is read-only UI presentation from authored mapping tables.
- No authoritative gameplay state mutation and no client-to-server commands.

### Critical Constraints
- Keep the papers non-interactable: widget component must not be clickable/hit-test target in world interaction flow.
- Do not change exam/treatment logic or any queue/treatment subsystem behavior.
- Use localized text when available for all displayed tags, with deterministic fallback formatting.
- Keep content static during runtime after first successful build.
- Avoid hard-coded direct asset path loading for mapping tables; resolve through existing `UEMRSubsystemConfig` path.

### Edge Cases
- Subsystem config not loaded yet when widget constructs: widget must request load and rebuild once.
- Missing mapping tables: show a safe fallback message in body and avoid crashes.
- Empty row entries or invalid tags: skip invalid rows/tags.
- Missing localization key/string-table entry: display readable fallback from tag leaf name.
- Dedicated server world: widget creation path should not assume local player context.

### Acceptance Criteria
- Two actor blueprints exist, one exams paper and one treatments paper, and can be manually placed in level.
- Each paper displays pathology mappings from corresponding authored data table.
- All displayed entries are localized when available; fallback text is readable and deterministic.
- Papers are visible in world for all players and do not accept interaction clicks/use.
- Papers remain static and do not mutate gameplay systems.

## Assumptions
<!-- Developer validates during implementation -->
- [x] New C++ world-widget actor and widget classes compile in module `LOD` with existing dependencies.
- [x] `UEMRAssetManager::LoadSubsystemConfig` callback can safely be invoked from `UUserWidget` ownership context.
- [ ] In gameplay runtime, required mapping tables are populated in `UEMRSubsystemConfig` for all target maps.
- [ ] The amount of mapping data fits readable paper UI without requiring pagination.

## Rejected Approaches

### Approach: Hard-coded asset path loads inside widget
**Tried**: Directly loading `DT_ExamRequiredForPathologyMapping` and `DT_TreatmentForPathology` via object path in widget code.
**Failed because**: Introduces brittle hard references and bypasses project config pattern.
**Lesson**: Resolve tables through `UEMRSubsystemConfig` to stay aligned with architecture.

### Approach: Interactive widget papers
**Tried**: Reusing interactive world-widget collision setup (`QueryOnly` + visibility blocking) similar to machine screens.
**Failed because**: Conflicts with requirement that papers are non-interactable.
**Lesson**: Display-only widgets must use no-collision configuration.

### Approach: Timer-based polling for config availability
**Tried**: Using a repeating timer in widget code to poll until `SubsystemConfig` appears.
**Failed because**: Adds unnecessary ticking/polling complexity for a one-shot asset load concern.
**Lesson**: Use `LoadSubsystemConfig` callback once, then rebuild deterministically.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype C++ actor + UUserWidget implementation that iterated mapping rows, localized tags, and rendered static paper text in a world widget.
**Worked**: Prototype files compiled successfully (Rider build success), and the design proved feasible with existing module dependencies and data row types.
**Failed**: Initial parallel file write race created one missing folder during prototype setup; fixed by serializing directory creation.
**Wrong Assumptions**: None for architecture/design; only tooling race in setup.
**Spec Changes**: Added explicit deferred-subsystem-config loading strategy and deterministic sort requirement.

### Round 2
**Tested**: Temporary prototype widget using `UEMRAssetManager::LoadSubsystemConfig(FStreamableDelegate::CreateUObject(...))` with one-shot load guard from `NativeConstruct`.
**Worked**: Prototype compiled successfully (Rider build success), validating callback usage from a `UUserWidget` context.
**Failed**: No compile-time failures for the tested flow.
**Wrong Assumptions**: None found in this round.
**Spec Changes**: Marked callback-context assumption as validated and documented one-shot load guard in Implementation Steps/Data Structures.

## Changelog
- v0.1: Initial technical spec drafted from requirements and codebase patterns.
- v0.2: Added pass-1 prototype results and finalized non-interactive world-widget architecture.
- v0.3: Pass-2 validation completed for deferred config callback in widget context; assumptions and loading guard updated.
