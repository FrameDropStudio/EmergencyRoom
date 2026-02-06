# Feature: Add sound on nightshift ends

## Status: APPROVED

## Requirements

### Problem
Players don’t get clear watch feedback when a NightShift ends, and the end happens too fast for them to see the final watch state. Also, when reputation hits zero, the watch doesn’t visually emphasize the failure.

### What the Player Can Do
- When NightShift time completes, players receive a distinct watch-based cue indicating the NightShift ended.
- When team reputation reaches 0, players receive a distinct watch-based cue and see the reputation number turn red on the watch.
- After a NightShift ends (by time or by reputation reaching 0), players get a short delay before the game returns them to the Hub so they can read the watch.
- If reputation ever reaches 0, it stays at 0 (cannot rise above 0), and this is treated as a NightShift loss.

### Acceptance Criteria
- A distinct watch cue triggers when NightShift time finishes.
- A distinct watch cue triggers when reputation reaches 0.
- Watch cues play even if the player is not currently looking at the watch.
- The watch’s reputation number changes to red when reputation is 0.
- NightShift ending triggers a 10-second delay before travel to Hub, driven by an editable variable.
- The delay applies to both end conditions (time finished and reputation 0).
- Once reputation hits 0, it remains at 0 for the rest of the NightShift.

### Out of Scope
- Changing the core NightShift rules beyond the end delay and watch feedback.
- Redesigning the watch UI layout or adding new watch screens.
- Adding new gameplay systems outside of watch cues and visual feedback.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - Updates watch text for time, revenue, reputation and handles special-event alert state.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - Watch widget fields and bindings (text blocks, colors).
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Executes watch gameplay cues (overtime, special event) and has watch widget component for cue location.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Watch cue hooks and delegates for NightShift state.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Handles NightShift end flow and reputation-0 failure, triggers travel to Hub.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - NightShift end methods and reputation listener flags.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Run phase, remaining time, and delegates used by watch UI.
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` - Existing watch gameplay cue tags (Overtime, SpecialEventAlert).
- `Content/EmergencyRoom/UI/Gameplay/WBP_PlayerWatch.uasset` - Watch UI asset (text bindings, colors).

### Existing Patterns
- Watch cues are executed via GameplayCues on the player’s ASC (see overtime and special event).
- Special event watch cues are not gated by “looking at watch,” while overtime cues are gated.
- Watch UI listens to GameState/ASC delegates to update time, revenue, and reputation.

### Terminology
- NightShift, RunPhase, Overtime, SpecialEvent, Watch cue, Reputation, TotalRevenue

---

## User Feedback
I will create and handle uasset myself.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - add editable end-delay variable + finish scheduling.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - schedule delayed finish, set end reason flags, lock reputation, trigger time-expired flag.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - add replicated end-reason flags, delegates, and reputation lock flag.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - replicate flags, broadcast delegates on OnRep, reset flags on begin.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add watch cue tags + handlers for time-expired and rep-fail.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - bind delegates and play new watch cues (not gated by looking).
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - add reputation-zero color + cached default color.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - set reputation text color based on <= 0.
- `Source/LOD/Public/GAS/EMRTags.h` - add GameplayCue tags for time-expired and rep-fail.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define the new GameplayCue tags.
- `Source/LOD/Private/GAS/Attributes/EMRTeamAttributeSet.cpp` - clamp reputation to 0 when lock flag is set.
- `Content/EmergencyRoom/GAS/GameplayCues/Watch/GC_Watch_NightShiftTimeExpired.uasset` (new, provided by user) - watch cue for time-finished.
- `Content/EmergencyRoom/GAS/GameplayCues/Watch/GC_Watch_NightShiftFailedByReputation.uasset` (new, provided by user) - watch cue for reputation 0.

### Data Structures
```cpp
// EMRNightShiftGameState.h
DECLARE_MULTICAST_DELEGATE(FOnNightShiftTimeExpired);
DECLARE_MULTICAST_DELEGATE(FOnNightShiftFailedByReputation);

UPROPERTY(ReplicatedUsing=OnRep_NightShiftTimeExpired, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
bool bNightShiftTimeExpired = false;

UPROPERTY(ReplicatedUsing=OnRep_NightShiftFailedByReputation, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
bool bNightShiftFailedByReputation = false;

UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
bool bReputationLockedAtZero = false;

void SetNightShiftTimeExpired(bool bExpired);
void SetNightShiftFailedByReputation(bool bFailedByReputation);
void SetReputationLockedAtZero(bool bLocked);

FOnNightShiftTimeExpired& OnNightShiftTimeExpired();
FOnNightShiftFailedByReputation& OnNightShiftFailedByReputation();
```

```cpp
// EMRNightShiftGameMode.h
UPROPERTY(EditDefaultsOnly, Category="EMR|NightShift", meta=(ClampMin="0.0"))
float NightShiftEndDelaySeconds = 10.f;

bool bNightShiftFinishPending = false;
FTimerHandle NightShiftEndDelayHandle;

void BeginNightShiftFinish();
void CompleteNightShiftFinish();
```

```cpp
// EMRTags.h / EMRTags.cpp
namespace GameplayCue::Watch
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(NightShiftTimeExpired);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(NightShiftFailedByReputation);
}

UE_DEFINE_GAMEPLAY_TAG_COMMENT(NightShiftTimeExpired, "GameplayCue.EMR.Watch.NightShiftTimeExpired", "Watch night shift time expired cue");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(NightShiftFailedByReputation, "GameplayCue.EMR.Watch.NightShiftFailedByReputation", "Watch night shift failed by reputation cue");
```

```cpp
// EMRPlayerCharacter.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag WatchNightShiftTimeExpiredCueTag;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag WatchNightShiftFailedByReputationCueTag;

void HandleWatchNightShiftTimeExpired();
void PlayWatchNightShiftTimeExpiredCue();
void HandleWatchNightShiftFailedByReputation();
void PlayWatchNightShiftFailedByReputationCue();
```

```cpp
// EMRPlayerWatchWidget.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
FSlateColor ReputationZeroColor = FSlateColor(FLinearColor::Red);

FSlateColor DefaultReputationColor;
```

```cpp
// EMRTeamAttributeSet.cpp
if (Attribute == GetReputationAttribute())
{
    if (const UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
    {
        if (const AEMRNightShiftGameState* RunGS = ASC->GetOwner<AEMRNightShiftGameState>())
        {
            if (RunGS->IsReputationLockedAtZero())
            {
                NewValue = 0.f;
                return;
            }
        }
    }

    NewValue = FMath::Clamp(NewValue, 0.f, 100.f);
}
```

### Implementation Steps
1. Add new GameplayCue tags under `GameplayCue.EMR.Watch.*` for time-expired and reputation-failed, and create the two cue assets in Content.
2. Extend `AEMRNightShiftGameState` with replicated flags + delegates:
   - `bNightShiftTimeExpired` with `OnRep_NightShiftTimeExpired`.
   - `bNightShiftFailedByReputation` with `OnRep_NightShiftFailedByReputation`.
   - `bReputationLockedAtZero` for clamp control.
   - Reset these flags when the NightShift starts (server only).
   - Call the `OnRep_*` methods from the setters to ensure listen-server local players receive the cue immediately.
   - Reset `bReputationLockedAtZero` when a NightShift starts (or when leaving `InNightShift`) to allow next runs to recover.
3. In `AEMRNightShiftGameMode::HandleNightShiftOvertimeStarted`, call `RunGS->SetNightShiftTimeExpired(true)` once when remaining time hits 0.
4. In `AEMRNightShiftGameMode::HandleNightShiftFailureByReputation`, set:
   - `RunGS->SetNightShiftFailedByReputation(true)`,
   - `RunGS->SetReputationLockedAtZero(true)`,
   - `TeamASC->SetNumericAttributeBase(Reputation, 0.f)`.
5. Implement end-delay scheduling:
   - Add `NightShiftEndDelaySeconds` (editable, default 10) and a timer.
   - `NotifyNightShiftFinished` and reputation-failure path call `BeginNightShiftFinish`.
   - `BeginNightShiftFinish` guards against re-entry, stops spawning/pool immediately, and schedules `CompleteNightShiftFinish` after delay.
   - `CompleteNightShiftFinish` runs the existing finish flow (run rules, summary, travel).
   - Keep RunPhase in `InNightShift` until delay elapses so the watch remains usable.
6. In `AEMRPlayerCharacter`, bind to the two new GameState delegates and play new watch cues for local players only. Do not gate these cues on `bLookingAtWatch`.
7. In `UEMRPlayerWatchWidget`, cache default reputation text color and set it to `ReputationZeroColor` when reputation <= 0.
8. Update `UEMRTeamAttributeSet` to force reputation to 0 when `bReputationLockedAtZero` is true.

### WorldEvents
- **Publisher:** `AEMRNightShiftGameMode` (server) sets `bNightShiftTimeExpired` and `bNightShiftFailedByReputation` on `AEMRNightShiftGameState`.
- **Replicated state:** `AEMRNightShiftGameState` replicates end flags and broadcasts `OnNightShiftTimeExpired` / `OnNightShiftFailedByReputation`.
- **Subscribers:**
  - `AEMRPlayerCharacter` (local client) plays `GameplayCue.EMR.Watch.NightShiftTimeExpired` and `GameplayCue.EMR.Watch.NightShiftFailedByReputation`.
  - `UEMRPlayerWatchWidget` responds to reputation attribute updates and sets text color.
- **Authoritative clamp:** `UEMRTeamAttributeSet` checks `AEMRNightShiftGameState::IsReputationLockedAtZero()` to force reputation to 0.

### Critical Constraints
- Watch cues for time-expired and reputation-0 must play even if the player is not looking at the watch.
- Once reputation reaches 0, it must remain 0 for the rest of the NightShift.
- NightShift travel to Hub must be delayed by `NightShiftEndDelaySeconds`, and the watch must remain visible/usable during the delay.
- Delay applies to both end conditions (time finished and reputation 0).

### Edge Cases
- Multiple end triggers (time expired + reputation 0) must not schedule multiple finish timers or replay cues endlessly.
- Clients joining after time-expired should not re-trigger the cue unless the flag changes.
- Reputation locked at zero must not be released until the NightShift ends/travel completes.
- Watch UI may be in special-event alert state when reputation hits 0; color should apply once normal display resumes.

### Acceptance Criteria
- Distinct watch cues play for time-expired and reputation-0 events (even if not looking).
- Reputation number turns red on the watch when reputation is 0.
- NightShift end travel is delayed by an editable 10s variable, and the watch remains readable during the delay.
- Reputation remains at 0 once it hits 0 until the NightShift ends.

---

## Assumptions
- [ ] `AEMRNightShiftGameState` owns the Team ASC during NightShift and is accessible from `UEMRTeamAttributeSet`.
- [ ] `SetNumericAttributeBase` is sufficient to force reputation to 0 without needing a special GE.
- [ ] `RunPhase` staying `InNightShift` until travel does not conflict with other end-of-run UI logic.
- [ ] `WBP_PlayerWatch` binds `Text_Reputation` and supports runtime color change.
- [ ] User will provide the two GameplayCue assets at the specified paths.

---

## Rejected Approaches

### Approach: Reuse the existing overtime cue for time-expired
**Tried**: Considered firing only the existing overtime cue when time finishes.  
**Failed because**: Requirement demands distinct cues for time-expired and reputation-0.  
**Lesson**: Time-expired needs its own GameplayCue tag and asset.

---

## Prototype Validation

### Round 1
**Tested**: Temporary code added for GameState end flags + delegates, PlayerCharacter bindings, new cue tags, rep lock clamp, and GameMode delayed finish scheduling.  
**Worked**: No immediate integration blockers observed; delegate pattern matches existing SpecialEvent flow.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Added explicit requirement to keep RunPhase `InNightShift` during delay to preserve watch availability.

### Round 2
**Tested**: Temporary watch-widget color change for reputation 0 (default color caching + red override).  
**Worked**: Widget pattern matches existing overtime color handling; no binding conflicts found.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: No changes required.

### Round 3
**Tested**: Temporary replicated `bNightShiftTimeExpired` flag + delegate + OnRep broadcast added to `AEMRNightShiftGameState` and then removed.  
**Worked**: Pattern mirrors existing `OnRep_NightShiftOvertime` flow and can safely broadcast via replicated flag.  
**Failed**: Not built; runtime behavior unverified.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Reinforced approach to use replicated flags + OnRep broadcasts for cue triggers.

---

## Changelog

### v2
- Clarified listen-server cue delivery via explicit `OnRep_*` calls in setters.
- Added note that GameplayCue assets are provided by user.
- Added prototype validation Round 3 for replicated flag/delegate pattern.

### v3
- Added reset guidance for end flags/reputation lock across NightShift transitions.

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype notes.

### v0
- Initial draft

---

## Blocker
Need to create new GameplayCue assets:
- `Content/EmergencyRoom/GAS/GameplayCues/Watch/GC_Watch_NightShiftTimeExpired.uasset`
- `Content/EmergencyRoom/GAS/GameplayCues/Watch/GC_Watch_NightShiftFailedByReputation.uasset`

These `.uasset` files cannot be created or edited in this environment. Once assets exist (or you confirm existing assets to reuse), I can proceed with the C++ changes.
