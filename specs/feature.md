# Feature: Feature

## Status: DRAFT

## Requirements

### Problem
Players can enter a valid invite code on the lobby screen and press Validate, but do not join the target lobby, leaving them stuck without clear resolution.

### What the Player Can Do
- Enter an invite code on the lobby screen and press Validate to attempt joining another lobby.
- Join the target lobby when the code is valid and active.
- Receive a clear failure outcome when the join attempt fails (invalid code, search failure, join failure).
- Retry with another code after a failed attempt.
- Remain in the current lobby until a successful join completes.
- Keep the invite code input unchanged after a failed attempt.
- Trigger only one join attempt per Validate click (no overlapping attempts from a single click).
- Click Validate again during an in-progress attempt and have it be ignored.

### Acceptance Criteria
- A valid, active invite code results in the player joining the corresponding lobby.
- The player stays in their current lobby until the join succeeds; they are not removed on failure.
- Invalid or inactive codes show a clear failure message without leaving the current lobby.
- Join failures that are not invalid-code are communicated distinctly (search failed vs join failed).
- Failure messaging uses the existing string table formatting pattern (text configured in Unreal Editor).
- The invite code input is preserved after a failed attempt.
- A single Validate click results in a single join attempt; repeated clicks during an in-progress attempt are ignored.
- The player can try another invite code after a failed attempt.

### Out of Scope
- Changes to invite code generation or regeneration behavior.
- New matchmaking or server browser UX.
- UI redesign beyond messaging needed to communicate join success or failure.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `specs/fix-invite-code-lobby-join-session.md` - existing draft requirements for this issue (best starting point).
- `specs/create-join-lobby-code.md` - original invite code feature spec with UI/flow details.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - lobby screen validate button wiring (referenced in specs; source not present in this workspace).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - validate click handling flow (referenced in specs; source not present in this workspace).
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - player-facing request to join by invite code (referenced in specs; source not present in this workspace).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - join request routing (referenced in specs; source not present in this workspace).
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - invite-code search/join entry point (referenced in specs; source not present in this workspace).
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - session search/join behavior (referenced in specs; source not present in this workspace).

### Existing Patterns
- Lobby screen Validate button initiates the join-by-code flow from the UI.
- Failure outcomes are surfaced via a confirmation modal on the UI.
- Join-by-code flow uses a session search keyed by invite code.
- String table formatting is used for confirmation text.

### Terminology
- "Lobby Screen" = the lobby UI where the invite code is entered.
- "Validate" = the action used to attempt joining via invite code.
- "Confirm Screen" = the modal used to report failures to the player.
