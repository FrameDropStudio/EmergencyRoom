# Feature: Skip upgrade button

## Status: APPROVED

## Requirements

### Problem
During Hub upgrade voting, players currently have to wait for the timer even when everyone has already voted, and the current automatic "halve remaining time" behavior is not the desired pacing.

### What the Player Can Do
- During the upgrade vote, each player can pick an upgrade as they do today.
- The upgrade widget shows a **Start** button during voting.
- The **Start** button is visible but disabled until all connected players have submitted a vote.
- If a new player joins during an active vote, that player is included in the vote-complete condition.
- Once all currently connected players (including any mid-vote joiners) have voted, the **Start** button becomes enabled for everyone.
- Any player can press **Start** to immediately end upgrade voting and launch the next NightShift using the winning vote result.
- If nobody presses **Start**, the vote still resolves normally when the full timer expires.
- The Start action is only valid while the vote is active.

### Acceptance Criteria
- The vote timer is no longer automatically shortened when all connected players have voted.
- The **Start** button remains disabled until all connected players have an active vote.
- A player who joins mid-vote is counted in the required voter set before Start becomes enabled.
- The **Start** button becomes enabled for all players when the vote-complete condition is met.
- Pressing **Start** from any player while vote is active immediately ends the vote and continues the existing transition to NightShift.
- Start input is ignored once vote is no longer active.
- Existing winner resolution behavior (vote counting / tie resolution) is preserved.
- Existing fallback behavior on timer expiry is preserved.

### Out of Scope
- Redesigning the Hub tablet or overall upgrade vote layout.
- Changing upgrade offer generation rules.
- Changing vote counting logic or tie-break policy.
- Changing NightShift selection flow outside the upgrade-vote step.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Server-authoritative upgrade vote lifecycle, timer expiry, winner application, and current timer-acceleration logic.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Declares vote timer config/handles and voting methods used by GameMode flow.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated Hub vote state/stage consumed by clients and widgets.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replication + delegate broadcasts for vote state/stage UI updates.
- `Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeVoteWidget.h` - Upgrade vote widget contract (currently list + countdown/status only).
- `Source/LOD/Private/UI/Hub/EMRCommonHubUpgradeVoteWidget.cpp` - Current vote UI bindings, countdown updates, local vote submission.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Existing server RPC surface for Hub voting actions.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `Server_VoteForHubUpgradeByIndex` path forwarding authoritative vote requests to HubGameMode.
- `Source/LOD/Public/UI/Hub/EMRCommonHubNightShiftSelectionWidget.h` - Existing button-enabled/disabled + Blueprint event pattern.
- `Source/LOD/Private/UI/Hub/EMRCommonHubNightShiftSelectionWidget.cpp` - Reference implementation of CommonButton binding and server RPC trigger pattern.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - Hub tablet widget class wiring for selection vs upgrade vote modes.

### Existing Patterns
- Server-authoritative mutations happen in `AEMRHubGameMode`; UI sends intent via `AEMRPlayerController` server RPCs.
- Upgrade vote client UI is driven from replicated `FEMRHubUpgradeVoteState` in `AEMRNightShiftGameState`.
- Widget C++ commonly exposes state to Blueprint with `BP_On...` events and optional bound widgets.
- Hub flow stage transitions gate behavior: `NightShiftSelection -> UpgradeVoting -> WaitingNightShiftTravel`.

### Terminology
- `Hub phase`: pre-nightshift decision phase.
- `UpgradeVoting`: Hub decision stage where players vote on upgrades.
- `Connected players`: authoritative player set derived from `RunGS->PlayerArray` with stable voter keys.
- `VoteEndServerTimeSeconds`: server-time anchor used by clients to render countdown.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` (replicated struct propagation uses existing `SetHubUpgradeVoteState` path; no new replication function required)
- `Source/LOD/Public/Framework/EMRHubGameMode.h`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeVoteWidget.h`
- `Source/LOD/Private/UI/Hub/EMRCommonHubUpgradeVoteWidget.cpp`
- `Content/...` Hub upgrade vote widget Blueprint (bind the new optional button widget name and visuals)

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
USTRUCT(BlueprintType)
struct FEMRHubUpgradeVoteState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    TArray<TObjectPtr<UEMRRunUpgradeDefinition>> OfferedUpgrades;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    TArray<int32> VoteCounts;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    float VoteEndServerTimeSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    bool bVoteActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    int32 WinningOfferIndex = INDEX_NONE;

    // New replicated readiness fields for Start-button gating.
    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    int32 RequiredVoterCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    int32 SubmittedVoterCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Hub|UpgradeVote")
    bool bAllConnectedPlayersVoted = false;
};
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h
public:
    void CastOrUpdateUpgradeVote(APlayerState* VoterState, int32 OfferIndex);
    void RequestStartHubUpgradeVoteNow(APlayerState* RequestingPlayerState);

protected:
    void StartHubUpgradeVote(UEMRNightShiftDefinition* SelectedNightShift);
    void HandleHubUpgradeVoteTimerExpired();
    void RefreshHubUpgradeVoteParticipationState();
    void RecomputeHubUpgradeVoteParticipationCounts(int32& OutRequiredVoterCount, int32& OutSubmittedVoterCount) const;
    bool CanStartHubUpgradeVoteNow() const;
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UFUNCTION(Server, Reliable)
void Server_RequestStartHubUpgradeVoteNow();
```

```cpp
// Source/LOD/Public/UI/Hub/EMRCommonHubUpgradeVoteWidget.h
UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Start = nullptr;

UFUNCTION(BlueprintImplementableEvent, Category = "EMR|Hub|UpgradeVote|UI", meta = (DisplayName = "On Start Availability Changed"))
void BP_OnStartAvailabilityChanged(bool bCanStartNow, int32 SubmittedVoterCount, int32 RequiredVoterCount);
```

### Implementation Steps
1. Extend `FEMRHubUpgradeVoteState` with replicated participation/readiness fields (`RequiredVoterCount`, `SubmittedVoterCount`, `bAllConnectedPlayersVoted`).
2. In `AEMRHubGameMode`, replace the existing timer-halving path:
- Remove invocation of `TryAccelerateHubUpgradeVoteTimerIfAllConnectedPlayersVoted()`.
- Keep timer duration unchanged for the full vote when all players have voted.
3. Add authoritative participation refresh logic:
- `RefreshHubUpgradeVoteParticipationState()` recomputes required/submitted voters from `RunGS->PlayerArray` and `VoteIndexByVoterId`.
- Update replicated vote state via `RunGS->SetHubUpgradeVoteState(...)` without changing timer end time.
4. Trigger participation refresh at all required authority mutation points:
- Immediately after vote start.
- After each successful vote cast/update.
- On `PostLogin` during active vote.
- On `Logout` during active vote.
- On `HandleSeamlessTravelPlayer` during active vote (same connected-player inclusion rule as join).
5. Remove stale voter records on player disconnect:
- In `Logout`, remove the exiting player's stable voter key from `VoteIndexByVoterId` before readiness recompute.
- This prevents reconnecting players from inheriting stale \"already voted\" state.
6. Add authoritative early-start request API in `AEMRHubGameMode`:
- `RequestStartHubUpgradeVoteNow(APlayerState*)` validates authority, stage (`UpgradeVoting`), `bVoteActive`, and `CanStartHubUpgradeVoteNow()`.
- If valid: clear vote timer and call `HandleHubUpgradeVoteTimerExpired()` to reuse winner resolution + travel flow.
- If invalid: ignore request (log warning with reason).
7. Add `AEMRPlayerController::Server_RequestStartHubUpgradeVoteNow()`:
- Resolve `AEMRHubGameMode` and forward caller `PlayerState` to `RequestStartHubUpgradeVoteNow`.
8. Upgrade vote widget wiring (`UEMRCommonHubUpgradeVoteWidget`):
- Bind optional `CommonButton_Start` click in `NativeConstruct` and unbind in `NativeDestruct`.
- On click, call `Server_RequestStartHubUpgradeVoteNow()` on owning player controller.
- During vote-state refresh/countdown updates, set Start button enabled only when `VoteState.bVoteActive && VoteState.bAllConnectedPlayersVoted`.
- Emit `BP_OnStartAvailabilityChanged(...)` for Blueprint text/visual updates.
9. Blueprint/content pass:
- Add and bind Start button widget named `CommonButton_Start` in the Hub upgrade vote widget blueprint.
- Ensure default disabled visuals and enabled visuals match current UX style.

### WorldEvents
- Publisher: `AEMRHubGameMode::CastOrUpdateUpgradeVote(...)`
  Subscriber: `AEMRNightShiftGameState` replicated consumers.
  Event: authoritative vote-count mutation + participation-readiness update through `SetHubUpgradeVoteState`.
- Publisher: `AEMRHubGameMode::PostLogin(...)` / `Logout(...)` during active vote.
  Subscriber: all clients via `AEMRNightShiftGameState::OnRep_HubUpgradeVoteState()`.
  Event: authoritative recalculation of required/submitted voters when connected-player set changes.
- Publisher: `AEMRPlayerController::Server_RequestStartHubUpgradeVoteNow()`.
  Subscriber: `AEMRHubGameMode::RequestStartHubUpgradeVoteNow(...)` (server).
  Event: client intent to start immediately after all votes are in.
- Publisher: `AEMRHubGameMode::HandleHubUpgradeVoteTimerExpired()`.
  Subscriber: existing upgrade apply + travel flow.
  Event: unchanged canonical vote finalization path, reused by both timer expiry and Start-button request.

### Critical Constraints
- All vote-finalization and state mutation remains server-authoritative in `AEMRHubGameMode`.
- Clients must not finalize votes directly; they only send RPC intent through `AEMRPlayerController`.
- Existing winner-selection algorithm and tie behavior must remain unchanged.
- Existing fallback (full-duration timer expiry) must remain functional if Start is never pressed.
- Mid-vote joins must be included in readiness gating before Start can succeed.
- Mid-vote leaves must be reflected in readiness gating without requiring timer acceleration.

### Edge Cases
- New player joins while all existing players had voted: Start button re-disables until the new player votes.
- Player leaves during active vote: readiness recalculates and may immediately enable Start if remaining players already voted.
- Player disconnects and reconnects with the same stable identity: old vote key is cleared on logout, so reconnect requires an explicit new vote.
- Start clicked when vote inactive / wrong stage / missing GameMode: ignored safely.
- Start clicked simultaneously by multiple players: only first valid request finalizes; later requests hit inactive-vote guard.
- No votes submitted before timer expiry: existing no-vote winner resolution remains unchanged.

### Acceptance Criteria (Technical)
- Timer no longer shortens when all players have voted.
- `FEMRHubUpgradeVoteState` replicates required/submitted voters and readiness flag correctly to all clients.
- Start button stays disabled until `bAllConnectedPlayersVoted` is true and `bVoteActive` is true.
- Any player can press Start when enabled and the server finalizes vote immediately via existing expiry path.
- Join/leave events during active vote update readiness state without ending vote.

## Assumptions
- [x] Existing vote state replication path (`SetHubUpgradeVoteState` + `OnRep_HubUpgradeVoteState`) is sufficient for additional readiness fields.
- [x] `RunGS->PlayerArray` is the authoritative connected-player source used for mid-vote join/leave inclusion.
- [x] Reusing `HandleHubUpgradeVoteTimerExpired()` for Start-button finalization preserves winner/travel behavior without duplicating logic.
- [x] Clearing exiting voter keys in `Logout` is compile-safe and prevents stale vote carry-over on reconnect.
- [ ] Hub upgrade vote widget Blueprint can add a `CommonButton_Start` binding without layout regressions on all supported aspect ratios.

## Rejected Approaches

### Approach: Keep timer-halving and also add Start button
**Tried**: Considered preserving `TryAccelerateHubUpgradeVoteTimerIfAllConnectedPlayersVoted()` and layering Start on top.  
**Failed because**: Conflicts directly with the requirement to remove time-halving behavior and creates two competing “early end” mechanisms.  
**Lesson**: Use one explicit mechanism: manual Start after all voters are ready.

### Approach: Let clients derive readiness locally from vote counts only
**Tried**: Considered no replicated readiness fields and computing Start-enabled state purely in widget logic.  
**Failed because**: Client-local derivation can drift from server voter-key rules and join/leave timing; high risk of UI desync.  
**Lesson**: Replicate server-computed readiness metadata in vote state.

### Approach: Auto-finalize immediately when all players voted
**Tried**: Considered replacing timer-halving with automatic instant finalize.  
**Failed because**: Removes player agency and does not satisfy “any player can click Start” UX requirement.  
**Lesson**: Keep timer fallback and require explicit Start click.

### Approach: Keep stale `VoteIndexByVoterId` entries after disconnect
**Tried**: Considered leaving voter-map entries untouched on `Logout`.  
**Failed because**: Reconnect with same stable identity can be incorrectly treated as already voted.  
**Lesson**: Remove exiting voter key on logout before readiness recompute.

## Prototype Validation

### Round 1
**Tested**: Compile-backed prototype across `EMRNightShiftGameState`, `EMRHubGameMode`, `EMRPlayerController`, and `EMRCommonHubUpgradeVoteWidget` adding readiness fields, early-start RPC path, and start-button enablement wiring.  
**Worked**: Targeted Rider build succeeded for all touched files; cross-file API seams compile with existing Hub vote flow.  
**Failed**: No runtime playtest performed during architecture pass; only compile-level validation done.  
**Wrong Assumptions**: None discovered during compile validation.  
**Spec Changes**: Locked the design to server-computed replicated readiness fields and explicit early-finalize request path; removed timer-halving from technical plan.

### Round 2
**Tested**: Focused compile-backed prototype in `EMRHubGameMode` validating stale-voter-key cleanup on `Logout` to support join/leave correctness with reconnect scenarios.  
**Worked**: Targeted Rider build succeeded; removing exiting voter key is compile-safe in existing logout flow.  
**Failed**: No runtime net-session reconnection test executed in this phase.  
**Wrong Assumptions**: The initial draft implicitly assumed stale voter keys were harmless; reconnect identity reuse shows a correctness risk.  
**Spec Changes**: Added explicit disconnect key cleanup and reconnect edge-case handling to implementation plan/constraints.

## Changelog
- **v0.1 (Architect Pass 1)**: Added full Technical Specs, assumptions, rejected approaches, and Round 1 prototype validation for Start-button vote finalize flow.
- **v0.2 (Architect Pass 2)**: Refined join/leave robustness with logout voter-key cleanup, updated edge cases/assumptions, and added Round 2 prototype validation.
