# Feature: Fix Lobby Invite Code Join Session

## Status: DRAFT

## Requirements
- When a player enters a valid invite code in EMRFrontendLobbyScreenWidget, they must join the host’s session reliably.
- Use the invite code to find exactly one matching session (or handle multiple matches deterministically).
- If a prior session exists, destroy it before attempting to join.
- Prevent concurrent/overlapping FindSessions calls; only one active search at a time.
- If a new invite code search starts while another is running, cancel the previous search cleanly and ensure its completion does not affect the new request.
- When JoinSession completes successfully, the client must travel using a valid resolved address/port.
- On failure (find or join), provide a user-visible error message and keep the UI responsive.
- Log includes a stable correlation id per invite-code request to trace a single flow end-to-end.
- Ensure FindSessions completion delegates are bound/unbound correctly to avoid duplicate callbacks.
- Ensure JoinSession uses the latest valid search result (no stale session data).
- Validate the resolved connection string before client travel; never travel to port 0.
- Invalid/expired code yields a clear error and no join attempt.

## Technical Specs (Architect Round 1)
### Affected files
- Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h
- Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp
- Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp (optional UI error mapping)

### Implementation plan
1) Invite-join request tracking
- Add a monotonically increasing request id (uint32) and store the active request id.
- Include request id in all invite-code logs for end-to-end tracing.
- If a new request starts while another is in progress, update pending code/PC and allow the new request to supersede the old.

2) Safe cancel + delegate management for FindSessions
- Before starting a new search, clear any existing FindSessions delegate handle and call CancelFindSessions.
- Reset InviteCodeSearch only after delegates are cleared to avoid stale callbacks.
- Ensure FindSessionsComplete clears the handle that was actually registered.

3) Destroy-session gating
- Track whether a destroy is already in progress to avoid binding duplicate destroy delegates.
- If a destroy is in progress and a new request arrives, update pending code/PC and wait for the destroy to complete, then start search.

4) JoinSession safety
- Clear JoinSession delegate handle on completion.
- Validate resolved connect string and ensure a non-zero port before ClientTravel; if invalid, report JoinFailed and do not travel.

5) User-visible errors (optional)
- Keep current confirm modal for failures, but optionally map InvalidCode/NotFound/JoinFailed/SearchFailed to distinct UI messages if localization keys exist.

### Notes
- The current duplicate FindSessionsComplete callbacks are likely caused by replacing FindSessionsCompleteHandle without clearing the previous handle before cancelling the search.

## Technical Specs (Architect Round 2)
### Refinements
- Introduce explicit state flags: bInviteJoinInProgress, bDestroyInProgress, bSearchInProgress to prevent duplicate delegate bindings and to short-circuit stale callbacks.
- When cancelling a search, clear the FindSessionsComplete delegate handle before calling CancelFindSessions to prevent stale completion callbacks from firing.
- If a new invite join starts during destroy/search, update PendingInviteCode and PendingJoinPlayerController but avoid spawning additional destroy/search operations.

### Connect string validation
- Parse the resolved connect string via FURL and require Url.Port > 0 before ClientTravel.
- If the connect string is invalid or port is 0, broadcast JoinFailed and log the bad URL instead of traveling.

### Logging
- Prefix every invite-join log with a request id: [InviteCodeJoin][ReqId=%u] ...
- Log state transitions (destroying/searching/joining) with the same request id for easier correlation.
