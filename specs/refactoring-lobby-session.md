# Feature: Refactoring Lobby session

## Status: APPROVED

## Requirements
1) The Lobby flow must stay on the existing Frontend/Main Menu map at all times; no OpenLevel/ServerTravel to any Lobby map.
2) The “Lobby” button must create/host a Steam session in C++ while remaining on the Frontend map.
3) The Lobby UI must switch into a “Lobby state” on the same map, showing:
   - local player slot and readiness state
   - Steam friends list
   - invite flow for Steam friends
4) Steam invites must support standard join flow, allowing friends to connect to the hosted session.
5) Reuse existing Frontend framework classes (GameMode/GameState/PlayerController/etc.); do not create map-specific duplicates.
6) Add functionality via subsystems/components/services; Blueprints allowed only for UI layout/presentation.
7) Implementation should be 100% C++ for logic, including session creation, friend list, invites, and join handling.

## Out of Scope
- Creating or switching to a separate Lobby map.

---

## Context Notes

### Current Signals in Codebase
- Frontend map is `FrontEndTestMap` and **GlobalDefaultGameMode** is `BP_LobbyGameMode` in `Config/DefaultEngine.ini`.
- Lobby UI widgets already exist in C++: `UEMRFrontendLobbyScreenWidget`, `UEMRFrontendLobbySocialsScreenWidget`, `UEMRFrontendLobbyFriendListEntryWidget`.
- Lobby readiness data exists in `AEMRPlayerState` (`LobbyPlayerInfo`, `SetLobbyReady`).
- Session invite-code flow exists in C++ via `UEMRLobbyInviteCodeSubsystem` and `AEMRLobbyGameMode`/`AEMRLobbyGameState`.
- Friend list data object uses `FBPUniqueNetId` (Advanced Sessions plugin).

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendListEntryWidget.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendListEntryWidget.h`
- `Source/LOD/Public/UI/Frontend/Data/EMRListDataObjectLobbyFriend.h`
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h`
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp`
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h`
- `Source/LOD/Public/GAS/EMRTags.h`

---

## Technical Specs (Architect Pass 1)

### Core Design
Implement a **C++ lobby flow** on the existing Frontend map by moving all lobby logic into **subsystems/components** and wiring UI widgets to those systems. Avoid map travel, and avoid new map-specific GameMode/GameState/PlayerController classes.

### New/Updated Systems
Data structures (new):
```cpp
UENUM(BlueprintType)
enum class ELobbySessionState : uint8
{
    Idle,
    Creating,
    Hosting,
    Joining,
    Joined,
    Failed
};
```

1) **Lobby Session Subsystem** (new)
   - **Type**: `UGameInstanceSubsystem`
   - **Purpose**: Create/host/leave/join Steam sessions; handle session delegates; own lobby lifecycle state.
   - **Proposed name**: `UEMRLobbySessionSubsystem`
   - **Key responsibilities**:
     - `HostLobbySession(APlayerController* OwningPC)` (BlueprintCallable)
       - Create session (Steam presence, lobby enabled).
       - Start session on success.
       - Generate invite code and update session settings via `UEMRLobbyInviteCodeSubsystem`.
       - Update lobby state (invite code + hosting state).
     - `LeaveLobbySession(APlayerController* OwningPC)` / `DestroyLobbySession()`
     - `OnCreateSessionComplete`, `OnStartSessionComplete`, `OnDestroySessionComplete`, `OnJoinSessionComplete`
     - `OnSessionInviteAccepted` (Steam invite acceptance) -> `JoinSession` -> `ClientTravel`
     - Expose `OnLobbySessionStateChanged` multicast for UI and BP flow.
   - **Session settings**:
     - `bUsesPresence = true`, `bUseLobbiesIfAvailable = true` (Steam)
     - `bShouldAdvertise = true`, `bAllowJoinInProgress = true`
     - `bAllowJoinViaPresence = true`, `bAllowJoinViaPresenceFriendsOnly = false`
     - LAN query if subsystem is NULL / LAN
   - **Session name**: use existing `LobbySessionName` config (fallback `NAME_GameSession`).

2) **Lobby Friends Subsystem** (new)
   - **Type**: `ULocalPlayerSubsystem` (preferred) or `UGameInstanceSubsystem` if LocalPlayer not convenient.
   - **Purpose**: Pull Steam friends list in C++, expose friend data to UI, send invites in C++.
   - **Proposed name**: `UEMRLobbyFriendsSubsystem`
   - **Key responsibilities**:
     - `RequestFriendsList(APlayerController* OwningPC)` (BlueprintCallable)
       - `IOnlineFriends::ReadFriendsList` then `GetFriendsList`.
       - Convert to `UEMRListDataObjectLobbyFriend` items (name + `FBPUniqueNetId`).
     - `SendLobbyInvite(const FBPUniqueNetId& FriendId, APlayerController* OwningPC)`
       - Use `IOnlineSession::SendSessionInviteToFriend`.
       - Fallback: `IOnlineExternalUI::ShowInviteUI` if available.
     - Cache list items and broadcast `OnFriendsListUpdated`.

3) **Frontend GameMode/GameState** (new classes)
   - **Type**: `AEMRFrontendGameMode`, `AEMRFrontendGameState`
   - **Purpose**: Replace lobby-specific classes on the Frontend map while still hosting lobby logic.
   - **GameMode**:
     - Should not rely on map travel.
     - Should not auto-generate invite code on BeginPlay (handled by session subsystem).
   - **GameState**:
     - Owns replicated lobby state (`LobbyInviteCode`, `bIsLobbyHosting`).
     - Exposes delegates for UI updates similar to `AEMRLobbyGameState`.
   - `BP_FrontendGameMode` will be set on the Frontend map by the user.

### UI Wiring (C++)
1) **Lobby button (Main Menu)**
   - Replace Blueprint session creation and `OpenLevel` with:
     - `UEMRLobbySessionSubsystem::HostLobbySession`
     - On success, push lobby screen to frontend stack via `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync`.
   - Widget class resolved via `UEMRFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(EMRTags::UI::Widgets::LobbyScreen)`.

2) **`UEMRFrontendLobbyScreenWidget`**
   - Bind `CommonButton_InviteFriends` in `NativeOnInitialized()` to call `HandleSocialsButtonClicked()`.
   - `CommonButton_Ready`: call local `AEMRPlayerState::SetLobbyReady()` via owning PC/player state (no lobby-specific PC).
   - `CommonButton_RegenerateInviteCode`: call `UEMRLobbyInviteCodeSubsystem` (server-authoritative via subsystem or component).
   - `CommonButton_ValidateInviteCode`: call `UEMRLobbyInviteCodeSubsystem::FindAndJoinSessionByInviteCode`.
   - Subscribe to lobby invite code updates from lobby state container (GameState or component).

3) **`UEMRFrontendLobbySocialsScreenWidget`**
   - On activation or `NativeOnInitialized`, request friends list from `UEMRLobbyFriendsSubsystem`.
   - On `OnFriendsListUpdated`, call `SetFriendListItems()`.

4) **`UEMRFrontendLobbyFriendListEntryWidget`**
   - Replace `BP_OnInviteButtonClicked` as primary action:
     - Call `UEMRLobbyFriendsSubsystem::SendLobbyInvite` with `FBPUniqueNetId`.
   - Keep `BP_OnInviteButtonClicked` as optional UI hook if needed.

### Session Invite Acceptance (Steam)
- Register for `IOnlineSession::OnSessionInviteAccepted` (or AdvancedSessions equivalent).
- When invite accepted:
  - Call `JoinSession` on the accepted session result.
  - Resolve connect string and `ClientTravel` to host session (standard Steam join flow).
  - After travel completes, automatically push Lobby screen on the Frontend stack (post-load hook).

### Session Creation + Invite Code
- Move invite code generation from `AEMRLobbyGameMode::BeginPlay()` to **session creation success** in `UEMRLobbySessionSubsystem`.
- `UEMRLobbyInviteCodeSubsystem::UpdateSessionInviteCode()` should only be called when a valid session exists.
 - Lobby max player count: leave unset if possible; if the API requires a number, use **10**.

### Affected Files (initial)
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` (new)
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` (new)
- `Source/LOD/Public/Subsystems/EMRLobbyFriendsSubsystem.h` (new)
- `Source/LOD/Private/Subsystems/EMRLobbyFriendsSubsystem.cpp` (new)
- `Source/LOD/Public/Framework/Components/EMRLobbyStateComponent.h` (new, only if Frontend GameState is not `AEMRLobbyGameState`)
- `Source/LOD/Private/Framework/Components/EMRLobbyStateComponent.cpp` (new)
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendListEntryWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendListEntryWidget.cpp`
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` (guard/remove BeginPlay invite code)
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` (if reused by Frontend)

### Edge Cases
- Session creation fails: keep user on Main Menu; show confirm screen with error.
- Steam offline / subsystem unavailable: disable lobby host and friend list, show error.
- Friend list empty: show empty state (no error).
- Invite send failure: show confirm screen.
- Invite accepted while hosting: reject or leave current session before join.
- Invite code validation fails: show confirm screen (reuse existing string table key).

### Open Questions / Assumptions
- **Assumption A**: Frontend map will use `BP_FrontendGameMode` and `AEMRFrontendGameState` (user will set in map).
- **Assumption B**: The Lobby UI UMG assets are already wired to C++ widget classes and can be updated without changing layout-only Blueprint.
- **Resolved**: Prefer no max player count; if required by API, use **10**.

---

## User Feedback
- Create `FrontendGameMode` and `FrontendGameState` to replace lobby ones.
- Frontend map will be updated to use the new Frontend GameMode.
- Prefer no max player count; if required, use 10.
