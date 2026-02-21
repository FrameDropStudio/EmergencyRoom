# Feature: Adding New Upgrade

## Status: APPROVED

## Requirements

### Problem
Players need to expand treatment capacity through Hub upgrades, but only when the selected NightShift map can still gain additional treatment beds.

### What the Player Can Do
- During Hub upgrade voting, players can select a treatment-bed expansion upgrade.
- Each purchase unlocks exactly one additional treatment bed for gameplay.
- Locked treatment beds are completely hidden in the game until unlocked.
- Unlocked beds behave exactly like existing treatment beds and integrate into normal patient flow.
- When players select a NightShift map that has no remaining locked beds, the bed upgrade is not offered in that Hub vote.
- When players select a NightShift map that still has locked beds remaining, the bed upgrade is eligible to be offered.
- Bed unlocks use a stack/count system (same unlock logic style as coffee machines), not per-bed persistence tracking.

### Acceptance Criteria
- The bed expansion upgrade appears in Hub voting only when the selected NightShift map still has unlockable beds remaining.
- The effective maximum upgrade count is bounded by the number of addable beds available for that map/content.
- Buying one stack unlocks one hidden bed, no more and no less.
- Locked beds are fully hidden and cannot be interacted with or assigned by patient flow.
- Unlocked beds are assigned/used by patient flow exactly like pre-existing beds.
- If a map has no locked beds left, the bed upgrade is excluded from its future vote offers.
- Unlocking is driven by current stack count thresholds, not by storing which exact bed was unlocked first.
- System behavior remains stable if content configuration is inconsistent, and issues are diagnosable.

### Out of Scope
- Creating a new treatment-bed class.
- Reworking treatment mechanics.
- Replacing the Hub voting flow/UI architecture.
- Any non-bed upgrade changes.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Owns `StartHubUpgradeVote(UEMRNightShiftDefinition*)` with selected NightShift context available for upgrade filtering.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Current offer-generation path enforces `MaxPurchaseCount`; extension point for selected-map bed-upgrade eligibility.
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - NightShift asset includes the map (`HospitalLevel`) used for selected-map logic.
- `Source/LOD/Public/Data/EMRRunUpgradeDefinition.h` - Upgrade identity/tag/cap model used by Hub upgrade pool.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Existing runtime method `ApplyRunUpgradesToNightShiftActors()` where stack-driven actor enablement is applied.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Existing upgrade-to-world application and content validation pattern (currently used for coffee machines).
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - Existing bed actor class to reuse.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Bed registers/unregisters with treatment subsystem at BeginPlay/EndPlay.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Bed assignment API and data structures that patient flow depends on.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Assignment logic over registered beds; hidden/locked-bed strategy must preserve these guarantees.
- `Source/LOD/Public/GAS/EMRTags.h` - Run-upgrade tags declaration area where new bed-upgrade tag would fit.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Concrete run-upgrade tag definitions.

### Existing Patterns
- Hub flow already picks NightShift first, then starts upgrade vote; upgrade filtering can use selected NightShift.
- Upgrade availability already supports max-purchase gating (`MaxPurchaseCount`) and stack tracking.
- World actors can be toggled by required upgrade stack count (coffee-machine pattern), matching the requested number-based unlock system.
- NightShift startup already validates upgrade-related map-content mismatches via logs.

### Terminology
- `Hub phase`: map selection and upgrade vote stage before travel.
- `Run upgrade stack`: number of times an upgrade is selected in the current run.
- `Selected NightShift`: the map choice that should drive bed-upgrade eligibility.
- `Locked bed`: an extra treatment bed placement hidden until unlocked.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - Add per-map treatment-bed upgrade capacity used by Hub vote filtering.
- `Source/LOD/Public/GAS/EMRTags.h` - Declare `EMRTags::RunUpgrade::TreatmentBed`.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Define `EMR.RunUpgrade.TreatmentBed` tag.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Add selected-map-aware filtering so treatment-bed upgrade is only offered when the selected map still has locked beds.
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - Add upgrade-gating properties/getters and authoritative enable/disable API.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Gate registration/visibility/collision based on upgrade-enabled state.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Add validation method declaration for treatment-bed upgrade placement.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Apply treatment-bed unlock state from run-upgrade stacks and validate map content counts.

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRNightShiftDefinition.h
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Upgrades", meta = (ClampMin = "0"))
int32 MaxTreatmentBedUpgradeCount = 0;
```

```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace RunUpgrade
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(TreatmentBed);
}
```

```cpp
// Source/LOD/Private/GAS/EMRTags.cpp
namespace RunUpgrade
{
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(TreatmentBed, "EMR.RunUpgrade.TreatmentBed", "Additional treatment beds unlocked for current run");
}
```

```cpp
// Source/LOD/Public/Interaction/EMRTreatmentBed.h
UPROPERTY(EditAnywhere, Category = "EMR|Treatment|Upgrade", meta = (Categories = "EMR.RunUpgrade"))
FGameplayTag RequiredUpgradeTag;

UPROPERTY(EditAnywhere, Category = "EMR|Treatment|Upgrade", meta = (ClampMin = "1"))
int32 RequiredUpgradeStackCount = 1;

UFUNCTION(BlueprintCallable, Category = "EMR|Treatment|Upgrade")
void SetTreatmentBedEnabledByUpgrade(bool bEnabled);

UFUNCTION(BlueprintPure, Category = "EMR|Treatment|Upgrade")
int32 GetRequiredUpgradeStackCount() const;

UFUNCTION(BlueprintPure, Category = "EMR|Treatment|Upgrade")
FGameplayTag GetRequiredUpgradeTag() const;

UPROPERTY(ReplicatedUsing = OnRep_TreatmentBedEnabledByUpgrade)
bool bTreatmentBedEnabledByUpgrade = true;
```

```cpp
// Source/LOD/Private/Framework/EMRHubGameMode.cpp
if (UpgradeDefinition->UpgradeTag == EMRTags::RunUpgrade::TreatmentBed)
{
    const int32 SelectedMapCapacity = SelectedNightShift ? FMath::Max(SelectedNightShift->MaxTreatmentBedUpgradeCount, 0) : 0;
    const int32 EffectiveMaxPurchase = UpgradeDefinition->MaxPurchaseCount > 0
        ? FMath::Min(UpgradeDefinition->MaxPurchaseCount, SelectedMapCapacity)
        : SelectedMapCapacity;
    if (CurrentPurchaseCount >= EffectiveMaxPurchase)
    {
        continue;
    }
}
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp
const int32 TreatmentBedUpgradeStackCount = RunGS->GetActiveRunUpgradeStackCount(EMRTags::RunUpgrade::TreatmentBed);
for (TActorIterator<AEMRTreatmentBed> It(GetWorld()); It; ++It)
{
    AEMRTreatmentBed* Bed = *It;
    const FGameplayTag RequiredTag = Bed->GetRequiredUpgradeTag();
    const bool bShouldEnable = !RequiredTag.IsValid()
        || (RequiredTag == EMRTags::RunUpgrade::TreatmentBed
            && TreatmentBedUpgradeStackCount >= Bed->GetRequiredUpgradeStackCount());
    Bed->SetTreatmentBedEnabledByUpgrade(bShouldEnable);
}
```

### Implementation Steps
1. Add the new run-upgrade tag (`EMR.RunUpgrade.TreatmentBed`) and compile.
2. Extend `UEMRNightShiftDefinition` with `MaxTreatmentBedUpgradeCount` so each map advertises how many upgradeable beds remain possible.
3. Update `AEMRHubGameMode::StartHubUpgradeVote(...)` candidate filtering:
- Keep existing global max-purchase checks.
- Add selected-map check for treatment-bed upgrade using `SelectedNightShift->MaxTreatmentBedUpgradeCount`.
- Compute `EffectiveMaxPurchase = min(MaxPurchaseCount, SelectedMapCapacity)` when `MaxPurchaseCount > 0`; otherwise use `SelectedMapCapacity`.
- Filter out treatment-bed upgrade when current stack is already at `EffectiveMaxPurchase`.
4. Extend `AEMRTreatmentBed` with upgrade-gating configuration and runtime state:
- Add required tag + required stack fields.
- Add replicated enabled state and OnRep.
- Add authoritative methods that register/unregister with `UEMRTreatmentSubsystem` when state changes.
- When disabled: fully hide bed (actor/components/folder visuals), disable collision/interaction surfaces, and ensure it is not registered for patient assignment.
5. Extend `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`:
- Compute treatment-bed upgrade stack count from GameState.
- Iterate `AEMRTreatmentBed` actors and call `SetTreatmentBedEnabledByUpgrade(...)` based on required tag/stack.
6. Add `ValidateTreatmentBedPlacementForActiveUpgrade()` in NightShift game mode:
- If treatment-bed stack > available upgrade-controlled bed placements, log explicit content-bug error.
7. Ensure all editor-exposed properties added by this feature use parent category `EMR`.
8. Verify end-to-end by selecting maps with `MaxTreatmentBedUpgradeCount = 0` vs `>0` and confirming Hub offer filtering behavior.

### WorldEvents
- `AEMRHubGameMode::StartHubUpgradeVote(...)` remains the authoritative event where available upgrade offers are computed; treatment-bed upgrade is now map-aware.
- `AEMRNightShiftGameState::AddActiveRunUpgradeStack(...)` remains the authoritative mutation for upgrade stack increases.
- `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()` publishes the authoritative per-map actor enablement pass at NightShift start.
- `AEMRTreatmentBed::SetTreatmentBedEnabledByUpgrade(...)` becomes the authoritative per-bed state mutation boundary (visible/hidden + registered/unregistered).
- `UEMRTreatmentSubsystem::RegisterTreatmentBed(...)` / `UnregisterTreatmentBed(...)` remain the assignment boundary for patient flow.

### Critical Constraints
- All offer filtering and stack mutation remain server authoritative.
- Locked beds must be completely hidden and excluded from treatment assignment (not only non-interactable).
- Bed unlock logic is stack-threshold based; no per-bed persistence IDs.
- Map-aware offer filtering must use the selected NightShift definition that was just chosen in Hub.
- Treatment-bed offer cap must respect both map capacity and asset max-purchase constraints (no bypass via either path).
- No client-side logic may mutate bed assignment availability.

### Edge Cases
- Selected NightShift has `MaxTreatmentBedUpgradeCount = 0`: treatment-bed upgrade is always filtered out for that vote.
- Current treatment-bed stack already equals selected-map capacity: upgrade is filtered out.
- Selected map has upgrade stacks > upgradeable bed placements (content mismatch): log explicit error and continue.
- Bed toggled disabled while occupied (defensive): release patient safely before unregistering.
- Beds without `RequiredUpgradeTag` remain always enabled and behave as baseline beds.

### Acceptance Criteria
- Treatment-bed upgrade appears only when selected map still has lockable beds available according to selected map capacity and current stack.
- Buying one stack unlocks one additional thresholded bed (stack-based, same pattern class as coffee).
- Locked beds are fully hidden and never used by patient assignment.
- Unlocked beds register to treatment subsystem and behave identically to existing beds.
- If map content is inconsistent with active stacks, errors are logged without breaking run flow.

## Assumptions
- [x] Selected NightShift context is available at Hub upgrade-offer generation time (`StartHubUpgradeVote(SelectedNightShift)`).
- [x] Treatment bed registration lifecycle can be safely controlled by authoritative register/unregister calls to `UEMRTreatmentSubsystem`.
- [x] Combining map capacity with `MaxPurchaseCount` via an explicit effective-cap calculation is compile-safe in current Hub offer loop.
- [ ] Content will configure `MaxTreatmentBedUpgradeCount` for every selectable NightShift definition.
- [ ] Content will configure treatment-bed upgrade asset/tag and per-bed required stack thresholds consistently.

## Rejected Approaches

### Approach: Load candidate NightShift map in Hub to count treatment beds dynamically
**Tried**: Considered resolving and loading map content during offer generation.
**Failed because**: Adds heavy content-loading cost and complexity during Hub vote start, and is brittle in multiplayer timing.
**Lesson**: Use data-driven per-map capacity (`UEMRNightShiftDefinition`) plus runtime validation in NightShift.

### Approach: Persist exact unlocked bed IDs per map
**Tried**: Considered map+bed identity persistence to remember exactly which bed unlocked first.
**Failed because**: Requirement explicitly prefers count/stack logic and does not need per-bed history.
**Lesson**: Keep unlock model as stack thresholds (`RequiredUpgradeStackCount`) with deterministic enablement.

### Approach: Spawn/despawn treatment-bed actors when upgrade changes
**Tried**: Considered dynamic spawn for each stack purchase.
**Failed because**: Existing system already depends on placed bed actors/folders and subsystem registration; spawn/despawn increases coupling and content risk.
**Lesson**: Reuse existing placed `AEMRTreatmentBed` actors and toggle enabled/hidden state by upgrade stack.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-backed prototype across `EMRNightShiftDefinition`, `EMRTags`, `EMRHubGameMode`, `EMRTreatmentBed`, and `EMRNightShiftGameMode` for map-aware filtering + stack-gated bed enable/disable.
**Worked**: Build succeeded; selected-map capacity filtering and bed registration/visibility control compile cleanly with current authority patterns.
**Failed**: Runtime content checks (actual map assets/bed thresholds) were not validated in this prototype.
**Wrong Assumptions**: None invalidated in this round.
**Spec Changes**: Locked technical direction to use per-map capacity on `UEMRNightShiftDefinition` and per-bed required stack thresholds on `AEMRTreatmentBed`.

### Round 2
**Tested**: Second compile-backed prototype focused on integration seams: effective-cap calculation (`min(map capacity, MaxPurchaseCount)`) in `StartHubUpgradeVote(...)`, plus treatment-bed API wiring from NightShift upgrade application loop.
**Worked**: Build succeeded; effective-cap branch and cross-file API calls compile with existing tag/upgrade flow.
**Failed**: No runtime multiplayer soak was performed in this round.
**Wrong Assumptions**: None invalidated in this round.
**Spec Changes**: Refined Hub filtering spec to explicitly use `EffectiveMaxPurchase` so content max-purchase and map capacity cannot diverge behavior.

## Changelog

### v0.2 - Architect Pass 1 (2026-02-20)
- Added full Technical Specs for treatment-bed upgrade with map-aware Hub filtering.
- Added concrete C++ data structures/signatures for tags, nightshift capacity, and bed gating API.
- Added authority/event boundaries, constraints, edge cases, assumptions, rejected approaches.
- Added Prototype Validation Round 1 from compile-backed prototype and reverted prototype code after validation.

### v0.3 - Architect Pass 2 (2026-02-20)
- Refined Hub map-aware filtering with explicit `EffectiveMaxPurchase` formula (`min(MaxPurchaseCount, SelectedMapCapacity)`).
- Added constraint/assumption coverage for the effective-cap behavior.
- Added Prototype Validation Round 2 from a second compile-backed integration prototype and reverted temporary code.
