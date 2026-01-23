# Feature: Refactor Interaction System

## Status: APPROVED

## Requirements

### Problem
The current interaction input often targets the wrong thing (e.g., the Lab Analyzer machine instead of the tube), making item pickup/use unreliable while still needing to keep controller inputs limited to Interact + Confirm. We also need a consistent way to classify “exam machines” so Interact only applies to them.

### What the Player Can Do
- Use Interact to start/enter interactions with exam machines only.
- Use Confirm to pick up items, place items, and use items on other interactable objects in the world (including patients).
- Use Confirm to interact with world-space widgets and machine-specific buttons/sliders when applicable.
- Reliably interact with the item in front of them even if a large machine is behind it.
- While carrying an item, Confirm uses it on a valid target first; if no valid target exists, it places the item.
- While carrying an item, Confirm does not click world widgets; if aiming at a world widget it does nothing.
- If Confirm would both hit a world widget and use an item, it does nothing (player must put the item down to click the widget).

### Acceptance Criteria
- Pressing Interact while aiming at a pickup item does not activate a machine; it only starts a machine interaction when a machine is in focus.
- Exam machines are identified in a consistent, scalable way so future machines work with Interact without special-case code.
- Pressing Confirm on an item in front of a machine picks the item (or uses it if already carried) instead of activating the machine.
- While carrying an item, Confirm prioritizes “use on target” (e.g., patient, lab analyzer) before “place on ground” unless a world widget is in focus.
- Confirm can use an item on a patient (e.g., oral medication) by aiming at the patient and pressing Confirm.
- Confirm still triggers world-space widget clicks and existing confirm-based machine button/slider interactions when not carrying an item.
- Items are prioritized by Confirm over other non-item interactables when both are in front.
- If the player is carrying an item and aiming at a world widget, Confirm does nothing (no widget click, no item use).

### Out of Scope
- Adding new input actions or controller bindings.
- Redesigning exam mechanics, item behaviors, or UI beyond interaction routing.
- Reworking non-interaction gameplay systems.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Routes Confirm input, world widget clicks, and machine-specific button/slider traces.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares input handling and interaction helpers.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - GA_Interact sphere-sweep target selection and event dispatch; handles carried item use/place.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_Interact.h` - Trace parameters for GA_Interact.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Client-side interactable selection for highlight/targeting.
- `Source/LOD/Public/Interfaces/EMRInteractableInterface.h` - Interaction event payload contract.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Default interaction event tag and name/hover UI.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machines implement interactable interface and emit machine tags.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Tube sets interaction tag to Item::Pick and use tag to LabAnalyzer::UseTube.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` / `Source/LOD/Private/Shop/EMRItemBox.cpp` - Items and boxes are interactables with carryable behavior.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` / `EMRGameplayAbility_PlaceItem.cpp` - Item pick/place abilities triggered by gameplay events.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - Uses carried tube on machine/trash when triggered by gameplay event.

### Existing Patterns
- GA_Interact performs a forward sphere sweep and selects the “best” interactable by angle/distance.
- Confirm input first tries specialized machine interactions, then world widget click.
- Interactables broadcast gameplay events via `GetInteractionEventData()` and abilities listen via tags.

### Terminology
- “Interactable interface” = `IEMRInteractableInterface`
- “Carryable” = `UEMRCarryableComponent`
- “World widget interaction” = `UWidgetInteractionComponent` click path
- Item events: `EMR.Event.Item.Pick` / `EMR.Event.Item.Place`
- Tube use event: `EMR.Event.LabAnalyzer.UseTube`

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Filter Interact to exam machines only and remove carryable use/place from Interact input.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add confirm-routing helpers + server RPC declarations.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implement confirm routing, widget gating, server-side item use/place/pick traces.
- `Source/LOD/Public/GAS/EMRTags.h` / `Source/LOD/Private/GAS/EMRTags.cpp` - No new tags; use `EMR.Machine.*` root for machine identification.

### Data Structures
```cpp
// EMRPlayerCharacter.h (private)
UFUNCTION(Server, Reliable)
void Server_HandleConfirmInteraction(const FVector_NetQuantize& ViewLocation,
                                     const FVector_NetQuantizeNormal& ViewDirection);

bool HasWorldWidgetUnderCrosshair(FHitResult& OutHit) const;
bool FindBestItemHit(const FVector& ViewLocation,
                     const FVector& ViewDirection,
                     FHitResult& OutBestHit) const;
bool FindBestUsableTargetHit(const FVector& ViewLocation,
                             const FVector& ViewDirection,
                             const AActor* CarriedActor,
                             FHitResult& OutBestHit) const;
bool IsItemActor(const AActor* Actor) const;

// EMRGameplayAbility_Interact.cpp (static helper in cpp)
static bool IsExamMachineEventTag(const FGameplayTag& EventTag);
```

### Implementation Steps
1. **Exam machine identification (Interact input)**  
   - Add `IsExamMachineEventTag()` in `EMRGameplayAbility_Interact.cpp` that returns `EventTag.MatchesTag(EMRTags::Machine::Any)`.  
   - After `GetInteractionEventData`, early‑out if tag is not a machine tag.  
   - Remove the carryable use/place branch from GA_Interact so Interact never uses or places items.

2. **World widget gating (Confirm input)**  
   - Add `HasWorldWidgetUnderCrosshair()` in `AEMRPlayerCharacter` that performs the same line trace as `TryHandleWorldWidgetClick` but only detects `UWidgetComponent` hits (no click).

3. **Confirm routing in `HandleAbilityInput`**  
   - If `AbilityInputID == Confirm` and the player is **carrying an item**:  
     - If `HasWorldWidgetUnderCrosshair()` returns true → **return immediately** (do nothing).  
     - Otherwise, call `Server_HandleConfirmInteraction(ViewLocation, ViewDirection)` and **return** (do not click widgets).
- If **not carrying an item**:  
    - Run a local `FindBestItemHit(...)`; if a candidate exists, call `Server_HandleConfirmInteraction(ViewLocation, ViewDirection)` and **return** (prevents widget click).  
    - Preserve existing exam-specific confirm handlers (ultrasound sliders, CT scan buttons, lab analyzer buttons) when those machines are active.  
    - If no item candidate exists, proceed to `TryHandleWorldWidgetClick(Confirm)` to keep current widget behavior.

4. **Server-side confirm interaction (authoritative)**  
   - Implement `Server_HandleConfirmInteraction` to run a **server trace** using the provided view location/direction and the same `TraceRadius/TraceDistance/MaxInteractAngle` values as the interactable detection component.  
   - If the server detects a **carried item**:
     - Use `FindBestUsableTargetHit` to choose a non-item interactable target (patients, machines, etc.).  
     - If a target exists: build `UseObjectEventData` via the carried `UEMRCarryableComponent`, add `TargetData` (single hit), and send via `IEMRGameplayEventInterface::SendGameplayEvent`.  
     - If no target exists: build `PlaceObjectEventData` and send.
   - If **no carried item**:
     - Use `FindBestItemHit` to select the best item candidate (actor has `UEMRCarryableComponent`, `IsCarried == false`).  
     - If found, build interaction event data from the item’s interactable interface, add `TargetData` (single hit), and send via `SendGameplayEvent`.

5. **Priority & filtering rules**  
- `FindBestItemHit` filters to carryable, non-carried actors only.  
- `FindBestUsableTargetHit` filters to interactables that are **not** items (no `UEMRCarryableComponent`) and are enabled.  
- Always ignore `this` and the carried actor during confirm traces.

### WorldEvents
- **Interact input** → `EMR.Machine.*` (via GA_Interact)  
  - Payload: `FGameplayEventData` from `GetInteractionEventData()`, `TargetData` = `FGameplayAbilityTargetData_SingleTargetHit`.
- **Confirm item pickup** → `EMR.Event.Item.Pick` (or item’s interaction tag)  
  - Payload: `FGameplayEventData` from item’s `GetInteractionEventData()`, `TargetData` = hit.
- **Confirm item use** → `CarryableComponent.UseObjectEventTag` (e.g., `EMR.Event.LabAnalyzer.UseTube`)  
  - Payload: `Instigator = Player`, `Target = Interactable target`, `OptionalObject = carried item`, `TargetData` = hit.
- **Confirm item place** → `CarryableComponent.PlaceObjectEventTag` (e.g., `EMR.Event.Item.Place`)  
  - Payload: `Instigator = Player`, `Target/OptionalObject = carried item`.

### Critical Constraints
- **No new input actions**; only Interact + Confirm.  
- **Interact** must only trigger exam machines (tagged `EMR.Machine.*`).  
- **Confirm while carrying an item + world widget in focus** must do **nothing**.  
- **Item use before place** unless blocked by widget.  
- **Server-authoritative** event dispatch for pick/use/place.

### Edge Cases
- Carried item lacks `UseObjectEventTag` or `PlaceObjectEventTag` → no event sent (input becomes a no-op).  
- Interactable disabled (`IsInteractableEnabled == false`) → ignored during confirm traces.  
- Carried item target is another item → treated as “no valid target,” so item is placed instead.  
- Widget in focus while carrying item → no click and no item use.  
- Machine tag missing or invalid → Interact does nothing.

### Acceptance Criteria
- Interact only triggers `EMR.Machine.*` events; item interactions are unreachable via Interact.  
- Confirm picks items in front even if a machine is behind them.  
- Confirm uses carried items on patients/machines before placing.  
- Confirm does nothing when a world widget is in focus and an item is carried.  
- Confirm retains existing widget and machine-button interactions when not carrying an item.

---

## Assumptions
- [x] `EMR.Machine.*` tags exist and are already used by `AEMRBaseMachine` and `AEMRLabAnalyzerMachine`.
- [ ] All pickup items expose `UEMRCarryableComponent` and implement `IEMRInteractableInterface`.
- [ ] Server can reliably trace using provided view location/direction for confirm interactions.
- [ ] Client/local item trace is close enough to server trace to safely gate widget clicks.

---

## Rejected Approaches

### Approach: Hard-coded class allowlist for exam machines
**Tried**: Considered explicit class checks (`AEMRBaseMachine` or `AEMRLabAnalyzerMachine`).  
**Failed because**: Not scalable; every new machine would require code changes.  
**Lesson**: Use gameplay tags (`EMR.Machine.*`) as the canonical, data-driven classification.

### Approach: Add a new input action for item interactions
**Tried**: Considered separate “Use Item” input.  
**Failed because**: Conflicts with controller feel and project constraint of only Interact + Confirm.  
**Lesson**: Must route actions via Confirm with clear priority rules.

---

## Prototype Validation

### Round 1
**Tested**: Used `EMRTags::Machine::Any` to filter Interact events in `EMRGameplayAbility_Interact.cpp`.  
**Worked**: The tag exists and is available for filtering; compile-safe usage.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Confirmed machine identification via `EMR.Machine.*` tags.

### Round 2
**Tested**: Sketched local item trace gating to decide whether Confirm should click widgets.  
**Worked**: The needed trace data (camera location/forward + detection distances) is already available on `AEMRPlayerCharacter`.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Added local `FindBestItemHit` gating before widget click.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation.

### v2
- Added local item gating before widget click and clarified confirm routing.

---

## Blocker
