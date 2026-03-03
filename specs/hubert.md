# Feature: hubert

## Status: APPROVED

## Requirements

### Problem
Players currently have no persistent in-world enforcer character connecting Hub and NightShift tension.
There is no diegetic consequence loop for leaving the hospital during an active NightShift.

### What the Player Can Do
- In Hub, players see Hubert as the van driver, continuously performing a driving behavior.
- During outcome moments, players hear Hubert react with contextual voice lines for NightShift and cycle success/failure.
- During NightShift, players can observe Hubert patrolling outside the hospital.
- At unpredictable moments, players may catch Hubert watching through windows from outside.
- If any player sees Hubert while he is window-watching, he leaves that window behavior and resumes patrol.
- If a player exits the hospital during active NightShift, Hubert chases that player, catches them, and puts them back inside.
- During interception, players hear an enforcement voice line and the team suffers a revenue penalty.
- In co-op, all players observe consistent Hubert behavior and enforcement outcomes.
- Hubert handles one escaping player at a time before taking another chase target.

### Acceptance Criteria
- Hubert is present in Hub in the van-driver role and loops his driving behavior.
- Hubert plays the correct outcome voice reactions for NightShift win/lose and cycle win/lose.
- Outcome voice lines are delayed until all connected players have loaded into the Hub map after travel.
- Hubert alternates between outside patrol and window-watching behavior during NightShift.
- Window-watching ends when any player sees Hubert.
- A player exiting the hospital during active NightShift is intercepted and returned inside.
- Escape enforcement triggers one voice reaction and one team revenue penalty per valid enforcement event.
- Escape handling is serialized: Hubert processes one escaper at a time.
- Hubert behavior remains stable and consistent in multiplayer sessions.
- Missing optional content (voice/animation assignments) does not crash or break core match flow.

### Out of Scope
- Combat against Hubert.
- Branching dialogue systems or player-initiated conversations with Hubert.
- New dedicated Hubert UI screens.
- Additional new enemy/NPC factions beyond Hubert.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub authoritative flow and start travel into NightShift.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - NightShift runtime startup/shutdown, finish flow, penalties, travel back to Hub.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - replicated run phases/state and delegates used by clients.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - run-phase replication behavior and global sound multicast implementation.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - cycle/nightshift result transitions (Hub/EndOfCycle/RunFinished/MissionFinal).
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - persistent run cache across Hub <-> NightShift travel.
- `Source/LOD/Public/Environment/EMRHospitalExit.h` - existing exit marker actor shape and overlap hook.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - authority-only overlap handling at hospital exits.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - existing closest-exit resolution and "send actor to exit" navigation pattern.
- `Source/LOD/Private/Subsystems/EMRNavigationIntentSubsystem.cpp` - decoupled navigation-intent broadcast via gameplay messages.
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - AI message subscription + blackboard update pattern.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - client/server sound RPC pattern and view-trace scoring pattern.
- `Source/LOD/Public/GAS/EMRTags.h` - canonical tags for navigation and set-by-caller economy adjustments.
- `Source/LOD/Private/GAS/EMRTags.cpp` - concrete gameplay tag definitions used by systems.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - centralized data-asset wiring pattern for runtime config.

### Existing Patterns
- Authoritative game flow decisions live in GameMode; clients react through replicated GameState and delegates.
- Run continuity across travel uses `UEMRRunProgressionSubsystem::CacheFromGameState/ApplyToGameState`.
- Economy penalties/rewards use Team ASC + gameplay effects + `SetByCaller` tags.
- AI movement is decoupled with GameplayMessageSubsystem navigation intents rather than direct hard references.
- Exit behavior relies on world-placed marker actors discovered at runtime.
- Audio cues are distributed using multicast or client RPC helpers, with warning/no-op behavior for missing assets.
- Logging uses explicit prefixed channels (e.g., `[NightShiftFlow]`, `[EndSessionLobbyTrace]`, `[EMRPatientLeave]`).
- Hub load/travel readiness is already tracked through replicated pending-travel and controller lifecycle hooks.

### Terminology
- `RunPhase`: `Hub`, `InNightShift`, `InterNightShift`, `EndOfCycle`, `MissionFinal`, `RunFinished`.
- `NightShiftSummary`: replicated per-shift outcome summary (patients, revenue, quota delta).
- `Overtime`: post-timer NightShift period with modified pressure behavior.
- `SetByCaller` tags: runtime magnitudes for gameplay-effect economy changes.
- `HubDecisionStage`: hub selection/voting/travel decision state.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/NPC/EMRHubertCharacter.h` (new)
- `Source/LOD/Private/Characters/NPC/EMRHubertCharacter.cpp` (new)
- `Source/LOD/Public/Framework/EMRHubertDirector.h` (new)
- `Source/LOD/Private/Framework/EMRHubertDirector.cpp` (new)
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp`
- `Source/LOD/Public/Environment/EMRHospitalExit.h`
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp`
- `Source/LOD/Public/Framework/EMRHubGameMode.h`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Characters/NPC/EMRHubertCharacter.h
UENUM(BlueprintType)
enum class EEMRHubertState : uint8
{
    HubDriver,
    NightPatrol,
    WindowWatch,
    ChaseEscaper,
    ReturnEscaper
};

UENUM(BlueprintType)
enum class EEMRHubertVoiceEventType : uint8
{
    NightShiftWin,
    NightShiftLose,
    CycleWin,
    CycleLose,
    EscapeEnforcement
};

UCLASS()
class LOD_API AEMRHubertCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    void SetHubertState(EEMRHubertState NewState);
    EEMRHubertState GetHubertState() const { return HubertState; }
    void PlayVoiceLineForAllPlayers(USoundBase* VoiceLine);

private:
    UPROPERTY(ReplicatedUsing = OnRep_HubertState, VisibleAnywhere, Category = "EMR|Hubert|State")
    EEMRHubertState HubertState = EEMRHubertState::HubDriver;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Animation")
    TObjectPtr<UAnimSequenceBase> HubDrivingLoopAnimation = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Animation")
    TObjectPtr<UAnimSequenceBase> NightPatrolLoopAnimation = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Animation")
    TObjectPtr<UAnimSequenceBase> WindowWatchLoopAnimation = nullptr;

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_PlayVoiceLineAtHubert(USoundBase* VoiceLine);
};
```

```cpp
// Source/LOD/Public/Framework/EMRHubertDirector.h
UENUM()
enum class EEMRHubertOutcomeAnnouncement : uint8
{
    NightShiftWin,
    NightShiftLose,
    CycleWin,
    CycleLose
};

UCLASS()
class LOD_API AEMRHubertDirector : public AActor
{
    GENERATED_BODY()
public:
    void StartHubRuntime();
    void StartNightShiftRuntime();
    void StopHubertRuntime();

    void QueueOutcomeAnnouncements(const TArray<EEMRHubertOutcomeAnnouncement>& Announcements);
    void NotifyPlayerExitedHospital(AEMRPlayerCharacter* Escaper);

private:
    void EnterState(EEMRHubertState NewState);
    void TickNightRuntime(float DeltaSeconds);
    bool CanAnyPlayerSeeHubert() const;
    bool IsPlayerViewingHubert(const APlayerController* PlayerController) const;
    bool AreAllHubPlayersLoaded() const;
    void TryStartNextEscaperChase();
    void ApplyEscapeRevenuePenalty(AEMRPlayerCharacter* Escaper);
    void ReturnEscaperInside(AEMRPlayerCharacter* Escaper);

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Spawn")
    TSubclassOf<AEMRHubertCharacter> HubertCharacterClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Movement", meta = (ClampMin = "0.0"))
    float PatrolMoveSpeed = 180.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Movement", meta = (ClampMin = "0.0"))
    float ChaseMoveSpeed = 420.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|WindowWatch", meta = (ClampMin = "0.0"))
    float WindowWatchMinDelaySeconds = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|WindowWatch", meta = (ClampMin = "0.0"))
    float WindowWatchMaxDelaySeconds = 18.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|WindowWatch", meta = (ClampMin = "1.0", ClampMax = "179.0"))
    float PlayerSeeFOVDegrees = 75.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|WindowWatch", meta = (ClampMin = "0.0"))
    float PlayerSeeMaxDistance = 3000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float EscapeGrabDistance = 160.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float EscapePenaltyRevenueAmount = 250.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float PerPlayerPenaltyCooldownSeconds = 12.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float GlobalPenaltyDebounceSeconds = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Audio")
    TArray<TSoftObjectPtr<USoundBase>> NightShiftWinVoiceLines;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Audio")
    TArray<TSoftObjectPtr<USoundBase>> NightShiftLoseVoiceLines;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Audio")
    TArray<TSoftObjectPtr<USoundBase>> CycleWinVoiceLines;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Audio")
    TArray<TSoftObjectPtr<USoundBase>> CycleLoseVoiceLines;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Audio")
    TArray<TSoftObjectPtr<USoundBase>> EscapeVoiceLines;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h
UENUM()
enum class EEMRHubertOutcomeAnnouncement : uint8;

void QueueHubertOutcomeAnnouncement(EEMRHubertOutcomeAnnouncement Announcement);
void ConsumeHubertOutcomeAnnouncements(TArray<EEMRHubertOutcomeAnnouncement>& OutAnnouncements);
void ClearHubertOutcomeAnnouncements();

UPROPERTY()
TArray<EEMRHubertOutcomeAnnouncement> PendingHubertOutcomeAnnouncements;
```

```cpp
// Source/LOD/Public/Environment/EMRHospitalExit.h
DECLARE_MULTICAST_DELEGATE_OneParam(FEMRHospitalExitPlayerOverlapSignature, AEMRPlayerCharacter*);
FEMRHospitalExitPlayerOverlapSignature& OnPlayerExitOverlapNative();
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
bool IsNightShiftFinishPending() const { return bNightShiftFinishPending; }
```

### Implementation Steps
1. Add Hubert runtime types and actor classes.
- Create `AEMRHubertCharacter` with replicated `EEMRHubertState`.
- Add animation references and state-to-animation application.
- Add multicast voice playback from Hubert world location.

2. Add Hubert director actor (server authority state machine owner).
- Implement state transitions: `HubDriver -> NightPatrol -> WindowWatch -> ChaseEscaper -> ReturnEscaper`.
- Keep authoritative logic server-only; clients observe through replicated movement/state + multicast audio.
- Prefix all Hubert logs with `[Hubert]`.

3. Add data-driven config surface on Hubert director under `EMR|Hubert`.
- Expose spawn classes, movement speeds, timings, radii, cooldowns, and penalty amount.
- Expose animation references.
- Expose sound arrays per event type (`NightShiftWin`, `NightShiftLose`, `CycleWin`, `CycleLose`, `EscapeEnforcement`).
- Ensure missing assets only log warnings and skip behavior (no crash).

4. Add travel-safe pending announcement queue to run progression.
- Extend `UEMRRunProgressionSubsystem` with queue/consume API for Hubert outcome announcements.
- Keep queue server-side and explicitly consumed when Hub runtime is ready.

5. Hook NightShift outcome production.
- In `AEMRNightShiftGameMode::HandleNightShiftFinished`, after rules evaluation, derive:
  - NightShift win/lose announcement.
  - Cycle win/lose announcement when cycle result is known.
- Push announcements into progression subsystem before traveling to Hub.

6. Hook Hub runtime startup and delayed voice playback.
- In `AEMRHubGameMode::BeginPlay`, spawn/resolve Hubert director and call `StartHubRuntime`.
- Director consumes queued announcements from progression subsystem.
- Delay playback until `AreAllHubPlayersLoaded()` is true (all connected controllers have `PlayerState` and possessed pawn), with configurable timeout fallback.

7. Hook NightShift runtime startup/shutdown.
- In `AEMRNightShiftGameMode::StartNightShiftRuntimeSystems`, spawn/resolve director and call `StartNightShiftRuntime`.
- In `BeginNightShiftFinish` and `EndPlay`, stop director runtime and clear timers/bindings.

8. Integrate escape detection with existing hospital exit flow.
- Extend `AEMRHospitalExit` to publish a native delegate when a player overlaps exit trigger (authority only).
- Director binds to all `AEMRHospitalExit` instances during night runtime, unbinds on stop.
- Ignore escape events when run phase is not `InNightShift` or when NightShift finish is pending.

9. Implement one-at-a-time chase queue with anti-spam guards.
- Maintain unique pending escaper queue and currently chased target.
- Apply per-player cooldown map and global debounce timestamp before queuing penaltyable events.
- Process only one target at a time; additional escapers wait in queue.

10. Implement window-watch “any player sees him” detection.
- During `WindowWatch`, server checks each player viewpoint:
  - distance check,
  - FOV check via dot product and configurable FOV angle,
  - LOS check via `LineTraceSingleByChannel(ECC_Visibility)`.
- If any player sees Hubert, transition to patrol.

11. Implement enforcement action.
- In `ChaseEscaper`, move to target; when within `EscapeGrabDistance`, transition to `ReturnEscaper`.
- Teleport returned player to configurable inside return anchor point.
- Play escape enforcement voice line.
- Apply team revenue penalty through economy/GAS pattern:
  - load `UEMREconomySystemGenerics`,
  - use `SpendMoneyEffect`,
  - set `EMRTags::SetByCaller::SpendMoney` magnitude to negative configured penalty.

12. Final replication and safety pass.
- Ensure Hubert actor replicates movement and state.
- Ensure director does not rely on client authority for decisions.
- Add null guards for missing anchors/route points/audio/effects.

### WorldEvents
- Publisher: `AEMRHospitalExit` (server overlap).
- Signal: player crossed hospital exit trigger during NightShift.
- Subscriber: `AEMRHubertDirector` (server-only binding) which may enqueue chase.

- Publisher: `AEMRNightShiftGameMode`.
- Signal: NightShift and cycle outcome resolution in `HandleNightShiftFinished`.
- Subscriber: `UEMRRunProgressionSubsystem` pending Hubert announcement queue.

- Publisher: `AEMRHubGameMode`.
- Signal: Hub runtime ready.
- Subscriber: `AEMRHubertDirector`, which consumes pending announcements and plays lines when all players are loaded.

- Authority-side state mutation:
  - Hubert runtime state transitions occur only on server.
  - Revenue penalty applied only via server Team ASC gameplay effect application.
  - Player return teleport executed only on server.

- Client-side presentation:
  - Hubert state replication drives consistent animation/movement visibility.
  - Voice lines propagated through multicast playback from server decisions.

### Critical Constraints
- All Hubert state transitions and enforcement decisions must run on server authority only.
- Escape detection must be inactive outside `EER_RunPhase::InNightShift`.
- Escape detection must be disabled while NightShift end is pending.
- Only one escaper may be actively chased at any time.
- Revenue penalty must use existing economy/GAS flow (Team ASC + economy config + set-by-caller), not direct attribute mutation.
- All new editor-exposed properties must live under `EMR` parent category paths.
- No hard-coded asset references; all animation/audio references must be editor-assigned.
- Missing config must fail gracefully with `[Hubert]` warnings, never crashes/asserts.

### Edge Cases
- Missing Hubert class: runtime logs warning and skips Hubert behavior for that phase.
- Missing patrol/window points: Night runtime remains idle/safe instead of invalid movement.
- Missing return anchor: skip teleport and log warning; do not apply penalty twice.
- Escaper disconnects during chase: clear active target and continue queue.
- Multiple overlaps from same player in same frame: blocked by global debounce + per-player cooldown.
- No spend-money economy effect configured: enforcement still returns player and plays line, penalty skipped with warning.
- Hub load readiness never fully achieved (e.g., reconnect): queued lines released after timeout with warning.
- LOS trace blocked by transient actor while player clearly faces Hubert: detection retries at next interval rather than forcing immediate transition.

### Acceptance Criteria
- Hubert appears in Hub as van driver and holds `HubDriver` state with looped driving animation.
- Hubert starts NightShift in `NightPatrol`, periodically enters `WindowWatch`, and returns to patrol when any player sees him.
- Player hospital exit during active NightShift causes serialized chase and return-to-inside behavior.
- Enforcement plays escape voice line and applies one revenue penalty per valid event under anti-spam rules.
- NightShift/Cycle outcomes enqueue and play appropriate Hubert lines after travel to Hub.
- Outcome lines are delayed until all players are loaded in Hub (or timeout fallback) and are not lost across travel.
- Multiplayer clients observe consistent Hubert movement/state/voice behavior.
- Missing config assets produce warnings only, no crash.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRRunProgressionSubsystem` is the correct persistence layer for server-side pending announcements across Hub <-> NightShift travel.
- [x] Hospital exits already overlap `ECC_Pawn`, so player overlap signaling can be added without new collision channels.
- [x] Server-side `APlayerController::GetPlayerViewPoint` + visibility trace is technically viable for LOS/FOV detection compile-wise.
- [x] Existing economy config (`UEMREconomySystemGenerics`) supports revenue subtraction through `SpendMoneyEffect`.
- [ ] NightShift maps will provide usable patrol points, window points, and inside return anchor placement for Hubert.
- [ ] NavMesh coverage outside hospital is sufficient for patrol/chase routes.
- [ ] Hubert skeletal mesh/anim content will include a driving loop and patrol/watch loops assignable to code properties.

## Rejected Approaches

### Approach: Store pending Hubert announcements on `AEMRNightShiftGameState`
**Tried**: Keep queued outcome voice events in replicated GameState data until Hub playback.  
**Failed because**: GameState instance is map-scoped and replaced during travel, risking loss/ordering issues exactly across NightShift -> Hub transition.  
**Lesson**: Use `UGameInstanceSubsystem` (`UEMRRunProgressionSubsystem`) for cross-travel queue state.

### Approach: Poll world bounds each tick to detect escapers
**Tried**: Detect “outside hospital” by per-player location checks every tick in NightShift runtime.  
**Failed because**: brittle map-specific bounds, high false-positive risk, and unnecessary per-frame coupling.  
**Lesson**: Reuse authoritative `AEMRHospitalExit` trigger overlaps as escape detection source.

### Approach: Run Hubert entirely via Blueprint behavior tree without explicit C++ state machine
**Tried**: Delegate Hub/NightShift/chase lifecycle and penalties to BT-only flow.  
**Failed because**: requirement needs clear server-authoritative state machine with deterministic integration to run flow, penalties, and travel-safe outcome routing.  
**Lesson**: keep orchestration/state machine in C++, allow animation polish in content.

### Approach: Apply escape penalty by directly editing revenue attribute
**Tried**: mutate Team revenue numerically from Hubert logic.  
**Failed because**: bypasses existing economy/GAS effect pipeline and breaks consistency with current money/reputation mutation patterns.  
**Lesson**: apply penalty through economy config effect + set-by-caller value.

## Prototype Validation

### Round 1
**Tested**: Temporary real-code prototype for (1) player-overlap delegate path on `AEMRHospitalExit`, and (2) pending outcome queue API in `UEMRRunProgressionSubsystem`, with temporary Hub/NightShift GameMode call sites.  
**Worked**: Targeted Rider MCP build succeeded for touched files; API shape compiles across Environment + Subsystem + GameMode boundaries.  
**Failed**: Runtime behavior not validated in PIE/network session during architect pass.  
**Wrong Assumptions**: None invalidated in compile phase.  
**Spec Changes**: Confirmed viability of delegate + queue strategy; kept as primary architecture.

### Round 2
**Tested**: Temporary standalone `AEMRHubertDirector` prototype class implementing server LOS/FOV checks (`GetPlayerViewPoint` + dot product + visibility line trace), “all hub players loaded” readiness check, and serialized escaper queue API (`Enqueue` / `Dequeue`).  
**Worked**: Targeted Rider MCP build succeeded for new prototype header/cpp; proposed detection and queue code shape compiles with existing module dependencies.  
**Failed**: No runtime profiling/behavior verification yet (especially LOS false positives and movement responsiveness).  
**Wrong Assumptions**: None invalidated in compile phase.  
**Spec Changes**: Locked in server LOS/FOV check and one-at-a-time queue design with cooldown/debounce safeguards.

## Changelog
- `v0.1` - Created DRAFT feature spec with finalized Requirements and Context Notes.
- `v0.2` - Added full Technical Specs, assumptions, rejected approaches, and Round 1 prototype validation.
- `v0.3` - Refined Technical Specs after Round 2 prototype (LOS/FOV + serialized escaper queue) and updated acceptance/edge handling.
- `v0.3-note` - `specs/README.md` is not present in this repository; section formatting follows existing in-repo spec conventions.
- `v0.4` - User approved Technical Specs review gate in Phase 2; status advanced to READY.
- `v0.5` - User approved Phase 2.5 review gate; status advanced to APPROVED and development started.
