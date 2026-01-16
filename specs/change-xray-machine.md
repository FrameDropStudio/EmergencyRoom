# Feature: Change XRay Machine

## Status: APPROVED

## Requirements

### Problem
The XRay machine currently locks the player in place without seating. The goal is to make interacting with the XRay machine seat the player using the same seating behavior as the reception machine, but with a distinct XRay seat animation.

### What the Player Can Do
- When interacting with the XRay machine, the player sits on a seat instead of being locked in place.
- While seated at the XRay machine, the player has the same experience and constraints as when seated at the reception machine (position/rotation control, movement disabled, seated state, etc.), but with a different seat animation.
- The player can leave the XRay machine by cancel input or by interacting again, just like reception.
- Exiting/unseating returns the player to standing and restores normal movement.

### Acceptance Criteria
- Interacting with the XRay machine seats the player and uses the same seating flow as the reception machine.
- The seated player is attached to a seat point/attach component and cannot move while seated.
- The seated animation uses `EMR.SeatAnimation.XRay`.
- Cancel input unseats the player.
- Interacting again while seated unseats the player.
- XRay exam functionality still works the same as before (no regressions to exam flow).

### Out of Scope
- New or different seat animations beyond choosing `EMR.SeatAnimation.XRay`.
- Changes to non‑XRay machines or unrelated interaction systems.
- New UI changes or new gameplay mechanics for the XRay exam.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Current XRay operator lock/exit behavior and exam flow.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay machine components (lock/exit points) and replicated operator state.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Reference implementation for seating (attach, disable movement, set seated state, exit).
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Reception seat components and APIs.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - Interaction ability that starts XRay exam.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Ability that toggles seating behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Seated state handling and cancel input flow.

### Existing Patterns
- Seating uses `SeatPlayer`/`UnseatPlayer`, sets seated state, disables movement, attaches to a seat component, and uses a seated animation tag.
- Interaction is triggered via a gameplay ability tied to a machine gameplay tag.

### Terminology
- "Seat point" / "Seat attach component" = seating transform and attach target.
- "Operator lock point" = current XRay lock transform.
- "Operator exit point" = current XRay exit transform.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - add `EMR.SeatAnimation.XRay` tag declaration.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define `EMR.SeatAnimation.XRay` tag.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - add seat components/state + helpers (copied from reception pattern).
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - implement seat/unseat flow and seat mesh yaw handling.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - toggle off when interacting again while seated.

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags::SeatAnimation
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(XRay);
}

// EMRXRayMachine.h (protected)
UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
TObjectPtr<UStaticMeshComponent> SeatMesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
TObjectPtr<UArrowComponent> SeatPoint = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
TObjectPtr<UArrowComponent> SeatExitPoint = nullptr;

UPROPERTY(EditAnywhere, Category = "EMR|XRay|Components")
TObjectPtr<USceneComponent> SeatAttachComponent = nullptr;

UPROPERTY(EditAnywhere, Category = "EMR|XRay|Seat")
FGameplayTag SeatAnimationTag;

UPROPERTY(ReplicatedUsing = OnRep_SeatMeshYawOffset)
float SeatMeshYawOffset = 0.f;

// EMRXRayMachine.h (public)
UFUNCTION(BlueprintPure, Category = "EMR|XRay|State")
AEMRPlayerCharacter* GetCurrentOperator() const { return CurrentOperator; }

// EMRXRayMachine.h (private)
void SeatOperator(AEMRPlayerCharacter* Player);
void UnseatOperator(AEMRPlayerCharacter* Player);
void AttachSeatMeshToPlayer(AEMRPlayerCharacter* Player);
void DetachSeatMeshToOriginal();
void UpdateSeatMeshYawFromPlayer();
void ApplySeatMeshYawOffset();
UFUNCTION() void OnRep_SeatMeshYawOffset();
```

### Implementation Steps
1. Add `EMR.SeatAnimation.XRay` in `EMRTags` and set `SeatAnimationTag = EMRTags::SeatAnimation::XRay` in `AEMRXRayMachine` ctor.
2. Copy reception seating helpers into `AEMRXRayMachine`:
   - Seat mesh + seat point + seat exit components (default subobjects).
   - Seat attach component (editor-configured).
   - Seat mesh yaw follow + replicated `SeatMeshYawOffset`.
3. Replace the XRay lock logic in `TryStartExam` with `SeatOperator`:
   - Use `SeatPoint` and `SeatAttachComponent` for transform/attachment.
   - Fallbacks: `SeatAttachComponent` → `SeatMesh` → `OperatorLockPoint` → root; and `SeatPoint` → `OperatorLockPoint` → attach component.
   - Set seated state, seated animation tag, rotate body with camera, and disable movement.
4. Replace `StopExam` positioning with `UnseatOperator`:
   - Detach, teleport to `SeatExitPoint` fallback to `OperatorExitPoint`, clear seated state + animation tag, restore movement.
5. Update replication hooks:
   - `OnRep_CurrentOperator` attaches/detaches seat mesh (like reception).
   - Replicate and apply `SeatMeshYawOffset`.
   - Update seat mesh yaw in `Tick` on authority only.
6. Update `EMRGameplayAbility_XRayMachine`:
   - If `GetCurrentOperator() == PlayerCharacter`, call `StopExam(PlayerCharacter, true)` and end ability (interact again to leave).
   - Add `GetCurrentOperator()` accessor in `AEMRXRayMachine` for the ability to query current operator.

### WorldEvents
- None. Seating uses local state changes on the server and existing interaction events.

### Critical Constraints
- Server authoritative: seat/unseat must be executed on the server (`HasAuthority()`).
- Use `EMR.SeatAnimation.XRay` for seated animation.
- Cancel input and interacting again must both unseat the player.
- Preserve existing XRay exam flow and input mapping behavior.

### Edge Cases
- Seat components missing: fall back to `OperatorLockPoint`/`OperatorExitPoint` or root component without crashing.
- Seat mesh not present: seat mesh yaw logic should safely no-op.
- Interact while another operator is seated: reject start (same as current behavior).
- Cancel input when `CurrentOperator` differs: `StopExam` guards should prevent invalid unseats.

### Acceptance Criteria
- Interacting with the XRay machine seats the player and matches reception seating behavior.
- Seated animation uses `EMR.SeatAnimation.XRay`.
- Cancel input unseats the player.
- Interacting again while seated unseats the player.
- XRay exam flow (patient attachment, input mapping, completion) remains unchanged.

---

## Assumptions
- [x] `EMRSeatedAnimationInterface` is available to `AEMRXRayMachine` (validated by prototype include and usage).
- [ ] The player animation blueprint responds to `EMR.SeatAnimation.XRay`.
- [ ] XRay machine blueprint has correct seat transform placement (seat point/exit or operator lock/exit fallbacks).
- [ ] Seat mesh yaw follow does not conflict with existing XRay machine visuals.

---

## Rejected Approaches

### Approach: Keep lock-point logic and only play a seated animation
**Tried**: Considered just setting the seated animation tag while keeping current lock behavior.  
**Failed because**: Requirements say "same exact behavior as reception," which includes seated state, camera handling, and attachment logic.  
**Lesson**: Reuse the full seating flow rather than partial animation changes.

### Approach: Handle unseat via PlayerCharacter cancel logic only
**Tried**: Considered expanding `TryHandleXRayCancelInput` to mimic reception toggling.  
**Failed because**: It would not cover "interact again to leave" without duplicating interaction logic.  
**Lesson**: Toggle should live in the XRay interaction ability.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added `EMR.SeatAnimation.XRay`, seat components, and seating logic in `AEMRXRayMachine`, plus toggle logic in `EMRGameplayAbility_XRayMachine`.  
**Worked**: Code mirrors `AEMRReceptionMachine` patterns and uses existing interfaces/headers without missing includes.  
**Failed**: No runtime/PIE validation performed.  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added explicit fallbacks to `OperatorLockPoint`/`OperatorExitPoint` if seat components are unset.

### Round 2
**Tested**: Temporarily added `GetCurrentOperator()` to `AEMRXRayMachine` and used it in `EMRGameplayAbility_XRayMachine` to toggle off when re-interacting.  
**Worked**: Access pattern is straightforward and keeps the toggle logic localized to the ability.  
**Failed**: No runtime/PIE validation performed.  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added the public accessor requirement in Data Structures/Implementation Steps.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation

### v2
- Added public operator accessor requirement and second prototype validation

---

## Blocker
