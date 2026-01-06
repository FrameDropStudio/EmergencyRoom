# Feature: fix-packaed-build

## Status: APPROVED

## Requirements

### Problem
In Shipping Windows packaged builds, the host never gets assigned to a lobby player slot after entering the lobby. The lobby screen appears, but the host slot stays empty/hidden. When a client joins, the client is assigned to the first slot (which should belong to the host). PIE/Standalone behave correctly.

### What the Player Can Do
- As host in a packaged build, after clicking "Lobby", the lobby loads and the host is assigned to the first slot with visible slot info (name/ready).
- When a client joins, they appear in the next available slot (host stays in slot 0).
- Slot info widgets become visible when their slot is occupied.
- Behavior matches PIE/Standalone for host + client.

### Acceptance Criteria
- Shipping Windows packaged build: host is assigned to a lobby slot immediately after entering lobby.
- Client joins are assigned to the next free slot (host stays in slot 0).
- Slot info widgets are visible for occupied slots.
- No regressions to PIE/Standalone lobby behavior.

### Out of Scope
- UI layout changes or new lobby features.
- Changes to character catalog/data asset handling.

### Open Questions
- Code uses OpenLevel listen travel when NetMode is NM_Standalone; confirm packaged host still follows this path (runtime logs if needed).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - Lobby button triggers session/level transition.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Decides between OpenLevel listen travel and online session creation; handles lobby presentation after map load.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Assigns lobby slots on PostLogin; handles pending player states.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - Slot registration/assignment and cache rebuild.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - Slot assignment and slot info widget visibility.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Binds UI to lobby game state/player states.

### Existing Patterns
- Slot registration happens in `AEMRLobbyPlayerSlot::BeginPlay` on server.
- Slot assignment happens in `AEMRLobbyGameMode::PostLogin`, with pending player list if no slots exist yet.
- `UEMRLobbySessionSubsystem::HostLobbySession` attempts OpenLevel listen travel if WorldType is Game/PIE/GamePreview in standalone net mode; otherwise it creates an online session.

### Terminology
- LobbyPlayerSlot = `AEMRLobbyPlayerSlot` actor representing a slot in the lobby scene.
- LobbyPlayerInfo = replicated data (name, ready, selection) on `AEMRPlayerState`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - add a helper declaration to assign slots for existing players at lobby start.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - call the helper in `BeginPlay` and implement server-side assignment for existing PlayerStates.

### Data Structures
```cpp
// EMRLobbyGameMode.h (private)
void AssignSlotsForExistingPlayers();
```

```cpp
// EMRLobbyGameMode.cpp
void AEMRLobbyGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (!HasAuthority())
    {
        return;
    }

    if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
    {
        LobbyGameState->OnLobbySlotRegistered.AddUObject(this, &AEMRLobbyGameMode::HandleLobbySlotRegistered);
        AssignSlotsForExistingPlayers();
        TryAssignPendingPlayers();
    }
}

void AEMRLobbyGameMode::AssignSlotsForExistingPlayers()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRLobbyGameState* LobbyGameState = GetLobbyGameState();
    if (!LobbyGameState)
    {
        return;
    }

    for (APlayerState* PlayerState : LobbyGameState->PlayerArray)
    {
        if (!PlayerState)
        {
            continue;
        }

        if (LobbyGameState->FindSlotForPlayer(PlayerState))
        {
            RemovePendingPlayerState(PlayerState);
            continue;
        }

        if (!LobbyGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
            continue;
        }

        RemovePendingPlayerState(PlayerState);
    }
}
```

### Implementation Steps
1. Add `AssignSlotsForExistingPlayers()` declaration to `AEMRLobbyGameMode` private section.
2. Implement `AssignSlotsForExistingPlayers()` in `EMRLobbyGameMode.cpp` to scan `LobbyGameState->PlayerArray` and assign slots server-side.
3. In `AEMRLobbyGameMode::BeginPlay`, after binding `OnLobbySlotRegistered`, call `AssignSlotsForExistingPlayers()` and `TryAssignPendingPlayers()`.
4. Keep `PostLogin` and `HandleLobbySlotRegistered` flow unchanged.

### WorldEvents
- `AEMRLobbyGameState::OnLobbySlotRegistered` is still the trigger for assigning any pending players.
- `AEMRLobbyGameState::AssignSlotToPlayer` mutates authoritative slot ownership and drives `AEMRLobbyPlayerSlot::AssignedPlayerState` replication.

### Critical Constraints
- Slot assignment must only happen on the server (`HasAuthority()`).
- Preserve current slot ordering: first available slot is used.
- Do not introduce client-side slot assignment or UI mutations.

### Edge Cases
- Lobby map has zero `AEMRLobbyPlayerSlot` actors: host remains pending; no crashes.
- Host PlayerState exists before `BeginPlay` (seamless travel): assignment still happens.
- Slots register before `BeginPlay`: pending players are assigned by the new BeginPlay pass.

### Acceptance Criteria
- Shipping Windows packaged build: host is assigned to a lobby slot immediately after entering lobby.
- Client joins are assigned to the next free slot (host stays in slot 0).
- Slot info widgets are visible for occupied slots.
- No regressions to PIE/Standalone lobby behavior.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] Lobby map uses `AEMRLobbyGameMode` (or BP derived) in packaged builds.
- [ ] `LobbyGameState->PlayerArray` contains the host PlayerState on the server when `BeginPlay` runs.
- [ ] `AEMRLobbyGameState::AssignSlotToPlayer` remains the single authoritative assignment path.
- [ ] BP_LobbyGameMode (or any derived BP) calls `Super::BeginPlay` so the new assignment pass runs.

---

## Rejected Approaches

### Approach: Assign slots from `AEMRLobbyGameState::RegisterLobbySlot`
**Tried**: Considered moving assignment into GameState when slots register.  
**Failed because**: GameMode should own authoritative slot assignment rules; moving to GameState increases coupling and mixes responsibilities.  
**Lesson**: Keep assignment policy in GameMode; use GameState only as data holder/replicator.

---

## Prototype Validation

### Round 1
**Tested**: Added `AssignSlotsForExistingPlayers()` and invoked it in `BeginPlay` after binding `OnLobbySlotRegistered`.  
**Worked**: Code compiles logically with existing APIs; handles existing PlayerStates and pending list in one pass.  
**Failed**: No runtime validation (packaged build not run in this environment).  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added BeginPlay assignment pass to ensure host slot assignment in packaged builds.

### Round 2
**Tested**: Re-applied the BeginPlay assignment pass to validate the API surface and header changes.  
**Worked**: No additional compile-time dependencies required beyond existing includes.  
**Failed**: No runtime validation (packaged build not run in this environment).  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit assumption about BP BeginPlay calling Super.

---

## Changelog

### v0
- Initial draft.

### v1
- Added technical specs, assumptions, rejected approach, and prototype validation round 1.

### v2
- Clarified map-load question, added BP BeginPlay assumption, and added prototype validation round 2.

---

## Blocker
