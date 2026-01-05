# Feature: Fix Invite Code Lobby Join Session

## Status: APPROVED

## Requirements

### Problem
Players can enter a valid invite code on the lobby screen but do not actually join the target lobby, leaving them stuck in their current session with no clear resolution.

### What the Player Can Do
- Enter an invite code on the lobby screen and press Validate to attempt joining another lobby.
- See a clear outcome for the attempt: either join the target lobby or receive a failure message.
- Retry with another code if the previous attempt failed.
- Expect repeated Validate clicks during an in-progress attempt to be ignored.
- Remain in the current lobby until a successful join completes, then move to the new lobby.
- Keep the invite code input unchanged after a failed attempt.

### Acceptance Criteria
- Entering a valid, active invite code results in the player joining the corresponding lobby.
- On successful join, the player is removed from their current lobby only after the join succeeds.
- Entering an invalid or inactive code shows a clear failure confirmation, without removing the player from their current lobby.
- Failure messages distinguish between different failure reasons (invalid code vs. search failed vs. join failed), each with its own string table text but following existing project formatting.
- The invite code input is preserved after a failed attempt.
- Repeated Validate clicks while a join attempt is in progress are ignored (no overlapping attempts).
- The player can attempt another invite code after a failed attempt.

### Out of Scope
- Changes to invite code generation rules or regeneration behavior.
- New matchmaking or server browser features.
- UI redesign beyond messaging needed to communicate join success or failure.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `specs/create-join-lobby-code.md` - Defines the existing invite code join flow, UI intent, and failure confirmation behavior.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Lobby screen UI entry and validate button wiring (referenced in spec).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Validate click handling flow (referenced in spec).
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Player-facing request to join by invite code (referenced in spec).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Join request routing (referenced in spec).
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Invite-code session search/join entry point (referenced in spec).
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Session search/join behavior and edge cases (referenced in spec).
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - Existing lobby join flow and session teardown pattern.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Join flow that destroys existing session after a target is identified.
- `Config/DefaultEngine.ini` - Default map and online subsystem configuration (Frontend map uses BP_LobbyGameMode).

### Existing Patterns
- Lobby screen Validate button initiates the join-by-code flow from the UI.
- Failure outcomes are surfaced via a confirmation modal on the UI.
- Join-by-code flow uses a session search keyed by invite code.
- String table formatting is used across the project for confirmation text.

### Terminology
- "Lobby Screen" refers to the main lobby UI where the invite code is entered.
- "Validate" is the action the player uses to attempt joining via invite code.
- "Confirm Screen" is the modal used to report failures to the player.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp`
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
private:
    bool bPendingHostListenTravel = false;
```

```cpp
// Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp
void UEMRLobbySessionSubsystem::HostLobbySession(APlayerController* OwningPC)
{
    // If hosting from standalone, reopen the current frontend map as a listen server
    // before creating the session so the session advertises a valid port.
}

void UEMRLobbySessionSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
    // If we just reopened the map as listen, finalize hosting by creating the session.
}
```

```cpp
// Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h
private:
    void StartFindSessions(const FString& Code, APlayerController* PlayerController);
    void HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful);
    void HandleFindSessionsComplete(bool bWasSuccessful);
    void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
    void JoinFoundSession(const FOnlineSessionSearchResult& Result);
    void ResetInviteJoinState();

    FOnlineSessionSearchResult PendingInviteJoinResult;
    bool bInviteJoinInProgress = false;
```

```cpp
// Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp
void UEMRLobbyInviteCodeSubsystem::JoinFoundSession(const FOnlineSessionSearchResult& Result)
{
    // Adds join-complete delegate, calls JoinSession, and reports JoinFailed if it fails to start.
}

void UEMRLobbyInviteCodeSubsystem::ResetInviteJoinState()
{
    // Clears pending controller/code/search result and resets in-progress flag.
}
```

```cpp
// Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp
// Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp
void AEMRFrontendPlayerController::HandleInviteJoinResult(ELobbyInviteJoinResult Result)
{
    const FName MessageKey = ResolveInviteJoinMessageKey(Result);
    // Push confirm modal with MessageKey for failures.
}
```

### Implementation Steps
1. **Guard against overlapping joins**
   - In `UEMRLobbyInviteCodeSubsystem::FindAndJoinSessionByInviteCode`, early-return if `bInviteJoinInProgress` is already true.
   - Set `bInviteJoinInProgress = true` only after input validation passes and a session interface is available.
2. **Search before destroying**
   - Remove the pre-search `DestroySession` call from `FindAndJoinSessionByInviteCode`.
   - Start `FindSessions` even when the player currently has a lobby session.
   - If a previous search is still active, clear the find-complete delegate before calling `CancelFindSessions` to avoid stale callbacks.
3. **Handle search results**
   - If no matching session is found, broadcast `ELobbyInviteJoinResult::NotFound`, reset state, and leave the current session intact.
   - If a matching session is found and an existing session is active, store the found result in `PendingInviteJoinResult` and destroy the current session.
4. **Join after destroy**
   - In `HandleDestroySessionComplete`, if destruction succeeds and `PendingInviteJoinResult` is valid, call `JoinFoundSession`.
   - If destroy fails, broadcast `JoinFailed` and reset state.
5. **Join session**
   - In `JoinFoundSession`, add the join-complete delegate and call `JoinSession`.
   - If `JoinSession` fails to start, broadcast `JoinFailed` and reset state.
6. **Complete join**
   - In `HandleJoinSessionComplete`, resolve connect string and validate that the resolved URL has a non-zero port.
   - If the port is 0 or parsing fails, broadcast `JoinFailed` and reset state without calling `ClientTravel`.
   - Otherwise perform `ClientTravel`.
   - Broadcast `Success` only after `ClientTravel` is called.
   - Reset in-progress state regardless of result.
7. **Failure messaging**
   - Update `HandleInviteJoinResult` in both frontend player controllers to map:
     - `InvalidCode` → `UI.Confirm.Message.LobbyCodeInvalid`
     - `NotFound` → `UI.Confirm.Message.LobbyCodeNotFound` (existing)
     - `SearchFailed` → `UI.Confirm.Message.LobbyCodeSearchFailed`
     - `JoinFailed` → `UI.Confirm.Message.LobbyCodeJoinFailed`

### WorldEvents
- `UEMRLobbyInviteCodeSubsystem::OnInviteJoinResult` broadcasts `ELobbyInviteJoinResult` on the local client.
- `AEMRFrontendPlayerController::HandleInviteJoinResult` and `AEMRFrontendLobbyPlayerController::HandleInviteJoinResult` push a confirmation modal via `UEMRUIManagerSubsystem` using the per-result string table key.
- `UEMRLobbySessionSubsystem::OnLobbySessionStateChanged` continues to signal hosting/joining state transitions; hosting now includes a listen-travel phase when started from standalone.

### Critical Constraints
- Do not start a second invite-code join while one is already in progress.
- Do not destroy the current lobby session until a matching invite-code session has been found.
- Do not clear or mutate the invite code input on failures.
- Use string table keys (not hardcoded text) for all failure messages.
- Invite-code joins must not attempt to travel to a host with port 0; ensure the host session advertises a valid port by starting a listen server before session creation.

### Edge Cases
- Invalid or empty invite code → `InvalidCode`, no search started.
- Online subsystem or session interface missing → `SearchFailed`, reset state.
- FindSessions completes after cancellation or invalid search → `SearchFailed`, reset state.
- No matching invite code in results → `NotFound`, reset state without destroying current session.
- DestroySession fails → `JoinFailed`, reset state.
- JoinSession fails to start or resolves no connect string → `JoinFailed`, reset state.
- Resolved connect string has port 0 → `JoinFailed`, reset state (do not travel).
- Host starts lobby from standalone without a listen server → reopen map with `?listen` before creating the session.
- Listen travel fails or the host session cannot be created after travel → set lobby session state to Failed and do not advertise invite code.

### Acceptance Criteria
- Entering a valid, active invite code results in the player joining the corresponding lobby.
- On successful join, the player remains in their current lobby until the join succeeds and then transitions to the target lobby.
- Entering an invalid or inactive code shows a clear failure confirmation without leaving the current lobby.
- Failure confirmations use distinct string table keys for invalid code, search failure, and join failure.
- Repeated Validate clicks during an in-progress attempt are ignored.

---

## Assumptions
- [ ] The online subsystem supports `FindSessions` while the player still has an active lobby session.
- [ ] The localization string table already contains (or will be updated to include) `UI.Confirm.Message.LobbyCodeInvalid`, `UI.Confirm.Message.LobbyCodeSearchFailed`, and `UI.Confirm.Message.LobbyCodeJoinFailed`.
- [x] `EMRLobbySessionSubsystem`’s join flow pattern (store result, destroy, then join) is a safe reference for invite-code joins.
- [ ] Reopening the frontend map with `?listen` is acceptable for lobby hosting and does not break existing frontend UI flow.
- [ ] `UGameplayStatics::GetCurrentLevelName(..., true)` returns the correct frontend map name for listen travel in packaged builds.

---

## Rejected Approaches

### Approach: Expose and reuse `UEMRLobbySessionSubsystem::JoinSessionInternal`
**Tried**: Considered adding a public API to reuse the existing lobby join state machine.  
**Failed because**: It would couple invite-code joins to lobby session state and require new public surface area for a private flow.  
**Lesson**: Keep invite-code joins localized to the invite-code subsystem while matching the session teardown pattern.

### Approach: Force a default port (e.g., 7777) when connect string is `:0`
**Tried**: Considered overriding the resolved connect string port when it is 0.  
**Failed because**: It can mask a missing listen server and still fail if the host is not actually listening.  
**Lesson**: Fix hosting to ensure a valid listen port instead of guessing.

---

## Prototype Validation

### Round 1
**Tested**: Reordered invite-code join flow to search first, then destroy existing session only after a matching result, and added an in-progress guard.  
**Worked**: The flow matches the lobby join pattern and eliminates overlapping delegate handling.  
**Failed**: Runtime behavior not executed; no playtest performed.  
**Wrong Assumptions**: None observed during prototype.  
**Spec Changes**: Added join-in-progress gating and deferred session destruction to after a match is found.

### Round 2
**Tested**: Clearing the find-complete delegate before canceling a previous search to prevent stale callbacks.  
**Worked**: Delegate cleanup fits existing session patterns and avoids clearing the wrong handle.  
**Failed**: Runtime behavior not executed; no playtest performed.  
**Wrong Assumptions**: None observed during prototype.  
**Spec Changes**: Documented delegate cleanup when canceling active searches.

### Round 3
**Tested**: Added a listen-travel gate in `UEMRLobbySessionSubsystem` so hosting from standalone reopens the frontend map with `?listen` before creating the session.  
**Worked**: The flow aligns with UE listen-server requirements and should populate a valid session port before invite joins.  
**Failed**: Runtime behavior not executed; no playtest performed.  
**Wrong Assumptions**: None observed during prototype.  
**Spec Changes**: Added host listen-travel requirement and new affected files.

### Round 4
**Tested**: Validated connect string parsing in `UEMRLobbyInviteCodeSubsystem` to detect port 0 and treat it as `JoinFailed` before `ClientTravel`.  
**Worked**: Port validation uses UE URL parsing and prevents silent travel to invalid `IP:0`.  
**Failed**: Runtime behavior not executed; no playtest performed.  
**Wrong Assumptions**: None observed during prototype.  
**Spec Changes**: Added port 0 validation before client travel.

---

## Changelog

### v4
- Added connect string port validation to prevent travel to `IP:0`.

### v3
- Added listen-travel hosting requirements to fix port 0 connect strings.

### v2
- Added delegate cleanup note for canceled searches and Round 2 prototype validation.

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation for invite-code join fix.

---

## User Feedback
After implementation, joining by invite code still does not complete. Logs show JoinSession succeeds but the resolved connect string uses port 0, and the connection is closed:
LogTemp: [InviteCodeJoin] Start FindAndJoinSessionByInviteCode Code=60643 PC=BP_FrontendController_C_0
LogTemp: [InviteCodeJoin] StartFindSessions Code=60643 PC=BP_FrontendController_C_0
LogTemp: [InviteCodeJoin] FindSessionsComplete Success=1 Results=1
LogTemp: [InviteCodeJoin] Existing session detected. Destroying before join.
LogTemp: [InviteCodeJoin] DestroySessionComplete GameSession Success=1
LogTemp: [InviteCodeJoin] JoinSessionComplete GameSession Result=0
LogTemp: [InviteCodeJoin] ClientTravel to 192.168.1.60:0 (Absolute, non-seamless)
LogGlobalStatus: UEngine::Browse Started Browse: "192.168.1.60:0/Game/EmergencyRoom/Maps/FrontEndTestMap"
LogNet: Browse: 192.168.1.60:0/Game/EmergencyRoom/Maps/FrontEndTestMap
LogNet: UNetConnection::Close: [UNetConnection] RemoteAddr: 192.168.1.60:0, Name: IpConnection_6, Driver: Name:PendingNetDriver Def:GameNetDriver IpNetDriver_6, IsServer: NO, PC: NULL, Owner: NULL, UniqueId: INVALID, Channels: 3, Time: 2026.01.04-14.07.31
LogNet: UChannel::Close: Sending CloseBunch. ChIndex == 0. Name: [UChannel] ChIndex: 0, Closing: 0 [UNetConnection] RemoteAddr: 192.168.1.60:0, Name: IpConnection_6, Driver: Name:PendingNetDriver Def:GameNetDriver IpNetDriver_6, IsServer: NO, PC: NULL, Owner: NULL, UniqueId: INVALID
LogNet: DestroyNamedNetDriver: Name:PendingNetDriver Def:GameNetDriver IpNetDriver_6
LogExit: Name:PendingNetDriver Def:GameNetDriver IpNetDriver_6 shut down
LogPushModel: PushModel HandleCreation is now enabled
LogNet: InitBase PendingNetDriver (NetDriverDefinition GameNetDriver) using replication model Generic
LogInit: WinSock: Socket queue. Rx: 32768 (config 32768) Tx: 32768 (config 32768)
LogNet: Created socket for bind address: 0.0.0.0:0
LogNet: IpConnection_7 setting maximum channels to: 32767
PacketHandlerLog: Loaded PacketHandler component: Engine.EngineHandlerComponentFactory (StatelessConnectHandlerComponent)
LogHandshake: Stateless Handshake: NetDriverDefinition 'GameNetDriver' CachedClientID: 2
LogNet: Game client on port 0, rate 100000

---

## Blocker
<!-- Resolved in v3 with listen-travel hosting requirement -->
8. **Ensure host is a listen server before session creation**
   - In `UEMRLobbySessionSubsystem::HostLobbySession`, if the world net mode is `NM_Standalone`, reopen the current frontend map with `?listen` and set a flag `bPendingHostListenTravel`.
   - In `HandlePostLoadMap`, if `bPendingHostListenTravel` is set, refresh `PendingHostPlayerController` from the new world and call `CreateSessionInternal` (or `DestroySessionInternal` if a session already exists).
   - This ensures the session advertises a non-zero game port before invite-code joins attempt to connect.
