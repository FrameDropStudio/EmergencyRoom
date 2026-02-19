# Feature: refactor-loading

## Status: APPROVED

## Requirements

### Problem
Players currently get a loading flow that feels complex and unreliable, with extra technical loading states that should not be part of the player experience.

### What the Player Can Do
When map travel starts, the player sees one simple loading screen.
The player sees only a progress bar that moves to reflect approximate loading advancement.
The player does not see any separate shader-optimization screen or technical shader/PSO status messages.
When loading is finished, the loading screen disappears and play continues normally.

### Acceptance Criteria
- Only one loading UI is used for travel flow.
- The loading UI shown during travel contains only a progress bar.
- The progress bar updates to represent approximate loading progression.
- The loading widget is shown through the transition map Level Blueprint flow, not manually pushed by travel C++ logic.
- Shader optimization gating is removed from travel/host flow decisions.
- Shader optimization itself is not removed as an engine/runtime process.
- Travel works in standalone and multiplayer without the removed gating behavior.

### Out of Scope
- Rebuilding the entire travel architecture beyond this simplification.
- Adding new loading-screen features other than the single progress bar.
- Removing shader optimization systems globally.

### Open Questions (if any)
- None currently.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRTravelOrchestratorSubsystem.cpp` - contains startup optimization gating, shader/PSO readiness gate checks, and manual loading widget push/remove logic.
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorSubsystem.h` - declares startup optimization and local gate state fields/APIs.
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorDeveloperSettings.h` - contains travel UI class refs and shader/PSO threshold settings tied to gating.
- `Source/LOD/Private/UI/Frontend/Screens/EMRLoadingTravelWidget.cpp` - current loading travel widget behavior and progress computation from barrier status.
- `Source/LOD/Public/UI/Frontend/Screens/EMRLoadingTravelWidget.h` - declares multiple text bindings that should be stripped to progress-bar-only UI contract.
- `Source/LOD/Private/UI/Frontend/Screens/EMROptimizingShadersWidget.cpp` - dedicated optimization widget currently tied to startup gating UX.
- `Source/LOD/Public/UI/Frontend/Screens/EMROptimizingShadersWidget.h` - optimization widget declaration.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - host flow currently waits for startup optimization completion.
- `Config/DefaultGame.ini` - travel widget and optimizing widget class settings, plus transition map setting.
- `Source/LOD/Public/Framework/EMRTravelTypes.h` - includes readiness fields currently incorporating shader/PSO readiness in full-readiness evaluation.

### Existing Patterns
- Travel orchestrator publishes barrier status to replicated game state/player state paths.
- Loading widget reads barrier status from game state and fallback subsystem.
- Subsystem currently controls loading widget lifecycle (modal stack or viewport fallback), which conflicts with transition map Level Blueprint ownership.
- Startup optimization completion event is used to gate lobby hosting.

### Terminology
- `Travel barrier`: readiness synchronization before reveal.
- `Reveal authorized`: point when clients may complete reveal.
- `Travel epoch`: identifier for one travel cycle.
- `Transition map`: intermediate map loaded during server travel where loading UI can be displayed.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRTravelTypes.h`
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRTravelOrchestratorSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRTravelOrchestratorDeveloperSettings.h`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
- `Source/LOD/Public/UI/Frontend/Screens/EMRLoadingTravelWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/EMRLoadingTravelWidget.cpp`
- `Config/DefaultGame.ini`

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRTravelTypes.h
USTRUCT(BlueprintType)
struct FEMRTravelClientReadiness
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    int32 TravelEpoch = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    bool bMapLoaded = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    bool bStreamingReady = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    bool bCriticalAssetsReady = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    bool bPawnWarmupReady = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Travel")
    double ClientReportServerTime = 0.0;

    bool IsFullyReady() const
    {
        return bMapLoaded && bStreamingReady && bCriticalAssetsReady && bPawnWarmupReady;
    }
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRTravelOrchestratorSubsystem.h
class LOD_API UEMRTravelOrchestratorSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void BeginServerTravelBarrier(FName SourceMap, FName DestinationMap);
    void HandleServerPlayerLogin(APlayerState* PlayerState);
    void NotifyServerPlayerDisconnected(APlayerState* PlayerState);
    void ReportClientReadiness(APlayerState* PlayerState, const FEMRTravelClientReadiness& Readiness);

    void NotifyLocalRevealAuthorized(int32 TravelEpoch, double RevealServerTimeSeconds);
    void NotifyLocalBarrierStatus(const FEMRTravelBarrierStatus& Status);
    const FEMRTravelBarrierStatus& GetLocalBarrierStatus() const { return LocalBarrierStatus; }

private:
    struct FLocalTravelState
    {
        bool bTravelInProgress = false;
        bool bMapLoaded = false;
        bool bStreamingReady = false;
        bool bCriticalAssetsReady = false;
        bool bPawnWarmupReady = false;
        bool bReadinessReported = false;
        bool bRevealAuthorized = false;
        bool bFadeToBlackIssued = false;
        bool bFadeInIssued = false;
        int32 TravelEpoch = 0;
        double RevealServerTimeSeconds = 0.0;
        double PawnWarmupStartSeconds = 0.0;
        FName SourceMap = NAME_None;
        FName DestinationMap = NAME_None;
        TSharedPtr<FStreamableHandle> ActiveTravelPreloadHandle;
    };
};
```

```cpp
// Source/LOD/Public/UI/Frontend/Screens/EMRLoadingTravelWidget.h
UCLASS(BlueprintType)
class LOD_API UEMRLoadingTravelWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Travel")
    float GetBarrierProgress01() const { return BarrierProgress01; }

private:
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> ProgressBar_Barrier = nullptr;
};
```

### Implementation Steps
1. Remove shader-gating from readiness model.
   - Remove `ShaderPSOReady` from `EEMRTravelGate` and `FEMRTravelClientReadiness`.
   - Update `FEMRTravelClientReadiness::IsFullyReady()` to exclude shader/PSO.
2. Simplify `UEMRTravelOrchestratorSubsystem` to travel-barrier orchestration only.
   - Remove startup optimization state/APIs/delegate (`IsStartupOptimizationRequired`, `EnsureStartupOptimizationStarted`, `TickStartupOptimization`, `CompleteStartupOptimization`, related members).
   - Keep `ApplyRuntimeShaderPSOCVars()` so runtime shader/PSO optimization can still run engine-side.
   - Remove shader/PSO gate checks from client travel gate evaluation and readiness reporting.
3. Stop subsystem-owned loading widget lifecycle.
   - Remove `PushLoadingWidget`/`RemoveActiveLoadingWidget` usage from travel flow (`StartLocalTravel`, travel ticks, reset/reveal paths).
   - Keep travel fade and hidden-pawn behavior unchanged.
4. Remove lobby host startup gating dependency.
   - In `UEMRLobbySessionSubsystem`, remove wait-for-startup-optimization path (`bPendingHostUntilStartupOptimization`, callback wiring, and deferred host branch).
5. Reduce loading widget to progress-bar-only behavior.
   - In `UEMRLoadingTravelWidget`, remove text widget bindings/format strings/status text writes.
   - Keep progress computation from barrier status (`Ready + TimedOut` over `ExpectedPlayers`, clamped, forced to `1.0` on reveal authorized).
6. Remove optimizing-shaders feature from runtime flow.
   - Remove all callsites that push/use `OptimizingShadersWidgetClass`.
   - Remove startup/travel shader threshold-based gating settings that are no longer read.
   - Remove `OptimizingShadersWidgetClass` from travel developer settings and `DefaultGame.ini`.
   - Keep `UEMROptimizingShadersWidget` class files temporarily for asset compatibility; they become unused and can be removed in a follow-up cleanup once no assets depend on the native parent class.
7. Transition map ownership.
   - Loading widget show/hide is owned by TransitionMap Level Blueprint (`Add to Viewport` flow), not by orchestrator C++.
   - C++ remains data source only (barrier status + progress).

### WorldEvents
- No new world events are introduced.
- Existing server-authoritative barrier publication remains unchanged:
  - `UEMRTravelOrchestratorSubsystem::PublishBarrierStatus()` updates server snapshot.
  - Snapshot continues to replicate via `AEMRLobbyGameState` / `AEMRNightShiftGameState` and player-state RPC path.
- UI does not mutate authority state; it only reads replicated barrier status/progress.

### Critical Constraints
- Server remains authoritative for travel barrier state transitions.
- Removing shader optimization gating must not disable engine shader/PSO runtime systems.
- Travel widget must not be pushed from C++; transition map controls presentation.
- `UEMRLoadingTravelWidget` must remain safe when no GameState is available (fallback to subsystem status).
- No direct gameplay mutations from widget code.

### Edge Cases
- Standalone travel: reveal still auto-authorizes when all remaining gates are ready.
- Multiplayer late join/disconnect logic in barrier remains unchanged.
- Transition map blueprint missing widget spawn: no loading UI appears; travel still proceeds.
- Expected players equals zero: progress remains `0` until reveal authorization flips to complete.
- Existing `WBP_CAW_LoadingTravel` with removed text bindings must tolerate missing bound properties.

### Acceptance Criteria
- Travel readiness no longer depends on shader/PSO gate values.
- Hosting lobby session no longer waits on startup optimization completion.
- No orchestrator-driven loading widget push/remove occurs during travel.
- No optimizing-shaders screen appears in startup/travel flow.
- Loading travel UI updates only a progress bar and still reaches completion on reveal authorization.
- Travel barrier and reveal flow continue to work in standalone and multiplayer.

## Assumptions
- [x] Removing startup optimization gating and host gating is compile-safe with current subsystem call graph (validated by prototype round 1 build).
- [x] Setting `FEMRTravelClientReadiness` shader readiness to constant-true during migration is compile-safe and supports gate-removal rollout (validated by prototype round 1 build).
- [x] Removing orchestrator widget push/remove usage and reducing loading widget C++ to progress-only is compile-safe (validated by prototype round 2 build).
- [ ] Transition map Level Blueprint will be updated to instantiate and remove `WBP_CAW_LoadingTravel` at the correct moments.
- [ ] Optional future deletion of `EMROptimizingShadersWidget` C++ files requires confirming no required assets still depend on that native parent class.
- [ ] Removing travel settings properties from `UEMRTravelOrchestratorDeveloperSettings` is safe for existing config migration.

## Rejected Approaches

### Approach: Keep shader fields but continue evaluating them in `IsFullyReady()`
**Tried**: Preserve full existing gate checks and only hide UI.  
**Failed because**: This keeps the same travel/host blocking behavior that the feature explicitly removes.  
**Lesson**: Gating removal must happen in readiness logic, not only in presentation.

### Approach: Keep orchestrator auto-push and also add transition-map widget
**Tried**: Dual ownership where C++ still pushes/removes while transition map also adds widget.  
**Failed because**: Leads to duplicated ownership and increased chance of stacking/race behavior.  
**Lesson**: One owner for widget lifecycle is required; transition map should own view presentation.

### Approach: Delete `UEMROptimizingShadersWidget` class immediately in same refactor
**Tried**: Remove all shader-optimization widget code/assets in one pass.  
**Failed because**: Native parent-class deletion can break dependent assets during content load/cook unless all references are audited/migrated first.  
**Lesson**: Remove runtime usage now, then do explicit asset audit before hard deletion.

## Prototype Validation

### Round 1
**Tested**: Temporary C++ prototype disabling startup/shader gating in `EMRTravelOrchestratorSubsystem` and removing host wait gating in `EMRLobbySessionSubsystem`.  
**Worked**: Targeted Rider build succeeded for `EMRTravelOrchestratorSubsystem.cpp` and `EMRLobbySessionSubsystem.cpp`.  
**Failed**: Runtime gameplay behavior was not validated in this prototype pass.  
**Wrong Assumptions**: None invalidated in compile validation.  
**Spec Changes**: Promoted full removal of startup/shader gating and host wait dependency from optional to required implementation steps.

### Round 2
**Tested**: Temporary C++ prototype removing orchestrator-owned loading widget push/remove callsites and reducing `EMRLoadingTravelWidget` implementation to progress-bar-only UI updates.  
**Worked**: Targeted Rider build succeeded for `EMRTravelOrchestratorSubsystem.cpp`, `EMRLoadingTravelWidget.h`, and `EMRLoadingTravelWidget.cpp`.  
**Failed**: Transition-map Level Blueprint ownership cannot be validated in C++ compile-only prototype.  
**Wrong Assumptions**: Initial assumption that immediate class deletion of `EMROptimizingShadersWidget` is risk-free was invalidated; asset compatibility audit is needed first.  
**Spec Changes**: Updated plan to remove runtime usage now and defer native class deletion to follow-up cleanup after asset audit.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.3` - Refined Technical Specs after Round 2 prototype (progress-only widget + transition-map ownership compile validation) and adjusted optimizing-widget cleanup strategy.
- `v0.2-note` - `specs/README.md` is missing in the repository; spec structure follows existing in-repo conventions.
