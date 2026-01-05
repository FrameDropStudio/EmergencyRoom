# Feature: Fix Lobby Session Join

## Status: APPROVED

## Requirements
- When a player enters an invite code and clicks Validate, they must join the target session successfully.
- Eliminate or prevent the warning: “Unable to perform seamless travel because TravelType was 0, not TRAVEL_Relative”.
- Ensure travel/join uses the correct travel type and path so seamless travel is valid.
- Preserve existing lobby/session UX (no new UI flows unless required).
- Provide clear error feedback if the invite code is invalid or the session cannot be joined.
- Do not regress existing session creation or hosting behavior.

## Technical Specs
- Update session join travel calls to avoid seamless travel with TRAVEL_Absolute.
- Use non-seamless travel for invite-code and session-subsystem joins (keep absolute connect string).
- Keep existing UI error flow; rely on existing failure handling and confirm screen.

### Affected Files
- Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp
- Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp

### Implementation Steps
1. In `UEMRLobbyInviteCodeSubsystem::HandleJoinSessionComplete`, change `ClientTravel(..., TRAVEL_Absolute, true, ...)` to non-seamless (`bSeamless = false`).
2. In `UEMRLobbySessionSubsystem::HandleJoinSessionComplete`, change `ClientTravel(..., TRAVEL_Absolute, true, ...)` to non-seamless (`bSeamless = false`).
3. Verify no other seamless travel expectations are tied to invite-code joins (Hub/NightShift flows remain unchanged).

### Notes / Assumptions
- Joining a session via invite code should use absolute travel without seamless travel.
- Existing error modal shown on non-successful join is acceptable for “clear error feedback”.
