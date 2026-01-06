# Feature: Use Metahuman as player model

## Status: APPROVED

## Requirements

### Problem
Players can only choose simple character models in the lobby, but the game is moving to Metahumans that are more complex. Players need to select a Metahuman in the lobby and play as that same character in the Hub map.

### What the Player Can Do
- In the lobby, open character selection and cycle through a set of available Metahuman characters.
- See a preview of each Metahuman while browsing (a simplified preview is acceptable).
- Select a Metahuman and keep that choice while waiting in the lobby.
- Start the game and spawn in the Hub map as the chosen Metahuman.
- See other players in the lobby and Hub as the Metahumans they selected.

### Acceptance Criteria
- The lobby selection UI lets players browse multiple Metahumans and the preview updates for the chosen character.
- The lobby slot display updates to show each player’s chosen Metahuman.
- When the game starts and the Hub loads, each player’s in-game avatar matches their lobby selection.
- The selection replicates so all players see the correct choices.
- The selection persists between sessions.
- All Metahumans use the same collision size in gameplay regardless of proportions.
- If a saved or current selection is invalid, a default Metahuman is used without errors.

### Out of Scope
- No mixing or customizing individual body parts, faces, or clothing.
- No new character customization UI beyond the existing selection flow.
- No changes to gameplay abilities or balance based on character choice.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h` - Current character roster is a data asset with a single skeletal mesh and anim class per entry.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterDisplayActor.h` - Lobby slot display actor uses a single skeletal mesh component to show the selected character.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h` - Preview stage uses a single skeletal mesh component to render the lobby preview to a render target.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.h` - UI that cycles selection and drives preview updates.
- `Source/LOD/Public/Subsystems/EMRLobbyCharacterSelectionSubsystem.h` - Stores selection index, saves it, and applies it to the player state.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - Replicated lobby player info includes `SelectedCharacterIndex`.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Lobby slot listens to player info changes and updates the display actor.
- `Source/LOD/Public/SaveGame/EMRLobbyCharacterSelectionSaveGame.h` - SaveGame slot persists the selected character index.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - Starts the lobby game and travels to the Hub map.

### Existing Patterns
- Selection is an index into a lobby character catalog, stored in a local-player subsystem, saved to disk, and applied to replicated player state.
- Lobby visuals are updated via a display actor per slot and a preview stage that renders a render target for the UI.

### Terminology
- Lobby character catalog = the roster of available characters for selection.
- Lobby player info = replicated info struct carrying player name, ready state, and selected character.
- Preview stage = the offscreen actor used to render the character preview image.
- Lobby slot = the in-world representation of each player’s slot in the lobby.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h` - add a playable character class field to each lobby character definition.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterDisplayActor.h`
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` - spawn a Metahuman actor for lobby slot display when available.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h`
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - spawn a Metahuman actor for preview (fallback to preview mesh).
- `Source/LOD/Public/Framework/EMRHubGameMode.h`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - choose pawn class from catalog on spawn.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - same pawn class selection for Night Shift (keeps player model consistent across gameplay maps).
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h`
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - enable seamless travel so PlayerState selection persists to Hub.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - apply saved selection after map travel on local controllers.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - enforce consistent capsule size for all Metahumans.
- `Content/` data assets (Lobby character catalog) - assign Metahuman blueprint classes and optional preview meshes.

### Data Structures
```cpp
// Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h
USTRUCT(BlueprintType)
struct FLobbyCharacterDefinition
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FText DisplayName;

    // Metahuman playable class (must inherit AEMRPlayerCharacter).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TSubclassOf<AEMRPlayerCharacter> PlayerCharacterClass = nullptr;

    // Preview-only fallback (simple mesh is acceptable).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TSubclassOf<UAnimInstance> AnimClass = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FTransform RelativeTransform = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FRotator PreviewRotationOffset = FRotator::ZeroRotator;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FRotator SlotRotationOffset = FRotator::ZeroRotator;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

protected:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Collision")
    float FixedCapsuleRadius = 42.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Collision")
    float FixedCapsuleHalfHeight = 96.f;
};
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h (same in EMRNightShiftGameMode.h)
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Players")
TSoftObjectPtr<UEMRLobbyCharacterCatalog> PlayerCharacterCatalog;

virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
```

### Implementation Steps
1. Extend `FLobbyCharacterDefinition` with `PlayerCharacterClass` (Metahuman playable class). Keep `SkeletalMesh`/`AnimClass` as preview-only fallback for a simplified lobby preview.
2. Update `AEMRLobbyCharacterDisplayActor`:
   - Add a transient `TWeakObjectPtr<AActor>` to hold a spawned display actor.
   - In `ApplyCharacterDefinition`, if `PlayerCharacterClass` is set, spawn that class locally, attach to the display actor, disable collision/tick, and apply `RelativeTransform` + `SlotRotationOffset`.
   - If `PlayerCharacterClass` is not set, fall back to existing skeletal mesh display.
   - Destroy the previous spawned actor when selection changes or becomes invalid.
3. Update `AEMRLobbyCharacterPreviewStage`:
   - Add a transient `TWeakObjectPtr<AActor>` for the preview actor.
   - In `ApplyCharacterDefinition`, prefer spawning `PlayerCharacterClass` for preview (full Metahuman) and hide the preview mesh when used.
   - If no `PlayerCharacterClass`, use the existing skeletal mesh preview path.
   - Update `UpdateCameraForMesh` to compute bounds from the spawned actor when present; otherwise use `PreviewMesh->Bounds`.
4. Update `AEMRPlayerController::BeginPlay` (local only) to call `UEMRLobbyCharacterSelectionSubsystem::ApplySavedSelectionToPlayerState()` so the selection is re-applied after travel to Hub/NightShift.
5. Update `AEMRHubGameMode` and `AEMRNightShiftGameMode`:
   - Add `PlayerCharacterCatalog` soft reference.
   - Override `GetDefaultPawnClassForController_Implementation` to resolve the selected index from `AEMRPlayerState` into the catalog and return `Definition->PlayerCharacterClass`.
   - Fall back to `Super` when the catalog is missing, index invalid, or class is null.
6. Enable seamless travel in `AEMRLobbyGameMode` (set `bUseSeamlessTravel = true`) so PlayerState selection persists into the Hub map.
7. Enforce uniform collision size in `AEMRPlayerCharacter::BeginPlay` (or `OnConstruction`): call `GetCapsuleComponent()->SetCapsuleSize(FixedCapsuleRadius, FixedCapsuleHalfHeight, true);`.
8. Content updates in the editor:
   - Set `PlayerCharacterClass` for each catalog entry to a Metahuman blueprint that inherits `AEMRPlayerCharacter`.
   - Optionally set `SkeletalMesh`/`AnimClass` to a lightweight preview mesh if desired.

### WorldEvents
- `UEMRLobbyCharacterSelectionSubsystem::SetSelectionIndex` → `AEMRPlayerState::Server_SetLobbyCharacterIndex` → `AEMRPlayerState::OnLobbyPlayerInfoChanged` delegate.
- `AEMRLobbyPlayerSlot::HandleLobbyPlayerInfoChanged` listens to `OnLobbyPlayerInfoChanged` and updates `AEMRLobbyCharacterDisplayActor`.
- On Hub/NightShift spawn, `GetDefaultPawnClassForController_Implementation` uses `AEMRPlayerState::GetLobbyCharacterIndex` as the authoritative selection.

### Critical Constraints
- `PlayerCharacterClass` must inherit `AEMRPlayerCharacter` (required by `AEMRPlayerController` possession flow and GAS initialization).
- Pawn class selection must happen on the server (GameMode only).
- Lobby preview/display actor spawns are non-replicated cosmetic actors; never drive authoritative state from them.
- Capsule size is forced to fixed values regardless of Metahuman proportions.

### Edge Cases
- Catalog missing or empty: lobby preview clears and GameMode falls back to default pawn class.
- Selected index invalid: use default index (0) or fallback pawn class; do not crash.
- `PlayerCharacterClass` missing: keep existing skeletal mesh preview and default pawn class.
- Preview actor spawn fails: leave preview blank and log a warning once.
- Client travels to Hub before selection is re-applied: default pawn spawns; once selection replicates, the correct pawn class applies on next respawn (no hot-swap).

### Acceptance Criteria
- Lobby preview and lobby slot display show Metahuman selections (or simplified preview mesh when set).
- Selected Metahuman persists between sessions and applies after map travel.
- Hub/NightShift pawn class matches the selected Metahuman for each player.
- All Metahumans use the same collision capsule size in gameplay.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] Metahuman playable blueprints can be reparented to `AEMRPlayerCharacter` without breaking their rig or animations.
- [ ] The same `UEMRLobbyCharacterCatalog` asset is assigned in Hub and NightShift GameMode defaults.
- [ ] `UEMRLobbyCharacterSelectionSubsystem` persists across travel and can safely re-apply selection in Hub/NightShift.
- [ ] Enabling seamless travel in the lobby does not break existing session flow.
- [ ] Metahuman classes are available to clients (soft class load succeeds in cooked builds).
- [ ] Enforcing a fixed capsule size does not break interactions or existing animation offsets.

---

## Rejected Approaches

### Approach: Spawn a separate cosmetic Metahuman actor attached to the pawn (without changing pawn class)
**Tried**: Considered driving a cosmetic actor from the gameplay pawn.
**Failed because**: Metahuman animation expects Character-driven movement and pose; syncing animations would add complexity and risk desync.
**Lesson**: Use `AEMRPlayerCharacter`-derived Metahuman blueprints as the actual pawn class.

### Approach: Store class path in SaveGame instead of index
**Tried**: Considered saving `FSoftClassPath` for selection.
**Failed because**: Would require migrating existing saves and refactoring index-based selection logic.
**Lesson**: Keep index as the persisted selection and resolve it through the catalog.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added `PlayerCharacterClass` to the catalog; spawned actor instances in lobby preview/display; overrode `GetDefaultPawnClassForController_Implementation` in Hub/NightShift; re-applied selection in `AEMRPlayerController::BeginPlay`.
**Worked**: Code changes fit existing class boundaries and compile dependencies.
**Failed**: Not runtime-tested; preview camera needed bounds logic for spawned actors.
**Wrong Assumptions**: None observed in prototype.
**Spec Changes**: Added actor-spawn flow for preview/display, GameMode pawn selection, and fixed capsule enforcement.

### Round 2
**Tested**: Temporarily enabled `bUseSeamlessTravel` in `AEMRLobbyGameMode` and re-added `PlayerCharacterClass` in the catalog definition.
**Worked**: Lobby GameMode supports seamless travel flag and catalog extension without structural conflicts.
**Failed**: Not runtime-tested in a real lobby-to-hub travel.
**Wrong Assumptions**: None observed in prototype.
**Spec Changes**: Added seamless travel requirement and Lobby GameMode to affected files.

---

## Changelog

### v0
- Initial draft

### v1
- Added full technical specs for Metahuman player classes, lobby preview/display spawning, and gameplay pawn selection.

### v2
- Added lobby seamless travel requirement and round-2 validation notes.

---

## Blocker
