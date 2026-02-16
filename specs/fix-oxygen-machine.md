# Feature: Fix oxygen machine

## Status: APPROVED

## Requirements

### Problem
When a player moves the oxygen machine, it can pass through objects that should block it. This breaks world rules and lets players place the machine in invalid positions.

### What the Player Can Do
The player can start/stop moving the oxygen machine with the current interaction flow.
While moving, the machine is constrained by blockers and slides along surfaces instead of clipping through them.
All players see smooth machine movement during multiplayer play.

### Acceptance Criteria
- The oxygen machine no longer goes through objects configured to block it.
- When movement is obstructed, the machine slides along blocking surfaces when possible.
- Movement appears smooth for the controlling player and observing clients during normal movement.
- Designers can configure blocking behavior in editor at both levels:
  - class defaults (Blueprint/class-level configuration)
  - per placed instance overrides
- There is no hardcoded "always block" object category; blocking is driven by editor configuration.
- Existing oxygen treatment interactions (machine move, mask handling, treatment flow) remain functional.

### Out of Scope
- Redesigning oxygen treatment gameplay rules or UI.
- Reworking unrelated machine systems.
- Adding new interaction modes beyond the current move toggle behavior.

### Open Questions (if any)
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Current move flow attaches machine to player, which likely bypasses desired collision blocking.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - Exposes oxygen machine movement API and editable machine properties.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_OxygenMachine.cpp` - Server-authoritative interaction entry point for oxygen machine move toggle.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Client move begin/end hooks and server exit path for oxygen movement lifecycle.

### Existing Patterns
- Machine interactions run server-authoritative through GAS gameplay events.
- Oxygen machine currently uses attachment-based following, unlike axis/offset server-driven movement in other machines.
- Client RPC hooks already exist for local movement-state synchronization.

### Terminology
- **Mover**: player currently controlling machine movement.
- **Oxygen move**: active movement window between begin/end callbacks.
- **Blocking configuration**: editor-defined rules for what blocks oxygen machine movement.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Movement")
FVector MoveFollowOffset = FVector(85.0f, 45.0f, 0.0f);

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Movement", meta = (ClampMin = "0.0"))
float MoveFollowCatchupSpeed = 14.0f;

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Movement", meta = (ClampMin = "0.0"))
float MoveMaxStepPerSecond = 350.0f;

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Movement", meta = (ClampMin = "0.0"))
float MoveSlideFriction = 0.0f;

UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Movement|Collision")
FName MoveCollisionProfileOverride = NAME_None;

UPROPERTY(Transient)
FVector CachedMoverRelativeOffset = FVector::ZeroVector;

UPROPERTY(Transient)
TWeakObjectPtr<AEMRPlayerCharacter> LastIgnoredMover;

void TickMoverFollow(float DeltaSeconds);
FVector ComputeMoverFollowTarget(const AEMRPlayerCharacter* Player) const;
void ApplySweepMoveWithSlide(const FVector& DesiredDelta);
void SetMoverCollisionIgnore(AEMRPlayerCharacter* Player, bool bIgnore);
```

### Implementation Steps
1. Keep interaction entry point unchanged (`EMRGameplayAbility_OxygenMachine` still calls `ToggleMove` on server).
2. Replace oxygen machine mover-follow implementation from actor attachment to sweep-based movement:
   - stop attaching machine actor to player for movement.
   - cache mover-relative offset when movement starts.
   - update machine position each tick via sweep move on root primitive.
3. Implement sliding on collision:
   - perform first swept movement with desired delta.
   - if blocking hit occurs, move along projected remaining delta (`VectorPlaneProject`) for surface slide.
4. Preserve server authority:
   - server tick drives authoritative machine transform while moving.
   - keep `SetReplicateMovement(true)`.
5. Resolve controlling-client jitter by removing local machine prediction:
   - do not run `TickMoverFollow` on non-authority path.
   - controlling client observes authoritative server transform updates only.
6. Improve replicated movement smoothness for all clients:
   - increase actor `NetUpdateFrequency` / `MinNetUpdateFrequency` for oxygen machine movement.
   - call `ForceNetUpdate()` while machine is actively moving so updates are not starved by network throttling.
7. Editor-driven collision/blocking configuration:
   - stop hardcoding movement collision responses to ignore-all in constructor.
   - support optional `MoveCollisionProfileOverride` (class defaults or instance override).
   - if override is `None`, use mesh collision settings configured in BP/instance details.
8. Manage mover self-collision safely:
   - ignore mover actor while machine is in move mode.
   - clear ignore when move ends or mover changes/invalidates.
9. Keep existing oxygen treatment/mask state flow unchanged.

### WorldEvents
- No new Gameplay Tags or Gameplay Events are introduced.
- Existing event path is unchanged:
  - Player interaction -> `EMR.Abilities.Machine.Oxygen` gameplay event.
  - Ability executes on server and calls `ToggleMove`.
- Machine position mutation remains server-authoritative actor transform replication.
- No UI-originated authoritative gameplay mutation is added.

### Critical Constraints
- Authoritative movement state remains server-side (`HasAuthority()` checks preserved).
- Clients do not become authoritative for machine transform.
- Collision blocking behavior must be designer-configurable in editor (class defaults and per-instance).
- No hardcoded always-block channel list in movement code.
- Existing move start/stop UX and cancel behavior must remain intact.
- Existing oxygen mask/treatment logic must not regress.
- Any new editor-exposed property remains under `EMR` category.

### Edge Cases
- `CurrentMover` invalidated mid-move: machine stops move safely and restores mover state.
- Missing/invalid root primitive collision component: movement update exits safely.
- Very large desync delta between machine and mover: per-tick move clamp prevents teleport-like snaps.
- Machine blocked in narrow geometry: sweep+slide falls back to partial/no movement without tunneling.
- Collision profile override unset (`None`): machine uses configured mesh collision responses.
- Collision profile override invalid name: fallback to current mesh responses and log warning.
- High latency clients: machine can visually trail slightly behind controlling client movement because local prediction is disabled.
- Network congestion: forcing net updates while moving increases bandwidth usage; scope is acceptable because oxygen machine count is low.

### Acceptance Criteria
- While moving oxygen machine, pushing into configured blockers never tunnels through them.
- Machine movement slides along blocking surfaces where slide vector is available.
- Movement start/stop interactions work exactly as before.
- Designers can change movement blockers in class defaults and per placed instance via editor collision configuration/profile override.
- Controlling player perceives responsive movement without major snapback in normal play.
- Remote clients observe stable movement without large positional popping in normal play.
- Oxygen mask usage and treatment completion behavior are unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] A swept `MoveComponent` plus projected remainder pass is feasible for oxygen machine slide behavior in current actor setup.
- [x] `IgnoreActorWhenMoving` can be used to prevent mover self-collision while in move mode.
- [x] Optional collision profile override (`SetCollisionProfileName`) compiles and allows class/instance tuning.
- [x] Removing local follow prediction for controlling client compiles and removes server/local transform conflict at code level.
- [x] Increasing net update frequency and forcing updates while moving compiles cleanly.
- [ ] Existing placed oxygen machine assets have collision geometry suited for swept movement without extra asset edits.
- [ ] Runtime smoothness is acceptable after prediction removal under real latency conditions.

## Rejected Approaches

### Approach: Keep actor attachment and only tweak collision responses
**Tried**: Preserved `AttachToActor` mover-follow and attempted to rely on blocked channels.  
**Failed because**: Attachment-based motion bypasses swept world collision for the machine during follow, so blocking channels alone cannot enforce no-tunneling behavior.  
**Lesson**: Movement must be driven by explicit swept motion, not transform attachment.

### Approach: Hardcode blocking channels in C++
**Tried**: Define fixed channels in code that always block oxygen machine movement.  
**Failed because**: Requirement explicitly demands designer control over blockers in editor with per-class and per-instance control.  
**Lesson**: Collision policy must stay data/editor driven.

### Approach: Physics-simulated towing with constraints
**Tried**: Considered simulating physics and constraining machine to mover.  
**Failed because**: Adds complexity and network instability risk for this feature scope.  
**Lesson**: Swept kinematic movement is simpler and better aligned with existing machine interaction patterns.

### Approach: Keep owner-client local follow prediction
**Tried**: Run `TickMoverFollow` on non-authority client while server also replicates authoritative transform.  
**Failed because**: Controlling client can see jitter from competing local simulation and replicated correction updates.  
**Lesson**: For this actor, stability beats local prediction; owner should use authoritative replicated motion.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `EMROxygenMachine` adding sweep-follow update, slide pass, and optional collision profile override wiring in BeginPlay.  
**Worked**: Rider MCP targeted build succeeded for `EMROxygenMachine.h/.cpp`; sweep-and-slide helper shape is compile-feasible.  
**Failed**: Runtime behavior (PIE/network) not executable in this environment; no empirical smoothness measurement.  
**Wrong Assumptions**: Initial prototype used fixed world-space follow offsets, which is less robust around player rotation and yielded weaker design than relative-offset following.  
**Spec Changes**: Switched to mover-relative offset caching for round 2 design.

### Round 2
**Tested**: Temporary prototype with cached mover-relative offset (`InverseTransformPositionNoScale`), tick follow on server/local-driver, sweep+slide, and mover ignore-collision helper.  
**Worked**: Rider MCP targeted build succeeded for `EMROxygenMachine.h/.cpp`; refined method signatures and integration points are compile-feasible.  
**Failed**: Runtime tuning values (catchup speed, step clamp, net update frequency) remain unvalidated until in-game test.  
**Wrong Assumptions**: None new; round 2 confirmed round 1 architectural direction with better offset model.  
**Spec Changes**: Finalized architecture around relative-offset sweep movement and explicit mover ignore handling.

### Round 3
**Tested**: Temporary prototype disabling non-authority `TickMoverFollow` (server-only movement authority/rendering path for machine).  
**Worked**: Rider MCP targeted build succeeded; compile path is valid and removes dual-simulation code path for controlling client.  
**Failed**: Runtime gameplay not testable in this environment.  
**Wrong Assumptions**: The previous assumption that owner-local prediction was necessary for acceptable feel is now considered risky for this actor.  
**Spec Changes**: Updated plan to remove owner-local prediction to eliminate jitter source.

### Round 4
**Tested**: Temporary prototype with server-only follow plus increased net update frequencies and per-tick `ForceNetUpdate()` while moving.  
**Worked**: Rider MCP targeted build succeeded; networking adjustments are compile-feasible and low-risk to integrate.  
**Failed**: Runtime bandwidth/latency tradeoff not measurable in this environment.  
**Wrong Assumptions**: None new.  
**Spec Changes**: Added explicit replication-frequency and forced-update steps for movement smoothness.

## User Feedback
- Functional collision fix works.
- Blocking behavior is good.
- Remaining issue: when a client controls the oxygen machine, machine movement is not smooth.

## Blocker
- **What was being done**: Implemented sweep-based collision movement with optional client local follow to improve perceived responsiveness.
- **What went wrong**: Local follow + replicated authoritative transforms can fight each other for the controlling client, producing visible jitter.
- **Resolution in updated specs**: Remove owner-client local follow and rely on server-authoritative movement with higher replication frequency + forced updates while moving.
- **Pending validation**: Runtime in-game smoothness under real latency.

## Changelog
- v0.1: Added initial Technical Specs from requirements, including sweep+slide movement, editor-configurable blocking, and round-1 prototype notes.
- v0.2: Refined movement architecture to mover-relative offset model, added mover ignore-collision handling, and added round-2 prototype notes.
- v0.3: Marked BLOCKED after runtime user feedback about controlling-client jitter.
- v0.4: Architect refinement for jitter mitigation: removed owner prediction strategy, added high-frequency authoritative replication strategy, and documented round-3/round-4 prototype validation.
- v0.3-note: `specs/README.md` is missing in this repository; format follows existing in-repo spec conventions.
