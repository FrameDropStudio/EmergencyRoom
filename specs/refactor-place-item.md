# Feature: Refactor place item

## Status: APPROVED

## Requirements

### Problem
Placing carried items feels janky and unreliable, making it hard for players to place items with confidence.

### What the Player Can Do
- When carrying a regular item, pressing Confirm will first use the item if there is a valid usable target in front of the player.
- If no valid usable target is in front, pressing Confirm will place the carried item on a valid surface.
- While carrying a regular item, the player sees a holographic preview of the item on the surface they are aiming at.
- The preview is hidden when aiming at a usable target.
- The preview turns green when placement is valid and red when placement is invalid.
- Placement feels stable and predictable, with clear feedback about where the item will land.

### Acceptance Criteria
- Confirm input prioritizes "use" on a valid target; only places when no usable target is available.
- Placement succeeds only on valid surfaces and fails otherwise.
- A holographic preview appears on surfaces within placement range and updates live as the player moves aim.
- Preview is hidden when a usable target is in front of the player.
- Preview color accurately reflects validity: green = can place, red = cannot place.
- The placed item aligns consistently with the intended surface and does not feel jittery or inconsistent.
- Item boxes are unaffected; only regular items use this system.

### Out of Scope
- Changes to picking up items (pickup behavior is already working well).
- Item boxes (deprecated; do not modify).
- New item types or new interactable mechanics unrelated to placing/using items.
- Special placement anchors/surfaces (none for now).

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm input flow; decides between use vs place events.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carryable state and gameplay event tags for place/use.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Current item placement trace/validation logic.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItemBox.cpp` - Parallel placement logic for item boxes (deprecated; likely out of scope).
- `Source/LOD/Public/Shop/EMRItemActor.h` - World item actor and carryable component.
- `Source/LOD/Public/Shop/EMRItemData.h` - Item data provides world mesh used for visualizing carried items.

### Existing Patterns
- Confirm input on the server triggers gameplay events for use or place.
- Placement abilities perform a view trace, validate distance/surface angle, and check clearance.
- Gameplay tags used: `EMR.Event.Item.Place` and `EMR.Event.ItemBox.Place`.

### Terminology
- Carryable / carried item
- Confirm input
- Use target / usable target
- Placement validity

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRItemPlacementComponent.h` - New placement query component and result struct shared by preview + ability.
- `Source/LOD/Private/Interaction/EMRItemPlacementComponent.cpp` - Placement trace/validation/clearance implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add preview mesh + materials + placement component reference + preview update methods.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Create preview mesh/component, update tick state, drive preview visibility/transform.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PlaceItem.h` - Remove duplicated placement config/methods or redirect to placement component.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Use placement component + (optional) event TargetData for placement.

### Data Structures
```cpp
USTRUCT(BlueprintType)
struct FEMRItemPlacementResult
{
	GENERATED_BODY();

	UPROPERTY(BlueprintReadOnly)
	bool bHasHit = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsValid = false;

	UPROPERTY(BlueprintReadOnly)
	FHitResult SurfaceHit;

	UPROPERTY(BlueprintReadOnly)
	FTransform Transform;
};

UCLASS(ClassGroup=(EMR), Blueprintable, BlueprintType, meta=(BlueprintSpawnableComponent))
class LOD_API UEMRItemPlacementComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	bool QueryPlacement(const ACharacter& Character,
	                    const AEMRItemActor& Item,
	                    const FVector& ViewLocation,
	                    const FVector& ViewDirection,
	                    FEMRItemPlacementResult& OutResult) const;
	bool BuildPlacementFromHit(const ACharacter& Character,
	                           const AEMRItemActor& Item,
	                           const FHitResult& SurfaceHit,
	                           FEMRItemPlacementResult& OutResult) const;

private:
	bool ValidatePlacementHit(const ACharacter& Character, const FHitResult& Hit, FTransform& OutTransform) const;
	bool HasClearanceForPlacement(const UWorld& World,
	                              const FTransform& DesiredTransform,
	                              const AEMRItemActor& Item,
	                              const FVector& HalfExtent,
	                              const AActor* ActorToIgnore,
	                              const AActor* SurfaceActorToIgnore,
	                              const UPrimitiveComponent* SurfaceComponentToIgnore) const;
	FVector GetItemHalfExtent(const AEMRItemActor& Item) const;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Placement")
	float MaxPlacementDistance = 5000.f;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Placement")
	float MaxSurfaceAngleDegrees = 60.f;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Placement")
	float PlacementTraceLength = 4000.f;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Placement")
	FVector MinimumHalfExtent = FVector(20.f);

	UPROPERTY(EditDefaultsOnly, Category="EMR|Placement")
	float PlacementClearancePadding = 10.f;
};

// Player character additions (excerpt)
UPROPERTY(VisibleAnywhere, Category="EMR|Placement|Preview")
TObjectPtr<UStaticMeshComponent> PlacementPreviewMesh = nullptr;

UPROPERTY(EditDefaultsOnly, Category="EMR|Placement|Preview")
TObjectPtr<UMaterialInterface> PlacementPreviewMaterial = nullptr;

UPROPERTY(EditDefaultsOnly, Category="EMR|Placement|Preview")
FName PlacementPreviewColorParam = TEXT("TintColor");

UPROPERTY(EditDefaultsOnly, Category="EMR|Placement|Preview")
FLinearColor PlacementPreviewValidColor = FLinearColor(0.f, 1.f, 0.f, 0.35f);

UPROPERTY(EditDefaultsOnly, Category="EMR|Placement|Preview")
FLinearColor PlacementPreviewInvalidColor = FLinearColor(1.f, 0.f, 0.f, 0.35f);

UPROPERTY(VisibleAnywhere, Category="EMR|Placement")
TObjectPtr<UEMRItemPlacementComponent> ItemPlacementComponent = nullptr;

void UpdatePlacementPreview();
void ApplyPlacementPreviewMesh(const AEMRItemActor& Item);
void SetPlacementPreviewVisible(bool bVisible);

bool bPlacementPreviewActive = false;
```

### Implementation Steps
1. Add `UEMRItemPlacementComponent` with a shared placement query:
   - Perform a line trace from view location along view direction.
   - Compute candidate transform (rotation aligned to surface normal + player forward).
   - Validate max distance + surface angle.
   - Apply vertical offset using item half extent.
   - Check clearance using overlap against WorldStatic + WorldDynamic, ignoring character, carried item, and hit surface component.
2. Update `AEMRPlayerCharacter` constructor to create:
   - `ItemPlacementComponent`.
   - `PlacementPreviewMesh` (no collision, no shadow, `OnlyOwnerSee`, hidden by default).
3. Add preview update flow in `AEMRPlayerCharacter`:
   - Track `bPlacementPreviewActive` when a carried `AEMRItemActor` is detected (use `RefreshFirstPersonCarriedItem` or equivalent).
   - Update `UpdateTickState()` to tick when preview is active on the local client.
   - In `Tick`, call `UpdatePlacementPreview()` when locally controlled.
   - Hide preview if not carrying an `AEMRItemActor` or if a usable target is found via `FindBestUsableTargetHit`.
   - Query placement via `ItemPlacementComponent` using camera view location/direction.
   - If no hit: hide preview. If hit: set mesh transform and color (green/red) based on validity.
   - Use `AEMRItemActor` item data mesh first; fall back to static mesh component.
   - Rebuild dynamic material instances when mesh/material changes.
4. Update `Server_HandleConfirmInteraction` to include placement TargetData:
   - When carrying an `AEMRItemActor` and no usable target is found, run `ItemPlacementComponent->QueryPlacement` using the view location/direction already passed to the server.
   - If a surface hit exists, attach `FGameplayAbilityTargetData_SingleTargetHit` to `PlaceEvent.TargetData`.
5. Refactor `UEMRGameplayAbility_PlaceItem`:
   - Use `ItemPlacementComponent` to determine placement.
   - If `TriggerEventData->TargetData` contains a `SingleTargetHit`, pass it into the placement component (new helper) to avoid mismatches.
   - If no hit or invalid: end ability (optionally notify failure).
   - On authority: drop and rotate item using the placement transform.
6. Leave `EMRGameplayAbility_PlaceItemBox` unchanged.

### WorldEvents
- `Server_HandleConfirmInteraction` still sends `EMR.Event.Item.Place`.
- For item actors, the event now includes `TargetData` with a placement surface hit when available.
- `UEMRGameplayAbility_PlaceItem` consumes the event and performs the authoritative placement.

### Critical Constraints
- Only the server mutates placement state (`DropAtLocation`, rotation).
- Placement preview is client-only and never replicated.
- Preview is hidden when a usable target is detected.
- Item boxes remain unchanged (no preview, no logic changes).

### Edge Cases
- View direction is zero or world is missing: preview hidden, placement fails.
- No surface hit: preview hidden, placement fails.
- Surface angle too steep: preview shows red, placement fails.
- Clearance blocked by static/dynamic geometry: preview red, placement fails.
- Missing item mesh data: preview hidden (do not crash).

### Acceptance Criteria
- Confirm input uses target objects when valid; otherwise places item if placement is valid.
- Placement preview appears only for carried regular items and is hidden on usable targets.
- Preview color reflects validity (green/red) and aligns to surface.
- Item boxes are unaffected.

---

## Assumptions
- [ ] A hologram/translucent material with a color parameter exists and will be assigned in defaults.
- [ ] Enabling tick while carrying an item is acceptable for performance.
- [ ] Using `FGameplayAbilityTargetData_SingleTargetHit` for placement events does not conflict with existing GAS flows.

---

## Rejected Approaches

### Approach: Keep placement logic inside ability only
**Tried**: Considered leaving placement logic in `UEMRGameplayAbility_PlaceItem` and duplicating it for preview.  
**Failed because**: Duplicated logic would drift and make preview/placement inconsistent.  
**Lesson**: Shared placement query is required for consistent preview and final placement.

---

## Prototype Validation

### Round 1
**Tested**: Implemented a prototype `UEMRItemPlacementComponent` and wired `UEMRGameplayAbility_PlaceItem` to call it.  
**Worked**: Component can encapsulate trace + clearance logic and be reused by abilities.  
**Failed**: Not compiled yet; preview integration still pending.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added placement component + event TargetData plan.

### Round 2
**Tested**: Prototyped `PlacementPreviewMesh` creation + tick gating with a `bPlacementPreviewActive` flag in `AEMRPlayerCharacter`.  
**Worked**: Tick gating can be toggled based on carried item state without always-on tick.  
**Failed**: Preview transform/material update not yet implemented in code.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit tick gating + preview activation flow.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, placement component, preview plan, and prototype validation round 1.

### v2
- Added tick gating details and prototype validation round 2.

---

## Blocker
