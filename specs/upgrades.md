# Feature: Upgrades

## Status: APPROVED

## Requirements

### Problem
Hub phases need a team-level progression decision that affects future gameplay, while fitting the existing Hub flow where players already choose the next NightShift.

### What the Player Can Do
- In each Hub phase (including the first), players first choose and validate the next NightShift.
- After NightShift validation, the tablet switches to an Upgrades voting widget.
- The team is shown 3 random upgrade options.
- A vote timer starts immediately when upgrades are shown.
- Timer duration is editable in editor (default 20 seconds).
- During the timer, each player can vote for one option and can change their vote.
- At timer end, votes are locked and one upgrade is selected:
- Highest vote count wins.
- If multiple upgrades are tied for highest votes, one tied upgrade is picked randomly.
- If there are no votes, one of the 3 upgrades is picked randomly.
- Exactly one upgrade is chosen per Hub phase.
- Upgrades are always free (no cost, no refund/respec).
- NightShift start happens only after the upgrade vote timer ends and the winning upgrade is resolved.
- Chosen upgrades persist for the rest of the current run across all future NightShifts/maps.
- If a player joins or leaves during the vote timer, the vote baseline remains as it was before that join/leave (no retroactive re-baselining of the running vote round).
- Players see a visible UI countdown during the vote timer.
- Coffee machine upgrade behavior:
- Coffee machine gameplay is enabled for subsequent NightShifts.
- Machine has one built-in pitcher.
- A player fills the pitcher via machine confirm/button interaction.
- Full pitcher has 5 uses.
- Each use restores 50% of target patient Max Patience.
- Coffee can be used on any patient in any situation.
- Coffee visibly depletes per use until empty.
- Coffee tuning values are editable in editor.

### Acceptance Criteria
- Hub sequence is: NightShift selection/validation -> Upgrades voting (20s default editable timer) -> vote resolution -> NightShift starts.
- Exactly 3 random upgrades are offered each Hub phase.
- Exactly one upgrade is selected each Hub phase.
- Upgrade choice is free.
- No refund/respec exists.
- Timer starts immediately when the upgrades widget is shown.
- Players can change votes until timer expiry.
- Votes lock exactly at timer end.
- Winner is by highest votes; ties are randomly resolved among top tied upgrades.
- If total votes are zero at timer end, the winner is random among the 3 options.
- Player join/leave during timer does not re-baseline the ongoing vote round.
- Selected upgrade effects persist through the rest of the run.
- UI shows a clear visible countdown during the vote window.
- Coffee machine supports fill/use loop with 5 uses per fill.
- Each coffee use restores 50% Max Patience.
- Coffee is usable on any patient state.
- Missing coffee-machine placement on a map does not spawn fallback behavior and is treated as content bug.

### Out of Scope
- Any paid upgrade flow.
- Multiple upgrade picks per Hub phase.
- Refunds, rerolls, respec.
- Cross-session persistent upgrade ownership.
- Runtime fallback placement for missing coffee machine locations.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - authoritative Hub phase orchestration and NightShift travel timing.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - replicated shared Hub/NightShift state and delegates.
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - run-persistent state container across map travel.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - cache/apply flow for authoritative run state.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - existing Hub decision UI pattern.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - list selection + confirm lock behavior.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - tablet actor/widget component entrypoint for Hub interactions.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - tablet widget ownership and interaction toggling.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_SelectNightShift.cpp` - authoritative validation/commit for shared Hub selection.
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - replicated machine/button/order state pattern.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - authoritative button handling and world-widget summary refresh.
- `Source/LOD/Public/Shop/EMRItemData.h` - liquid/fill visual data hooks (`FillAmount` style).
- `Source/LOD/Public/Shop/EMRItemActor.h` - replicated item durability/quantity model.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - dynamic fill overlay material parameter updates.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - replicated normalized fill behavior reference.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp` - patient-targeted treatment application flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp` - shared trigger item/use helpers.
- `Source/LOD/Public/GAS/EMRTags.h` - gameplay tags for hub state, abilities, treatments, and events.

### Existing Patterns
- Hub decisions are server-authoritative and replicated.
- Cross-map run continuity is kept in run progression subsystem state.
- Hub interactions are exposed via world-space tablet/widget patterns.
- Selection commit/lock states are replicated to all clients.
- Liquid visuals are driven by normalized fill material parameters.
- Patient effects are applied on server via GAS/treatment subsystem logic.

### Terminology
- `Hub phase`, `InNightShift`, `Cycle`, `NightShiftIndexInCycle`
- `Selection committed`, `Pending travel`
- `Team vote`, `vote lock timer`, `tie-break random`
- `Run-persistent upgrade`
- `FillAmount` liquid visual

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRRunUpgradeDefinition.h` - New data asset defining generic run upgrade identity/UI/tag metadata.
- `Source/LOD/Private/Data/EMRRunUpgradeDefinition.cpp` - New `GetPrimaryAssetId` implementation for upgrade assets.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Add replicated Hub upgrade vote state, active run-upgrade tags, and new delegates/getters.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Implement replicated Hub vote/upgrades state setters, OnRep handlers, and replication list entries.
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - Persist run-upgrade tag container and selected-upgrade history across travels.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - Cache/apply new upgrade state from/to GameState.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Add upgrade pool config, vote timer config, authoritative vote bookkeeping, and delayed travel orchestration methods.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Replace immediate travel after NightShift selection with upgrade vote start/resolution/timer flow.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - Add support for runtime tablet widget mode switching (selection widget vs upgrade vote widget).
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Apply widget-class switching and safe local-owner refresh.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Replace selection-committed-only tablet gating with Hub flow stage gating and preserve confirm interaction routing for machine/pitcher use.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Keep tablet interaction enabled during upgrade voting, swap tablet widget mode from replicated Hub flow stage, and keep confirm traces compatible with coffee machine button/pitcher targets.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Add server RPC for upgrade voting by offer index.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Implement vote RPC forwarding to authoritative HubGameMode.
- `Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeVoteWidget.h` - New Hub tablet vote widget with countdown, vote interaction, and replicated-state bindings.
- `Source/LOD/Private/UI/Hub/EMRCommonHubUpgradeVoteWidget.cpp` - Implement offer list refresh, countdown display, and vote submission.
- `Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeListDataObject.h` - New list item data object for upgrade offers.
- `Source/LOD/Private/UI/Hub/EMRCommonHubUpgradeListDataObject.cpp` - Data object initialization from upgrade definition.
- `Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeEntryWidget.h` - New entry widget for displaying upgrade offer content.
- `Source/LOD/Private/UI/Hub/EMRCommonHubUpgradeEntryWidget.cpp` - Entry display logic and selected-state visuals.
- `Source/LOD/Public/GAS/EMRTags.h` - Add tags for run upgrades and coffee item/machine events.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Define newly declared tags.
- `Source/LOD/Public/Interaction/EMRCoffeeMachineActor.h` - New authoritative coffee machine actor (pitcher dock, brew button, tuning).
- `Source/LOD/Private/Interaction/EMRCoffeeMachineActor.cpp` - Implement docking/filling logic, replicated machine state, and machine enable/disable by run upgrade tag.
- `Source/LOD/Public/Interaction/EMRCoffeePitcherItemActor.h` - New anchored carryable pitcher actor with serving count + fill visuals + per-use restore tuning.
- `Source/LOD/Private/Interaction/EMRCoffeePitcherItemActor.cpp` - Implement anchor return, serving consumption, and replicated fill amount updates.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseCoffeePitcher.h` - New item-use ability for docking at machine and applying patience restore to patients.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCoffeePitcher.cpp` - Ability logic for machine use and patient use with “any patient state” support.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Add content validation hook for coffee machine placement when coffee upgrade active.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Validate that upgraded maps contain at least one coffee machine actor; log content-bug error without fallback spawn.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Add protected/public helper to update filled-overlay scalar at runtime for replicated serving depletion visuals.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Implement runtime filled-overlay update helper used by coffee pitcher.

### Data Structures
```cpp
UCLASS(BlueprintType)
class LOD_API UEMRRunUpgradeDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Upgrade")
    FName UpgradeId = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Upgrade")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Upgrade")
    FText Description;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Upgrade", meta=(Categories="EMR.RunUpgrade"))
    FGameplayTag UpgradeTag;
};

UENUM(BlueprintType)
enum class EEMRHubDecisionStage : uint8
{
    NightShiftSelection,
    UpgradeVoting,
    WaitingNightShiftTravel
};

USTRUCT(BlueprintType)
struct FEMRHubUpgradeVoteState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    TArray<TObjectPtr<UEMRRunUpgradeDefinition>> OfferedUpgrades;

    UPROPERTY(BlueprintReadOnly)
    TArray<int32> VoteCounts;

    UPROPERTY(BlueprintReadOnly)
    float VoteEndServerTimeSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    bool bVoteActive = false;

    UPROPERTY(BlueprintReadOnly)
    int32 WinningOfferIndex = INDEX_NONE;
};

UCLASS()
class LOD_API AEMRNightShiftGameState : public AGameStateBase, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    EEMRHubDecisionStage GetHubDecisionStage() const;
    const FEMRHubUpgradeVoteState& GetHubUpgradeVoteState() const;
    const FGameplayTagContainer& GetActiveRunUpgradeTags() const;
    bool HasActiveRunUpgradeTag(FGameplayTag UpgradeTag) const;

    void SetHubDecisionStage(EEMRHubDecisionStage NewStage);
    void SetHubUpgradeVoteState(const FEMRHubUpgradeVoteState& NewState);
    void SetActiveRunUpgradeTags(const FGameplayTagContainer& NewTags);
    bool AddActiveRunUpgradeTag(FGameplayTag UpgradeTag);
};

USTRUCT(BlueprintType)
struct FEMRRunProgressionState
{
    GENERATED_BODY()

    // Existing fields...

    UPROPERTY()
    FGameplayTagContainer ActiveRunUpgradeTags;
};

UCLASS()
class LOD_API AEMRHubGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    UPROPERTY(EditDefaultsOnly, Category="EMR|Config|Upgrades")
    TArray<TSoftObjectPtr<UEMRRunUpgradeDefinition>> RunUpgradePool;

    UPROPERTY(EditDefaultsOnly, Category="EMR|Config|Upgrades", meta=(ClampMin="1.0"))
    float HubUpgradeVoteDurationSeconds = 20.0f;

    UPROPERTY()
    TObjectPtr<UEMRNightShiftDefinition> PendingNightShiftSelectionForVote = nullptr;

    TMap<FString, int32> VoteIndexByVoterId;
    TArray<int32> ActiveVoteCounts;
    FTimerHandle HubUpgradeVoteTimerHandle;

    FString BuildStableHubVoterKey(const APlayerState* VoterState) const;
    void StartHubUpgradeVote(UEMRNightShiftDefinition* SelectedNightShift);
    void HandleHubUpgradeVoteTimerExpired();
    void CastOrUpdateUpgradeVote(APlayerState* VoterState, int32 OfferIndex);
    int32 ResolveWinningUpgradeOfferIndex() const;
    void ApplyWinningUpgradeAndStartNightShift();
};

UCLASS()
class LOD_API AEMRPlayerController : public APlayerController, public IGenericTeamAgentInterface, public IEMRGameplayEventInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(Server, Reliable)
    void Server_VoteForHubUpgradeByIndex(int32 OfferIndex);
};

UCLASS()
class LOD_API AEMRCoffeePitcherItemActor : public AEMRItemActor, public IEMRAnchoredCarryItemInterface
{
    GENERATED_BODY()

public:
    void ConfigureCoffeePayload(int32 InMaxServings, float InPatienceRestorePercentOfMax);
    bool ConsumeServingAndGetRestoreAmount(float MaxPatience, float& OutRestoreAmount);
    bool IsEmpty() const;
    bool IsFull() const;
};

UCLASS()
class LOD_API AEMRCoffeeMachineActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    bool TryDockPitcher(AEMRPlayerCharacter* Player, AEMRCoffeePitcherItemActor* PitcherActor);
    void HandleBrewButtonPressed(AEMRPlayerCharacter* Player);
    void SetCoffeeMachineEnabledByUpgrade(bool bEnabled);
};

UCLASS()
class LOD_API UEMRGameplayAbility_UseCoffeePitcher : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
```

### Implementation Steps
1. Add generic run-upgrade asset type (`UEMRRunUpgradeDefinition`) and tag namespace (`EMR.RunUpgrade.*`) for data-driven upgrade identity.
2. Extend `AEMRNightShiftGameState` with replicated Hub decision stage + vote state + active run-upgrade tags, plus delegates for UI refresh.
3. Extend `FEMRRunProgressionState` and run progression cache/apply to persist active run-upgrade tags across Hub/NightShift travel.
4. Refactor `AEMRHubGameMode::StartNightShiftFromSelection`:
   - Keep authoritative selection validation.
   - Do not call immediate `StartNightShift`.
   - Generate 3 random upgrade offers, initialize vote state, set stage to `UpgradeVoting`, and start 20s vote timer.
5. Add authoritative vote aggregation in HubGameMode:
   - Store votes by stable voter key built from `APlayerState` identity (fallback-safe if unique net id is unavailable) and do not purge on logout during active timer.
   - Support vote change by replacing previous vote.
   - Ignore invalid offer indices and votes submitted when vote state is inactive.
   - At timer expiry: highest votes win, ties random among max, no-vote random among 3 offers.
6. Apply winning upgrade tag to GameState + progression cache, set stage to `WaitingNightShiftTravel`, then call existing `StartNightShift(SelectedNightShift)`.
7. Add `Server_VoteForHubUpgradeByIndex` in `AEMRPlayerController`; route to HubGameMode vote method with full authority checks.
8. Add Hub tablet widget-mode switching in `AEMRHubTabletActor` and update `AEMRPlayerCharacter::UpdateHubTabletState` to:
   - Show selection widget during `NightShiftSelection`.
   - Switch to upgrade vote widget during `UpgradeVoting`.
   - Keep widget interaction enabled during voting.
9. Implement upgrade vote UI (`UEMRCommonHubUpgradeVoteWidget` + list data/entry widgets):
   - Read offered upgrades from replicated GameState state.
   - Display countdown from `VoteEndServerTimeSeconds - GetServerWorldTimeSeconds()`.
   - Send vote RPC on selection.
10. Implement coffee gameplay actors:
   - `AEMRCoffeeMachineActor` with one linked anchored pitcher, brew button, and editor-tunable servings/restore percent.
   - `AEMRCoffeePitcherItemActor` with replicated remaining servings and fill material parameter updates.
11. Implement coffee use ability (`UEMRGameplayAbility_UseCoffeePitcher`):
   - Target machine: dock/fill flow.
   - Target patient: restore `MaxPatience * RestorePercent` and consume one serving, valid for any patient state.
12. Add NightShift content validation:
   - If coffee upgrade tag is active and current map has zero coffee machine actors, log explicit content-bug error and continue without fallback spawn.
13. Add/extend minimal visual helper in `AEMRItemActor` for runtime fill scalar updates used by coffee pitcher depletion.

### WorldEvents
- `AEMRNightShiftGameState::SetHubDecisionStage(...)` is the authoritative replicated signal for tablet UI mode changes (`NightShiftSelection -> UpgradeVoting -> WaitingNightShiftTravel`).
- `AEMRNightShiftGameState::SetHubUpgradeVoteState(...)` publishes offered upgrades, countdown end timestamp, vote counts, and winner.
- `AEMRNightShiftGameState::SetActiveRunUpgradeTags(...)` / `AddActiveRunUpgradeTag(...)` is the authoritative mutation point for run-persistent upgrade unlocks.
- `UEMRRunProgressionSubsystem::CacheFromGameState(...)` / `ApplyToGameState(...)` remains the only cross-travel persistence boundary for run upgrades.
- `AEMRHubGameMode::StartNightShiftFromSelection(...)` becomes the authoritative transition event from NightShift selection into upgrade voting.
- `AEMRHubGameMode::HandleHubUpgradeVoteTimerExpired(...)` is the authoritative vote lock + winner resolution event.
- `AEMRPlayerController::Server_VoteForHubUpgradeByIndex(...)` is the only client->server command path for votes.
- `UEMRGameplayAbility_UseCoffeePitcher::ActivateAbility(...)` is the authoritative patient/machine item-use event for coffee interactions.

### Critical Constraints
- All vote state, winner selection, and run-upgrade mutation are server authoritative only.
- NightShift travel must not occur until the upgrade vote timer expires and a winner is resolved.
- Vote timer starts when upgrade offers are initialized on server (single source of truth), not when all players vote.
- Player join/leave during an active vote must not re-baseline existing vote counts.
- Exactly 3 offers must be replicated to clients each Hub voting round.
- Exactly 1 upgrade winner is applied each Hub round.
- Upgrade effects persist only for current run (via `UEMRRunProgressionSubsystem`), not across sessions.
- Coffee upgrade must not spawn fallback machine locations if map content is missing; log explicit content bug only.
- Coffee patient restore ignores treatment-phase gating (`CanReceiveTreatment` is not used for coffee).
- Editor-exposed tuning values for coffee (vote duration, servings, restore percent) must use `EMR` parent category.

### Edge Cases
- Hub vote timer expires with no votes: resolve random winner from the 3 offers.
- Hub vote tie: random winner among tied highest-vote offers.
- Voter changes vote: decrement previous option and increment new option atomically server-side.
- Player disconnect during timer: retain existing vote in current round.
- Player connects during timer: they can vote, but no existing votes are recomputed.
- Player votes with invalid offer index or after vote lock: ignore without mutating vote counts.
- Selected upgrade already present in active run tags: treat as idempotent add (no duplicate side effects).
- Coffee pitcher used at zero servings: no patient restore and no negative fill.
- Coffee machine brew pressed with no docked pitcher: no-op + optional failure cue.
- Coffee machine brew pressed while already full: no-op (do not overflow).
- NightShift map missing coffee machine while coffee upgrade active: log error and proceed.

### Acceptance Criteria
- Hub flow on server is: NightShift selection committed -> upgrade vote shown with countdown -> timer expiry -> winner resolved -> NightShift travel.
- All clients observe same countdown and same resolved winner.
- Vote changes during timer are reflected in replicated vote counts.
- Join/leave during timer does not invalidate existing votes.
- Active run upgrade tags survive Hub <-> NightShift seamless travel.
- Coffee machine becomes available only when coffee upgrade tag is active.
- Coffee machine owns exactly one anchored pitcher; pitcher can be docked, filled, picked up, and returned.
- Full pitcher starts with editor-tuned serving count (default 5).
- Each patient use consumes one serving and restores editor-tuned percent of patient max patience (default 50%).
- Coffee use works on any patient regardless of current care phase.
- Missing coffee machine placement produces an explicit content-bug log with no fallback spawn.

## Assumptions
- [x] Delaying nightshift travel behind a server timer in `AEMRHubGameMode` is feasible without refactoring seamless travel plumbing.
- [x] Adding replicated Hub vote state fields to `AEMRNightShiftGameState` is feasible with existing replication/delegate pattern.
- [x] A coffee item actor can follow existing anchored-carry architecture while remaining pickup/return compatible.
- [x] Coffee patient restore can be implemented in a dedicated gameplay ability path without treatment-phase gating.
- [ ] Content will provide enough upgrade assets to supply 3 meaningful non-duplicate offers each Hub phase through intended run length.
- [ ] Existing player startup ability config will include the new coffee-use ability (or equivalent grant path will be added during implementation).
- [ ] NightShift maps will use placed `AEMRCoffeeMachineActor` instances for coffee upgrade locations.

## Rejected Approaches

### Approach: Start NightShift immediately and run upgrade vote in loading or NightShift map
**Tried**: Traced current `GA_SelectNightShift -> HubGameMode->StartNightShiftFromSelection -> ServerTravel` path.
**Failed because**: It violates required sequence (“upgrades shown after NightShift validated, and NightShift starts after upgrade timer”).
**Lesson**: Travel trigger must move after a server-authoritative Hub vote phase.

### Approach: Client-authoritative vote countdown and winner selection
**Tried**: Considered local timer/UI deciding winner and then notifying server.
**Failed because**: Non-authoritative winner selection can diverge under latency and breaks deterministic multiplayer behavior.
**Lesson**: Server must own countdown end timestamp, vote counts, and tie/no-vote randomization.

### Approach: Reuse treatment gating (`CanReceiveTreatment`) for coffee application
**Tried**: Prototyped coffee-ability path against patient attribute access and compared with existing oral-treatment checks.
**Failed because**: Requirement explicitly allows coffee on any patient in any situation; treatment-phase gating would block valid uses.
**Lesson**: Coffee restore must use a dedicated ability path that bypasses treatment-phase eligibility checks.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-time prototype of delayed `StartNightShiftFromSelection` travel in `AEMRHubGameMode` plus temporary replicated Hub vote timer field/delegate in `AEMRNightShiftGameState`.
**Worked**: Project build succeeded; timer-delayed transition and replicated state hooks compile with existing authority/delegate patterns.
**Failed**: No runtime UI validation in this round (compile-level feasibility only).
**Wrong Assumptions**: None identified in compile prototype.
**Spec Changes**: Confirmed plan to model Hub upgrade phase directly in `AEMRNightShiftGameState` and postpone travel in HubGameMode.

### Round 2
**Tested**: Temporary compile-time prototype adding a coffee machine actor + anchored coffee pitcher actor + coffee-use ability path for patient restore.
**Worked**: Project build succeeded; anchored-carry integration, machine/pitcher interaction surface, and patient attribute restore compile in existing gameplay patterns.
**Failed**: No final UMG binding/runtime content placement checks in this round (compile-level feasibility only).
**Wrong Assumptions**: Prior possibility to gate coffee by treatment state was invalid for this requirement.
**Spec Changes**: Locked coffee ability design to bypass treatment-phase gating and expanded vote bookkeeping details for stable join/leave behavior.

## Changelog

### v0.2 - Architect Pass 1 (2026-02-19)
- Added full Technical Specs for generic Hub upgrade vote flow and coffee upgrade gameplay.
- Added affected file plan, concrete C++ structure signatures, and ordered implementation steps.
- Added explicit authority/replication constraints and edge-case handling.
- Added assumptions checklist and rejected alternatives.
- Added Prototype Validation Round 1 with compile-backed feasibility notes.

### v0.3 - Architect Pass 2 (2026-02-19)
- Refined Hub vote internals with explicit stable-voter bookkeeping and invalid-vote handling.
- Added coffee interaction coverage details for confirm routing and anchored item behavior.
- Added rejected approach documenting why treatment-phase gating is incompatible with coffee requirements.
- Added Prototype Validation Round 2 from compile-backed coffee prototype.
