# Feature: Add kick button in Lobby widget

## Status: APPROVED

## Requirements

### Problem
Lobby hosts need a clear, per-player way to remove disruptive or unwanted players from the lobby.

### What the Player Can Do
- The host sees a "Kick" control inside each occupied player slot's info widget.
- The host can select a specific player's Kick control to remove that player from the lobby.
- Non-host clients do not see any Kick controls.
- The host does not see a Kick control for their own slot.
- Before kicking, the host is shown a confirmation prompt with Yes/No.
- A kicked player is returned to the main menu and shown a confirmation message explaining they were kicked.

### Acceptance Criteria
- Kick controls are visible only to the host.
- Each occupied non-host player slot shows a distinct Kick control.
- Kick controls appear when a player joins and disappear when that player leaves.
- Clicking a Kick control opens a Yes/No confirmation prompt; only "Yes" kicks the player.
- The kicked player is removed from the lobby, returned to main menu, and shown a "kicked" message.
- The kicked message title/body are provided via editor-configured string table entries.

### Out of Scope
- Vote-kick systems.
- Temporary bans or preventing rejoin.
- Kick reasons, chat moderation, or reporting flows.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h` - Per-player info UI widget where the Kick control will live.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.cpp` - Sets/clears player info; will need host-only Kick logic.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Slot actor that owns player info widget instance and reacts to player assignment.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - Updates slot widget when player info changes; good hook for passing player identity to UI.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Lobby screen widget; host-only UI patterns exist here.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Host-only visibility pattern for Start Game; lobby player add/remove events.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - Broadcasts player state added/removed; lobby membership source.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - Manages lobby slots and player state tracking.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Likely host/client UI entry point for lobby actions.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Existing lobby UI action requests (ready, start, invite code).
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/WBP_PlayerInfo.uasset` - Widget blueprint parented to `UEMRFrontendPlayerSlotInfosWidget`.

### Existing Patterns
- Host-only UI visibility is already used (e.g., Start Game button shows only for host).
- Lobby slot widgets already update when a player is assigned/cleared.

### Terminology
- "Lobby Screen" = `UEMRFrontendLobbyScreenWidget`
- "Lobby Player Slot" = `AEMRLobbyPlayerSlot`
- "Player Slot Infos Widget" = `UEMRFrontendPlayerSlotInfosWidget`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h` - Add kick button bindings, assigned player state, and confirm prompt text properties.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.cpp` - Bind kick button, show host-only visibility, and request kick via lobby player controller.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - Pass assigned player state to the slot info widget and clear on slot removal.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Add kick request + server/client RPC declarations.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Implement kick request, server authority checks, and client kick handling.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - Add server-side kick entry point.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Implement kick logic and find target controller by PlayerState.
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - Add pending kick message fields and queue method.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Show pending kicked message after frontend travel.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/WBP_PlayerInfo.uasset` - Add `CommonButton_Kick` and set confirm text via string table.
- `Content/EmergencyRoom/Localization/ST_UI.uasset` - Add string table keys for kicked title/message (and kick confirm text if using string-table-backed FText).

### Data Structures
```cpp
// EMRFrontendPlayerSlotInfosWidget.h
UCLASS()
class LOD_API UEMRFrontendPlayerSlotInfosWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void SetPlayerInfo(const FText& PlayerName, bool bIsReady);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void ClearPlayerInfo();

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void SetAssignedPlayerState(APlayerState* InPlayerState);

protected:
    virtual void NativeOnInitialized() override;

private:
    void RefreshKickVisibility();

    UFUNCTION()
    void HandleKickClicked();

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_PlayerName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_ReadyStatus;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Kick;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Lobby|Kick")
    FText KickConfirmTitle;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Lobby|Kick")
    FText KickConfirmMessage;

    TWeakObjectPtr<APlayerState> AssignedPlayerState;
};

// EMRFrontendLobbyPlayerController.h
UFUNCTION(BlueprintCallable, Category = "Lobby")
void RequestKickPlayer(APlayerState* TargetPlayerState);

UFUNCTION(Server, Reliable)
void Server_RequestKickPlayer(APlayerState* TargetPlayerState);

UFUNCTION(Client, Reliable)
void Client_HandleKickedFromLobby();

// EMRLobbyGameMode.h
UFUNCTION(BlueprintCallable, Category = "Lobby")
bool KickLobbyPlayer(APlayerState* TargetPlayerState);

// EMRLobbySessionSubsystem.h
void QueueKickedFromLobbyMessage(const FText& Title, const FText& Message);

bool bPendingKickedMessage = false;
FText PendingKickedTitle;
FText PendingKickedMessage;
```

### Implementation Steps
1. Update `UEMRFrontendPlayerSlotInfosWidget` to bind `CommonButton_Kick` and store `AssignedPlayerState`.
2. Implement `RefreshKickVisibility()` to show kick only for host and non-self slots.
3. In `HandleKickClicked`, push a Yes/No confirm via `UEMRUIManagerSubsystem`; on Confirmed, call `AEMRFrontendLobbyPlayerController::RequestKickPlayer`.
4. In `AEMRLobbyPlayerSlot`, set the widget's assigned player state on slot assignment and clear it on slot clear.
5. Add `RequestKickPlayer` and `Server_RequestKickPlayer` to `AEMRFrontendLobbyPlayerController`; only allow host (authority + local) and non-self.
6. Add `KickLobbyPlayer` to `AEMRLobbyGameMode` to locate the target controller by PlayerState and call its client kick RPC.
7. Add `Client_HandleKickedFromLobby` to the lobby player controller to:
   - Queue a kicked message in `UEMRLobbySessionSubsystem`.
   - Call `ReturnToFrontend(this)` to leave session and travel.
8. Extend `UEMRLobbySessionSubsystem` with pending kicked message storage and show it in `HandlePostLoadMap` when the frontend map loads (ensure the kick message check runs before the `bPendingShowLobbyScreen` early return).
9. Update `WBP_PlayerInfo` to add `CommonButton_Kick` and set confirm text (user will do in editor).
10. Add string table keys (e.g., `UI.Confirm.Title.LobbyKicked`, `UI.Confirm.Message.LobbyKicked`) to `ST_UI` (user will do in editor).

### WorldEvents
- No new GameplayMessageSubsystem or GameplayEvent dispatches; flow uses UI -> PlayerController RPC -> GameMode -> Client RPC -> LobbySessionSubsystem.

### Critical Constraints
- Server-authoritative kick only: host must be the only caller of `Server_RequestKickPlayer`.
- Host must never be able to kick themselves (UI hides + server check).
- UI widgets must not directly mutate authoritative gameplay; only call through the lobby player controller.
- Kicked client must leave the session and travel to the frontend map using `UEMRLobbySessionSubsystem::ReturnToFrontend`.

### Edge Cases
- Target player leaves while confirm dialog is open: ignore if `AssignedPlayerState` is invalid at confirm time.
- `GetFirstPlayerController()` is null (rare on frontend load or teardown): hide kick button / skip showing message.
- UI manager not available when trying to show kicked message: log and drop the message to avoid blocking travel.
- Dedicated server: no local controller; kick UI never appears (expected).

### Acceptance Criteria
- Kick buttons appear only for the host and only on non-host occupied slots.
- Clicking Kick opens a Yes/No confirmation; only Yes triggers a kick.
- Kicked player leaves the lobby, returns to frontend, and sees the kicked message.

---

## Assumptions
- [x] `AEMRLobbyPlayerSlot` already caches a `UEMRFrontendPlayerSlotInfosWidget` instance and can safely call additional methods on it.
- [ ] Lobby map uses `AEMRFrontendLobbyPlayerController` for all players.
- [ ] Frontend map name is configured in `UEMRLobbySessionSubsystem` and `HandlePostLoadMap` runs on clients after `ReturnToFrontend`.
- [ ] `WBP_PlayerInfo` will be updated by the user to include `CommonButton_Kick` and bind to `UEMRFrontendPlayerSlotInfosWidget`.
- [ ] String table `ST_UI` will include `UI.Confirm.Title.LobbyKicked` and `UI.Confirm.Message.LobbyKicked` (and kick confirm title/message if needed).

---

## Rejected Approaches

### Approach: GameSession::KickPlayer() only
**Tried**: Considered using `GameSession->KickPlayer` to force disconnect.
**Failed because**: Can disconnect before the kicked message is displayed; no client-side leave flow.
**Lesson**: Use a client RPC + session subsystem to ensure message display before/after travel.

### Approach: Kick button on Lobby Screen widget
**Tried**: Considered placing kick controls on `UEMRFrontendLobbyScreenWidget`.
**Failed because**: Requirement specifies the per-slot info widget; also loses direct association with each slot.
**Lesson**: Keep kick controls co-located with the slot info widget.

### Approach: Widget calls GameMode directly
**Tried**: Considered invoking GameMode kick from the widget.
**Failed because**: Violates UI separation; must go through PlayerController and server RPC.
**Lesson**: UI should request actions from PlayerController only.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary kick button bindings and assigned player state plumbing in `UEMRFrontendPlayerSlotInfosWidget` and `AEMRLobbyPlayerSlot`.
**Worked**: Existing widget component cache supports calling new widget methods; `UEMRUIManagerSubsystem` confirm flow and `GetFirstPlayerController()` access patterns are consistent with other UI code.
**Failed**: No runtime validation; removed prototype code after structure check.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Confirmed need for `SetAssignedPlayerState()` and host-only visibility logic in the slot info widget.

### Round 2
**Tested**: Added temporary pending-kick message queue/display hooks in `UEMRLobbySessionSubsystem` via `HandlePostLoadMap`.
**Worked**: `HandlePostLoadMap` is a viable hook; frontend map name comparison via `FPackageName::GetShortName` matches existing map logic.
**Failed**: No runtime validation; removed prototype code after structure check.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Clarified that the kick message check must run before the `bPendingShowLobbyScreen` early return.

### Round 3
**Tested**: Verified `WBP_PlayerInfo.uasset` is parented to `UEMRFrontendPlayerSlotInfosWidget` and is the correct asset to edit for the kick button.
**Worked**: Content scan shows `WBP_PlayerInfo` references `UEMRFrontendPlayerSlotInfosWidget`.
**Failed**: `.uasset` edits still require Unreal Editor; not applied here.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Updated affected files to target `WBP_PlayerInfo.uasset` instead of `BP_PlayerSlot.uasset`.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype validation notes.

### v2
- Updated asset target to `WBP_PlayerInfo` and noted user-owned asset/string table edits.

---

## Blocker
<!-- cleared: user will update assets in editor -->
