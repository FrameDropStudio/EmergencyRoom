# Feature: add-sound-effect-toilet

## Status: APPROVED

## Requirements

### Problem
Players currently get no audio feedback when a patient finishes using a toilet, so they cannot immediately tell whether the toilet stayed clean or became dirty without looking for visual state changes.

### What the Player Can Do
When a patient finishes a toilet visit:
- The player hears a "clean result" sound if the toilet remains clean.
- The player hears a different "dirty result" sound if the toilet becomes dirty.
- All connected players hear the same result sound event for that toilet outcome.

### Acceptance Criteria
- When a patient completes toilet use and the toilet is clean at completion, the clean-result sound plays once.
- When a patient completes toilet use and the toilet becomes dirty at completion, the dirty-result sound plays once.
- In multiplayer, host and all clients hear the same toilet result sound event (no client-specific mismatch).
- If a sound asset is not assigned, gameplay still proceeds without errors/crashes and without fallback sound.
- The feature does not require extra attenuation configuration variables beyond assigning the sound assets themselves.

### Out of Scope
- Changing toilet dirt chance/balance behavior.
- Adding sounds for toilet cleaning interactions.
- UI/VFX changes related to toilet state.
- New settings menus for toilet audio tuning.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - decides toilet outcome in `FinishToiletTrip` (clean vs dirty path), which is the key trigger point.
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h` - subsystem API where toilet trip lifecycle functions are declared.
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h` - replicated toilet slot actor likely to hold per-slot audio asset references.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - slot state replication and actor location context for in-world sound playback.
- `Source/LOD/Public/Data/EMRToiletConfig.h` - existing toilet tuning data asset (already drives trip/dirt logic).
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - reference for audio UPROPERTY style and multicast declaration.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - reference for NetMulticast + `PlaySoundAtLocation` pattern.
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h` - reference pattern for passing `USoundBase*` to multicast RPC.
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp` - concrete multiplayer-safe sound playback guard (`NM_DedicatedServer`, null checks).
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - existing global 2D multicast helper considered as an alternative path.

### Existing Patterns
- Authoritative gameplay outcome is decided server-side, then shared audiovisual effects are propagated via `NetMulticast` RPCs.
- World-positioned shared SFX commonly use `UGameplayStatics::PlaySoundAtLocation`.
- Audio RPC implementations consistently guard against dedicated server playback and null sound assets.
- Sound assets are typically exposed as `UPROPERTY(EditDefaultsOnly)` under an `EMR|...|Audio` category.

### Terminology
- "Toilet slot" = `AEMRToiletSlotActor` instance patients are assigned to.
- "Dirty toilet" = slot with `bIsDirty == true`, interactable for cleaner usage.
- "Toilet trip" = patient lifecycle managed by `UEMRToiletSubsystem` from assignment to `FinishToiletTrip`.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h`
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp`
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Environment/EMRToiletSlotActor.h
class USoundBase;

UCLASS()
class LOD_API AEMRToiletSlotActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    void PlayUseOutcomeSound(bool bBecameDirty);

private:
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet|Audio")
    TObjectPtr<USoundBase> ToiletUseCleanSound = nullptr;

    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet|Audio")
    TObjectPtr<USoundBase> ToiletUseDirtySound = nullptr;

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_PlayToiletUseOutcomeSound(bool bBecameDirty);
};
```

```cpp
// Source/LOD/Private/Environment/EMRToiletSlotActor.cpp
void AEMRToiletSlotActor::PlayUseOutcomeSound(bool bBecameDirty)
{
    if (!HasAuthority())
    {
        return;
    }

    Multicast_PlayToiletUseOutcomeSound(bBecameDirty);
}

void AEMRToiletSlotActor::Multicast_PlayToiletUseOutcomeSound_Implementation(bool bBecameDirty)
{
    if (GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    USoundBase* SoundToPlay = bBecameDirty ? ToiletUseDirtySound : ToiletUseCleanSound;
    if (!SoundToPlay)
    {
        return;
    }

    UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, GetActorLocation());
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp
void UEMRToiletSubsystem::FinishToiletTrip(AEMRToiletSlotActor* Slot)
{
    // ...existing logic...
    bool bBecameDirty = false;

    if (Config && !Slot->IsDirty())
    {
        const float Roll = FMath::FRand();
        const float Chance = Slot->GetCurrentDirtChance();
        if (Roll <= Chance)
        {
            Slot->SetDirty(true);
            bBecameDirty = true;
            // ...existing dirty bookkeeping...
        }
        else
        {
            Slot->SetCurrentDirtChance(Chance + Config->GetDirtChanceIncrement());
        }
    }

    // Play only for the two requested outcomes:
    // 1) this trip made slot dirty, or 2) slot ended clean.
    if (bBecameDirty || !Slot->IsDirty())
    {
        Slot->PlayUseOutcomeSound(bBecameDirty);
    }

    // ...existing logic...
}
```

### Implementation Steps
1. Add two editor-assigned sound references on `AEMRToiletSlotActor` (`ToiletUseCleanSound`, `ToiletUseDirtySound`) under category `EMR|Toilet|Audio`.
2. Add a server-entry helper on slot actor (`PlayUseOutcomeSound`) and a reliable NetMulticast RPC (`Multicast_PlayToiletUseOutcomeSound`).
3. Implement RPC playback with existing project audio guards:
   - no playback on dedicated server,
   - no playback when selected sound is null,
   - use `UGameplayStatics::PlaySoundAtLocation` at the toilet actor location.
4. In `UEMRToiletSubsystem::FinishToiletTrip`, track whether the current trip caused the dirt transition (`bBecameDirty`).
5. Trigger slot sound playback from server after dirt resolution:
   - dirty SFX when this trip makes the slot dirty,
   - clean SFX when slot ends clean.
6. Preserve all existing toilet trip and reputation logic unchanged.

### WorldEvents
- No new gameplay-authoritative state is introduced.
- No gameplay tags or GameplayMessage routes are added.
- Cross-system signal introduced:
  - Publisher: server-side `UEMRToiletSubsystem::FinishToiletTrip`.
  - Transport: `AEMRToiletSlotActor::Multicast_PlayToiletUseOutcomeSound` (reliable NetMulticast).
  - Consumer: all non-dedicated clients render the same world-space SFX at slot location.

### Critical Constraints
- Toilet outcome remains server-authoritative; clients must not decide clean/dirty outcomes.
- Audio for this feature must be global/shared across all players in-session.
- Sound assignment uses only two sound variables (clean/dirty); no extra attenuation/config variables are introduced.
- Missing sound assets must never block gameplay flow.
- Keep editor-exposed properties under `EMR` category hierarchy.

### Edge Cases
- If clean/dirty sound is unset, no sound plays and toilet flow continues.
- If the slot is already dirty before the patient uses it (unexpected but possible), no new "made dirty" sound is emitted unless this trip caused the transition.
- Dedicated server performs no audio playback while still executing authoritative trip logic.
- If slot/patient state is invalid in early-return paths already present, no new audio attempt is made.

### Acceptance Criteria
- Each toilet trip completion emits at most one result sound event.
- Dirty-result sound plays once when the dirt roll makes the slot dirty.
- Clean-result sound plays once when the slot ends clean.
- Host and all connected clients hear the same toilet result sound event.
- No crashes/log-spam or gameplay interruption occur when either sound asset is unassigned.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRToiletSlotActor` is replicated and suitable as the multicast owner for global toilet outcome SFX.
- [x] Reliable NetMulticast + `UGameplayStatics::PlaySoundAtLocation` matches existing project audio replication patterns.
- [x] `FinishToiletTrip` is the single authoritative point where final clean/dirty outcome is known.
- [ ] Toilet slots used in gameplay maps will have both new sound properties assigned by content setup.

## Rejected Approaches

### Approach: Use `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D`
**Tried**: Considered broadcasting a global UI-style sound from GameState.
**Failed because**: It is 2D/global and does not preserve toilet world position or attenuation behavior.
**Lesson**: Toilet completion feedback should be world-space playback from the slot actor.

### Approach: Put new sound references in `UEMRToiletConfig`
**Tried**: Considered config-data-asset storage for clean/dirty sounds.
**Failed because**: Requirement explicitly asks for only direct sound variables and no extra setup variables, and slot-local ownership keeps assignment simple.
**Lesson**: Keep audio references directly on the toilet slot actor.

### Approach: Add RPCs on `UEMRToiletSubsystem`
**Tried**: Considered driving multicast directly from the world subsystem.
**Failed because**: Network RPC patterns in this project are actor-based; slot actor already replicates and is the correct network owner for localized world SFX.
**Lesson**: Route network audio through replicated actors, not subsystem classes.

## Prototype Validation

### Round 1
**Tested**: Temporarily implemented slot-level clean/dirty sound properties, multicast playback RPC, and subsystem trigger in `FinishToiletTrip` with outcome tracking.  
**Worked**: Rider MCP targeted build succeeded for all touched files (`EMRToiletSlotActor.h/.cpp`, `EMRToiletSubsystem.cpp`).  
**Failed**: Runtime auditory validation in PIE/listen-server was not executed during architect pass.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Confirmed actor-owned multicast is compile-feasible and keeps outcome authority in subsystem while centralizing playback in slot actor.

### Round 2
**Tested**: Re-applied the same prototype from clean sources, rebuilt the same touched files, and reviewed outcome-branch wiring to ensure only clean-end or newly-dirty-end outcomes emit audio.  
**Worked**: Second targeted Rider MCP build succeeded again with no additional include/module changes required.  
**Failed**: Runtime multiplayer auditory behavior remains unverified in architect phase.  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Kept the slot-owned multicast design and explicitly retained the edge-case rule: no dirty-result SFX for slots already dirty before trip completion.

## Changelog
- `v0.1` - Added DRAFT requirements and context notes from Designer phase.
- `v0.2` - Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.3` - Completed second architect pass with clean re-prototype, compile re-validation, and edge-case clarification.
- `v0.2-note` - `specs/README.md` was not found; format follows existing specs in this repository.
