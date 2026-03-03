# Feature: add-upgrade-2

## Status: APPROVED

## Requirements

### Problem
Players need to scale oxygen-treatment capacity during a run, while keeping the existing baseline oxygen machine always available on each map.

### What the Player Can Do
- During Hub upgrade voting, players can select a new upgrade: **Add New Oxygen Machine**.
- Every map always has one oxygen machine available, even before buying this upgrade.
- Each time players pick this upgrade, one additional oxygen machine becomes available for Night Shift.
- Additional machines can be unlocked repeatedly until the map reaches its configured **total oxygen machine count**.
- Once the map’s total oxygen-machine target is reached, this upgrade stops appearing in offers.

### Acceptance Criteria
- A new oxygen upgrade is present in the Hub upgrade pool.
- At run start with zero stacks of this upgrade, the map still has one active oxygen machine.
- Each purchased stack activates exactly one more oxygen machine.
- The maximum active oxygen machines on a map respects that map’s configured **total machine count**.
- The upgrade is no longer offered when that total is reached.
- Existing oxygen-machine interactions, movement, and treatment behavior remain unchanged.

### Out of Scope
- Any redesign of oxygen treatment mechanics, timing, or rewards.
- Any special stacking rules beyond normal repeatable upgrade behavior.
- Changes to unrelated upgrades or Hub UI redesign.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub offer filtering and per-map capacity checks for repeatable upgrades.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Runtime upgrade application to map actors and placement validation.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Per-map upgrade capacity data structures and getters.
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp` - Selected-map capacity lookup implementation.
- `Source/LOD/Public/GAS/EMRTags.h` - Run-upgrade tag declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Run-upgrade tag definitions.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Authoritative run-upgrade stack storage/update logic.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - Oxygen machine actor contract that will be upgrade-gated.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Oxygen machine runtime behavior and interactable state updates.
- `Content/EmergencyRoom/Gameplay/Upgrades/DA_HubUpgrade_*.uasset` - Existing run-upgrade content pattern.

### Existing Patterns
- Repeatable upgrades are gated by active stack count and selected-map capacity during Hub vote generation.
- Map actors are pre-placed and enabled/disabled based on required upgrade stack thresholds.
- Per-map capacities are centralized in `EMRDifficultyTuningData` and keyed by hospital level.
- Night Shift startup validates that content placements can satisfy active stacks.

### Terminology
- `Run upgrade stack`: how many times an upgrade has been selected in the current run.
- `Total oxygen machine count per map`: final max active oxygen machines for that map, including the always-available base machine.
- `Selected Night Shift map`: map chosen before Hub upgrade voting.

## User Feedback
- "right now if player don't take the upgrade there is no oxygen machine in the map, I can't put 0 on the Unlock at oxygen upgrade count variable"

## Blocker
- Resolved in spec `v0.3`: oxygen machines now support `Unlock At Oxygen Upgrade Count = 0`, and validation treats stack-0 machines as baseline-enabled.

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h`
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Content/EmergencyRoom/Gameplay/Upgrades/OxygenMachine/DA_HubUpgrade_OxygenMachine.uasset` (new)
- Hub game mode Blueprint/default object containing `RunUpgradePool` entries
- NightShift maps containing oxygen machine placements
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset`

### Data Structures
```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags::RunUpgrade
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(OxygenMachine); // EMR.RunUpgrade.OxygenMachine
}
```

```cpp
// Source/LOD/Public/Data/EMRDifficultyTuningData.h
USTRUCT(BlueprintType)
struct FEMROxygenMachineUpgradeMapCapacity
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|OxygenMachine")
    TSoftObjectPtr<UWorld> HospitalLevel;

    /** Total oxygen machines for the map, including baseline machine. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|OxygenMachine", meta = (ClampMin = "1"))
    int32 MaxOxygenMachineCount = 1;
};

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades|OxygenMachine")
int32 GetMaxOxygenMachineCountForNightShift(const UEMRNightShiftDefinition* NightShiftDefinition) const;
```

```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
UFUNCTION(BlueprintCallable, Category = "EMR|Oxygen|Upgrade")
void SetOxygenMachineEnabledByUpgrade(bool bEnabled);

UFUNCTION(BlueprintPure, Category = "EMR|Oxygen|Upgrade")
int32 GetRequiredUpgradeStackCount() const;

UFUNCTION(BlueprintPure, Category = "EMR|Oxygen|Upgrade")
FGameplayTag GetRequiredUpgradeTag() const;

UFUNCTION(BlueprintPure, Category = "EMR|Oxygen|Upgrade")
bool IsEnabledByUpgrade() const;

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Upgrade", meta = (Categories = "EMR.RunUpgrade"))
FGameplayTag RequiredUpgradeTag;

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Upgrade", meta = (ClampMin = "0", DisplayName = "Unlock At Oxygen Upgrade Count"))
int32 RequiredUpgradeStackCount = 1;

UPROPERTY(ReplicatedUsing = OnRep_OxygenMachineEnabledByUpgrade, VisibleAnywhere, Category = "EMR|Oxygen|Upgrade")
bool bOxygenMachineEnabledByUpgrade = true;
```

### Implementation Steps
1. Add run-upgrade tag:
   - `EMR.RunUpgrade.OxygenMachine`.
2. Extend `UEMRDifficultyTuningData`:
   - Add `FEMROxygenMachineUpgradeMapCapacity`.
   - Add `GetMaxOxygenMachineCountForNightShift(...)`.
   - Store `TArray<FEMROxygenMachineUpgradeMapCapacity> OxygenMachineUpgradeMapCapacities`.
   - Return at least `1` machine when map entry is missing/invalid (baseline guarantee).
3. Update Hub upgrade offer filtering in `AEMRHubGameMode::StartHubUpgradeVote(...)`:
   - Resolve selected-map oxygen total from tuning.
   - Compute stack capacity as `OxygenUpgradeCapacity = max(0, TotalOxygenCount - 1)`.
   - For `EMRTags::RunUpgrade::OxygenMachine`, cap offers when `CurrentPurchaseCount >= EffectiveMaxPurchase`.
   - `EffectiveMaxPurchase` remains `min(UpgradeDefinition->MaxPurchaseCount, OxygenUpgradeCapacity)` when `MaxPurchaseCount > 0`, otherwise `OxygenUpgradeCapacity`.
4. Upgrade-gate oxygen machine actors (pre-placed map actors, no runtime spawning):
   - Add required upgrade tag/stack fields to `AEMROxygenMachine`.
   - Add replicated enabled state + `SetOxygenMachineEnabledByUpgrade`.
   - Base machine behavior: actor is baseline-enabled when either `RequiredUpgradeTag` is invalid OR `RequiredUpgradeStackCount <= 0`.
   - Extra machines: `RequiredUpgradeTag == EMRTags::RunUpgrade::OxygenMachine` with required stack thresholds `1..N`.
5. In `AEMROxygenMachine` runtime logic:
   - Gate all interaction entry points by `bOxygenMachineEnabledByUpgrade`.
   - Apply runtime state on enable/disable (visibility, collision, interactable, mask visibility/collision).
   - Keep treatment/movement logic unchanged when enabled.
6. Update `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`:
   - Iterate `AEMROxygenMachine` actors.
   - Enable/disable each by required tag + required stack logic (same pattern as snack/magic/treatment bed).
7. Add `ValidateOxygenMachinePlacementForActiveUpgrade()` in NightShift game mode:
   - Always validate baseline placement: map must have at least one oxygen machine actor that is baseline-enabled (`RequiredUpgradeTag` invalid OR `RequiredUpgradeStackCount <= 0`).
   - Validate stack-controlled placements are sufficient for active oxygen upgrade stacks.
   - Log content bug errors using existing `Validate*PlacementForActiveUpgrade` style.
8. Content wiring:
   - Create new run-upgrade definition asset for oxygen machine.
   - Add it to Hub `RunUpgradePool`.
   - Configure per-map total oxygen machine counts in `DA_DifficultyTuning`.
   - Ensure each map has exactly one baseline oxygen machine (no required upgrade tag).
   - Add extra oxygen machine placements with `RequiredUpgradeTag=EMR.RunUpgrade.OxygenMachine` and ascending required stack counts.

### WorldEvents
- Publisher: `AEMRHubGameMode::StartHubUpgradeVote(...)`
  Subscriber: Hub upgrade vote UI/replication consumers.
  Event: server-authoritative offer list excludes oxygen upgrade when selected map reached oxygen total cap.
- Publisher: `AEMRNightShiftGameState::AddActiveRunUpgradeStack(...)`
  Subscriber: `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`.
  Event: oxygen upgrade stack mutation drives available oxygen machine count.
- Publisher: `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`
  Subscriber: placed `AEMROxygenMachine` actors.
  Event: server applies enabled/disabled state on each oxygen machine by stack threshold.
- Publisher: `AEMROxygenMachine` (`bOxygenMachineEnabledByUpgrade` replication)
  Subscriber: all clients.
  Event: replicated runtime visibility/collision/interactable state for oxygen machine + mask.

### Critical Constraints
- Server authority remains the only source of run-upgrade stacks and oxygen machine enabled state.
- Map baseline guarantee must hold: every NightShift map has at least one oxygen machine enabled at zero stacks.
- Map tuning value is interpreted as **total oxygen machine count**, not stack count.
- Upgrade stacks only unlock additional machines; they never remove the baseline machine.
- No dynamic spawning for this feature; use pre-placed map actors with stack thresholds.
- Existing oxygen treatment flow (move machine, mask handling, treatment timer, completion) must remain behaviorally unchanged when machine is enabled.

### Edge Cases
- Difficulty tuning missing/invalid for selected map: treat total oxygen count as `1` (baseline only), so upgrade is not offered.
- Active oxygen upgrade stacks > stack-gated placements: emit content-bug log and continue run with available placements.
- Map has no oxygen machine placements: emit content-bug log (hard content issue).
- Map has oxygen machines but all require stack >= 1: emit content-bug log because baseline guarantee is broken.
- Extra oxygen machine starts disabled and should not expose interactable or mask collisions before replication settles.
- If machine is disabled while moving/treating (unexpected runtime state change), disable path must safely end move/treatment and prevent stuck state.

### Acceptance Criteria
- Oxygen upgrade can be offered and selected in Hub vote flow.
- Oxygen upgrade offer is suppressed when selected map has already reached `TotalOxygenMachineCount - 1` purchased stacks.
- With zero oxygen upgrade stacks, baseline machine placement(s) configured as non-gated or stack-0 stay available.
- Each oxygen upgrade stack enables one additional stack-gated oxygen machine placement.
- NightShift placement validation logs errors for missing baseline oxygen machine or insufficient stack-gated oxygen placements.
- Existing oxygen treatment interactions continue to function on enabled machines.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Adding oxygen upgrade tag + difficulty-tuning getter + Hub offer filter + NightShift apply/validate hooks compiles without module dependency changes.
- [x] Extending `AEMROxygenMachine` with replicated upgrade-enabled state and required stack/tag fields compiles with existing oxygen move/treatment flow methods.
- [x] NightShift validation can distinguish baseline oxygen placements (invalid required tag) from stack-gated oxygen placements.
- [x] Allowing `RequiredUpgradeStackCount = 0` on oxygen machines compiles and can represent a baseline machine even when `RequiredUpgradeTag` is set.
- [ ] NightShift content can be configured so each map has at least one baseline-enabled oxygen machine at zero stacks (non-gated or stack-0).
- [ ] New oxygen run-upgrade asset can be added to Hub game mode run-upgrade pool without additional code paths.
- [ ] Existing oxygen mask asset setup tolerates machine hidden/collision toggling for disabled extra machines.
- [ ] Current maps have enough physical space/navmesh for extra oxygen machine placements.

## Rejected Approaches

### Approach: Interpret tuning value as max upgrade stacks directly
**Tried**: Considered using tuning value as stack cap without baseline offset.  
**Failed because**: Conflicts with requirement that one oxygen machine is always available before any upgrade purchase.  
**Lesson**: Total-map count must be translated into stack capacity with `total - 1`.

### Approach: Spawn extra oxygen machines dynamically at runtime
**Tried**: Considered spawning oxygen machine actors per stack instead of pre-placed gated actors.  
**Failed because**: Existing upgrade architecture is placement-gated by required stack thresholds and validates content explicitly. Dynamic spawn adds unnecessary coupling and placement uncertainty.  
**Lesson**: Follow existing pre-placed actor gating pattern for upgrade-controlled capacity.

### Approach: Validate oxygen placements by total actor count only
**Tried**: Considered validating only `total oxygen actors >= 1` plus `stack-gated placements >= active stacks`.  
**Failed because**: A map could pass this check while all oxygen machines are upgrade-gated, breaking the baseline one-machine guarantee at zero stacks.  
**Lesson**: Validation must explicitly require at least one non-upgrade-gated baseline oxygen machine placement.

### Approach: Baseline oxygen machine must always be represented by empty `RequiredUpgradeTag`
**Tried**: Kept minimum stack threshold at `1` and required baseline machines to use only an invalid/empty tag.  
**Failed because**: Existing content workflow expects the same upgrade tag family to be used on all oxygen placements, and designers needed a direct stack-0 baseline option.  
**Lesson**: Oxygen machine stack threshold must allow `0`, and runtime validation must treat stack-0 as baseline-enabled.

## Prototype Validation

### Round 1
**Tested**: Temporary code prototype in `EMRTags`, `EMRDifficultyTuningData`, `EMRHubGameMode`, `EMRNightShiftGameMode`, and `EMROxygenMachine` implementing oxygen run-upgrade stack gating with total-count-to-stack-cap conversion (`total - 1`) and replicated machine enabled state.  
**Worked**: Rider MCP targeted build succeeded for all touched files. The architecture compiles with no extra module additions.  
**Failed**: Runtime behavior with real map/content assets was not validated in architect phase (baseline placement conventions and disabled-mask visuals remain content-dependent).  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked two implementation details after prototype: (1) missing/invalid oxygen map tuning falls back to total `1` machine (baseline only), and (2) non-authority begin play must default-enable machines with invalid required tag to avoid baseline visibility flicker pre-replication.

### Round 2
**Tested**: Fresh prototype pass revalidating all touched seams and adding stricter NightShift placement validation that separates baseline oxygen placements (no required upgrade tag) from stack-gated placements.  
**Worked**: Rider MCP targeted build succeeded again for all touched files. The stricter baseline validation compiles cleanly with the existing upgrade validation flow.  
**Failed**: Runtime map content still unvalidated in architect phase (cannot confirm that every map currently has one baseline oxygen placement and enough stack-gated placements).  
**Wrong Assumptions**: Assuming total actor-count validation alone would guarantee baseline behavior was wrong; a baseline-specific check is required.  
**Spec Changes**: Updated validation spec to require at least one non-upgrade-gated baseline oxygen machine per map and documented this as a rejected weaker approach.

### Round 3
**Tested**: Focused blocker prototype allowing oxygen `RequiredUpgradeStackCount = 0` and updating NightShift oxygen placement validation so stack-0 machines are counted as baseline-enabled.  
**Worked**: Rider MCP targeted build succeeded for modified oxygen machine header and NightShift game mode source.  
**Failed**: Runtime content migration (changing existing map instances from stack-1 to stack-0 baseline where needed) remains editor-side work.  
**Wrong Assumptions**: Assuming baseline could be enforced only through empty upgrade tags was wrong for current content workflow.  
**Spec Changes**: Baseline representation now supports both non-gated tag and stack-0 tagged oxygen machines.

### Round 4
**Tested**: Full project Rider MCP build after Round 3 prototype adjustments.  
**Worked**: Full build succeeded; no additional compile blockers introduced by stack-0 baseline support.  
**Failed**: Architect phase still cannot validate `.uasset` map/upgrade content correctness.  
**Wrong Assumptions**: None new in this round.  
**Spec Changes**: No additional spec changes beyond Round 3 refinements.

## Changelog
- `v0.1` - Architect Pass 1 added full Technical Specs and validated compile feasibility through Prototype Validation Round 1.
- `v0.2` - Architect Pass 2 revalidated compile feasibility and tightened map-content validation rules to enforce baseline oxygen placement.
- `v0.3` - Architect pass for blocker feedback added stack-0 baseline support for oxygen machine upgrade gating.
- `v0.4` - Architect verification pass validated stack-0 baseline changes with full Rider project build.
- `v0.1-note` - `specs/README.md` is missing in this repository; spec format follows existing files in `specs/`.
