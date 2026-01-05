s# Feature: Add Start Game Button on Lobby Widget

## Status: APPROVED

## Requirements

### Problem
The lobby has no clear, host-only way to start the game once everyone is ready.

### What the Player Can Do
- The host sees a “Start Game” button on the lobby screen; non-hosts do not see it.
- The host can click “Start Game” only when all other players in the lobby are marked ready (host readiness does not gate start).
- When “Start Game” is clicked, all players transition into the Hub Map and the gameplay loop begins.
- Start Game is available even if the host is the only player in the lobby (no minimum player count).

### Acceptance Criteria
- In the lobby, the Start Game button is visible only to the host.
- The Start Game button is disabled while any non-host lobby player is not ready.
- The Start Game button becomes enabled once all non-host players are ready.
- Clicking Start Game triggers the hub transition for all players and starts the gameplay loop.
- If any non-host player’s ready state changes to not-ready, the button returns to disabled.
- The Hub Map reference is exposed as an editor variable (no hardcoded map path).

### Out of Scope
- Visual styling or animation of the button (handled in editor).
- Changes to the ready system or how readiness is set.
- Any new matchmaking, session, or party features beyond starting the hub.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Lobby screen widget bindings; current buttons (Invite, Ready, etc.).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Button binding pattern in `NativeOnInitialized`; uses host checks for invite code regeneration.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Lobby controller API (ready toggle, invite code actions).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Ready toggle implementation and lobby-side UI flow.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - Ready state lives in LobbyPlayerInfo (`bIsPlayerReady`).
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - Lobby state container; manages lobby slots.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - Lobby GameMode; best place for server-authoritative start-game travel.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Lobby server flow and existing slot assignment patterns.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Existing ServerTravel + client notification pattern to copy for lobby → hub.
- `Source/LOD/Public/Framework/EMRFrontendGameState.h` - Frontend lobby hosting flag and delegate.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Slot ties player state to UI updates for ready state.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Map travel patterns for lobby/frontend and session lifecycle.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_CAW_LobbyScreen.uasset` - Lobby UMG asset that binds to `UEMRFrontendLobbyScreenWidget`.

### Existing Patterns
- Lobby screen binds CommonButtons in `NativeOnInitialized()` and routes actions to controller/subsystems.
- Host-only UI enablement uses `HasAuthority()` in lobby screen (invite code regen).
- Ready state is replicated via `AEMRPlayerState` and propagated through lobby slot info widgets.

### Terminology
- “Lobby Screen” = the main lobby UI widget.
- “Ready” = per-player ready status in lobby player info.
- “Host” = the authority player in the lobby session.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - add lobby player-state add/remove delegates so UI can bind to readiness without ticking.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - broadcast delegates on player add/remove.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - expose Hub map asset variable and start-game travel API.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - implement server-authoritative travel to Hub map.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - add Start Game request + server RPC.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - route host request to lobby game mode.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - bind Start Game button + readiness tracking hooks.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - show/enable Start Game based on host + ready state.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_CAW_LobbyScreen.uasset` - add `CommonButton_StartGame` and wire it to the widget (editor change).

### Data Structures
```cpp
// EMRLobbyGameState.h
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLobbyPlayerStateChanged, APlayerState*);

class LOD_API AEMRLobbyGameState : public AGameStateBase
{
public:
    FOnLobbyPlayerStateChanged OnLobbyPlayerStateAdded;
    FOnLobbyPlayerStateChanged OnLobbyPlayerStateRemoved;

    virtual void AddPlayerState(APlayerState* PlayerState) override;
    virtual void RemovePlayerState(APlayerState* PlayerState) override;
};
```

```cpp
// EMRLobbyGameMode.h
UCLASS()
class LOD_API AEMRLobbyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby|Travel")
    bool StartLobbyGame();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Lobby|Travel")
    TSoftObjectPtr<UWorld> HubLevel;

private:
    bool TravelToHubLevel();
    void NotifyControllersOfPendingTravel(const FString& TravelURL);
};
```

```cpp
// EMRFrontendLobbyPlayerController.h
UFUNCTION(BlueprintCallable, Category = "Lobby")
void RequestStartGame();

UFUNCTION(Server, Reliable)
void Server_RequestStartGame();
```

```cpp
// EMRFrontendLobbyScreenWidget.h
UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_StartGame;

UFUNCTION(BlueprintCallable)
void HandleStartGameClicked();

UFUNCTION()
void HandleLobbyPlayerInfoChanged(const FLobbyPlayerInfo& Info);

void HandleLobbyPlayerStateAdded(APlayerState* PlayerState);
void HandleLobbyPlayerStateRemoved(APlayerState* PlayerState);
void BindToLobbyGameState();
void RefreshStartGameState();
bool AreNonHostPlayersReady() const;

TSet<TWeakObjectPtr<AEMRPlayerState>> BoundLobbyPlayerStates;
TWeakObjectPtr<AEMRLobbyGameState> BoundLobbyGameState;
```

### Implementation Steps
1. Add `OnLobbyPlayerStateAdded/Removed` delegates to `AEMRLobbyGameState` and override `AddPlayerState` / `RemovePlayerState` to broadcast them.
2. Extend `AEMRLobbyGameMode` with `HubLevel` (editor variable) and implement `StartLobbyGame()` + `TravelToHubLevel()`:
   - Resolve `HubLevel` to a long package name, sanitize via `UWorld::RemovePIEPrefix`.
   - Build `ClientTravelURL` and `ServerTravelURL` with `?listen`.
   - Call `NotifyControllersOfPendingTravel()` (client travel for remote controllers) before `ServerTravel`.
3. Add `RequestStartGame()` + `Server_RequestStartGame()` to `AEMRFrontendLobbyPlayerController` and route to `AEMRLobbyGameMode::StartLobbyGame()`, allowing only the local host to execute.
4. Update `UEMRFrontendLobbyScreenWidget` to:
   - Bind `CommonButton_StartGame` click to `HandleStartGameClicked()`.
   - Bind to `AEMRLobbyGameState` player add/remove delegates.
   - Bind to each `AEMRPlayerState::OnLobbyPlayerInfoChanged`.
   - Compute readiness with `AreNonHostPlayersReady()` and call `SetIsEnabled` + `SetVisibility`.
   - Unbind delegates in `NativeDestruct()`.
5. In `WBP_CAW_LobbyScreen`, add a `CommonButton_StartGame` widget and assign it to the C++ binding; set visuals in editor.

### WorldEvents
- **Start Game flow**: `UEMRFrontendLobbyScreenWidget::HandleStartGameClicked` → `AEMRFrontendLobbyPlayerController::Server_RequestStartGame` (server, host-only) → `AEMRLobbyGameMode::StartLobbyGame` → `ServerTravel` to Hub map.
- **Ready state changes**: `AEMRPlayerState::OnLobbyPlayerInfoChanged` (replicated) → lobby screen refreshes `CommonButton_StartGame` enabled state.

### Critical Constraints
- UI must not directly mutate authoritative game state; Start Game must go through PlayerController → GameMode.
- Only the host (local controller with authority) can start the game.
- Hub map is set via editable `HubLevel` variable; no hardcoded map path.
- Start Game button is hidden on non-host clients.

### Edge Cases
- `HubLevel` not set: Start Game should log a warning and do nothing.
- Lobby GameState not yet available: Start button remains disabled until state is resolvable.
- A non-EMR player state exists in `PlayerArray`: treat as not-ready (keeps button disabled).
- Players join/leave while lobby UI is open: bindings refresh and button state updates accordingly.
- Client tries to trigger Start Game RPC: server ignores if not local host.

### Acceptance Criteria
- Host-only Start Game button visibility and readiness gating match Requirements.
- Start Game triggers a server-authoritative travel to the Hub map for all players.
- Host readiness does not gate Start Game (only non-host players are required to be ready).
- No polling/tick-based UI updates required.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] UE 5.7 `AGameStateBase` supports `AddPlayerState` / `RemovePlayerState` overrides for player-array tracking.
- [ ] Lobby map uses `AEMRLobbyGameMode` and `AEMRFrontendLobbyPlayerController`.
- [ ] `WBP_CAW_LobbyScreen` is the active lobby UI and can bind `CommonButton_StartGame`.
- [ ] `PlayerArray` consists of `AEMRPlayerState` instances during lobby.
- [ ] `ServerTravel` with `?listen` from the lobby map keeps the session intact and brings all players to Hub.

---

## Rejected Approaches

### Approach: Polling timer in the lobby widget
**Tried**: Periodic timer to recompute readiness state.
**Failed because**: Adds unnecessary polling and latency; delegate-driven updates are available via player-state change signals.
**Lesson**: Prefer event-driven readiness updates to avoid UI tick or timer loops.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary `AddPlayerState` / `RemovePlayerState` overrides in `AEMRLobbyGameState` and bound them in `UEMRFrontendLobbyScreenWidget` to `AEMRPlayerState::OnLobbyPlayerInfoChanged`.
**Worked**: Confirmed UE 5.7 supports `AddPlayerState`/`RemovePlayerState` overrides (checked engine header) and dynamic delegate binding to `OnLobbyPlayerInfoChanged` is valid.
**Failed**: N/A (no runtime test executed).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Locked in delegate-driven readiness tracking and `NativeDestruct()` unbinding.

### Round 2
**Tested**: Prototyped `AEMRLobbyGameMode::TravelToHubLevel()` using `HubLevel` → `UWorld::RemovePIEPrefix` → `ServerTravel` and a `NotifyControllersOfPendingTravel()` helper.
**Worked**: Travel URL composition and `ClientTravel` notification pattern match the existing NightShift/Hub travel flow.
**Failed**: N/A (no runtime test executed).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Added explicit `ClientTravel` notification step before `ServerTravel` in Implementation Steps.

---

## Changelog

### v1
- Added Technical Specs, assumptions, prototype validation notes, and rejected approach.

### v2
- Refined lobby-to-hub travel steps with explicit client notification and PIE-safe URL handling.

---

## Blocker
