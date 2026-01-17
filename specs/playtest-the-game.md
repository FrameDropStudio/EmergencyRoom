# Feature: Playtest the game

## Status: APPROVED

## Requirements

### Problem
Players want to playtest together over the internet (not just LAN), but the current lobby setup doesn’t reliably enable online sessions when launching outside Steam.

### What the Player Can Do
- Host a lobby and have friends join from different networks using the existing lobby flow.
- Join a friend’s lobby over the internet via invite code.
- Join a friend’s lobby over the internet via Steam friend invite.

### Acceptance Criteria
- Hosting a lobby makes it discoverable/joinable by friends over the internet (not LAN‑only).
- Joining via invite code succeeds across different networks.
- Joining via Steam friend invite succeeds across different networks.
- The playtest flow works when launching the game outside Steam, as long as the required Steam setup is present.

### Out of Scope
- Building new matchmaking features or a new lobby UI.
- Changing gameplay logic unrelated to session creation/joining.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Config/DefaultEngine.ini` - OnlineSubsystem + Steam settings and net driver configuration.
- `Moba.uproject` - Plugin enablement (needs OnlineSubsystemSteam if using Steam).
- `Config/DefaultGame.ini` - Lobby subsystem config for maps/connections.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Session creation/hosting logic (LAN vs online).
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Invite‑code search/join over OnlineSubsystem sessions.
- `Source/LOD/Private/Subsystems/EMRLobbyFriendsSubsystem.cpp` - Steam friends list and invite flow.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Invite code UI interactions.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Join/regenerate invite code RPCs.

### Existing Patterns
- Sessions are created/queried through OnlineSubsystem Session Interface in lobby subsystems.
- Invite codes are stored in session settings and used for session search.
- LAN is inferred when the subsystem is NULL/LAN, which disables presence/lobbies.

### Terminology
- Lobby session = OnlineSubsystem session created by `UEMRLobbySessionSubsystem`.
- Invite code = session setting `LobbyInviteCode` used to find a session.

---

## Technical Specs

### Affected Files
- `Moba.uproject` - enable `OnlineSubsystemSteam` plugin for runtime sessions.
- `Config/DefaultEngine.ini` - consolidate OnlineSubsystem/Steam settings and net driver configuration.

### Data Structures
No new C++ types or functions required. Configuration-only changes.

### Implementation Steps
1. Enable the `OnlineSubsystemSteam` plugin in `Moba.uproject`.
2. Consolidate `Config/DefaultEngine.ini` to a single `[OnlineSubsystem]` section with `DefaultPlatformService=Steam`.
3. Consolidate `Config/DefaultEngine.ini` to a single `[OnlineSubsystemSteam]` section with:
   - `bEnabled=true`
   - `SteamDevAppId=480` (dev/testing)
   - `bInitServerOnClient=true` (required for sessions)
4. Ensure `Config/DefaultEngine.ini` contains the Steam net driver wiring (single authoritative block):
   - `[/Script/Engine.GameEngine] +NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="OnlineSubsystemSteam.SteamNetDriver",DriverClassNameFallback="OnlineSubsystemUtils.IpNetDriver")`
   - `[/Script/OnlineSubsystemSteam.SteamNetDriver] NetConnectionClassName="OnlineSubsystemSteam.SteamNetConnection"`
5. Remove or disable any conflicting duplicate `[OnlineSubsystem]` / `[OnlineSubsystemSteam]` blocks that set Null or `bEnabled=false`.
6. If multiple `NetDriverDefinitions` blocks exist outside `[/Script/Engine.GameEngine]`, remove duplicates to avoid ambiguity.

### WorldEvents
None.

### Critical Constraints
- Do not change lobby/session C++ logic; only adjust plugin/config to activate Steam OSS for online sessions.
- Preserve existing invite code and friend invite flows.

### Edge Cases
- Steam client not running or not logged in: Steam OSS won’t initialize; sessions will fail to create/join.
- Launching outside Steam without `steam_appid.txt`: Steam OSS may fail to initialize.
- Duplicate or conflicting `DefaultPlatformService` entries cause OSS to fall back to Null/LAN.

### Acceptance Criteria
- Online sessions are created through Steam OSS (not Null/LAN) when hosting from the lobby.
- Invite-code join succeeds between users on different networks using Steam.
- Steam friend invite join succeeds between users on different networks.

---

## Assumptions
- [x] `OnlineSubsystemSteam` can be enabled via `Moba.uproject` without project build errors.
- [ ] The Steam OSS plugin is available in the local UE 5.7 installation.
- [ ] Consolidating OSS config to Steam will not break local PIE testing (or devs will use `-nosteam` when needed).
- [x] Removing duplicate Null/bEnabled=false OSS blocks is feasible without structural conflicts.

---

## Rejected Approaches
### Approach: Keep OnlineSubsystemNull and rely on LAN discovery
**Tried**: Considered leaving `DefaultPlatformService=Null`.
**Failed because**: LAN sessions won’t be discoverable across different networks; Steam invites won’t resolve.
**Lesson**: Internet playtesting requires a real online subsystem (Steam) instead of NULL/LAN.

### Approach: Add direct IP join flow
**Tried**: Considered bypassing Steam with direct IP connection.
**Failed because**: Out of scope and does not satisfy Steam friend invites/invite codes.
**Lesson**: The existing lobby flows are Steam‑backed; keep them and activate Steam OSS.

---

## Prototype Validation
### Round 1
**Tested**: Temporarily added `OnlineSubsystemSteam` plugin entry to `Moba.uproject` and appended a Steam OSS block to `Config/DefaultEngine.ini`.
**Worked**: Files accept the configuration changes without structural conflicts.
**Failed**: No runtime validation (Steam API/session flow not executed).
**Wrong Assumptions**: None detected.
**Spec Changes**: Added explicit plugin enablement + config consolidation steps and Steam net driver requirements.

### Round 2
**Tested**: Temporarily removed the `DefaultPlatformService=Null` and `bEnabled=false` duplicate blocks from `Config/DefaultEngine.ini`.
**Worked**: File remains structurally valid with single Steam OSS blocks.
**Failed**: No runtime validation (Steam session creation/join not executed).
**Wrong Assumptions**: None detected.
**Spec Changes**: Added explicit step to remove duplicate NetDriverDefinitions blocks if present.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for Steam OSS enablement and config consolidation.
- Captured prototype validation round 1 notes.

### v2
- Clarified net driver definition cleanup.
- Captured prototype validation round 2 notes.

---

## Blocker
