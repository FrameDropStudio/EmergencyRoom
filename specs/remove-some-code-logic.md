# Feature: remove-some-code-logic

## Status: APPROVED

## Requirements

### Problem
The shop system and item boxes are no longer part of the game. Players should still use items normally, but without any shop or item box interactions.

### What the Player Can Do
- Continue to pick up, carry, place, and use items that are pre-placed in levels.
- Never open or interact with any shop interface or purchase flow.
- Never interact with or see item boxes in the world.

### Acceptance Criteria
- The shop UI and any shop-related interaction never appear in-game.
- No shop purchase actions can be triggered during play.
- No item boxes exist in levels or interactions.
- Item interactions (pick/place/use) work as before with pre-placed items.
- The game runs without errors/warnings related to removed shop or item box features.

### Out of Scope
- Adding a replacement system for item acquisition.
- Changing item behavior, balance, or content.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Shop/EMRShopWidget.h` - Shop UI entry point (loads items, cart, checkout).
- `Source/LOD/Private/UI/Shop/EMRShopWidget.cpp` - Shop UI behavior, checkout RPC call.
- `Source/LOD/Public/UI/Shop/EMRShopItemSlotWidget.h` - Shop item tile widget.
- `Source/LOD/Private/UI/Shop/EMRShopItemSlotWidget.cpp` - Adds items to cart.
- `Source/LOD/Public/UI/Shop/EMRShoppingCartEntryWidget.h` - Cart row widget.
- `Source/LOD/Private/UI/Shop/EMRShoppingCartEntryWidget.cpp` - Cart entry display logic.
- `Source/LOD/Public/Shop/EMRShopTypes.h` - Shopping cart entry + payload structs.
- `Source/LOD/Private/Shop/EMRShopTypes.cpp` - Cart payload cost calculation.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Server RPC for shop purchase.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Sends `ShopPurchase` gameplay event.
- `Source/LOD/Public/GAS/EMRTags.h` - `ShopPurchase` and `ItemBox` tags declared.
- `Source/LOD/Private/GAS/EMRTags.cpp` - `ShopPurchase` and `ItemBox` tags defined.
- `Source/LOD/Public/Shop/EMRItemBox.h` - Item box actor interface.
- `Source/LOD/Private/Shop/EMRItemBox.cpp` - Item box behavior + interaction event data.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PickItemBox.h` - Item box pickup ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItemBox.cpp` - Handles pick/drop of item boxes.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItemBox.h` - Item box placement ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItemBox.cpp` - Placement logic.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItem.h` - Item placement checks item boxes.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Item placement logic references item boxes.
- `Source/LOD/Public/Framework/EMRAssetManager.h` - Loads “ShopItem” assets.
- `Source/LOD/Private/Framework/EMRAssetManager.cpp` - Shop item load/collect functions.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - Loads shop items at init.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Loads shop items at startup.
- `Config/DefaultGame.ini` - AssetManager scans `PrimaryAssetType="ShopItem"` in `/Game/EmergencyRoom/Gameplay/Shop`.
- `Config/DefaultEngine.ini` - Redirects for shop/item box classes and properties.

### Existing Patterns
- Interactions use `EMRInteractableInterface` + `EMRInteractableComponent` to build `FGameplayEventData`.
- GAS abilities trigger on `EMRTags::Event::Item` and `EMRTags::Event::ItemBox`.
- Shop purchase flows from UI -> `AEMRPlayerController::Server_RequestShopPurchase` -> gameplay event tag `EMR.Abilities.ShopPurchase`.
- Shop UI is built with TileView/ListView widgets.

### Terminology
- “ShopItem” = primary asset type for `UEMRItemData`.
- “ShoppingCart” = list of `FShoppingCartEntry`.
- “ItemBox” = carryable container for items.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Shop/EMRShopWidget.h` - delete class (shop root widget).
- `Source/LOD/Private/UI/Shop/EMRShopWidget.cpp` - delete implementation.
- `Source/LOD/Public/UI/Shop/EMRShopItemSlotWidget.h` - delete class (shop item tile).
- `Source/LOD/Private/UI/Shop/EMRShopItemSlotWidget.cpp` - delete implementation.
- `Source/LOD/Public/UI/Shop/EMRShoppingCartEntryWidget.h` - delete class (cart row).
- `Source/LOD/Private/UI/Shop/EMRShoppingCartEntryWidget.cpp` - delete implementation.
- `Source/LOD/Public/Shop/EMRShopTypes.h` - delete `FShoppingCartEntry` + `UEMRShoppingCartPayload`.
- `Source/LOD/Private/Shop/EMRShopTypes.cpp` - delete implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - remove `Server_RequestShopPurchase` RPC declaration and shop types include/forward decls.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - remove shop purchase RPC implementation and include.
- `Source/LOD/Public/GAS/EMRTags.h` - remove `EMRTags::Abilities::ShopPurchase` and `EMRTags::Event::ItemBox::*` declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - remove the matching tag definitions.
- `Source/LOD/Public/Shop/EMRItemBox.h` - delete class.
- `Source/LOD/Private/Shop/EMRItemBox.cpp` - delete implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PickItemBox.h` - delete class.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItemBox.cpp` - delete implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItemBox.h` - delete class.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItemBox.cpp` - delete implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItem.h` - remove `AEMRItemBox` forward decl + `TryGetCarriedItemBox`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - remove item box include and logic; only allow placement when carrying an item.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - remove `AEMRItemBox` forward declaration if no longer referenced.
- `Source/LOD/Public/Framework/EMRAssetManager.h` - remove `LoadShopItems`/`CollectLoadedShopItems` APIs and `LoadedShopItem` storage.
- `Source/LOD/Private/Framework/EMRAssetManager.cpp` - remove shop item load/collect implementation.
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - remove `LoadShopItems` call during init.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - remove `LoadShopItems` call.
- `Source/LOD/Public/Subsystems/EMRShopItemPoolSubsystem.h` - delete subsystem (unused after shop removal).
- `Source/LOD/Private/Subsystems/EMRShopItemPoolSubsystem.cpp` - delete implementation.
- `Config/DefaultGame.ini` - remove `PrimaryAssetTypesToScan` entry for `ShopItem` (no shop-driven loading).
- `Config/DefaultEngine.ini` - remove shop/item box class, property, and function redirects.
- Content assets (UMG/Blueprints) referencing shop or item box classes - remove or replace to avoid load errors.

### Data Structures
No new runtime data structures are added. The key behavioral change is restricting item placement to carried items only:

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItem.h
UCLASS()
class UEMRGameplayAbility_PlaceItem : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_PlaceItem();
    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                    const FGameplayAbilityActorInfo* ActorInfo,
                                    const FGameplayTagContainer* SourceTags = nullptr,
                                    const FGameplayTagContainer* TargetTags = nullptr,
                                    FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;

private:
    bool TryGetCarriedItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemActor*& OutItem) const;
};
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp
bool UEMRGameplayAbility_PlaceItem::CanActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayTagContainer* SourceTags,
    const FGameplayTagContainer* TargetTags,
    FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    AEMRItemActor* CarriedItem = nullptr;
    return TryGetCarriedItem(ActorInfo, CarriedItem);
}
```

### Implementation Steps
1. Delete shop UI classes (`EMRShopWidget`, `EMRShopItemSlotWidget`, `EMRShoppingCartEntryWidget`) and shop types (`EMRShopTypes`).
2. Remove shop purchase RPC and gameplay tag (`ShopPurchase`) from `AEMRPlayerController` and `EMRTags`.
3. Delete item box actor and its GAS abilities (`PickItemBox`, `PlaceItemBox`); remove `ItemBox` tags.
4. Update `UEMRGameplayAbility_PlaceItem` to remove item box logic and dependency.
5. Remove `UEMRShopItemPoolSubsystem` (unused after shop removal).
6. Remove shop item load paths from `UEMRAssetManager`, `EMRRunRulesSubsystem`, and `EMRNightShiftGameMode`.
7. Clean config entries: `DefaultGame.ini` shop asset scan and `DefaultEngine.ini` redirects.
8. Remove or replace any content assets referencing deleted classes (UMG/Blueprints/maps).
9. Run a compile to confirm no missing symbols and verify item interactions still function.

### WorldEvents
- Remove `EMR.Abilities.ShopPurchase` gameplay event tag and its dispatch from `AEMRPlayerController`.
- Remove `EMR.Event.ItemBox.Pick/Place/Use` tags and all triggers tied to them.
- No new gameplay events are introduced.

### Critical Constraints
- Do not remove or alter `UEMRItemData`, `AEMRItemActor`, or the core item pick/place/use abilities.
- Items must remain usable when pre-placed in levels.
- Eliminate all shop/item box classes and their code paths (no leftover RPCs, tags, or UI hooks).
- Remove asset scans and redirects only after confirming no remaining assets rely on removed classes.

### Edge Cases
- Existing maps or blueprints containing item boxes must be cleaned, or they will fail to load.
- Any ability sets referencing removed item box abilities must be updated to avoid missing-class errors.
- If any systems still rely on `ShopItem` asset scans, removal of the scan can hide assets; verify no such dependency exists.

### Acceptance Criteria
- Shop UI, shop purchase flow, and all shop classes are fully removed.
- Item boxes cannot exist or be interacted with in any map or asset.
- Item pick/place/use works with pre-placed items without warnings.
- Project builds without references to removed shop/item box symbols.

---

## Assumptions
- [ ] No remaining UMG or Blueprint assets reference shop widgets, shop types, or item box classes.
- [ ] No ability sets/data assets reference `UEMRGameplayAbility_PickItemBox` or `UEMRGameplayAbility_PlaceItemBox`.
- [ ] No runtime system depends on `ShopItem` asset scanning after shop removal.
- [ ] Item placement should remain valid without the item box fallback path.

---

## Rejected Approaches

### Approach: Keep `UEMRShopItemPoolSubsystem` as a generic item pool
**Tried**: Reviewed references and intended usage.  
**Failed because**: There are no code references, and keeping it contradicts “remove all shop related classes.”  
**Lesson**: Remove unused subsystems rather than keep renamed leftovers.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed item box dependency in `UEMRGameplayAbility_PlaceItem` (header + cpp) and verified no remaining `ItemBox` references in those files via `rg`.  
**Worked**: The ability logic can be simplified to require only a carried item.  
**Failed**: Full project compile not run in this environment.  
**Wrong Assumptions**: None surfaced.  
**Spec Changes**: Added explicit removal of item box fallback in `UEMRGameplayAbility_PlaceItem`.

### Round 2
**Tested**: Temporarily removed `EMRTags::Abilities::ShopPurchase` declaration/definition and checked remaining `ShopPurchase` references with `rg` to confirm only shop widget + player controller paths depend on it.  
**Worked**: The shop purchase tag is isolated to shop UI and controller RPC flow.  
**Failed**: Full project compile not run in this environment.  
**Wrong Assumptions**: None surfaced.  
**Spec Changes**: Reinforced that removing shop UI/RPC removes all remaining `ShopPurchase` usages.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation (round 1)

### v2
- Added prototype validation (round 2) and confirmed shop tag usage scope

---

## Blocker
