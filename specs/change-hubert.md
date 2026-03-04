# Feature: Change Hubert

## Status: APPROVED

## Requirements

### Problem
During NightShift escape enforcement, the current "throw" feels fake because the player is carried and then instantly teleported back inside. This breaks the sense that Hubert physically throws the escaping player.

### What the Player Can Do
When a player exits the hospital during NightShift and Hubert catches them:
- Hubert still chases, grabs, and carries the player.
- At throw release, the player detaches from Hubert and is physically launched in ragdoll.
- Throw direction is driven toward the existing inside anchor location configured in HubertDirector.
- After landing detection based on a low-velocity window, the player exits ragdoll and regains normal control after a short delay.
- The short post-landing recovery delay is editable on HubertDirector.
- If the physical throw does not safely return the player inside, teleport-to-inside remains as fallback.

### Acceptance Criteria
- Throw release no longer appears as an immediate snap teleport in normal cases.
- The escaper detaches from Hubert at throw release and travels via physics/ragdoll motion.
- Throw trajectory is aligned with the inside anchor direction.
- Escape penalty behavior remains unchanged from current implementation.
- Landing completion uses a low-velocity window before recovery countdown starts.
- Recovery countdown duration is configurable via an editable HubertDirector variable.
- The player returns from ragdoll to normal movement/control after landing + configured delay.
- Teleport fallback still works when physical throw cannot complete correctly.
- Multiplayer clients observe consistent throw and recovery outcomes.
- Escape handling remains serialized (one active escaper at a time).

### Out of Scope
- Reworking Hubert patrol/chase/carry design.
- Adding new UI/VFX/audio systems.
- Changing economy penalty values or policy.
- Changing hospital exit detection rules.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRHubertDirector.cpp` - Escape state machine; current throw completion path detaches, teleports via inside anchor, restores overrides, and applies penalty.
- `Source/LOD/Public/Framework/EMRHubertDirector.h` - Escape tunables/anchors (`ReturnInsideAnchor`, ragdoll carry settings) and the place to add editable throw/recovery tuning.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Server-side player exit overlap signal that feeds Hubert enforcement.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Starts/stops Hubert runtime and resolves director ownership.
- `Source/LOD/Private/Characters/NPC/EMRHubertCharacter.cpp` - Replicated Hubert state changes.
- `Source/LOD/Private/Characters/NPC/EMRHubertAnimInstance.cpp` - Animation-state mapping for throw phase.

### Existing Patterns
- Server-authoritative enforcement in `AEMRHubertDirector`.
- Escaper queue ensures single active target.
- Carry phase already applies ragdoll-like physics blend on escaper mesh.
- Current throw completion runs `ExecuteEscaperEnforcement`, which teleports to `ReturnInsideAnchor`.
- Penalty is applied through team ASC/economy effect in enforcement path.
- Graceful fallback behavior is preferred when config/anchors are missing.

### Terminology
- `Escaper`: player who exits hospital bounds during NightShift.
- `ThrowEscaper`: Hubert throw state.
- `ThrowEscaperAnchor`: position Hubert carries escaper to before throw.
- `ReturnInsideAnchor`: inside destination used for throw direction and fallback teleport.
- `Low-velocity window`: condition used to consider ragdoll landing stable enough to start recovery delay.
- `Teleport fallback`: safety path when throw flow cannot finish correctly.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRHubertDirector.h`
- `Source/LOD/Private/Framework/EMRHubertDirector.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRHubertDirector.h
private:
    void UpdateReturnEscaperState();

    bool BeginEscaperPhysicalThrow(AEMRPlayerCharacter* Escaper);
    bool IsEscaperVelocityBelowThreshold(const AEMRPlayerCharacter* Escaper) const;
    void FinalizeEscaperPhysicalThrow(AEMRPlayerCharacter* Escaper, bool bTeleportFallback);
    void ResetEscaperPhysicalThrowRuntime();

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowImpulseStrength = 1400.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape")
    float ThrowUpwardImpulse = 220.0f;

    // New: throw-specific ragdoll root to avoid carry-only partial ragdoll behavior.
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape")
    FName ThrowRagdollStartBone = TEXT("pelvis");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowLowVelocityThreshold = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowLowVelocityWindowSeconds = 0.2f;

    // New: prevent immediate settle checks right after launch.
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowMinFlightTimeBeforeSettleSeconds = 0.2f;

    // New: launch quality gate; fallback when throw impulse does not create motion.
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowMinLaunchSpeed = 120.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowRecoveryDelaySeconds = 0.45f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowFallbackTimeoutSeconds = 2.5f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Hubert|Escape", meta = (ClampMin = "0.0"))
    float ThrowSuccessDistanceFromReturnAnchor = 900.0f;

    double EscaperThrowStartTimestampSeconds = 0.0;
    double EscaperLowVelocityWindowStartTimestampSeconds = 0.0;
    double EscaperSettledTimestampSeconds = 0.0;

    // New: rate-limit verbose throw diagnostics.
    double EscaperNextThrowDebugLogTimestampSeconds = 0.0;
```

```cpp
// Source/LOD/Private/Framework/EMRHubertDirector.cpp
void AEMRHubertDirector::UpdateThrowEscaperState()
{
    // Wait for throw animation window
    // Try to launch escaper physically toward ReturnInsideAnchor
    // Require measurable launch speed; otherwise treat as throw failure and fallback
    // Apply existing penalty once launch starts
    // Transition to ReturnEscaper monitoring state
    // If launch cannot start, run fallback enforcement (existing teleport path)
}

void AEMRHubertDirector::UpdateReturnEscaperState()
{
    // Enforce minimum flight time before settle checks
    // Monitor ragdoll velocity against low-velocity threshold/window
    // After stable low-velocity + configurable delay, recover movement/control
    // Validate result distance to ReturnInsideAnchor; teleport fallback when outside tolerance
    // Emit concise debug logs for launch speed, settle-window start/reset, settle confirmation, finalize reason
    // Keep queue serialization: only finalize one escaper before chasing the next
}
```

### Implementation Steps
1. Extend `AEMRHubertDirector` header with throw tuning UPROPERTY fields under `EMR|Hubert|Escape` and transient runtime timestamps for post-throw monitoring/debug.
2. Add helper methods in `EMRHubertDirector` to:
- start physical throw (`BeginEscaperPhysicalThrow`),
- sample ragdoll velocity (`IsEscaperVelocityBelowThreshold`),
- finalize throw outcome with optional teleport fallback (`FinalizeEscaperPhysicalThrow`),
- clear throw runtime timestamps (`ResetEscaperPhysicalThrowRuntime`).
3. Refactor state machine behavior:
- Keep `ThrowEscaper` as the animation gate.
- At throw completion, launch escaper physically toward `ReturnInsideAnchor`.
- Transition to `ReturnEscaper` as a tick-driven monitoring state (no immediate teleport in `EnterState`).
4. In `BeginEscaperPhysicalThrow`, use a throw-specific ragdoll start bone (default `pelvis`) and full throw blend for release, not the carry partial ragdoll setup.
5. Add launch quality verification:
- Sample immediate post-impulse velocity.
- If below configurable minimum launch speed, treat throw as failed and use fallback path.
6. Implement `UpdateReturnEscaperState`:
- Require configurable minimum flight time before settle checks.
- Start a low-velocity timer when ragdoll speed is below threshold.
- Mark landing as stable once low-velocity window is satisfied.
- Start configurable post-landing recovery delay.
- Recover control by restoring carry overrides + walking movement.
- Validate spatial success against `ReturnInsideAnchor`; teleport fallback if outside tolerance.
- Force fallback if timeout elapses before successful settle/recover.
7. Add detailed throw diagnostics (launch speed, settle-window transitions, settle confirmation, fallback reason) with log throttling to avoid spam.
8. Keep existing economy behavior unchanged by applying `ApplyEscapeRevenuePenalty` exactly once per escaper enforcement event.
9. Preserve existing queue serialization (`ActiveEscaper` + `PendingEscaperQueue`) so the next chase starts only after finalize path completes.
10. Keep current audio behavior for escape outcome (voice line from existing enforcement/finalization path).

### WorldEvents
- **Publisher**: `AEMRHospitalExit::PlayerExitOverlapDelegate` (server, game thread).
- **Subscriber**: `AEMRHubertDirector::HandleHospitalExitOverlap` -> `NotifyPlayerExitedHospital` (server-only authority logic).
- **State mutation side**: `AEMRHubertDirector` server state machine mutates escaper handling state only on authority.
- **Replication side**: `AEMRHubertCharacter::HubertState` remains replicated; clients observe throw/return states through existing replicated animation state.
- **Economy side**: existing Team ASC penalty application remains unchanged (no new message channel introduced).

### Critical Constraints
- All enforcement and throw-resolution logic must stay server-authoritative (`HasAuthority()` path only).
- Must not break one-escaper-at-a-time processing.
- Must keep teleport as fallback (missing anchor/mesh, timeout, out-of-bounds throw result).
- Must preserve existing penalty amount/application system.
- New editor-exposed tuning variables must remain under `EMR|Hubert|Escape`.
- No gameplay authority logic in UI/Blueprint widgets; keep in `AEMRHubertDirector`/GameMode-owned flow.

### Edge Cases
- `ReturnInsideAnchor` missing: skip physical throw and use existing fallback teleport enforcement path.
- Escaper mesh or ragdoll bone resolution fails: fallback teleport path.
- Throw direction cannot normalize (zero vector): fallback teleport path.
- Immediate post-impulse launch speed too low: treat as failed throw and fallback.
- Ragdoll never settles (velocity jitter): timeout -> teleport fallback.
- Ragdoll settles but player remains outside allowed inside-anchor distance: teleport fallback.
- Escaper becomes invalid/destroyed during return monitoring: cleanup runtime throw state and resume patrol/chase queue handling safely.
- NightShift finish starts while ReturnEscaper logic active: existing runtime pause/stop flow must still safely restore overrides on shutdown.

### Acceptance Criteria
- Physical throw replaces immediate teleport in normal success path.
- Throw impulse direction targets `ReturnInsideAnchor` location.
- Throw release uses throw-specific ragdoll setup (full throw behavior) rather than carry-only partial ragdoll behavior.
- Landing detection uses low-velocity window, then configurable recovery delay.
- Settle detection does not start before a minimum flight-time window.
- Player exits ragdoll and regains movement/control after successful settle.
- Teleport fallback still executes under failure conditions.
- Escape penalty behavior stays identical in effect and frequency.
- Multiplayer clients see consistent replicated state progression.

## Assumptions
- [x] `USkeletalMeshComponent::AddImpulse` and `GetPhysicsLinearVelocity` are usable for escaper ragdoll control in `AEMRHubertDirector`.
- [x] Converting `ReturnEscaper` from immediate enforcement to tick-driven monitoring compiles cleanly with current state machine layout.
- [ ] Existing carry ragdoll mesh/bone resolution is reusable for visible throw-phase displacement.
- [x] A throw-specific ragdoll start bone (prototype used pelvis-first selection) is technically feasible.
- [x] Minimum launch-speed guard and minimum-flight-time settle gate are technically feasible.
- [ ] Low-velocity threshold/window defaults will need in-editor tuning per map/physics setup.
- [ ] `ReturnInsideAnchor` placements in all NightShift maps are suitable as throw targets.
- [ ] Existing restore path (`RestoreEscaperGrabCarryOverrides` + `MOVE_Walking`) is sufficient for all player cosmetic/animation configurations after full ragdoll throw.

## Rejected Approaches

### Approach: Keep teleport and only improve throw animation timing
**Tried**: Considered delaying teleport to end of animation without physics launch.
**Failed because**: Still produces visible snap and does not satisfy the physical throw requirement.
**Lesson**: A true physics impulse + ragdoll trajectory is required.

### Approach: Use `LaunchCharacter` instead of ragdoll impulse
**Tried**: Considered launching the character capsule with movement component APIs.
**Failed because**: Requirement explicitly wants throw while player is ragdoll; capsule launch does not produce the same physical body reaction.
**Lesson**: Throw must be driven through skeletal ragdoll physics, not only movement component velocity.

### Approach: Reuse carry ragdoll setup (`spine_01`, partial blend) for throw
**Tried**: Implemented throw launch using the same carry ragdoll-resolved bone/flow and validated compile with successful throw-path logs.
**Failed because**: Runtime behavior can still look like no throw (insufficient visible displacement) even when impulse path executes.
**Lesson**: Throw needs throw-specific ragdoll configuration (pelvis/full release behavior) and launch-quality diagnostics, not carry defaults.

### Approach: Remove teleport fallback entirely
**Tried**: Considered pure physics-only return path.
**Failed because**: Unbounded physics outcomes can leave players outside intended space and break enforcement reliability.
**Lesson**: Teleport fallback is mandatory for robustness.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype functions in `EMRHubertDirector` that compute impulse toward `ReturnInsideAnchor` and sample ragdoll velocity via `GetPhysicsLinearVelocity`.
**Worked**: Rider inspections reported no code problems; targeted Rider rebuild succeeded for `EMRHubertDirector.h/.cpp`.
**Failed**: None in compile-time validation.
**Wrong Assumptions**: None discovered in this round.
**Spec Changes**: Confirmed feasibility of anchor-directed impulse and low-velocity sampling; added these as concrete technical spec primitives.

### Round 2
**Tested**: Temporary refactor prototype that changed `ThrowEscaper` completion to physical launch + `ReturnEscaper` monitoring state with timeout and fallback finalization.
**Worked**: Prototype compiled cleanly; state-machine extension points (`UpdateReturnEscaperState`, finalize/reset helpers, new runtime timers) integrated without structural conflicts.
**Failed**: Runtime physics tuning was not validated in-editor during architect phase.
**Wrong Assumptions**: None at compile-time; runtime tuning remains assumption-bound.
**Spec Changes**: Locked architecture to asynchronous `ReturnEscaper` monitoring with low-velocity window and configurable post-landing recovery delay, plus mandatory timeout/distance fallback.

### Round 3
**Tested**: Temporary prototype using pelvis-prioritized throw ragdoll selection + launch velocity logging + settle-window transition logs.
**Worked**: Compile/build validation passed; added diagnostics are straightforward to integrate without architecture changes.
**Failed**: Runtime behavior still not directly validated in this architect pass (requires in-editor run with new diagnostics).
**Wrong Assumptions**: Prior assumption that carry ragdoll defaults were sufficient for visible throw remains unverified and is now treated as likely invalid.
**Spec Changes**: Added requirement for throw-specific ragdoll configuration and richer throw diagnostics.

### Round 4
**Tested**: Temporary prototype for launch-quality gate (minimum post-impulse speed) and minimum-flight-time gate before settle detection.
**Worked**: Compile/build validation passed; gating logic is implementable in current `ReturnEscaper` flow.
**Failed**: Runtime values need tuning and validation in map context.
**Wrong Assumptions**: None new at compile-time.
**Spec Changes**: Added `ThrowMinLaunchSpeed` and `ThrowMinFlightTimeBeforeSettleSeconds` as recommended configurable controls.

## User Feedback
- Current in-game behavior: Hubert reaches throw anchor, waits, then player is simply put back on feet and Hubert leaves; no visible physical throw.
- Provided runtime logs show `BeginEscaperPhysicalThrow` executes and logs a non-zero impulse, then transitions to `ReturnEscaper`.
- Request: keep improving throw diagnostics around launch/velocity/settle path because current logs are not enough to explain why no visible throw occurs.

## Blocker (Resolved by Updated Technical Specs)
- **What was being attempted**: Replace throw teleport with visible ragdoll launch toward inside anchor, followed by low-velocity settle recovery.
- **What went wrong**: Despite launch path executing, in-game outcome indicates little/no visible throw displacement before recovery.
- **Likely spec gap**: Specs did not enforce full-body ragdoll simulation during throw release; existing carry ragdoll setup can remain partial and may absorb impulse without clear actor displacement.
- **Assumption invalidated**: “Existing carry ragdoll setup is sufficient for throw-phase motion” appears invalid in runtime behavior and needs redesign + deeper diagnostics.

## Changelog
- `v0.1` - Added initial Technical Specs, assumptions, and Round 1 prototype findings (impulse + velocity API validation).
- `v0.2` - Refined state-machine design after Round 2 prototype; finalized return-monitoring flow, fallback rules, and implementation ordering.
- `v0.3` - Addressed runtime feedback by adding throw-specific ragdoll strategy, additional throw diagnostics, and updated assumptions/rejected approaches.
- `v0.4` - Added launch-quality and minimum-flight-time gating refinements after Round 4 prototype validation.




