# Feature: Cancel input

## Status: APPROVED

## Requirements

### Problem
Players seated at the Reception machine can only stand up by interacting with it again; there’s no “back/cancel” input to exit that interaction.

### What the Player Can Do
When the player is seated at the Reception machine, pressing the Cancel input acts as a back action and unseats them, exactly as if they interacted with the Reception machine again. If the player is not currently interacting with the Reception machine, Cancel does nothing.

### Acceptance Criteria
- While seated at the Reception machine, pressing Cancel unseats the player and exits the seated state.
- Cancel does not affect the player when they are not seated at the Reception machine.
- The Cancel input can be configured in Blueprints via an editor-exposed input setting, consistent with how Confirm input is configured.

### Out of Scope
- Any new behavior for Cancel outside of the Reception machine interaction.
- Changes to other machines or seated interactions not related to Reception.
- UI changes unrelated to exiting the Reception interaction.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Handles seat/unseat logic for Reception based on gameplay events.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Implements SeatPlayer/UnseatPlayer behavior and manages SeatedPlayer.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Builds machine interaction gameplay event payloads (sets OptionalObject).
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Reception machine API and replicated seated state.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Sends gameplay events when interacting; Reception uses Machine::Reception tag.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Implements `SendGameplayEvent` used by UI widgets to trigger server-side abilities.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Exposes input mappings and ability input IDs to Blueprints.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Handles ability input and forwards to GAS.

### Existing Patterns
- Interaction uses a gameplay event tag from the interactable to trigger abilities (Reception seat uses `EMRTags::Machine::Reception`).
- Ability inputs are routed via `HandleAbilityInput` and `ASC->AbilityLocalInputPressed` using `EAbilityInputID`.

### Terminology
- “Reception machine” = `AEMRReceptionMachine`, seating is tracked by `SeatedPlayer` and `bIsSeated`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
private:
    bool TryHandleReceptionCancelInput(EAbilityInputID AbilityInputID);
    AEMRReceptionMachine* FindSeatedReceptionMachine() const;
```

### Implementation Steps
1. In `AEMRPlayerCharacter::HandleAbilityInput`, add a Cancel-specific early handler:
   - If input is not `EAbilityInputID::Cancel`, fall through.
   - If Cancel is handled, return before `TryHandleWorldWidgetClick` and before `ASC->AbilityLocalInputPressed`.
2. Implement `TryHandleReceptionCancelInput`:
   - Require `IsLocallyControlled()`, `bIsSeated == true`, and `AbilityInputID == Cancel`.
   - Find the seated reception machine via `FindSeatedReceptionMachine`.
   - Build event payload using `IEMRInteractableInterface::Execute_GetInteractionEventData(ReceptionMachine, this)`.
   - If the payload has no `OptionalObject`, set it to the reception machine before sending.
   - Send it through `IEMRGameplayEventInterface::SendGameplayEvent`.
3. Implement `FindSeatedReceptionMachine`:
   - Iterate `TActorIterator<AEMRReceptionMachine>` in the current world.
   - Return the first machine whose `GetSeatedPlayer() == this`.
4. Blueprint setup (no new C++ properties required):
   - In the PlayerCharacter blueprint defaults, add a `GameplayAbilityInputActions` map entry for `EAbilityInputID::Cancel` (same pattern as Confirm).

### WorldEvents
- **Event**: `EMRTags::Machine::Reception`
  - **When**: Cancel input is pressed while the player is seated at the Reception machine.
  - **Payload**: `FGameplayEventData` from `AEMRReceptionMachine::GetInteractionEventData` (Instigator = player, OptionalObject = machine, Target = nearest patient if any).
  - **Authority**: Event is sent from the owning client; `UEMRGameplayAbility_ReceptionSeat` executes on the server (ServerOnly) and performs Unseat.

### Critical Constraints
- Only handle Cancel when the player is seated at the Reception machine (do not unseat from other interactions).
- Do not call `UnseatPlayer` on the client; must go through the gameplay event path.
- Preserve existing Confirm input behavior (world widget click).

### Edge Cases
- Player is seated but no Reception machine is found (e.g., replication delay) → ignore Cancel.
- Multiple Reception machines present → use the one whose `SeatedPlayer == this`.
- Cancel pressed while not seated → fall through to normal GAS input processing.

### Acceptance Criteria
- While seated at the Reception machine, pressing Cancel unseats the player and exits the seated state.
- Cancel does not affect the player when they are not seated at the Reception machine.
- The Cancel input can be mapped in Blueprints via `GameplayAbilityInputActions`, matching the existing Confirm setup.

---

## Assumptions
- [x] `AEMRBaseMachine::GetInteractionEventData` sets `OptionalObject` to the machine instance (validated in code).
- [x] Client-side calls to `IEMRGameplayEventInterface::SendGameplayEvent` are the established pattern for triggering server-side machine abilities (used by machine task widgets).

---

## Rejected Approaches

### Approach: Direct client call to `AEMRReceptionMachine::UnseatPlayer`
**Tried**: Considered unseating directly from input handling.  
**Failed because**: Violates server authority; seating is server-controlled.  
**Lesson**: Must use gameplay events to trigger server-only ability logic.

### Approach: New standalone Cancel ability class
**Tried**: Considered creating a new GAS ability bound to Cancel input.  
**Failed because**: Duplicates existing ReceptionSeat flow and requires new asset setup; unnecessary when gameplay event can reuse the same tag and ability.  
**Lesson**: Reuse the `EMRTags::Machine::Reception` event path for consistency.

---

## Prototype Validation

### Round 1
**Tested**: Temporary `TryHandleReceptionCancelInput` + `FindSeatedReceptionMachine` in `AEMRPlayerCharacter` that builds `GetInteractionEventData` and sends it via `IEMRGameplayEventInterface`.  
**Worked**: Code compiles logically with existing headers and mirrors the existing gameplay event pathway used by machine UI widgets.  
**Failed**: Not executed at runtime; no automated test run.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added explicit requirement to use gameplay event path and clarified payload construction.

### Round 2
**Tested**: Verified `AEMRBaseMachine::GetInteractionEventData` populates `OptionalObject` and confirmed `AEMRPlayerController` implements `IEMRGameplayEventInterface` for event dispatch.  
**Worked**: OptionalObject is set to the machine in base machine implementation; controller interface is already in use by UI widgets.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added a payload fallback if `OptionalObject` is missing.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (Round 1).

### v2
- Added extra context files and prototype validation (Round 2); clarified payload fallback.

---

## Blocker


