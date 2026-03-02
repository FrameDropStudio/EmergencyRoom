# Feature: fix-bed-upgrade

## Status: APPROVED

## Requirements

### Problem
In some multiplayer runs, treatment-bed upgrade visibility desyncs: a bed can be functionally active (patients route to it) while still invisible for some players. This is a treatment-bed-specific issue; other upgrade-gated actors are already behaving correctly.

### What the Player Can Do
- Players can continue unlocking treatment beds through Hub upgrades as before.
- When a treatment bed is unlocked, all players in the match see that same bed as visible and usable.
- When a treatment bed is still locked, all players see it hidden and unavailable.
- Players never observe a patient using a bed that is invisible on their client.
- This consistency holds across Hub -> NightShift transitions and normal multiplayer timing (host/client, late replication timing).

### Acceptance Criteria
- In host+client sessions, unlocked treatment beds are visible on both host and client at NightShift start.
- In host+client sessions, locked treatment beds are hidden on both host and client.
- No case occurs where patient routing/assignment targets a bed hidden on any connected client.
- Behavior remains stable across repeated Hub -> NightShift transitions in the same run.
- Late-joining/recently connected clients receive the correct current treatment-bed enabled/disabled visual state.
- Existing behavior for coffee/snack/magic-box upgrades remains unchanged.

### Out of Scope
- Any changes to coffee/snack/magic-box upgrade behavior.
- Hub voting rule changes.
- New treatment-bed content/map placement changes.
- Non-bed gameplay refactors unrelated to this visibility/state-sync bug.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - Bed upgrade-gating fields and replicated enabled flag.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Bed BeginPlay, OnRep, runtime visibility/collision application, and treatment-subsystem registration logic.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Authoritative pass applying run upgrades to treatment beds at NightShift start.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Where winning treatment-bed upgrade stacks are applied before travel.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated active run-upgrade stacks API.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Authoritative mutation + replication of run-upgrade stacks.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - Cross-travel cache/apply for active upgrade stacks.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Bed registration and patient assignment flow that explains “bed works even when invisible.”
- `Source/LOD/Private/Interaction/EMRCoffeeMachineActor.cpp` - Existing upgrade-gated actor pattern with explicit runtime-state reapply behavior useful as reference.
- `specs/adding-new-upgrade.md` - Original intended treatment-bed behavior (locked beds hidden, unlocked beds normal).

### Existing Patterns
- Hub and NightShift gameplay state is server-authoritative, with upgrade stacks replicated via NightShift GameState.
- NightShift GameMode performs an authoritative “apply upgrades to actors” pass during startup.
- Upgrade-gated actors rely on a replicated boolean + OnRep/runtime apply function for visual/collision state.
- Treatment assignment is driven by subsystem registration, not by render visibility.

### Terminology
- `Run upgrade stack` - Number of times an upgrade has been selected in the current run.
- `Upgrade-controlled bed` - Treatment bed using `RequiredUpgradeTag`/`RequiredUpgradeStackCount`.
- `Enabled by upgrade` - Runtime state determining bed visibility, collision, and subsystem registration.
- `Hub -> NightShift travel` - Seamless transition where run progression state is cached/applied.
- `Authority` - Server-side source of truth for gameplay state mutation.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Fix client/server initialization of upgrade-gated bed visibility so clients never locally override replicated upgrade state.

### Data Structures
```cpp
// Source/LOD/Private/Interaction/EMRTreatmentBed.cpp
// Core behavioral change: do not locally override replicated bool on clients.
void AEMRTreatmentBed::BeginPlay()
{
    Super::BeginPlay();

    const bool bUsesUpgradeGate = RequiredUpgradeTag.IsValid();
    if (HasAuthority())
    {
        TreatmentSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRTreatmentSubsystem>() : nullptr;

        if (bUsesUpgradeGate)
        {
            const AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr;
            const int32 CurrentUpgradeStackCount = RunGS ? RunGS->GetActiveRunUpgradeStackCount(RequiredUpgradeTag) : 0;
            bTreatmentBedEnabledByUpgrade = CurrentUpgradeStackCount >= GetRequiredUpgradeStackCount();
        }
        else
        {
            bTreatmentBedEnabledByUpgrade = true;
        }
        
        if (bTreatmentBedEnabledByUpgrade)
        {
            RegisterWithTreatmentSubsystemIfNeeded();
        }
        // ...existing authority-only setup remains
    }

    // Intentionally no client-side override when !HasAuthority().
    ApplyTreatmentBedEnabledState();
}
```

### Implementation Steps
1. In `AEMRTreatmentBed::BeginPlay`, remove the client-side `bTreatmentBedEnabledByUpgrade = false` branch for upgrade-controlled beds.
2. Keep existing authority initialization logic for `bTreatmentBedEnabledByUpgrade` and subsystem registration unchanged to avoid unnecessary behavioral drift.
3. Keep `ApplyTreatmentBedEnabledState()` invocation after initialization so runtime visuals/collision are immediately consistent with each instance's current state.
4. Do not modify coffee/snack/magic-box upgrade actors; treatment-bed fix stays isolated.
5. Validate by compiling touched file(s), then run multiplayer host+client verification in PIE/listen-server flow.

### WorldEvents
- `AEMRHubGameMode::ApplyWinningUpgradeAndStartNightShift()` remains the authoritative mutation point for treatment-bed upgrade stacks (`AddActiveRunUpgradeStack`).
- `UEMRRunProgressionSubsystem::CacheFromGameState()/ApplyToGameState()` remains the cross-travel boundary for restoring stack state.
- `AEMRNightShiftGameMode::ApplyRunUpgradesToNightShiftActors()` remains the authoritative per-map world-actor upgrade application pass.
- `AEMRTreatmentBed::SetTreatmentBedEnabledByUpgrade()` remains the authoritative per-bed state mutation (visibility/collision/registration).
- `AEMRTreatmentBed::OnRep_TreatmentBedEnabledByUpgrade()` remains the client-side runtime-state application callback.
- Fix scope: prevent extra client-side local mutation before/without replicated state update.

### Critical Constraints
- Clients must not directly overwrite `bTreatmentBedEnabledByUpgrade`; server remains source of truth.
- Bed registration with `UEMRTreatmentSubsystem` must remain authority-only.
- Locked beds must remain hidden and non-assignable; unlocked beds must remain visible/assignable.
- No functional regression to non-bed upgrade actors.
- No new replicated fields or protocol changes unless required by blocker during implementation.

### Edge Cases
- Bed should be unlocked at map start and server value remains default `true`: clients must still display bed correctly (no local forced hide).
- Bed should be locked at map start: client may briefly use default state before replication, but final state must converge to locked and non-assignable.
- `RunGS` unavailable at bed `BeginPlay`: authoritative `NightShiftGameMode::ApplyRunUpgradesToNightShiftActors()` still corrects to final expected state.
- Late-join client: receives and applies final bed enabled state without special per-client code paths.
- Mixed map content with both ungated and gated beds: ungated beds remain always enabled.

### Acceptance Criteria
- No host/client desync where patient pathing uses a bed invisible on client.
- Treatment-bed visibility state is consistent for all players at NightShift start and after replication settles.
- Existing bed assignment behavior in treatment subsystem remains unchanged for enabled beds.
- Locked beds are never registered for assignment when disabled.
- Coffee/snack/magic-box upgrade behavior is unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] The intermittent invisible-bed symptom is caused by client-side mutation of replicated `bTreatmentBedEnabledByUpgrade` in `AEMRTreatmentBed::BeginPlay`.
- [x] Minimal patching (remove only the client forced-false branch) compiles cleanly and is sufficient to prevent local state divergence.
- [x] Existing `OnRep_TreatmentBedEnabledByUpgrade` + `ApplyTreatmentBedEnabledState()` is sufficient to drive client visuals once local override is removed.
- [ ] Runtime multiplayer validation in PIE/listen-server is still required to confirm no visual flicker/regression on locked beds.
- [ ] No hidden Blueprint overrides re-introduce client-side forced visibility state.

## Rejected Approaches

### Approach: Keep client override and rely on server `ForceNetUpdate()`
**Tried**: Evaluated forcing extra net updates from `SetTreatmentBedEnabledByUpgrade` no-op path.
**Failed because**: If authoritative value stays default `true`, extra net update does not guarantee a corrective property delta when client has locally diverged.
**Lesson**: Prevent local client divergence instead of trying to out-replicate it.

### Approach: Add new replicated sync fields/timers for treatment-bed visibility
**Tried**: Considered adding additional replication state or delayed resync timer.
**Failed because**: Adds complexity for a bug caused by a local BeginPlay override; violates simplicity for a bed-specific fix.
**Lesson**: Remove incorrect local mutation first; keep network surface minimal.

### Approach: Bed actor subscribes directly to GameState upgrade-change delegates on clients
**Tried**: Considered runtime client-side recomputation from replicated stack maps.
**Failed because**: Duplicates server gating logic on clients and increases coupling to GameState timing.
**Lesson**: Bed should consume replicated authoritative bool, not independently recompute upgrade policy.

### Approach: Refactor BeginPlay to always route through SetTreatmentBedEnabledByUpgrade for initial server state
**Tried**: Prototyped replacing direct initialization with `SetTreatmentBedEnabledByUpgrade(bShouldEnableBed)` in `BeginPlay`.
**Failed because**: While compile-safe, it is a larger behavioral change than needed for this bug.
**Lesson**: Prefer the smallest treatment-bed-specific fix first (remove client forced-false override only).

## Prototype Validation

### Round 1
**Tested**: Temporary real-code prototype in `AEMRTreatmentBed::BeginPlay` removing client forced-hide branch and routing initial authority decision through `SetTreatmentBedEnabledByUpgrade(...)`.
**Worked**: Targeted Rider build for `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` succeeded.
**Failed**: Multiplayer runtime behavior not executed in architect phase (compile-only validation).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Confirmed bed-only fix feasibility without protocol/data changes.

### Round 2
**Tested**: Temporary minimal real-code prototype removing only the client `bTreatmentBedEnabledByUpgrade = false` branch in `BeginPlay` (keeping server path unchanged).
**Worked**: Targeted Rider build for `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` succeeded.
**Failed**: Multiplayer runtime behavior not executed in architect phase (compile-only validation).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Finalized minimal low-risk implementation strategy to only remove the client-side forced override.

## Changelog

### v0.2 - Architect Pass 1 (2026-03-02)
- Added full Technical Specs for treatment-bed-only replication/visibility desync fix.
- Added assumptions and rejected alternatives focused on preserving server authority and minimal coupling.
- Added Prototype Validation Round 1 from compile-backed prototype and reverted prototype edits after validation.
- Noted `specs/README.md` is missing in repository; template follows existing local spec conventions.

### v0.3 - Architect Pass 2 (2026-03-02)
- Re-ran a fresh prototype pass with an even smaller patch (remove client forced-false only).
- Confirmed compile success for minimal approach and refined implementation steps toward lower regression risk.
- Added Prototype Validation Round 2 and updated rejected-approach rationale.
