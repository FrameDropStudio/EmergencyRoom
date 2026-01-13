# Feature: Multiple seat animations

## Status: APPROVED

## Requirements

### Problem
Players are seated in multiple contexts (Hub slots, Reception machine). Using a single `bIsSeated` flag forces one seated animation for all seats, which is wrong when the seat type differs. The game needs a way to choose the correct seated animation per seat context, and be extensible for future seat types and NPCs.

### What the Player Can Do
- When seated in a Hub seat, the player character plays the Hub seat animation.
- When seated at a Reception seat, the player character plays the Reception seat animation.
- When new seat types are introduced later, the correct seated animation plays for that seat without changing unrelated seating behavior.
- When standing up, the character returns to the non‑seated animation state.

### Acceptance Criteria
- Hub Seat and Reception Seat play different seated animations.
- Seated animation selection is driven by a per-seat actor setting (data-driven).
- If a seat has no specific animation assigned, the character falls back to the default seated animation.
- Multiplayer clients see the correct seated animation for other players.
- The system is usable for non‑player characters later (no player‑only assumptions in the design).

### Out of Scope
- Creating or authoring new animation assets.
- Adding new seating interactions or UI changes.
- Changing camera or movement behavior while seated beyond what already exists.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Exposes `IsSeated` to AnimBP; likely needs a new variable for seat type.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Pulls `IsSeated` from `AEMRPlayerCharacter` each tick.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Owns `bIsSeated`, replication, and seating-related state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements `SetIsSeated` and replication hooks used by animation.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Seats players in HubMap and calls `SetIsSeated(true/false)`.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Defines reception seat machine with `SeatPlayer/UnseatPlayer`.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Seats players and calls `SetIsSeated(true/false)`.

### Existing Patterns
- Seating currently toggles `bIsSeated` on `AEMRPlayerCharacter` and relies on replication (`OnRep_IsSeated`) for clients.
- Both Hub and Reception seating use the same `SetIsSeated` flow; movement is disabled while seated.

### Terminology
- `bIsSeated` = current seated state used by AnimBP.
- `AEMRReceptionMachine` = Night Shift reception seat actor.
- `AEMRHubPlayerSlot` = HubMap seating actor/slot.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp`
- `Source/LOD/Public/Framework/EMRHubPlayerSlot.h`
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp`
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h`
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp`
- `Source/LOD/Public/Interfaces/EMRSeatedAnimationInterface.h`
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags
{
    namespace SeatAnimation
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reception);
    }
}

// EMRTags.cpp
namespace EMRTags
{
    namespace SeatAnimation
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub, "EMR.SeatAnimation.Hub", "Seat animation for hub seating");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Reception, "EMR.SeatAnimation.Reception", "Seat animation for reception seating");
    }
}

// EMRPlayerCharacter.h
UINTERFACE(BlueprintType)
class UEMRSeatedAnimationInterface : public UInterface
{
    GENERATED_BODY()
};

class LOD_API IEMRSeatedAnimationInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "EMR|Seating")
    void SetSeatedAnimationTag(const FGameplayTag& InTag);

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "EMR|Seating")
    FGameplayTag GetSeatedAnimationTag() const;
};

UCLASS()
class AEMRPlayerCharacter : public ACharacter, public IEMRSeatedAnimationInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetSeatedAnimationTag(const FGameplayTag& InTag);

    UFUNCTION(BlueprintPure, Category = "EMR|Movement")
    FGameplayTag GetSeatedAnimationTag() const { return SeatedAnimationTag; }

    virtual void SetSeatedAnimationTag_Implementation(const FGameplayTag& InTag) override;
    virtual FGameplayTag GetSeatedAnimationTag_Implementation() const override;

private:
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    FGameplayTag SeatedAnimationTag;
};

// EMRPlayerAnimInstance.h
UCLASS()
class UEMRPlayerAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
    FGameplayTag SeatedAnimationTag;
};

// EMRHubPlayerSlot.h
UCLASS()
class AEMRHubPlayerSlot : public AActor
{
    GENERATED_BODY()
protected:
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "EMR|Hub")
    FGameplayTag SeatAnimationTag;
};

// EMRReceptionMachine.h
UCLASS()
class AEMRReceptionMachine : public AEMRBaseMachine
{
    GENERATED_BODY()
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    FGameplayTag SeatAnimationTag;
};
```

### Implementation Steps
1. Add native gameplay tags for seat animations (`EMR.SeatAnimation.Hub`, `EMR.SeatAnimation.Reception`) in `EMRTags.h/.cpp`.
2. Add `SeatedAnimationTag` replicated property and setter/getter on `AEMRPlayerCharacter`.
3. Implement `UEMRSeatedAnimationInterface` so any actor (player now, NPC later) can carry seated animation tags.
4. Clear `SeatedAnimationTag` when `SetIsSeated(false)` is called to avoid stale animation selection.
5. Add `SeatedAnimationTag` variable on `UEMRPlayerAnimInstance` and update `NativeUpdateAnimation` to read it from the player.
6. Add per-seat actor tag configuration:
   - `AEMRHubPlayerSlot::SeatAnimationTag` (EditInstanceOnly).
   - `AEMRReceptionMachine::SeatAnimationTag` (EditAnywhere).
7. In `AEMRHubPlayerSlot::SeatPawn`, call `IEMRSeatedAnimationInterface::Execute_SetSeatedAnimationTag` on the seated pawn (if it implements the interface) before calling `SetIsSeated(true)`.
8. In `AEMRHubPlayerSlot::UnseatPawn`, clear the tag via the interface.
9. In `AEMRReceptionMachine::SeatPlayer`, call `IEMRSeatedAnimationInterface::Execute_SetSeatedAnimationTag` on the seated player before calling `SetIsSeated(true)`.
10. In `AEMRReceptionMachine::UnseatPlayer`, clear the tag via the interface.
11. Default seat tags:
    - Hub slots default to `EMRTags::SeatAnimation::Hub`.
    - Reception machines default to `EMRTags::SeatAnimation::Reception`.
    (Set in constructors; still editable per instance.)

### WorldEvents
- None added. Seating state is set directly on the server via existing seat logic and replicated to clients.

### Critical Constraints
- `SeatedAnimationTag` is set/cleared only on the server (seat actors already run on authority).
- Seats must remain data-driven via per-actor tag property (no hardcoded branching on seat type).
- Existing camera and movement behavior for seated players must remain unchanged.

### Edge Cases
- Seat actor has no `SeatAnimationTag` set: player falls back to default seated animation in AnimBP (empty tag path).
- Seat actor changes tag while a player is seated: the tag update must replicate (allow re-setting tag while seated).
- Player unseated by any path (e.g., seat actor EndPlay): `SeatedAnimationTag` is cleared to prevent stale animation.

### Acceptance Criteria
- Hub Seat and Reception Seat play different seated animations.
- Seated animation selection is driven by a per-seat actor setting (data-driven).
- If a seat has no specific animation assigned, the character falls back to the default seated animation.
- Multiplayer clients see the correct seated animation for other players.
- The system is usable for non‑player characters later (no player‑only assumptions in the design).

---

## Assumptions
- [ ] `FGameplayTag` replication on `AEMRPlayerCharacter` is acceptable for anim-driven state and does not conflict with existing replication bandwidth.
- [ ] The player AnimBP can be updated to branch on a gameplay tag without requiring new C++ changes.
- [ ] Hub/Reception seat actors are always authoritative when setting seating state (no client-side seat calls).

---

## Rejected Approaches

### Approach: Multiple seat-specific booleans on the player
**Tried**: Considered adding `bIsHubSeated`, `bIsReceptionSeated`, etc.  
**Failed because**: Does not scale to more seat types and violates the data-driven requirement.  
**Lesson**: Seat type must be data-driven, not hardcoded.

---

## Prototype Validation

### Round 1
**Tested**: Added `FGameplayTag SeatedAnimationTag` to `AEMRPlayerCharacter`, wired to `UEMRPlayerAnimInstance`, and set/cleared from Hub/Reception seating logic.  
**Worked**: The wiring is straightforward and aligns with existing replication patterns (`DOREPLIFETIME`).  
**Failed**: Not compiled or run; must be validated during implementation.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Confirmed that tag-based animation selection is the simplest data-driven path.

### Round 2
**Tested**: Introduced a seated animation interface and updated seat actors to set tags via the interface for forward NPC compatibility.  
**Worked**: Interface-based calls avoid player-only assumptions while keeping existing seat logic intact.  
**Failed**: Not compiled or run; must be validated during implementation.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added `UEMRSeatedAnimationInterface` to make the system reusable by non-player characters later.

---

## Changelog

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation notes.

### v2
- Added seated animation interface and updated seat actor integration for NPC-ready design.

---

## Blocker
