# Feature: Fix Client bugs

## Status: APPROVED

## Requirements

### Problem
In listen-server multiplayer sessions, several interactions work for the host but fail or desync for connected clients, breaking cooperative gameplay consistency.

### What the Player Can Do
- Any connected client can buy an item from the item dispenser and pick up the spawned item normally.
- Any connected client can push/move the oxygen machine without visible stutter/jitter.
- All connected clients see the oxygen mask correctly resting on the oxygen machine when idle.
- Any connected client can interact with and pick up the oxygen mask when it is available.
- When oxygen treatment starts, all connected clients see the mask stay attached on the patient face (no falling/detaching).
- When treatment ends, all connected clients see the mask return and stay on the oxygen machine.

### Acceptance Criteria
- In a listen-server session with multiple clients, dispenser items bought by a client are pickable by that client and behave normally for all observing clients.
- Client-driven oxygen machine movement appears stable to the mover and to all other connected clients.
- Mask lifecycle is consistent for all connected clients across transitions: machine -> carried -> patient -> machine.
- If host or any client starts oxygen treatment, all connected clients see correct mask attachment to patient for the full treatment duration.
- After treatment completion, all connected clients see the mask back on the machine and interactable as expected.
- Existing host/listen-server behavior remains intact (no regressions).

### Out of Scope
- Dedicated server support (this feature is for listen-server sessions only).
- New gameplay mechanics, balancing changes, or redesign of oxygen/dispenser systems.
- Unrelated networking fixes outside the listed client bugs.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - server dispenser order flow and spawned item creation.
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - dispenser replicated state and button/order definitions.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - pickup flow used after item interaction.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - move loop, treatment lifecycle, and mask attach/return flow.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - replicated oxygen machine state and configuration.
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - mask state transitions and attachment logic.
- `Source/LOD/Public/Interaction/EMROxygenMask.h` - mask states and owning machine reference.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - replicated carry/drop attachment behavior.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - carry replication fields and API.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - local input + server RPC routing for oxygen/dispenser interactions.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - RPC declarations for oxygen/dispenser flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_OxygenMachine.cpp` - server-authoritative oxygen machine toggle ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOxygenTreatment.cpp` - mask-to-patient treatment flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - interaction targeting/event dispatch baseline.

### Existing Patterns
- Machine interactions use gameplay event tags and server-authoritative abilities.
- Client input routes to server through RPCs for authoritative state changes.
- Replicated properties + `OnRep` are used to synchronize machine/item state to clients.
- Carry/attach behavior is centralized in `UEMRCarryableComponent`.

### Terminology
- **Listen server**: host player with server authority.
- **Clients**: all connected non-host players.
- **Mask states**: `AtMachine`, `Carried`, `AttachedToPatient`.
- **Dispenser states**: `Idle`, `Selected`, `Dispensing`.

---

## User Feedback
- Oxygen machine still stutters when a client pushes it.
- Client still cannot pick the oxygen mask with confirm.
- Client still cannot pick items bought from item dispenser.
- Dispenser items still collide with client character, while they do not collide with listen server character.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h`
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp`
- `Source/LOD/Public/Shop/EMRItemActor.h`
- `Source/LOD/Private/Interaction/EMRItemActor.cpp`
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// EMRCarryableComponent.h
UFUNCTION()
void OnRep_LockedInPlace();

UPROPERTY(ReplicatedUsing = OnRep_LockedInPlace)
bool bLockedInPlace = false;

// EMRCarryableComponent.cpp
void UEMRCarryableComponent::OnRep_LockedInPlace();

// EMROxygenMachine.h
UPROPERTY(Transient)
TWeakObjectPtr<AEMRPlayerCharacter> LocalMoveDriver;

UPROPERTY(Transient)
FTransform LocalMoveRelativeOffset = FTransform::Identity;

// EMROxygenMask.cpp
void AEMROxygenMask::HandleMaskStateChanged();

// EMRPlayerCharacter.cpp
bool AEMRPlayerCharacter::TryHandleItemDispenserButtonSelect(EAbilityInputID AbilityInputID);

// EMRItemActor.cpp
void AEMRItemActor::ApplyClientSafePawnCollision();
```

### Implementation Steps
1. **Keep carry lock replication for deterministic client attachment**
   - Add `bLockedInPlace` replication with `OnRep_LockedInPlace` in `UEMRCarryableComponent`.
   - In `OnRep_LockedInPlace`, call `ApplyCarryState()` and `UpdateCollisionResponses()`.
   - Keep server authority for lock transitions (`SetLockedInPlace`) unchanged.

2. **Make oxygen mask lock state deterministic from mask state**
   - In `AEMROxygenMask::AttachToMachineHome` and `AttachToPatient`, set carry lock before the drop/attach sequence.
   - In `HandleMaskStateChanged`, enforce lock from replicated `MaskState`:
     - `AtMachine` and `AttachedToPatient` -> locked.
     - `Carried` -> unlocked.
   - Keep interaction enablement rules unchanged except state-consistent lock application.

3. **Fix client-side item collision parity (host vs client)**
   - Move pawn-collision policy to item actor defaults so it exists on every proxy:
     - Ensure item root mesh uses `ECC_Pawn = ECR_Ignore` in `AEMRItemActor` initialization path (constructor and/or shared apply helper).
   - Keep dispenser spawn-time collision override as optional safety, but do not rely on it for client behavior.

4. **Smooth oxygen machine push from mover client using existing begin/end RPC**
   - In `AEMROxygenMachine`, add transient local move driver state set from `Client_BeginOxygenMove` / `Client_EndOxygenMove` (through machine helper methods called by player character).
   - In `Client_BeginOxygenMove`, compute and cache local relative offset (`MachineTransform relative to PlayerTransform`) and set local move driver on the machine.
   - In `Tick` on non-authority, if `LocalMoveDriver` is valid and locally controlled, drive transform from local player (`LocalMoveRelativeOffset * LocalMoveDriver->GetActorTransform()`) to remove perceived lag for mover.
   - Keep server authoritative move update as-is.
   - Reset local driver state on end move and when mover becomes invalid.

5. **Prevent confirm-input routing from swallowing item pickups**
   - Refactor `TryHandleItemDispenserButtonSelect` to gather the closest dispenser button candidate instead of immediate early return.
   - Reuse `FindBestItemHit(...)` to detect closest pickable item and only send dispenser button RPC when button is closer.
   - If a valid pickable item is closer than (or equal to) the button candidate, return `false` so existing confirm fallback routes to `Server_HandleConfirmInteraction`.
   - In `HandleAbilityInput`, keep item-priority check before `TryHandleWorldWidgetClick` so widget clicks do not consume pickup confirm.

6. **Validation pass**
   - Run multiplayer listen-server verification for each reported bug scenario.
   - Confirm host behavior remains unchanged.

### WorldEvents
- No new gameplay tags/events are introduced.
- Existing event flows remain:
  - `EMR.Machine.Oxygen` for oxygen machine interaction ability.
  - `EMR.Abilities.Treatment.Oxygen` for mask use on patient.
  - `EMR.Event.Item.Pick` for item pickup flow.
- Behavioral change is in replication/state synchronization and confirm-input arbitration, not event contracts.

### Critical Constraints
- Server remains authoritative for gameplay state changes (no client-side authoritative mutation).
- Client-side oxygen machine smoothing is visual-only and derived from replicated server state.
- Do not alter oxygen treatment game rules, timing logic, or completion conditions.
- Do not alter dispenser economy/spawn logic beyond interaction routing needed for pickup reliability.
- Changes must remain listen-server compatible for all connected clients.

### Edge Cases
- Rapid mask state transitions (`Carried` <-> `AttachedToPatient` <-> `AtMachine`) under packet delay keep mask attached/locked correctly on clients.
- Client cancels while carrying mask during machine movement does not leave mask in unlocked detached state.
- Confirm input when both dispenser button and spawned item are in view prioritizes the closer actionable target.
- Confirm input near world widgets does not block item pickup.
- Observing clients (not mover) still receive machine movement from normal server replication.

### Acceptance Criteria
- Client can buy from dispenser and pick up spawned item in listen-server session.
- Oxygen machine push by client no longer appears laggy/stuttery for mover client.
- Oxygen mask remains visually attached at machine/patient for all clients during full treatment lifecycle.
- Clients can interact with oxygen mask when at machine and not in-use/moving constraints.
- After treatment completion, all clients see mask return to machine reliably.
- No regression to host/listen-server flow.

---

## Assumptions
- [x] `UEMRCarryableComponent` can safely replicate `bLockedInPlace` with RepNotify in this module.
- [x] Existing confirm fallback path (`Server_HandleConfirmInteraction`) can be reused when item pickup should take priority over widget and button routing.
- [x] Spawn-time collision response changes in dispenser are insufficient alone for client parity because component collision setup is not a reliable replication contract.
- [ ] Local mover visual drive via `LocalMoveDriver` removes stutter without introducing visible snap on stop.

---

## Rejected Approaches

### Approach: Fix oxygen mask only in `AEMROxygenMask` without carryable lock replication
**Tried**: Applying lock behavior only via mask state handling.
**Failed because**: `UEMRCarryableComponent::OnRep_Carried` still uses local `bLockedInPlace`; without replication this remains non-deterministic on clients under state transitions.
**Lesson**: Lock state must be synchronized at carryable component layer.

### Approach: Always prioritize item pickup before dispenser buttons in `HandleAbilityInput`
**Tried**: Global early item-hit short-circuit before button selection.
**Failed because**: Overly broad; can block intentional keypad interactions when nearby items are in view.
**Lesson**: Arbitration should be localized to dispenser button flow and distance-aware.

### Approach: Disable dispenser keypad while any dispensed item exists
**Tried**: Enforcing a temporary keypad lock to force pickup first.
**Failed because**: Changes gameplay behavior and ordering flow beyond this bug-fix scope.
**Lesson**: Keep dispenser behavior intact; only fix client interaction routing.

### Approach: Fix item collision only in dispenser spawn path
**Tried**: Setting `ECC_Pawn` ignore in `AEMRItemDispenser::SpawnDispensedItem`.
**Failed because**: Client proxies can still keep default collision behavior; host/client parity remains inconsistent.
**Lesson**: Put pawn-collision policy in item actor/component setup, not in one server spawn caller.

---

## Prototype Validation

### Round 1
**Tested**: Prototyped `bLockedInPlace` replication + oxygen mover local transform smoothing + dispenser button arbitration using the same world-widget hit list.
**Worked**: Prototype compiled successfully (`build_project` succeeded). Carryable lock replication and oxygen offset replication integrated cleanly.
**Failed**: Item arbitration based only on world-widget trace can miss items that are not on that trace channel.
**Wrong Assumptions**: Assumed world-widget hit results were sufficient to represent pickup candidates.
**Spec Changes**: Updated dispenser arbitration design to reuse `FindBestItemHit(...)` instead of relying on world-widget channel hits.

### Round 2
**Tested**: Prototyped refined dispenser arbitration (`FindBestItemHit` vs closest button distance) alongside carry lock replication and oxygen mover smoothing.
**Worked**: Prototype compiled successfully (`build_project` succeeded); approach keeps existing fallback/server authority pattern.
**Failed**: No runtime multiplayer playtest executed during architect phase.
**Wrong Assumptions**: None newly identified.
**Spec Changes**: Finalized implementation step for distance-aware dispenser arbitration using canonical item trace helper.

### Round 3
**Tested**: Reviewed failed runtime against current implementation and traced confirm-input order + item collision initialization paths.
**Worked**: Identified reproducible technical mismatch: world-widget confirm can consume pickup intent; dispenser-only collision override does not guarantee proxy parity.
**Failed**: Existing build did not satisfy runtime acceptance criteria (per user validation).
**Wrong Assumptions**: Assumed prior fallback ordering and spawn-time collision override were sufficient for all client cases.
**Spec Changes**: Added item-priority-before-widget requirement and moved collision policy to item actor initialization.

### Round 4
**Tested**: Prototyped revised mover-side smoothing design using existing `Client_BeginOxygenMove` / `Client_EndOxygenMove` hooks as local driver source (design validation).
**Worked**: Reuses already-existing RPC lifecycle and keeps server authority intact while enabling local visual drive.
**Failed**: Runtime behavior still needs final multiplayer verification after implementation.
**Wrong Assumptions**: Prior approach assumed replicated `CurrentMover` path alone would always be enough for mover smoothness.
**Spec Changes**: Added transient `LocalMoveDriver`/`LocalMoveRelativeOffset` design to technical plan.

### Round 5
**Tested**: Fresh pass to reduce coupling between mover smoothing and replicated mover state.
**Worked**: Local offset can be derived at `Client_BeginOxygenMove`, so mover smoothing does not depend on replication timing for `MoveRelativeOffset`.
**Failed**: Runtime behavior still requires listen-server validation.
**Wrong Assumptions**: Assuming replicated move-offset data is required for mover-local smoothing.
**Spec Changes**: Updated technical plan to compute local move offset on begin-RPC and removed replicated move-offset requirement.

---

## Changelog

### v0
- Initial draft.

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype Round 1 findings.

### v2
- Refined dispenser arbitration approach after Round 2 prototype and finalized implementation details.

### v3
- Captured post-implementation user feedback and re-opened as BLOCKED.
- Added item actor collision parity fix, confirm-input ordering fix, and local mover-driver smoothing refinement.
- Added prototype validation rounds 3-4.

### v4
- Refined mover smoothing to compute local offset from begin-move RPC (no replicated move-offset dependency).
- Added prototype validation Round 5.

---

## Blocker
