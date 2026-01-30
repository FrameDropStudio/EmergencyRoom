# Feature: Item Dispenser 2

## Status: APPROVED

## Requirements

### Problem
Players need to order multiple quantities of a single item from the dispenser, with a clear in-world flow for choosing the item and quantity, and items should drop from a configurable spawn point instead of the tray.

### What the Player Can Do
- Enter an item’s 4-digit code on the keypad and confirm to select that item for the current order.
- Use physical "+" and "-" buttons to increase or decrease the order quantity for the selected item.
- Confirm to begin dispensing the order.
- Cancel the current order (clearing selection/quantity) to choose a different item.
- While an order is active, the player cannot select a different item type until the order is finished or cancelled.
- Watch ordered items spawn at a designer-placed spawn point above the room and fall, with a small delay between each item.

### Acceptance Criteria
- The dispenser only allows one active item type per order.
- Quantity is clamped between 1 and 20.
- "+" increases quantity and "-" decreases quantity (never below 1).
- Confirming with a valid selection and quantity starts dispensing; items spawn one by one with a delay between spawns.
- The spawn location is designer-configurable via a placed point in the level.
- The tray is not used for spawning or holding purchased items.
- The dispenser blocks selection of other items while an order is active (from selection until all items are spawned).
- The order is finished when all items are spawned; the dispenser then unlocks even if items are not picked up.
- The player cannot cancel after confirm has begun dispensing.
- The existing keypad behavior for entering codes still works.

### Out of Scope
- UI overlays or menus.
- Complex inventory management or refunds.
- Multi-item carts (ordering different item types at once).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` / `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - current dispenser actor, keypad handling, spawn/lock logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - confirm input routing and line-trace button selection.
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h` / `Source/LOD/Private/UI/Interaction/EMRItemDispenserSlotWidget.cpp` - slot label widget (code + cost).
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - examples of timer-based delays.

### Existing Patterns
- Button selection via line trace on `Confirm` input.
- Timed actions driven by `GetWorldTimerManager().SetTimer`.

### Terminology
- Order, Quantity, Spawn Point, Dispenser Lock

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - add order state, quantity, spawn point, and plus/minus buttons.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - implement order selection, timed multi-spawn, and new lock behavior.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - extend dispenser button enum and RPC signature.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - route + and - button presses to dispenser.

### Data Structures
```cpp
UENUM()
enum class EEMRItemDispenserButtonType : uint8
{
    Digit,
    Confirm,
    Reset,
    Increase,
    Decrease
};

UENUM()
enum class EEMRItemDispenserOrderState : uint8
{
    Idle,
    Selected,
    Dispensing
};

UCLASS()
class LOD_API AEMRItemDispenser : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

protected:
    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
    FComponentReference IncreaseButtonMesh;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
    FComponentReference DecreaseButtonMesh;

    UPROPERTY(EditInstanceOnly, Category = "EMR|Dispenser|Spawn", meta = (AllowedClasses = "/Script/Engine.TargetPoint"))
    TObjectPtr<AActor> ItemSpawnPoint = nullptr;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Spawn", meta = (ClampMin = "0.05"))
    float SpawnInterval = 0.15f;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Order", meta = (ClampMin = "1", ClampMax = "20"))
    int32 MaxOrderQuantity = 20;

    UPROPERTY(ReplicatedUsing = OnRep_OrderState)
    EEMRItemDispenserOrderState OrderState = EEMRItemDispenserOrderState::Idle;

    UPROPERTY(ReplicatedUsing = OnRep_SelectedSlotIndex)
    int32 SelectedSlotIndex = INDEX_NONE;

    UPROPERTY(ReplicatedUsing = OnRep_SelectedQuantity)
    int32 SelectedQuantity = 1;

private:
    FTimerHandle DispenseTimerHandle;
    int32 RemainingSpawnCount = 0;
    TWeakObjectPtr<const UEMRItemData> ActiveItemData;

    void HandleIncreasePressed();
    void HandleDecreasePressed();
    void BeginOrderSelection(int32 SlotIndex);
    void CancelOrderSelection();
    void BeginDispensingOrder(AEMRPlayerCharacter* Instigator);
    void HandleDispenseTick();
    void FinishOrder();

    bool IsIncreaseButtonComponent(const UPrimitiveComponent* Component) const;
    bool IsDecreaseButtonComponent(const UPrimitiveComponent* Component) const;
};
```

### Implementation Steps
1. Extend `EEMRItemDispenserButtonType` with `Increase` and `Decrease`. Add `IncreaseButtonMesh` and `DecreaseButtonMesh` component references to the dispenser.
2. Add order state replication (`OrderState`, `SelectedSlotIndex`, `SelectedQuantity`) and implement OnRep handlers to keep client-side display consistent (even if no UI is shown).
3. Change confirm flow:
   - If `OrderState == Idle`, confirm resolves the current keypad code to a slot and sets selection (`OrderState = Selected`, `SelectedSlotIndex`, `SelectedQuantity = 1`).
   - If `OrderState == Selected`, confirm starts dispensing; once dispensing starts, ignore reset/+/-.
4. Change reset behavior:
   - If `OrderState == Idle`, reset clears keypad input and digit mesh states (existing behavior).
   - If `OrderState == Selected`, reset cancels the order (clears selection, quantity, and keypad state).
   - If `OrderState == Dispensing`, reset does nothing.
5. Block new item selection while order active:
   - Ignore `HandleDigitPressed` while `OrderState != Idle`.
6. Implement +/- quantity adjustments:
   - `Increase` increments `SelectedQuantity` up to `MaxOrderQuantity` when `OrderState == Selected`.
   - `Decrease` decrements down to 1 when `OrderState == Selected`.
7. Remove tray usage:
   - Do not attach spawned items to the tray.
   - Remove tray lift/lock logic and `UnlockIfItemCollected` behavior.
8. Spawn from placed point with delay:
   - Add `ItemSpawnPoint` (instance-only) and use its world transform for spawning items.
   - On dispense, compute total cost: `ItemPrice * SelectedQuantity` and spend once.
   - Spawn the first item immediately, then schedule the remaining items with `SpawnInterval` using a timer.
   - When `RemainingSpawnCount` reaches 0, call `FinishOrder()` to clear selection and unlock.
   - If `ItemSpawnPoint` is null, fall back to dispenser transform and log a warning.
9. Update player input routing:
   - In `TryHandleItemDispenserButtonSelect`, add checks for `IncreaseButtonMesh` and `DecreaseButtonMesh`, and call `Server_HandleItemDispenserButtonPressed` with new button types.

### WorldEvents
- Spending money still uses `EMRTags::SetByCaller::SpendMoney` with total cost.
- Success/failure cues continue to play on confirm actions (selection failure vs. dispense failure).

### Critical Constraints
- Server-authoritative: selection state, quantity changes, and item spawning occur on server only.
- Quantity range is 1-20 inclusive.
- After dispensing starts, cancel is disabled.
- Order completes when all items are spawned; pickup does not affect lock state.
- Items spawn at the placed spawn point (not the tray).

### Edge Cases
- Missing spawn point -> spawn at dispenser and log warning.
- Missing item data or world item class -> failure cue, no selection/dispense.
- SpendMoney GE missing -> failure cue, do not start dispensing.
- Multiple players pressing buttons -> server input order wins.

### Acceptance Criteria
- Entering a valid code and confirm selects an item and locks selection.
- +/- changes quantity between 1 and 20 before dispensing.
- Confirming again starts dispensing with delayed spawns from the configured point.
- Dispenser becomes available again when all items are spawned.
- Reset cancels selection before dispensing; reset does nothing during dispensing.

---

## Assumptions
- [ ] A designer will place and assign `ItemSpawnPoint` on each dispenser instance.
- [ ] SpendMoney GE allows negative budgets.
- [ ] Slot ItemData has a valid `WorldItemClass` for spawning.

---

## Rejected Approaches

### Approach: Keep tray lift + attach spawned items
**Tried**: Considered keeping tray animation and attaching items to the tray before dropping.
**Failed because**: New requirements explicitly state items should spawn from a map-placed point and the tray should not be used.
**Lesson**: Remove tray usage from the dispense flow entirely.

---

## Prototype Validation

### Round 1
**Tested**: Timer-based repeated spawn pattern in a scratch prototype.
**Worked**: `GetWorldTimerManager().SetTimer` + decrementing remaining count matches existing patterns in Interaction systems.
**Failed**: No runtime compile/test executed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Confirmed timer-driven spawn loop is viable.

### Round 2
**Tested**: Spawn point resolution plan (instance-only actor reference with TargetPoint restriction).
**Worked**: Fits existing editor usage patterns; fallback to dispenser transform keeps flow robust.
**Failed**: No runtime compile/test executed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Added explicit helper functions for + / - button component checks.

---

## Changelog

### v1
- Added Technical Specs for multi-quantity orders, spawn point dispensing, and plus/minus controls.

### v2
- Clarified increase/decrease button component helpers.

---

## Blocker
