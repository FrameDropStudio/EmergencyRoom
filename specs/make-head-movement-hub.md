# Feature: Make head movement hub

## Status: APPROVED

## Requirements

### Problem
When a player is seated, their camera can look around but their character’s head does not match the camera direction, breaking immersion. Other players also don’t see accurate head direction for seated players.

### What the Player Can Do
- When seated, the player can look around with the camera and see their own character’s head follow that direction.
- Other players can see a seated player’s head direction update to match where that player is looking.
- The player stays seated (no body movement) while looking around.

### Acceptance Criteria
- Seated head direction visually matches the camera’s look direction within a small, consistent tolerance.
- Head look updates continuously while the seated player looks around.
- Replication ensures other clients see accurate head direction for seated players.
- Behavior is limited to seated contexts only.
- Existing clamp limits are preserved (no new clamp settings added).
- The LookTarget scene component (placed in BP and attached to the camera) has its world location replicated so AnimBP can use it.

### Out of Scope
- Creating a LookTarget scene component in C++ (it will be placed in the blueprint editor).
- Changing seating assignment or movement rules outside seated contexts.
- Adding new animations or full-body IK.
- Altering non-seated camera behavior.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Character component declarations, seated state, camera setup, replication.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Seated state handling, camera attachment, tick/input flow.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Anim instance variables currently exposed to AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Anim update logic and seated state exposure.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Seats/unseats player pawns in hub and toggles movement.

### Existing Patterns
- Seated state is toggled via `AEMRPlayerCharacter::SetIsSeated` and replicated.
- Anim instance reads `IsSeated` from `AEMRPlayerCharacter`.
- Camera is already attached to a head socket when seated.

### Terminology
- “Seated” = the state when the player is anchored to a hub seat and movement is disabled.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add LookTarget component reference, replicated look target location, and RPC/gating helpers.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - sample LookTarget component location while seated on locally controlled pawns; replicate to server/others; adjust tick gating.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - expose LookTargetLocation to AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - copy replicated look target location each update for AnimBP use.

### Data Structures
```cpp
// EMRPlayerCharacter.h
UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "EMR|View")
    FVector GetLookTargetLocation() const { return LookTargetLocation; }

    UFUNCTION(Server, Reliable)
    void ServerSetLookTargetLocation(const FVector& InLocation);

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    FComponentReference LookTargetComponent;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> CachedLookTargetComponent = nullptr;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|View", meta = (AllowPrivateAccess = "true"))
    FVector LookTargetLocation = FVector::ZeroVector;

    USceneComponent* ResolveLookTargetComponent() const;
    void UpdateLookTargetLocation(bool bForceReplication);
    void UpdateTickState();
};
```

```cpp
// EMRPlayerAnimInstance.h
UCLASS()
class LOD_API UEMRPlayerAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "Character")
    FVector LookTargetLocation;
};
```

### Implementation Steps
1. Add `LookTargetComponent` (FComponentReference) to `AEMRPlayerCharacter` so the BP can assign the LookTarget scene component attached to the camera.
2. Add replicated `LookTargetLocation` (skip owner) plus `ServerSetLookTargetLocation` RPC; expose a `GetLookTargetLocation()` accessor for AnimBP usage.
3. Add `UpdateLookTargetLocation()` that resolves/caches the LookTarget component, reads `GetComponentLocation()`, and sends to the server when seated and locally controlled. Use a small distance threshold to avoid redundant RPCs.
4. Adjust tick gating: only tick while `bCameraTransitionActive` or while seated on the locally controlled pawn. Ensure Tick runs in `TG_PostPhysics` and add a tick prerequisite on `CameraBoom` so camera-based component transforms are up to date before sampling the LookTarget.
5. On seat enter, force one location update (and replication) to avoid stale data when the player sits.
6. In `UEMRPlayerAnimInstance::NativeUpdateAnimation`, update `LookTargetLocation` from `PlayerCharacter->GetLookTargetLocation()` (only when seated; otherwise reset to `FVector::ZeroVector`).

### WorldEvents
- None added. Replication is done through `ServerSetLookTargetLocation` updating `LookTargetLocation`.

### Critical Constraints
- Only update and replicate LookTarget location while seated.
- Do not add new clamp settings or change existing look clamp behavior.
- LookTarget location must come from the BP-assigned LookTarget component (no C++ component creation).
- Replication must be server-authoritative; clients only send updates through RPC.

### Edge Cases
- LookTarget component not assigned in BP: skip updates without crashing.
- Dedicated server: relies solely on client RPC updates (server has no camera).
- Non-local proxies: never compute LookTarget locally; use replicated value.
- Leaving seat: stop updates; AnimBP should ignore LookTargetLocation when not seated.

### Acceptance Criteria
- Seated head direction visually matches the camera’s look direction within a small, consistent tolerance.
- Head look updates continuously while the seated player looks around.
- Replication ensures other clients see accurate head direction for seated players.
- Behavior is limited to seated contexts only.
- Existing clamp limits are preserved (no new clamp settings added).
- The LookTarget scene component (placed in BP and attached to the camera) has its world location replicated so AnimBP can use it.

---

## Assumptions
- [ ] The LookTarget scene component is assigned in BP via `LookTargetComponent` and attached to the camera.
- [ ] Using `TG_PostPhysics` ensures LookTarget’s component transform reflects the final camera position each frame.
- [ ] AnimBP uses `UEMRPlayerAnimInstance::LookTargetLocation` (or the character getter) only when `IsSeated` is true.

---

## Rejected Approaches

### Approach: Replicate control rotation or yaw/pitch offsets instead of a world-space LookTarget
**Tried**: Considered sending only yaw/pitch and reconstructing a look target in the AnimBP.
**Failed because**: The requirement explicitly needs the LookTarget component’s world location, and BP already owns the component attachment to the camera.
**Lesson**: Replicate the concrete LookTarget world location for direct AnimBP use.

### Approach: Create a C++ LookTarget component
**Tried**: Considered adding a new C++ scene component.
**Failed because**: The requirement specifies the component is placed in the BP editor, not in C++.
**Lesson**: Use `FComponentReference` to bind to the BP component.

---

## Prototype Validation

### Round 1
**Tested**: Added `LookTargetComponent` resolution + cached `USceneComponent`, replicated `LookTargetLocation`, and local-only tick updates while seated; added AnimInstance variable wired to the character getter.
**Worked**: `FComponentReference::GetComponent`, `GetComponentLocation`, and `DOREPLIFETIME_CONDITION` usage are valid in UE 5.7 project code; tick gating pattern is compatible with existing camera transition tick use.
**Failed**: Not run in PIE; need runtime confirmation that the LookTarget component attachment yields correct world location and replication cadence is smooth.
**Wrong Assumptions**: None discovered in prototype.
**Spec Changes**: Added tick gating and PostPhysics tick group to ensure camera-derived component transforms are up to date.

### Round 2
**Tested**: Added `AddTickPrerequisiteComponent(CameraBoom)` in `BeginPlay`/`PawnClientRestart` to enforce camera boom update ordering before character Tick.
**Worked**: Tick prerequisite API is available on `AActor`; guard around `CameraBoom` is sufficient for safety.
**Failed**: Not run in PIE; confirm no unintended tick-order side effects in hub seating flow.
**Wrong Assumptions**: None discovered in prototype.
**Spec Changes**: Added tick prerequisite on `CameraBoom`.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (Round 1)

### v2
- Added camera boom tick prerequisite in Technical Specs; prototype validation (Round 2)

---

## Blocker
