# Feature: Refactor ReferencePaper

## Status: APPROVED

## Requirements

### Problem
Players currently cannot carry the pathology reference paper with them while working. This makes consultation less fluid during gameplay, and cancel input can unintentionally unseat the player when they are actually trying to put the paper away.

### What the Player Can Do
- The player can pick up a pathology reference paper from its designated anchor spot using confirm input.
- Two distinct paper variants (Exams and Treatments) exist as separate items, each with its own anchor spot.
- While carrying a paper, the player can still read that paper’s pathology reference information.
- The player cannot leave a paper on arbitrary surfaces; each paper can only return to its own anchor spot.
- The player can use cancel input to return the carried paper to its anchor.
- The player can also return the carried paper via confirm input when targeting its anchor, matching toilet cleaner behavior.
- If the player is seated and carrying a paper, cancel returns the paper instead of unseating the player.
- If the player is seated and not carrying a paper, existing cancel behavior (unseat) remains unchanged.

### Acceptance Criteria
- Each paper variant (Exams, Treatments) exists as an independent pickup item with its own anchor.
- Pressing confirm near a paper’s anchor can pick it up.
- A carried paper cannot be dropped freely in the world.
- Pressing cancel while carrying a paper returns it to its own anchor.
- Pressing confirm while carrying a paper and targeting its anchor returns it to that anchor.
- While seated, pressing cancel with a carried paper does not unseat the player.
- While seated, pressing cancel without a carried paper still unseats the player as before.
- Existing pathology reference content for each paper remains correct and accessible.
- No explicit UI/audio feedback is required when free placement is denied.

### Out of Scope
- Redesigning pathology reference data/content.
- Adding new diagnosis/treatment gameplay systems.
- Changing cancel behavior for unrelated carried objects.
- Adding free-placement behavior for pathology papers.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` - Current paper actor is display-only and not pickup-capable.
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - Initializes paper widget and variant type.
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h` - Existing anchored pickup-item API to mirror.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - Anchor return behavior for cancel and confirm-targeted return.
- `Source/LOD/Public/Interaction/EMRFixedPlacementComponent.h` - Reusable replicated anchor component.
- `Source/LOD/Private/Interaction/EMRFixedPlacementComponent.cpp` - Anchor replication implementation.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Pattern for assigning anchor + return trace and forcing anchor return.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Cancel handlers and server RPC declarations.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Input routing, seated cancel behavior, carried-item confirm flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Fixed-anchor pick/drop behavior path.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Blocks free placement for anchored items.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Anchored carried item with widget behavior.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Example implementation of anchored carryable + widget.
- `Source/LOD/Public/Interfaces/EMRFirstPersonCarryViewInterface.h` - Interface for carried item first-person widget display.
- `Source/LOD/Private/UI/Reference/EMRPathologyReferencePaperWidget.cpp` - Existing pathology reference presentation logic.

### Existing Patterns
- Anchored carryable items use `UEMRFixedPlacementComponent` and lock/unlock carryability around pickup/return.
- Anchor assignment is performed by owning/map actor at runtime, then the item is forced to anchor.
- Cancel special-cases are handled in player cancel handlers first, then server RPC enforces authority.
- Carried item placement rules are centralized in pick/place gameplay abilities.
- Toilet cleaner already implements both cancel-return and confirm-targeted return-to-anchor behavior.
- Widget-enabled carried items already exist and can be reused as architectural pattern.

### Terminology
- `Confirm`: main interaction input for pick/use/targeted actions.
- `Cancel`: back/exit/return input.
- `Anchor`: designated world spot an item belongs to.
- `Carried actor`: actor attached to player with active `UEMRCarryableComponent`.
- `Seated`: player in seated state (`bIsSeated`) where cancel may trigger unseat behavior.

### Additional Discovered Files
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Defines place/use gameplay event payload builders and lock-in-place behavior.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Confirms invalid place-event tag blocks free-placement events.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Base item actor already owning static mesh, interactable, and carryable components.
- `Source/LOD/Private/Shop/EMRItemActor.cpp` - Existing item pickup/drop plumbing used by gameplay abilities.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` (new)
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h`
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp`
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h`
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Content/EmergencyRoom/Gameplay/Reference/BP_PathologyReferencePaper_Exams.uasset` (update)
- `Content/EmergencyRoom/Gameplay/Reference/BP_PathologyReferencePaper_Treatments.uasset` (update)
- target map(s) containing placed paper actors (update instances)

### Data Structures
```cpp
// Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h
UINTERFACE(BlueprintType)
class UEMRAnchoredCarryItemInterface : public UInterface
{
    GENERATED_BODY()
};

class LOD_API IEMRAnchoredCarryItemInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|Anchor")
    bool EMRReturnToAnchorFromTrace(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|Anchor")
    void EMRReturnToAnchor();

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|Anchor")
    bool EMRIsCarriedBy(const AActor* Actor) const;
};
```

```cpp
// Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h
UCLASS()
class LOD_API AEMRPathologyReferencePaperActor
    : public AEMRItemActor
    , public IEMRAnchoredCarryItemInterface
    , public IEMRFirstPersonCarryViewInterface
{
    GENERATED_BODY()

public:
    AEMRPathologyReferencePaperActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void SetAnchorTransform(const FTransform& InTransform);
    void SetReturnTraceComponent(UPrimitiveComponent* InComponent);
    void ReturnToAnchor();
    bool TryReturnToAnchorFromTrace(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance);
    bool IsCarriedBy(const AActor* Actor) const;

    virtual bool EMRReturnToAnchorFromTrace_Implementation(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance) override;
    virtual void EMRReturnToAnchor_Implementation() override;
    virtual bool EMRIsCarriedBy_Implementation(const AActor* Actor) const override;

    virtual bool GetFirstPersonCarryWidgetSettings_Implementation(FEMRFirstPersonCarryWidgetSettings& OutSettings) const override;
    virtual void UpdateFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;
    virtual void ResetFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<UWidgetComponent> PaperWidgetComponent = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<UEMRFixedPlacementComponent> FixedPlacementComponent = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<USceneComponent> AnchorPointComponent = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<USphereComponent> AnchorTraceComponent = nullptr;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Server, Reliable)
void Server_RequestAnchoredCarryItemReturn(AActor* AnchoredItemActor);

bool TryHandleAnchoredCarryItemCancelInput(EAbilityInputID AbilityInputID);
```

### Implementation Steps
1. Add a generic anchored-carry interface.
- Create `IEMRAnchoredCarryItemInterface` for cancel-return and confirm-trace-return behavior.
- Keep API actor-agnostic to remove `AEMRPlayerCharacter` hard dependency on `AEMRToiletCleaner`.

2. Adapt `AEMRToiletCleaner` to the new interface.
- Implement interface methods as wrappers over existing `TryReturnToAnchorFromTrace`, `ReturnToAnchor`, and `IsCarriedBy`.
- Do not change toilet cleaner gameplay behavior.

3. Refactor `AEMRPathologyReferencePaperActor` into a carryable anchored item.
- Change base class from `AActor` to `AEMRItemActor` while preserving class name/path.
- Add `UEMRFixedPlacementComponent`, an internal anchor scene component, and an anchor trace primitive component.
- In `BeginPlay` on server: configure interactable tag to `EMRTags::Event::Item::Pick`, clear place-event tag (`FGameplayTag()`), lock item in place, initialize anchor, and call `ReturnToAnchor()`.
- Initialize paper widget exactly as today (`InitializePaper(PaperType)`), preserving exams/treatments content behavior.
- Implement `IEMRFirstPersonCarryViewInterface` so carried paper remains readable in first-person.

4. Generalize player cancel/confirm handling for anchored items.
- Add `TryHandleAnchoredCarryItemCancelInput` and call it in cancel routing before reception unseat path.
- Add `Server_RequestAnchoredCarryItemReturn(AActor*)` RPC:
  - Authority-only.
  - Validate interface presence and ownership via `EMRIsCarriedBy`.
  - Call `EMRReturnToAnchor`.
- In `Server_HandleConfirmInteraction` carried-item branch, replace toilet-cleaner-specific trace-return check with interface-based `EMRReturnToAnchorFromTrace`.

5. Configure paper blueprints as two distinct instances.
- Keep two separate blueprint assets/instances (Exams and Treatments) using the same C++ class with different `PaperType` defaults.
- Ensure each placed paper has its own anchor transform/trace location in map.

6. Regression checks.
- Confirm cancel returns carried paper and does not unseat when seated.
- Confirm cancel still unseats when seated without carried anchored item.
- Confirm confirm input only returns paper when targeting anchor trace.
- Confirm non-anchored items and existing machine cancel flows are unchanged.

### WorldEvents
- `Pick` flow remains event-driven through `EMRTags::Event::Item::Pick` on `UEMRInteractableComponent`.
- Paper free placement is intentionally disabled by clearing `PlaceObjectEventTag`; `BuildPlaceObjectEventData` returns false when invalid.
- Confirm-return path:
  - Publisher: `AEMRPlayerCharacter::Server_HandleConfirmInteraction` (server).
  - Subscriber/handler: carried actor implementing `IEMRAnchoredCarryItemInterface`.
  - Signal: direct interface call `EMRReturnToAnchorFromTrace` on server authority.
- Cancel-return path:
  - Publisher: local `TryHandleAnchoredCarryItemCancelInput`.
  - Transport: reliable server RPC `Server_RequestAnchoredCarryItemReturn`.
  - Subscriber/handler: anchored carried actor via `EMRReturnToAnchor`.
- No new GameplayMessageSubsystem channels and no new GAS event tags are required.

### Critical Constraints
- All anchor return state mutations must occur on server authority only.
- UI widgets must remain read-only and must not mutate authoritative gameplay directly.
- Paper placement must remain fixed-anchor only; no world free-drop fallback.
- Cancel handling order must keep anchored-item return before reception unseat processing.
- Maintain existing toilet cleaner behavior exactly while reducing coupling.
- Any new editor-exposed UPROPERTY added in this feature must use parent category `EMR`.

### Edge Cases
- Carried anchored item reference becomes stale before RPC executes: server must null-check actor and interface before acting.
- Anchor not initialized at runtime: return calls no-op safely; item remains carried.
- Invalid view direction or trace distance on confirm: `TryReturnToAnchorFromTrace` returns false without side effects.
- Player carries non-anchored item while seated: cancel behavior remains unchanged from existing flows.
- Dedicated server: widget first-person updates should no-op safely.
- Existing map paper actors with outdated blueprint defaults may need manual reconfiguration after class refactor.

### Acceptance Criteria
- `AEMRPathologyReferencePaperActor` is pickup-capable and uses anchored return behavior.
- Two paper variants (Exams/Treatments) are configured as distinct anchored items.
- Cancel returns carried paper to its anchor and prevents unseat when seated with paper.
- Cancel still unseats the player when seated without carried anchored item.
- Confirm returns carried paper only when anchor trace is targeted.
- Paper content rendering (exams/treatments localization and rows) remains unchanged.
- Toilet cleaner behavior is unchanged and now routes through shared anchored-item interface path.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Interface-based anchored return calls from `AEMRPlayerCharacter` compile and are invokable through `UInterface` Execute methods.
- [x] `AEMRToiletCleaner` can implement the interface without behavior changes.
- [x] Server RPC with `AActor*` payload for anchored-return request compiles with existing networking setup.
- [x] `AEMRPathologyReferencePaperActor` can be refactored to inherit `AEMRItemActor` while preserving widget initialization path.
- [x] `IEMRFirstPersonCarryViewInterface` can be implemented by paper actor and compile in this module.
- [ ] Existing blueprint assets based on `AEMRPathologyReferencePaperActor` will recompile cleanly after parent-class/component layout changes.
- [ ] Existing map placements will provide correct anchor/trace transforms after refactor.

## Rejected Approaches

### Approach: Add paper-only hardcoded branches in player character
**Tried**: Keep toilet-cleaner hardcoded cast and add a second hardcoded cast for paper in cancel/confirm paths.  
**Failed because**: Increases type coupling and duplicates return-to-anchor logic in player input orchestration.  
**Lesson**: Use interface-based anchored-item contract to keep player code item-agnostic.

### Approach: Reuse generic fixed-placement place ability for confirm return
**Tried**: Let confirm always trigger place ability and rely on fixed-placement anchor fallback.  
**Failed because**: Does not match toilet-cleaner behavior (confirm should return only when aiming at anchor).  
**Lesson**: Keep explicit anchor-trace return path for confirm, and keep place-event tag empty for anchored-only behavior.

### Approach: Introduce a separate anchor-manager actor dependency for papers
**Tried**: External manager actor sets and validates anchor state for all paper items.  
**Failed because**: Adds avoidable hard dependency and extra map wiring for a per-item concern already solved by `UEMRFixedPlacementComponent`.  
**Lesson**: Keep anchor ownership local to each paper item actor.

## Prototype Validation

### Round 1
**Tested**: Temporary end-to-end prototype patch with:
- new `IEMRAnchoredCarryItemInterface`
- `AEMRToiletCleaner` implementing the interface
- `AEMRPlayerCharacter` cancel/confirm routing through interface
- `AEMRPathologyReferencePaperActor` temporarily refactored to `AEMRItemActor` + anchored behavior + first-person carry widget contract

**Worked**: Targeted Rider build succeeded for all touched files; architecture is compile-feasible as specified.  
**Failed**: Runtime asset migration/blueprint recompile behavior for existing paper blueprints was not validated in this phase.  
**Wrong Assumptions**: None invalidated at compile-time.  
**Spec Changes**: Added explicit blueprint migration assumption and first-person carry widget requirement to Technical Specs.

### Round 2
**Tested**: Narrow prototype patch focused on decoupling only:
- `IEMRAnchoredCarryItemInterface`
- `AEMRToiletCleaner` interface adoption
- `AEMRPlayerCharacter` interface-based cancel + confirm anchor trace flow
(without paper-class modifications)

**Worked**: Targeted Rider build succeeded again; confirms decoupling path is independently viable and low-risk for existing cleaner behavior.  
**Failed**: No runtime/PIE verification performed in this architect phase.  
**Wrong Assumptions**: None invalidated in this pass.  
**Spec Changes**: Locked in interface-first implementation order (cleaner + player path before paper refactor) to reduce integration risk.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added complete Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 + Round 2.
- `v0.2-note` - `specs/README.md` is not present in this repository; architect pass used existing `specs/*.md` conventions.
