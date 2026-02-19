# Feature: Fix game flow

## Status: APPROVED

## Requirements

### Problem
When players leave an active session and start another one without restarting the game, stale gameplay flow state can carry over into the next session. This breaks expected start conditions in Hub (incorrect starting state/animation/watch behavior).

### What the Player Can Do
- A player can leave to main menu and start a new session in the same game launch with clean session progression.
- The player who used “Return to Main Menu” always gets a fresh session progression state on their next session.
- If the host leaves and that forces connected clients to leave, those clients also get fresh session progression on their next session.
- Players enter Hub in correct initial state (expected spawn/animation/equipment/interaction state).
- Players do not get NightShift-only watch behavior in Hub before NightShift actually starts.

### Acceptance Criteria
- `Main Menu -> Lobby -> Hub -> Return to Main Menu -> Lobby -> Hub` yields clean progression for the player who returned.
- If host return causes client disconnect/return, those clients also re-enter with clean progression.
- Hub entry state is correct after re-entry (no stale animation/pose/equipment/watch state from previous session).
- Previous session progression values do not leak into the new session.
- Telemetry is kept only as needed for file save; once saved, it is not retained as active carry-over gameplay/session state.
- Temporary detailed warning logs are present with a consistent prefix across all new diagnostics to trace leave/restart flow.

### Out of Scope
- Redesigning menu/lobby/hub UX.
- Changing NightShift balance or gameplay rules.
- Permanent logging/monitoring overhaul beyond temporary diagnostics for this issue.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Main-menu button path that initiates return flow.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Return flow control, telemetry-before-leave logic, and travel cleanup.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Session destruction + frontend travel behavior for leave flow.
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - Persistent run/session progression cache API.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - Cache/restore/reset behavior likely responsible for stale progression carry-over.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub begin-play restore/new-run decision point.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - NightShift to Hub progression sync and travel logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Watch and player-state gating tied to run phase.

### Existing Patterns
- Leave flow is centralized: game menu -> player controller -> lobby session subsystem.
- Run progression survives map travel via game-instance subsystem and is reapplied in GameMode begin-play.
- Player watch behavior is phase-gated, so stale phase restoration can surface as visual/gameplay state leakage.
- Existing logs already use flow tags; temporary deep diagnostics can follow the same style with one unified prefix.

### Terminology
- `Return to Main Menu`: in-game leave action.
- `Run/session progression`: cycle/nightshift/quota/phase-related state that drives gameplay flow.
- `Hub`: pre-nightshift phase.
- `NightShift`: active gameplay phase.

### Additional Discovered Files
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Existing pattern for registering `OnNetworkFailure` / `OnTravelFailure` delegates in a `GameInstanceSubsystem`.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Concrete lifecycle pattern for binding/unbinding engine-level failure delegates.
- `Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h` - Telemetry runtime cache surface currently lacks explicit reset API.
- `Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp` - In-memory dedupe/session numbering cache persists for process lifetime unless explicitly reset.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h`
- `Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
UCLASS(Config = Game)
class LOD_API UEMRLobbySessionSubsystem : public UGameInstanceSubsystem, public IEMRLoadingProcessInterface
{
    GENERATED_BODY()
private:
    void ResetLocalSessionFlowState(const TCHAR* Context);
    void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
    void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);

    FDelegateHandle NetworkFailureHandle;
    FDelegateHandle TravelFailureHandle;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h
UCLASS()
class LOD_API UEMRGameplayTelemetrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    void ResetRuntimeState();
};
```

### Implementation Steps
1. Add local telemetry runtime reset API.
- Implement `UEMRGameplayTelemetrySubsystem::ResetRuntimeState()`.
- Clear in-memory dedupe/runtime session cache only (`WrittenRecordIds`, `CachedSessionGameNumber`, `bSessionGameNumberInitialized`, `ActiveTelemetryCsvPath`).
- Do not modify already-written CSV file content.
- Emit temporary warning diagnostics with a shared prefix.

2. Add local session-flow reset helper in lobby session subsystem.
- Implement `UEMRLobbySessionSubsystem::ResetLocalSessionFlowState(const TCHAR* Context)`.
- Reset `UEMRRunProgressionSubsystem` via `ResetCachedState()` if available.
- Reset `UEMRGameplayTelemetrySubsystem` via new `ResetRuntimeState()` if available.
- Log one entry-point warning and subsystem-specific reset warnings using one common prefix.

3. Wire explicit “Return to Main Menu” path to reset local flow state.
- In `UEMRLobbySessionSubsystem::ReturnToFrontend`, call `ResetLocalSessionFlowState("ReturnToFrontend")` before session-destroy/travel branching.
- Keep existing session teardown/travel flow unchanged after reset.
- This ensures only the invoking local process is reset for direct button usage.

4. Add forced-leave reset safety for host-driven client exits.
- In `UEMRLobbySessionSubsystem::Initialize`, register `GEngine->OnNetworkFailure()` and `GEngine->OnTravelFailure()` delegates.
- In `Deinitialize`, remove both delegates.
- In handlers, when local state indicates an active/tearing-down session (`Joined` or `Hosting` or `bPendingReturnToFrontend`), call `ResetLocalSessionFlowState(...)`.
- Emit temporary warning diagnostics with the same prefix and include failure type/error.

5. Add frontend-map fallback reset in post-load map callback.
- In `UEMRLobbySessionSubsystem::HandlePostLoadMap`, detect when frontend map is loaded while local session state still indicates active/teardown runtime (`Joined` / `Hosting` / pending return).
- Trigger `ResetLocalSessionFlowState(...)` and normalize local lobby state to `Idle`.
- This provides a second safety path when OSS/network stacks do not emit expected failure callbacks on host-driven disconnect.

6. Temporary diagnostics conventions.
- New diagnostics for this feature use warning-level logs only.
- Every new diagnostics line begins with one common prefix (for example `[TempFlowReset]`).
- Keep diagnostics localized to reset and failure-handling paths so they are removable once issue is validated.

### WorldEvents
- No new gameplay-authoritative world events are introduced.
- Existing signal flow remains:
  - Publisher: `UEMRGameplayMenuWidget` / `AEMRPlayerController`
  - Signal: return-to-frontend request
  - Subscriber: `UEMRLobbySessionSubsystem`
- Added non-gameplay engine delegate subscriptions:
  - Publisher: `GEngine`
  - Signal: `OnNetworkFailure`, `OnTravelFailure`
  - Subscriber: `UEMRLobbySessionSubsystem`
- State mutations remain local-process subsystem cache resets:
  - `UEMRRunProgressionSubsystem::ResetCachedState()`
  - `UEMRGameplayTelemetrySubsystem::ResetRuntimeState()`

### Critical Constraints
- Reset scope must be local-process only; do not mutate remote gameplay state directly from UI/session subsystem.
- Do not reset progression during normal Hub <-> NightShift travel; reset only on leave-to-frontend and forced leave failure paths.
- Keep existing session destruction/travel sequencing intact.
- All temporary diagnostics added for this feature must be warning-level and share one exact prefix string.
- Preserve file-based telemetry output; only in-memory telemetry runtime cache may be reset.

### Edge Cases
- Return-to-frontend with no active online session: local reset still executes, then frontend travel proceeds.
- Session destroy completion fails or is delayed: local reset already happened, preventing stale state restore on next run.
- Host leaves and clients are dropped by network failure: failure callbacks should reset local caches on clients.
- Host leaves and clients return to frontend without explicit failure callbacks: post-load-map frontend fallback still resets local caches.
- Network/travel failures unrelated to active gameplay session: handlers should ignore unless local lobby session state indicates active/teardown context.
- Telemetry write fail path fallback remains unchanged; runtime reset must not suppress future write attempts.

### Acceptance Criteria
- `ReturnToFrontend` path always resets local run progression cache before leaving current session.
- Starting a new session after return does not restore stale previous-session run phase/cycle/nightshift values.
- Host-triggered client disconnect/return path executes local cache reset via failure handlers.
- Temporary warning logs with one common prefix are emitted for reset entry and failure-triggered resets.
- No regressions to normal Hub <-> NightShift progression continuity during in-run map travels.

## Assumptions
- [x] `UEMRRunProgressionSubsystem::ResetCachedState()` is safe to call from lobby/session layer in local process context.
- [x] Existing `UEMRLobbyInviteCodeSubsystem` engine-failure delegate pattern is reusable for `UEMRLobbySessionSubsystem`.
- [x] Telemetry persistence is file-backed; clearing telemetry subsystem runtime cache does not erase already written telemetry rows.
- [x] Frontend-map detection in `HandlePostLoadMap` can reliably compare current map short name against configured frontend map name in this subsystem context.
- [ ] In all targeted OSS/network setups, host-driven client leave will trigger `OnNetworkFailure` or `OnTravelFailure` reliably.
- [ ] Resetting telemetry runtime session counters between sessions remains acceptable for analytics interpretation.

## Rejected Approaches

### Approach: Reset progression opportunistically in Hub/NightShift GameMode begin-play
**Tried**: Considered clearing progression cache during map begin-play when mismatch is detected.  
**Failed because**: It risks breaking legitimate in-run restore behavior between Hub and NightShift, where cache restore is required.  
**Lesson**: Reset must be tied to explicit leave semantics, not generalized map startup.

### Approach: Broadcast explicit host RPC to reset all clients before session destroy
**Tried**: Considered host-driven multicast/client RPC reset before destroying session.  
**Failed because**: Disconnect timing and teardown order make RPC delivery unreliable exactly in the failure window we need to cover.  
**Lesson**: Local failure callbacks are a more robust client-side safety net for forced exits.

### Approach: Keep telemetry runtime cache untouched across returns
**Tried**: Considered leaving telemetry in-memory cache as-is and only resetting run progression.  
**Failed because**: Requirement explicitly allows dropping telemetry runtime state once persisted and asks for clean re-entry flow.  
**Lesson**: Add explicit telemetry runtime reset API and call it from return reset path.

## Prototype Validation

### Round 1
**Tested**: Temporary compile prototype that:
- Added `ResetLocalSessionFlowState(...)` in `UEMRLobbySessionSubsystem`
- Wired reset call into `ReturnToFrontend(...)`
- Added engine failure handlers (`OnNetworkFailure` / `OnTravelFailure`) in `UEMRLobbySessionSubsystem`
- Added `ResetRuntimeState()` in `UEMRGameplayTelemetrySubsystem`
- Added temporary warning logs with a single prefix  
**Worked**:
- Prototype compiled successfully using Rider MCP targeted build for touched files.
- Subsystem wiring and include dependencies were valid in this module layout.
- Delegate binding/unbinding pattern matched existing project usage.  
**Failed**:
- Runtime behavior across real host/client disconnect scenarios was not validated in this architect pass.  
**Wrong Assumptions**:
- Initial assumption that progression reset alone would fully satisfy telemetry cleanup requirement was incomplete; telemetry runtime reset API is also needed.  
**Spec Changes**:
- Added explicit telemetry runtime reset API and mandatory integration into return flow reset helper.
- Added forced-leave safety via engine network/travel failure callbacks.

### Round 2
**Tested**: Temporary compile prototype in `UEMRLobbySessionSubsystem::HandlePostLoadMap` adding frontend-map fallback condition checks for active session-state cleanup scenarios.  
**Worked**:
- Prototype compiled successfully using Rider MCP targeted build.
- Existing includes/utilities (`UGameplayStatics::GetCurrentLevelName`, `FPackageName::GetShortName`, local lobby state checks) support fallback detection path without additional module changes.  
**Failed**:
- Runtime verification across all OSS backends was not executed in architect phase.  
**Wrong Assumptions**:
- None invalidated in compile phase.  
**Spec Changes**:
- Added `HandlePostLoadMap` frontend fallback reset step to reduce dependence on failure callback consistency.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 from compile-validated prototype.
- `v0.3` - Refined forced-leave strategy with frontend-map fallback reset and added Prototype Validation Round 2.
