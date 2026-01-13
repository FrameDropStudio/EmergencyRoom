# Feature: Fix hub travel

## Status: APPROVED

## Requirements

### Problem
In packaged builds, clients travel from LobbyMap to HubMap but are not placed on a hub player slot, so they arrive without a proper seated/slot placement.

### What the Player Can Do
- When the lobby host starts the game, all players travel to the Hub.
- Each player is placed on a hub player slot on arrival.
- If no slot is available, the player still completes travel and remains unassigned until a slot becomes available, then gets assigned automatically.

### Acceptance Criteria
- After Lobby -> Hub travel, every connected player is placed on a hub player slot once a slot is available.
- This works in packaged builds for host and all clients.
- If slots are temporarily unavailable, players remain unassigned but are assigned automatically when slots register.
- No player is blocked from travel due to missing hub slots.

### Out of Scope
- Changing lobby UI flow or character selection.
- Adding new hub slots or changing hub map layout.
- Changing how players choose characters or readiness logic.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - logs “No available lobby slots” and manages lobby slot assignment; log message mentioned by user.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - assigns lobby slots on PostLogin and during BeginPlay; travel to hub is initiated here.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - assigns hub slots for players in BeginPlay/PostLogin and when hub slots register.
- `Source/LOD/Private/Framework/EMRHubGameState.cpp` - manages hub slot cache and assigns slots to player states.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - hub slot actor registers with game state and seats pawns when assigned.

### Existing Patterns
- Slot assignment is authoritative in GameState and triggered from GameMode on PostLogin, BeginPlay, and slot registration callbacks.
- Slot caches are rebuilt on GameState BeginPlay and maintained via Register/Unregister on slot actors.

### Terminology
- “Lobby slot” = `AEMRLobbyPlayerSlot` used in lobby map.
- “Hub slot” = `AEMRHubPlayerSlot` used in hub map.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - add seamless travel hook declaration for hub slot assignment.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - assign/queue hub slots for seamless-travel players on server.

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h
class AController;

class AEMRHubGameMode : public AGameModeBase
{
    // ...
    virtual void HandleSeamlessTravelPlayer(AController*& C) override;
    // ...
};

// Source/LOD/Private/Framework/EMRHubGameMode.cpp
void AEMRHubGameMode::HandleSeamlessTravelPlayer(AController*& C)
{
    Super::HandleSeamlessTravelPlayer(C);

    if (!HasAuthority() || !C)
    {
        return;
    }

    APlayerState* PlayerState = C->PlayerState;
    if (!PlayerState)
    {
        return;
    }

    if (AEMRHubGameState* HubGameState = GetHubGameState())
    {
        if (!HubGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
        }
    }
}
```

### Implementation Steps
1. In `AEMRHubGameMode` header, forward-declare `AController` and declare `HandleSeamlessTravelPlayer` override.
2. In `AEMRHubGameMode.cpp`, implement `HandleSeamlessTravelPlayer` to:
   - call `Super::HandleSeamlessTravelPlayer` first,
   - verify authority and valid `APlayerState`,
   - attempt `AssignSlotToPlayer`, and if it fails, add to `PendingPlayerStates`.
3. Keep existing `OnHubSlotRegistered` handling (already calls `TryAssignPendingPlayers`) so queued players get seated once slots register.

### WorldEvents
- **Hub seating (server)**: `AEMRHubGameMode::HandleSeamlessTravelPlayer` -> `AEMRHubGameState::AssignSlotToPlayer` -> `AEMRHubPlayerSlot::AssignPlayerState` -> `OnRep_AssignedPlayerState` updates clients.
- **Slot availability**: `AEMRHubPlayerSlot::BeginPlay` -> `AEMRHubGameState::RegisterHubSlot` -> `AEMRHubGameMode::HandleHubSlotRegistered` -> `TryAssignPendingPlayers`.

### Critical Constraints
- All hub slot assignment remains server-authoritative.
- Do not alter travel flow (still server travel with seamless travel in packaged builds).
- Do not assign slots on clients or from UI.

### Edge Cases
- `HandleSeamlessTravelPlayer` called with null controller or missing PlayerState: do nothing.
- Hub slots not yet registered when players arrive: players are queued in `PendingPlayerStates` and assigned when slots register.
- Player already assigned: `AssignSlotToPlayer` returns true and no pending entry is added.

### Acceptance Criteria
- After Lobby -> Hub travel, each connected player is seated in a hub slot once a slot is available.
- Works in packaged builds for host and clients.
- Players are not blocked from travel even if slots are temporarily unavailable.

---

## Assumptions
- [ ] Lobby -> Hub travel uses seamless travel in packaged builds, so `HandleSeamlessTravelPlayer` runs for existing players.
- [ ] Hub map uses `AEMRHubGameMode` (not overridden by a different GameMode that omits this logic).

---

## Rejected Approaches

### Approach: Override `PostSeamlessTravel` and re-run `AssignSlotsForExistingPlayers`
**Tried**: Considered reassigning slots by looping `PlayerArray` after seamless travel.
**Failed because**: It still depends on PlayerArray timing and doesn’t catch late-loaded controllers as reliably as `HandleSeamlessTravelPlayer`.
**Lesson**: Use the per-controller seamless travel hook for consistent server-side assignment.

### Approach: Poll for slots/players on a timer
**Tried**: Considered a periodic retry until all players are seated.
**Failed because**: Adds complexity and redundant work; existing slot-registered and pending lists already cover availability.
**Lesson**: Prefer event-driven assignment using existing delegates and pending queues.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added `HandleSeamlessTravelPlayer` override to `AEMRHubGameMode` and invoked `AssignSlotToPlayer` + pending queue on failure.
**Worked**: Code integrated cleanly with existing includes and pending list usage.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added seamless-travel hook to Technical Specs.

### Round 2
**Tested**: Temporarily bound to `OnRunPhaseChanged` to call `TryAssignPendingPlayers` when entering Hub phase.
**Worked**: Binding compiled cleanly with existing `EER_RunPhase` usage.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Kept the spec simpler; run-phase binding not required for the core issue.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for seamless travel seating fix.
- Documented prototype validation rounds and rejected approaches.

---

## Blocker
