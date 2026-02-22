# Feature: add-upgrade

## Status: APPROVED

## Requirements

### Problem
Players need an automated treatment-capacity upgrade that can fully treat eligible patients without player intervention, while fitting the existing upgrade behavior pattern already used for coffee and snack machines.

### What the Player Can Do
- During Hub upgrade voting, players can select a new run upgrade: **Magic Box**.
- The upgrade follows the same overall logic style as coffee machine and snack machine upgrades (upgrade-gated map actor behavior and availability flow).
- When Magic Box is active and free, eligible patients are routed to it instead of being routed to a treatment bed.
- Eligible patients are:
  - Patients who just completed exams and are about to be assigned to treatment.
  - Patients waiting for treatment-bed assignment in treatment waiting flow.
- A patient already assigned to a treatment bed is never rerouted to Magic Box.
- Magic Box treatment sequence:
  - Patient moves to Magic Box.
  - Door opens.
  - Patient enters.
  - Door closes.
  - Looping treatment sound plays for the treatment duration.
  - At treatment end, patient is fully treated.
  - Door opens and patient continues normal post-full-treatment flow.
- Magic Box then becomes free for another eligible patient.

### Acceptance Criteria
- Magic Box is upgrade-gated and appears/activates using the same upgrade logic style as coffee/snack machines.
- If Magic Box is active and not occupied, treatment-eligible patients are assigned to it before treatment-bed assignment.
- If Magic Box is unavailable or occupied, normal treatment-bed/waiting flow continues unchanged.
- Patients already assigned to treatment beds are excluded from Magic Box assignment.
- Door and patient sequence occurs in order (open -> enter -> close -> treat -> open).
- Looping sound plays during treatment and stops when treatment ends.
- Treatment duration defaults to 60 seconds and is editable.
- Completion counts as fully treated and uses the same continuation behavior as full player treatment.
- Magic Box supports repeated use across multiple patients over time.
- Patient selection when multiple are eligible follows the existing queue logic (FIFO behavior where applicable).

### Out of Scope
- Hub voting UI redesign.
- Changes to manual treatment-bed gameplay.
- Changes to unrelated upgrades.
- New patient/pathology systems outside Magic Box routing/treatment behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub offer filtering and map-cap upgrade logic.
- `Source/LOD/Public/Data/EMRRunUpgradeDefinition.h` - Upgrade data asset contract.
- `Source/LOD/Public/GAS/EMRTags.h` - Upgrade/machine/navigation tag declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Tag definitions.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Runtime application of upgrade-gated actors.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Treatment routing interfaces.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Bed assignment, waiting queue, full-treatment completion flow.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Exam-to-treatment transition point.
- `Source/LOD/Public/Environment/EMRSnackMachineActor.h` - Upgrade-gated machine actor pattern.
- `Source/LOD/Private/Environment/EMRSnackMachineActor.cpp` - Availability/occupancy/arrival handling pattern.
- `Source/LOD/Public/Subsystems/EMRSnackMachineSubsystem.h` - Timed patient trip subsystem pattern.
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp` - Full lifecycle for machine assignment and timed completion.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Editable tuning and map-capacity upgrade data patterns.

### Existing Patterns
- Hub upgrades are selected server-authoritatively and filtered by map-capacity + current stacks.
- NightShift applies upgrade stacks to placed actors by required tag/stack count.
- Snack/toilet subsystems already implement timed single-patient occupancy flows with navigation and completion callbacks.
- Exam completion transitions to treatment through a single subsystem seam.
- Full-cure continuation is already centralized in treatment flow logic.

### Terminology
- `Run upgrade stack`: number of times an upgrade is selected in a run.
- `Treatment waiting flow`: patients waiting for treatment capacity.
- `TransitionPatientToTreatment`: exam-complete handoff into treatment routing.
- `Fully treated`: patient has no remaining treatment/pathology and continues normal completion flow.

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h`
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp`
- `Source/LOD/Public/Environment/EMRMagicBoxActor.h` (new)
- `Source/LOD/Private/Environment/EMRMagicBoxActor.cpp` (new)
- `Source/LOD/Public/Subsystems/EMRMagicBoxSubsystem.h` (new)
- `Source/LOD/Private/Subsystems/EMRMagicBoxSubsystem.cpp` (new)
- `Content/EmergencyRoom/Gameplay/Upgrades/` (new run-upgrade data asset for Magic Box)
- NightShift map assets containing magic-box placements configured by required upgrade stack count
- Difficulty tuning asset instance used by active subsystem config

### Data Structures
```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags::RunUpgrade
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(MagicBox); // EMR.RunUpgrade.MagicBox
}

namespace EMRTags::Machine
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(MagicBox); // EMR.Machine.MagicBox
}

namespace EMRTags::GMS::AI::Navigation
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(MoveToMagicBox); // EMR.GMS.AI.Navigation.MoveToMagicBox
}
```

```cpp
// Source/LOD/Public/Data/EMRDifficultyTuningData.h
USTRUCT(BlueprintType)
struct FEMRMagicBoxUpgradeTuning
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|MagicBox", meta = (ClampMin = "0.1"))
    float TreatmentDurationSeconds = 60.0f;
};

USTRUCT(BlueprintType)
struct FEMRMagicBoxUpgradeMapCapacity
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|MagicBox")
    TSoftObjectPtr<UWorld> HospitalLevel;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|MagicBox", meta = (ClampMin = "0"))
    int32 MaxMagicBoxUpgradeCount = 0;
};

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades|MagicBox")
const FEMRMagicBoxUpgradeTuning& GetMagicBoxUpgradeTuning() const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades|MagicBox")
int32 GetMaxMagicBoxUpgradeCountForNightShift(const UEMRNightShiftDefinition* NightShiftDefinition) const;
```

```cpp
// Source/LOD/Public/Environment/EMRMagicBoxActor.h
UCLASS()
class LOD_API AEMRMagicBoxActor : public AActor
{
    GENERATED_BODY()

public:
    bool IsAvailable() const;
    void AssignToPatient(AEMRPatient* Patient);
    void ClearAssignment();
    void SetOccupied(bool bNewOccupied);
    void SetMagicBoxEnabledByUpgrade(bool bEnabled);
    FTransform GetApproachTransform() const;
    FTransform GetInsideTransform() const;
    FTransform GetExitTransform() const;
    int32 GetRequiredUpgradeStackCount() const;
    FGameplayTag GetRequiredUpgradeTag() const;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRMagicBoxSubsystem.h
UCLASS()
class LOD_API UEMRMagicBoxSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    void RegisterMagicBox(AEMRMagicBoxActor* MagicBox);
    void UnregisterMagicBox(AEMRMagicBoxActor* MagicBox);
    bool TryAssignPatient(AEMRPatient* Patient);
    void NotifyMagicBoxArrival(AEMRMagicBoxActor* MagicBox, AEMRPatient* Patient);
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h
bool ResolvePatientAsFullyTreated(AEMRPatient* Patient);
void HandleMagicBoxFreed();
```

### Implementation Steps
1. Add gameplay tags:
   - `EMR.RunUpgrade.MagicBox`
   - `EMR.Machine.MagicBox`
   - `EMR.GMS.AI.Navigation.MoveToMagicBox`
2. Extend difficulty tuning with Magic Box entries:
   - `FEMRMagicBoxUpgradeTuning` (`TreatmentDurationSeconds`, default 60)
   - `FEMRMagicBoxUpgradeMapCapacity` (per-Hospital map cap)
   - getters for tuning and selected-map capacity.
3. Update Hub offer filtering (`AEMRHubGameMode::StartHubUpgradeVote`) with selected-map-aware cap for `RunUpgrade::MagicBox`:
   - `EffectiveMaxPurchase = min(UpgradeDefinition->MaxPurchaseCount, SelectedMapMagicBoxCapacity)` when max purchase is > 0.
   - Exclude offer when `CurrentPurchaseCount >= EffectiveMaxPurchase`.
4. Add `AEMRMagicBoxActor` (upgrade-gated placement actor), mirroring snack-machine gating style:
   - required upgrade tag + stack threshold
   - replicated enabled/occupied state
   - approach/inside/exit transforms
   - overlap trigger for arrival detection.
5. Add `UEMRMagicBoxSubsystem` (server-only world subsystem) to orchestrate the timed flow:
   - register/unregister available boxes
   - assign eligible patient to free box
   - broadcast navigation intent to box approach
   - on arrival: start treatment duration timer
   - on completion: resolve as fully treated via treatment subsystem, free box, trigger next assignment attempt.
6. Add treatment-subsystem integration points:
   - Before assigning any patient to a treatment bed (both regular queue path and exam direct-bed path), attempt Magic Box assignment first.
   - Ensure waiting-seat/reception-seat reservations are released when patient is diverted to Magic Box.
   - Add `ResolvePatientAsFullyTreated(AEMRPatient*)` helper that completes all required treatment tags through existing `CompleteTreatmentForPatient(...)` flow so payout/leave behavior stays authoritative and consistent.
7. Update NightShift upgrade application and validation:
   - `ApplyRunUpgradesToNightShiftActors()` enables/disables `AEMRMagicBoxActor` placements using required tag/stack count logic.
   - Add `ValidateMagicBoxPlacementForActiveUpgrade()` following existing coffee/snack/treatment-bed content-bug logging pattern.
8. Content setup:
   - create Magic Box run-upgrade data asset and add to Hub run-upgrade pool.
   - place one or more Magic Box actors in NightShift maps (stack-gated where needed).
   - configure difficulty tuning: per-map caps + treatment duration.
   - assign door/audio presentation data on actor instances/Blueprint.

### WorldEvents
- Publisher: `AEMRHubGameMode::StartHubUpgradeVote(...)`
  Subscriber: Hub vote UI/gameplay state replication consumers.
  Event: server-authoritative candidate-offer filtering now includes Magic Box map-cap gating.
- Publisher: `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`
  Subscriber: placed `AEMRMagicBoxActor` instances.
  Event: authoritative runtime enable/disable of Magic Box actors by run-upgrade stacks.
- Publisher: `UEMRMagicBoxSubsystem`
  Subscriber: `AEMRAIController` via `UGameplayMessageSubsystem`.
  Event: `EMR.GMS.AI.Navigation.MoveToMagicBox` navigation intent to route patient to assigned box.
- Publisher: `UEMRMagicBoxSubsystem`
  Subscriber: `UEMRTreatmentSubsystem`.
  Event: treatment completion callback (`ResolvePatientAsFullyTreated`) and queue-resume trigger (`HandleMagicBoxFreed`).
- Publisher: `UEMRTreatmentSubsystem::CompleteTreatmentForPatient(...)`
  Subscriber: existing reward/reputation/telemetry flows through GameState and delegates.
  Event: unchanged authoritative state mutation path for “fully treated” resolution.

### Critical Constraints
- All treatment completion authority remains on the server.
- Magic Box must never take patients already assigned to a treatment bed.
- Bed assignment precedence changes only for eligible patients at assignment time: Magic Box first when available, otherwise unchanged bed/waiting behavior.
- Magic Box completion must reuse existing treatment-subsystem completion logic (no parallel reward/leave implementation).
- Upgrade actor visibility/enabling must follow existing run-upgrade stack gate conventions.
- Any new editor-exposed UPROPERTY for runtime tuning/config uses `EMR` parent category naming.

### Edge Cases
- No Magic Box actor placed while upgrade stack is active: explicit content-bug log; gameplay continues with normal treatment-bed flow.
- Multiple eligible patients with one free box: FIFO by existing treatment waiting queue order.
- Patient destroyed/despawned while assigned/in treatment: clear trip state and free box safely.
- Magic Box busy when patient becomes eligible: patient remains on normal treatment queue and can be assigned later when box frees.
- `ResolvePatientAsFullyTreated(...)` cannot clear pathology (unexpected data mismatch): patient is returned to normal treatment flow rather than dropped.
- Difficulty tuning missing: fallback to safe default duration (60s) and zero map-cap behavior in Hub filtering.

### Acceptance Criteria
- Magic Box upgrade appears only when selected map still has Magic Box upgrade capacity remaining.
- Selecting Magic Box upgrade enables corresponding stack-gated Magic Box placements in NightShift.
- Eligible patients are diverted to free Magic Box before any treatment-bed assignment.
- Magic Box executes door/sound/timer flow and then resolves patient as fully treated using existing authoritative logic.
- Patients already assigned to beds are never diverted.
- When Magic Box is occupied/unavailable, existing treatment-bed behavior is unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRTreatmentSubsystem` can call a `UWorldSubsystem` (`UEMRMagicBoxSubsystem`) through `GetWorld()->GetSubsystem<...>()` in active NightShift worlds.
- [x] New tags (`RunUpgrade`, `Machine`, `Navigation`) compile cleanly with existing tag architecture.
- [x] A new environment actor + world subsystem pattern compiles cleanly in current module layout.
- [x] Difficulty-tuning extension (`FEMRMagicBoxUpgradeTuning` + per-map capacity getter) compiles with existing asset pattern and can be consumed by gameplay systems.
- [x] Hub selected-map offer filtering and NightShift upgrade-application/placement-validation extensions for Magic Box compile in existing flow methods.
- [ ] Existing treatment mappings guarantee at least one treatment tag per patient entering treatment flow; otherwise fallback behavior must be applied.
- [ ] Map content/Blueprint setup will provide the visual door animation hooks and loop sound assignment expected by sequence requirements.
- [ ] Current NightShift maps have valid navmesh paths to Magic Box approach points.

## Rejected Approaches

### Approach: Reuse treatment beds as “magic mode” instead of adding a dedicated Magic Box actor
**Tried**: Evaluated extending `AEMRTreatmentBed` with automated full-cure behavior.  
**Failed because**: Conflicts with requirement that patients already assigned to beds must not be assigned to Magic Box, and does not provide separate machine presentation semantics.  
**Lesson**: Magic Box needs its own upgrade-gated actor and occupancy lifecycle.

### Approach: Let Magic Box directly mutate pathology/reward state outside `UEMRTreatmentSubsystem`
**Tried**: Considered direct pathology tag removal + payout from Magic Box subsystem.  
**Failed because**: Duplicates authoritative treatment-completion logic and risks reward/telemetry divergence.  
**Lesson**: Route full completion through existing treatment subsystem completion APIs.

## Prototype Validation

### Round 1
**Tested**: Compile-backed prototype of new `AEMRMagicBoxActor` + `UEMRMagicBoxSubsystem`, tag additions (`RunUpgrade/Machine/Navigation`), and `UEMRTreatmentSubsystem` interception hooks (`TryAssignPatientToMagicBox`, `ResolvePatientAsFullyTreated`, `HandleMagicBoxFreed`).  
**Worked**: Targeted build succeeded for touched files; cross-system API seams compile (Environment actor ↔ WorldSubsystem ↔ TreatmentSubsystem).  
**Failed**: Prototype intentionally did not yet validate Hub selected-map offer filtering or NightShift upgrade-application loop for Magic Box.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Confirmed subsystem-oriented architecture is compile-feasible; kept treatment completion routed through treatment subsystem.

### Round 2
**Tested**: Compile-backed prototype extension for `UEMRDifficultyTuningData` Magic Box tuning/capacity, `AEMRHubGameMode::StartHubUpgradeVote(...)` selected-map filtering branch for `RunUpgrade::MagicBox`, and `AEMRNightShiftGameMode` Magic Box apply/placement validation pass.  
**Worked**: Targeted build succeeded for touched files; selected-map cap flow and NightShift actor-application pattern integrate with current upgrade architecture.  
**Failed**: Runtime behavior of door open/close animation hooks and loop-audio presentation remains unvalidated in architect phase (content/Blueprint dependent).  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Promoted map-cap + runtime-application approach from assumption to validated technical direction.

## Changelog
- `v0.1` - Architect Pass 1 added full Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2` - Architect Pass 2 validated DifficultyTuning + Hub map-cap filtering + NightShift apply/validation integration and added Prototype Validation Round 2.
- `v0.1-note` - `specs/README.md` is missing in this repository; spec format follows existing files in `specs/`.
