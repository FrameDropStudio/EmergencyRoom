# Feature: Reception seat

## Status: APPROVED

## Requirements

### Problem
Players need a single, exclusive reception seat so only one person can occupy it, with clear enter/exit behavior that keeps the seated pose and body motion synced to camera look.

### What the Player Can Do
- When the player uses GA_Interact on the reception machine and the seat is free, they become seated at the reception seat.
- While seated, the player’s character mesh stays attached to the seat, so camera look moves the body/mesh together.
- The player cannot freely move while seated.
- Using GA_Interact again while seated unseats the player and moves them to the reception exit point.
- If another player is seated, additional players cannot sit until the seat is freed.

### Acceptance Criteria
- Only one player can be seated on the reception machine at a time.
- Interacting while unseated seats the player, attaches the mesh to the seat, and blocks movement.
- Interacting while seated unseats the player and places them at the exit point arrow.
- Seated/standing toggles are correct for host and clients.
- Seating is purely visual and does not alter reception UI behavior.

### Out of Scope
- New animations or pose changes.
- Any reception UI changes (already implemented).
- Multi-seat behavior or seating queues.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Reception machine actor; will need seat mesh + exit point components and occupancy state.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Reception machine setup; likely place to add seat mesh and exit arrow setup.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - Base interactable machine; provides interaction event data tag for GA_Interact routing.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Uses `MachineTypeTag` for gameplay event data (`EMR.Machine.Reception`).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - GA_Interact sends gameplay events using interactable’s event data.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - `bIsSeated` + seated camera settings already exist.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Handles seated camera attach and blocks movement when seated.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Uses `IsSeated` + look target for seated animation behavior.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Reference pattern for attaching/detaching pawn to a seat and toggling `IsSeated`.

### Existing Patterns
- Hub seating attaches pawn to seat component, sets `IsSeated(true)`, disables movement; unseating detaches and restores movement.
- Interaction flow uses GA_Interact to dispatch gameplay events tagged by machine type.

### Terminology
- “Reception machine” = `AEMRReceptionMachine` (`EMR.Machine.Reception`).
- “IsSeated” = `bIsSeated` on `AEMRPlayerCharacter`.
- “Exit point” = arrow component on reception machine used for unseating placement.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Add seat mesh/points, occupancy state, and seating API.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Create seat components, implement seat/unseat logic, replicate occupancy.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.h` - New GA handling reception seat interaction.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Implement server-authoritative seat toggle logic.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - No code changes, but must already expose `bIsSeated` (used by seat logic).
- `Content/Player/BP_PlayerCharacter.uasset` (or equivalent player pawn asset) - Add `EMRGameplayAbility_ReceptionSeat` to passive abilities so it can trigger from gameplay events.

### Data Structures
```cpp
// EMRReceptionMachine.h
UCLASS()
class LOD_API AEMRReceptionMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRReceptionMachine();

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    UArrowComponent* GetSeatPoint() const { return SeatPoint; }

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    UArrowComponent* GetExitPoint() const { return ExitPoint; }

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    USceneComponent* GetSeatAttachComponent() const { return SeatAttachComponent; }

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    AEMRPlayerCharacter* GetSeatedPlayer() const { return SeatedPlayer; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Machine|Reception")
    void SeatPlayer(AEMRPlayerCharacter* Player);

    UFUNCTION(BlueprintCallable, Category = "EMR|Machine|Reception")
    void UnseatPlayer(AEMRPlayerCharacter* Player);

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<UStaticMeshComponent> SeatMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<UArrowComponent> SeatPoint = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<UArrowComponent> ExitPoint = nullptr;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<USceneComponent> SeatAttachComponent = nullptr;

    UPROPERTY(ReplicatedUsing = "OnRep_SeatedPlayer")
    TObjectPtr<AEMRPlayerCharacter> SeatedPlayer = nullptr;

    UFUNCTION()
    void OnRep_SeatedPlayer();
};

// EMRGameplayAbility_ReceptionSeat.h
UCLASS()
class LOD_API UEMRGameplayAbility_ReceptionSeat : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_ReceptionSeat();

    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
```

### Implementation Steps
1. **Reception machine components**: Add `SeatMesh`, `SeatPoint`, and `ExitPoint` components to `AEMRReceptionMachine` (attached to root or seat mesh). Add `SeatAttachComponent` as an optional override (defaults to `SeatMesh` if null).
2. **Occupancy replication**: Add replicated `SeatedPlayer` and implement `GetLifetimeReplicatedProps` in `AEMRReceptionMachine`.
3. **Seat logic (server-only)**:
   - `SeatPlayer` checks `HasAuthority()`, `Player != nullptr`, and `SeatedPlayer == nullptr || SeatedPlayer == Player`.
   - Teleport player to `SeatPoint` transform (fallback to `SeatAttachComponent` or root if missing).
   - Attach player to `SeatAttachComponent` using `FAttachmentTransformRules::KeepWorldTransform`.
   - Set player control rotation to seat rotation (server + `ClientSetRotation`), call `SetIsSeated(true)`, and `DisableMovement()`.
   - Set `SeatedPlayer = Player`.
4. **Unseat logic (server-only)**:
   - `UnseatPlayer` checks `HasAuthority()` and `SeatedPlayer == Player`.
   - Detach player (`KeepWorldTransform`), move to `ExitPoint` transform if valid (otherwise keep current).
   - Call `SetIsSeated(false)` and restore movement (`SetMovementMode(MOVE_Walking)`).
   - Clear `SeatedPlayer`.
5. **Machine cleanup**: On `EndPlay`, if server and `SeatedPlayer` is valid, unseat to avoid leaving a pawn attached to a destroyed actor.
5. **Gameplay Ability (ReceptionSeat)**:
   - Triggered by `EMRTags::Machine::Reception` via gameplay event from `GA_Interact`.
   - `NetExecutionPolicy = ServerOnly`, `InstancingPolicy = InstancedPerActor`.
   - Extract `AEMRPlayerCharacter*` from `ActorInfo->AvatarActor` and `AEMRReceptionMachine*` from `TriggerEventData->OptionalObject`.
   - If player is seated **and** `SeatedPlayer == player`, call `UnseatPlayer`.
   - If player is not seated and `SeatedPlayer == nullptr`, call `SeatPlayer`.
   - Otherwise, exit without changes.
6. **Ability grant**: Add `UEMRGameplayAbility_ReceptionSeat` to the player pawn’s passive abilities list in the default player blueprint so the gameplay event can trigger it.

### WorldEvents
- Gameplay event `EMR.Machine.Reception` (from `GA_Interact` / `AEMRBaseMachine::GetInteractionEventData`) triggers `UEMRGameplayAbility_ReceptionSeat`.

### Critical Constraints
- All seating state changes are server-authoritative (`HasAuthority()`).
- Only one player can occupy `SeatedPlayer` at a time.
- The seated player must be able to unseat via the same interaction (do not globally disable interaction when occupied).
- Any editor-exposed properties must be under `EMR` categories.

### Edge Cases
- Seat point missing: fall back to `SeatAttachComponent` or root transform.
- Exit point missing: unseat without teleport (keep current world transform).
- Player is seated but `SeatedPlayer` is null (desync): do not seat another player; do not unseat unless `SeatedPlayer == player`.
- Interact spam during transition: seat/unseat functions are idempotent and guarded.
- Machine destroyed while seated: player remains attached to a destroyed actor; handle by clearing `SeatedPlayer` on `EndPlay` if needed.

### Acceptance Criteria
- A single player can seat at the reception machine; others are blocked until unseated.
- GA_Interact toggles seat/unseat on the reception machine only.
- Seated player attaches to seat and cannot move; on unseat, they move to exit point and regain movement.
- Works for host and clients.
- Reception UI is unchanged.

---

## Assumptions
- [ ] `GA_Interact` gameplay events reach the server so a `ServerOnly` ability can trigger from `EMR.Machine.Reception`.
- [ ] The reception machine blueprint will set `SeatMesh`, `SeatPoint`, `ExitPoint`, and (optionally) `SeatAttachComponent`.
- [ ] Attaching the pawn actor to the seat component is sufficient for MetaHuman mesh alignment (no special mesh-only attach needed).

---

## Rejected Approaches
- **Approach: Disable the interactable when occupied**  
  **Tried**: Considered toggling `InteractableComponent` off when someone sits.  
  **Failed because**: The seated player would also lose the ability to interact to unseat.  
  **Lesson**: Keep interaction enabled and enforce exclusivity in the ability/machine logic.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary seat mesh and arrow components to `AEMRReceptionMachine` to confirm the machine root allows attachments and component hierarchy fits.  
**Worked**: Component setup is straightforward (seat mesh + arrows attached to root/seat).  
**Failed**: No runtime compile or PIE validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit `SeatPoint`/`ExitPoint` components and optional `SeatAttachComponent` override.

### Round 2
**Tested**: Added temporary `SeatPlayer`/`UnseatPlayer` declarations and empty definitions to validate header/cpp placement and naming.  
**Worked**: API fits reception machine class layout and mirrors hub seat flow.  
**Failed**: No runtime compile or PIE validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit `EndPlay` cleanup step for seated player detachment.

### Round 3
**Tested**: Added and removed a temporary helper in `AEMRReceptionMachine.cpp` to call `GetSeatAttachComponent`, `GetSeatPoint`, and `GetSeatedPlayer` for API wiring validation.  
**Worked**: Confirmed the new reception seat API surfaces the data needed by the ability/seat logic.  
**Failed**: No runtime compile or PIE validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for reception seat gameplay ability, machine seating API, and replication.

### v2
- Added EndPlay cleanup step and clarified desync edge case handling.

### v3
- Cleared blocker after user added ability in editor; added prototype validation round 3.

---

## Blocker
<!-- Cleared: ability added in editor -->
