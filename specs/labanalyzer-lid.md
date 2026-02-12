# Feature: Labanalyzer lid

## Status: APPROVED

## Requirements

### Problem
The player needs the Lab Analyzer lid to be its own interactable target so it can show the correct Confirm-input outline. Right now, because the lid is part of the machine actor, the player cannot get distinct lid feedback.

### What the Player Can Do
- The player can target the Lab Analyzer lid directly as its own interactable object.
- While operating the Lab Analyzer, the operator can press Confirm on the lid target to open/close it, exactly like before.
- Non-operators cannot interact with the lid.
- The lid keeps the same gameplay role and restrictions as today (same open/close behavior, same gating conditions).

### Acceptance Criteria
- The lid is a separate actor and can use `ConfirmInput` interaction profile in editor.
- Lid interaction is enabled only when the machine has a current operator.
- Only the current operator can interact with the lid; non-operators cannot trigger lid open/close.
- Pressing Confirm on the lid still toggles lid open/closed exactly as before for the operator.
- Existing Lab Analyzer interactions (start button, test buttons, exam flow) keep working as before.
- Multiplayer behavior remains consistent with current behavior (same visible lid state for all players, same authority rules).

### Out of Scope
- Changing Lab Analyzer gameplay rules beyond the lid actor split.
- New inputs, new UI widgets, or new machine features.
- Retuning spin, test selection, or tube insertion mechanics.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Declares lid mesh, replicated lid state, and lid interaction helpers.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Implements lid toggle authority logic, lid component hit checks, and lid rotation/replication behavior.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerLid.h` - New separate lid actor contract (`IEMRInteractableInterface`, machine link, lid mesh accessors).
- `Source/LOD/Private/Interaction/EMRLabAnalyzerLid.cpp` - New lid actor implementation and operator-only interactable gating.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares Lab Analyzer RPCs and active-machine state used during exam input.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm trace dispatches Start/Lid/Test actions; currently resolves Lab Analyzer by hit-component owner being `AEMRLabAnalyzerMachine`.
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Defines outline profiles including `ConfirmInput`.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Applies highlight/name behavior and maps `ConfirmInput` profile to stencil behavior.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Determines current interactable actor for hover/outline feedback.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTrash.h` - Existing example of a separate Lab Analyzer-related interactable actor.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTrash.cpp` - Shows established pattern: standalone actor + `UEMRInteractableComponent`.

### Existing Patterns
- Lab Analyzer confirm interactions are routed through player confirm tracing, then server RPCs, then authority-side machine handlers.
- Separate world interaction objects are implemented as standalone actors with `IEMRInteractableInterface` + `UEMRInteractableComponent`.
- Outline is actor-level through `UEMRInteractableComponent`; isolating lid into its own actor enables separate outline profile control.

### Terminology
- `Confirm` flow: input path used for in-exam machine button/lid actions.
- `GAInteract` profile: standard interact outline behavior.
- `ConfirmInput` profile: outline profile used for confirm-target feedback.
- `ActiveLabAnalyzerMachine` / `CurrentOperator`: active exam ownership context.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerLid.h` (new)
- `Source/LOD/Private/Interaction/EMRLabAnalyzerLid.cpp` (new)
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h`
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerLid.h
UCLASS()
class LOD_API AEMRLabAnalyzerLid : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRLabAnalyzerLid();

    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    void SetOwningMachine(AEMRLabAnalyzerMachine* InOwningMachine);
    AEMRLabAnalyzerMachine* GetOwningMachine() const;
    bool IsLidComponent(const UPrimitiveComponent* Component) const;
    UStaticMeshComponent* GetLidMeshComponent() const;
};
```

```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h
UFUNCTION(BlueprintPure, Category = "EMR|LabAnalyzer|Lid")
AEMRLabAnalyzerLid* GetLidActor() const;

UPROPERTY(EditInstanceOnly, Category = "EMR|LabAnalyzer|Lid")
TObjectPtr<AEMRLabAnalyzerLid> LidActor = nullptr;

UStaticMeshComponent* ResolveLidMesh() const;
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp (anonymous namespace)
AEMRLabAnalyzerMachine* ResolveLabAnalyzerFromHit(const UPrimitiveComponent* HitComponent)
{
    if (AEMRLabAnalyzerMachine* Machine = Cast<AEMRLabAnalyzerMachine>(HitComponent->GetOwner()))
    {
        return Machine;
    }

    if (const AEMRLabAnalyzerLid* LidActor = Cast<AEMRLabAnalyzerLid>(HitComponent->GetOwner()))
    {
        return LidActor->GetOwningMachine();
    }

    return nullptr;
}
```

### Implementation Steps
1. Add `AEMRLabAnalyzerLid` as a standalone interactable actor:
- Components: `LidMesh` + `UEMRInteractableComponent`.
- Keep lid collision channels aligned with existing confirm/visibility traces.
- Keep editor-configurable outline profile on the lid actor interactable component (user can set `ConfirmInput` in editor).

2. Add machine ownership link:
- `AEMRLabAnalyzerLid` stores `OwningMachine` (`EditInstanceOnly`) and exposes `SetOwningMachine`.
- In `AEMRLabAnalyzerMachine::BeginPlay`, resolve/link `LidActor` (explicit property first, then attached-actor fallback).

3. Keep lid animation/state authority in machine:
- Keep `bLidClosed` authoritative and replicated in `AEMRLabAnalyzerMachine`.
- Add `ResolveLidMesh()` to drive lid rotation on external lid actor mesh when available; fallback to legacy internal `LidMesh`.
- Update `ApplyLidRotation` and `UpdateLidRotation` to use `ResolveLidMesh()`.

4. Keep confirm interaction routing unchanged in authority terms:
- Continue using `Server_HandleLabAnalyzerLidPressed(AEMRLabAnalyzerMachine* Machine)` and `Machine->HandleLidTogglePressed(this)`.
- Update local hit-to-machine resolution in `AEMRPlayerCharacter` to map lid actor hit components back to owning machine.

5. Enforce operator-only lid availability:
- `AEMRLabAnalyzerLid::IsInteractableEnabled_Implementation` must return true only when:
  - owning machine exists,
  - machine has a current operator,
  - and local viewing pawn equals `CurrentOperator` (client-side filtering for outline/targeting).
- Keep existing server-side authorization guard (`Machine->GetCurrentOperator() == this`) in RPC handler.

6. Preserve backward compatibility:
- If no external `LidActor` is linked, machine continues using internal `LidMesh` behavior.
- If `LidActor` is linked, disable legacy internal lid collision to prevent duplicate confirm hits.

### WorldEvents
- No new WorldEvents are introduced.
- Authoritative gameplay state mutation remains in `AEMRLabAnalyzerMachine`:
  - `bLidClosed` replication and `HandleLidTogglePressed` on server.
- Client-side only visual/targeting filtering happens via:
  - `UEMRInteractableDetectionComponent` querying `IsInteractableEnabled`,
  - `UEMRInteractableComponent` outline/name widget behavior.

### Critical Constraints
- Lid open/close state remains server-authoritative and replicated from machine actor.
- Non-operators must never be able to toggle lid state.
- Lid actor must be compatible with existing confirm trace channel (`ECC_GameTraceChannel3`) and interactable detection (`ECC_Visibility`) expectations.
- Do not change Lab Analyzer start/test/tube mechanics.
- Do not require new replicated manager state; keep coupling limited to machine <-> lid actor reference.

### Edge Cases
- `LidActor` not assigned: machine must continue to work using existing internal lid mesh.
- `LidActor` assigned but not linked to machine: confirm on lid must not cause invalid machine interactions (safe no-op).
- Active operator changes while another player is aiming at lid: lid targetability should update immediately from replicated `CurrentOperator`.
- Spinning state active: lid confirm may still be aimed, but server handler keeps existing "ignored while spinning" behavior.
- Listen server and client both must respect operator-only gating.

### Acceptance Criteria
- A separate Lab Analyzer lid actor can be placed/linked and set to `ConfirmInput` outline profile in editor.
- Only the current machine operator can target and confirm-toggle the lid.
- No operator present means lid is not interactable.
- Lid open/close behavior (including replication and spin restrictions) remains functionally equivalent to current behavior.
- Start/test button confirm actions and overall exam lifecycle remain unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRPlayerCharacter::TryHandleLabAnalyzerButtonSelect` is the only local confirm branch needed for in-exam lid toggles.
- [x] Mapping lid-hit actor to owning machine in `ResolveLabAnalyzerFromHit` compiles cleanly and keeps RPC signatures unchanged.
- [x] Machine-driven lid rotation can be redirected to an external lid actor mesh via `ResolveLidMesh()` without module dependency changes.
- [ ] `GetWorld()->GetFirstPlayerController()` is sufficient for local-player operator gating in all supported runtime contexts (no split-screen requirement).
- [ ] Level/Blueprint setup will provide a properly linked `LidActor` where external lid behavior is desired.

## Rejected Approaches

### Approach: Keep lid as only a machine component and try per-component outline profile
**Tried**: Reuse machine actor `LidMesh` with no separate actor.  
**Failed because**: Outline/input profile is actor-level through `UEMRInteractableComponent`; cannot isolate lid profile cleanly from machine behavior.  
**Lesson**: Separate lid interaction target must be its own actor.

### Approach: Component-name matching to detect lid hits
**Tried**: Infer lid clicks by component names/tags in player trace path without machine-lid ownership link.  
**Failed because**: Brittle against Blueprint renames and does not provide a robust machine authority mapping.  
**Lesson**: Resolve lid hits through explicit owning-machine reference.

### Approach: Introduce replicated per-player "lid enabled" state
**Tried**: Add new replicated state to gate operator-only lid interactions.  
**Failed because**: Redundant with existing replicated `CurrentOperator` on machine and existing server RPC authorization checks.  
**Lesson**: Use existing machine authority state + local filtering instead of new replicated state.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added `AEMRLabAnalyzerLid`, machine linkage (`LidActor` + attached fallback), and player hit resolution from lid actor to machine.  
**Worked**: Targeted Rider build and file inspections reported no compile errors in touched files.  
**Failed**: Did not yet validate external lid mesh animation delegation from machine lid state.  
**Wrong Assumptions**: None invalidated at compile stage.  
**Spec Changes**: Added explicit machine-driven external lid mesh rotation requirement (`ResolveLidMesh`) for parity with current lid behavior.

### Round 2
**Tested**: Temporary prototype extended machine rotation path to use external lid mesh (`ResolveLidMesh`), plus legacy-collision disable when external lid actor is linked; revalidated player hit mapping.  
**Worked**: Second targeted Rider build and file inspections reported no compile errors in touched files.  
**Failed**: Runtime PIE validation (operator-only targeting on host/client + map/BP wiring) not executed in architect phase.  
**Wrong Assumptions**: None invalidated at compile stage.  
**Spec Changes**: Locked backward-compatible fallback behavior (legacy internal lid mesh if no external lid actor linked) and added explicit edge cases for linking/setup.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 after compile-backed prototype.
- `v0.3` - Refined design with external-lid mesh rotation delegation/fallback and added Prototype Validation Round 2.
- `v0.3-note` - `specs/README.md` is not present in this repository; architect output follows existing in-repo `specs/*.md` structure.
