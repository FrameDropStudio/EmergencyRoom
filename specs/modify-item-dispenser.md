# Feature: Modify item dispenser

## Status: APPROVED

## Requirements

### Problem
Players can adjust dispenser quantity, but they cannot currently see quantity or order total in-world, which makes ordering unclear.

### What the Player Can Do
- The item dispenser has a world widget that is always visible (same behavior as other world widgets in the game).
- Nearby players can read:
  - current selected quantity
  - current total cost
- Quantity updates immediately when increase/decrease is pressed.
- Cost updates only when a valid product code has been entered.
- If no valid code is entered, cost shows `0`.
- If a wrong code is confirmed, quantity stays unchanged and cost shows `0`.
- After a successful purchase, values reset to quantity `1` and cost `0`.
- After cancel/reset, values reset to quantity `1` and cost `0`.

### Acceptance Criteria
- World widget remains always visible.
- Quantity display changes on every accepted increase/decrease action.
- Cost display stays `0` until a valid slot code is resolved.
- With a valid code, cost display equals `item price * selected quantity`.
- Invalid confirm keeps quantity unchanged and sets cost display to `0`.
- Successful purchase resets display to quantity `1`, cost `0`.
- Cancel/reset resets display to quantity `1`, cost `0`.
- All nearby players see the same replicated quantity/cost values.

### Out of Scope
- Any pricing/economy rule changes.
- Any item spawn/dispensing behavior changes.
- UX redesign beyond adding/updating this quantity and cost display behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - Replicated dispenser state and component/widget references.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Quantity changes, code validation, reset/cancel/finish flows, and slot widget updates.
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h` - Existing world-widget text API pattern.
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserSlotWidget.cpp` - Existing text-setting implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Dispenser button RPC declarations.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Local button trace/selection and authoritative RPC dispatch.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Existing always-visible world widget component setup pattern (world space + draw-at-desired-size + collision settings).

### Existing Patterns
- Server-authoritative dispenser mutations replicated to all clients.
- World widget text is updated by dispenser code, not by player input code directly.
- Reset behavior is centralized in existing cancel/finish helpers and replicated out.
- Always-visible machine/world widgets are configured with `UWidgetComponent` on the actor and do not require per-player visibility toggles.

### Terminology
- `SelectedQuantity`: current amount (base/default is `1`).
- `Slot code`: 4-digit code for product selection.
- `Valid code`: code that matches a configured slot.
- `Reset/Cancel`: action returning dispenser order state to idle.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h`
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp`
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserOrderWidget.h` (new)
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserOrderWidget.cpp` (new)

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRItemDispenser.h
class UWidgetComponent;
class UEMRItemDispenserOrderWidget;

UPROPERTY(VisibleAnywhere, Category = "EMR|Dispenser|Components")
TObjectPtr<UWidgetComponent> OrderSummaryWidget = nullptr;

UPROPERTY(ReplicatedUsing = OnRep_DisplayedTotalCost)
int32 DisplayedTotalCost = 0;

UFUNCTION()
void OnRep_DisplayedTotalCost();

void UpdateOrderSummaryWidget();
void RefreshDisplayedTotalCostFromInput();
```

```cpp
// Source/LOD/Public/UI/Interaction/EMRItemDispenserOrderWidget.h
UCLASS()
class LOD_API UEMRItemDispenserOrderWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
    void SetQuantityText(const FText& InText);

    UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
    void SetTotalCostText(const FText& InText);

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> QuantityText = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TotalCostText = nullptr;
};
```

```cpp
// Source/LOD/Private/Interaction/EMRItemDispenser.cpp
void AEMRItemDispenser::RefreshDisplayedTotalCostFromInput()
{
    int32 PreviewSlotIndex = INDEX_NONE;
    int32 NewCost = 0;

    if (TryResolveSlotFromInput(PreviewSlotIndex) && Slots.IsValidIndex(PreviewSlotIndex))
    {
        if (const UEMRItemData* PreviewItemData = Slots[PreviewSlotIndex].ItemData)
        {
            NewCost = FMath::Max(0, PreviewItemData->GetItemPrice() * FMath::Max(1, SelectedQuantity));
        }
    }

    DisplayedTotalCost = NewCost;
    UpdateOrderSummaryWidget();
}
```

### Implementation Steps
1. Add a dedicated dispenser world-summary widget class (`UEMRItemDispenserOrderWidget`) with quantity and total-cost text setters.
2. Add an always-visible `UWidgetComponent` on `AEMRItemDispenser` for that summary widget (world space, no collision, draw at desired size).
3. Add replicated `DisplayedTotalCost` state on dispenser (`ReplicatedUsing`) and include it in `GetLifetimeReplicatedProps`.
4. Add dispenser helper `RefreshDisplayedTotalCostFromInput()`:
   - Resolve slot from current entered digits.
   - If valid slot: set `DisplayedTotalCost = item price * SelectedQuantity`.
   - If invalid/no valid code: set `DisplayedTotalCost = 0`.
5. Invoke helper after accepted digit input and after accepted quantity increase/decrease.
6. Keep invalid confirm behavior:
   - `SelectedQuantity` remains unchanged.
   - digit input is cleared;
   - `DisplayedTotalCost` becomes `0` (no valid code remains).
7. Ensure cancel/reset and purchase-complete paths reset display state:
   - quantity to `1` on cancel/reset and finish;
   - cost to `0`.
8. Add `UpdateOrderSummaryWidget()` + OnRep hooks (`OnRep_SelectedQuantity`, `OnRep_DisplayedTotalCost`) so all clients see consistent values.
9. Initialize/update summary widget on construction/begin play similarly to existing slot-widget refresh flow.

### WorldEvents
- No new GameplayMessage/GameplayTag event streams are introduced.
- No authoritative state mutation is moved to clients; dispenser remains server-authoritative.
- Network-visible updates are represented through replicated dispenser fields (`SelectedQuantity`, `DisplayedTotalCost`).

### Critical Constraints
- Server authority remains the source of truth for quantity, code validation, spending, and dispensing.
- Clients only display replicated values; they do not derive authoritative cost from local-only input state.
- Invalid code must never show stale/non-zero cost.
- Reset/cancel and successful order completion must always restore quantity `1` and cost `0`.
- New editor-exposed properties/components stay under `EMR` category hierarchy.

### Edge Cases
- Fewer than 4 digits entered: quantity may change, cost stays `0`.
- Four digits entered but no matching slot code: cost stays `0`.
- Wrong code confirm: quantity remains unchanged; cost becomes `0`.
- Missing item data for resolved slot: cost fallback to `0`; no crash.
- Reset pressed while in idle pre-selection state must restore quantity to `1`.
- Dedicated server does not instantiate or rely on widget rendering.
- If widget class/bindings are missing in content, gameplay state still works; only visual summary is absent.

### Acceptance Criteria
- World summary widget is always visible on dispenser.
- Quantity text updates on every accepted increase/decrease input.
- Cost text remains `0` until a valid product code is entered.
- With a valid code, cost text equals `item price * selected quantity`.
- Invalid confirm keeps quantity unchanged and sets cost text to `0`.
- Successful purchase flow resets quantity text to `1` and cost text to `0`.
- Reset/cancel flow resets quantity text to `1` and cost text to `0`.
- Nearby players observe the same replicated quantity/cost values.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Adding a new `UWidgetComponent` + dedicated widget class for dispenser summary is compile-feasible in the existing interaction module.
- [x] Replicating an explicit `DisplayedTotalCost` avoids client-side ambiguity from non-replicated input-digit order.
- [x] Existing reset/finish hooks can safely drive visual reset (quantity `1`, cost `0`) without changing spend/dispense logic.
- [x] Idle reset path can safely restore `SelectedQuantity` to `1` without changing invalid-confirm behavior (quantity unchanged on wrong code confirm).
- [ ] Existing dispenser blueprint instances will assign the new summary widget class/bindings as needed.
- [ ] Final world placement/readability of the always-visible summary widget is acceptable without additional map-specific tuning.

## Rejected Approaches

### Approach: Derive preview cost client-side from replicated `PressedDigitsMask`
**Tried**: Considered computing valid code/cost purely on clients from replicated input mask and quantity.  
**Failed because**: `PressedDigitsMask` does not preserve digit input order, but slot codes are order-dependent.  
**Lesson**: Replicate server-resolved display cost directly.

### Approach: Update cost only after confirm
**Tried**: Considered delaying any cost update until confirm path resolves a slot.  
**Failed because**: Requirement explicitly calls for cost to update when a valid code has been entered (before confirm).  
**Lesson**: Recompute display cost during input/quantity changes while staying server-authoritative.

### Approach: Reuse `SelectedSlotIndex` as pre-confirm preview state
**Tried**: Considered writing temporary preview slot into `SelectedSlotIndex` before confirm.  
**Failed because**: It couples preview UI to order lifecycle state and risks semantic regressions in existing selected/dispensing flow.  
**Lesson**: Keep preview display state separate from order execution state.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in dispenser/widget files adding (1) world summary widget component, (2) replicated `DisplayedTotalCost`, (3) server-side preview-cost recompute on digit/quantity input, and (4) reset-to-default quantity/cost behavior on reset/finish paths.  
**Worked**: Rider MCP targeted build succeeded for touched files, confirming compile feasibility of widget + replicated display state integration.  
**Failed**: Runtime visual placement/readability in actual map and assigned widget asset were not validated during architecture phase.  
**Wrong Assumptions**: None invalidated in compile validation.  
**Spec Changes**: Locked the approach on replicated display-cost state (instead of client-side reconstruction) and explicit idle-reset quantity handling.

### Round 2
**Tested**: Fresh prototype pass re-validating dispenser-only integration with explicit idle-reset quantity restoration, replicated cost OnRep refresh path, and always-visible world widget component config.  
**Worked**: Rider MCP targeted build succeeded again for touched dispenser/widget files with no player-controller changes required.  
**Failed**: Runtime UX checks (distance readability and final widget transform tuning) remain unvalidated in architect phase.  
**Wrong Assumptions**: None invalidated; round 1 assumptions held.  
**Spec Changes**: Added explicit context note for existing always-visible world-widget actor pattern and strengthened assumption coverage for idle reset behavior.

## Changelog
- `v0.1` - Added initial Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` is missing in this repository; format follows existing spec conventions.
- `v0.2` - Completed Architect Round 2, added always-visible widget pattern context, and validated reset/cost replication approach with a second prototype build.
