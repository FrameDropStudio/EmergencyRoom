# Feature: Change watch feature 2

## Status: APPROVED

## Requirements

### Problem
The current watch interaction relies on a first-person proxy mesh and camera-attached widget. The goal is to remove that method and use a simpler wrist-watch interaction where the player raises their arm to look at a watch on their character.

### What the Player Can Do
- The player has a wristwatch visible on their character at all times.
- Using the ToggleWatch ability (NightShift only) raises the player’s arm so they can look at the watch.
- Using the ToggleWatch ability again returns the arm to the normal pose via a reverse animation.
- Other players can always see the watch UI on the wrist.

### Acceptance Criteria
- ToggleWatch is restricted to NightShift only.
- ToggleWatch alternates between “looking at watch” and normal stance every time it is used.
- The “look at watch” animation plays forward when toggled on and plays in reverse when toggled off.
- The watch UI is shown via a widget component attached to the watch mesh and is always visible.
- The old proxy-mesh watch view (camera-attached mesh, hidden bones, proxy widget) is fully removed.

### Out of Scope
- Creating or authoring the montage assets (you will add them in Blueprint).
- Changing watch UI data (time, revenue, quota, reputation).
- Any new watch gameplay beyond toggling the view.

### Open Questions
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - declares watch state, toggle flow, and all proxy-mesh fields.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - creates proxy components and implements watch toggle/visibility logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - exposes `bLookingAtWatch` to AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - copies watch state from player each tick.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - watch toggle ability interface.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - ability activates `HandleToggleWatchAbility`.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` / `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - watch UI widget class.

### Existing Patterns
- Watch toggling is driven by a Gameplay Ability and routed through `AEMRPlayerCharacter::HandleToggleWatchAbility()`.
- The current watch view is local-only and uses a first-person proxy mesh + widget attached to the camera.
- `bLookingAtWatch` is replicated and read by the AnimInstance for the AnimBP.

### Terminology
- “ToggleWatch ability” = GAS ability that triggers watch toggling.
- “Watch view” = the current first-person proxy mesh + widget system.
- “Looking at watch” = replicated state used by the AnimBP.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - remove proxy watch fields, expose NightShift gating for abilities, add third-person watch widget component.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - remove proxy watch setup/logic, attach watch widget to the watch mesh, update watch cue location and gating.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - add montage property and montage-complete callbacks for the ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - play the montage forward/reverse via GAS task, remove local-only early exit.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` / `.cpp` - keep `bLookingAtWatch` polling (no change expected, but confirm still used by AnimBP).
- `Content/EmergencyRoom/Characters/Animations/Player/ABP_Player.uasset` (or the current player AnimBP) - ensure the montage slot exists and the montage plays on the correct slot.
- `Content/.../GA_ToggleWatch.uasset` (or equivalent ability asset) - assign the ToggleWatch montage asset.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Watch")
    bool CanUseWatch() const;

    UFUNCTION(BlueprintPure, Category = "EMR|Watch")
    bool IsLookingAtWatch() const { return bLookingAtWatch; }

    void HandleToggleWatchAbility();

    UFUNCTION(Server, Reliable)
    void ServerSetLookingAtWatch(bool bInLookingAtWatch);

private:
    void SetLookingAtWatch(bool bEnabled);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    TObjectPtr<UWidgetComponent> WatchWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    TSubclassOf<UUserWidget> WatchWidgetClass = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    FTransform WatchWidgetTransform = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
    TObjectPtr<UStaticMeshComponent> ThirdPersonWatchMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
    FName ThirdPersonWatchSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
    FTransform ThirdPersonWatchMeshTransform = FTransform::Identity;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Watch", meta = (AllowPrivateAccess = "true"))
    bool bLookingAtWatch = false;
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h
UCLASS()
class LOD_API UEMRGameplayAbility_ToggleWatch : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_ToggleWatch();

    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;

private:
    UFUNCTION()
    void HandleWatchMontageCompleted();

    UFUNCTION()
    void HandleWatchMontageCancelled();

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    TObjectPtr<UAnimMontage> ToggleWatchMontage = nullptr;
};
```

### Implementation Steps
1. **Remove first-person proxy watch system** from `AEMRPlayerCharacter`:
   - Delete first-person watch components, transforms, hidden-bone arrays, debug flags, and warning flags tied to the proxy mesh.
   - Remove `InitializeFirstPersonWatchProxy`, `InitializeFirstPersonWatchMesh`, `ToggleWatchView`, and `SetWatchViewEnabled` plus any calls to them.
   - Remove `bIsWatchViewActive`, `bUseWatchAnimationOnly`, and the old `OnRep_LookingAtWatch` handler (swap to plain `Replicated`).
2. **Add a third-person watch widget component**:
   - Create `WatchWidgetComponent` in the constructor, attach it to `ThirdPersonWatchMesh`, set widget space to World, draw at desired size, no collision, and `SetWindowFocusable(false)`.
   - Ensure it is not owner-only and not hidden in game so other players can see it.
   - Add `WatchWidgetClass` and `WatchWidgetTransform` properties; in `BeginPlay` or `InitializeThirdPersonWatchMesh`, set the class if provided and apply transform. If no class is provided but the component already has one, call `InitWidget()`.
3. **Expose watch gating to abilities**:
   - Make `CanUseWatch()` public so the ability can block montage play outside NightShift.
4. **Update watch toggle flow**:
   - `HandleToggleWatchAbility()` should only toggle the replicated `bLookingAtWatch` state (server-authoritative via `ServerSetLookingAtWatch`) and must no longer reference the removed watch view logic.
   - Keep the toggle request local-only (avoid calling it on simulated proxies).
5. **Update overtime cue and gating**:
   - `HandleWatchOvertimeStarted()` should check `bLookingAtWatch` (or simply allow any local player) instead of `bIsWatchViewActive`.
   - `PlayWatchOvertimeCue()` should use `ThirdPersonWatchMesh` (or the widget component) for cue location now that the proxy mesh is gone.
   - `UpdateWatchAvailability()` should still clear `bLookingAtWatch` on the server when NightShift ends.
6. **Play montage via GAS task in ToggleWatch ability**:
   - Remove the `ActorInfo->IsLocallyControlled()` early-exit so the server executes the montage for replication.
   - If `PlayerCharacter->CanUseWatch()` is false, end the ability without toggling or playing the montage.
   - If `ToggleWatchMontage` is null, end the ability without toggling.
   - Determine direction: if `bWasLookingAtWatch` is true, play in reverse (negative play rate) starting from montage end; otherwise play forward from time 0.
   - Call `UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy`, bind Completed/Interrupted/Cancelled to end the ability.
   - Only the locally controlled instance should call `HandleToggleWatchAbility()` to request the server state change (avoid double-toggle).
7. **Blueprint setup**:
   - Assign `ToggleWatchMontage` in the ability asset.
   - Ensure the player AnimBP has the montage slot used by the watch montage.

### WorldEvents
None. This feature does not use WorldEvents.

### Critical Constraints
- All authoritative state changes for `bLookingAtWatch` must happen on the server (`HasAuthority()`).
- ToggleWatch must be blocked outside NightShift (`CanUseWatch()`).
- The old first-person proxy watch view system must be fully removed (no proxy mesh, no camera-attached widget, no bone masking).
- The watch UI must remain visible at all times and be visible to other players (no `OnlyOwnerSee` on the widget component).

### Edge Cases
- ToggleWatch pressed outside NightShift: montage should not play and `bLookingAtWatch` must stay false.
- ToggleWatch pressed while the montage is already playing: the new montage should interrupt the previous one and end the previous ability task cleanly.
- Missing montage asset: ability should end immediately and not change `bLookingAtWatch`.
- Watch mesh socket missing: log a warning (reuse existing third-person watch warnings) but keep the widget component attached to the watch mesh.

### Acceptance Criteria
- ToggleWatch is restricted to NightShift only.
- ToggleWatch alternates between “looking at watch” and normal stance every time it is used.
- The “look at watch” montage plays forward when toggled on and plays in reverse when toggled off.
- The watch UI widget is always visible and visible to other players.
- No first-person proxy watch components or logic remain in the player character.

---

## Assumptions
- [x] `UAbilityTask_PlayMontageAndWait` supports a `StartTimeSeconds` parameter and accepts negative play rates (confirmed in UE 5.7 source and prototype).
- [ ] The ToggleWatch montage asset is assigned in the ability asset and uses a valid montage slot in the player AnimBP.
- [ ] The third-person watch mesh component is configured with a valid socket and static mesh asset in the player blueprint.
- [ ] The watch widget component uses `UEMRPlayerWatchWidget` and renders correctly in world space for all clients.

---

## Rejected Approaches

### Approach: Keep the first-person proxy mesh and just hide bones/UI
**Tried**: Considered keeping the proxy mesh and forcing it hidden while using the montage.  
**Failed because**: The requirement explicitly removes the first-person proxy system entirely.  
**Lesson**: Delete the proxy view path rather than trying to disable it.

---

## Prototype Validation

### Round 1
**Tested**: Temporary montage-play path in `UEMRGameplayAbility_ToggleWatch` using `UAbilityTask_PlayMontageAndWait` with negative play rate and `StartTimeSeconds = Montage->GetPlayLength()` for reverse playback.  
**Worked**: The task API supports a start time, and UE 5.7’s montage playback path accepts negative play rates.  
**Failed**: No runtime/PIE validation performed.  
**Wrong Assumptions**: None identified in this round.  
**Spec Changes**: Added explicit reverse playback via negative play rate + start-time offset.

### Round 2
**Tested**: Temporary addition of a `WatchWidgetComponent` attached to `ThirdPersonWatchMesh` in `AEMRPlayerCharacter` to validate constructor wiring and widget component settings.  
**Worked**: The component can be created and attached with existing includes and matches current component setup patterns.  
**Failed**: No runtime/PIE validation performed; no widget class assigned in the prototype.  
**Wrong Assumptions**: None identified in this round.  
**Spec Changes**: Clarified initialization order and class/InitWidget handling for the watch widget component.

---

## Changelog

### v0
- Initial technical specs and prototype validation round 1.

### v1
- Refined ability gating order, removed OnRep requirement, and added prototype validation round 2.

---

## Blocker
