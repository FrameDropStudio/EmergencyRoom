o# Feature: Create PlayerInfo widget

## Status: APPROVED

## Requirements

### Problem
Players in the Lobby cannot see which player occupies each slot or whether that player is ready.

### What the Player Can Do
- On the Lobby map, each occupied player slot shows the player’s name and current ready status.
- When a player joins or leaves the lobby, the slot’s display updates to match.
- When any player toggles ready from the lobby screen, the ready status shown on their slot updates for everyone.

### Acceptance Criteria
- Each occupied lobby slot displays the correct player name and ready status as text.
- Ready status starts as “not ready” when a player joins the lobby.
- Toggling the Ready button updates the status in all clients without needing a refresh.
- Empty slots do not show the PlayerInfos widget at all.
- Player names and ready status are visible to all players in the lobby.
- Ready status text is driven by a `CommonTextBlock` defined in the widget (text set in editor).

### Out of Scope
- Changes to lobby session flow, matchmaking, or the Ready button’s behavior.
- Additional player metadata (portrait, level, rank, etc.) beyond name and ready status.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Slot actor exposes lobby info and BP events for info changes.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - Binds to PlayerState and forwards lobby info changes.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` - `FLobbyPlayerInfo` includes `PlayerName` and `bIsPlayerReady`.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp` - Replicates lobby info and broadcasts changes.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - Ready button lives here.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Ready button calls `ToggleLobbyReady()`.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - Exposes `ToggleLobbyReady()`.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Sets lobby ready state on PlayerState.
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - Registers/assigns lobby slots.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Example of a world-space `UWidgetComponent` on an actor.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Caches widget components via `TInlineComponentArray`.
- `Source/LOD/Public/UI/Interaction/EMRInteractableNameWidget.h` - Simple widget with text update/clear functions.

### Existing Patterns
- Lobby slots listen for `OnLobbyPlayerInfoChanged` and forward to a Blueprint event.
- Widget components can be cached by scanning actor components (see `EMRInteractableComponent`).

### Terminology
- LobbyPlayerSlot, LobbyPlayerInfo, LobbyScreen, Ready button, Lobby map.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - add cached widget references and update helpers.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` - cache existing widget component, update, and clear it.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h` - new widget class for name/ready text.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.cpp` - implement text update logic.
- Lobby slot blueprint(s) in Content (e.g., BP_LobbyPlayerSlot) - set widget component transform and widget class.
- Player info widget blueprint in Content (e.g., WBP_PlayerSlotInfos) - bind text blocks and set ready/not ready text.

### Data Structures
```cpp
// New widget class for the slot info.
UCLASS()
class LOD_API UEMRFrontendPlayerSlotInfosWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void SetPlayerInfo(const FText& PlayerName, bool bIsReady);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void ClearPlayerInfo();

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_PlayerName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_ReadyStatus;

    // Ready/Not ready text configured in the widget blueprint.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby")
    FText ReadyText;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby")
    FText NotReadyText;
};

// Slot actor additions.
void CachePlayerInfoWidget();

UPROPERTY(Transient)
TWeakObjectPtr<UWidgetComponent> CachedPlayerInfoWidgetComponent;

UPROPERTY(Transient)
TWeakObjectPtr<UEMRFrontendPlayerSlotInfosWidget> CachedPlayerInfoWidgetInstance;
```

### Implementation Steps
1. Create `UEMRFrontendPlayerSlotInfosWidget` (header/cpp) with `SetPlayerInfo` and `ClearPlayerInfo`.
2. In `AEMRLobbyPlayerSlot`, add cached widget references and a `CachePlayerInfoWidget` helper (patterned after `EMRInteractableComponent`).
3. On `BeginPlay`, call `CachePlayerInfoWidget` to find the widget component on the slot.
4. On `HandleLobbyPlayerInfoChanged`, call `CachePlayerInfoWidget`, update text, and show the widget component.
5. On `HandleSlotCleared_Implementation`, clear the widget text and hide the component.
6. In the lobby slot blueprint, add a `WidgetComponent` and set its widget class to the new widget blueprint.
7. Position the widget component above the slot and configure size/space in the blueprint.
8. In the widget blueprint, bind `CommonTextBlock_PlayerName` and `CommonTextBlock_ReadyStatus`, and set `ReadyText`/`NotReadyText`.

### WorldEvents
- None. This feature only consumes `AEMRPlayerState::OnLobbyPlayerInfoChanged` (replicated data) and updates UI.

### Critical Constraints
- UI must not mutate authoritative gameplay state.
- Ready status comes from replicated `FLobbyPlayerInfo` only.
- Empty slots must not show the widget component.
- Text values for ready/not ready are configured in the widget blueprint (no hardcoded strings).

### Edge Cases
- Widget component is missing on the slot actor: no UI is shown and no crashes occur.
- Widget class on the component is not a `UEMRFrontendPlayerSlotInfosWidget`: ignore component.
- `PlayerName` is empty: show empty name without errors.
- Late-joining clients receive slot assignment after BeginPlay: OnRep path still shows widget.

### Acceptance Criteria
- Each occupied lobby slot displays correct player name and ready status text.
- Ready status starts as “not ready” and updates for all clients when toggled.
- Empty slots do not show the widget component.
- Ready text is defined in widget blueprint and applied at runtime.

---

## Assumptions
- [ ] Lobby slot blueprint(s) are based on `AEMRLobbyPlayerSlot` and will have a `WidgetComponent` added.
- [ ] A widget blueprint will be created from `UEMRFrontendPlayerSlotInfosWidget` and assigned to that component.
- [ ] `ARCHITECTURE.md` is intentionally absent; current conventions in code are authoritative.

---

## Rejected Approaches

### Approach: Blueprint-only update using `OnLobbyPlayerInfoChanged`
**Tried**: Considered handling all UI updates in the slot blueprint without new C++ widget class.  
**Failed because**: The feature needs a reusable widget class with CommonUI text bindings and consistent runtime updates.  
**Lesson**: A native widget class keeps UI updates explicit and avoids per-blueprint logic duplication.

### Approach: Create the widget component in C++
**Tried**: Considered adding a `UWidgetComponent` as a default subobject on `AEMRLobbyPlayerSlot`.  
**Failed because**: It risks altering existing blueprint component hierarchies and placement.  
**Lesson**: Cache an explicitly placed widget component in the slot blueprint to avoid structural changes.

---

## Prototype Validation

### Round 1
**Tested**: Added a `UWidgetComponent` to `AEMRLobbyPlayerSlot` and created `UEMRFrontendPlayerSlotInfosWidget` with CommonTextBlock bindings, then updated it from `HandleLobbyPlayerInfoChanged`.  
**Worked**: The code path matches existing widget/component patterns (e.g., `UEMRInteractableNameWidget`) and uses standard `UWidgetComponent::GetUserWidgetObject()` access.  
**Failed**: No compile/run performed in this environment.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Confirmed need for a dedicated widget class and component creation in the slot actor.

### Round 2
**Tested**: Swapped to caching a pre-placed widget component using `TInlineComponentArray` and updating the widget instance on lobby info changes.  
**Worked**: Caching pattern aligns with `EMRInteractableComponent`; update/clear logic is straightforward.  
**Failed**: No compile/run performed in this environment.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Prefer caching an existing widget component over creating one in C++.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1)

### v2
- Revised widget component handling to cache a pre-placed component; added Prototype Validation (Round 2)

---

## Blocker
