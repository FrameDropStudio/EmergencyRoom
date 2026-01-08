# Feature: Interactive Hub Widget

## Status: APPROVED

## Requirements

### Problem
Players currently select a NightShift through a screen-pushed UI in the Hub. The experience should be more diegetic, with selection happening through an in-world tablet that the player holds and aims at, using the existing interact input.

### What the Player Can Do
- When entering the Hub, the player has a tablet visible in their hands and visible to other players.
- The tablet displays the NightShift selection UI in world space.
- The player aims the center of their camera at tablet buttons and uses the existing interact input to click.
- When any player activates the Confirm button, all players’ tablets become non-interactive immediately.
- Tablets remain visible until client travel starts, then hide.
- The tablet is not visible during NightShifts.
- After completing a NightShift and returning to the Hub, the tablet and selection flow work again.
- A center-screen aiming point (reticle) is always visible during Hub and NightShift.
- NightShift selection is available until someone clicks Confirm (no selection lock gating).

### Acceptance Criteria
- In Hub, the NightShift selection UI is presented on a handheld tablet, not as a fullscreen/stacked UI.
- The tablet is visible to other players (not first-person only).
- Aiming at tablet buttons and pressing existing Interact triggers selection/confirmation.
- After Confirm is clicked by any player, all tablets stop accepting input immediately.
- Tablets remain visible until client travel begins; they hide when client travel starts.
- The tablet is not visible in NightShifts.
- Returning to Hub re-enables the tablet selection experience with no stale UI.
- A center-screen point/reticle is always visible in Hub and NightShift.
- NightShift selection is not blocked by the old selection lock system; selection is available until Confirm is clicked.

### Out of Scope
- Changing NightShift selection rules, progression logic, or run-phase rules.
- Redesigning the NightShift selection UI content itself (lists, metadata, locking rules).
- Creating new art assets unless explicitly requested.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - currently pushes the NightShift selection widget onto a UI stack in Hub and cleans it up on phase changes.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - stores NightShift selection widget class, stack tag, and cached widget references.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - current widget used for NightShift selection.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - confirm/cancel behavior and selection handling.
- `Source/LOD/Public/Components/EMRInteractableDetectionComponent.h` - camera-centered focus detection for interactables.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - sweep/angle logic used to find targets from camera.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - carryable item attachment to sockets.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - attach/drop logic and replication for carried items.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - first-person carried item mesh and camera setup.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - refreshes the first-person carried item mesh from attached carryables.
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - world-space WidgetComponent usage pattern.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - sets WidgetComponent to world space and configures draw size.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - run phase and selection lock state used by hub flow.

### Existing Patterns
- Hub NightShift UI is currently pushed onto a CommonUI stack and removed on phase change.
- World-space UI is implemented using `UWidgetComponent` on actors (e.g., treatment bed, lobby slot).
- Carryable items are attached to player sockets and can update a first-person mesh.
- Camera-centered focus is already used for interactables (trace + angle filtering).

### Terminology
- "Hub" = run phase where NightShift selection occurs.
- "Carryable" = object attached to player hand via carry system.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - new tablet actor with mesh + widget component for world-space selection UI.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - tablet actor initialization, owner-local widget setup, interaction toggles.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add tablet child actor component + widget interaction component + input consumption.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - attach tablet to hand socket, update visibility/interaction on run phase + pending travel + selection commit, intercept interact input.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - add reticle widget class + instance fields; remove night shift stack references if no longer used.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - spawn persistent reticle widget for local controller; remove NightShift selection push logic.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - bind to new selection-committed flag to disable confirm button.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - update bindings to use committed flag and refresh confirm state.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - add replicated selection-committed flag + delegate.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - implement committed flag setter + OnRep, reset on new offers/Hub entry.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_SelectNightShift.h` - remove selection-lock helpers; validate against committed flag.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_SelectNightShift.cpp` - set committed flag when confirm succeeds; stop using selection lock.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRHubTabletActor.h
UCLASS()
class LOD_API AEMRHubTabletActor : public AActor
{
    GENERATED_BODY()
public:
    AEMRHubTabletActor();

    UFUNCTION(BlueprintCallable, Category = "EMR|Hub|Tablet")
    void SetTabletInteractionEnabled(bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "EMR|Hub|Tablet")
    UWidgetComponent* GetTabletWidgetComponent() const { return TabletWidgetComponent; }

protected:
    virtual void BeginPlay() override;
    virtual void OnRep_Owner() override;

private:
    void InitializeOwnerPlayer();

    UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
    TObjectPtr<USceneComponent> TabletRoot;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
    TObjectPtr<UStaticMeshComponent> TabletMesh;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
    TObjectPtr<UWidgetComponent> TabletWidgetComponent;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
    TSubclassOf<UUserWidget> TabletWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
    FTransform TabletWidgetRelativeTransform;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
TObjectPtr<UChildActorComponent> HubTabletComponent = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
TSubclassOf<AEMRHubTabletActor> HubTabletClass;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
FName HubTabletSocketName = TEXT("hand_rSocket");

UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
TObjectPtr<UWidgetInteractionComponent> HubTabletInteraction = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
float HubTabletInteractionDistance = 300.f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
EAbilityInputID HubTabletInteractInput = EAbilityInputID::Confirm;

void UpdateHubTabletState();
bool TryHandleTabletInteract(EAbilityInputID AbilityInputID);
AEMRHubTabletActor* ResolveOwnedHubTablet() const;
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
DECLARE_MULTICAST_DELEGATE(FOnNightShiftSelectionCommittedChanged);

UFUNCTION(BlueprintCallable, Category="EMR|NightShift")
bool IsNightShiftSelectionCommitted() const { return bNightShiftSelectionCommitted; }

void SetNightShiftSelectionCommitted(bool bCommitted);
FOnNightShiftSelectionCommittedChanged& OnNightShiftSelectionCommittedChanged()
{
    return NightShiftSelectionCommittedDelegate;
}

UPROPERTY(ReplicatedUsing = OnRep_NightShiftSelectionCommitted, BlueprintReadOnly,
          Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
bool bNightShiftSelectionCommitted = false;

UFUNCTION()
void OnRep_NightShiftSelectionCommitted();
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_SelectNightShift.h
bool ValidateSelection(const FGameplayAbilityActorInfo* ActorInfo, UEMRNightShiftDefinition* Definition) const;
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
TSubclassOf<UUserWidget> ReticleWidgetClass;

UPROPERTY()
TObjectPtr<UUserWidget> ReticleWidget;
```

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h
void OnGameStateSelectionCommittedChanged();
```

### Implementation Steps
1. Create `AEMRHubTabletActor` with mesh + `UWidgetComponent` configured for world-space UI:
   - `TabletWidgetComponent->SetWidgetSpace(EWidgetSpace::World)`
   - `TabletWidgetComponent->SetDrawAtDesiredSize(true)` (or a fixed draw size if required)
   - `TabletWidgetComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly)` and block `ECC_Visibility`
   - Call `SetOwnerPlayer` when the owning pawn is locally controlled (for `GetOwningPlayer()` in the widget).
2. In `AEMRPlayerCharacter`, add `HubTabletComponent` (child actor) and attach to `GetMesh()` using `HubTabletSocketName`; set its class from `HubTabletClass`.
3. Add `UWidgetInteractionComponent` to `AEMRPlayerCharacter`, attach to camera, set `InteractionSource = CenterScreen`, `TraceChannel = ECC_Visibility`, `InteractionDistance = HubTabletInteractionDistance`.
4. Bind `AEMRPlayerCharacter` to `AEMRNightShiftGameState` delegates (`OnRunPhaseChanged`, `OnPendingTravelChanged`, `OnNightShiftSelectionCommittedChanged`) and call `UpdateHubTabletState()` to:
   - Show tablet only when `RunPhase == Hub` and `PendingTravelURL` empty.
   - Disable interaction when selection committed; enable otherwise.
   - Ensure interaction only consumes input when the hovered widget component belongs to the owned tablet.
5. Update `HandleAbilityInput` to call `TryHandleTabletInteract` and early-return when the widget interaction is over the owned tablet’s widget and selection is not committed.
6. Replace selection lock usage in `UEMRGameplayAbility_SelectNightShift`:
   - `ValidateSelection` checks `IsNightShiftSelectionCommitted()` instead of `IsNightShiftSelectionLocked()`.
   - On successful selection, call `SetNightShiftSelectionCommitted(true)` on the GameState before travel.
7. Remove NightShift selection UI stack push/cleanup from `AEMRPlayerController::SpawnHUDWidgets` and related lock handlers (retain PrimaryLayout creation if needed by other HUD).
8. Add persistent reticle widget in `AEMRPlayerController` for local controller (`BeginPlay`/`OnRep_PlayerState`), and remove on `EndPlay`.
9. Update `UEMRCommonHubNightShiftSelectionWidget` to bind to committed-change delegate and disable confirm button when committed.
10. Reset `bNightShiftSelectionCommitted` to `false` when new offers are prepared (e.g., in `AEMRNightShiftGameState::SetAvailableNextNightShifts`) and when Hub resumes with existing offers (HubGameMode restore path).

### WorldEvents
- **Event**: `AEMRNightShiftGameState::OnNightShiftSelectionCommittedChanged`
  - **Publisher**: `UEMRGameplayAbility_SelectNightShift` (server) sets committed true.
  - **Subscribers**:
    - `AEMRPlayerCharacter` (local) toggles tablet visibility/interactivity.
    - `UEMRCommonHubNightShiftSelectionWidget` updates confirm button enabled state.
- **Event**: `AEMRNightShiftGameState::OnRunPhaseChanged`
  - **Publisher**: `AEMRNightShiftGameState::SetRunPhase` (server).
  - **Subscribers**: `AEMRPlayerCharacter` updates tablet visibility (Hub only).
- **Event**: `AEMRNightShiftGameState::OnPendingTravelChanged`
  - **Publisher**: `AEMRNightShiftGameState::SetPendingTravelURL` (server).
  - **Subscribers**: `AEMRPlayerCharacter` hides tablet when travel begins.

### Critical Constraints
- Do **not** use the old NightShift selection lock to gate visibility; selection is available until confirm.
- Tablet must be visible to all players in Hub and hidden on client travel start.
- Tablet must be non-interactive for **all** players immediately after confirm.
- Selection commit state must be server-authoritative and replicated.
- UI must not mutate authoritative state directly; only `Server_SelectNightShiftByIndex` is used.
- Reticle must remain visible in both Hub and NightShift.

### Edge Cases
- Late joiners in Hub after selection commit should see tablet present but non-interactive.
- If `PendingTravelURL` is set, tablet should hide even if run phase is still Hub.
- If widget class is missing on the tablet actor, log and skip interaction (do not crash).
- If `HubTabletSocketName` doesn’t exist on mesh, attach to mesh root and log a warning.
- If selection commit is set but travel fails, tablets remain disabled until offers are reset.
- If the player aims at another player’s tablet, input should be ignored unless it is their owned tablet.

### Acceptance Criteria
- In Hub, the NightShift selection UI is presented on a handheld tablet, not as a fullscreen/stacked UI.
- The tablet is visible to other players (not first-person only).
- Aiming at tablet buttons and pressing existing Interact triggers selection/confirmation.
- After Confirm is clicked by any player, all tablets stop accepting input immediately.
- Tablets remain visible until client travel begins; they hide when client travel starts.
- The tablet is not visible in NightShifts.
- Returning to Hub re-enables the tablet selection experience with no stale UI.
- A center-screen point/reticle is always visible in Hub and NightShift.
- NightShift selection is not blocked by the old selection lock system; selection is available until Confirm is clicked.

---

## Assumptions
- [x] UE 5.7 `UWidgetInteractionComponent` supports `EWidgetInteractionSource::CenterScreen`, `PressPointerKey`, and `GetHoveredWidgetComponent`.
- [x] UE 5.7 `UWidgetComponent` provides `SetOwnerPlayer(ULocalPlayer*)`.
- [ ] The existing Interact input maps to a known `EAbilityInputID` that can be configured in `HubTabletInteractInput`.
- [ ] `UEMRCommonHubNightShiftSelectionWidget` functions correctly in a world-space `UWidgetComponent`.
- [ ] Player mesh socket `hand_rSocket` exists on all Hub characters (or can be overridden in editor).

---

## Rejected Approaches

### Approach: Make each tablet button a world interactable actor
**Tried**: Considered mapping each button to its own `IEMRInteractableInterface` actor.  
**Failed because**: Would require per-button actors and custom layout sync with UMG; too fragile for dynamic UI.  
**Lesson**: Use `UWidgetInteractionComponent` to preserve existing UMG behavior.

### Approach: Keep CommonUI stack and mirror to world-space
**Tried**: Considered duplicating the selection widget in both stack and tablet.  
**Failed because**: Doubles logic and risks desync between 2D/3D UI.  
**Lesson**: Single source of selection UI should live on the tablet only.

---

## Prototype Validation

### Round 1
**Tested**: Verified `UWidgetInteractionComponent` API (CenterScreen source, pointer press/release, hovered widget access) against UE 5.7 headers; created a temporary prototype file that instantiated the calls and then removed it.  
**Worked**: `EWidgetInteractionSource::CenterScreen`, `PressPointerKey`, and `GetHoveredWidgetComponent` are available in UE 5.7.  
**Failed**: No runtime validation performed (editor/runtime not available).  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Confirmed use of `UWidgetInteractionComponent` with CenterScreen.

### Round 2
**Tested**: Verified `UWidgetComponent::SetOwnerPlayer(ULocalPlayer*)` availability in UE 5.7 headers for assigning owning player to world-space widgets.  
**Worked**: `SetOwnerPlayer` is available and suitable for local-owner setup.  
**Failed**: No runtime validation performed (editor/runtime not available).  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Explicitly require owner-player assignment in tablet actor init.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, committed-selection state, tablet actor design, and reticle plan.

### v2
- Added widget collision/owner setup requirements and ownership filtering for tablet interaction.

---

## Blocker
