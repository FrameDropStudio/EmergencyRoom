# Feature: Map travel

## Status: APPROVED

## Requirements

### Problem
Players in coop can currently transition between phases, but arrivals can still feel abrupt and expose loading artifacts (hitches, pop-in, shader stutter). The experience needs to feel consistently smooth and controlled across all current and future map travel routes, including first launch on a machine with cold caches.

### What the Player Can Do
- The player always sees a clear loading state during map transitions and never sees an unfinished destination scene.
- The player enters each destination only after the destination is visually and gameplay ready.
- On first launch (or after cache invalidation), the player sees an explicit "Optimizing Shaders" step before entering normal gameplay flow.
- The player experiences a controlled reveal (fade in) instead of abrupt camera/pop-in moments.
- In multiplayer, connected players reveal together once the readiness barrier is satisfied.
- A late-joining player is handled through a separate join flow rather than blocking or altering the active travel barrier.

### Acceptance Criteria
- For all supported travel routes (current and future maps), a loading screen appears reliably and stays visible until destination readiness checks pass.
- After reveal, players do not observe uncompiled-shader visual glitches, fallback materials, or obvious early streaming pop-in.
- First launch (or cache-key invalidation case) shows an optimization screen before normal play; subsequent launches skip this step when caches are still valid.
- Reveal into gameplay is controlled (fade/reveal timing) and does not show abrupt camera pop or immediate spawn hitch.
- In coop, reveal behavior is synchronized across required connected players in the travel group.
- If one client stalls, other players automatically continue after timeout handling without manual confirmation.
- If a client disconnects during travel, that client is removed from the readiness barrier and remaining players continue.
- Travel/readiness timing is logged per gate so performance can be profiled and compared run-to-run.

### Out of Scope
- Redesigning the entire frontend menu flow outside travel/startup optimization UX.
- Broad rendering optimization unrelated to travel/startup readiness.
- New gameplay rules for Hub/Nightshift beyond travel/reveal coordination.
- Reworking the standalone late-join experience beyond defining it as a separate flow from active travel barrier logic.

### Open Questions (if any)
- None (latest feedback resolved prior ambiguities).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Server-authoritative Lobby-to-Hub travel path (`ServerTravel`) and seamless-travel handling in PIE.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub-to-Nightshift travel trigger, run-state sync, and pending-travel notifications.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Nightshift-to-Hub travel path and authoritative return flow.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated `PendingTravelURL`, run phase, and travel-related delegate surfaces used by clients.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - `OnRep_PendingTravelURL` broadcast path used to react on clients.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Existing `PreClientTravel`, local travel flags, hub-UI cleanup, and client reaction to pending travel.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Frontend-side `PreClientTravel` behavior and UI cleanup before travel.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - LocalPlayer UI orchestration entry point for stack-based widget flow.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - Async stack push/remove pattern and primary-layout lifecycle.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Current widget stack tags (`Modal`, `GameMenu`, `GameHud`, `Frontend`), useful for loading-layer integration.
- `Config/DefaultEngine.ini` - Global map/game instance defaults; currently no explicit transition-map config present.
- `Config/DefaultGame.ini` - Cooked map list and frontend settings that shape flow.
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - Cross-travel run-state persistence pattern already used by Hub/Nightshift.
- `Source/LOD/Public/Framework/EMRAssetManager.h` - Existing async primary-asset loading entry points.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Existing runtime asset-preload hook (`PreloadRuntimeAssets`) for first-use hitch reduction.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Existing prewarm pattern (`PrewarmForNightShift`) demonstrating runtime preparation before heavy play moments.

### Existing Patterns
- Travel authority is in GameMode (`ServerTravel`), with clients reacting through replicated state and controller hooks.
- Seamless travel is already enabled in gameplay GameModes; Lobby flow includes a PIE-specific seamless-travel fallback.
- Clients already use a replicated pending-travel signal (`PendingTravelURL`) to update local behavior.
- UI is managed per-local-player through `UEMRUIManagerSubsystem` and stack tags in a primary layout.
- Runtime preloading/prewarming patterns already exist (asset manager + subsystem config + patient pool prewarm), but not yet as a centralized travel-readiness gate.
- There is no current dedicated loading/optimization widget flow for travel/startup in `Content/EmergencyRoom/UI`.

### Terminology
- `RunPhase` - Authoritative phase state (`Hub`, `InNightShift`, etc.) replicated through `AEMRNightShiftGameState`.
- `NightShiftDefinition` - Data asset containing destination hospital level and shift parameters.
- `PendingTravelURL` - Replicated URL field used as a travel signal to clients.
- `HubMap`, `LobbyMap`, `Hospital1` - Current core maps in active flow.
- `PrimaryLayout` / `WidgetStack` - CommonUI-style stack containers used for modal/menu/hud/front-end widget presentation.
- `NightShiftFlow` - Existing log prefix and conceptual flow marker used by current travel/run code.

## Technical Specs

### Affected Files
- `Source/LOD/LOD.Build.cs`
  - Add `RenderCore` to private dependencies for runtime PSO precompile progress APIs.
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorSubsystem.h` (new)
  - GameInstance subsystem contract for startup optimization, travel gate tracking, and reveal orchestration.
- `Source/LOD/Private/Subsystems/EMRTravelOrchestratorSubsystem.cpp` (new)
  - Delegate wiring (`PreLoadMapWithContext`, `PostLoadMapWithWorld`), readiness polling, preload handle ownership, and local reveal flow.
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorDeveloperSettings.h` (new)
  - Configurable soft references for loading widgets, transition map, gate thresholds, preload routes, and timeout values.
- `Source/LOD/Public/Framework/EMRTravelTypes.h` (new)
  - Shared structs/enums for travel epoch, gate state, per-client readiness report, and replicated barrier status.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h`
  - Add server RPC for client readiness report and owner-client RPC for reveal authorization/status updates.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp`
  - Implement readiness/reveal RPC handlers and bridge to travel subsystem.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h`
  - Add replicated travel barrier status snapshot for lobby route visualization and diagnostics.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp`
  - Replication and update hooks for travel barrier status.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
  - Add replicated travel barrier status snapshot for hub/nightshift routes and diagnostics.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp`
  - Replication and update hooks for travel barrier status.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp`
  - Route registration to travel subsystem and server-authoritative travel start integration.
  - Remove parallel remote `ClientTravel` behavior and keep `ServerTravel` as the only authoritative travel trigger.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
  - Integrate pre-travel barrier start and route-aware preload handoff.
  - Convert `NotifyControllersOfPendingTravel` to UI/status notification only (no remote `ClientTravel` call).
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
  - Integrate pre-travel barrier start and route-aware preload handoff for return travel.
  - Convert `NotifyControllersOfPendingTravel` to UI/status notification only (no remote `ClientTravel` call).
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
  - Add startup optimization gate query contract before opening/hosting lobby travel.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
  - Defer `OpenLevel(...Lobby...)` until travel subsystem reports startup optimization complete.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp`
  - Add helper path for travel overlay stacking and safe replacement of existing travel widgets.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp`
  - Persist startup shader optimization completion key and invalidation checks.
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h`
  - Add config fields for optimization key persistence.
- `Config/DefaultEngine.ini`
  - Configure seamless travel transition map and runtime PSO/Shader pipeline CVars.
- `Config/DefaultGame.ini`
  - Add `/Script/LOD.EMRTravelOrchestratorDeveloperSettings` section for widget class references, thresholds, and route preload data.
- `Content/EmergencyRoom/Maps/TravelTransitionMap.umap` (new asset)
  - Minimal transition map for seamless travel.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_LoadingTravel.uasset` (new asset)
  - Travel loading screen with barrier status text.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_OptimizingShaders.uasset` (new asset)
  - Startup optimization screen with shader/PSO progress.

### Data Structures

```cpp
UENUM(BlueprintType)
enum class EEMRTravelGate : uint8
{
    MapLoaded,
    StreamingReady,
    CriticalAssetsReady,
    ShaderPSOReady,
    PawnWarmupReady
};

USTRUCT(BlueprintType)
struct FEMRTravelClientReadiness
{
    GENERATED_BODY()

    UPROPERTY()
    int32 TravelEpoch = 0;

    UPROPERTY()
    bool bMapLoaded = false;

    UPROPERTY()
    bool bStreamingReady = false;

    UPROPERTY()
    bool bCriticalAssetsReady = false;

    UPROPERTY()
    bool bShaderPSOReady = false;

    UPROPERTY()
    bool bPawnWarmupReady = false;

    UPROPERTY()
    double ClientReportServerTime = 0.0;
};

USTRUCT(BlueprintType)
struct FEMRTravelBarrierStatus
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 TravelEpoch = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 ExpectedPlayers = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 ReadyPlayers = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 TimedOutPlayers = 0;

    UPROPERTY(BlueprintReadOnly)
    bool bRevealAuthorized = false;
};
```

```cpp
UCLASS()
class LOD_API UEMRTravelOrchestratorSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void BeginServerTravelBarrier(const FName SourceMap, const FName DestinationMap);
    void NotifyServerPlayerDisconnected(APlayerState* PlayerState);
    void ReportClientReadiness(APlayerState* PlayerState, const FEMRTravelClientReadiness& Readiness);

    void NotifyLocalRevealAuthorized(double RevealServerTimeSeconds);
    bool IsStartupOptimizationRequired() const;
};
```

```cpp
// AEMRPlayerState additions
UFUNCTION(Server, Reliable)
void Server_ReportTravelReadiness(const FEMRTravelClientReadiness& Readiness);

UFUNCTION(Client, Reliable)
void Client_NotifyTravelRevealAuthorized(int32 TravelEpoch, double RevealServerTimeSeconds);

UFUNCTION(Client, Reliable)
void Client_UpdateTravelBarrierStatus(const FEMRTravelBarrierStatus& Status);
```

### Implementation Steps
1. Add travel types/settings infrastructure:
   - Add `EMRTravelTypes.h`.
   - Add `UEMRTravelOrchestratorDeveloperSettings` with:
     - `TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> LoadingTravelWidgetClass`
     - `TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> OptimizingShadersWidgetClass`
     - `TSoftObjectPtr<UWorld> TransitionMap`
     - timeout + gate threshold values
     - route preload entries keyed by source/destination map names (not hardcoded routes).
2. Add `UEMRTravelOrchestratorSubsystem`:
   - Bind `FCoreUObjectDelegates::PreLoadMapWithContext` and `PostLoadMapWithWorld`.
   - Bind `GEngine->OnTravelFailure` and `OnNetworkFailure` for barrier cleanup.
   - Poll gate readiness on clients:
     - map loaded (`PostLoadMapWithWorld` reached),
     - streaming complete (`UWorldPartitionSubsystem::IsAllStreamingCompleted()` when present),
     - critical preload handle complete,
     - shader/PSO thresholds (`GShaderCompilingManager->GetNumRemainingJobs()`, `FShaderPipelineCache::NumPrecompilesRemaining()`),
     - one-frame pawn warmup complete.
3. Add startup optimization flow:
   - Persist optimization completion key in `UEMRGameUserSettings`.
   - Compute runtime key from build/version + RHI + scalability profile.
   - If invalid/missing key:
     - show `WBP_OptimizingShaders`,
     - run PSO/shader warmup loop until thresholds pass,
     - persist key and completion timestamp,
     - continue to normal flow.
   - Gate lobby entry in `UEMRLobbySessionSubsystem` until startup optimization is complete.
4. Add server/client synchronization path:
   - Add PlayerState RPCs (`Server_ReportTravelReadiness`, reveal/status client RPCs).
   - Server subsystem maintains `TravelEpoch`, expected players, ready players, timed out players.
   - Exclude disconnected players during active barrier.
   - Mark post-start joins as `late join` and exclude from active barrier.
   - On timeout, continue automatically with non-stalled players and authorize reveal.
5. Integrate GameModes:
   - `Lobby`, `Hub`, `NightShift` GameModes call subsystem `BeginServerTravelBarrier` before `ServerTravel`.
   - Keep `ServerTravel` as only travel command for connected players.
   - Remove parallel `ClientTravel` calls in `Hub/NightShift` notify methods.
6. Add replicated barrier status snapshots:
   - Extend `AEMRLobbyGameState` and `AEMRNightShiftGameState` with `FEMRTravelBarrierStatus`.
   - Update status from server subsystem for loading-widget messaging.
7. Add route-aware preloading:
   - Resolve preload entries using current + destination map names.
   - Start preload while in source map and release stale handles after route handoff.
   - Keep generic route config so future map routes require data changes, not code branches.
8. Add reveal controller behavior:
   - Keep loading overlay visible and fade black until reveal authorization.
   - Execute one warmup frame after pawn possession before fade-in.
   - Use server-time reveal scheduling (`GetServerWorldTimeSeconds`) for synchronized reveal.
9. Configure content and defaults:
   - Set `TransitionMap` in `DefaultEngine.ini`.
   - Configure PSO runtime cvars and startup mode.
   - Add settings and widget references in `DefaultGame.ini`.
10. Instrument timing:
   - Log per-gate timestamps (client + server) under a dedicated travel log category.
   - Emit route + epoch + timeout reason markers for profiling.

### WorldEvents
- `TravelBarrier.Started`
  - Publisher: authoritative GameMode before `ServerTravel`.
  - Subscriber: `UEMRTravelOrchestratorSubsystem` (server side).
  - Mutation: initializes epoch, expected players, timeout clock, status replication.
- `TravelBarrier.ClientReadinessReported`
  - Publisher: client via `AEMRPlayerState::Server_ReportTravelReadiness`.
  - Subscriber: `UEMRTravelOrchestratorSubsystem` (server side).
  - Mutation: updates readiness state and replicated barrier snapshot.
- `TravelBarrier.RevealAuthorized`
  - Publisher: `UEMRTravelOrchestratorSubsystem` (server side) when all required players ready or timed out.
  - Subscriber: owning clients via PlayerState client RPC.
  - Mutation: clients schedule synchronized fade reveal by server time.
- `TravelBarrier.PlayerDisconnected`
  - Publisher: GameMode `Logout`.
  - Subscriber: `UEMRTravelOrchestratorSubsystem` (server side).
  - Mutation: remove disconnected player from active barrier expected set.
- `TravelBarrier.LateJoinDetected`
  - Publisher: GameMode `PostLogin` during active barrier epoch.
  - Subscriber: `UEMRTravelOrchestratorSubsystem`.
  - Mutation: mark late joiner excluded from current barrier; separate join flow.
- `StartupOptimization.Completed`
  - Publisher: `UEMRTravelOrchestratorSubsystem` (local client).
  - Subscriber: local flow gate.
  - Mutation: persists optimization key and allows gameplay/lobby entry.

### Critical Constraints
- All gameplay-authoritative barrier decisions stay on server side.
- `ServerTravel` remains the single authoritative travel mechanism for connected players.
- Startup optimization UI is client-only and must not run on dedicated server worlds.
- Route preloading must be data-driven (no hardcoded special-casing of `Hospital1`).
- Late joiners must never block an already-active travel barrier epoch.
- Timeout behavior must automatically continue for non-stalled players.
- Widgets never mutate authoritative gameplay state directly.
- Any editor-exposed UPROPERTY added for this feature uses parent category `EMR`.

### Edge Cases
- Non-WorldPartition destination maps:
  - streaming gate falls back to level-streaming visibility completion checks.
- Listen server local controller:
  - must participate in local client readiness path and not bypass barrier.
- Dedicated server:
  - travel barrier authority runs, but local UI/loading widgets are skipped.
- Rapid re-travel request:
  - ignore/queue new travel requests while an epoch is active to prevent barrier overlap.
- Missing preload route entry for a new destination:
  - continue with empty preload set and log warning (not a hard fail).
- Stalled client recovers after timeout:
  - client stays in separate flow and no longer controls already-authorized reveal.
- Host migration not supported in this architecture:
  - on host loss, existing travel fails through existing session/network failure handling.

### Acceptance Criteria
- `Lobby -> Hub`, `Hub -> Nightshift`, `Nightshift -> Hub`, and future configured routes all show loading until all gates pass.
- No reveal occurs before server barrier authorization.
- Stalled client path automatically continues for other players at timeout.
- Disconnected clients are removed from barrier expected set during travel.
- Late joiners are excluded from current travel barrier and handled separately.
- First launch or invalidated key triggers startup optimization screen and blocks gameplay entry until threshold.
- Valid cache key skips startup optimization on subsequent launch.
- Per-gate travel timing logs are emitted for each epoch.

## Assumptions
- [x] `FCoreUObjectDelegates::PreLoadMapWithContext` and `PostLoadMapWithWorld` are valid runtime hooks in UE 5.7.
- [x] `UWorldPartitionSubsystem::IsAllStreamingCompleted()` is available in UE 5.7 runtime for streaming readiness checks.
- [x] `FShaderPipelineCache::NumPrecompilesRemaining()` is available in UE 5.7 runtime (`RenderCore`) and suitable for PSO gate polling.
- [x] `GShaderCompilingManager->GetNumRemainingJobs()` is available in UE 5.7 runtime for shader compile gate polling.
- [x] PlayerState owner-routed RPCs can carry travel readiness payloads and use GameState server-time for synchronized reveal scheduling.
- [ ] Existing primary layout blueprints have a stack suitable for persistent loading overlays in every relevant map flow.
- [ ] Current frontend/lobby entry path consistently routes through flow points where startup optimization gating can be applied without extra blueprint changes.
- [ ] Asset teams will maintain route preload entries as new maps are introduced.

## Rejected Approaches

### Approach: Keep `ClientTravel` + `ServerTravel` in parallel for remote clients
**Tried**: Existing Hub/NightShift pattern review.
**Failed because**: Existing Lobby travel path explicitly documents parallel `ClientTravel` as unsafe (world/net teardown risks).  
**Lesson**: Use server-authoritative `ServerTravel` only and keep client calls for status/reveal RPCs.

### Approach: Hardcode three route pairs in C++ (`Lobby/Hub/Nightshift`)
**Tried**: Requirements decomposition against current maps.
**Failed because**: User requirement explicitly extends behavior to future maps/routes.  
**Lesson**: Route preload/travel policy must be data-driven.

### Approach: Poll only map load completion before reveal
**Tried**: Existing `PostLoadMapWithWorld` handling in subsystems.
**Failed because**: Does not cover streaming, preload completion, or shader/PSO readiness; still allows visual hitch/pop-in after reveal.  
**Lesson**: Keep explicit multi-gate readiness model and server barrier.

### Approach: Duplicate readiness/reveal RPCs in both player controller classes
**Tried**: Initial controller-surface analysis (`AEMRPlayerController` + `AEMRFrontendLobbyPlayerController`).  
**Failed because**: Would duplicate protocol logic across controller types and increase drift risk.  
**Lesson**: Centralize readiness/reveal RPCs in `AEMRPlayerState` (single owner-routed path across lobby/hub/nightshift).

## Prototype Validation

### Round 1
**Tested**: Temporary GameInstance subsystem prototype that compiled calls to `PreLoadMapWithContext`, `PostLoadMapWithWorld`, `UWorldPartitionSubsystem::IsAllStreamingCompleted`, `FShaderPipelineCache::NumPrecompilesRemaining`, and `GShaderCompilingManager->GetNumRemainingJobs`.  
**Worked**: All target APIs compiled successfully in UE 5.7; delegate signatures and world partition readiness method matched expected contracts.  
**Failed**: Prototype required temporary module dependency addition (`RenderCore`) for `ShaderPipelineCache.h`.  
**Wrong Assumptions**: Assumed an engine-level helper in `UKismetRenderingLibrary` might expose PSO remaining count directly; no suitable helper exists.  
**Spec Changes**: Added explicit `RenderCore` dependency requirement and direct use of `FShaderPipelineCache` in technical plan.

### Round 2
**Tested**: Temporary prototype `APlayerState` RPCs using struct payloads + server-time reveal scheduling with `AGameStateBase::GetServerWorldTimeSeconds()`.  
**Worked**: Server/Client RPC signatures with struct payload compiled correctly, and server-time access from PlayerState context compiled cleanly.  
**Failed**: None in the prototype scope.  
**Wrong Assumptions**: None identified in this round.  
**Spec Changes**: Confirmed and locked PlayerState-centered readiness/reveal protocol; added explicit lobby-session gate integration for startup optimization.

## Changelog
- `v0.1` (Architect Round 1)
  - Added full technical architecture, data model, implementation steps, constraints, edge cases, assumptions, rejected approaches, and prototype validation.
- `v0.2` (Architect Round 2)
  - Validated PlayerState RPC protocol + server-time reveal scheduling by compile prototype, and refined startup optimization integration at lobby-session entry point.
