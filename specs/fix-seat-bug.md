# Feature: Fix seat bug

## Status: APPROVED

## Requirements

### Problem
Players who sit at the reception machine visibly rescale, and after that their hair disappears for nearby players. The issue persists for the rest of the session and affects any player who uses the reception machine. This is visible to all players in multiplayer.

### What the Player Can Do
- The player can interact with the reception machine and sit normally.
- While seated, the player’s character maintains consistent size and appearance.
- After standing up, the player’s character remains visually stable for the rest of the session.
- Other players who get close to someone who used the reception machine still see the full character including hair.

### Acceptance Criteria
- Seating at the reception machine does not cause any visible rescale of the seated player (visible to all clients).
- Hair (and other mesh parts) do not disappear for nearby players after someone has seated.
- Seating interaction still works: player attaches to the seat, animation plays, and unseating returns normal control.
- Fix scope is determined by root cause: if caused by reception-machine logic, fix is localized; if caused by shared seating system, fix is applied globally.

### Out of Scope
- New seating features or animation changes not required to fix the bug.
- Visual changes unrelated to the seating/rescale issue.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Handles SeatPlayer/UnseatPlayer, attaches player to seat, and applies absolute scale changes.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Declares seating flow and scale handling helpers.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Applies seated absolute scale on seat state changes and replication.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares seating state and absolute scale tracking.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Hub seating flow that also calls SetIsSeated for players.
- `Source/LOD/Public/Framework/EMRHubPlayerSlot.h` - Hub seat attachment points and seat animation tags.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Server-only ability that triggers reception seat/unseat.

### Existing Patterns
- Reception seating applies `SetUsingAbsoluteScale(true)` on the player root when seated, and restores it on unseat.
- Seat state is replicated; OnRep paths also apply absolute scale changes.

### Terminology
- “Reception machine” refers to `AEMRReceptionMachine`.
- “Seated” state is tracked by `bIsSeated` on the player character.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Remove seated absolute-scale toggles; change seating transforms to avoid applying scale.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Remove seated absolute-scale helper and cached fields.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Stop toggling absolute scale in SetIsSeated and OnRep_IsSeated.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Remove absolute-scale helper and cached fields.

### Data Structures
No new data structures. Remove the per-seat absolute scale toggling helpers:

```cpp
// AEMRPlayerCharacter.h (remove)
void ApplySeatedAbsoluteScale(bool bEnable);
bool bCachedSeatedAbsoluteScale = false;
bool bSeatedOriginalAbsoluteScale = false;

// AEMRReceptionMachine.h (remove)
void ApplySeatedPlayerAbsoluteScale(AEMRPlayerCharacter* Player, bool bEnable);
bool bCachedSeatedPlayerAbsoluteScale = false;
bool bSeatedPlayerOriginalAbsoluteScale = false;
TWeakObjectPtr<AEMRPlayerCharacter> CachedSeatedPlayerForScale;
```

No new data structures beyond removing the absolute-scale helpers.

### Implementation Steps
1. In `AEMRPlayerCharacter::SetIsSeated` and `AEMRPlayerCharacter::OnRep_IsSeated`, remove the `ApplySeatedAbsoluteScale` call.
2. Delete `AEMRPlayerCharacter::ApplySeatedAbsoluteScale` and its cached fields from `AEMRPlayerCharacter` header/source.
3. In `AEMRReceptionMachine::SeatPlayer`, `UnseatPlayer`, and `OnRep_SeatedPlayer`, remove `ApplySeatedPlayerAbsoluteScale` calls.
4. Delete `AEMRReceptionMachine::ApplySeatedPlayerAbsoluteScale` and its cached fields from `AEMRReceptionMachine` header/source.
5. Keep existing attachment rules (`KeepWorldTransform`) so the player maintains world scale when attached to seat components.
6. Replace `SetActorTransform` with `SetActorLocationAndRotation` in `SeatPlayer` and `UnseatPlayer` so seat/exit component scale is never applied to the player.

### WorldEvents
- None. No new gameplay events or message dispatches are introduced.

### Critical Constraints
- Do not change seating authority flow: seating remains server-authoritative and replicated as it is today.
- Do not modify player mesh or root scale during seating.
- No asset/Blueprint edits required for the fix.

### Edge Cases
- Seat/unseat requests while already seated or with null player must still be rejected as before.
- OnRep_SeatedPlayer when the seated player becomes null should not attempt any scale restoration.
- Player destruction while seated should still unseat safely without scale side effects.
- Seat/exit points may be scaled in the level, but that scale must not propagate to the player actor.
- Listen server (host) viewing a client player should see consistent player scale after unseating.

### Acceptance Criteria
- Seating at the reception machine no longer causes visible rescale on any client.
- Hair (and other mesh parts) remain visible for nearby players after someone has seated.
- Seating interaction continues to work (attach to seat, play seated animation, unseat to resume movement).
- If the issue was systemic (root scale toggling), fix applies globally and does not regress hub seating.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] Removing absolute-scale toggling on seated players resolves the rescale and hair-culling issue.
- [ ] No seating use case relies on absolute-scale toggling to preserve correct visuals.
- [x] Removing the calls compiles cleanly (IDE inspection shows no errors in modified files).
- [ ] Host-only reproduction is consistent: host scale/hair bug persists after unseat, client view is unknown.
- [ ] Avoiding scale in seating transforms fixes host scale persistence after unseat.

---

## Rejected Approaches

### Approach: Client render/bounds refresh
**Tried**: Considered forcing render/bounds refresh on seat changes.
**Failed because**: It does not address host-only scale persistence; the scale change must be prevented.
**Lesson**: Fix should prevent scale from being applied by seating transforms.

### Approach: Gate absolute scale only for reception machine
**Tried**: Considered conditionally skipping scale toggles only in reception flow.
**Failed because**: `SetIsSeated` already applies scale changes globally; a partial fix risks inconsistent behavior.
**Lesson**: The scale toggle is a systemic seating concern and should be removed globally.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed absolute-scale toggling calls in `AEMRReceptionMachine` and `AEMRPlayerCharacter`.
**Worked**: Code compiled in IDE inspection with no errors after removing the calls.
**Failed**: No runtime validation of visual results (game not executed in this environment).
**Wrong Assumptions**: None confirmed yet.
**Spec Changes**: Committed to removing absolute-scale toggling as the primary fix.

### Round 2
**Tested**: Temporarily removed both absolute-scale helpers and all call sites in `AEMRReceptionMachine` and `AEMRPlayerCharacter`.
**Worked**: IDE inspection showed no compile errors after removing declarations, definitions, and call sites.
**Failed**: No runtime validation of visual results (game not executed in this environment).
**Wrong Assumptions**: None confirmed yet.
**Spec Changes**: Confirmed that full removal of the scale helpers is clean and should be the implementation path.

### Round 3
**Tested**: Prototyped using `SetActorLocationAndRotation` for seating/unseating to avoid applying seat/exit component scale.
**Worked**: IDE inspection showed no compile errors with the transform change.
**Failed**: No runtime validation of visual results (game not executed in this environment).
**Wrong Assumptions**: None confirmed yet.
**Spec Changes**: Updated plan to prevent scale propagation during seating transforms.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1).

### v2
- Added Prototype Validation (Round 2) to confirm full removal of scale helpers is clean.

### v3
- Replaced client render refresh plan with seat transform scale prevention and updated Prototype Validation (Round 3).

---

## User Feedback
- After the fix, the issue appears to happen only for the client (not on the server).
- Focus on client-side behavior differences rather than hair-specific fixes; user believes hair loss is a symptom of a scale/mesh issue.
- After adding render/bounds refresh, the issue now happens only on the host character: host body scales and hair bug appears; client no longer affected.

---

## Blocker
