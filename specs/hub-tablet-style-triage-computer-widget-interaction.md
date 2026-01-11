# Feature: Hub tablet style triage computer widget interaction

## Status: APPROVED

## Requirements

### Problem
Players currently open the triage UI by interacting with a triage seat that pushes a full-screen widget. This breaks the in-world interaction style used in the Hub tablet and doesn’t enforce the intended seated, head-only movement state or exclusive seating.

### What the Player Can Do
- The player can interact with a triage computer using GA_Interact.
- When interacting, the player is seated in the same state as Hub seating: body locked and forced to face a specific direction, head movement only.
- While one player is seated at the triage computer, other players cannot use GA_Interact to seat at that computer.
- Other players can still interact with the triage computer’s in-world widget component while someone is seated (like the Hub tablet being interactable by others).
- The seated player can use GA_Interact again on the computer to unseat and return to normal gameplay.
- The triage UI includes an exit action that unseats the player and returns to normal gameplay.

### Acceptance Criteria
- Interacting with the triage computer uses GA_Interact and seats the player with hub-like seated behavior (body locked to a forced direction; head movement only).
- The triage UI is presented on the triage computer’s in-world widget component (no full-screen UI push).
- The old triage seat system is removed entirely (no seating or UI push from triage seat).
- Only one player can be seated at a given triage computer at a time.
- Other players can still interact with the triage computer’s widget component while someone is seated.
- The triage computer is only usable during the NightShift phase.
- The seated player can unseat by using GA_Interact again or by pressing an exit button on the triage widget.

### Out of Scope
- Redesigning triage UI visuals or layout.
- Adding new triage gameplay logic beyond access/interaction.
- Changing input bindings beyond current GA_Interact usage.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - in-world tablet actor with widget component and interactable setup.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - widget component setup, interaction enable/disable, owner player initialization.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.h` - ability used for hub tablet interaction.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_HubTabletInteract.cpp` - local predicted ability that triggers widget interaction (center-screen click).
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - hub tablet interaction plumbing and widget interaction component.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - center-screen widget interaction and press/release click flow.
- `Source/LOD/Public/Interaction/EMRTriageSeat.h` - current triage seat actor.
- `Source/LOD/Private/Interaction/EMRTriageSeat.cpp` - interactable setup for triage seat.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_TriageSeat.h` - triage seat ability with widget class + stack tag.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp` - seats player and pushes triage widget to UI stack.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - `ShowTriageWidget` and hub tablet client handler.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `ShowTriageWidget` pushes `EMRCommonTriageMainWidget` and handles unseating on widget deactivation.
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h` - triage widget class.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - triage widget behavior.
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` - gameplay tags for HubTabletInteract and TriageSeat.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - hub seating logic with arrow-based facing and control rotation.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - GA_Interact dispatches gameplay events with hit data.

### Existing Patterns
- Interactable actors use `UEMRInteractableComponent` with a gameplay event tag to trigger a GAS ability.
- Hub tablet uses a `UWidgetComponent` in world-space, with `UWidgetInteractionComponent` on the player to send a center-screen click.
- Triage seat uses a GAS ability to seat the player and push a `UEMRCommonTriageMainWidget` onto the UI stack via `UEMRUIManagerSubsystem`.

### Terminology
- "Hub tablet" = in-world widget interaction via `AEMRHubTabletActor`.
- "Triage seat" = current interactable that seats the player and pushes triage UI.
- "Triage main widget" = `UEMRCommonTriageMainWidget` (current full-screen UI).
- "NightShift phase" = the active run phase for the triage system.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRTriageComputerActor.h`
- `Source/LOD/Private/Interaction/EMRTriageComputerActor.cpp`
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.h`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.cpp`
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h`
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp`
- `Source/LOD/Public/Interaction/EMRTriageSeat.h` (remove/deprecate)
- `Source/LOD/Private/Interaction/EMRTriageSeat.cpp` (remove/deprecate)
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_TriageSeat.h` (remove/deprecate)
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp` (remove/deprecate)
- Content/BluePrints/Maps: NightShift map where triage seat is placed (replace with triage computer actor)

### Data Structures
```cpp
// New actor for in-world triage computer interaction.
UCLASS()
class LOD_API AEMRTriageComputerActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRTriageComputerActor();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintPure, Category = "EMR|Triage")
    bool IsOccupied() const;

    UFUNCTION(BlueprintPure, Category = "EMR|Triage")
    UWidgetComponent* GetTriageWidgetComponent() const;

    UFUNCTION(BlueprintPure, Category = "EMR|Triage")
    USceneComponent* GetSeatPointComponent() const;

    UFUNCTION(BlueprintPure, Category = "EMR|Triage")
    FTransform GetExitTransform() const;

    // IEMRInteractableInterface
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    UFUNCTION(Server, Reliable)
    void Server_RequestSeat(AEMRPlayerCharacter* PlayerCharacter);

    UFUNCTION(Server, Reliable)
    void Server_RequestUnseat(AEMRPlayerCharacter* PlayerCharacter);

private:
    void SeatPlayer(AEMRPlayerCharacter* PlayerCharacter);
    void UnseatPlayer(AEMRPlayerCharacter* PlayerCharacter);
    void UpdateInteractionState();
    void BindToRunPhase();
    void UnbindFromRunPhase();
    void HandleRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase);

    UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
    TObjectPtr<UStaticMeshComponent> ComputerMesh;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
    TObjectPtr<UWidgetComponent> TriageWidgetComponent;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
    TObjectPtr<UArrowComponent> SeatPoint;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
    TObjectPtr<UArrowComponent> ExitPoint;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
    TSubclassOf<UUserWidget> TriageWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
    bool bOverrideTriageWidgetTransform = false;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
    FTransform TriageWidgetRelativeTransform = FTransform::Identity;

    UPROPERTY(ReplicatedUsing = OnRep_SeatedPlayerState)
    TObjectPtr<AEMRPlayerState> SeatedPlayerState = nullptr;

    UFUNCTION()
    void OnRep_SeatedPlayerState();

    TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
    FDelegateHandle RunPhaseHandle;
};

// New gameplay ability triggered by GA_Interact gameplay event.
UCLASS()
class LOD_API UEMRGameplayAbility_TriageComputerInteract : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_TriageComputerInteract();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
    FName PlayerSeatSocketName = TEXT("SeatSocket");
};

// Widget exit event.
DECLARE_MULTICAST_DELEGATE(FOnTriageExitRequested);

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonTriageMainWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    FOnTriageExitRequested OnTriageExitRequested;

private:
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Exit = nullptr;
};
```

### Implementation Steps
1. Add new gameplay tag `EMR.Abilities.TriageComputerInteract` in `EMRTags.h/.cpp`.
2. Implement `AEMRTriageComputerActor` with a world-space `UWidgetComponent` (class `UEMRCommonTriageMainWidget`), `UArrowComponent` seat/exit points, and `UEMRInteractableComponent` that emits the new tag.
3. Add replicated `SeatedPlayerState` on the triage computer and server-only `SeatPlayer`/`UnseatPlayer` helpers; bind to `AEMRNightShiftGameState::OnRunPhaseChanged` to disable interaction outside `InNightShift` and auto-unseat if phase changes.
4. Implement `UEMRGameplayAbility_TriageComputerInteract`:
   - Resolve `AEMRTriageComputerActor` from `TriggerEventData->Target`.
   - Require `RunPhase == InNightShift`.
   - Determine if the interaction hit the widget component (from hit result or local trace).
   - If the computer is unoccupied: seat the player (even if the widget was hit).
   - If occupied by another player: allow widget click when the widget is hit; never seat.
   - If occupied by the same player: click the widget when hit; otherwise unseat.
   - Use seat arrow transform for position and forced facing; set controller rotation (server and client).
5. Add a helper on `AEMRPlayerCharacter` to simulate a widget click on a specific `UWidgetComponent` using the existing `UWidgetInteractionComponent` (same approach as hub tablet).
6. Update `UEMRCommonTriageMainWidget` to bind an Exit button and broadcast `OnTriageExitRequested`.
7. In `AEMRTriageComputerActor`, bind to the widget’s `OnTriageExitRequested` on each client; when fired and the local player is the seated occupant, call `Server_RequestUnseat`.
8. Remove old triage seat flow:
   - Delete or deprecate `AEMRTriageSeat` and `UEMRGameplayAbility_TriageSeat`.
   - Remove `AEMRPlayerController::ShowTriageWidget` and any references.
9. Update NightShift map/assets:
   - Replace existing `EMRTriageSeat` placements with `EMRTriageComputerActor` (set mesh, seat arrow, exit arrow, widget class).
   - Ensure ability grants include `UEMRGameplayAbility_TriageComputerInteract` and remove triage seat ability.

### WorldEvents
- Gameplay Event dispatched by GA_Interact: `EMR.Abilities.TriageComputerInteract` (used to trigger the triage computer ability).

### Critical Constraints
- Seating and occupancy are server-authoritative; clients only request via RPC/prediction.
- The triage computer is interactable only during `EER_RunPhase::InNightShift`.
- Do not push the triage widget to the UI stack; it must remain an in-world widget component.
- Do not disable widget collision when occupied; other players must still click the screen.
- Use the seat arrow’s transform to enforce body direction (match Hub seat behavior).
- UI widgets must not directly mutate gameplay state; exit button triggers a controller/actor request.

### Edge Cases
- Run phase changes away from `InNightShift` while seated: auto-unseat and clear occupancy.
- Seat/exit arrow missing: fallback to actor transform and log warning; do not crash.
- Widget component missing or class unset: skip widget click and only toggle seating.
- Occupant disconnected or destroyed: clear `SeatedPlayerState` on server when invalid.
- Multiple GA_Interact attempts in quick succession: seat/unseat should be idempotent and safe.

### Acceptance Criteria
- GA_Interact on triage computer seats the player, locks body direction to the seat arrow, and disables movement while allowing head movement.
- GA_Interact again unseats the same player and restores movement.
- The triage UI is visible and interactive on the in-world widget component; no full-screen push occurs.
- Only one player can be seated at a triage computer at a time; other players cannot take the seat.
- Other players can still click/interact with the triage widget while someone is seated.
- The triage computer is only usable during `InNightShift`.
- Exit button triggers unseat for the seated player.

---

## Assumptions
- [ ] `UWidgetInteractionComponent` can inject pointer clicks into the triage computer widget using a custom hit result in NightShift.
- [ ] Setting `UWidgetComponent::SetOwnerPlayer` to the local player is sufficient for per-client input/focus on the world widget.
- [ ] The triage widget Blueprint can add and bind an Exit button named `CommonButton_Exit`.
- [ ] Ability grants are data-driven and can be updated to include the new triage computer ability.

---

## Rejected Approaches

### Approach: Keep full-screen `ShowTriageWidget` flow
**Tried**: Reusing the current push-to-stack triage UI behavior.
**Failed because**: Violates the requirement to use in-world widget interaction.
**Lesson**: Triage UI must remain world-space and interactable.

### Approach: Disable interaction when occupied
**Tried**: Disabling the interactable component while a player is seated.
**Failed because**: Prevents other players from clicking the in-world widget.
**Lesson**: Occupancy should only block seating, not widget interaction.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary player-character helper to simulate a world-widget click using `UWidgetInteractionComponent` with a custom hit result, then removed it.
**Worked**: The hub tablet click pattern can be reused to target a specific `UWidgetComponent` while toggling hit testing only during the click.
**Failed**: Not validated against actual triage widget input focus or ownership at runtime.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit helper method in PlayerCharacter and widget-owner assumption.

### Round 2
**Tested**: Temporarily injected hub-style control rotation logic into the triage seat ability and verified the call sites and includes, then removed it.
**Worked**: Applying seat arrow rotation through `Controller->SetControlRotation` and `ClientSetRotation` is a viable way to force body direction.
**Failed**: Not validated in multiplayer runtime for smoothness.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit controller rotation step in seating flow.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype notes.

### v2
- Clarified seating vs widget-click precedence when the computer is occupied.

---

## Blocker
