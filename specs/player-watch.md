WBut # Feature: Player watch

## Status: APPROVED

## Requirements

### Problem
Players need a quick, in-world way to check night-shift progress (time of night, team revenue, cycle quota, and reputation) without opening menus, and without awkward third-person arm animation for other players.

### What the Player Can Do
- The player can toggle a watch view on/off using a dedicated ability.
- When toggled on, a close-up of the player's forearm and wristwatch appears near the camera.
- The watch face shows the current in-game time of night as hours and minutes, progressing from 8:00 PM at night-shift start to 8:00 AM when overtime begins.
- The watch face also shows Team Total Revenue, the current cycle quota, and Hospital Reputation.
- When overtime begins, the watch's hour text turns red and a gameplay cue plays on the watch.
- The watch view is a first-person-only effect; other players do not see a sudden arm raise or close-up watch.
- The watch can only be used during the NightShift (including overtime).

### Acceptance Criteria
- Toggling the ability shows/hides a close-up of the forearm/watch near the camera.
- The watch view is visible only to the local player; other players see no special animation or camera change.
- The watch time updates in real time and shows hours + minutes.
- Time maps 8:00 PM at NightShift start to 8:00 AM at overtime start.
- When overtime begins, hour text turns red and a gameplay cue plays on the watch.
- Total Revenue, current cycle quota, and Reputation update live on the watch.
- Attempting to use the watch outside NightShift does nothing.

### Out of Scope
- New third-person arm animations for other players.
- Changes to global time-of-day lighting or environment.
- Changes to existing economy rules or reputation rules.
- New HUD menus outside the watch view.

### Open Questions
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - handles ability input routing and the first-person carry mesh/widget attached to the camera for local-only item views.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - declares FirstPersonCarriedItemMesh/Widget and input mappings.
- `Source/LOD/Public/Interfaces/EMRFirstPersonCarryViewInterface.h` - interface for supplying widget settings and updates for first-person carry widgets.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - example implementation of first-person carry widget settings and update/reset flow.
- `Source/LOD/Private/UI/EMRNightShiftStatusWidget.cpp` - binds to NightShiftGameState + Team ASC to display quota, revenue, reputation, and remaining time.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - defines run phase, overtime state, and delegates for overtime/run phase changes.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - source of remaining time, overtime state, cycle quota, total revenue, reputation.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - sets RemainingTimeInNightShift from NightShiftDefinition.ExpectedDurationSeconds at NightShift start.
- `Source/LOD/Public/GAS/EMRGASConfig.h` - defines ability input slots (EAbilityInputID).
- `Source/LOD/Public/GAS/EMRTags.h` - gameplay cue tag declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - gameplay cue tag definitions.
- `Source/LOD/Public/Shop/EMRItemData.h` - first-person mesh offset settings used for "fake" close-up item visuals.

### Existing Patterns
- Local-only first-person mesh + widget attached to the camera to "fake" close-up item visuals without affecting other players.
- World-space widget components for diegetic UI and UMG widgets that read team attributes for revenue/reputation.
- Ability input mapping uses `GameplayAbilityInputActions` -> `HandleAbilityInput` -> GAS input pressed.

### Terminology
- NightShift = the active run; Cycle/Quota stored on NightShiftGameState.
- Overtime starts when RemainingTimeInNightShift reaches 0.
- TotalRevenue and Reputation are team attributes.

---

## User Feedback
Use the player mesh for the watch view by creating a local-only proxy mesh (similar to patient proxy meshes), since there is no dedicated arm/hand mesh.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add first-person watch components, state, and helper methods.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - initialize watch components, toggle behavior, and overtime cue trigger.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - new watch widget class (time/revenue/quota/reputation).
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - widget logic, bindings, and overtime hour color.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - new ability for toggling the watch view.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - ability implementation (local toggle, NightShift-only).
- `Source/LOD/Public/GAS/EMRTags.h` - add watch overtime gameplay cue tag.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define watch overtime gameplay cue tag.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    TObjectPtr<USkeletalMeshComponent> FirstPersonWatchProxyMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    TObjectPtr<UWidgetComponent> FirstPersonWatchWidget = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    FTransform FirstPersonWatchProxyTransform = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    TSubclassOf<UUserWidget> FirstPersonWatchWidgetClass = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    FTransform FirstPersonWatchWidgetTransform = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    FName WatchWidgetSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
    TArray<FName> WatchProxyHiddenBones;

    UPROPERTY(Transient)
    bool bIsWatchViewActive = false;

    FDelegateHandle WatchOvertimeHandle;

    void InitializeFirstPersonWatchProxy();
    bool CanUseWatch() const;
    void ToggleWatchView();
    void SetWatchViewEnabled(bool bEnabled);
    void UpdateWatchAvailability(const AEMRNightShiftGameState* RunGS);
    void HandleWatchOvertimeStarted();
    void PlayWatchOvertimeCue();
```

```cpp
// Source/LOD/Public/UI/EMRPlayerWatchWidget.h
UCLASS()
class LOD_API UEMRPlayerWatchWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void InitializeFromRunState();
    void BindToRunState();
    void UnbindFromRunState();
    void TryBindToTeamASC();
    void UnbindFromTeamASC();

    void UpdateWatchTime(float RemainingSeconds, float TotalDurationSeconds);
    void UpdateTotalRevenue(float NewRevenue);
    void UpdateCycleQuota(float NewQuota);
    void UpdateReputation(float NewReputation);
    void UpdateOvertimeState(bool bInOvertime);

    void HandleCycleInfoUpdated(int32 CycleIndex, float CycleQuota, float CycleStartRevenue);
    void OnTotalRevenueChanged(const FOnAttributeChangeData& ChangeData);
    void OnReputationChanged(const FOnAttributeChangeData& ChangeData);
    void HandleOvertimeStarted();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_TimeHours;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_TimeMinutes;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Text_TimePeriod;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_TotalRevenue;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CycleQuota;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Reputation;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
    FSlateColor OvertimeHourColor = FSlateColor(FLinearColor::Red);

    FSlateColor DefaultHourColor;

    TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
    TWeakObjectPtr<UAbilitySystemComponent> CachedTeamASC;

    FDelegateHandle RevenueDelegateHandle;
    FDelegateHandle ReputationDelegateHandle;
    FDelegateHandle CycleInfoDelegateHandle;
    FDelegateHandle OvertimeDelegateHandle;

    float CachedNightShiftDuration = 0.f;
    int32 CachedHour = INDEX_NONE;
    int32 CachedMinute = INDEX_NONE;
    bool bCachedIsPM = false;
    bool bOvertimeActive = false;
};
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
};
```

```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags
{
    namespace GameplayCue
    {
        namespace Watch
        {
            UE_DECLARE_GAMEPLAY_TAG_EXTERN(Overtime);
        }
    }
}
```

### Implementation Steps
1. Add gameplay cue tag `GameplayCue.EMR.Watch.Overtime` to `EMRTags.h/.cpp`.
2. Create `UEMRPlayerWatchWidget` and implement:
   - Bind to `AEMRNightShiftGameState` (cycle quota updates + overtime delegate).
   - Bind to Team ASC attribute changes for TotalRevenue and Reputation.
   - Compute watch time from `RemainingTimeInNightShift` and `CurrentNightShiftDefinition->ExpectedDurationSeconds`.
   - Update hour/minute/AM-PM text; cache last displayed values to avoid redundant updates.
   - When overtime starts (delegate or polling), set hour text color to red.
3. Extend `AEMRPlayerCharacter`:
   - Create watch proxy skeletal mesh + widget components in constructor, attached to `Camera`, owner-only, no collision/shadows.
   - Implement `InitializeFirstPersonWatchProxy()` to:
     - Resolve the source player mesh via `ResolvePlayerMeshComponent()` (fallback to `GetMesh()`).
     - Set the proxy skeletal mesh to the source mesh, copy materials, and call `SetLeaderPoseComponent(SourceMesh)`.
     - Apply `WatchProxyHiddenBones` via `HideBoneByName` to keep only the forearm/hand visible.
     - Attach the widget to `WatchWidgetSocketName` if provided; otherwise use `FirstPersonWatchWidgetTransform`.
     - Hide proxy + widget by default and call `InitWidget()` so bindings are ready while hidden.
   - Implement `CanUseWatch()` to require `RunPhase == EER_RunPhase::InNightShift`.
   - Implement `ToggleWatchView()` + `SetWatchViewEnabled()` to show/hide watch components locally only.
   - In `UpdateHubTabletState()` (or `HandleHubTabletRunPhaseChanged`), call `UpdateWatchAvailability()` to force-hide watch when not in NightShift.
   - Bind to `OnNightShiftOvertimeStarted()` in `BindToHubTabletState()` and unbind in `UnbindFromHubTabletState()`. On overtime, call `PlayWatchOvertimeCue()` if watch is visible.
4. Create `UEMRGameplayAbility_ToggleWatch`:
   - `NetExecutionPolicy = LocalPredicted`.
   - On activation: if locally controlled and `CanUseWatch()` is true, call `ToggleWatchView()`. End ability immediately.
5. Editor setup (non-code):
   - Assign the new ability to a player input in `StartupAbilities` for the player character.
   - Configure `FirstPersonWatchProxyTransform`, `WatchWidgetSocketName` (or `FirstPersonWatchWidgetTransform`), and `FirstPersonWatchWidgetClass` in the player character blueprint.
   - Configure `WatchProxyHiddenBones` to hide all but the forearm/hand bones for the local watch view.
   - Create a watch widget blueprint with the bound text blocks (`Text_TimeHours`, `Text_TimeMinutes`, `Text_TimePeriod`, `Text_TotalRevenue`, `Text_CycleQuota`, `Text_Reputation`).
   - Create/assign a GameplayCue asset for `GameplayCue.EMR.Watch.Overtime`.

### WorldEvents
- `GameplayCue.EMR.Watch.Overtime` is executed on the local player's ASC when overtime starts and the watch view is active. No authoritative state changes are performed.

### Critical Constraints
- Watch view must be owner-only (`SetOnlyOwnerSee(true)`), with no replicated state changes.
- Ability must do nothing outside `EER_RunPhase::InNightShift` and must auto-hide on phase change.
- Watch UI reads from GameState/ASC only; it must not mutate authoritative gameplay state.
- Watch overtime cue must be local-only and bound to `GameplayCue.EMR.Watch.Overtime`.
- Watch proxy mesh must be driven by the player mesh via `SetLeaderPoseComponent` and must not modify the source mesh or its materials at runtime.
- All editor-exposed UPROPERTY entries must be under parent category `EMR`.

### Edge Cases
- If `CurrentNightShiftDefinition` is null or `ExpectedDurationSeconds <= 0`, clamp duration to 1 second and display 8:00 PM at start and 8:00 AM at overtime.
- If watch is opened after overtime already started, hour text shows red immediately but the overtime cue is not replayed.
- If Team ASC is not yet available, show 0 values and keep retrying bind in tick.
- If player is carrying an item, watch view still toggles and may overlap; adjust transforms in BP if needed.
- If the source player mesh cannot be resolved or has no skeletal mesh, keep the watch hidden and log a warning once.
- If `WatchWidgetSocketName` is not found, fall back to `FirstPersonWatchWidgetTransform`.

### Acceptance Criteria
- Ability toggles watch view locally only and is blocked outside NightShift.
- Watch time displays hours + minutes mapped from 8:00 PM to 8:00 AM based on RemainingTime/ExpectedDurationSeconds.
- TotalRevenue, current cycle quota, and Reputation update live.
- When overtime begins, hour text turns red and `GameplayCue.EMR.Watch.Overtime` plays on the watch.
- Watch auto-hides when leaving NightShift.

---

## Assumptions
- [x] `AEMRNightShiftGameState` exposes `RemainingTimeInNightShift` and `CurrentNightShiftDefinition->ExpectedDurationSeconds` on clients (validated by prototype compile).
- [x] Player ASC can execute a gameplay cue locally with `ExecuteGameplayCue` (validated by prototype compile).
- [ ] A player character blueprint assigns the new watch ability to an input via `StartupAbilities`.
- [ ] Player mesh component is configured (via `PlayerMeshComponent`) and has a valid skeletal mesh on clients.
- [ ] `WatchProxyHiddenBones` is configured to leave only the desired forearm/hand visible.
- [ ] Watch widget class is assigned and (optionally) a watch socket exists for `WatchWidgetSocketName`.
- [ ] A GameplayCue asset is created for `GameplayCue.EMR.Watch.Overtime`.
- [ ] `OnNightShiftOvertimeStarted()` delegate fires on clients (runtime verification).

---

## Rejected Approaches

### Approach: Reuse FirstPersonCarriedItemMesh + IEMRFirstPersonCarryViewInterface
**Tried**: Considered faking the watch as a carried item to reuse the existing first-person carry widget pipeline.  
**Failed because**: The carry system is tied to actual carried actors and would conflict with real item pickup, plus it would require spawning a fake carried actor just to show the watch.  
**Lesson**: Keep the watch as its own owner-only mesh/widget to avoid side effects with item carry flow.

### Approach: Standalone arm static mesh
**Tried**: Considered a dedicated arm/hand static mesh for the watch view.  
**Failed because**: No arm/hand mesh asset exists; also harder to match player customization.  
**Lesson**: Use a local-only proxy skeletal mesh driven by the player's mesh instead.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary Tick debug block to compute watch time from `RemainingTimeInNightShift` and `ExpectedDurationSeconds`, and executed a gameplay cue locally on overtime using an existing cue tag.  
**Worked**: Code compiled; time mapping from 8 PM to 8 AM was viable; local ASC can execute a cue with `FGameplayCueParameters`.  
**Failed**: No runtime validation of cue visuals or widget layout (requires PIE + assets).  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed time mapping and local cue execution approach; kept these in Technical Specs.

### Round 2
**Tested**: Created a temporary `UEMRPlayerWatchWidget` stub that binds to `OnNightShiftOvertimeStarted()` and reads `RemainingTimeInNightShift`/`CurrentCycleQuota`.  
**Worked**: Delegate binding and GameState access compiled cleanly.  
**Failed**: No runtime validation of watch UI assets or delegate firing (requires PIE).  
**Wrong Assumptions**: None.  
**Spec Changes**: Reinforced the widget-side overtime binding approach in Technical Specs.

### Round 3
**Tested**: Added a temporary watch proxy `USkeletalMeshComponent` on the player, set `SetLeaderPoseComponent` from the player mesh, and called `HideBoneByName` to validate the proxy-mesh approach.  
**Worked**: Code compiled cleanly; `SetLeaderPoseComponent` and `HideBoneByName` are available in UE 5.7 headers.  
**Failed**: No runtime validation of bone list correctness or visual alignment (requires PIE + proper bone names).  
**Wrong Assumptions**: None.  
**Spec Changes**: Updated watch mesh approach to use a player-driven proxy skeletal mesh.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation round 1.

### v2
- Added prototype validation round 2 (widget delegate binding).

### v3
- Updated specs to use a player proxy skeletal mesh for the watch view and added prototype validation round 3.

---

## Blocker
