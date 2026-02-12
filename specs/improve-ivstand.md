# Feature: improve-ivstand

## Status: APPROVED

## Requirements

### Problem
An IV stand can be placed on either side of a treatment bed, but the cannula interaction currently targets only one patient-hand socket. On the opposite side, the mini-game anchors to the wrong hand and the stand becomes unusable.

### What the Player Can Do
- The player can use an IV stand from either side of a bed and get correct cannula targeting for that stand.
- The player can interact with two different stands around the same bed, with each stand consistently using its own configured side.
- During treatment, the cannula movement and confirm timing behave the same as today, but around the correct side-specific socket.

### Acceptance Criteria
- Each IV stand instance has an explicit side setting (left/right) chosen in the level setup.
- Each IV stand instance can be configured with both left and right socket names.
- At runtime, the stand uses the socket matching its configured side.
- If the required socket for the configured side is missing/invalid, interaction with that stand fails (no broken treatment flow starts).
- Existing IV treatment behavior (start, confirm timing, success/failure cues, completion timing) remains unchanged apart from correct socket side selection.

### Out of Scope
- Any redesign of the IV mini-game or treatment balance.
- Automatic side detection from stand world position.
- Modifying patient skeleton assets or general socket authoring pipelines.
- Changes to other treatment machines.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - Current IV stand config uses single `TargetSocketName`; new side/socket config should be introduced here.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Socket is consumed in validation, cannula placement, debug draw, and attach flow; all must use resolved side-specific socket.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - Demonstrates existing machine socket configuration patterns.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Shows centralized socket selection logic and guard-style validation before interaction.

### Existing Patterns
- Interactable machines block interaction when required mesh/socket setup is invalid.
- Patient mesh is resolved via configured name/tag fallback to default mesh.
- Socket use is repeated across validation + runtime placement; robust pattern is to resolve once through a helper and reuse everywhere.

### Terminology
- **IV stand**: `AEMRIntravenousMedicationStand`.
- **Cannula mini-game**: moving cannula target + confirm timing sequence.
- **Configured side**: per-instance explicit selection of left or right targeting behavior.
- **Required socket**: the socket corresponding to the selected side; must exist for interaction to proceed.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h`
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h
UENUM(BlueprintType)
enum class EEMRIVStandCannulaSide : uint8
{
    Left  UMETA(DisplayName = "Left"),
    Right UMETA(DisplayName = "Right"),
};

UPROPERTY(EditAnywhere, Category = "EMR|IV|Patient")
EEMRIVStandCannulaSide CannulaTargetSide = EEMRIVStandCannulaSide::Left;

UPROPERTY(EditAnywhere, Category = "EMR|IV|Patient")
FName LeftTargetSocketName = TEXT("iv_socket");

UPROPERTY(EditAnywhere, Category = "EMR|IV|Patient")
FName RightTargetSocketName = TEXT("iv_socket");

FName GetConfiguredTargetSocketName() const;
bool ResolveTargetSocket(
    const AEMRPatient* Patient,
    USkeletalMeshComponent*& OutPatientMesh,
    FName& OutSocketName) const;
```

```cpp
// Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp
bool AEMRIntravenousMedicationStand::ResolveTargetSocket(...) const
{
    // 1) Resolve patient mesh.
    // 2) Validate both configured socket names are set (non-NONE).
    // 3) Validate both sockets exist on resolved patient mesh.
    // 4) Select the active socket from CannulaTargetSide.
    // 5) Return false + one-time warning log if any check fails.
}
```

### Implementation Steps
1. Add a new IV side enum (`Left`/`Right`) in `EMRIntravenousMedicationStand.h`.
2. Replace single `TargetSocketName` with three new `EditAnywhere` IV patient properties:
   - side toggle (`CannulaTargetSide`)
   - left socket name (`LeftTargetSocketName`)
   - right socket name (`RightTargetSocketName`)
3. Add socket resolution helpers in IV stand:
   - `GetConfiguredTargetSocketName() const`
   - `ResolveTargetSocket(...) const`
4. In `ResolveTargetSocket`, enforce strict setup validity:
   - fail if mesh cannot be resolved;
   - fail if left or right configured socket name is unset;
   - fail if either configured socket is missing on patient mesh.
5. Keep one-time warning behavior (`bLoggedMissingSocket`) for invalid setup logging on authority only.
6. Update `HasValidSocket` to use `ResolveTargetSocket`.
7. Update cannula placement path (`ApplyCannulaOffset`) to use resolved selected socket transform.
8. Update debug path (`DebugDrawCannulaPoints`) to use resolved selected socket and preserve existing debug visuals.
9. Keep all treatment authority, replication, timing, and cue logic unchanged.

### WorldEvents
- No new WorldEvents are added.
- No gameplay tag or event-dispatch contract changes are required.
- Existing server-authoritative IV treatment state transitions remain unchanged.

### Critical Constraints
- Gameplay authority remains on server for treatment start/confirm/finish.
- UI/preview behavior is unchanged; only target socket selection and validation are changed.
- Any new editor-exposed variables must remain under `EMR` category hierarchy.
- New per-stand configuration variables are `EditAnywhere` as requested.
- Interaction must fail if any configured IV socket (left or right) is missing/invalid.

### Edge Cases
- Stand configured side is `Left` but right socket missing: interaction still fails (strict two-socket validity rule).
- Stand configured side is `Right` but left socket missing: interaction still fails.
- Either socket name is `None`: interaction fails and logs one warning on authority.
- Patient mesh resolution fails (MetaHuman mesh mismatch): interaction fails as today.
- Side toggle changed per instance between runs: stand immediately uses selected side after next validation/update path.

### Acceptance Criteria
- IV stand exposes `EditAnywhere` left socket name, right socket name, and side toggle.
- Stand uses selected-side socket for cannula positioning/debug/validation.
- If left or right socket is missing/invalid, IV stand interaction cannot start treatment.
- Two stands around one bed can use opposite side selections and each behave correctly with valid setup.
- Existing IV treatment loop (success/failure timing and completion behavior) is otherwise unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] A side enum and additional patient socket properties compile cleanly inside the IV stand actor.
- [x] Replacing single-socket reads with one helper-driven selected socket is compile-feasible in validation, apply, and debug paths.
- [x] Strict validation requiring both sockets can be enforced through `HasValidSocket` without modifying external systems.
- [x] Initializing both new socket properties to legacy `iv_socket` compiles and supports migration of existing placed stands.
- [ ] Existing placed IV stand instances will be updated in map content to provide both socket names where defaults do not match assets.
- [ ] Designers want strict two-socket setup validation for all IV stands, even when only one side is currently intended in a scene.

## Rejected Approaches

### Approach: Keep single socket and infer side from stand world position
**Tried**: Considered auto-selecting socket from stand-to-bed relative transform.  
**Failed because**: It adds implicit behavior, is more brittle with rotated beds/authoring variance, and conflicts with explicit per-instance toggle request.  
**Lesson**: Keep side choice explicit and authored per stand instance.

### Approach: Validate only the selected side socket
**Tried**: Considered permitting interaction when selected side socket exists even if opposite side is missing.  
**Failed because**: User explicitly requested interaction failure if one of the sockets is missing.  
**Lesson**: Enforce strict two-socket validity before IV interaction.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in IV stand header/cpp adding side enum, `EditAnywhere` left/right socket variables, helper-based socket resolution, strict two-socket validation, and selected-socket use in apply/debug/validity paths.  
**Worked**: Rider MCP targeted build succeeded for touched IV stand files.  
**Failed**: Runtime PIE validation was not run in architect phase.  
**Wrong Assumptions**: None invalidated in this compile validation round.  
**Spec Changes**: Locked design around helper-based selected-socket resolution and strict two-socket interaction validation.

### Round 2
**Tested**: Second clean prototype pass of the same architecture with default left/right socket names initialized to legacy `iv_socket` for safer migration of existing placed stands, while keeping strict two-socket validation and explicit side toggle behavior.  
**Worked**: Rider MCP targeted build succeeded again for touched IV stand files; migration-friendly defaults are compile-feasible.  
**Failed**: Runtime PIE/authoring validation still not executed in architect phase.  
**Wrong Assumptions**: Initial assumption that new defaults should be side-specific (`iv_socket_left/right`) was too risky for existing content; legacy-compatible defaults reduce accidental breakage.  
**Spec Changes**: Updated default values for both new socket properties to `iv_socket`, while preserving explicit side selection and strict missing-socket failure behavior.

## Changelog
- `v0.1` - Added initial Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` was not present; spec structure follows existing repository spec patterns.
- `v0.2` - Refined default socket migration strategy after Architect Round 2 prototype and added Round 2 validation notes.
