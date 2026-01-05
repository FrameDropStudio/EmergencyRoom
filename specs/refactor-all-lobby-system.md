# Feature: Refactor all lobby system

## Status: APPROVED

## Requirements

### Problem
Players who host or join a lobby via invite code stay on the Main Menu map, which causes issues. The lobby experience needs to happen in its own dedicated environment.

### What the Player Can Do
- From the main menu, the player can choose “Lobby” and be taken into a dedicated lobby space.
- The host can create a lobby session and share an invite code.
- A player can enter an invite code to join another player’s lobby.
- Joined players appear in available lobby slots (up to 8).
- Each lobby slot shows the player’s name and ready status.
- A player can press BackToMenu to leave the lobby and return to the frontend map.

### Acceptance Criteria
- Clicking the Lobby button from the main menu loads `NewLobbyMap` (not the main menu).
- Hosting creates a new lobby session on `NewLobbyMap`.
- Joining by invite code travels to the host’s `NewLobbyMap` and assigns the player to a free slot.
- Lobby slots display player name and ready status correctly for all players.
- When the lobby is full (8/8), joining is rejected and a message is shown to the player.
- BackToMenu returns the player to the frontend map and exits the lobby session cleanly.
- Invite code display and validation remain functional for both host and joiners.

### Out of Scope
- Match start flow / transitioning from lobby into gameplay.
- Voice/chat features or new social systems.
- Changes to Steam friends list behavior.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - hosts/joins sessions and currently listens on the *current* map, then pushes the lobby UI.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - invite code search/join flow and travel results.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` and `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - assigns players to lobby slots on the server.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` and `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - tracks lobby slots and invite code replication.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` and `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - lobby slot actor that binds a PlayerState.
- `Source/LOD/Public/Framework/EMRFrontendGameMode.h` and `Source/LOD/Private/Framework/EMRFrontendGameMode.cpp` - frontend map currently hosts lobby slot assignment.
- `Source/LOD/Public/Framework/EMRFrontendGameState.h` and `Source/LOD/Private/Framework/EMRFrontendGameState.cpp` - frontend lobby hosting state + invite code.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - `FLobbyPlayerInfo` (player name + ready) and replication.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - lobby UI (invite code, validate, ready).
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - ready toggle + invite code join/regenerate.
- `Content/EmergencyRoom/Maps/NewLobbyMap.umap` - target lobby map.
- `Content/EmergencyRoom/Framework/NewLobby/BP_LobbyGameMode.uasset`, `BP_LobbyGameState.uasset`, `BP_LobbyPlayerController.uasset` - existing lobby framework blueprints.
- `Config/DefaultEngine.ini` - `GameDefaultMap` points to `FrontEndTestMap`.
- `Config/DefaultGame.ini` - maps-to-cook list and frontend widget map.
- `Content/EmergencyRoom/Maps/FrontEndTestMap.umap` - frontend return map.

### Existing Patterns
- Lobby slots are placed in the level as actors and register with GameState on BeginPlay.
- Player lobby info (name/ready) lives on PlayerState and is replicated to clients.
- Lobby session subsystem hosts/join sessions and triggers UI via UIManagerSubsystem.

### Terminology
- Lobby session, invite code, lobby slot, lobby player info, ready status.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - add lobby/frontend map config, public connections cap, return-to-frontend API.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - host travel to `NewLobbyMap`, set lobby invite code on `AEMRLobbyGameState`, handle return-to-frontend after DestroySession.
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - add `LobbyFull` result enum.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - map `SessionIsFull` to `LobbyFull` and broadcast.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - bind BackToMenu button.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - call lobby session subsystem to return to frontend.
- `Source/LOD/Public/UI/Frontend/EMRFrontendPlayerController.h` / `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - show LobbyFull message on join failure.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` / `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - show LobbyFull message on join failure.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` / `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - bind to `AEMRPlayerState::OnLobbyPlayerInfoChanged` and relay to widget.
- `Config/DefaultGame.ini` - set lobby subsystem config, add `NewLobbyMap` to maps-to-cook.
- `Config/DefaultEngine.ini` - no changes expected (frontend map already `FrontEndTestMap`).
- `Content/EmergencyRoom/Maps/NewLobbyMap.umap` - world settings: Lobby GameMode/GameState/PlayerController; add 8 `EMRLobbyPlayerSlot` actors.
- `Content/EmergencyRoom/Framework/NewLobby/BP_LobbyGameMode.uasset` - ensure it derives from `AEMRLobbyGameMode` (or equivalent).
- `Content/EmergencyRoom/Framework/NewLobby/BP_LobbyGameState.uasset` - ensure it derives from `AEMRLobbyGameState`.
- `Content/EmergencyRoom/Framework/NewLobby/BP_LobbyPlayerController.uasset` - ensure it derives from `AEMRFrontendLobbyPlayerController` or supports lobby UI/back-to-menu.
- `Content/EmergencyRoom/UI/Frontend/Screens/WBP_CAW_LobbyScreen.uasset` - add BackToMenu button and bind to widget.
- `Content/EmergencyRoom/UI/Lobby/EMRPlayerInfosWidget.uasset` (new or existing) - show player name + ready status in each slot.
- `Content/EmergencyRoom/Maps/FrontEndTestMap.umap` - no changes expected, but used as return target.

### Data Structures
```cpp
UENUM(BlueprintType)
enum class ELobbyInviteJoinResult : uint8
{
    Success,
    NotFound,
    InvalidCode,
    SearchFailed,
    LobbyFull,
    JoinFailed
};

UCLASS(Config = Game)
class LOD_API UEMRLobbySessionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby|Session")
    void ReturnToFrontend(APlayerController* OwningPC);

private:
    FName GetLobbyMapName() const;
    FName GetFrontendMapName() const;
    void TravelToFrontend(APlayerController* OwningPC);

    UPROPERTY(Config)
    FName LobbyMapName;

    UPROPERTY(Config)
    FName FrontendMapName;

    UPROPERTY(Config)
    int32 DefaultPublicConnections = 8;

    TWeakObjectPtr<APlayerController> PendingReturnPlayerController;
    bool bPendingReturnToFrontend = false;
};

UCLASS()
class LOD_API AEMRLobbyPlayerSlot : public AActor
{
    GENERATED_BODY()

protected:
    UFUNCTION()
    void HandleLobbyPlayerInfoChanged(const FLobbyPlayerInfo& Info);

    UFUNCTION(BlueprintImplementableEvent, Category = "Lobby")
    void OnLobbyPlayerInfoChanged(const FLobbyPlayerInfo& Info);

    UPROPERTY()
    TWeakObjectPtr<AEMRPlayerState> BoundPlayerState;
};

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendLobbyScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

private:
    UFUNCTION()
    void HandleBackToMenuClicked();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_BackToMenu;
};
```

### Implementation Steps
1. **Lobby map travel + session host**: update `UEMRLobbySessionSubsystem::HostLobbySession` to open `NewLobbyMap` with `listen` (if not already there), then create session on `PostLoadMap`.
2. **Lobby map + frontend map config**: add `LobbyMapName`, `FrontendMapName`, and `DefaultPublicConnections=8` config keys in `DefaultGame.ini`.
3. **Invite code “lobby full” handling**: extend `ELobbyInviteJoinResult` with `LobbyFull`, map `EOnJoinSessionCompleteResult::SessionIsFull` to it, and update both frontend/lobby player controllers to show a confirm screen message.
4. **BackToMenu button**: add `CommonButton_BackToMenu` to `WBP_CAW_LobbyScreen` and bind it in `UEMRFrontendLobbyScreenWidget` to call `UEMRLobbySessionSubsystem::ReturnToFrontend`.
5. **Return-to-frontend flow**: implement `ReturnToFrontend` in lobby session subsystem:
   - if host: destroy session then `OpenLevel` to frontend map.
   - if client: destroy session (or leave) then `ClientTravel` to frontend map.
6. **Lobby slots + UI**: ensure `NewLobbyMap` has 8 `EMRLobbyPlayerSlot` actors (indices 0..7). In `AEMRLobbyPlayerSlot`, bind to `AEMRPlayerState::OnLobbyPlayerInfoChanged` and relay to `OnLobbyPlayerInfoChanged` Blueprint event. Widget updates `CommonTextBlock_PlayerName` + `CommonTextBlock_ReadyStatus`. If a BP overrides `HandleSlotAssigned/HandleSlotCleared`, it must call parent to keep bindings alive.
7. **Lobby GameMode/GameState/PC**: set `NewLobbyMap` world settings to use the lobby framework blueprints (GameMode/GameState/PlayerController).
8. **MapsToCook**: add `NewLobbyMap` to `Config/DefaultGame.ini` maps-to-cook list.

### WorldEvents
- **Session host**: `UEMRLobbySessionSubsystem::SetState(Hosting)` -> broadcasts `OnLobbySessionStateChanged`.
- **Invite code**: `AEMRLobbyGameState::SetLobbyInviteCode` -> `OnLobbyInviteCodeChanged`.
- **Slot assignment**: `AEMRLobbyGameState::AssignSlotToPlayer` -> slot replicates `AssignedPlayerState` -> `AEMRLobbyPlayerSlot::OnRep_AssignedPlayerState`.
- **Player info updates**: `AEMRPlayerState::SetLobbyReady/UpdateLobbyPlayerInfo` -> `OnLobbyPlayerInfoChanged` multicast.
- **Lobby full join**: `UEMRLobbyInviteCodeSubsystem::HandleJoinSessionComplete` -> `OnInviteJoinResult(LobbyFull)` -> UI confirm screen.

### Critical Constraints
- All authoritative lobby state changes happen on the server (GameMode/GameState/PlayerState).
- Hosting must always travel to `NewLobbyMap` before session creation.
- Lobby capacity is 8 and must match session public connections.
- UI widgets must not directly mutate authoritative lobby state.
- Clients must not stay on `FrontEndTestMap` after joining a lobby session.
- Blueprint overrides of `HandleSlotAssigned/HandleSlotCleared` must call parent to preserve player-info bindings.

### Edge Cases
- Host clicks Lobby while already on `NewLobbyMap` (skip travel and proceed to session creation).
- Session join fails with `SessionIsFull` (show “Lobby full” message).
- Client hits BackToMenu while join/host in progress (cleanly tear down session and travel).
- Lobby map missing required slot actors (slots remain unassigned; warn in logs).
- LobbyMapName/FrontendMapName config unset (fallback to `/Game/EmergencyRoom/Maps/NewLobbyMap` and `/Game/EmergencyRoom/Maps/FrontEndTestMap`).

### Acceptance Criteria
- Lobby hosting/joining always results in travel to `NewLobbyMap`.
- 8 players can be present in lobby; a 9th join attempt is rejected with a visible “Lobby full” message.
- BackToMenu returns to frontend map and destroys/cleans the session.
- Player name and ready status display correctly per slot on all clients.

---

## Assumptions
- [ ] `BP_LobbyGameMode` derives from `AEMRLobbyGameMode` and is assigned to `NewLobbyMap`.
- [ ] `BP_LobbyGameState` derives from `AEMRLobbyGameState` and is assigned to `NewLobbyMap`.
- [ ] `BP_LobbyPlayerController` derives from `AEMRFrontendLobbyPlayerController` (or equivalent) and can host lobby UI.
- [ ] `NewLobbyMap` contains exactly 8 `EMRLobbyPlayerSlot` actors with indices 0..7.
- [ ] Localization string table can add `UI.Confirm.Message.LobbyFull`.

---

## Rejected Approaches

### Approach: Keep hosting on FrontEnd map
**Tried**: Keep session host on the current map and rely on UI-only changes.  
**Failed because**: Joiners still land on the FrontEnd map and lobby slot actors are not present.  
**Lesson**: Lobby must be a dedicated map with its own GameMode/GameState.

---

## Prototype Validation

### Round 1
**Tested**: Added config-driven lobby map selection in `UEMRLobbySessionSubsystem` and mapped `SessionIsFull` to a new `LobbyFull` join result.  
**Worked**: The changes integrate cleanly with existing subsystem flow and enums; no missing type dependencies observed.  
**Failed**: No runtime validation performed (UE editor/runtime not available here).  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added lobby map config keys and LobbyFull join result handling.

### Round 2
**Tested**: Bound `AEMRLobbyPlayerSlot` to `AEMRPlayerState::OnLobbyPlayerInfoChanged` and relayed updates to a Blueprint event.  
**Worked**: Binding/unbinding logic fits existing slot assignment flow and uses available types.  
**Failed**: No runtime validation performed (UE editor/runtime not available here).  
**Wrong Assumptions**: None found.  
**Spec Changes**: Documented the required parent-call behavior for Blueprint overrides.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, prototype validation, and asset/config updates.

### v2
- Clarified lobby slot binding requirements and added Round 2 validation notes.

---

## Blocker
