# Feature: Add player slot in Hub map

## Status: APPROVED

## Requirements

### Problem
Players travel from the Lobby to the Hub map, but they spawn in random locations instead of at the truck’s seats.

### What the Player Can Do
- When the host starts the game and everyone travels to the Hub map, each player appears at a specific truck seat in a consistent order.
- Players are seated (immobile) but can still move their camera.
- Late-joining players who enter the Hub while the group is still in Hub phase are assigned the next available seat.
- If a player leaves the Hub, their seat becomes available for future joiners.

### Acceptance Criteria
- After clicking Start Game in the Lobby, all players load the Hub map and appear at truck seats in the order they enter the Hub (first player gets first available seat, etc.).
- Exactly 8 seats are available; each occupied seat corresponds to one player.
- If fewer than 8 players are present, unused seats remain empty.
- Players are seated (cannot move), but retain camera control.
- Late-joining players are assigned seats only if the run is still in Hub phase; otherwise, no seat assignment occurs.
- If a seated player leaves, their seat is freed and can be taken by a later joiner.

### Out of Scope
- Changing the lobby player cap (assumed to stay ≤ 8).
- Creating or placing seat assets, PlayerSlot actors, or animations (handled in editor by user).
- Changes to character selection, appearance, or hub UI flows beyond seating/spawn behavior.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Start Game button calls `RequestStartGame()`.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Server RPC routes Start Game to LobbyGameMode.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - `StartLobbyGame()` triggers `ServerTravel` to the Hub level via `HubLevel`.
- `Source/LOD/Public/Framework/EMRLobbyPlayerSlot.h` - Lobby slot actor concept with `SlotIndex`.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Hub game mode where PostLogin/Logout hooks can assign seats.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub run flow; seat assignment should integrate here.
- `Source/LOD/Public/Framework/EMRHubGameState.h` - Hub game state base to extend with slot registry.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - RunPhase source; used to gate seat assignment to Hub phase.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Seated state flag for animation and movement gating.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp` - Existing seat attach logic (attach to seat point).
- `Content/EmergencyRoom/Maps/HubMap.umap` - Hub map players travel to.
- `Content/EmergencyRoom/Framework/Hub/BP_HubGameMode.uasset` - Hub GameMode blueprint.
- `Content/EmergencyRoom/Characters/Player/BP_PlayerController_Hub.uasset` - Hub-specific player controller.
- `Content/EmergencyRoom/Framework/Hub/Truck/TruckModified.uasset` - Truck model asset referenced by the request.

### Existing Patterns
- Lobby slot assignment is server-authoritative via `AEMRLobbyGameMode`/`AEMRLobbyGameState`, with `AEMRLobbyPlayerSlot` tracking slot index + assigned player.
- Start Game flow: Lobby widget → Lobby player controller RPC → Lobby game mode → ServerTravel to Hub.
- Seat attachment pattern exists in `GA_TriageSeat`: seat point component + attach player to the seat point on server.

### Terminology
- “Lobby slot” = `AEMRLobbyPlayerSlot` actor in Lobby map with a `SlotIndex`.
- “Hub map” = `/Game/EmergencyRoom/Maps/HubMap`.
- “Truck” = `TruckModified` asset in Hub framework.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRHubPlayerSlot.h` - New hub seat slot actor (seat point + assignment).
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Hub seat slot assignment/seat logic + replication.
- `Source/LOD/Public/Framework/EMRHubGameState.h` - Add hub slot registry + assignment API.
- `Source/LOD/Private/Framework/EMRHubGameState.cpp` - Implement hub slot registry + assignment ordering.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - PostLogin/Logout + pending assignment handling.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Assign seats on join, clear on leave, slot registration hook.
- `Source/LOD/Public/Characters/Player/EMRHubPlayerController.h` - New Hub-specific player controller base.
- `Source/LOD/Private/Characters/Player/EMRHubPlayerController.cpp` - Minimal implementation so Blueprint can reparent.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Replicate seated state for animation.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Replication setup for seated state.
- `Content/EmergencyRoom/Maps/HubMap.umap` - Place 8 hub player slots, set indices, seat points (editor).
- `Content/EmergencyRoom/Framework/Hub/BP_HubGameMode.uasset` - Ensure GameMode/GameState classes use C++ base (verify).
- `Content/EmergencyRoom/Framework/Hub/BP_HubGameState.uasset` - Ensure it derives from updated `AEMRHubGameState` (verify).
- `Content/EmergencyRoom/Characters/Player/BP_PlayerController_Hub.uasset` - Reparent to `AEMRHubPlayerController` so hub uses the new controller.

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRHubPlayerSlot.h
UCLASS()
class LOD_API AEMRHubPlayerSlot : public AActor
{
    GENERATED_BODY()

public:
    AEMRHubPlayerSlot();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    bool AssignPlayerState(APlayerState* NewPlayerState);

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    bool ClearPlayerState();

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    bool IsOccupied() const;

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    APlayerState* GetAssignedPlayerState() const;

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    AEMRPlayerState* GetAssignedEMRPlayerState() const;

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    int32 GetSlotIndex() const;

    UFUNCTION(BlueprintNativeEvent, Category = "Hub|Seating")
    void HandleSeatAssigned(APlayerState* NewPlayerState);
    virtual void HandleSeatAssigned_Implementation(APlayerState* NewPlayerState);

    UFUNCTION(BlueprintNativeEvent, Category = "Hub|Seating")
    void HandleSeatCleared(APlayerState* OldPlayerState);
    virtual void HandleSeatCleared_Implementation(APlayerState* OldPlayerState);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Hub")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Hub")
    TObjectPtr<UArrowComponent> SeatPoint = nullptr;

    // Optional override for attachment point (set in BP if needed).
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "EMR|Hub")
    TObjectPtr<USceneComponent> SeatAttachComponent = nullptr;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "EMR|Hub")
    int32 SlotIndex = 0;

    UPROPERTY(ReplicatedUsing = OnRep_AssignedPlayerState)
    APlayerState* AssignedPlayerState = nullptr;

    UFUNCTION()
    void OnRep_AssignedPlayerState(APlayerState* PreviousPlayerState);

private:
    void SetAssignedPlayerState(APlayerState* NewPlayerState);
    void NotifyAssignmentChanged(APlayerState* PreviousPlayerState, APlayerState* NewPlayerState);
    void TrySeatAssignedPawn();
    void SeatPawn(APawn* Pawn);
    void UnseatPawn(APawn* Pawn);

    UFUNCTION()
    void HandleAssignedPawnSet(APlayerState* PlayerState, APawn* NewPawn, APawn* OldPawn);

    UPROPERTY(Transient)
    TWeakObjectPtr<APlayerState> BoundPlayerState;
};
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameState.h
class AEMRHubPlayerSlot;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnHubSlotRegistered, AEMRHubPlayerSlot*);

UCLASS()
class LOD_API AEMRHubGameState : public AEMRNightShiftGameState
{
    GENERATED_BODY()

public:
    AEMRHubGameState();

    virtual void BeginPlay() override;

    FOnHubSlotRegistered OnHubSlotRegistered;

    void RegisterHubSlot(AEMRHubPlayerSlot* SlotActor);
    void UnregisterHubSlot(AEMRHubPlayerSlot* SlotActor);

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    bool AssignSlotToPlayer(APlayerState* PlayerState);

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    bool ClearSlotForPlayer(APlayerState* PlayerState);

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    AEMRHubPlayerSlot* FindSlotForPlayer(APlayerState* PlayerState) const;

    UFUNCTION(BlueprintCallable, Category = "Hub|Seating")
    int32 GetRegisteredSlotCount() const;

private:
    void RebuildSlotCache();
    void SortSlotCache();

    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRHubPlayerSlot>> HubSlots;
};
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h
class AEMRHubGameState;
class AEMRHubPlayerSlot;

UCLASS()
class LOD_API AEMRHubGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;

private:
    void HandleHubSlotRegistered(AEMRHubPlayerSlot* SlotActor);
    void AssignSlotsForExistingPlayers();
    void RemovePendingPlayerState(APlayerState* PlayerState);
    void TryAssignPendingPlayers();

    AEMRHubGameState* GetHubGameState() const;

    UPROPERTY()
    TArray<TWeakObjectPtr<APlayerState>> PendingPlayerStates;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
class AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetIsSeated(bool bInIsSeated);

    UFUNCTION(BlueprintPure, Category = "EMR|Movement")
    bool IsSeated() const { return bIsSeated; }

private:
    UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsSeated = false;
};
```

### Implementation Steps
1. Add `AEMRHubPlayerSlot` actor (C++) with a root scene component and arrow seat point; set `bReplicates = true` and `bAlwaysRelevant = true` in constructor; expose `SlotIndex` and optional `SeatAttachComponent` for editor wiring.
2. Implement slot assignment/replication in `AEMRHubPlayerSlot`:
   - Replicate `AssignedPlayerState` and broadcast `HandleSeatAssigned/HandleSeatCleared` on server and clients.
   - Bind to `APlayerState::OnPawnSet` so the seat can attach as soon as the pawn exists.
   - On server, when seated: attach pawn to seat component, set `AEMRPlayerCharacter::SetIsSeated(true)`, and disable character movement (e.g., `DisableMovement()`).
   - On server, when cleared: detach pawn, set `SetIsSeated(false)`, and re-enable movement (e.g., `SetMovementMode(MOVE_Walking)`).
3. Extend `AEMRHubGameState` with slot registry + assignment methods:
   - Cache all `AEMRHubPlayerSlot` actors on BeginPlay.
   - Keep slots sorted by `SlotIndex` to enforce first-available ordering.
   - `AssignSlotToPlayer` returns false when `RunPhase != Hub`.
4. Extend `AEMRHubGameMode`:
   - Register to `OnHubSlotRegistered`, assign slots for existing players, and handle pending list (same pattern as Lobby/Frontend).
   - In `PostLogin`, if `RunPhase == Hub`, try to assign a seat; otherwise log and skip.
   - On `Logout`, clear the slot for that player.
5. Replicate seated state on `AEMRPlayerCharacter` (`bIsSeated`) so AnimBP/Blueprint can drive seat animations.
6. Editor wiring (done by user):
   - Place 8 `AEMRHubPlayerSlot` actors in `HubMap`.
   - Set `SlotIndex` values 0..7 in the desired order.
   - Position `SeatPoint` or set `SeatAttachComponent` for exact seat transform.
   - Update/verify `BP_HubGameMode` and `BP_HubGameState` to use the updated C++ classes.

### WorldEvents
- No new GameplayMessageSubsystem or GAS gameplay events are introduced.
- Seat assignment is server-authoritative via `AEMRHubGameMode` → `AEMRHubGameState` → `AEMRHubPlayerSlot` direct calls.

### Critical Constraints
- Seat assignment and attachment happen on the server only (authoritative).
- Seat assignment is allowed only when `RunPhase == Hub`.
- Slots are ordered strictly by `SlotIndex` for first-available assignment.
- Players must be immobile when seated, but camera look input remains enabled.
- Do not require edits to existing lobby flow or UI.

### Edge Cases
- No `AEMRHubPlayerSlot` actors in `HubMap`: assignment fails, log warning, players remain unseated.
- Duplicate or missing `SlotIndex` values: ordering may be inconsistent; document in logs.
- Player joins before slots register: stays pending until slots register.
- Player joins during non-Hub phase: no assignment occurs.
- Pawn not spawned yet when slot assigned: `OnPawnSet` binding seats once pawn exists.
- Player leaves before pawn spawns: slot cleared without seating.

### Acceptance Criteria
- On server travel to Hub, players are assigned to seats in the order they join (lowest available `SlotIndex`).
- Exactly 8 seats are used; fewer players leave seats empty; no random spawns.
- Seated players cannot move but can still rotate the camera.
- Late joiners are seated only while `RunPhase == Hub`.
- Seat freed on player logout and reusable by later joiners.

---

## Assumptions
- [x] UE 5.7 `APlayerState` exposes `OnPawnSet` and `GetPawn()` for deferred seating.
- [ ] Hub map (`HubMap.umap`) uses `AEMRHubGameMode`/`AEMRHubGameState` (or BP children) at runtime.
- [ ] Attaching the pawn to the seat component on the server will replicate correctly to all clients.
- [ ] Disabling movement on the server is sufficient to prevent client movement while seated.

---

## Rejected Approaches

### Approach: Reuse `AEMRLobbyGameState` in the Hub
**Tried**: Considered swapping Hub GameState to lobby variant to reuse slot logic.
**Failed because**: Hub relies on `AEMRNightShiftGameState` data for run progression; changing inheritance would break hub/nightshift flow and replicated run state.
**Lesson**: Add a dedicated hub slot registry rather than changing core run-state classes.

### Approach: Use `UEMRWaitingRoomManagerComponent` for player seats
**Tried**: Considered registering truck seats as waiting seats and using the waiting-room manager to assign players.
**Failed because**: The waiting seat system is built for patient AI and emits patient-specific events/tags; it would couple player seating to AI flow and add unnecessary complexity.
**Lesson**: Use a lightweight hub slot actor for deterministic player seating.

---

## Prototype Validation

### Round 1
**Tested**: Confirmed UE 5.7 `APlayerState::OnPawnSet` and `GetPawn()` exist in engine headers for deferred seating.
**Worked**: Verified API availability in `Engine/Source/Runtime/Engine/Classes/GameFramework/PlayerState.h`.
**Failed**: No compile/build validation performed in this pass.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added `OnPawnSet` binding plan to `AEMRHubPlayerSlot` for pawn availability.

### Round 2
**Tested**: Validated `EER_RunPhase::Hub` and `GetRunPhase()` access from `AEMRNightShiftGameState` for hub-phase gating.
**Worked**: Confirmed the enum and accessor live in `EMRNightShiftGameState.h` and can be referenced from hub code.
**Failed**: No compile/build validation performed in this pass.
**Wrong Assumptions**: None identified.
**Spec Changes**: None (spec already gated assignment to Hub phase).

---

## Changelog

### v0
- Initial draft

### v1
- Added hub seat slot system, Hub GameMode/GameState changes, and seating replication plan.

### v2
- Clarified hub slot actor replication relevance and added RunPhase validation notes.

---

## Blocker
