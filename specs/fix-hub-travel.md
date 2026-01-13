# Feature: Fix hub travel

## Status: APPROVED

## Requirements

### Problem
In packaged builds, clients travel from LobbyMap to HubMap but are not placed on a hub player slot, so they arrive without a proper seated/slot placement.

### What the Player Can Do
- When the lobby host starts the game, all players travel to the Hub.
- Each player is placed on a hub player slot on arrival.
- If no slot is available, the player still completes travel and remains unassigned until a slot becomes available, then gets assigned automatically.

### Acceptance Criteria
- After Lobby -> Hub travel, every connected player is placed on a hub player slot once a slot is available.
- This works in packaged builds for host and all clients.
- If slots are temporarily unavailable, players remain unassigned but are assigned automatically when slots register.
- No player is blocked from travel due to missing hub slots.

### Out of Scope
- Changing lobby UI flow or character selection.
- Adding new hub slots or changing hub map layout.
- Changing how players choose characters or readiness logic.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - logs “No available lobby slots” and manages lobby slot assignment; log message mentioned by user.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - assigns lobby slots on PostLogin and during BeginPlay; travel to hub is initiated here.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - assigns hub slots for players in BeginPlay/PostLogin and when hub slots register.
- `Source/LOD/Private/Framework/EMRHubGameState.cpp` - manages hub slot cache and assigns slots to player states.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - hub slot actor registers with game state and seats pawns when assigned.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - updates `SeatMeshYawOffset` on the server and applies rotation on clients.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - declares replicated `SeatedPlayer` and `SeatMeshYawOffset`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - handles cancel input and sends gameplay events for reception seating.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - declares seated state and server RPCs for seat handling.

### Existing Patterns
- Slot assignment is authoritative in GameState and triggered from GameMode on PostLogin, BeginPlay, and slot registration callbacks.
- Slot caches are rebuilt on GameState BeginPlay and maintained via Register/Unregister on slot actors.

### Terminology
- “Lobby slot” = `AEMRLobbyPlayerSlot` used in lobby map.
- “Hub slot” = `AEMRHubPlayerSlot` used in hub map.

---

## User Feedback
- Client seated character scales with the reception seat mesh; host does not.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add seated absolute-scale cache + helper declaration.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - apply absolute-scale updates on seat/unseat for clients and server.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
void ApplySeatedAbsoluteScale(bool bEnable);

UPROPERTY(Transient)
bool bCachedSeatedAbsoluteScale = false;

UPROPERTY(Transient)
bool bSeatedOriginalAbsoluteScale = false;

// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::ApplySeatedAbsoluteScale(bool bEnable)
{
    USceneComponent* PlayerRoot = GetRootComponent();
    if (!PlayerRoot)
    {
        return;
    }

    if (bEnable)
    {
        if (!bCachedSeatedAbsoluteScale)
        {
            bSeatedOriginalAbsoluteScale = PlayerRoot->IsUsingAbsoluteScale();
            bCachedSeatedAbsoluteScale = true;
        }

        PlayerRoot->SetUsingAbsoluteScale(true);
        return;
    }

    if (!bCachedSeatedAbsoluteScale)
    {
        return;
    }

    PlayerRoot->SetUsingAbsoluteScale(bSeatedOriginalAbsoluteScale);
    bCachedSeatedAbsoluteScale = false;
}
```

### Implementation Steps
1. In `AEMRPlayerCharacter` header, add `ApplySeatedAbsoluteScale` plus transient cache fields for the root component’s original absolute-scale flag.
2. In `SetIsSeated`, call `ApplySeatedAbsoluteScale(bIsSeated)` immediately after updating `bIsSeated`.
3. In `OnRep_IsSeated`, call `ApplySeatedAbsoluteScale(bIsSeated)` so clients apply the same absolute-scale behavior when replication arrives.
4. Keep reception machine seating flow unchanged; the player handles its own absolute scale once seated.

### WorldEvents
- **Seat (server)**: `AEMRReceptionMachine::SeatPlayer` -> `AEMRPlayerCharacter::SetIsSeated(true)` -> `ApplySeatedAbsoluteScale(true)` on server.
- **Seat (clients)**: `bIsSeated` replication -> `AEMRPlayerCharacter::OnRep_IsSeated` -> `ApplySeatedAbsoluteScale(true)` on clients.
- **Unseat (all)**: `SetIsSeated(false)` / `OnRep_IsSeated` -> `ApplySeatedAbsoluteScale(false)` restores original root settings.

### Critical Constraints
- Seat state remains server-authoritative; this change only adjusts local component flags.
- Do not change reception machine seat logic or attachment rules.
- No new polling or tick; only seat state change hooks.

### Edge Cases
- Root component missing -> `ApplySeatedAbsoluteScale` no-ops.
- Multiple seat/unseat cycles -> cached absolute scale is restored each time.
- If another system relies on absolute-scale overrides, the cached restore preserves prior state.

### Acceptance Criteria
- When a client seats at reception, their character scale remains consistent (no scaling with the seat mesh).
- Host and clients observe the same character scale while seated and after unseating.

---

## Assumptions
- [ ] `AEMRPlayerCharacter::OnRep_IsSeated` fires on clients whenever seating changes.
- [ ] The player root component honors `SetUsingAbsoluteScale(true)` to prevent inherited scale from the seat attachment.

---

## Rejected Approaches

### Approach: Replicate the SeatMesh component transform directly
**Tried**: Considered enabling component transform replication for `SeatMesh`.
**Failed because**: Adds unnecessary replication for a static actor; `SeatMeshYawOffset` already exists for a narrow, controlled rotation update.
**Lesson**: Keep replication data minimal and leverage the existing yaw offset flow.

### Approach: Client-side ticking to follow player yaw
**Tried**: Considered enabling client tick to update seat rotation locally.
**Failed because**: Breaks server authority and can desync with the authoritative rotation.
**Lesson**: Keep rotation authoritative and drive client updates via replicated offset.

### Approach: Force `AEMRReceptionMachine` always relevant
**Tried**: Considered setting `bAlwaysRelevant = true` to guarantee updates everywhere.
**Failed because**: Not necessary for hub-level proximity and increases replication cost.
**Lesson**: Use standard relevancy unless a specific gameplay requirement needs global updates.

### Approach: Client-side direct unseat without RPC
**Tried**: Considered unseating locally on cancel input.
**Failed because**: Seat ownership is server-authoritative; client-only unseat would desync.
**Lesson**: Use a server RPC to perform the authoritative unseat.

### Approach: Route cancel input through `SendGameplayEvent` on the client
**Tried**: Considered reusing the local `SendGameplayEvent` path from cancel input.
**Failed because**: `GA_ReceptionSeat` is `ServerOnly`; client-side event handling does not trigger the ability on server.
**Lesson**: Explicit server RPC is required for client cancel.

### Approach: Force seat mesh scale to 1.0 for clients
**Tried**: Considered overriding seat mesh scale when clients are seated.
**Failed because**: Alters environment visuals and does not address other potential scale inheritance.
**Lesson**: Fix the player’s scale inheritance instead of mutating shared props.

### Approach: Apply inverse scale to the player mesh
**Tried**: Considered counter-scaling the player’s mesh to negate seat scale.
**Failed because**: Fragile and can affect animations, hitboxes, and attachments.
**Lesson**: Use absolute scale flags at the root component level.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily set `bReplicates = true` in `AEMRReceptionMachine` constructor.
**Worked**: Change applied cleanly and matches existing replicated machine patterns.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added replication enablement to Technical Specs.

### Round 2
**Tested**: Temporarily set `bAlwaysRelevant = true` alongside `bReplicates = true` in the constructor.
**Worked**: Change is straightforward and does not require additional includes.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Rejected always-relevant approach; keep only `bReplicates = true`.

### Round 3
**Tested**: Added `Server_RequestReceptionUnseat` RPC and routed cancel input to it when not authority.
**Worked**: RPC signature and guard checks compiled cleanly with existing reception references.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added server RPC flow to Technical Specs.

### Round 4
**Tested**: Implemented server RPC to call `ReceptionMachine->UnseatPlayer` only when the seated player matches.
**Worked**: Logic matches existing server-authoritative unseat behavior.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Kept direct unseat instead of client event routing.

### Round 5
**Tested**: Added `ApplySeatedAbsoluteScale` helper in `AEMRPlayerCharacter` and invoked it from `SetIsSeated`.
**Worked**: Root component absolute-scale caching and restore behaved as expected in code.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added player-level absolute-scale handling to Technical Specs.

### Round 6
**Tested**: Called `ApplySeatedAbsoluteScale` from `OnRep_IsSeated` to ensure client-side application post-replication.
**Worked**: Hook is consistent with existing `OnRep_IsSeated` flow and avoids new ticks.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Confirmed OnRep path as the client fix.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for seamless travel seating fix.
- Documented prototype validation rounds and rejected approaches.

### v2
- Switched focus to reception seat rotation replication issue.
- Added replication enablement for `AEMRReceptionMachine`.

### v3
- Switched focus to client cancel input unseating from reception.
- Added server RPC plan for authoritative unseat on cancel.

### v4
- Switched focus to client seated character scaling with the reception seat mesh.
- Added player-side absolute-scale handling on seat/unseat.

---

## Blocker
