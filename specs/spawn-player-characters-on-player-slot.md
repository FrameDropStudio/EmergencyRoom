# Feature: Spawn player characters on Player Slot

## Status: APPROVED

## Requirements

### Problem
Players are assigned to a lobby slot, but there is no 3D character representation on that slot. The lobby should visually show each player’s character standing on that slot, with an idle animation, and allow them to choose a character model.

### What the Player Can Do
- When a player enters the Lobby map and is assigned a slot, they see their 3D character standing on that slot.
- Players see other players’ characters on their respective slots.
- If no selection is made, the character shown uses a default model configured in the editor.
- From the lobby screen (lobby-only), a player can open a “Characters” panel.
- The Characters panel displays one 3D model at a time and allows swiping with left/right arrows to change the selection.
- The 3D model shown in the Characters panel is the same model displayed on the player’s lobby slot.
- When a player changes their selected model, the lobby slot updates instantly.
- The character selection persists between sessions and after the game is closed (per Steam account).

### Acceptance Criteria
- Every occupied lobby slot shows exactly one 3D character for its assigned player.
- The character appears after slot assignment without manual refresh.
- Characters play an idle animation while displayed in the lobby.
- The Characters panel shows one model at a time and left/right arrows change the selection.
- The model shown in the panel matches the model shown on the player’s slot.
- Changing the selection updates the slot’s displayed character for all players immediately.
- Clearing a slot removes the character from that slot.
- The selected model is restored when the player returns to the lobby in a future session (per Steam account).

### Out of Scope
- Complex customization beyond selecting a model (colors, gear, etc.).
- In-match spawning logic outside the lobby.
- Player control or movement of the lobby character.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Slot actor that tracks assigned PlayerState and exposes Blueprint events for slot assignment and lobby info changes.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - Handles slot assignment/clearing, listens to lobby player info changes, and updates slot UI widget visibility.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - Owns lobby slot registry and assigns slots to players.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Assigns players to slots on PostLogin and clears on Logout.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - Defines `FLobbyPlayerInfo` and replicates lobby info via `OnLobbyPlayerInfoChanged`.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h` - Widget used by slot actor to display player name/ready status.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Lobby screen widget where a new Characters button/panel is added.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Uses `UEMRUIManagerSubsystem` to push lobby sub-widgets.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - Primary widget stack push/pop pattern for frontend.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - Implementation of stack pushes; used by lobby screen.
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h` - Existing persisted settings pattern (Config).
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Implementation of settings persistence.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Lobby-only player controller for local lobby flow.
- `Config/DefaultEngine.ini` - Default game mode references `BP_LobbyGameMode`.
- `Config/DefaultGame.ini` - Lobby map configured at `/Game/EmergencyRoom/Maps/LobbyMap`.

### Existing Patterns
- Lobby slot assignment is server-authoritative and happens in `AEMRLobbyGameMode::PostLogin` via `AEMRLobbyGameState::AssignSlotToPlayer`.
- `AEMRLobbyPlayerSlot` uses Blueprint events `HandleSlotAssigned`, `HandleSlotCleared`, and `OnLobbyPlayerInfoChanged` to react to assignment and info changes.
- Slot UI visibility is toggled based on assigned player info and replicated `AssignedPlayerState`.
- Lobby UI sub-screens are pushed via `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` using `EMRTags::UI::WidgetStack::Frontend`.

### Terminology
- “Lobby slot” = `AEMRLobbyPlayerSlot` actor in the lobby map with an assigned `APlayerState`.
- “Lobby player info” = `FLobbyPlayerInfo` replicated data (currently name + ready status).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - extend lobby info with selection index + RPCs.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp` - implement selection update + replication notifications.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - expose character catalog reference for lobby.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - helper accessors (if needed).
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - spawn/track display actor per slot.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - spawn/update/destroy display actor on selection changes.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h` - new data asset with 4 character definitions.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterCatalog.cpp` - definition lookup.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterDisplayActor.h` - new actor that renders the selected mesh + anim.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` - replicate index and apply definition.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h` - local preview actor for UI panel (scene capture).
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - update preview mesh and render target.
- `Source/LOD/Public/Subsystems/EMRLobbyCharacterSelectionSubsystem.h` - per-local-player persistence and selection flow.
- `Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp` - save/load per Steam account.
- `Source/LOD/Public/SaveGame/EMRLobbyCharacterSelectionSaveGame.h` - save game payload.
- `Source/LOD/Private/SaveGame/EMRLobbyCharacterSelectionSaveGame.cpp` - optional (if constructor needed).
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - add Characters button + widget class.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - push/pop Characters panel.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.h` - new selection panel widget.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` - arrow navigation + selection apply.
- `Content/EmergencyRoom/UI/Frontend/Screens/Lobby/WBP_LobbyCharacterSelection.uasset` - BP widget for panel (bind to new C++ widget).
- `Content/EmergencyRoom/Lobby/DA_LobbyCharacterCatalog.uasset` - data asset listing 4 models.
- `Content/EmergencyRoom/Lobby/BP_LobbyCharacterDisplayActor.uasset` - BP subclass for display actor (optional overrides).
- `Content/EmergencyRoom/Lobby/BP_LobbyCharacterPreviewStage.uasset` - actor placed in LobbyMap for UI preview capture.
- `Content/EmergencyRoom/Maps/LobbyMap.umap` - place preview stage actor.

### Data Structures
```cpp
USTRUCT(BlueprintType)
struct FLobbyCharacterDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TSubclassOf<UAnimInstance> AnimClass = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    FTransform RelativeTransform = FTransform::Identity;
};

UCLASS(BlueprintType)
class LOD_API UEMRLobbyCharacterCatalog : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    TArray<FLobbyCharacterDefinition> Characters;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|Characters")
    int32 DefaultCharacterIndex = 0;

    const FLobbyCharacterDefinition* GetCharacterDefinition(int32 Index) const;
};

USTRUCT(BlueprintType)
struct FLobbyPlayerInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Lobby")
    FText PlayerName = FText::GetEmpty();

    UPROPERTY(BlueprintReadWrite, Category = "Lobby")
    bool bIsPlayerReady = false;

    UPROPERTY(BlueprintReadWrite, Category = "Lobby")
    int32 SelectedCharacterIndex = INDEX_NONE;
};

UCLASS()
class LOD_API AEMRPlayerState : public APlayerState, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby")
    int32 GetLobbyCharacterIndex() const { return LobbyPlayerInfo.SelectedCharacterIndex; }

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void SetLobbyCharacterIndex(int32 NewIndex);

private:
    UFUNCTION(Server, Reliable)
    void Server_SetLobbyCharacterIndex(int32 NewIndex);
};

UCLASS()
class LOD_API AEMRLobbyCharacterDisplayActor : public AActor
{
    GENERATED_BODY()

public:
    AEMRLobbyCharacterDisplayActor();

    void SetCharacterIndex(int32 NewIndex);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lobby|Characters")
    TObjectPtr<USkeletalMeshComponent> MeshComponent;

    UPROPERTY(ReplicatedUsing = OnRep_CharacterIndex)
    int32 CharacterIndex = INDEX_NONE;

    UFUNCTION()
    void OnRep_CharacterIndex();

private:
    void ApplyCharacterDefinition();
};

UCLASS()
class LOD_API UEMRLobbyCharacterSelectionSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    int32 SelectedCharacterIndex = INDEX_NONE;
};

UCLASS()
class LOD_API UEMRLobbyCharacterSelectionSubsystem : public ULocalPlayerSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    int32 GetCurrentSelectionIndex() const { return CurrentSelectionIndex; }
    void SetSelectionIndex(int32 NewIndex);
    void ApplySavedSelectionToPlayerState();

    DECLARE_MULTICAST_DELEGATE_OneParam(FOnLobbyCharacterSelectionChanged, int32);
    FOnLobbyCharacterSelectionChanged OnSelectionChanged;

private:
    FString GetSaveSlotName() const;
    void LoadSelection();
    void SaveSelection();

    int32 CurrentSelectionIndex = INDEX_NONE;
};

UCLASS(Abstract, BlueprintType)
class LOD_API UEMRFrontendLobbyCharacterSelectionWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeOnActivated() override;

private:
    void HandleLeftClicked();
    void HandleRightClicked();
    void RefreshPreview();

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Left;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Right;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Close;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_CharacterName;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UImage> Image_CharacterPreview;

    int32 CurrentIndex = INDEX_NONE;
};

UCLASS()
class LOD_API AEMRLobbyCharacterPreviewStage : public AActor
{
    GENERATED_BODY()

public:
    AEMRLobbyCharacterPreviewStage();
    void SetCharacterIndex(int32 NewIndex);
    UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USkeletalMeshComponent> PreviewMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneCaptureComponent2D> SceneCapture;

    UPROPERTY(EditDefaultsOnly, Category = "Lobby|Characters")
    TObjectPtr<UTextureRenderTarget2D> RenderTarget;
};
```

### Implementation Steps
1. Add `UEMRLobbyCharacterCatalog` + `FLobbyCharacterDefinition` and create `DA_LobbyCharacterCatalog` with 4 models (mesh + anim + optional transform + display name).
2. Extend `FLobbyPlayerInfo` with `SelectedCharacterIndex` and add `SetLobbyCharacterIndex` + `Server_SetLobbyCharacterIndex` in `AEMRPlayerState`.
3. Add `LobbyCharacterCatalog` reference to `AEMRLobbyGameState` (EditDefaultsOnly), expose `GetLobbyCharacterCatalog()`.
4. Implement `AEMRLobbyCharacterDisplayActor` that applies catalog definition based on replicated `CharacterIndex`.
5. Update `AEMRLobbyPlayerSlot` to spawn a display actor on assignment (server only), attach to slot, and update `CharacterIndex` whenever lobby info changes; destroy on clear.
6. Implement `UEMRLobbyCharacterSelectionSaveGame` + `UEMRLobbyCharacterSelectionSubsystem`:
   - Load per Steam account (SaveGame slot name uses `UniqueNetId->ToString()`).
   - Save whenever selection changes.
   - Apply saved selection to local `AEMRPlayerState` when lobby screen initializes.
7. Add `UEMRFrontendLobbyCharacterSelectionWidget`:
   - Left/right arrow changes index (wrap 0..3).
   - On change: call subsystem `SetSelectionIndex`, update `AEMRPlayerState` via `SetLobbyCharacterIndex`.
8. Add `AEMRLobbyCharacterPreviewStage` actor (non-replicated) placed in LobbyMap:
   - SceneCapture renders to `RenderTarget`.
   - Widget uses `RenderTarget` on `Image_CharacterPreview`.
9. Update `UEMRFrontendLobbyScreenWidget` with `CommonButton_Characters` and handler to push the Characters panel to `EMR.UI.WidgetStack.Frontend`.
10. In editor: wire up button, create `WBP_LobbyCharacterSelection`, assign `CharactersWidgetClass`, add preview stage actor to LobbyMap, and assign catalog asset reference in LobbyGameState defaults.

### WorldEvents
- `UEMRFrontendLobbyCharacterSelectionWidget` -> `UEMRLobbyCharacterSelectionSubsystem::SetSelectionIndex(NewIndex)` (local).
- Subsystem saves selection and calls `AEMRPlayerState::SetLobbyCharacterIndex(NewIndex)` (client -> server RPC).
- Server mutates `LobbyPlayerInfo.SelectedCharacterIndex`, triggers `OnLobbyPlayerInfoChanged` and replication.
- `AEMRLobbyPlayerSlot` (server) updates its display actor’s replicated `CharacterIndex`.
- Clients receive replicated display actor index and apply mesh/anim from catalog.

### Critical Constraints
- Only the server spawns/destroys lobby character display actors; clients never spawn authoritative lobby characters.
- UI widgets must not mutate authoritative world state directly; selection changes go through `AEMRPlayerState` RPC.
- Selection index must be validated against catalog bounds; invalid indices fall back to catalog default.
- Character selection persistence must be keyed by Steam `FUniqueNetId` string to be per-account.
- Lobby preview stage is local-only and must not replicate.

### Edge Cases
- Catalog missing or empty: show no character and disable left/right controls; log warning.
- Selected index out of range or `INDEX_NONE`: use `DefaultCharacterIndex`.
- Steam/OnlineSubsystem unavailable: use a fallback save slot name (e.g., `LobbyCharSelection_LocalUser`) and warn once.
- PlayerState not yet available when lobby screen initializes: subsystem retries until available (short timer).
- Slot assigned after selection already set: display actor should update on first lobby info change.

### Acceptance Criteria
- Occupied slots display one animated character corresponding to the player’s current selection.
- Selection changes update the slot’s displayed character immediately for all players.
- Characters panel shows a 3D model preview and arrow navigation updates the preview.
- Selection persists per Steam account across sessions and game restarts.
- Empty slots show no character.

---

## Assumptions
- [ ] `ARCHITECTURE.md` is missing; no additional architectural constraints apply beyond current code patterns.
- [ ] Lobby map uses `AEMRLobbyGameMode` / `AEMRLobbyGameState` and contains `AEMRLobbyPlayerSlot` actors.
- [ ] Four character meshes + idle anim BPs will be assigned in `DA_LobbyCharacterCatalog` in editor.
- [ ] UI widget stack tag `EMR.UI.WidgetStack.Frontend` is valid in the lobby UI layout.
- [ ] OnlineSubsystem provides a valid `FUniqueNetId` for Steam accounts in lobby.

---

## Rejected Approaches
- **Approach: Store selection in `UEMRGameUserSettings` only**
  - **Failed because** it is per-machine, not per Steam account.
  - **Lesson** persistence must be keyed by account id.
- **Approach: Add a skeletal mesh component directly to `AEMRLobbyPlayerSlot`**
  - **Failed because** it requires manual component placement/transform tuning in every slot blueprint and risks conflicting with existing slot BP setups.
  - **Lesson** a spawned display actor reduces per-slot editor work.

---

## Prototype Validation
### Round 1
**Tested**: Extended `FLobbyPlayerInfo` with a `SelectedCharacterIndex` field and referenced it from `AEMRLobbyPlayerSlot::HandleLobbyPlayerInfoChanged`.  
**Worked**: The slot update point is already centralized in `HandleLobbyPlayerInfoChanged`, making it a safe hook for selection changes.  
**Failed**: No compilation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added `SelectedCharacterIndex` to lobby player info and used it as the replication source for slot visuals.

### Round 2
**Tested**: Added a `LobbyCharacterCatalog` reference accessor to `AEMRLobbyGameState` to verify the GameState as the shared catalog source.  
**Worked**: `AEMRLobbyGameState` is already referenced by lobby UI and slot logic, making it a stable access point.  
**Failed**: No compilation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Confirmed catalog ownership in `AEMRLobbyGameState` as the single source for UI + slot display.

---

## Changelog
### v2
- Added Round 2 validation and confirmed catalog source in GameState.

### v1
- Added lobby character selection catalog, persistence, UI panel, and display actor spec.

### v0
- Initial draft

---

## Blocker
