# Feature: Hub Summary

## Status: APPROVED

## Requirements

### Problem
Players in the Hub phase do not have a clear shared in-world summary of run progression (cycle, nightshift progression, cycle revenue, and cycle quota), which makes it harder to quickly understand team status before launching the next NightShift.

### What the Player Can Do
- While in the Hub map, the player can see a world widget that summarizes the current run state.
- The widget shows:
  - Current cycle number
  - Current nightshift number (the next NightShift to be played)
  - Maximum number of NightShifts in the current cycle
  - Team total revenue earned in the current cycle
  - Quota required to validate the current cycle
- Revenue and quota are displayed as integer values.
- When the team is in Hub and is before the last NightShift of the cycle, the quota value is shown in red.
- If the quota has already been reached but the team is still before the last NightShift, the quota value remains red.

### Acceptance Criteria
- In Hub phase, a visible world widget displays cycle number, next NightShift number, max NightShifts in cycle, cycle revenue, and cycle quota.
- Displayed values reflect current run state and update when run state changes.
- Cycle and NightShift display are player-readable values (not raw internal indexing).
- Revenue and quota render as integers.
- Quota text is red whenever the run is in Hub and the upcoming NightShift is still before the last NightShift of that cycle.
- Quota text is not in this red-warning state once the upcoming NightShift is the last one in the cycle.

### Out of Scope
- Changing run rules (nightshifts-per-cycle, quota formulas, progression logic).
- Changing gameplay balance/economy values.
- Adding extra metrics beyond the requested fields.
- Redesigning unrelated Hub UI flows.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated source for cycle index, nightshift index, cycle quota, total/cycle revenue, and run phase.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Delegate broadcasts and replication updates used by UI binding patterns.
- `Source/LOD/Public/Subsystems/EMRRunRulesSubsystem.h` - Exposes `GetNightShiftsPerCycle()` for max nightshifts in current cycle.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - Central run-rule loading and progression behavior.
- `Source/LOD/Public/Data/EMRRunRulesData.h` - Data asset schema containing `NightShiftsPerCycle`.
- `Source/LOD/Public/UI/DEPRECATEDEMRNightShiftStatusWidget.h` - Legacy status-widget contract for cycle/nightshift/revenue/quota integer display.
- `Source/LOD/Private/UI/DEPRECATEDEMRNightShiftStatusWidget.cpp` - Existing pattern for run-state binding and +1 cycle/nightshift display conversion.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - Existing Hub world-widget actor pattern (reference implementation for widget-component setup).
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Concrete world-widget component initialization pattern.
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` - World widget actor pattern with widget class assignment and init.
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - Runtime widget init pattern for world actors.
- `Content/EmergencyRoom/Maps/HubMap.umap` - Target map where the new dedicated summary actor must be placed.

### Existing Patterns
- World-space UI is commonly presented by placed actors containing `UWidgetComponent`.
- UI widgets bind to `AEMRNightShiftGameState` and optionally Team ASC delegates on construct, and unbind on destruct.
- Internal cycle/nightshift indices are 0-based and converted to player-facing +1 values.
- Run rules are queried through `UEMRRunRulesSubsystem` from `GameInstance`.

### Terminology
- Hub phase: pre-NightShift phase where players prepare/select next NightShift.
- Cycle: progression block containing multiple NightShifts.
- Next NightShift number: the upcoming NightShift to be played in the current cycle.
- Max NightShifts in cycle: configured run-rule cap (`NightShiftsPerCycle`).
- Cycle quota: target revenue required to validate the cycle.
- Cycle revenue: team revenue earned in the current cycle window.

## User Feedback
- Do not use the existing tablet NightShift selection widget for this feature.
- The hub summary must be shown by a dedicated new actor placed in the Hub map.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRHubSummaryDisplayActor.h`
- `Source/LOD/Private/Framework/EMRHubSummaryDisplayActor.cpp`
- `Source/LOD/Public/UI/Hub/EMRHubSummaryWorldWidget.h`
- `Source/LOD/Private/UI/Hub/EMRHubSummaryWorldWidget.cpp`
- `Content/EmergencyRoom/UI/Hub/WBP_HubSummaryWorld.uasset`
- `Content/EmergencyRoom/Framework/Hub/BP_HubSummaryDisplayActor.uasset`
- `Content/EmergencyRoom/Maps/HubMap.umap`

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRHubSummaryDisplayActor.h
UCLASS()
class LOD_API AEMRHubSummaryDisplayActor : public AActor
{
    GENERATED_BODY()

public:
    AEMRHubSummaryDisplayActor();
    virtual void BeginPlay() override;

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Summary")
    TObjectPtr<USceneComponent> Root = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Summary")
    TObjectPtr<UWidgetComponent> SummaryWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Summary")
    TSubclassOf<UUserWidget> SummaryWidgetClass;

private:
    void InitializeSummaryWidget();
};
```

```cpp
// Source/LOD/Public/UI/Hub/EMRHubSummaryWorldWidget.h
UCLASS()
class LOD_API UEMRHubSummaryWorldWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void InitializeFromRunState();
    void BindToRunState();
    void UnbindFromRunState();
    void TryBindToTeamASC();
    void UnbindFromTeamASC();
    void RefreshSummary();
    int32 ResolveMaxNightShiftsInCycle() const;
    bool ShouldUseQuotaWarningColor(int32 NextNightShiftDisplay, int32 MaxNightShiftsInCycle, EER_RunPhase RunPhase) const;

    UFUNCTION()
    void OnTotalRevenueChanged(const FOnAttributeChangeData& ChangeData);

    void HandleCycleInfoUpdated(int32 CycleIndex, float CycleQuota, float CycleStartRevenue);
    void HandleRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase);

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CurrentCycleNumber = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CurrentNightShiftNumber = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_MaxNightShiftInCycle = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CurrentCycleRevenue = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CurrentCycleQuota = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Summary")
    FSlateColor QuotaWarningColor = FSlateColor(FLinearColor::Red);

    FSlateColor DefaultQuotaColor;

    TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
    TWeakObjectPtr<UAbilitySystemComponent> CachedTeamASC;

    FDelegateHandle RevenueDelegateHandle;
    FDelegateHandle CycleInfoDelegateHandle;
    FDelegateHandle RunPhaseChangedHandle;

    int32 CachedDisplayedCycle = INDEX_NONE;
    int32 CachedDisplayedNightShift = INDEX_NONE;
    int32 CachedDisplayedMaxNightShift = INDEX_NONE;
    int32 CachedDisplayedCycleRevenue = INDEX_NONE;
    int32 CachedDisplayedCycleQuota = INDEX_NONE;
    bool bCachedQuotaWarning = false;
};
```

### Implementation Steps
1. Add a dedicated world-display actor class.
- Implement `AEMRHubSummaryDisplayActor` with a root scene component and one `UWidgetComponent`.
- Configure widget component for world-space rendering (`SetWidgetSpace(World)`, `SetDrawAtDesiredSize(true)`, no collision).
- Add `SummaryWidgetClass` as `EditDefaultsOnly` under `EMR|Hub|Summary` and initialize widget in `BeginPlay`.

2. Add a dedicated summary widget C++ class.
- Create `UEMRHubSummaryWorldWidget` as a read-only presenter for Hub summary values.
- Bind required text blocks for: cycle, next nightshift, max nightshifts, cycle revenue, cycle quota.
- Cache displayed values and only write text/color on change.

3. Bind summary widget to existing replicated state and ASC.
- On construct, resolve `AEMRNightShiftGameState` and bind delegates:
  - `OnCycleInfoUpdated`
  - `OnRunPhaseChanged`
- Bind Team ASC revenue attribute delegate for total-revenue updates and derive cycle revenue via `GetCurrentCycleRevenue()`.
- Unbind all handles in `NativeDestruct`.

4. Compute displayed values and warning state.
- Compute player-facing values:
  - `CycleNumber = CurrentCycleIndex + 1`
  - `NextNightShiftNumber = clamp(NightShiftIndexInCycle + 1, 1, MaxNightShiftsInCycle)`
  - `CycleRevenue = round(GetCurrentCycleRevenue())`
  - `CycleQuota = floor(GetCurrentCycleQuota())`
- Resolve max nightshifts via `UEMRRunRulesSubsystem::GetNightShiftsPerCycle()` from `GameInstance`, fallback to `1`.
- Apply warning color rule exactly:
  - `RunPhase == Hub && NextNightShiftNumber < MaxNightShiftsInCycle`
- Keep warning independent from quota reached/not reached.

5. Add defensive runtime refresh path.
- Use `NativeTick` to recover from late `GameState`/ASC availability and late run-rules initialization.
- Keep refresh lightweight via cached value comparisons.

6. Create and wire assets for the new actor-driven placement.
- Create `WBP_HubSummaryWorld` deriving from `UEMRHubSummaryWorldWidget` and bind required text widget names.
- Create `BP_HubSummaryDisplayActor` deriving from `AEMRHubSummaryDisplayActor` and assign `SummaryWidgetClass = WBP_HubSummaryWorld`.

7. Place dedicated actor in Hub map.
- Add one instance of `BP_HubSummaryDisplayActor` into `HubMap` at the intended location/orientation.
- Ensure actor is visible/readable in normal Hub player camera usage.

8. Keep existing tablet selection widget untouched.
- Do not add summary fields or summary logic into `UEMRCommonHubNightShiftSelectionWidget`.
- Preserve all existing selection behavior and bindings.

### WorldEvents
- No new authoritative gameplay state mutation events are introduced.
- Existing authoritative publishers remain unchanged:
  - `AEMRHubGameMode` / `UEMRRunRulesSubsystem` mutate run state.
  - `AEMRNightShiftGameState` replicates run-phase/cycle/quota state.
  - Team ASC replicates revenue attribute.
- New subscribers:
  - `UEMRHubSummaryWorldWidget` subscribes read-only to replicated `AEMRNightShiftGameState` + Team ASC delegates.
- Cross-system signal documentation:
  - Publisher: `AEMRNightShiftGameState` -> Signal: `OnCycleInfoUpdated`, `OnRunPhaseChanged` -> Subscriber: `UEMRHubSummaryWorldWidget` (client + listen-server local UI thread).
  - Publisher: Team ASC -> Signal: total revenue attribute changed -> Subscriber: `UEMRHubSummaryWorldWidget`.

### Critical Constraints
- Summary UI must be hosted by a dedicated placed actor in `HubMap`; do not reuse the tablet selection widget.
- UI must remain read-only and must not mutate authoritative gameplay state.
- Keep warning-color rule exact to requirement (Hub + before last NightShift).
- New editor-exposed `UPROPERTY` fields must use parent category `EMR`.
- Preserve multiplayer correctness: values come from replicated state/attributes only.

### Edge Cases
- Widget initializes before `AEMRNightShiftGameState` exists: display safe defaults and retry binding.
- Run-rules subsystem/data not ready on first frame: temporary max-nightshift fallback `1`, then refresh when available.
- Revenue updates arrive before cycle info: cycle revenue still derives correctly from `GetCurrentCycleRevenue()`.
- Unexpected non-Hub run phase while in `HubMap` (restore/transitional): quota warning must be off.
- Missing/incorrect widget class assignment on actor: actor should fail safely without crash and log warning.

### Acceptance Criteria
- A new dedicated actor placed in `HubMap` displays the Hub summary world widget.
- Existing tablet selection widget is not used for this summary feature.
- Summary shows cycle number, next nightshift number, max nightshifts, cycle revenue, and cycle quota as integers.
- Quota text turns red only under the specified condition and stays red even if quota is already reached while that condition remains true.
- Feature works for multiplayer clients through replicated run-state data.

## Assumptions
- [x] A dedicated actor + widget-component setup compiles cleanly with existing module dependencies.
- [x] Dedicated summary widget logic can read `AEMRNightShiftGameState` + `UEMRRunRulesSubsystem` in widget context.
- [x] Next NightShift display can use `NightShiftIndexInCycle + 1` semantics in Hub context.
- [ ] `HubMap` authoring and actor placement can be completed in this environment during development.
- [ ] `WBP_HubSummaryWorld` bind-widget names can be kept stable after designer formatting passes.
- [ ] Existing `WBP_NightShiftSummary` is either safely replaceable or not required for this implementation path.

## Rejected Approaches

### Approach: Extend `UEMRCommonHubNightShiftSelectionWidget` with summary fields
**Tried**: Designed summary directly in the existing tablet NightShift selection widget.  
**Failed because**: User explicitly rejected this UX placement and requested a dedicated actor in `HubMap`.  
**Lesson**: Keep summary display as a separate world actor/widget path.

### Approach: Spawn summary actor dynamically from Hub GameMode
**Tried**: Considered runtime spawn in `AEMRHubGameMode` to avoid map edits.  
**Failed because**: Requirement is explicit map placement of a new actor, and runtime spawn adds unnecessary placement variability.  
**Lesson**: Use map-authored placement for deterministic location and art iteration.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-only prototype file (`EMRHubSummaryPrototype.cpp`) that computed cycle, next-nightshift, max-nightshift, cycle-revenue, cycle-quota, and quota-warning booleans from `AEMRNightShiftGameState` + `UEMRRunRulesSubsystem`.  
**Worked**:
- APIs required for summary calculations compile together.
- Warning rule `Hub && NextNightShift < MaxNightShifts` is directly representable.
- Integer conversion strategy (`RoundToInt` / `FloorToInt`) compiles and matches existing UI style.  
**Failed**:
- No runtime validation in this compile-only round.  
**Wrong Assumptions**:
- None invalidated.  
**Spec Changes**:
- Confirmed no new replicated fields are needed.

### Round 2
**Tested**: Temporary compile-only prototype (`EMRHubSummarySelectionWidgetPrototype.cpp`) integrating summary helpers into existing selection-widget context.  
**Worked**:
- Widget-context run-rules lookup and text-update helpers compile.  
**Failed**:
- Approach conflicts with explicit user feedback requiring a dedicated actor and separate widget.  
**Wrong Assumptions**:
- Assumption that reusing tablet selection widget was acceptable was wrong.  
**Spec Changes**:
- Superseded tablet-widget integration with dedicated actor/widget architecture.

### Round 3
**Tested**: Temporary compile-only prototype (`EMRHubSummaryActorPrototype.cpp`) for dedicated actor widget-component initialization pattern (world-space widget, class assignment, non-interactive collision).  
**Worked**:
- Actor-side widget-component setup compiles and aligns with existing world-widget actor patterns.  
**Failed**:
- No runtime map-placement verification in this round.  
**Wrong Assumptions**:
- None invalidated.  
**Spec Changes**:
- Locked actor class responsibilities and initialization contract.

### Round 4
**Tested**: Temporary compile-only prototype (`EMRHubSummaryWidgetPrototype.cpp`) for dedicated widget value derivation and warning-state computation using `AEMRNightShiftGameState` and `UEMRRunRulesSubsystem`.  
**Worked**:
- Dedicated widget data path compiles and supports required integer values + warning rule.
- Confirms architecture works without touching tablet selection widget code.  
**Failed**:
- No runtime visual/readability validation in this round.  
**Wrong Assumptions**:
- None invalidated.  
**Spec Changes**:
- Finalized dedicated widget calculation/binding flow and fallback behavior.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added initial technical design and compile-validated prototype strategy.
- `v0.3` - Refined widget-context integration details after second prototype validation.
- `v0.4` - Recorded user feedback rejecting tablet-widget reuse and requiring dedicated placed Hub actor.
- `v0.5` - Reworked Technical Specs to dedicated actor + dedicated widget architecture; added prototype rounds 3 and 4.
