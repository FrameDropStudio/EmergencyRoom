# Feature: Fix Hub widget interactions

## Status: APPROVED

## Requirements

### Problem
Players in the Hub can see the tablet but cannot reliably use their normal interact action to operate the Night Shift selection widget, breaking the intended Hub flow.

### What the Player Can Do
- When entering the Hub map, the player has a hub tablet in-hand that displays the Night Shift selection widget.
- Using the normal interact action (the same input that triggers GA_Interact for all interactables) should allow interaction with any widget inside the Night Shift selection widget.
- If the center of the screen is on a clickable widget element, the interact action behaves like a click on that element.
- Tablet interaction only works in the Hub phase and before selection is committed or travel begins.
- After Confirm is clicked and travel to the Night Shift map begins, the tablet is hidden and no longer interactive.

### Acceptance Criteria
- In Hub, the tablet is visible for the local player and shows the Night Shift selection UI.
- Interact + center aim over any clickable widget element (entries, buttons, etc.) triggers that widget as if clicked.
- Interact + center aim over non-clickable tablet areas does nothing.
- Interacting with the tablet does not block other interactables when the tablet is not targeted.
- Works reliably in multiplayer (each player’s tablet is independent).
- After Confirm and travel starts, the tablet is hidden and interaction is disabled.

### Out of Scope
- Changing Night Shift offer logic, progression, rewards, or confirm/cancel rules.
- Redesigning the tablet or Night Shift UI visuals.
- Adding new inputs beyond the existing interact action.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Hub tablet widget interaction, input handling, and selection gating.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Hub tablet components, input ID wiring, and state hooks.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Tablet actor, widget component, and interaction tag setup.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - Tablet widget component access and interaction interface.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - General interact flow that dispatches gameplay events from interactables.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - Hub tablet gameplay event trigger and interaction call.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - Night Shift list selection behavior and confirm handling.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - Widget API and focus/selection hooks.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Client-side tablet interaction forwarding.

### Existing Patterns
- Interactables implement `IEMRInteractableInterface` and use `UEMRInteractableComponent` with `InteractionEventTag`.
- `EMRGameplayAbility_Interact` traces, validates interactable targets, and sends gameplay events.
- Hub tablet interaction uses `UWidgetInteractionComponent` to simulate pointer clicks on a world-space widget.

### Terminology
- Hub phase / RunPhase Hub
- Pending travel URL
- Night Shift selection committed
- Hub tablet / tablet widget component
- Night Shift selection widget

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - attach hit result target data to interaction events.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - consume hit target data and forward to the local tablet click helper.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add tablet click helper that accepts a hit result (public) and internal helper (private).
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - route tablet clicks through the new helper and remove input-level interception of tablet interaction.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(BlueprintCallable, Category = "EMR|Hub|Tablet")
bool HandleHubTabletInteract(AEMRHubTabletActor* TabletActor);

bool HandleHubTabletInteractWithHit(AEMRHubTabletActor* TabletActor, const FHitResult& HitResult);

private:
bool HandleHubTabletInteractInternal(AEMRHubTabletActor* TabletActor, const FHitResult* HitResultOverride);
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp
#include "Abilities/GameplayAbilityTargetTypes.h"

FGameplayEventData InteractionData = Interactable->Execute_GetInteractionEventData(InteractableActor, GetAvatarActorFromActorInfo());
if (HitResult.bBlockingHit)
{
    InteractionData.TargetData = FGameplayAbilityTargetDataHandle(new FGameplayAbilityTargetData_SingleTargetHit(HitResult));
}
SendGameplayEvent(InteractionData.EventTag, InteractionData);
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp
const FHitResult* TabletHitResult = nullptr;
if (TriggerEventData)
{
    if (const FGameplayAbilityTargetData* TargetData = TriggerEventData->TargetData.Get(0))
    {
        TabletHitResult = TargetData->GetHitResult();
    }
}

if (PlayerCharacter && TabletActor && ActorInfo && ActorInfo->IsLocallyControlled())
{
    if (TabletHitResult)
    {
        PlayerCharacter->HandleHubTabletInteractWithHit(TabletActor, *TabletHitResult);
    }
    else
    {
        PlayerCharacter->HandleHubTabletInteract(TabletActor);
    }
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
bool AEMRPlayerCharacter::HandleHubTabletInteract(AEMRHubTabletActor* TabletActor)
{
    return HandleHubTabletInteractInternal(TabletActor, nullptr);
}

bool AEMRPlayerCharacter::HandleHubTabletInteractWithHit(AEMRHubTabletActor* TabletActor, const FHitResult& HitResult)
{
    return HandleHubTabletInteractInternal(TabletActor, &HitResult);
}

bool AEMRPlayerCharacter::HandleHubTabletInteractInternal(AEMRHubTabletActor* TabletActor, const FHitResult* HitResultOverride)
{
    // Validate hub phase + ownership + tablet widget
    // Use HitResultOverride if it hits the tablet widget component, else do a fallback line trace
    // Set custom hit result on HubTabletInteraction and Press/Release left mouse button
}
```

### Implementation Steps
1. In `UEMRGameplayAbility_Interact`, attach the hit result to `FGameplayEventData::TargetData` using `FGameplayAbilityTargetData_SingleTargetHit`.
2. Add `HandleHubTabletInteractWithHit` and `HandleHubTabletInteractInternal` to `AEMRPlayerCharacter`; refactor the existing tablet click logic into the internal helper and accept an optional hit result override.
3. Update `UEMRGameplayAbility_HubTabletInteract` to extract the first target data hit result (if present) and forward it to `HandleHubTabletInteractWithHit`, falling back to `HandleHubTabletInteract` if missing.
4. Remove the input-level tablet interception from `AEMRPlayerCharacter::HandleAbilityInput` so GA_Interact is the single source of interaction flow.
5. Verify tablet interaction only occurs during Hub phase and respects pending travel / selection committed gating.

### WorldEvents
- `EMRTags::Abilities::HubTabletInteract` is sent by `UEMRGameplayAbility_Interact` as a gameplay event for the hub tablet interactable.
- No new world events are introduced.

### Critical Constraints
- UI widgets must not mutate authoritative gameplay state directly; only the existing server RPC (`Server_SelectNightShiftByIndex`) is used by the UI.
- Hub tablet interaction must remain local-client only; server authority is unchanged.
- Do not introduce new inputs; use the existing GA_Interact input path.

### Edge Cases
- Target data missing or hit result not on the tablet widget component: fallback to local line trace; if still invalid, do nothing.
- Tablet hidden/disabled (pending travel or selection committed): no interaction should occur.
- Remote clients: interaction is routed to local client via existing RPC.
- If another interactable is in focus, GA_Interact should not trigger tablet interaction.

### Acceptance Criteria
- In Hub, the tablet is visible for the local player and shows the Night Shift selection UI.
- Interact + center aim over any clickable widget element triggers that widget as if clicked.
- Interact + center aim over non-clickable tablet areas does nothing.
- Interacting with the tablet does not block other interactables when the tablet is not targeted.
- Works reliably in multiplayer (each player’s tablet is independent).
- After Confirm and travel starts, the tablet is hidden and interaction is disabled.

---

## Assumptions
- [x] `FGameplayEventData::TargetData` can carry `FGameplayAbilityTargetData_SingleTargetHit` and be read by the triggered ability.
- [x] `FGameplayAbilityTargetDataHandle::Get(0)` and `FGameplayAbilityTargetData::GetHitResult()` are available in UE 5.7.
- [ ] GA_Interact is granted and bound to the standard interact input for Hub players.
- [ ] GA_HubTabletInteract is granted in the player’s ability set when in Hub.
- [ ] `AEMRHubTabletActor`’s widget component blocks `ECC_Visibility` when interaction is enabled.

---

## Rejected Approaches

### Approach: Input-level tablet interception (`TryHandleTabletInteract`)
**Tried**: Intercepting ability input and simulating widget clicks before GA_Interact fires.
**Failed because**: It bypasses the standard interact ability path and desynchronizes interactions from the rest of the game’s interactable system.
**Lesson**: Keep tablet interaction within GA_Interact flow to match player expectations and existing interactable behavior.

### Approach: Rely on hover-only click (`GetHoveredWidgetComponent`)
**Tried**: Using `UWidgetInteractionComponent` hover state to decide clicks.
**Failed because**: Hover state depends on tick timing and enabled hit testing, making it unreliable for a single input press.
**Lesson**: Use explicit hit results for deterministic widget clicks.

---

## Prototype Validation

### Round 1
**Tested**: Passing `FHitResult` through `FGameplayEventData::TargetData` from GA_Interact and consuming it in GA_HubTabletInteract; refactoring tablet click logic into a helper that accepts optional hit results.
**Worked**: UE 5.7 APIs support `FGameplayAbilityTargetData_SingleTargetHit` and `TargetData.Get(0)->GetHitResult()` (validated from engine source).
**Failed**: None observed in code-level prototyping.
**Wrong Assumptions**: None.
**Spec Changes**: Added TargetData-based hit forwarding and removal of input-level tablet interception.

### Round 2
**Tested**: Removing `TryHandleTabletInteract` interception from `HandleAbilityInput` to ensure GA_Interact is the only interaction path.
**Worked**: No other code references require the interception path; GA input flow remains intact.
**Failed**: None observed in code-level prototyping.
**Wrong Assumptions**: None.
**Spec Changes**: None (validation pass).

---

## Changelog

### v1
- Added Technical Specs for hub tablet interaction flow, TargetData hit forwarding, and input path cleanup.
- Recorded prototype validation and rejected approaches.

### v2
- Validated removal of input-level tablet interception; no spec changes.

---

## Blocker
