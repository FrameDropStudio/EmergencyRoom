# Feature: lyra-loadingscreen

## Status: APPROVED

## Requirements

### Problem
Players currently experience inconsistent loading behavior across startup, frontend transitions, session join, and map travel. This leads to hitchy timing, flicker, and loading screens that may dismiss before the destination is actually ready.

### What the Player Can Do
The player sees one unified loading behavior from startup through frontend, session join, and gameplay travel transitions.
The loading screen stays visible until the destination flow is truly ready, then exits cleanly.
The player does not see loading-reason text.
The player gets Lyra-style behavior for local-player readiness rules, including split-screen handling parity.

### Acceptance Criteria
- Startup flow uses the unified loading lifecycle until first playable frontend state is ready.
- Frontend transitions, session-join transitions, and map travel transitions all use the same loading lifecycle policy.
- Loading-reason text is removed from player-facing UI/flow.
- Split-screen behavior matches Lyra’s policy (do not dismiss until all required local controllers are present).
- Loading visibility does not bounce during a single transition.
- Loading hides only when safe interaction can resume in the destination state.
- Progress indicator policy matches Lyra:
  Lyra’s loading pipeline does not expose deterministic loading progress data in C++, so EMR does not add a progress bar/percent indicator for this feature.
- The implementation adapts Lyra’s architecture pattern to EmergencyRoom’s existing systems (not a blind copy).

### Out of Scope
- Visual redesign/branding refresh of loading UI.
- Broad performance work unrelated to loading lifecycle/timing.
- Unrelated gameplay/session architecture refactors.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Subsystems/EMRLoadingScreenSubsystem.h` - current custom loading subsystem interface and tick lifecycle.
- `Source/LOD/Private/Subsystems/EMRLoadingScreenSubsystem.cpp` - current loading decision logic, hold timing, viewport control, and show/hide ownership.
- `Source/LOD/Private/UI/Frontend/EMRLoadingScreenSettings.h` - loading screen settings currently used in EMR.
- `Source/LOD/Private/UI/Frontend/EMRLoadingScreenSettings.cpp` - widget class loading path.
- `Config/DefaultGame.ini` - EMR loading settings currently bound.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - host/join/frontend transition paths and post-load map handling.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - invite-code join/travel success/failure lifecycle.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - frontend controller `PreClientTravel` cleanup behavior.
- `K:/GameDev/LyraStarterGame/Plugins/CommonLoadingScreen/Source/CommonLoadingScreen/Public/LoadingScreenManager.h` - Lyra loading manager contract.
- `K:/GameDev/LyraStarterGame/Plugins/CommonLoadingScreen/Source/CommonLoadingScreen/Private/LoadingScreenManager.cpp` - Lyra lifecycle logic, split-screen handling, input blocking, and timing policy.
- `K:/GameDev/LyraStarterGame/Plugins/CommonLoadingScreen/Source/CommonLoadingScreen/Public/LoadingProcessInterface.h` - Lyra loading-condition abstraction.
- `K:/GameDev/LyraStarterGame/Source/LyraGame/GameModes/LyraExperienceManagerComponent.cpp` - gameplay loading condition provider.
- `K:/GameDev/LyraStarterGame/Source/LyraGame/UI/Frontend/LyraFrontendStateComponent.cpp` - frontend loading condition provider.
- `K:/GameDev/LyraStarterGame/Config/DefaultGame.ini` - Lyra loading screen settings wiring.

### Existing Patterns
- EMR currently centralizes loading logic in one ticked subsystem with direct widget ownership.
- EMR startup/frontend/join/travel readiness is split across multiple systems with separate callbacks.
- Lyra uses a central manager + distributed loading processors (`ILoadingProcessInterface`) to decide loading visibility.
- Lyra enforces stricter local-player readiness rules for split-screen before dismissing loading.
- Lyra loading flow is reason-driven internally; reason text can remain debug-only and not player-facing.

### Terminology
- `Startup flow`: boot path before frontend is interactable.
- `Frontend flow`: menu/lobby transitions outside core gameplay.
- `Session-join flow`: join/search/connect travel path.
- `Travel flow`: map/world transition path.
- `Loading processor`: object that can assert “keep loading visible.”

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interfaces/EMRLoadingProcessInterface.h`
- `Source/LOD/Private/Interfaces/EMRLoadingProcessInterface.cpp`
- `Source/LOD/Public/Subsystems/EMRLoadingScreenSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLoadingScreenSubsystem.cpp`
- `Source/LOD/Private/UI/Frontend/EMRLoadingScreenSettings.h`
- `Source/LOD/Private/UI/Frontend/EMRLoadingScreenSettings.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp`
- `Config/DefaultGame.ini`

### Data Structures
```cpp
// Source/LOD/Public/Interfaces/EMRLoadingProcessInterface.h
UINTERFACE(BlueprintType)
class LOD_API UEMRLoadingProcessInterface : public UInterface
{
	GENERATED_BODY()
};

class LOD_API IEMRLoadingProcessInterface
{
	GENERATED_BODY()

public:
	static bool ShouldShowLoadingScreen(UObject* TestObject, FString& OutReason);

	virtual bool ShouldShowLoadingScreen(FString& OutReason) const
	{
		return false;
	}
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRLoadingScreenSubsystem.h
UCLASS()
class LOD_API UEMRLoadingScreenSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;

	void RegisterLoadingProcessor(UObject* InLoadingProcessor);
	void UnregisterLoadingProcessor(UObject* InLoadingProcessor);

	UFUNCTION(BlueprintPure, Category = "EMR|Loading")
	FString GetDebugReasonForLoadingScreen() const { return DebugReasonForShowingOrHidingLoadingScreen; }

private:
	void OnMapPreloaded(const FWorldContext& WorldContext, const FString& MapName);
	void OnMapPostLoaded(UWorld* LoadedWorld);

	void TryUpdateLoadingScreen();
	bool IsPreloadScreenActive() const;
	bool ShouldShowLoadingScreen();
	bool CheckTheNeedToShowLoadingScreen();

	void TryDisplayLoadingScreenIfNone();
	void TryRemoveLoadingScreen();
	void NotifyLoadingScreenVisibilityChanged(bool bIsVisible);
	void StartBlockingInput();
	void StopBlockingInput();
	void ChangePerformanceSettings(bool bEnableLoadingScreen);

private:
	bool bIsCurrentlyLoadingMap = false;
	bool bIsLoadingVisible = false;
	float HoldLoadingScreenStartUpTime = -1.f;
	FString DebugReasonForShowingOrHidingLoadingScreen;
	TArray<TWeakObjectPtr<UObject>> ExternalLoadingProcessors;
	TSharedPtr<SWidget> CachedCreatedLoadingScreenWidget;
	TSharedPtr<IInputProcessor> InputPreProcessor;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
UCLASS(Config = Game)
class LOD_API UEMRLobbySessionSubsystem : public UGameInstanceSubsystem, public IEMRLoadingProcessInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldShowLoadingScreen(FString& OutReason) const override;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h
UCLASS(Config = Game)
class LOD_API UEMRLobbyInviteCodeSubsystem : public UGameInstanceSubsystem, public IEMRLoadingProcessInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldShowLoadingScreen(FString& OutReason) const override;
};
```

### Implementation Steps
1. Introduce Lyra-style loading process contract.
   - Add `IEMRLoadingProcessInterface` with static helper that safely queries objects/components for loading intent.
   - Keep this contract local to EMR module; do not depend on Lyra plugin code.
2. Refactor `UEMRLoadingScreenSubsystem` into a central loading decision manager.
   - Replace reason-`FText` driven checks with a Lyra-style decision tree:
     - `PreLoadMap/PostLoadMap` state
     - null world context / null world / null GameState
     - `TravelURL`, `PendingNetGame`, `IsInSeamlessTravel`, `!HasBegunPlay`
     - registered processors, GameState+components, PlayerController+components
   - Implement split-screen parity with Lyra:
     - in split-screen, require all local player controllers
     - non-split-screen requires at least one local player controller
3. Remove player-facing loading reason behavior.
   - Stop broadcasting localized loading reason text to UI.
   - Retain debug reason string (`FString`) for logs/debug display only.
4. Add loading input and performance guards in subsystem (Lyra-adapted).
   - Add `IInputProcessor` blocker while loading is visible.
   - Set shader pipeline cache batch mode (`Fast` on show, `Background` on hide).
   - Toggle `bDisableWorldRendering` and `AWorldSettings::bHighPriorityLoadingLocal`.
   - Suspend/resume `FGameThreadHitchHeartBeat` while loading is shown/hidden.
5. Register frontend/session processors into loading manager.
   - `UEMRLobbySessionSubsystem`:
     - register in `Initialize`, unregister in `Deinitialize`
     - `ShouldShowLoadingScreen` returns true for creating/joining and pending frontend/lobby-travel presentation windows.
   - `UEMRLobbyInviteCodeSubsystem`:
     - register in `Initialize`, unregister in `Deinitialize`
     - `ShouldShowLoadingScreen` returns true for searching/joining/destroy-before-join/awaiting join travel.
6. Settings alignment and config migration.
   - Keep `EMRLoadingScreenSettings` entry point but align naming/behavior with Lyra semantics (additional hold seconds, editor behavior toggles).
   - Update `DefaultGame.ini` with migrated setting names/defaults while preserving existing assigned loading widget class.
7. Startup/frontend/session-join coverage validation.
   - Startup: covered by world/game-state/local-controller readiness checks.
   - Frontend and return-to-frontend: covered by lobby session processor states.
   - Session join by invite code: covered by invite subsystem processor states.
   - Travel: covered by preload delegates + travel URL + pending net game + seamless travel checks.

### WorldEvents
- No new gameplay authority events are introduced.
- The loading feature remains presentation/control-plane only on local clients.
- No replicated gameplay state mutation is performed by loading UI.

### Critical Constraints
- No authoritative gameplay state may be mutated from loading widgets or loading processors.
- Server-authoritative travel/session behavior must remain in existing GameMode/Session subsystems.
- Loading checks must remain non-blocking and safe when world, game state, or player controllers are temporarily null.
- Split-screen dismissal behavior must match Lyra policy.
- Player-facing loading reason text must not be displayed after this refactor.

### Edge Cases
- PIE/editor with `bShowLoadingScreenInEditor=false`: loading should stay disabled in editor sessions.
- Initial startup frames with null world context/world/game state should still show loading.
- Join failure/travel failure path in invite flow must release loading correctly.
- Non-split-screen with no local controller should keep loading visible until first controller appears.
- Split-screen with one missing local controller should keep loading visible.
- External processor UObject destruction during travel must not crash (weak pointer cleanup).

### Acceptance Criteria
- Startup, frontend, session-join, and travel all participate in one consistent loading lifecycle.
- Loading no longer depends on localized reason text for player-facing UI.
- Split-screen and non-split-screen local controller gating matches Lyra behavior.
- Invite-join and lobby session intermediate async states can hold loading without ad-hoc widget pushes.
- Input blocking and loading-performance toggles activate while loading is visible and release when hidden.
- No compile regressions in `LOD` module after introducing processor interface and subsystem hooks.

## Assumptions
- [x] A local `IEMRLoadingProcessInterface` can be added and used across `UGameInstanceSubsystem` implementations without module-boundary issues (validated by prototype round 1 compile).
- [x] `UEMRLoadingScreenSubsystem` can safely register/unregister external processor `UObject` references and query them each tick (validated by prototype round 1 compile).
- [x] `FShaderPipelineCache`, `FThreadHeartBeat`, `FGameThreadHitchHeartBeat`, and Slate `IInputProcessor` APIs are available and compile-safe in this module on UE 5.7 (validated by prototype round 2 compile).
- [ ] Existing loading widget assets do not require `OnLoadingReasonUpdated` text bindings to function correctly after player-facing reason removal.
- [ ] Input preprocessor usage in loading flow will not conflict with existing CommonUI routing in all target maps/modes.
- [ ] Heartbeat/shader batch mode/loading-priority toggles have no platform-specific side effects in shipping builds.

## Rejected Approaches

### Approach: Enable Lyra `CommonLoadingScreen` plugin directly in this project
**Tried**: Evaluate direct adoption of Lyra plugin/module in `Moba.uproject`.  
**Failed because**: Plugin is not currently integrated in this repo, and direct dependency import adds avoidable migration/cook risk for this feature scope.  
**Lesson**: Mirror Lyra architecture patterns in EMR-native code rather than importing Lyra plugin stack.

### Approach: Keep current minimal checks + increase hold timer
**Tried**: Consider tuning only `HoldLoadingScreenExtraSeconds`.  
**Failed because**: It does not solve startup/frontend/session-join readiness gaps or split-screen parity and can still flicker in async join/travel flows.  
**Lesson**: Decision logic must be state-aware across all loading flows, not just time-based.

### Approach: Add a fake progress bar to mimic loading advancement
**Tried**: Consider adding synthetic progress for UX parity.  
**Failed because**: Lyra loading manager does not expose deterministic load progress, and fabricated progress violates requested Lyra parity.  
**Lesson**: Follow Lyra behavior; no progress indicator unless real deterministic source exists.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype adding `IEMRLoadingProcessInterface`, processor registration in loading subsystem, split-screen gating checks, and lobby/invite subsystem processor hooks.  
**Worked**: Targeted compile succeeded for modified files (`EMRLoadingScreenSubsystem.cpp`, `EMRLobbySessionSubsystem.cpp`, `EMRLobbyInviteCodeSubsystem.cpp`, plus new interface file).  
**Failed**: Runtime behavior and UI asset interactions were not validated in-editor during this prototype round.  
**Wrong Assumptions**: None invalidated during compile validation.  
**Spec Changes**: Promoted processor registration in lobby/invite subsystems and split-screen parity checks from optional to required implementation.

### Round 2
**Tested**: Temporary prototype in `EMRLoadingScreenSubsystem.cpp` using Lyra-style loading controls (`IInputProcessor` register/unregister, `FShaderPipelineCache::SetBatchMode`, `FThreadHeartBeat` duration multiplier, `FGameThreadHitchHeartBeat` suspend/resume).  
**Worked**: Targeted compile succeeded for `EMRLoadingScreenSubsystem.cpp` with these API calls on UE 5.7.  
**Failed**: No runtime latency/input validation was performed in PIE or packaged build.  
**Wrong Assumptions**: None invalidated at compile stage; runtime interaction with existing CommonUI remains to validate during implementation.  
**Spec Changes**: Kept input/performance guard step as required (not optional) and marked API-availability assumption as validated.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.3` - Refined Technical Specs after pass 2 and added Prototype Validation Round 2 for Lyra-style input/performance API compatibility.
- `v0.2-note` - `specs/README.md` is missing in the repository; spec structure follows existing in-repo conventions.
