# Feature: Fix reception seat

## Status: APPROVED

## Requirements

### Problem
When the player uses GA_Interact on the reception machine to sit, changing the seat mesh or seat point scale currently changes the player character’s scale, which is not desired.

### What the Player Can Do
- The player can use the reception machine to sit as they do today.
- While seated, the player’s character scale stays unchanged regardless of any seat mesh/seat point scale changes (including runtime changes).

### Acceptance Criteria
- Sitting via the reception machine still works as before (position/rotation behave the same to the player).
- Changing the seat mesh scale does not affect the player character scale while seated.
- Changing the seat point (or any seating attachment point) scale does not affect the player character scale while seated.
- Runtime scale changes to the reception seat or its components do not affect the seated player’s scale.
- Unseating restores normal movement as before.
- Behavior is consistent for all players (no per-client scale differences).

### Out of Scope
- New seating animations or camera changes.
- Changes to other seat systems (waiting room/treatment seats).
- Reworking GA_Interact or other machine interactions beyond what is needed for this issue.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Seats/unseats player and attaches them to the seat attach component.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Defines seat mesh, seat point, seat attach component, and seated player replication.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Ability that triggers seating on the reception machine.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Seated state and camera handling for player character.

### Existing Patterns
- Reception seating is handled by `AEMRReceptionMachine::SeatPlayer` which attaches the player to a component for seating.
- Seating flow is driven by a dedicated gameplay ability (ReceptionSeat).

### Terminology
- “Reception machine” = `AEMRReceptionMachine`
- “Seat point” = `SeatPoint` (arrow component used for seat transform)

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h`
    - Add transient state for cached seated player scale flags.
    - Declare a private helper to apply/restore absolute scale on the seated player’s root component.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp`
    - Apply absolute scale when seating and restore on unseat and replication updates.

### Data Structures
```cpp
// EMRReceptionMachine.h (private)
void ApplySeatedPlayerAbsoluteScale(AEMRPlayerCharacter* Player, bool bEnable);

UPROPERTY(Transient)
bool bCachedSeatedPlayerAbsoluteScale = false;

UPROPERTY(Transient)
bool bSeatedPlayerOriginalAbsoluteScale = false;

UPROPERTY(Transient)
TWeakObjectPtr<AEMRPlayerCharacter> CachedSeatedPlayerForScale;
```

### Implementation Steps
1. Add `ApplySeatedPlayerAbsoluteScale` to `AEMRReceptionMachine`:
    - If `Player` or `Player->GetRootComponent()` is null, return.
    - On enable: cache `IsUsingAbsoluteScale()` once and set `SetUsingAbsoluteScale(true)`.
    - On disable: restore the cached value and clear the cache flag.
    - Store `CachedSeatedPlayerForScale` when enabling so you can restore on unseat/OnRep.
2. In `SeatPlayer`:
    - After `AttachToComponent`, call `ApplySeatedPlayerAbsoluteScale(Player, true)`.
3. In `UnseatPlayer`:
    - After `DetachFromActor` and teleporting to exit, call `ApplySeatedPlayerAbsoluteScale(Player, false)`.
4. In `OnRep_SeatedPlayer`:
    - When `SeatedPlayer` is valid, call `ApplySeatedPlayerAbsoluteScale(SeatedPlayer, true)`.
    - When `SeatedPlayer` is null and `CachedSeatedPlayerForScale` is valid, call `ApplySeatedPlayerAbsoluteScale(CachedSeatedPlayerForScale.Get(), false)` to restore the original state.
5. Ensure cache is cleared on unseat so future seats re-cache correctly.

### WorldEvents
- None. This change is local to seat attachment and component state; no new gameplay events.

### Critical Constraints
- Do not change the player’s scale while seated, even if the seat mesh/seat point scale changes at runtime.
- Only affect reception seating (do not alter waiting/treatment seat systems).
- Preserve existing seat positioning, rotation, and camera behavior.

### Edge Cases
- Seat component missing or null seat attach component: fallbacks must still work without changing player scale.
- Remote clients: `OnRep_SeatedPlayer` must apply the absolute scale change so replication does not reintroduce scale inheritance.
- If a player is already using absolute scale before seating, restore that original state on unseat.

### Acceptance Criteria
- Sitting via reception machine works as before (position/rotation are unchanged from the player’s perspective).
- Changing seat mesh or seat point scale does not change the seated player’s scale.
- Runtime scale changes to reception seat components do not affect seated player scale.
- Unseating restores normal movement without any permanent scale changes.
- Client and server see the same player scale while seated.

---

## Assumptions
- [ ] `AEMRPlayerCharacter::GetRootComponent()` is valid when seating/unseating.
- [ ] `USceneComponent::SetUsingAbsoluteScale` is safe to use on the player root component for this case.
- [ ] `OnRep_SeatedPlayer` executes on clients in a way that allows applying the absolute scale change locally.

---

## Rejected Approaches

### Approach: Detach player and manually tick seat position
**Tried**: Considered keeping the player un-attached and manually syncing position each tick.  
**Failed because**: Adds unnecessary per-tick logic and complexity; attachment already handles movement and rotation.  
**Lesson**: Prefer minimal changes to existing seating flow.

### Approach: Force SeatAttachComponent to a separate unscaled component
**Tried**: Considered requiring a dedicated unscaled seat attach component in all reception machines.  
**Failed because**: Requires asset/blueprint changes and is more invasive than a code-level fix.  
**Lesson**: Prefer code-side scale isolation on the player to avoid asset churn.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added `SetUsingAbsoluteScale(true/false)` in `SeatPlayer`/`UnseatPlayer`.  
**Worked**: The API is available in this module and compiles in context (no missing includes).  
**Failed**: No runtime validation performed in-engine.  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added cached restore of absolute scale state and OnRep handling.

### Round 2
**Tested**: Temporarily cached the seated player pointer in `AEMRReceptionMachine` to restore scale on unseat/replication.  
**Worked**: Caching the player reference makes the restore path explicit for `OnRep_SeatedPlayer` when the new value is null.  
**Failed**: No runtime validation performed in-engine.  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added `CachedSeatedPlayerForScale` and clarified OnRep restore path.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation

### v2
- Clarified scale-restore flow with cached seated player reference

---

## Blocker
