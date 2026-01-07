# Feature: Fix player spawn in Hub

## Status: DRAFT

## Requirements

### Problem
Players choose a character in the lobby, but when they arrive in the Hub map they spawn as the Hub's default pawn instead of their chosen character. Selection should also lock once a player is marked ready.

### What the Player Can Do
- The player selects a character in the Lobby character selection screen.
- The player can change their selection while they are not ready.
- When the player marks themselves ready, their selection becomes locked.
- If the player becomes not-ready again, their selection unlocks immediately.
- When the lobby host starts the game and everyone travels to the Hub, each player spawns at a Hub player slot as their selected character.

### Acceptance Criteria
- Each player's Hub pawn matches the character they selected in the lobby.
- This works for host and all clients in the same session.
- If a player has not made a selection, a reasonable default character is used instead of the Hub default pawn.
- Once a player is ready, they cannot change their character selection until they are unready.
- Toggling not-ready immediately re-enables character selection.

### Out of Scope
- Changing the Lobby UI flow or adding new character selection UI.
- Changing how Hub seats/slots are assigned.
- Adding new characters or assets.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - holds `FLobbyPlayerInfo` with `SelectedCharacterIndex` and replication to clients.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - applies saved selection to player state when lobby screen initializes.
- `Source/LOD/Public/Subsystems/EMRLobbyCharacterSelectionSubsystem.h` - local player subsystem managing current character selection.
- `Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp` - writes selection to `AEMRPlayerState` via `SetLobbyCharacterIndex`.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Hub GameMode overrides pawn selection.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - `GetDefaultPawnClassForController` uses Lobby character catalog + player's selected index.
- `Source/LOD/Public/Framework/EMRHubPlayerSlot.h` - seating/slot assignment for Hub players.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - seats pawn at slot when assigned.

### Existing Patterns
- Lobby selection is stored on `AEMRPlayerState` and replicated.
- Hub pawn class selection uses `UEMRLobbyCharacterCatalog` and player's selected index in `GetDefaultPawnClassForController`.

### Terminology
- "Lobby character catalog" = `UEMRLobbyCharacterCatalog` with `FLobbyCharacterDefinition` and `PlayerCharacterClass`.
- "Hub player slot" = `AEMRHubPlayerSlot` seating assignment in Hub map.

---

## User Feedback
- Hub spawn works, but the player character does not match the Hub player slot arrow rotation after travel.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - ensure Hub uses `AEMRPlayerState` and resolve invalid character index to catalog default.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp` - block character index changes while ready (server authoritative).
- `Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp` - prevent client-side selection changes while ready.

### Data Structures
```cpp
// Source/LOD/Private/Framework/EMRHubGameMode.cpp
AEMRHubGameMode::AEMRHubGameMode()
{
    bUseSeamlessTravel = true;
    PlayerStateClass = AEMRPlayerState::StaticClass();
}

UClass* AEMRHubGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    const AEMRPlayerState* EMRPlayerState = InController ? InController->GetPlayerState<AEMRPlayerState>() : nullptr;
    const UEMRLobbyCharacterCatalog* Catalog = PlayerCharacterCatalog.LoadSynchronous();
    if (EMRPlayerState && Catalog)
    {
        int32 SelectedIndex = EMRPlayerState->GetLobbyCharacterIndex();
        if (!Catalog->Characters.IsValidIndex(SelectedIndex))
        {
            SelectedIndex = Catalog->DefaultCharacterIndex;
        }

        if (const FLobbyCharacterDefinition* Definition = Catalog->GetCharacterDefinition(SelectedIndex))
        {
            if (Definition->PlayerCharacterClass)
            {
                return Definition->PlayerCharacterClass;
            }
        }
    }

    return Super::GetDefaultPawnClassForController_Implementation(InController);
}

// Source/LOD/Private/Characters/Player/EMRPlayerState.cpp
void AEMRPlayerState::SetLobbyCharacterIndex(int32 NewIndex)
{
    if (!HasAuthority())
    {
        Server_SetLobbyCharacterIndex(NewIndex);
        return;
    }

    if (LobbyPlayerInfo.bIsPlayerReady)
    {
        return;
    }

    // existing validation + update flow remains
}

// Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp
void UEMRLobbyCharacterSelectionSubsystem::SetSelectionIndex(int32 NewIndex)
{
    const ULocalPlayer* LocalPlayer = GetLocalPlayer();
    APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
    const AEMRPlayerState* EMRPlayerState = PlayerController ? PlayerController->GetPlayerState<AEMRPlayerState>() : nullptr;
    if (EMRPlayerState && EMRPlayerState->IsLobbyReady())
    {
        return;
    }

    // existing selection set flow remains
}
```

### Implementation Steps
1. In `AEMRHubGameMode` constructor, set `PlayerStateClass = AEMRPlayerState::StaticClass()` to ensure lobby selection data exists in Hub.
2. In `AEMRHubGameMode::GetDefaultPawnClassForController_Implementation`, resolve invalid/none selection indices to `UEMRLobbyCharacterCatalog::DefaultCharacterIndex` before selecting `PlayerCharacterClass`.
3. In `AEMRPlayerState::SetLobbyCharacterIndex`, early-return if `LobbyPlayerInfo.bIsPlayerReady` is true to enforce server-side selection lock.
4. In `UEMRLobbyCharacterSelectionSubsystem::SetSelectionIndex`, block selection changes when the owning player's `IsLobbyReady()` is true to keep client-side UI from changing selection while locked.

### WorldEvents
- **LobbyPlayerInfo change** (server): `AEMRPlayerState::SetLobbyReady` and `AEMRPlayerState::SetLobbyCharacterIndex` mutate `LobbyPlayerInfo`, then call `UpdateLobbyPlayerInfo` → `OnRep_LobbyPlayerInfo` → `OnLobbyPlayerInfoChanged` delegate. This is the authoritative state broadcast used by lobby UI/slots.
- **Hub spawn selection** (server): `AEMRHubGameMode::GetDefaultPawnClassForController_Implementation` consumes `LobbyPlayerInfo.SelectedCharacterIndex` to select the pawn class before spawn.

### Critical Constraints
- Server remains authoritative for lobby selection state; clients must not bypass server locks.
- Do not change lobby UI flow or hub seating logic.
- If character catalog is missing or empty, fall back to `Super::GetDefaultPawnClassForController_Implementation`.

### Edge Cases
- `SelectedCharacterIndex` is `INDEX_NONE` or out of range → use `DefaultCharacterIndex`.
- `PlayerCharacterCatalog` is null/empty → fall back to default pawn selection.
- `AEMRPlayerState` missing on controller → fall back to default pawn selection.
- Ready toggled off → selection changes should be accepted immediately.

### Acceptance Criteria
- Each player's Hub pawn matches their lobby selection when available.
- If a player has no valid selection, Hub uses the catalog default character class.
- While ready, selection changes are rejected on server and client.
- When unready, selection changes are accepted again.

---

## Assumptions
- [ ] `PlayerCharacterCatalog` is assigned on the Hub GameMode (BP or defaults).
- [ ] Hub GameMode is not overridden to use a different PlayerState class than `AEMRPlayerState`.

---

## Rejected Approaches

### Approach: Pass selection via travel URL options
**Tried**: Considered encoding selection in `ServerTravel` URL params.
**Failed because**: Lobby travel explicitly avoids client-side `ClientTravel` and URL params are not suitable for per-player selection in a multiplayer session.
**Lesson**: Keep selection authoritative in replicated PlayerState rather than travel params.

### Approach: Store per-player selection in GameInstance
**Tried**: Considered caching selection in a GameInstance subsystem for reuse after travel.
**Failed because**: GameInstance is not per-player authoritative on server for remote clients; would still require replication from clients.
**Lesson**: PlayerState replication is the correct authority surface for per-player selection.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary guards in `AEMRPlayerState::SetLobbyCharacterIndex` and `UEMRLobbyCharacterSelectionSubsystem::SetSelectionIndex`, plus default-index fallback in `AEMRHubGameMode::GetDefaultPawnClassForController_Implementation`.
**Worked**: Changes applied cleanly without additional includes or API changes.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added server/client selection lock and default index fallback.

### Round 2
**Tested**: Temporarily set `PlayerStateClass = AEMRPlayerState::StaticClass()` in `AEMRHubGameMode` constructor.
**Worked**: Change applied cleanly; no additional dependencies required.
**Failed**: No runtime validation performed; BP overrides not verified.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added PlayerStateClass enforcement in Hub GameMode.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation notes

---

## Blocker
