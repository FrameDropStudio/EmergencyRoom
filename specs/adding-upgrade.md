# Feature: Adding Upgrade

## Status: APPROVED

## Requirements

### Problem
The Hub upgrade system currently has no dispenser-focused economy upgrade, so players cannot improve Item Dispenser affordability across a run.

### What the Player Can Do
- During Hub upgrade voting, players can be offered a new upgrade: **Item Dispenser Sales**.
- If this upgrade wins, Item Dispenser prices are reduced by a configurable percentage per purchase (editor-editable).
- The same upgrade can be offered again in later Hub phases and can stack multiple times.
- Stacking continues until total discount reaches 100% or more, then this upgrade stops appearing in random offers.
- Players see discounted prices directly in the dispenser.
- Discounted prices always round down (floor) and never go below 0.
- When any discount is active, the dispenser price text changes color, including both:
  - slot price text
  - order total price text

### Acceptance Criteria
- Item Dispenser Sales can appear in Hub upgrade offers and be selected like other upgrades.
- Winning this upgrade increases cumulative dispenser discount by an editor-editable amount.
- Cumulative discount persists for the current run.
- Upgrade remains offer-eligible while cumulative discount is below 100%, and is excluded at 100% or higher.
- Dispenser spend cost uses the discounted value.
- Discount computation floors the final price and clamps it to a minimum of 0.
- Both slot cost text and order total text display discounted values and use discount-active color.
- Multiplayer clients observe consistent discounted prices and spend behavior.

### Out of Scope
- Changes to Hub voting rules/timers/tie rules.
- Changes to non-dispenser economy systems.
- Cross-session permanent progression.

### Open Questions (if any)
- None.

---

## User Feedback
I want all the upgrades editable variables to our difficultytuning data asset

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Central tuning asset to host upgrade tunables (new sales + coffee values).
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Entry point that loads and exposes the difficulty tuning asset.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub upgrade offer filtering logic where the 100% sales threshold is enforced.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Applies run upgrades to placed actors; best place to push coffee tuning onto machines.
- `Source/LOD/Public/Interaction/EMRCoffeeMachineActor.h` - Existing coffee-upgrade runtime tunables currently actor-local (to be centralized).
- `Source/LOD/Private/Interaction/EMRCoffeeMachineActor.cpp` - Coffee payload and brew behavior wiring.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated run-upgrade stacks and shared runtime state.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Existing difficulty tuning loading helper already available in GameState.
- `Source/LOD/Public/GAS/EMRTags.h` - Run-upgrade tag declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Run-upgrade tag definitions.
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - Authoritative dispenser pricing + widget update API surface.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Authoritative spend and price-display computations.
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h` - Slot cost text API.
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserSlotWidget.cpp` - Slot text rendering implementation.
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserOrderWidget.h` - Order total text API.
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserOrderWidget.cpp` - Order total text rendering implementation.
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - Persisted run-upgrade stacks across Hub/NightShift travel.

### Existing Patterns
- Runtime gameplay tuning is already centralized in `UEMRDifficultyTuningData` and loaded through subsystem config.
- Upgrade activation state is represented by replicated run-upgrade stacks (`ActiveRunUpgradeStacks`).
- Hub offer filtering is server-authoritative in `AEMRHubGameMode`.
- NightShift actor enable/apply pass is server-authoritative in `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors`.
- Dispenser spend/display logic is already server-authoritative and replicated to clients.

### Terminology
- `RunUpgrade`, `UpgradeTag`, `ActiveRunUpgradeStackCount`
- `DifficultyTuning`
- `ItemDispenserSales`
- `DisplayedTotalCost`

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h`
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Public/Interaction/EMRCoffeeMachineActor.h`
- `Source/LOD/Private/Interaction/EMRCoffeeMachineActor.cpp`
- `Source/LOD/Public/Interaction/EMRItemDispenser.h`
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp`
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h`
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserSlotWidget.cpp`
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserOrderWidget.h`
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserOrderWidget.cpp`
- `Content/EmergencyRoom/Gameplay/Upgrades/` (new Item Dispenser Sales data asset)

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRDifficultyTuningData.h
USTRUCT(BlueprintType)
struct FEMRCoffeeUpgradeTuning
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|Coffee", meta = (ClampMin = "1"))
    int32 MaxServingsPerFill = 5;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|Coffee", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float PatienceRestorePercentOfMax = 0.5f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|Coffee", meta = (ClampMin = "0.1"))
    float BrewFillDurationSeconds = 3.0f;
};

USTRUCT(BlueprintType)
struct FEMRItemDispenserSalesUpgradeTuning
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|ItemDispenserSales", meta = (ClampMin = "0.0"))
    float DiscountPercentPerStack = 30.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|ItemDispenserSales")
    FLinearColor DiscountedPriceColor = FLinearColor(0.2f, 0.9f, 0.3f, 1.0f);
};

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades")
const FEMRCoffeeUpgradeTuning& GetCoffeeUpgradeTuning() const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades")
const FEMRItemDispenserSalesUpgradeTuning& GetItemDispenserSalesUpgradeTuning() const;
```

```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags::RunUpgrade
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemDispenserSales);
}
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
const UEMRDifficultyTuningData* GetDifficultyTuningData() const;
```

```cpp
// Source/LOD/Public/Interaction/EMRCoffeeMachineActor.h
void ApplyUpgradeTuning(const FEMRCoffeeUpgradeTuning& InTuning);
```

```cpp
// Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h
UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
void SetCostColor(const FLinearColor& InColor);

// Source/LOD/Public/UI/Interaction/EMRItemDispenserOrderWidget.h
UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
void SetTotalCostColor(const FLinearColor& InColor);
```

### Implementation Steps
1. Add `EMR.RunUpgrade.ItemDispenserSales` gameplay tag.
2. Add upgrade tuning structs and getters to `UEMRDifficultyTuningData`:
   - Coffee upgrade tuning (servings, restore percent, brew duration).
   - Item Dispenser Sales tuning (discount percent per stack, discounted price color).
3. Expose read access to difficulty tuning from runtime gameplay systems:
   - Add `GetDifficultyTuningData()` on `AEMRNightShiftGameState`.
   - Use that GameState accessor from Hub/NightShift/Dispenser code paths to avoid duplicate tuning-loading logic.
4. Update Hub upgrade filtering in `StartHubUpgradeVote`:
   - For `ItemDispenserSales`, compute `CurrentStack * DifficultyTuning.DiscountPercentPerStack`.
   - Exclude this upgrade when computed value is `>= 100`.
5. Update coffee-upgrade runtime application:
   - In `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors`, read coffee tuning from difficulty asset.
   - Push tuning onto each coffee machine via `ApplyUpgradeTuning(...)` before/with enable checks.
6. Update dispenser pricing with difficulty-tuned sales values:
   - Read discount percent per stack from difficulty tuning.
   - Compute effective discount from active run-upgrade stacks.
   - Apply floor+clamp to discounted unit price.
   - Use discounted unit price consistently for slot display, order total display, and authoritative spend.
7. Add discounted color application for both required text targets:
   - Slot price text color in slot widget.
   - Order total text color in order widget.
   - Color source is `DifficultyTuning.ItemDispenserSalesUpgradeTuning.DiscountedPriceColor` when discount is active.
8. Add Item Dispenser Sales upgrade data asset in content and include it in Hub `RunUpgradePool`.

### WorldEvents
- `AEMRHubGameMode::StartHubUpgradeVote(...)` remains the authoritative offer publication point; sales-threshold exclusion happens server-side.
- `AEMRNightShiftGameState::AddActiveRunUpgradeStack(...)` remains authoritative run-upgrade mutation.
- `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors(...)` remains authoritative runtime application point for upgrade effects on world actors.
- `AEMRItemDispenser` remains authoritative for price/spend mutations; clients consume replicated display state.

### Critical Constraints
- Upgrade tuning source of truth must be `UEMRDifficultyTuningData`.
- Sales pricing logic used for spend must exactly match displayed pricing logic.
- Pricing must use floor semantics and clamp to non-negative values.
- Sales offer suppression must trigger at cumulative discount `>= 100%`.
- No authoritative economy state mutation on clients.

### Edge Cases
- Difficulty tuning asset missing at runtime: fall back to safe defaults (no sales discount; no crash).
- Sales discount percent per stack <= 0: sales threshold may never be reached unless capped by asset `MaxPurchaseCount`.
- Cumulative discount above 100%: effective discount clamps to 100% and price remains 0.
- Empty/invalid item data in slot: displayed and spent price remains clamped at 0.
- Missing UMG cost text bindings: gameplay proceeds; only color updates may be absent.

### Acceptance Criteria
- Item Dispenser Sales appears and stacks normally until its cumulative discount reaches at least 100%.
- Threshold logic is driven by Difficulty Tuning values.
- Coffee and Item Dispenser upgrade tunables are editable in Difficulty Tuning data asset.
- Dispenser spend/display use the same discounted floor+clamp math.
- Both slot price and order total texts change to discount color when sales discount is active.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRDifficultyTuningData` can be extended with upgrade-specific structs without breaking existing consumers.
- [x] Hub and NightShift gameplay paths can both resolve difficulty tuning via existing subsystem-config loading patterns.
- [x] Coffee machine tunables can be applied at runtime from NightShiftGameMode without changing authority model.
- [x] Dispenser price color API additions compile cleanly with existing widget classes.
- [x] A single GameState-level `GetDifficultyTuningData()` accessor can serve Hub/NightShift/Dispenser paths without extra loader duplication.
- [ ] Existing UMG widget blueprints expose the expected bound text widgets for runtime color changes.
- [ ] The active subsystem config in content points to a Difficulty Tuning asset that includes these new upgrade fields.

## Rejected Approaches

### Approach: Keep upgrade tunables distributed (GameState/Actor/UI) and only move ItemDispenserSales percent
**Tried**: Partial centralization where only one variable moved to Difficulty Tuning.
**Failed because**: Conflicts with user feedback requiring upgrade variables to be editable from Difficulty Tuning.
**Lesson**: Upgrade-facing tuning should be centralized in one tuning asset.

### Approach: Store ItemDispenserSales threshold solely in `MaxPurchaseCount`
**Tried**: Use data-asset max purchases as the only stop condition.
**Failed because**: Threshold depends on editable percent-per-stack, so a static purchase cap cannot reliably represent 100%.
**Lesson**: Runtime threshold calculation from Difficulty Tuning is required.

### Approach: Separate difficulty-tuning loading logic in each system (HubGameMode + Dispenser + NightShiftGameMode)
**Tried**: Independent `CollectLoadedSubsystemConfig(...)` reads in each class.
**Failed because**: Repeats loading logic and increases coupling/maintenance cost.
**Lesson**: Prefer one shared accessor through `AEMRNightShiftGameState::GetDifficultyTuningData()`.

## Prototype Validation

### Round 1
**Tested**: Prototype edits adding `ItemDispenserSales` tag, shared per-stack discount config on `AEMRNightShiftGameState`, Hub candidate-offer threshold filtering, and discounted dispenser spend/display math (floor + clamp).  
**Worked**: Rider MCP targeted build succeeded for all touched prototype files; proposed APIs and call sites compile in existing architecture.  
**Failed**: Price text color API wiring in UI widgets was not included in this prototype round.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Initial working architecture established.

### Round 2
**Tested**: Prototype edits adding widget color setter APIs on slot/order widgets and wiring dispenser-driven color updates for both slot price text and order-total text.  
**Worked**: Rider MCP targeted build succeeded for touched UI/dispenser/tag files; color API signatures and call paths compile with current widget classes.  
**Failed**: Runtime UMG binding verification (actual BP text block names/content assignment) was not validated in architect phase.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Color application path technically validated.

### Round 3
**Tested**: Re-architecture prototype after user feedback, with upgrade tunables centralized in `UEMRDifficultyTuningData` (coffee + item-dispenser-sales), Hub filtering driven by difficulty-tuned sales percent, NightShift coffee tuning application, and dispenser pricing/color reading from Difficulty Tuning.  
**Worked**: Rider MCP targeted build succeeded across all touched files in this prototype.  
**Failed**: Runtime content validation (actual asset wiring in subsystem config and widget BP bindings) not validated in architect phase.  
**Wrong Assumptions**: Earlier assumption that GameState-local per-stack discount config should be the source of truth is now superseded by user feedback.  
**Spec Changes**: Technical Specs shifted to Difficulty-Tuning-first architecture for upgrade variables.

### Round 4
**Tested**: Refined prototype using a single `AEMRNightShiftGameState::GetDifficultyTuningData()` accessor consumed by Hub filtering, NightShift coffee-application pass, and dispenser pricing/color logic.  
**Worked**: Rider MCP targeted build succeeded with this lower-coupling accessor pattern.  
**Failed**: Runtime validation of final content asset assignments and widget BP bindings still pending developer/editor pass.  
**Wrong Assumptions**: None newly invalidated.  
**Spec Changes**: Removed redundant per-class tuning-loader requirement and standardized on GameState accessor flow.

## Changelog
- `v0.1` - Architect Pass 1 added initial Technical Specs and Prototype Validation Round 1.
- `v0.2` - Architect Pass 2 validated widget price-color wiring and added Prototype Validation Round 2.
- `v0.3` - Architect Pass 1 (feedback restart) moved upgrade tunables to Difficulty Tuning architecture and added Prototype Validation Round 3.
- `v0.4` - Architect Pass 2 (feedback restart) validated a single GameState difficulty-tuning accessor flow and added Prototype Validation Round 4.
- `v0.3-note` - `specs/README.md` is missing in this repository; format follows existing project spec conventions.
