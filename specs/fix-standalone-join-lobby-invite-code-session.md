# Feature: Fix standalone join lobby invite code session

## Status: APPROVED

## Requirements

### Problem
Entering a valid lobby invite code and clicking Validate can result in no visible outcome. This must work reliably across Standalone, PIE, and Packaged builds. The lobby map is the same as the main menu map, so join success should be observable through lobby state (player list) rather than a map change.

### What the Player Can Do
- Host a lobby and see their invite code.
- On another instance (Standalone, PIE, or Packaged), enter that invite code and click Validate to join.
- On success, the join completes and the lobby shows the joined player in the player list (no special UI needed).
- On failure, receive a clear error message (invalid code, not found, join failed) rather than nothing happening.

### Acceptance Criteria
- In Standalone, PIE, and Packaged builds, entering a valid invite code causes the joining player to connect to the host lobby (no silent stall).
- Success is observable via the lobby player list updating (no additional UI required).
- On any failure path, the existing error dialog flow appears; Validate always yields visible feedback.

### Out of Scope
- Changing invite code format or length.
- Adding new online services or matchmaking.
- UI redesign beyond showing existing error feedback.

### Open Questions
- Should we include an explicit timeout message if the join attempt stalls beyond a threshold?
- None otherwise; support both PIE single-process and multi-process for maximum test coverage unless technical constraints arise.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Invite-code join flow, connect string handling, ClientTravel.
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Public API and join state enums.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Hosting/joining sessions and standalone listen travel.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Validate button triggers join.
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - Join result feeds UI error dialog.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Lobby controller join result handling.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - Replicated lobby invite code display.

### Existing Patterns
- Invite-code join uses `UEMRLobbyInviteCodeSubsystem` with `OnInviteJoinResult`.
- UI errors use `UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync`.
- Standalone hosting uses listen travel before session creation.

### Terminology
- “Lobby Invite Code” = 5-digit session key.
- “InviteCodeJoin” logs = join request lifecycle logs.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp`
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h
UCLASS(Config = Game)
class LOD_API UEMRLobbyInviteCodeSubsystem : public UGameInstanceSubsystem
{
        GENERATED_BODY()

public:
        virtual void Initialize(FSubsystemCollectionBase& Collection) override;
        virtual void Deinitialize() override;

        static const FName LobbyInviteCodeSessionKey;
        static const FName LobbyHostPortSessionKey;

private:
        void HandlePostLoadMap(UWorld* LoadedWorld);
        void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
        void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);

        FDelegateHandle PostLoadMapHandle;
        FDelegateHandle NetworkFailureHandle;
        FDelegateHandle TravelFailureHandle;
        FOnlineSessionSearchResult ActiveJoinResult;
        bool bAwaitingJoinTravel = false;
};
```

```cpp
// Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp
// Use a PIE-scoped session name to avoid single-process PIE collisions.
FName UEMRLobbyInviteCodeSubsystem::GetLobbySessionName() const
{
        const FName BaseName = LobbySessionName.IsNone() ? NAME_GameSession : LobbySessionName;
#if WITH_EDITOR
        if (UWorld* World = GetWorld())
        {
                if (World->WorldType == EWorldType::PIE)
                {
                        const int32 PieInstanceId = World->GetPIEInstanceID();
                        return FName(*FString::Printf(TEXT("%s_PIE_%d"), *BaseName.ToString(), PieInstanceId));
                }
        }
#endif
        return BaseName;
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp
// When creating a lobby session, advertise the listen port for LAN/NULL joins.
SessionSettings.Set(UEMRLobbyInviteCodeSubsystem::LobbyHostPortSessionKey, HostPort,
        EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
```

### Implementation Steps
1) Ensure standalone hosting always opens a listen server in Editor PIE/Standalone
   - In `UEMRLobbySessionSubsystem::HostLobbySession`, treat `EWorldType::PIE` and `EWorldType::GamePreview` like `EWorldType::Game` when `NetMode == NM_Standalone`.
2) Advertise the actual host listen port in session settings
   - In `CreateSessionInternal`, read `World->URL.Port` after listen travel and set `LobbyHostPortSessionKey` in `FOnlineSessionSettings`.
3) Avoid destroying the host session in single-process PIE
   - In both `UEMRLobbyInviteCodeSubsystem::GetLobbySessionName` and `UEMRLobbySessionSubsystem::GetLobbySessionName`, suffix the base name with the PIE instance id when `WorldType == EWorldType::PIE` to ensure each PIE instance uses a unique local session name.
   - This prevents a joining PIE client from seeing and destroying the host’s named session in the shared OnlineSubsystem.
4) Keep the invite-code join request “pending travel” until connection succeeds or fails
   - In `UEMRLobbyInviteCodeSubsystem::HandleJoinSessionComplete`, replace the immediate Success broadcast with `bAwaitingJoinTravel = true` after `ClientTravel`.
   - Add `HandlePostLoadMap` to broadcast Success and reset state when travel completes.
5) Surface connection failures
   - Bind `GEngine->OnNetworkFailure()` and `GEngine->OnTravelFailure()` in `Initialize`, remove in `Deinitialize`.
   - If a failure occurs while `bAwaitingJoinTravel` is true, broadcast `JoinFailed` and reset state.
6) Port 0 fix for LAN/NULL
   - Store the active join `FOnlineSessionSearchResult` before calling `JoinSession`.
   - If `GetResolvedConnectString` returns port 0, attempt to use `LobbyHostPortSessionKey` from the search result before falling back to `FallbackJoinPort`.
7) Ensure lobby camera selection for joined clients
   - In `AEMRFrontendLobbyPlayerController::OnPossess` and `AcknowledgePossession`, if local controller, set view target to the scene `ACameraActor` tagged `Default` (matching frontend controller behavior).

### WorldEvents
- `UEMRLobbyInviteCodeSubsystem::OnInviteJoinResult` is the only join-result signal; all success/failure outcomes must be broadcast through it so UI remains decoupled from networking.

### Critical Constraints
- Do not call UI directly from join logic; only use `OnInviteJoinResult`.
- Do not broadcast Success until the join travel completes (prevents “silent fail”).
- Preserve existing invite code format and search behavior.
- Keep all session joins server-authoritative; no client-side state mutation beyond `ClientTravel`.
- Do not destroy the host’s session when a PIE client joins in a single-process run.

### Edge Cases
- `ClientTravel` to same map should still trigger success via `PostLoadMapWithWorld`; if it does not, the network/travel failure path must still surface a JoinFailed message.
- If `LobbyHostPortSessionKey` is absent or 0, use configured fallback port and log the override.
- Ignore network/travel failures when no invite join is pending.
- If a new invite join request arrives while travel is pending, defer it until after current join completes or fails.
- In PIE multi-process, each process already has its own OnlineSubsystem; the PIE session-name suffix should be harmless but must not change invite-code search behavior.
- In PIE single-process, unique session names must prevent the joiner from destroying the host session.

### Acceptance Criteria
- Join by invite code succeeds in Standalone, PIE (single or multi-process), and Packaged builds when the host is available.
- When the host is unavailable or connection fails, a JoinFailed dialog appears (no silent stall).
- In LAN/NULL setups where the resolved connect string has port 0, the client uses the advertised host port or fallback port and reaches the host when available.
- Host remains in the lobby UI when a new player joins (no reset to main menu).
- Invited player camera uses the lobby scene CameraActor rather than spawning at ground level.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `FCoreUObjectDelegates::PostLoadMapWithWorld` is available and already used by lobby flow.
- [ ] `World->URL.Port` reflects the listen port after `OpenLevel(..., "listen")` in Standalone and PIE.
- [ ] `GEngine->OnNetworkFailure()` and `GEngine->OnTravelFailure()` are available and fire for failed client connections.
- [ ] `PostLoadMapWithWorld` fires after `ClientTravel` even when traveling to the same map.
- [ ] PIE instance ids are unique per local client in single-process PIE, and `GetPIEInstanceID()` is stable for session naming.

---

## Rejected Approaches

### Approach: Always treat JoinSessionComplete as Success
**Tried**: Keep immediate Success broadcast after `ClientTravel`.
**Failed because**: Connection failures after travel are never surfaced, leading to silent stalls.
**Lesson**: Success must be tied to travel completion or failure, not JoinSessionComplete.

### Approach: Hardcode LAN fallback port 7777 only
**Tried**: Use `FallbackJoinPort` without reading advertised host port.
**Failed because**: PIE and multi-process setups can use non-7777 ports, causing connection timeouts.
**Lesson**: Advertise and use the actual listen port when available.

### Approach: Skip DestroySession unconditionally when a session exists
**Tried**: Avoid destroying existing sessions in all cases.
**Failed because**: Can leave stale local sessions in non-PIE flows, breaking join reliability.
**Lesson**: Scope the fix to PIE by isolating local session names instead of globally skipping destroy.

---

## Prototype Validation

### Round 1
**Tested**: Added delegate bindings for PostLoadMap/NetworkFailure/TravelFailure, stored active search result for port override, and expanded standalone listen travel to PIE.
**Worked**: Code integrates with existing PostLoadMap usage and session search flow without structural conflicts.
**Failed**: Could not run UE locally to confirm runtime delegate firing and port propagation.
**Wrong Assumptions**: None identified during static prototype.
**Spec Changes**: Added travel-completion success path and host port advertisement requirement.

### Round 2
**Tested**: Expanded standalone listen travel guard to include PIE/GamePreview and added host port advertisement using `LobbyHostPortSessionKey`.
**Worked**: Wiring the session setting through `UEMRLobbyInviteCodeSubsystem` is straightforward and consistent with existing subsystem includes.
**Failed**: Could not validate runtime listen port values without running UE.
**Wrong Assumptions**: None identified during static prototype.
**Spec Changes**: None (validation only).

### Round 3
**Tested**: Added PIE-specific session name suffixing in both lobby subsystems and added lobby camera selection in lobby player controller.
**Worked**: No compile-time conflicts; matches existing frontend camera selection pattern.
**Failed**: Could not run UE to confirm session isolation and camera behavior.
**Wrong Assumptions**: None identified during static prototype.
**Spec Changes**: Added PIE session-name isolation and lobby camera requirements.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and validation notes for cross-mode invite-code join reliability.

### v2
- Added second prototype validation pass for listen travel and host port advertising.

### v3
- Added PIE session-name isolation and lobby camera fixes for join flow.

---

## Blocker
## User Feedback
Go back to Architect and find a way to not change map on the host player when another player joins his session. The invited player’s camera should use the lobby CameraActor instead of spawning at ground level.
