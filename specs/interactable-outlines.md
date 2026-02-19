# Feature: Interactable outlines

## Status: APPROVED

## Requirements

### Problem
Players currently get a single, legacy outline style on interactables, which does not clearly communicate interaction type. This makes it harder to quickly understand whether an object is used through the main interaction action or through confirm-based item interaction, and the current look is not satisfying.

### What the Player Can Do
- The player can instantly distinguish two interaction categories through outline visuals:
  - Objects interacted with via `GA_Interact`.
  - Objects interacted with via `Confirm` input (for example, item interactions).
- When the player targets an eligible interactable, they see a clear outline style that matches its manually configured interaction category.
- The player does not see outlines drawing through other meshes; outlines respect scene occlusion.
- The player loses the outline immediately when the object is no longer the active target.
- Designers can manually pick the outline interaction category per interactable in editor-exposed settings.

### Acceptance Criteria
- Looking at a `GA_Interact` interactable shows outline style A.
- Looking at a confirm-input interactable (such as pick/use items) shows outline style B.
- Interaction category is manually assigned per interactable (no automatic inference), and is editable in the editor.
- If target focus changes, the previous outline clears and the new target outline appears with the correct style.
- If no valid target is focused, no interactable outline is visible.
- Outlines are visually readable and do not appear through opaque blocking geometry.
- Key outline look parameters are tweakable in the editor without code edits.

### Out of Scope
- Any automatic mode that infers interaction category.
- Hybrid objects that switch between both outline categories.
- Patients and widget-only interactions as outline targets for this feature.
- Redesigning core interaction gameplay rules or input mapping.
- Reworking unrelated UI widgets/prompts beyond what is needed for outline clarity.
- Replacing non-interaction post-process effects not tied to interactable outlines.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Holds interactable metadata and editor-facing highlight parameters (currently one stencil value).
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Current highlight implementation toggles custom depth + stencil on owner primitive components.
- `Source/LOD/Public/Components/EMRInteractableDetectionComponent.h` - Defines local target detection settings and target-changed event.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Finds best interactable target and broadcasts focus changes.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `HandleInteractableTargetChanged` applies/clears highlight and name widget on target switches.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - GA path for interact uses interactable interface and filters for machine-style interaction tags.
- `Source/LOD/Public/GAS/EMRTags.h` - Defines interaction tags used by current systems (`EMRTags::Machine::*`, `EMRTags::Event::Item::*`).
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Example interactable configured as item (`Event::Item::Pick`).
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Example interactable configured as machine (`Machine::Oxygen`).
- `Content/EmergencyRoom/Materials/PostProcess/MM_InteractableOutlines.uasset` - Existing legacy outline material to replace/retire.
- `Content/EmergencyRoom/Materials/PostProcess/MI_InteractableOutlines.uasset` - Existing instance tied to current outline look.
- `Config/DefaultEngine.ini` - Project has custom depth enabled (`r.CustomDepth=3`), which current outline flow relies on.

### Existing Patterns
- Interactables generally expose behavior through `UEMRInteractableComponent` + `IEMRInteractableInterface`.
- Focus/highlight is client-side and driven by detection component target changes.
- Most item-like interactables set `InteractionEventTag` to `EMRTags::Event::Item::Pick`; machine-like ones use `EMRTags::Machine::*`.
- Current outline rendering uses custom depth + stencil, with one default stencil value per interactable component.
- Confirm-based world interactions also use dedicated player confirm flow and widget trace channel (`ECC_InteractableWidgets`).

### Terminology
- `GA_Interact` = ability-driven interaction path (commonly machine/exam interactions).
- `Confirm input` = confirm button interaction path (commonly items/world widget actions).
- `Interactable` = actor implementing `IEMRInteractableInterface`, usually with `UEMRInteractableComponent`.
- `Custom Depth / Stencil` = current technical basis for outline selection.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h`
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp`
- `Source/LOD/Private/Interaction/EMRItemActor.cpp`
- `Content/EmergencyRoom/Materials/PostProcess/MM_InteractableOutlines_V2.uasset` (new)
- `Content/EmergencyRoom/Materials/PostProcess/MI_InteractableOutlines_V2.uasset` (new)
- Gameplay map post-process asset wiring (expected in `Content/EmergencyRoom/Maps/Hospital1.umap` and any other playable maps using interactable outlines)
- Optional updates to Blueprint defaults/instances that own `UEMRInteractableComponent` and should use `Confirm` profile

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRInteractableComponent.h
UENUM(BlueprintType)
enum class EEMRInteractableOutlineProfile : uint8
{
    None UMETA(DisplayName = "None"),
    GAInteract UMETA(DisplayName = "GA Interact"),
    ConfirmInput UMETA(DisplayName = "Confirm Input")
};

UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRInteractableComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "EMR|Interaction|Outline")
    EEMRInteractableOutlineProfile GetOutlineProfile() const { return OutlineProfile; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction|Outline")
    void SetOutlineProfile(EEMRInteractableOutlineProfile InProfile);

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction|Outline")
    EEMRInteractableOutlineProfile OutlineProfile = EEMRInteractableOutlineProfile::GAInteract;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction|Outline")
    bool bOverrideOutlineStencil = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction|Outline", meta=(ClampMin="0", ClampMax="255", EditCondition="bOverrideOutlineStencil"))
    int32 CustomDepthStencilValue = 1;

private:
    int32 ResolveOutlineStencilValue() const;
};
```

```cpp
// Source/LOD/Private/Interaction/EMRItemActor.cpp (constructor default)
InteractableComponent->SetOutlineProfile(EEMRInteractableOutlineProfile::ConfirmInput);
```

```cpp
// Source/LOD/Private/Interaction/EMRInteractableComponent.cpp
int32 UEMRInteractableComponent::ResolveOutlineStencilValue() const
{
    if (bOverrideOutlineStencil)
    {
        return FMath::Clamp(CustomDepthStencilValue, 0, 255);
    }

    switch (OutlineProfile)
    {
    case EEMRInteractableOutlineProfile::ConfirmInput:
        return 2;
    case EEMRInteractableOutlineProfile::GAInteract:
        return 1;
    case EEMRInteractableOutlineProfile::None:
    default:
        return 0;
    }
}
```

### Implementation Steps
1. Add manual outline profile support in `UEMRInteractableComponent`.
- Introduce `EEMRInteractableOutlineProfile` with `None`, `GAInteract`, `ConfirmInput`.
- Expose `OutlineProfile` as `EditAnywhere` (manual only, no auto mode).
- Add optional per-instance stencil override for edge cases.
- In `ApplyHighlight`, resolve stencil via profile and skip highlight when profile is `None`.

2. Set category defaults in C++ where safe.
- Set `AEMRItemActor` default profile to `ConfirmInput`.
- Keep component default as `GAInteract` for existing machine-style interactables.
- Do not add auto-detection from gameplay tags or input flows.

3. Create and wire a new post-process outline material.
- Create `MM_InteractableOutlines_V2` and a default instance `MI_InteractableOutlines_V2`.
- Use CustomDepth + CustomStencil split:
  - stencil `1` = GA outline look
  - stencil `2` = Confirm outline look
- Build occlusion mask using SceneDepth vs CustomDepth so the outline does not show through blocking opaque meshes.
- Replace current gameplay post-process reference from legacy interactable outline material to the new V2 instance.

4. Expose editor tweak controls in the material instance.
- Provide per-profile controls: color, width/thickness, intensity/emissive.
- Provide shared controls: edge softness, pulse speed/intensity (if used), depth bias/occlusion bias.
- Keep naming designer-friendly and grouped for quick tuning.

5. Configure Blueprint defaults/instances that are confirm-based but not derived from `AEMRItemActor`.
- Manually set their `OutlineProfile` to `ConfirmInput`.
- Leave patients and widget-only interactions out of scope (no outline profile assignment for them).

6. Validate in PIE/multiplayer client.
- Verify focus switching and clearing behavior unchanged.
- Verify profile-specific look split.
- Verify occlusion correctness with a blocking wall/mesh test.

### WorldEvents
- No new authoritative gameplay mutation is introduced.
- Existing interaction/treatment/pick events remain unchanged.
- Outline profile and stencil changes are client-visual and local to highlight presentation.
- Publisher/subscriber chain remains:
  - `UEMRInteractableDetectionComponent::OnTargetChanged` publishes local target changes.
  - `AEMRPlayerCharacter::HandleInteractableTargetChanged` triggers highlight apply/clear.
  - `UEMRInteractableComponent` mutates only visual rendering flags (`RenderCustomDepth` and stencil).

### Critical Constraints
- No automatic classification mode: profile is manually assigned per interactable.
- Patients and widget-only interactions are excluded from this feature.
- Highlight path must remain client-side visual only and must not mutate authoritative gameplay state.
- Custom depth stencil mapping must remain stable (`GAInteract=1`, `ConfirmInput=2`) for material compatibility.
- New editor-exposed C++ properties must stay under parent category `EMR`.
- Material implementation must include occlusion gating to avoid through-wall outlines.

### Edge Cases
- Interactable actor without primitive components: highlight operations no-op safely.
- `OutlineProfile=None`: no custom depth/stencil should be enabled.
- Map/Blueprint instances not yet configured to `ConfirmInput`: they will render as GA profile until manually updated.
- If post-process quality is reduced/disabled by user settings, outline visibility may degrade (existing system limitation).
- Stencil collisions with unrelated systems using values `1` or `2` can alter visual results; treat as integration check.

### Acceptance Criteria
- `UEMRInteractableComponent` exposes manual `OutlineProfile` selection in editor for each interactable.
- At least two distinct outline looks exist and are bound to separate stencil/profile channels.
- Item/confirm interactables render with confirm look; GA interactables render with GA look.
- Outline does not display through opaque blockers in normal gameplay camera scenarios.
- Focus enter/exit behavior still clears old target and highlights only current target.
- Patients and widget-only interactions are unaffected by this feature.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Current highlight path is fully centralized via `AEMRPlayerCharacter::HandleInteractableTargetChanged` + `UEMRInteractableComponent`.
- [x] Current outline rendering is custom-depth based and can be profile-split by stencil values.
- [x] `AEMRItemActor` is a valid low-coupling default point to mark confirm-style interactables.
- [x] C++ prototype for manual outline profile + item default compiles in touched files.
- [x] Profile-based stencil resolution can be implemented without modifying `AEMRPlayerCharacter` flow.
- [x] Patients are already excluded from highlight targeting because `AEMRPatient::IsInteractableEnabled_Implementation()` returns `false`.
- [ ] Gameplay maps currently wire legacy interactable outline material through post-process blendables and can be swapped to V2 without side effects.
- [ ] No conflicting runtime system depends on stencil values `1` and `2` for other visual effects.
- [ ] All confirm-style interactables not inheriting from `AEMRItemActor` are reachable for manual profile configuration.

## Rejected Approaches

### Approach: Auto-infer outline type from interaction gameplay tags
**Tried**: Derive outline profile at runtime from `InteractionEventTag` (e.g., `EMRTags::Event::Item::*` vs `EMRTags::Machine::*`).  
**Failed because**: User requirement explicitly requests manual per-interactable assignment with no auto mode.  
**Lesson**: Keep profile assignment explicit and editor-driven.

### Approach: Keep a single stencil and branch only inside material by actor class/name
**Tried**: Use one stencil channel and identify type in post-process via indirect heuristics.  
**Failed because**: Unreal post-process material lacks reliable actor-class context for this split; would require brittle hacks.  
**Lesson**: Use explicit stencil/profile mapping from interactable component.

### Approach: Mesh-level translucent shell outline on each interactable
**Tried**: Replace post-process with per-object mesh shell materials.  
**Failed because**: Higher asset/authoring overhead and greater risk of through-geometry artifacts/overdraw in crowded scenes.  
**Lesson**: Keep custom-depth post-process pipeline and improve occlusion gating.

## Prototype Validation

### Round 1
**Tested**: Temporary C++ prototype adding manual outline profile enum on `UEMRInteractableComponent`, applying profile-based stencil resolution in highlight, defaulting `AEMRItemActor` to confirm profile, and explicitly setting patient profile to none.  
**Worked**: Targeted Rider build succeeded for prototype-touched files, confirming compile feasibility of the profile-based split.  
**Failed**: Did not validate runtime editor asset wiring (post-process blendable replacement and material tuning).  
**Wrong Assumptions**: None invalidated in compile-phase prototype.  
**Spec Changes**: Kept manual-only profile model; added explicit note that patients are already excluded by current interactable enable gate.

### Round 2
**Tested**: Narrower temporary C++ prototype with only:
- `UEMRInteractableComponent` profile enum + stencil resolver + `ApplyHighlight` guard
- `AEMRItemActor` default profile assignment to `ConfirmInput`
(no `AEMRPlayerCharacter` or patient code changes)

**Worked**: Second targeted Rider build succeeded, confirming the feature can be delivered with low coupling and no player flow rewrites.  
**Failed**: Runtime validation of new post-process material and map blendable replacement remains untested in architect phase.  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Locked implementation order to component + item default first, then editor material wiring and manual Blueprint profile assignment.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added full Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Added Prototype Validation Round 2 and refined assumptions/implementation order around low-coupling rollout.
- `v0.2-note` - `specs/README.md` is not present in this repository; architect pass follows existing `specs/*.md` structure in-repo.
