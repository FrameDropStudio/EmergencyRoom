# Feature: Change watch feature

## Status: APPROVED

## Requirements

### Problem
The current watch view uses a first-person proxy mesh and widget near the camera. The goal is to try a simpler, more natural approach where the player character animates to look at their wrist, while keeping the existing watch view system available as a dev-toggle fallback.

### What the Player Can Do
- The player can toggle the watch on/off during NightShift only.
- When toggled on and the new mode is enabled, the player character plays a "look at watch" animation that is visible to all players.
- The previous close-up watch view remains available as an alternate mode (not removed), controlled by a simple dev toggle.

### Acceptance Criteria
- Toggling the watch on sets a "looking at watch" state that drives animation for all players.
- Toggling off clears that state and returns to normal animation.
- Watch toggling is still restricted to NightShift only.
- A simple dev toggle chooses between the old watch view and the new animation-only mode.
- In the new mode, no watch UI is displayed.

### Out of Scope
- Removing or refactoring the existing watch view system.
- Any watch UI in the new animation mode.
- Changes to watch data (time, revenue, quota, reputation).

### Open Questions
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - declares watch state and helpers (e.g., HandleToggleWatchAbility, bIsWatchViewActive, watch components).
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - implements watch toggle flow and local-only watch view handling.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` / `.cpp` - anim instance that already reads player state each tick.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - watch toggle ability interface.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - ability activates HandleToggleWatchAbility() on the player.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` / `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - current watch UI widget used by the close-up view.

### Existing Patterns
- Watch toggle is driven by a Gameplay Ability and routed through AEMRPlayerCharacter::HandleToggleWatchAbility().
- The current watch view is local-only and uses first-person proxy mesh + widget attached to the camera.

### Terminology
- "Watch view" = the current close-up proxy mesh + widget system.
- NightShift gating is enforced via CanUseWatch() in the player character.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add dev toggle, replicated watch state, and RPCs/helpers.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - implement server-authoritative toggle and gating behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - expose bLookingAtWatch to AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - update anim instance state from player.
- `Content/.../PlayerAnimBP` (exact asset TBD) - use bLookingAtWatch to drive the look-at-watch animation.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    bool bUseWatchAnimationOnly = true;

    UPROPERTY(ReplicatedUsing = "OnRep_LookingAtWatch", VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Watch", meta = (AllowPrivateAccess = "true"))
    bool bLookingAtWatch = false;

    UFUNCTION()
    void OnRep_LookingAtWatch();

    UFUNCTION(Server, Reliable)
    void ServerSetLookingAtWatch(bool bInLookingAtWatch);

    void SetLookingAtWatch(bool bEnabled);

public:
    UFUNCTION(BlueprintPure, Category = "EMR|Watch")
    bool IsLookingAtWatch() const { return bLookingAtWatch; }
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h
UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
bool bLookingAtWatch = false;
```

### Implementation Steps
1. Add `bUseWatchAnimationOnly` dev toggle and replicated `bLookingAtWatch` in `AEMRPlayerCharacter`, plus `OnRep_LookingAtWatch`, `ServerSetLookingAtWatch`, and `SetLookingAtWatch`.
2. Register `bLookingAtWatch` in `GetLifetimeReplicatedProps` with `DOREPLIFETIME` (no condition).
3. Implement `SetLookingAtWatch` (server-authoritative): update `bLookingAtWatch`, and if enabling, force-hide the old watch view (`SetWatchViewEnabled(false)`) for the local owner. Mirror this in `OnRep_LookingAtWatch` so clients also drop the old view if it was active.
4. Update `HandleToggleWatchAbility()`:
   - If `bUseWatchAnimationOnly` is true, check `CanUseWatch()` and then:
     - If `HasAuthority()`, call `SetLookingAtWatch(!bLookingAtWatch)`.
     - Otherwise, call `ServerSetLookingAtWatch(!bLookingAtWatch)`.
   - If false, preserve existing `ToggleWatchView()` flow.
5. Update `UpdateWatchAvailability()` so that when NightShift ends, the server clears `bLookingAtWatch` (and the existing watch view still auto-hides).
6. Update `UEMRPlayerAnimInstance` to copy `bLookingAtWatch` from the player each tick, so AnimBP can drive the look-at-watch animation.
7. Update the player AnimBP to blend in the look-at-watch animation based on `bLookingAtWatch` (visible to all players). Ensure no watch UI is shown in this mode.

### WorldEvents
- None. This feature does not use the WorldEvents system.

### Critical Constraints
- `bLookingAtWatch` must be server-authoritative and replicated to all clients.
- NightShift-only gating (`CanUseWatch()`) applies to both modes.
- Existing watch view system must remain intact and selectable via `bUseWatchAnimationOnly`.
- Animation-only mode must not display the watch UI.

### Edge Cases
- Toggling outside NightShift should leave `bLookingAtWatch` false and no animation playing.
- Leaving NightShift while looking at the watch should clear `bLookingAtWatch` on the server.
- Switching dev toggle while the watch is active should not leave both modes active (animation should win if enabled).
- Remote clients must see the animation state change without needing any UI components.

### Acceptance Criteria
- Toggling the watch on sets a "looking at watch" state that drives animation for all players.
- Toggling off clears that state and returns to normal animation.
- Watch toggling is still restricted to NightShift only.
- A simple dev toggle chooses between the old watch view and the new animation-only mode.
- In the new mode, no watch UI is displayed.

---

## Assumptions
- [ ] The player AnimBP uses `UEMRPlayerAnimInstance` and can read `bLookingAtWatch`.
- [ ] A suitable look-at-watch animation asset exists or will be authored and hooked up in AnimBP.
- [ ] The watch toggle ability remains mapped to an input in the player character blueprint.

---

## Rejected Approaches

### Approach: Reuse the existing watch proxy mesh and add animation on top
**Tried**: Considered layering a body animation while keeping the proxy mesh UI in front of the camera.  
**Failed because**: The requirement explicitly calls for animation-only (no UI) in the new mode, and proxy mesh is local-only.  
**Lesson**: Keep the animation-only path independent of the watch view system.

---

## Prototype Validation

### Round 1
**Tested**: Temporary addition of `bLookingAtWatch` (replicated) on `AEMRPlayerCharacter` and a read in `UEMRPlayerAnimInstance` to confirm data flow feasibility.  
**Worked**: `UEMRPlayerAnimInstance` already polls `AEMRPlayerCharacter` each tick, so exposing a boolean is consistent with existing patterns.  
**Failed**: No runtime/PIE validation performed.  
**Wrong Assumptions**: None identified in this round.  
**Spec Changes**: Added explicit anim-instance exposure and server-authoritative replication plan.

### Round 2
**Tested**: Prototype of `HandleToggleWatchAbility` routing to server-authoritative `SetLookingAtWatch`, plus `UpdateWatchAvailability` clearing state when NightShift ends.  
**Worked**: The server RPC + replicated bool approach fits existing replication patterns (`bIsSeated`, `LookTargetLocation`).  
**Failed**: No runtime/PIE validation or animation asset hookup.  
**Wrong Assumptions**: None identified in this round.  
**Spec Changes**: Clarified authority path in `HandleToggleWatchAbility` and added `OnRep_LookingAtWatch` to keep old view hidden.

---

## Changelog

### v0
- Initial draft with technical specs and prototype validation round 1.

### v1
- Clarified authority flow, OnRep behavior, and added prototype validation round 2.

---

## Blocker
