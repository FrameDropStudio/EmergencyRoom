# Feature: Item Sockets

## Status: APPROVED

## Requirements

### Problem
Players can pick up many different item types, but socket attachment is currently configured on the shared world item actor instead of per item definition. Because one actor class is reused across multiple items, different items cannot reliably attach to different sockets when picked up.

### What the Player Can Do
- The player can pick up different item types, and each item attaches to the intended socket for that specific item definition.
- Socket selection is not limited to hand sockets; designers can choose any valid socket on the player mesh setup.
- When two items use different item definitions, pickup attachment can differ between them without creating separate actor classes.
- The pickup/drop interaction flow remains the same from the player perspective, with only socket placement behavior becoming item-specific.

### Acceptance Criteria
- Picking up item A and item B (with different item definitions) can attach them to different sockets.
- Socket behavior is driven by the item’s data asset, not by a shared actor-level socket setting.
- Configured sockets can be any valid player-mesh socket, not only hand sockets.
- Existing pickup interaction still works (no regression in picking up, carrying, and dropping).
- If multiple spawned instances use the same item data, they attach consistently to the same configured socket.
- If an item’s socket is unset or invalid on the carrier mesh, pickup fails safely and the item is not attached.

### Out of Scope
- Redesigning the pickup ability flow or interaction input system.
- Changing first-person preview/mesh offset behavior unless required for socket data migration.
- Adding new gameplay mechanics beyond per-item socket authoring.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Shop/EMRItemActor.h` - Item actor currently owns `HandSocketName` and exposes `GetHandSocketName()`.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Pickup path attaches carryable using actor-level socket name.
- `Source/LOD/Public/Shop/EMRItemData.h` - Per-item data asset already drives mesh, tags, and first-person carry settings.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Pickup ability resolves carrier mesh using `Item.GetHandSocketName()`.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - `FindCarrierMesh`/`AttachToMesh` already support arbitrary socket names on carrier skeletal meshes.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Spawns shared item actor class and sets `ItemData`, showing current item-variant authoring pattern.

### Existing Patterns
- Item-specific behavior is already centralized in `UEMRItemData` and applied through `SetItemData(...)` on spawned item actors.
- Pickup is server-authoritative via `UEMRGameplayAbility_PickItem` and `UEMRCarryableComponent`.
- Item actors replicate `ItemData` and re-apply data on `OnRep_ItemData`.

### Terminology
- `ItemData`: `UEMRItemData` primary data asset defining item variant data.
- `World item actor`: `AEMRItemActor` instance placed/spawned in world.
- `Carryable`: `UEMRCarryableComponent` used to attach/detach carried actors.
- `Carry socket`: any valid socket on the player’s skeletal mesh setup used for attachment.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Shop/EMRItemData.h`
  - Add per-item carry socket authoring field and getter.
- `Source/LOD/Public/Shop/EMRItemActor.h`
  - Remove actor-authored carry socket storage; expose runtime socket resolver API.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp`
  - Resolve pickup socket from `ItemData` and guard invalid socket.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp`
  - Enforce explicit pickup failure when resolved socket is unset/invalid before attempting mesh lookup.
- `Content/*` item data assets (`UEMRItemData` instances)
  - Author `CarrySocketName` per item data asset (manual content update).

### Data Structures
```cpp
// Source/LOD/Public/Shop/EMRItemData.h
UCLASS()
class LOD_API UEMRItemData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    FName GetCarrySocketName() const { return CarrySocketName; }

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry")
    FName CarrySocketName = NAME_None;
};

// Source/LOD/Public/Shop/EMRItemActor.h
UCLASS()
class LOD_API AEMRItemActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    FName GetHandSocketName() const;

    // Compatibility alias to keep naming clear in new callsites.
    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    FName GetCarrySocketName() const { return GetHandSocketName(); }
};

// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp
void UEMRGameplayAbility_PickItem::HandleClinicItem(AEMRItemActor& Item, ACharacter& Character, AActor* CurrentlyCarried) const
{
    const FName CarrySocketName = Item.GetHandSocketName();
    if (CarrySocketName.IsNone())
    {
        // Fail pickup safely.
        return;
    }

    USkeletalMeshComponent* HandMesh = UEMRCarryableComponent::FindCarrierMesh(Character, CarrySocketName);
    if (!HandMesh)
    {
        // Invalid socket for this carrier => fail pickup.
        return;
    }

    Item.Pickup(HandMesh);
}
```

### Implementation Steps
1. Add `CarrySocketName` to `UEMRItemData` in `Source/LOD/Public/Shop/EMRItemData.h` with `EditDefaultsOnly` and category `EMR|Carry`.
2. Keep `AEMRItemActor::GetHandSocketName()` API but change implementation to resolve from `ItemData->GetCarrySocketName()`, and remove actor-level `HandSocketName` storage from `AEMRItemActor`.
3. (Optional clarity) Add `GetCarrySocketName()` compatibility alias in `AEMRItemActor` that forwards to `GetHandSocketName()`.
4. Update `AEMRItemActor::Pickup` to resolve socket via `GetCarrySocketName()` and abort if `NAME_None`.
5. Update `UEMRGameplayAbility_PickItem::HandleClinicItem`:
   - resolve socket from item actor (`GetHandSocketName` or `GetCarrySocketName` alias),
   - abort early if `NAME_None`,
   - call `FindCarrierMesh(Character, CarrySocketName)`,
   - keep existing drop/carry flow unchanged.
6. Keep authoritative flow unchanged: pickup still runs server-only through `UEMRGameplayAbility_PickItem` and `AEMRItemActor::Pickup`.
7. Content migration: set `CarrySocketName` on every item data asset that should be pickup-capable.

### WorldEvents
- Event tag remains `EMRTags::Event::Item::Pick`; no new gameplay events are introduced.
- Publisher remains `UEMRGameplayAbility_PickItem` on server authority.
- Subscriber/mutator remains the pickup path (`AEMRItemActor::Pickup` + `UEMRCarryableComponent::AttachToHand`).
- State mutation unchanged in architecture:
  - `UEMRCarryableComponent::bIsCarried` and attachment state mutate only on authority and replicate.

### Critical Constraints
- Pickup authority remains server-only (`UEMRGameplayAbility_PickItem` net execution policy is server-only).
- No client-side authoritative state mutation is added.
- No fallback socket is allowed when item data socket is unset/invalid; pickup must fail.
- Item interaction event contract (`EMRTags::Event::Item::Pick`) remains unchanged.
- New editor-exposed property must stay under `EMR` category root (`EMR|Carry`).

### Edge Cases
- `ItemData == nullptr`: pickup fails (resolved socket is invalid).
- `CarrySocketName == NAME_None`: pickup fails explicitly.
- Socket does not exist on any carrier skeletal mesh: pickup fails, item remains in world.
- Item already carried by another player: existing behavior remains (reject pickup).
- Existing map/content item data assets without socket setup will no longer be pickup-capable until authored.

### Acceptance Criteria
- A single `AEMRItemActor` class can pick up different items to different sockets based only on assigned `UEMRItemData`.
- Item data asset socket authoring drives runtime socket selection.
- Unset or invalid socket on item data fails pickup safely (no attachment).
- Existing drop behavior and carry replication remain unchanged.

## Assumptions
- [x] `UEMRCarryableComponent::FindCarrierMesh` supports arbitrary socket names and returns `nullptr` when socket is missing.
- [x] Removing actor-level `HandSocketName` does not require C++ callsite updates beyond pickup paths.
- [x] Explicit `NAME_None` guard is required in pickup ability because `FindCarrierMesh(..., NAME_None)` otherwise resolves a mesh.
- [x] Keeping `GetHandSocketName()` as API while changing its data source compiles and minimizes potential Blueprint ripple.
- [ ] All existing `UEMRItemData` assets used in gameplay will be updated with valid socket names.
- [ ] No Blueprint-only logic depends on `AEMRItemActor::HandSocketName` being editor-visible.

## Rejected Approaches

### Approach: Keep `HandSocketName` on actor and assign it from item data during spawn
**Tried**: Considered copying socket from `UEMRItemData` into `AEMRItemActor` in `SetItemData`.  
**Failed because**: It keeps two sources of truth and allows map-placed actor overrides to silently diverge from item data.  
**Lesson**: Socket must be read directly from item data at use time.

### Approach: Allow fallback to `hand_rSocket` when data socket is unset
**Tried**: Considered using legacy default fallback to avoid content migration work.  
**Failed because**: User requirement is explicit that unset/invalid must fail pickup.  
**Lesson**: Keep strict failure behavior and surface missing data early.

### Approach: Remove `GetHandSocketName()` API entirely and rename all callsites immediately
**Tried**: Considered hard rename to `GetCarrySocketName()` only.  
**Failed because**: It adds unnecessary refactor surface and potential Blueprint node breakage for no gameplay gain.  
**Lesson**: Keep compatibility API and migrate semantics behind it.

## Prototype Validation

### Round 1
**Tested**: Temporary code prototype added `CarrySocketName` on `UEMRItemData`, moved socket reads in item pickup flow to data-driven resolver, added explicit `NAME_None` guard in pickup ability, and removed actor socket storage.  
**Worked**: Targeted Rider build succeeded for touched files (`EMRItemData.h`, `EMRItemActor.h/.cpp`, `EMRGameplayAbility_PickItem.cpp`), confirming compile feasibility.  
**Failed**: Initial flow without explicit none-check would allow `FindCarrierMesh(..., NAME_None)` to resolve a mesh, violating strict invalid-socket failure semantics.  
**Wrong Assumptions**: Assumption that missing socket would naturally fail before attach was incorrect due `FindCarrierMesh` behavior for `NAME_None`.  
**Spec Changes**: Added mandatory explicit `NAME_None` guard in pickup ability before mesh lookup.

### Round 2
**Tested**: Second prototype preserved `GetHandSocketName()` API while sourcing it from `UEMRItemData::CarrySocketName`, added optional carry-name alias, enforced none-guard in ability and pickup path, and recompiled touched files.  
**Worked**: Targeted Rider build succeeded again, confirming compatibility-path implementation is compile-feasible with lower refactor blast radius.  
**Failed**: None in compile validation; runtime content migration risk remains for assets missing socket authoring.  
**Wrong Assumptions**: Initial assumption that API rename was needed was unnecessary; compatibility wrapper is sufficient.  
**Spec Changes**: Locked design to keep `GetHandSocketName()` API and migrate the backing source to item data.

## Changelog
- `v0.1` - Added initial Technical Specs, constraints, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2` - Refined design to preserve `GetHandSocketName()` compatibility API and added Prototype Validation Round 2.
