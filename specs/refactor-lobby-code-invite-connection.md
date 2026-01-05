# Feature: Refactor Lobby code invite connection

## Status: APPROVED

## Requirements

### Problem
Players cannot reliably use the lobby invite code flow to join each other’s lobby, which blocks testing and makes the feature unusable.

### What the Player Can Do
- From the main menu, click the Lobby button to create a fresh lobby session.
- See their own lobby invite code on the lobby screen.
- Enter another player’s invite code and press Validate to join that player’s lobby.
- Once joined, appear in a lobby slot with name and ready status correctly shown to all players.
- Use this flow in both Steam standalone play and listen/client testing setups.
- As host, regenerate the invite code at any time (no cooldown).

### Acceptance Criteria
- Creating a lobby always shows a non-empty invite code on the lobby screen.
- Invite code is always exactly 5 numeric digits (0–9).
- Entering a valid invite code connects the player to the host’s lobby and updates slots, names, and ready state for all participants.
- Entering an invalid or non-existent code gives clear feedback (no silent failure).
- The flow works in Steam standalone sessions and in listen-server + client testing.
- Lobby supports a maximum of 10 players.

### Out of Scope
- Changing lobby UI layout or visual design.
- Friend list/Steam invite flows unrelated to invite code entry.
- Matchmaking, region selection, or cross-platform account linking.

### Open Questions (if any)
- When a player has already created a lobby and then enters another code, should their existing lobby be destroyed first, or should the join attempt fail until they leave? (You asked to research best practice for this.)

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Binds validate/regenerate buttons and refreshes invite code display.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Widget bindings for invite code text box and buttons.
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Current invite code generation/validation and join flow API.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Session search/join logic keyed on invite code setting.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - PlayerController entry points for join/regenerate (lobby map).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Calls invite code subsystem and shows error feedback (lobby map).
- `Source/LOD/Public/UI/Frontend/EMRFrontendPlayerController.h` - PlayerController entry points for join/regenerate (frontend map).
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - Calls invite code subsystem and shows error feedback (frontend map).
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - Session hosting and lifecycle; generates invite code on host.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Creates sessions and writes invite code to session settings.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - Replicated invite code + delegate for UI updates.
- `Source/LOD/Public/Framework/EMRFrontendGameState.h` - Frontend game state inherits lobby invite code support.

### Existing Patterns
- Lobby UI buttons call `AEMRFrontendLobbyPlayerController` methods.
- Invite code updates are broadcast from `AEMRLobbyGameState` and UI listens via `OnLobbyInviteCodeChanged`.
- Session search uses OnlineSubsystem `FindSessions` with the `LobbyInviteCode` session setting.
- On host, invite code is generated after session creation in `UEMRLobbySessionSubsystem`.
- Lobby slot assignment happens in `AEMRFrontendGameMode`/`AEMRLobbyGameMode` on PostLogin.

### Terminology
- "Lobby Screen" = `UEMRFrontendLobbyScreenWidget`
- "Invite code" stored in session setting key `LobbyInviteCode`
- "Lobby hosting" tracked on `AEMRFrontendGameState`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Public/UI/Frontend/EMRFrontendPlayerController.h`
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp`
- `Config/DefaultGame.ini` (ensure max lobby size = 10 via config)

### Data Structures
```cpp
UENUM(BlueprintType)
enum class ELobbyInviteJoinState : uint8
{
    Idle,
    DestroyingExistingSession,
    Searching,
    Joining
};

struct FLobbyInviteJoinRequest
{
    uint32 RequestId = 0;
    FString Code;
    TWeakObjectPtr<APlayerController> PlayerController;
};

class UEMRLobbyInviteCodeSubsystem : public UGameInstanceSubsystem
{
    // ...existing public API...

private:
    static constexpr int32 InviteCodeLength = 5;

    ELobbyInviteJoinState JoinState = ELobbyInviteJoinState::Idle;
    FLobbyInviteJoinRequest ActiveRequest;

    TSharedPtr<FOnlineSessionSearch> InviteCodeSearch;
    FOnlineSessionSearchResult PendingInviteJoinResult;

    FDelegateHandle DestroySessionCompleteHandle;
    FDelegateHandle FindSessionsCompleteHandle;
    FDelegateHandle JoinSessionCompleteHandle;

    UPROPERTY(Config)
    FName LobbySessionName;

    UPROPERTY(Config)
    int32 FallbackJoinPort = 7777;

    UPROPERTY(Config)
    int32 FallbackBeaconPort = 15000;
};
```

### Implementation Steps
1) Rebuild `UEMRLobbyInviteCodeSubsystem` join flow as a state machine.
   - Enforce invite code format: exactly 5 digits.
   - Trim and validate input before any OnlineSubsystem calls.
   - Use `JoinState` + `RequestId` to prevent stale callbacks from affecting new requests.
   - Clear delegate handles on every completion path.

2) Search setup (Steam + LAN).
   - For `NULL`/`LAN` subsystems: `InviteCodeSearch->bIsLanQuery = true`.
   - For non-LAN subsystems: set `SEARCH_PRESENCE` in `QuerySettings` in addition to the invite code key.
   - Keep `LobbyInviteCodeSessionKey` query equality to find an exact match.
   - If the engine or subsystem requires `SEARCH_LOBBIES`, add it after confirming in engine source.

3) Destroy-before-join policy.
   - If the local player already has a lobby session (`GetNamedSession` returns non-null), destroy it first.
   - After `DestroySessionComplete`, resume the pending invite join flow.

4) Join + travel validation.
   - On successful `JoinSession`, call `GetResolvedConnectString`.
   - Validate non-empty connect string and non-zero port.
   - For LAN/NULL, if port is 0, apply `FallbackJoinPort` or `NAME_BeaconPort` resolution.
   - If still invalid, broadcast `JoinFailed` and do not travel.

5) Invite code generation and replication.
   - In `UEMRLobbySessionSubsystem::HandleStartSessionComplete`, generate a new 5-digit code and update session settings using the invite code subsystem.
   - Update `AEMRFrontendGameState`/`AEMRLobbyGameState` with the new code so UI refreshes via `OnLobbyInviteCodeChanged`.

6) Regenerate flow.
   - Keep `RequestRegenerateLobbyInviteCode` on both frontend PlayerControllers.
   - Server RPC updates the session setting and `LobbyInviteCode` in the GameState.
   - No cooldown required.

7) Max lobby size (10).
   - Ensure `UEMRLobbySessionSubsystem::GetPublicConnections()` returns 10 (default) or set config in `DefaultGame.ini`:
     - `[/Script/LOD.EMRLobbySessionSubsystem]`
     - `DefaultPublicConnections=10`

### WorldEvents
- `UEMRLobbyInviteCodeSubsystem::OnInviteJoinResult` -> listened by `AEMRFrontendPlayerController` and `AEMRFrontendLobbyPlayerController` to display join errors.
- `AEMRLobbyGameState::OnLobbyInviteCodeChanged` -> listened by `UEMRFrontendLobbyScreenWidget` to update the displayed invite code.
- `UEMRLobbySessionSubsystem::OnLobbySessionStateChanged` -> used for lobby UI state transitions (existing pattern).

### Critical Constraints
- If a local session exists, it must be destroyed before joining another session.
- Invite code is always exactly 5 digits (0-9).
- Only server-authoritative code updates session settings and replicated GameState.
- The flow must work in both Steam (presence/lobbies) and NULL/LAN listen testing.

### Edge Cases
- Invalid/empty invite code -> `InvalidCode` with user-visible error.
- FindSessions failure or subsystem missing -> `SearchFailed` with user-visible error.
- No session matches the code -> `NotFound` with user-visible error.
- Multiple sessions with the same code -> join the first match, log duplicates for diagnostics.
- Join result returns invalid/empty connect string -> `JoinFailed` and no travel.
- Join in progress when a new code is entered -> cancel/ignore stale callbacks and only honor the latest request.

### Acceptance Criteria
- Creating a lobby always shows a non-empty invite code on the lobby screen.
- Invite code is always exactly 5 numeric digits (0–9).
- Entering a valid invite code connects the player to the host’s lobby and updates slots, names, and ready state for all participants.
- Entering an invalid or non-existent code gives clear feedback (no silent failure).
- The flow works in Steam standalone sessions and in listen-server + client testing.
- Lobby supports a maximum of 10 players.

---

## Assumptions
- [ ] Engine source is available to confirm whether `SEARCH_PRESENCE` and/or `SEARCH_LOBBIES` is required for Steam session discovery.
- [ ] Frontend map uses `AEMRFrontendGameMode` / `AEMRFrontendGameState` so lobby slots and invite code replication are active.
- [ ] There are at least 10 lobby slot actors placed (or a dynamic slot system) to match the 10-player cap.
- [ ] `NAME_BeaconPort` and `GetResolvedConnectString` behave as expected in UE 5.7 for Steam and NULL/LAN.

---

## Rejected Approaches

### Approach: Keep the existing invite code subsystem with minor tweaks
**Tried**: Considered only adding small fixes to the current implementation.
**Failed because**: The request explicitly asks to remove and rebuild the invite code system; piecemeal changes would leave legacy flow intact and make it harder to validate.
**Lesson**: A clean re-implementation with explicit state and verified session search rules is required.

### Approach: Join by raw travel URL without OnlineSubsystem JoinSession
**Tried**: Considered direct `ClientTravel` based on user-provided code mapping to a URL.
**Failed because**: It bypasses OnlineSubsystem session state and breaks Steam presence/lobby join semantics.
**Lesson**: Use `FindSessions` + `JoinSession` + `GetResolvedConnectString` for Steam/NULL compatibility.

---

## Prototype Validation

### Round 1
**Tested**: Added presence query (`SEARCH_PRESENCE`) to invite-code FindSessions and wired a join-state reset path.
**Worked**: The flow is compatible with existing `FOnlineSessionSearch` patterns and can be contained within the subsystem without new dependencies.
**Failed**: Could not compile-test against engine headers in this workspace.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit requirement to set `SEARCH_PRESENCE` for non-LAN subsystems and verify in engine source.

### Round 2
**Tested**: Integrated connect string validation with port checks and LAN fallback ports.
**Worked**: Fits naturally into `HandleJoinSessionComplete` before `ClientTravel`.
**Failed**: Could not runtime-test travel due to no engine execution in this environment.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit connect-string validation and fallback behavior.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation notes.

---

## Blocker

