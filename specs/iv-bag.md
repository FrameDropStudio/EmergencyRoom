# Feature: IV Bag

## Status: APPROVED

## Requirements

### Problem
The purchased Internal IV Bag does not visually match the installed IV bag state, which breaks consistency because it is meant to be the same bag the player places on the stand.

### What the Player Can Do
The player can buy the Internal IV Bag from the item dispenser and immediately see the exact same filled look as the bag state shown when installed on the IV stand.
The player can then place that bag on the stand and keep that same visual continuity through installation and treatment.

### Acceptance Criteria
- Only the Internal IV Bag item is affected.
- Right after dispensing, the Internal IV Bag appears filled with the exact same visual result used by the stand-installed bag.
- The Internal IV Bag keeps that same filled look while carried or dropped.
- Installing the Internal IV Bag on `EMRIntravenousMedicationStand` still works with no gameplay regression.
- No other shop item visuals are changed.

### Out of Scope
- Any change to treatment timing, patient logic, or IV gameplay rules.
- Any item-dispenser pricing/order-flow changes.
- Any visual updates for non-Internal-IV-Bag items.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - source of truth for installed-bag visual behavior (`TryInstallBag`, `UpdateBagVisuals`, `UpdateBagFillMaterial`).
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - stand bag fill parameter/state definitions used to drive installed look.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - dispenser spawn path where Internal IV Bag world actor is created and initialized.
- `Source/LOD/Public/Shop/EMRItemActor.h` - world item actor surface where per-item visual behavior can be exposed.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - current item actor runtime mesh/material application point.
- `Source/LOD/Public/Shop/EMRItemData.h` - identifies the specific Internal IV Bag data asset/tag/class so scope can remain item-specific.
- `Content/EmergencyRoom/Gameplay/Shop/DA_Item_IntravenousMedication.uasset` - Internal IV Bag data asset.
- `Content/EmergencyRoom/Gameplay/Treatment/IntravenousMedication/MI_IVBag_Interior.uasset` - installed IV bag fill material reference used by stand visuals.

### Existing Patterns
- Authoritative gameplay mutations are server-side (dispenser spawn, use-bag ability, stand install).
- Installed stand bag visual uses dynamic material + scalar fill parameter.
- Item world visuals are data-driven through `UEMRItemData` + `AEMRItemActor`.

### Terminology
- “Internal IV Bag” = dispenser item represented by `DA_Item_IntravenousMedication`.
- “IV stand” = `AEMRIntravenousMedicationStand`.
- “Same thing as installed bag” = exact same filled visual/material behavior as stand-installed state.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Shop/EMRItemData.h`
- `Source/LOD/Private/Interaction/EMRItemData.cpp`
- `Source/LOD/Public/Shop/EMRItemActor.h`
- `Source/LOD/Private/Interaction/EMRItemActor.cpp`
- `Content/EmergencyRoom/Gameplay/Shop/DA_Item_IntravenousMedication.uasset`

### Data Structures
```cpp
// Source/LOD/Public/Shop/EMRItemData.h
class UMaterialInterface;

UCLASS()
class LOD_API UEMRItemData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    bool ShouldUseFilledOverlayVisual() const { return bUseFilledOverlayVisual; }
    UStaticMesh* GetFilledOverlayMesh() const;
    UMaterialInterface* GetFilledOverlayMaterial() const;
    FName GetFilledOverlayParameterName() const { return FilledOverlayParameterName; }
    float GetFilledOverlayAmount() const { return FilledOverlayAmount; }
    FTransform GetFilledOverlayRelativeTransform() const { return FilledOverlayRelativeTransform; }

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual")
    bool bUseFilledOverlayVisual = false;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual", meta = (EditCondition = "bUseFilledOverlayVisual", EditConditionHides))
    TSoftObjectPtr<UStaticMesh> FilledOverlayMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual", meta = (EditCondition = "bUseFilledOverlayVisual", EditConditionHides))
    TSoftObjectPtr<UMaterialInterface> FilledOverlayMaterial = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual", meta = (EditCondition = "bUseFilledOverlayVisual", EditConditionHides))
    FName FilledOverlayParameterName = TEXT("FillAmount");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual", meta = (EditCondition = "bUseFilledOverlayVisual", EditConditionHides, ClampMin = "0.0", ClampMax = "1.0"))
    float FilledOverlayAmount = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Visual", meta = (EditCondition = "bUseFilledOverlayVisual", EditConditionHides))
    FTransform FilledOverlayRelativeTransform = FTransform::Identity;
};
```

```cpp
// Source/LOD/Public/Shop/EMRItemActor.h
class UMaterialInstanceDynamic;

UCLASS()
class LOD_API AEMRItemActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()
private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Item")
    TObjectPtr<UStaticMeshComponent> FilledOverlayMeshComponent = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> FilledOverlayMID = nullptr;

    void ApplyFilledOverlayVisual();
};
```

```cpp
// Source/LOD/Private/Interaction/EMRItemActor.cpp
void AEMRItemActor::ApplyItemDataToActor()
{
    if (CarryableComponent && ItemData)
    {
        CarryableComponent->SetUseObjectEventTag(ItemData->GetUseItemTag());
    }

    ApplyItemDataToMesh();
    ApplyFilledOverlayVisual();
}

void AEMRItemActor::ApplyFilledOverlayVisual()
{
    // If overlay visual is disabled or data is missing, keep overlay mesh hidden.
    // If enabled, assign overlay mesh/material, create MID, and set scalar fill parameter to configured amount.
}
```

### Implementation Steps
1. Extend `UEMRItemData` with optional item-specific visual overlay configuration for a “filled bag” look, under `EMR|ShopItem|Visual`.
2. Implement synchronous loaders for the new soft references (`FilledOverlayMesh`, `FilledOverlayMaterial`) in `EMRItemData.cpp`.
3. Extend `AEMRItemActor` with a hidden-by-default overlay mesh component attached to the item mesh root.
4. Add `ApplyFilledOverlayVisual()` in `AEMRItemActor` and invoke it from existing `ApplyItemDataToActor()` so it runs in `BeginPlay`, `OnConstruction`, and `OnRep_ItemData` code paths.
5. In `ApplyFilledOverlayVisual()`, hide overlay for all items by default, and only show/configure it when `ItemData->ShouldUseFilledOverlayVisual()` is true.
6. Apply configured overlay mesh/material and set the fill scalar parameter (`FilledOverlayParameterName`) to `FilledOverlayAmount` via MID.
7. When overlay is disabled or missing mesh, clear stale state (`SetStaticMesh(nullptr)`, reset relative transform to identity, hide component) so item-data switches cannot leak previous overlay setup.
8. Configure `DA_Item_IntravenousMedication` only:
   - Enable `bUseFilledOverlayVisual`.
   - Set `FilledOverlayMesh` to the same interior mesh used by IV stand visuals.
   - Set `FilledOverlayMaterial` to the same interior material used by IV stand visuals.
   - Keep amount at full (`1.0`) to match “bag just installed”.
9. Leave IV stand gameplay logic untouched (`TryInstallBag`, treatment timers, and patient completion flow unchanged).

### WorldEvents
- No new gameplay tags are introduced.
- No new GameplayMessage events are introduced.
- No authoritative state mutation path changes; dispenser spawn, carry/drop, and IV stand install stay server-authoritative.

### Critical Constraints
- Scope remains item-specific: only Internal IV Bag receives filled overlay config.
- Do not hardcode asset paths or item names in C++; behavior must be data-driven through `UEMRItemData`.
- Keep all editor-exposed properties under `EMR` category hierarchy.
- Do not modify IV stand treatment logic or any treatment completion authority path.
- Ensure missing overlay assets fail safely (hidden overlay, no crash, no broken interaction).

### Edge Cases
- If overlay mesh is missing in item data, item still spawns and behaves normally, just without overlay fill.
- If overlay material is missing, item uses overlay mesh default material and still remains functional.
- If fill parameter name does not exist on material, gameplay still works; only visual fill parameter update is skipped.
- Non-IV items sharing `AEMRItemActor` keep existing visuals because `bUseFilledOverlayVisual` remains false.
- Replication race between spawn and item-data assignment remains safe because overlay setup runs in `OnRep_ItemData`.
- If an item actor receives different `ItemData` later, old overlay transform/material state is cleared before applying new setup.

### Acceptance Criteria
- Internal IV Bag appears filled immediately after dispenser spawn and while carried/dropped.
- Visual look matches the installed IV stand bag interior setup (same mesh/material + full amount).
- Installing bag onto `AEMRIntravenousMedicationStand` still succeeds and consumes the carried bag actor as before.
- No visual or behavior regression on non-IV shop items.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Adding optional visual-overlay properties to `UEMRItemData` and consuming them in `AEMRItemActor` is compile-feasible in current module boundaries.
- [x] Creating and updating overlay MIDs in `AEMRItemActor` from `ApplyItemDataToActor()` is compile-feasible in replicated item flow.
- [x] Existing dispenser path applies `SetItemData()` only on actors castable to `AEMRItemActor`, so overlay setup naturally follows the current item initialization contract.
- [ ] `DA_Item_IntravenousMedication` uses an item world class deriving from `AEMRItemActor`, so new overlay logic executes without additional code branching.
- [ ] IV bag outer mesh and stand interior mesh share compatible pivot/scale so the overlay aligns without per-asset manual transform tweaking.
- [ ] The IV interior material exposed for carried bag supports the same fill parameter name as stand (`FillAmount`) at runtime.

## Rejected Approaches

### Approach: Hardcode Internal IV Bag by asset name or gameplay tag in C++
**Tried**: Considered checking item name/tag in `AEMRItemActor` and forcing a material override path.  
**Failed because**: It couples generic item actor logic to a single content asset and violates maintainability/data-driven constraints.  
**Lesson**: Keep item-specific visuals authored in `UEMRItemData` and reused by generic actor code.

### Approach: Only change IV stand visuals and leave carried item unchanged
**Tried**: Considered preserving current stand-only fill visual and treating carried bag as an abstract proxy.  
**Failed because**: It does not satisfy player-facing consistency requirement (“same bag before and after install”).  
**Lesson**: Carried/dispenser item must share the same visual language as installed bag.

### Approach: Replace item static mesh material directly without overlay component
**Tried**: Considered overriding the root item mesh material slot for IV bag fill.  
**Failed because**: It assumes the world item mesh has the same material slot structure as stand interior and risks breaking non-IV items if slot expectations differ.  
**Lesson**: A dedicated optional overlay component is safer and maps better to existing stand interior split.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype edits in `EMRItemData` and `EMRItemActor` adding data-driven filled overlay properties/component/MID application path.  
**Worked**: Rider MCP targeted build succeeded for touched files.  
**Failed**: Runtime alignment/material look could not be validated in architect phase (no PIE/editor visual validation in this pass).  
**Wrong Assumptions**: None invalidated by compile test.  
**Spec Changes**: Chose data-driven item overlay architecture (no hardcoded asset references) and added explicit asset-authoring step for `DA_Item_IntravenousMedication`.

### Round 2
**Tested**: Fresh prototype pass of the same architecture with explicit stale-state clearing (reset transform + hide + clear mesh when overlay config is disabled/missing).  
**Worked**: Rider MCP targeted build succeeded again for the same touched files; stale-state clearing path is compile-feasible.  
**Failed**: Unreal Python bridge was unreachable (`bridge_unreachable`), so direct asset introspection of `DA_Item_IntravenousMedication` world class could not be validated in architect phase.  
**Wrong Assumptions**: Assumed Unreal bridge tooling would be reachable for asset verification during architect pass.  
**Spec Changes**: Added explicit stale-overlay reset requirement and kept world-class/material compatibility as developer-validated assumptions.

## Changelog
- `v0.1` - Added initial Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` is missing in this repository; spec structure follows established files under `specs/`.
- `v0.2` - Added Round 2 prototype findings, stale-overlay reset requirement, and explicit note that Unreal bridge asset introspection was unavailable.
