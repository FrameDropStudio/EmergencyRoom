# Feature: Refactor Hub PlayerController

## Status: APPROVED

## Requirements

### Problem
Players should transition from the lobby to the HubMap using the same player controller as NightShift maps, and while in the hub they should not be able to move (seated) but can still look around and interact with the hub selection UI.

### What the Player Can Do
- When the host clicks Start Game in the lobby, all players travel to the HubMap and the gameplay loop begins.
- In the HubMap, players can rotate the camera and interact with the EMRCommonHubNightShiftSelectionWidget.
- In the HubMap, players cannot move their character.
- NightShift maps continue to behave exactly as they do today.

### Acceptance Criteria
- Starting the game from the lobby reliably travels all connected players to HubMap.
- HubMap uses the standard EMR player controller (the same one used in NightShift maps), not a hub-specific controller.
- In HubMap, player movement is disabled while camera look input still works.
- Hub UI interaction (EMRCommonHubNightShiftSelectionWidget) remains functional.
- NightShift gameplay, inputs, and controller behavior are unchanged.

### Out of Scope
- Changes to NightShift maps, gameplay flow, or input behavior.
- Lobby UI changes beyond the existing Start Game flow.
- New hub seating animations or camera rigs.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Start Game click handler calls RequestStartGame.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Server_RequestStartGame triggers LobbyGameMode StartLobbyGame.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - StartLobbyGame calls TravelToHubLevel (ServerTravel to HubMap).
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` and `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Main player controller used in NightShift and hub UI flow.
- `Source/LOD/Public/Characters/Player/EMRHubPlayerController.h` and `Source/LOD/Private/Characters/Player/EMRHubPlayerController.cpp` - Hub-specific controller (currently empty) to be replaced in flow.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` and `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - Hub selection UI.

### Existing Patterns
- Lobby start flow goes: LobbyScreenWidget -> FrontendLobbyPlayerController -> LobbyGameMode -> ServerTravel to HubMap.
- Run phase/state binding and hub UI flow currently live in `AEMRPlayerController`.
- Hub seating uses `AEMRHubPlayerSlot` to attach pawns and disable movement.

### Terminology
- HubMap = hub level reached after lobby.
- NightShift = gameplay maps after hub selection.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Set hub default player controller to `AEMRPlayerController`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Block move input when the character is seated.
- `Content/EmergencyRoom/Framework/Hub/BP_HubGameMode.uasset` - Ensure PlayerControllerClass is `EMRPlayerController` if this BP overrides the C++ default.
- `Content/EmergencyRoom/Maps/HubMap.umap` - Verify map uses the hub GameMode with PlayerControllerClass set to `EMRPlayerController`.

### Data Structures
```cpp
// Source/LOD/Private/Framework/EMRHubGameMode.cpp
AEMRHubGameMode::AEMRHubGameMode()
{
    bUseSeamlessTravel = true;
    PlayerStateClass = ResolvePlayerStateClass();
    PlayerControllerClass = AEMRPlayerController::StaticClass();
}

// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::HandleMoveInput(const FInputActionValue& InputActionValue)
{
    if (bIsSeated)
    {
        return;
    }

    const FVector2D InputValue = InputActionValue.Get<FVector2D>();
    if (CachedPlayerController.IsValid() && !InputValue.IsNearlyZero())
    {
        // existing movement input logic
    }
}
```

### Implementation Steps
1. Set `PlayerControllerClass` to `AEMRPlayerController::StaticClass()` in `AEMRHubGameMode` constructor.
2. In editor assets, ensure `BP_HubGameMode` (if used by HubMap) does not override PlayerControllerClass to `EMRHubPlayerController` and instead uses `EMRPlayerController`.
3. Guard `AEMRPlayerCharacter::HandleMoveInput` so seated characters do not apply movement input.
4. Verify Hub selection UI still functions (confirm/cancel actions call `AEMRPlayerController::Server_SelectNightShiftByIndex`).
5. Regression check: NightShift maps still use `AEMRPlayerController` and movement works normally when not seated.

### WorldEvents
- None. This change relies on existing hub seating (slot assignment) and existing UI flow.

### Critical Constraints
- Do not modify NightShift gameplay flow or inputs when the player is not seated.
- Hub players must retain camera look input and UI interaction.
- Gameplay-authoritative movement restrictions remain server-driven (seat assignment and movement disable are server-side).

### Edge Cases
- HubMap uses a BP GameMode or map override that still forces `EMRHubPlayerController`, which would bypass the C++ default.
- A player joins late or before a hub slot is assigned; movement remains enabled until seated.
- If hub slots are missing or fewer than players, some players will not be seated and can move.

### Acceptance Criteria
- Starting the game from the lobby reliably travels all connected players to HubMap.
- HubMap uses the standard EMR player controller (the same one used in NightShift maps), not a hub-specific controller.
- In HubMap, player movement is disabled while camera look input still works.
- Hub UI interaction (EMRCommonHubNightShiftSelectionWidget) remains functional.
- NightShift gameplay, inputs, and controller behavior are unchanged.

---

## Assumptions
- [ ] HubMap uses `AEMRHubGameMode` or `BP_HubGameMode` that can be updated to use `AEMRPlayerController`.
- [ ] Hub player slots exist for each player and assign seats shortly after travel.
- [ ] `bIsSeated` is set only in hub seating flow and does not affect NightShift behavior.

---

## Rejected Approaches

### Approach: Keep EMRHubPlayerController and lock movement there
**Tried**: Considered maintaining `AEMRHubPlayerController` for HubMap and disabling movement in that controller.
**Failed because**: Requirement explicitly replaces hub controller usage with `AEMRPlayerController`.
**Lesson**: Hub-only controller logic should be folded into shared controller or seat state instead of maintaining a separate class.

### Approach: Disable all input via PlayerController
**Tried**: Considered `DisableInput` / `SetIgnoreMoveInput` in the controller on hub entry.
**Failed because**: Risks blocking UI interaction and diverging from seat-based server authority; also would affect any controller reuse beyond Hub.
**Lesson**: Seat state should be the source of truth for movement blocking, not a blanket input disable.

---

## Prototype Validation

### Round 1
**Tested**: Temporary C++ changes to (1) set `PlayerControllerClass = AEMRPlayerController::StaticClass()` in `AEMRHubGameMode` and (2) early-return in `AEMRPlayerCharacter::HandleMoveInput` when `bIsSeated`.
**Worked**: Changes were self-contained with existing includes; `bIsSeated` already replicates and is set by hub seating.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added explicit controller-class override and seated movement guard steps.

### Round 2
**Tested**: Re-applied the same two C++ edits and verified no additional dependencies were needed to compile logically.
**Worked**: No conflicts with existing code paths; seated guard impacts only seated characters.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Clarified edge cases around map/BP overrides and missing hub slots.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and validation round 1

### v2
- Refined edge cases and validation round 2

---

## Blocker

