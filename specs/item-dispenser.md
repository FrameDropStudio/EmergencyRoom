# Feature: Item Dispenser

## Status: APPROVED

## Requirements

### Problem
Players need an in-world way to purchase clinic items without menus, using a physical vending-machine style dispenser.

### What the Player Can Do
- Walk up to a dispenser and see a 3x3 grid of items behind glass, each labeled with a unique 4-digit product number (assigned on machine spawn) and a cost.
- Press physical keypad number meshes (0-9) to enter a product number; pressed keys visibly move and remain pressed until reset.
- Press a reset button mesh to clear the entered code and return all pressed key meshes to their unpressed state.
- Press a confirm button mesh to attempt a purchase.
- On a valid purchase, see/hear a success cue, the hospital money is reduced by the item cost (even if it goes negative), and a tray/platform lifts the purchased item inside the machine.
- Pick up the dispensed item using the existing confirm pickup input; any player can pick it up.
- If the input is invalid, see/hear a failure cue and nothing else happens.
- The dispenser remains locked/unusable while a dispensed item is uncollected.

### Acceptance Criteria
- Each dispenser presents exactly 9 items in a 3x3 grid, each with a visible 4-digit product number and cost.
- Product numbers are randomized 4-digit codes (digits 0-9) when the machine spawns.
- Keypad number meshes latch in the pressed state when pressed and remain so until reset.
- Reset clears the entered code and returns all pressed key meshes to an unpressed state.
- The keypad includes a distinct confirm mesh that triggers the purchase attempt.
- Players may enter any number of digits up to the point where all number meshes are pressed; any non-matching input fails.
- Confirming a valid code always succeeds regardless of current money; budget may go negative.
- If the current economy system blocks negative money, it must be changed to allow negative values.
- A successful purchase spawns a new pickup actor, plays success cue, and animates the tray/platform lift.
- An invalid code plays a failure cue and does not change money or dispense an item.
- While a dispensed item exists and is uncollected, the dispenser cannot accept new purchases.
- Any player can pick up the dispensed item.
- Displayed items behind glass are visual-only and are not removed or altered by purchases.

### Out of Scope
- Inventory UI screens or overlays.
- Restocking, limited stock counts, or multi-quantity purchases.
- Refunds, change, discounts, or promotions.
- Automatic item placement into inventory without pickup.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Shop/EMRItemData.h` - Item data includes price, world item class, and mesh.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Pickup actor used for world items; implements interactable interface.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Builds interaction event data and handles pickup logic.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Pickup/drop ability triggered by gameplay events.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input flow and server-side interaction routing.
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Interaction metadata + highlight/display name behavior.
- `Source/LOD/Public/Interfaces/EMRInteractableInterface.h` - Interactable contract used by world actors.
- `Source/LOD/Public/Components/EMRInteractableDetectionComponent.h` - Client-side detection of interactables.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` - Economy data asset for spend/grant money effects.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Example of spending money via SetByCaller tag.
- `Source/LOD/Public/GAS/EMRTags.h` - SpendMoney/GrantMoney SetByCaller tags; item event tags.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Success/failure gameplay cue pattern.

### Existing Patterns
- Gameplay cues for success/failure are executed by machines via GameplayCue tags.
- Item pickups are driven by gameplay events and the pick-item ability.
- Interactables use a component + interface to provide display name and interaction data.

### Terminology
- Interactable, Carryable, ItemData, Budget/SpendMoney tags, Gameplay Cue

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - add EMR.Machine.ItemDispenser tag.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define EMR.Machine.ItemDispenser tag.
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - new dispenser actor and data structs.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - dispenser behavior, input handling, spawning.
- `Source/LOD/Public/UI/Interaction/EMRItemDispenserSlotWidget.h` - widget API for code/cost.
- `Source/LOD/Private/UI/Interaction/EMRItemDispenserSlotWidget.cpp` - widget implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add dispenser input handling + RPC.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - route confirm input to dispenser button presses.

### Data Structures
```cpp
USTRUCT(BlueprintType)
struct FEMRItemDispenserDigitButtonDef
{
    GENERATED_BODY();

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
    FComponentReference ButtonMesh;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser", meta = (ClampMin = "0", ClampMax = "9"))
    int32 Digit = 0;
};

USTRUCT(BlueprintType)
struct FEMRItemDispenserSlotDef
{
    GENERATED_BODY();

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.StaticMeshComponent"))
    FComponentReference DisplayMesh;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser", meta = (UseComponentPicker, AllowedClasses = "/Script/UMG.WidgetComponent"))
    FComponentReference SlotWidget;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser")
    TObjectPtr<const UEMRItemData> ItemData = nullptr;
};

UENUM()
enum class EEMRItemDispenserButtonType : uint8
{
    Digit,
    Confirm,
    Reset
};

UCLASS()
class LOD_API UEMRItemDispenserSlotWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
    void SetProductCodeText(const FText& InText);

    UFUNCTION(BlueprintCallable, Category = "EMR|Dispenser")
    void SetCostText(const FText& InText);

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<class UTextBlock> ProductCodeText = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<class UTextBlock> CostText = nullptr;
};

UCLASS()
class LOD_API AEMRItemDispenser : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRItemDispenser();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    void HandleDigitPressed(int32 Digit, AEMRPlayerCharacter* Instigator);
    void HandleConfirmPressed(AEMRPlayerCharacter* Instigator);
    void HandleResetPressed(AEMRPlayerCharacter* Instigator);

    bool GetDigitForComponent(const UPrimitiveComponent* Component, int32& OutDigit) const;
    bool IsConfirmButtonComponent(const UPrimitiveComponent* Component) const;
    bool IsResetButtonComponent(const UPrimitiveComponent* Component) const;

protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Dispenser|Components")
    TObjectPtr<UStaticMeshComponent> MachineMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Dispenser|Components")
    TObjectPtr<UStaticMeshComponent> TrayMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Dispenser|Components")
    TObjectPtr<USceneComponent> TrayItemAnchor = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Dispenser|Components")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Slots")
    TArray<FEMRItemDispenserSlotDef> Slots;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad")
    TArray<FEMRItemDispenserDigitButtonDef> DigitButtons;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
    FComponentReference ConfirmButtonMesh;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
    FComponentReference ResetButtonMesh;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Dispenser|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag SuccessCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Dispenser|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag FailureCueTag;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Tray")
    FVector TrayLiftOffset = FVector(0.f, 0.f, 25.f);

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Tray", meta = (ClampMin = "0.05"))
    float TrayLiftDuration = 0.5f;

    UPROPERTY(EditAnywhere, Category = "EMR|Dispenser|Keypad")
    FVector DigitButtonPressOffset = FVector(0.f, 0.f, -2.f);

    UPROPERTY(ReplicatedUsing = OnRep_SlotCodes)
    TArray<int32> SlotCodes;

    UPROPERTY(ReplicatedUsing = OnRep_PressedDigitsMask)
    uint16 PressedDigitsMask = 0;

    UPROPERTY(ReplicatedUsing = OnRep_LockedState)
    bool bLocked = false;

    UPROPERTY(ReplicatedUsing = OnRep_TrayLiftState)
    bool bTrayLiftActive = false;

    UPROPERTY(Replicated)
    float TrayLiftStartTime = 0.f;

    UFUNCTION()
    void OnRep_SlotCodes();

    UFUNCTION()
    void OnRep_PressedDigitsMask();

    UFUNCTION()
    void OnRep_LockedState();

    UFUNCTION()
    void OnRep_TrayLiftState();

private:
    TArray<int32> CurrentInputDigits;
    TWeakObjectPtr<AActor> DispensedItem;
    FVector TrayStartLocation = FVector::ZeroVector;
    TMap<int32, FTransform> DigitButtonStartTransforms;

    void CacheButtonTransforms();
    void ApplyDigitButtonState(int32 Digit, bool bPressed);
    void ResetAllDigitButtons();

    void GenerateSlotCodes();
    bool TryResolveSlotFromInput(int32& OutSlotIndex) const;
    bool TrySpendMoney(float Cost, UObject* SourceObject) const;
    void SpawnDispensedItem(const UEMRItemData* ItemData);
    void StartTrayLift();
    void UpdateTrayLift(float DeltaSeconds);
    void UnlockIfItemCollected();
    void PlayResultCue(bool bSuccess, AEMRPlayerCharacter* Instigator);
};
```

### Implementation Steps
1. Add `EMR.Machine.ItemDispenser` gameplay tag to `EMRTags.h/.cpp`.
2. Create `UEMRItemDispenserSlotWidget` (C++) with `ProductCodeText` + `CostText` and setter functions.
3. Implement `AEMRItemDispenser` actor:
   - Build mesh hierarchy (MachineMesh root, TrayMesh + TrayItemAnchor).
   - Add `UEMRInteractableComponent` and set display name + interaction tag.
   - Use `Slots` array (size 9) to assign ItemData and component references.
   - In `OnConstruction`, resolve display meshes + slot widgets; apply `ItemData->GetWorldItemMesh()` to visual mesh; cache button start transforms; configure keypad collision to block `WorldWidgetInteractionTraceChannel` (same as lab analyzer).
   - In `BeginPlay` (server only), generate unique 4-digit slot codes (0-9999, re-roll duplicates), fill `SlotCodes`, and call `OnRep_SlotCodes` to update UI with zero-padded codes (`%04d`) and item cost.
4. Implement keypad input handling (server-authoritative):
   - `HandleDigitPressed` sets pressed mask bit, appends digit to `CurrentInputDigits`, and updates button transform.
   - `HandleResetPressed` clears mask + input digits and restores button transforms.
   - `HandleConfirmPressed` validates input: build 4-digit string from `CurrentInputDigits` (zero-padded), compare exact match to slot code; if match and ItemData valid, proceed; otherwise play failure cue. Confirm does not clear pressed digits (reset button is the only clear).
5. Purchase flow (server only):
   - Deduct money using `UEMRAssetManager::Get().CollectLoadedEconomySystemGenerics()` and `TeamASC->ApplyGameplayEffectSpecToSelf()` with `EMRTags::SetByCaller::SpendMoney` set to `-Cost` (same pattern as `EMRExamQueueSubsystem`).
   - Allow negative budgets (do not clamp in code).
   - Spawn a new item actor using `ItemData->GetWorldItemClass()` at `TrayItemAnchor` and call `SetItemData()` + `SetQuantity(1)` if it is an `AEMRItemActor`.
   - Lock dispenser: set `bLocked=true` and disable `InteractableComponent`.
   - Start tray lift animation and play success cue.
6. Tray animation:
   - Store `TrayStartLocation` on BeginPlay and animate towards `TrayLiftOffset` using `bTrayLiftActive` + `TrayLiftStartTime` replicated; update in `Tick` on server/clients.
7. Unlocking:
   - While locked, ignore keypad input.
   - Each tick on server, if a dispensed `AEMRItemActor` exists and `CarryableComponent->IsCarried()` is true (or actor invalid), clear `DispensedItem`, reset tray state, unlock, and keep keypad in its current pressed state (reset still required).
8. Player input routing:
   - Add `TryHandleItemDispenserButtonSelect` to `AEMRPlayerCharacter` using the same line-trace channel/distance as lab analyzer.
   - If the hit component belongs to a dispenser, call a new server RPC `Server_HandleItemDispenserButtonPressed(AEMRItemDispenser*, EEMRItemDispenserButtonType, int32 Digit)`.
   - Insert the handler in `HandleAbilityInput` after item pickup checks and before `TryHandleLabAnalyzerButtonSelect` so keypad presses are handled when not carrying items.

### WorldEvents
- Gameplay event tag: `EMR.Machine.ItemDispenser` (for interact highlight/compatibility with machine event routing).
- Gameplay cue tags: `SuccessCueTag` / `FailureCueTag` executed on the instigator's ASC (or nearby players if desired).
- Economy: apply spend effect with `EMRTags::SetByCaller::SpendMoney` magnitude set to negative cost.

### Critical Constraints
- Server-authoritative: all keypad state, purchases, spawning, and money deductions occur on server only.
- No UI overlays: only widget components in-world.
- Budget can go negative; no clamping when spending.
- Dispenser locked while dispensed item is uncollected; ignore all keypad inputs while locked.
- Display meshes are visual-only and never removed.

### Edge Cases
- Slot has missing ItemData or invalid WorldItemClass -> play failure cue and do not spawn.
- Economy generics or SpendMoney GE missing -> log warning and play failure cue.
- Duplicate generated slot codes -> re-roll until unique or max attempts.
- Pressing a digit already pressed -> ignore.
- Confirm with input length != 4 -> failure cue.
- Multiple players pressing digits -> server order defines input; all clients see pressed state.

### Acceptance Criteria
- 3x3 slot grid with unique 4-digit codes generated on spawn and visible with cost.
- Physical keypad digits latch when pressed; reset clears input and visuals.
- Confirm validates exact 4-digit input and dispenses only on match.
- Successful purchase always deducts money (can be negative), plays success cue, spawns a pickup item, and animates tray lift.
- Invalid input plays failure cue and changes nothing.
- Dispenser locks while item remains uncollected; any player can pick the item up.

---

## Assumptions
- [x] Budget attribute is not clamped in code (checked `UEMRTeamAttributeSet`).
- [ ] SpendMoney gameplay effect does not clamp budget to >= 0 (asset-side).
- [ ] Item slot widget components are assigned a widget class derived from `UEMRItemDispenserSlotWidget`.
- [ ] Slot ItemData WorldItemClass is `AEMRItemActor` (or subclass) so it can be picked up.
- [ ] Economy system generics are loaded before dispensers are used.

---

## Rejected Approaches

### Approach: Custom dispensed item subclass to detect pickup
**Tried**: Considered spawning a custom `AEMRItemActor` subclass with pickup callbacks.
**Failed because**: Would override per-item world class defined in `UEMRItemData` and break item-specific behavior.
**Lesson**: Track pickup state via carryable state on the spawned actor instead of forcing a custom class.

### Approach: Replicate tray component transform directly
**Tried**: Considered relying on component transform replication for tray animation.
**Failed because**: No existing pattern in the codebase; uncertain replication behavior for subcomponents.
**Lesson**: Use a replicated start time + local tick animation for deterministic tray motion.

---

## Prototype Validation

### Round 1
**Tested**: `FComponentReference` resolution for keypad/button meshes via a scratch prototype.
**Worked**: `FComponentReference::GetComponent()` can resolve `UPrimitiveComponent` owners (matches lab analyzer pattern).
**Failed**: No runtime compile/test executed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Confirmed keypad component referencing via `FComponentReference` is viable.

### Round 2
**Tested**: Team ASC lookup + SpendMoney GE application using a scratch prototype.
**Worked**: Header usage and flow mirrors `EMRExamQueueSubsystem` (GameState -> TeamASC -> SpendMoney GE).
**Failed**: No runtime compile/test executed in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Clarified money spend path uses GameState TeamASC.

---

## Changelog

### v1
- Added Technical Specs, data structures, assumptions, and prototype validation.

### v2
- Clarified code formatting, confirm behavior, and spend-money path.

---

## Blocker
