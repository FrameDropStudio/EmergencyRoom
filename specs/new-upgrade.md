# Feature: New upgrade

## Status: APPROVED

## Requirements

### Problem
Patients waiting in reception are currently passive unless called by staff, so the waiting area does not generate small ambient events that can reward the team and reduce frustration pressure.
The feature should add a light, autonomous behavior tied to a Hub upgrade: a waiting patient occasionally goes to a snack machine, gives the team extra revenue, and comes back with improved patience.

### What the Player Can Do
- When the Snack Machine upgrade is active for the run, the team can continue normal gameplay while:
- A random waiting patient is occasionally selected at a random time to leave their seat and use the snack machine.
- Each patient can perform at most one snack trip per NightShift.
- Snack trips can still happen during overtime.
- The patient returns to the waiting flow after the snack action.
- The team receives a flat `TotalRevenue` gain from each snack purchase.
- The patient gains a small patience restore after the snack purchase.
- If the patient is called while on a snack trip, the call is deferred and processed when the patient returns (same behavior class as toilet flow).
- Balance values (timing, selection behavior, flat revenue reward, patience restore, etc.) are adjustable through difficulty tuning data.

### Acceptance Criteria
- If the Snack Machine upgrade is not active, no snack-trip behavior occurs.
- If the Snack Machine upgrade is active, snack trips occur automatically for eligible waiting patients during gameplay.
- A patient can be selected for snack at most once per NightShift.
- Snack-trip selection remains active during overtime.
- Each snack trip visibly interrupts waiting behavior (patient leaves waiting seat, performs snack action, then rejoins waiting flow).
- On snack completion, team `TotalRevenue` increases by the configured flat amount.
- On snack completion, the selected patient's patience increases by the configured amount without exceeding allowed limits.
- If a patient is called during snack activity, reception call behavior is deferred and correctly resumed afterward.
- All gameplay variables for this feature are editable from difficulty tuning data (no hardcoded balance values).
- Patient selection/timing behavior follows the same gameplay pattern used by the toilet random-patient system.

### Out of Scope
- New player-driven interactions for manually operating the snack machine.
- New UI screens dedicated to snack machine management.
- Reworking unrelated waiting-room, toilet, or coffee systems beyond what is required for this upgrade behavior.
- Variable (non-flat) snack revenue rewards.

### Open Questions (if any)
- None (current design constraints are clarified).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Existing random-time/random-patient trip system from waiting room (selection, timers, one-attempt behavior, deferred call support, return flow).
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h` - Toilet trip state model (`bHasAttempted`, active trip flags, deferred call flags).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Current call deferral check when a patient is busy in toilet trip.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Waiting list and seat/call lifecycle used by autonomous trip systems.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Waiting-patient entry structure and manager API.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub upgrade vote flow and winning upgrade stack application.
- `Source/LOD/Public/Data/EMRRunUpgradeDefinition.h` - Data model for adding a new Hub upgrade definition.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Applies active run upgrade stacks to NightShift actors and validates upgrade-related map placement.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Central per-difficulty tuning asset with upgrade-specific tuning structs.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Existing pattern for granting team revenue via economy gameplay effects.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCoffeePitcher.cpp` - Existing patient patience restore pattern.
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` - Existing run-upgrade and machine/navigation tag conventions.
- `Content/EmergencyRoom/Gameplay/Upgrades/CoffeeMachine/DA_HubUpgrade_CoffeeMachine.uasset` - Upgrade asset authoring pattern reference.
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` - Main authored difficulty-tuning asset.
- `Content/EmergencyRoom/Gameplay/Toilets/DA_ToiletConfig.uasset` - Existing randomized trip tuning asset reference.

### Existing Patterns
- Hub upgrades are offered/voted in Hub, then persisted as active run upgrade stacks.
- NightShift GameMode reads upgrade stacks and enables/disables or tunes world actors.
- Toilet subsystem uses server-side random timers + waiting-room eligibility filtering for patient diversion.
- Busy patients can defer reception calls and rejoin normal flow afterward.
- Team revenue updates are applied through ASC gameplay effects with set-by-caller amounts.
- Patient patience restore already exists as an attribute mutation pattern in coffee flow.

### Terminology
- `Hub upgrade`: Run-level upgrade selected during Hub voting.
- `Run upgrade stack`: Count of times a specific upgrade has been selected this run.
- `Waiting patient`: Patient currently registered in waiting-room manager and seated/queued.
- `TotalRevenue`: Team-wide revenue attribute used for run quota and UI.
- `Toilet trip`: Existing autonomous waiting-patient diversion flow used as behavior reference.

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - Declare `RunUpgrade.SnackMachine`, `Machine.SnackMachine`, and `GMS.AI.Navigation.MoveToSnackMachine`.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Define snack-related gameplay tags.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Add `FEMRSnackMachineUpgradeTuning` and accessor.
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp` - No logic changes expected unless accessor implementation needs out-of-line code.
- `Source/LOD/Public/Environment/EMRSnackMachineActor.h` - New snack-machine world actor API (availability, assignment, overlap signal, upgrade enablement).
- `Source/LOD/Private/Environment/EMRSnackMachineActor.cpp` - Implement machine runtime behavior and subsystem registration.
- `Source/LOD/Public/Subsystems/EMRSnackMachineSubsystem.h` - New world subsystem for random patient selection, timers, trip lifecycle, deferred call support.
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp` - Implement server-authoritative snack trip flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Add snack-trip deferral check mirroring toilet behavior.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Add snack-machine placement validation declaration.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Apply snack upgrade/tuning to machine actors and validate content placement for active stacks.
- `Content/EmergencyRoom/Gameplay/Upgrades/` - Add `DA_HubUpgrade_SnackMachine` data asset with `EMR.RunUpgrade.SnackMachine`.
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` - Author snack tuning values.
- `Content/EmergencyRoom/Maps/*` - Place snack-machine actors in intended NightShift maps and configure per-instance stack requirements.

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRDifficultyTuningData.h
USTRUCT(BlueprintType)
struct FEMRSnackMachineUpgradeTuning
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.1"))
    float TripRequestMinSeconds = 40.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.1"))
    float TripRequestMaxSeconds = 90.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.1"))
    float SnackUseMinSeconds = 4.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.1"))
    float SnackUseMaxSeconds = 8.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.0"))
    float RevenuePerTrip = 20.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Upgrades|SnackMachine", meta = (ClampMin = "0.0"))
    float PatienceRestoreAmount = 10.0f;
};

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|Upgrades")
const FEMRSnackMachineUpgradeTuning& GetSnackMachineUpgradeTuning() const;
```

```cpp
// Source/LOD/Public/Environment/EMRSnackMachineActor.h
UCLASS()
class LOD_API AEMRSnackMachineActor : public AActor
{
    GENERATED_BODY()

public:
    bool IsAvailable() const;
    void AssignToPatient(AEMRPatient* Patient);
    void ClearAssignment();
    void SetOccupied(bool bNewOccupied);
    void SetSnackMachineEnabledByUpgrade(bool bEnabled);
    FTransform GetApproachTransform() const;
    int32 GetRequiredUpgradeStackCount() const;
    FGameplayTag GetRequiredUpgradeTag() const;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRSnackMachineSubsystem.h
USTRUCT()
struct FEMRSnackTripState
{
    GENERATED_BODY()

    bool bHasAttempted = false;      // Enforces max 1 trip per patient per NightShift
    bool bTripActive = false;
    bool bAtMachine = false;
    bool bPendingCall = false;

    TWeakObjectPtr<AEMRSnackMachineActor> AssignedMachine;
    FTimerHandle TripFinishTimer;
    FTimerHandle DeferredCallTimer;
};

UCLASS()
class LOD_API UEMRSnackMachineSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    bool IsSnackTripActive(const AEMRPatient* Patient) const;
    bool TryDeferCallForPatient(AEMRPatient* Patient);
    void NotifyMachineArrival(AEMRSnackMachineActor* Machine, AEMRPatient* Patient);

private:
    bool TryStartRandomSnackTrip();
    void StartSnackTrip(AEMRPatient* Patient, AEMRSnackMachineActor* Machine);
    void FinishSnackTrip(AEMRSnackMachineActor* Machine);
    void TryProcessDeferredCall(AEMRPatient* Patient);
    void ApplySnackRewards(AEMRPatient* Patient) const;
};
```

```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags::RunUpgrade
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(SnackMachine);
}

namespace EMRTags::Machine
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(SnackMachine);
}

namespace EMRTags::GMS::AI::Navigation
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(MoveToSnackMachine);
}
```

### Implementation Steps
1. Add snack gameplay tags (`RunUpgrade`, `Machine`, `Navigation`) in `EMRTags`.
2. Add snack tuning structure and getter to `UEMRDifficultyTuningData`.
3. Implement `AEMRSnackMachineActor`:
- Register/unregister itself with snack subsystem on authority.
- Expose approach transform and assignment/availability APIs.
- Support upgrade-enable gating (`RequiredUpgradeTag`, `RequiredUpgradeStackCount`, replicated enabled/occupied state).
- Trigger subsystem arrival callback on assigned patient overlap.
4. Implement `UEMRSnackMachineSubsystem` (server-only world logic):
- Discover snack machines and waiting-room manager.
- Schedule random request timer using difficulty tuning min/max.
- On each request, pick one eligible waiting patient at random (seat valid, not already attempted, not already in snack trip).
- Start trip by assigning machine and broadcasting navigation intent (`MoveToSnackMachine`) to machine approach location.
- On arrival, run snack-use duration timer (difficulty tuning min/max).
- On completion:
- Grant flat team revenue through team ASC grant-money effect (`EMRTags::SetByCaller::GrantMoney`).
- Restore patient patience by flat amount from tuning (clamped to max patience).
- Mark patient as attempted, send patient back to waiting seat with `EMRTags::Abilities::MoveToSeat`.
- If reception call was deferred, process it after returning to callable state.
5. Update `UEMRGameplayAbility_CallWaitingPatient`:
- Keep existing toilet deferral.
- Add snack-subsystem deferral check with same early-return pattern.
6. Extend `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()`:
- Read snack upgrade stack count from `RunGS->GetActiveRunUpgradeStackCount(EMRTags::RunUpgrade::SnackMachine)`.
- Iterate snack machines and apply enabled state based on required stack.
- Optionally push snack tuning onto actors if actor-level visual/audio tuning is needed.
7. Add `ValidateSnackMachinePlacementForActiveUpgrade()` in `AEMRNightShiftGameMode`:
- If snack upgrade stack > 0 and no snack machines exist in map, log explicit content bug.
- If stack count exceeds placement count for stack-gated actors, log explicit content bug.
8. Content setup:
- Create `DA_HubUpgrade_SnackMachine` with `UpgradeTag = EMR.RunUpgrade.SnackMachine`.
- Add the new upgrade data asset to Hub `RunUpgradePool`.
- Set snack tuning values in `DA_DifficultyTuning`.
- Place and configure snack machine actors in intended NightShift maps.

### WorldEvents
- `AEMRHubGameMode::ApplyWinningUpgradeAndStartNightShift()` remains the authoritative run-upgrade stack mutation entrypoint.
- `AEMRNightShiftGameState::AddActiveRunUpgradeStack(...)` remains the authoritative state mutation for snack-upgrade activation.
- `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()` applies authoritative snack-machine enablement from replicated run-upgrade stacks.
- `UEMRSnackMachineSubsystem` owns authoritative runtime snack-trip state (selection, active trip, deferred call, completion).
- `UEMRGameplayAbility_CallWaitingPatient::ActivateAbility(...)` remains authoritative reception-call command path; now branches through snack deferral when needed.
- Revenue and patience mutations occur only on server:
- Team revenue via team ASC + grant-money effect.
- Patient patience via patient ASC attribute update.

### Critical Constraints
- All trip selection, trip-state transitions, revenue grants, and patience changes are server-authoritative.
- One patient can perform at most one snack trip per NightShift (enforced by subsystem state, not content).
- Snack trips remain allowed during overtime (no overtime gating branch).
- Revenue reward is flat per completed trip and comes from difficulty tuning data.
- Snack configuration values must be authorable in `DA_DifficultyTuning` (no hardcoded gameplay constants).
- UI/widgets must not mutate authoritative snack state directly.
- If no valid waiting patient or no available machine exists, subsystem must safely skip and reschedule without errors.

### Edge Cases
- Upgrade inactive: subsystem does not start trips; machines remain disabled by upgrade gating.
- Waiting room manager unavailable at begin play: subsystem retries binding and does not hard fail.
- Patient destroyed during active trip: timers cleared, machine assignment released, state cleaned.
- Patient called while on snack trip: call is deferred and replayed after trip completion.
- Snack machine becomes unavailable mid-trip (destroyed/disabled): patient state is cleaned and no reward is granted.
- `RevenuePerTrip <= 0`: trip still may occur, but no revenue grant effect should be applied.
- `PatienceRestoreAmount <= 0`: no patience mutation, but trip flow still completes.
- Patience clamp: new patience cannot exceed max patience.

### Acceptance Criteria
- Snack Machine upgrade can be selected through existing Hub upgrade vote flow.
- When active, random waiting patients autonomously perform snack trips at random intervals.
- A patient never performs more than one snack trip in the same NightShift.
- Snack trips continue to be eligible during overtime.
- Completed trip grants the configured flat revenue amount to team `TotalRevenue`.
- Completed trip restores configured patience amount to that patient (clamped to max).
- Calling a patient during snack trip defers and resumes correctly after trip.
- All snack balance values are editable in `DA_DifficultyTuning`.

## Assumptions
- [x] `UEMRGameplayAbility_CallWaitingPatient` can be extended with another subsystem deferral check without changing ability authority model.
- [x] Adding snack upgrade tags + tuning accessor and consuming them in Hub vote filtering compiles cleanly with existing upgrade loop patterns.
- [ ] Economy config (`GrantMoneyEffect`) is available in all NightShift maps where snack trips can complete.
- [ ] Content will add at least one snack-machine placement in each map where snack upgrade may be active.
- [ ] Navigation behavior tree handles snack navigation messages the same way as other `EMR.GMS.AI.Navigation.*` channels.

## Rejected Approaches

### Approach: Implement snack behavior inside `UEMRToiletSubsystem`
**Tried**: Considered extending toilet subsystem with snack branches and dual state maps.
**Failed because**: Couples two unrelated systems and increases regression risk on toilet behavior.
**Lesson**: Keep snack flow isolated in its own subsystem with mirrored patterns.

### Approach: Drive snack purchase from client/UI interactions
**Tried**: Considered making snack trip completion award revenue from client-side interaction callbacks.
**Failed because**: Violates authority rules and risks divergent economy state in multiplayer.
**Lesson**: Keep all snack rewards server-authoritative in subsystem runtime.

### Approach: Use `AEMRBaseMachine` + exam-queue flow for snack trips
**Tried**: Considered piggybacking on exam machine queue mechanics.
**Failed because**: Snack behavior is random waiting-room diversion, not exam queue processing, and would add unnecessary coupling.
**Lesson**: Use a dedicated snack machine actor with direct assignment APIs.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added snack subsystem + snack actor stubs and integrated snack deferral branch in `UEMRGameplayAbility_CallWaitingPatient`.
**Worked**: Targeted Rider build succeeded with snack-deferral integration seam.
**Failed**: Prototype did not validate full runtime trip lifecycle (selection, arrival, rewards).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Locked architecture choice to include explicit snack deferral in call ability.

### Round 2
**Tested**: Temporary prototype added snack gameplay tags and snack tuning struct/accessor, then consumed them in Hub upgrade-filter code.
**Worked**: Targeted Rider build succeeded for tag+tuning+Hub integration seam.
**Failed**: Prototype did not validate map content placement and runtime actor enablement.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Locked data model to include snack tuning in `UEMRDifficultyTuningData`.

## Changelog
- `v0.1` - Designer requirements/context captured in `DRAFT` spec.
- `v0.2` - Architect Pass 1: added full technical design, constraints, and Prototype Validation Round 1.
- `v0.3` - Architect Pass 2: validated tag+tuning+Hub filtering seam and refined specs/assumptions.
- `v0.3-note` - `specs/README.md` is missing in this repository; formatting follows established specs in `specs/`.
