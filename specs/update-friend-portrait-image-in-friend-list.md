# Feature: Update Friend Portrait image in friend list

## Status: APPROVED

## Requirements

### Problem
Players can open the Invite Friends list but cannot see friend portraits, making it harder to recognize friends at a glance.

### What the Player Can Do
When the player opens the Invite Friends list from the Lobby, each friend entry shows that friend's Steam portrait alongside their display name. Portraits appear as they load and the list remains usable. Portraits are cached so returning to the list does not re-fetch every time.

### Acceptance Criteria
- Opening the Socials screen shows a friend list with display names and portraits.
- For friends with available Steam portraits, a non-blank image is shown.
- Portraits can appear after the list is already visible (asynchronous load is OK).
- If a friend has no available portrait, the entry shows a blank image (no placeholder).
- Portraits are cached between openings of the Socials screen.
- The feature uses Steam data only (no other online subsystems).

### Out of Scope
- Changes to friend sorting, filtering, or invite flow.
- New UI layout or redesign of the Socials screen.
- Support for non-Steam social providers.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - InviteFriends button opens the Socials screen.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.cpp` - requests friends list and populates the list view.
- `Source/LOD/Private/Subsystems/EMRLobbyFriendsSubsystem.cpp` - reads friends list and builds data objects; currently sets name/id but not portrait.
- `Source/LOD/Private/UI/Frontend/Data/EMRListDataObjectLobbyFriend.cpp` - stores friend portrait fields and notifies list updates.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendListEntryWidget.cpp` - binds portrait widget and sets brush from data object.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` - uses CommonLazyImage with a TSoftObjectPtr and clears brush when null.

### Existing Patterns
- List entries refresh when the data object notifies modification.
- Portrait display uses `UCommonLazyImage` with either a loaded texture or a lazy soft pointer.

### Terminology
- Socials screen: `EMRFrontendLobbySocialsScreenWidget`
- Friends list data object: `UEMRListDataObjectLobbyFriend`
- InviteFriends button: `CommonButton_InviteFriends` on lobby screen

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbyFriendsSubsystem.h` - add portrait cache fields, polling helpers, and Deinitialize cleanup.
- `Source/LOD/Private/Subsystems/EMRLobbyFriendsSubsystem.cpp` - resolve Steam avatars, cache textures, and retry while async loading.

### Data Structures
```cpp
class UEMRLobbyFriendsSubsystem : public ULocalPlayerSubsystem
{
public:
    virtual void Deinitialize() override;

private:
    FString GetFriendPortraitCacheKey(const FBPUniqueNetId& FriendNetId) const;
    void TryResolveFriendPortrait(UEMRListDataObjectLobbyFriend* FriendItem);
    void StartPortraitPolling();
    void StopPortraitPolling();
    void PollPendingFriendPortraits();

    UPROPERTY(Transient)
    TMap<FString, TObjectPtr<UTexture2D>> FriendPortraitCache;

    TMap<FString, TWeakObjectPtr<UEMRListDataObjectLobbyFriend>> PendingFriendPortraits;
    FTimerHandle FriendPortraitPollHandle;
};
```

```cpp
EBlueprintAsyncResultSwitch Result = EBlueprintAsyncResultSwitch::OnFailure;
UTexture2D* AvatarTexture = UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar(
    FriendNetId,
    Result,
    SteamAvatarSize::SteamAvatar_Medium);
```

### Implementation Steps
1. Add cache + pending portrait maps and polling timer handle to `UEMRLobbyFriendsSubsystem`, plus Deinitialize cleanup. Include `TimerManager.h` in the header and `AdvancedSteamFriendsLibrary.h` in the cpp.
2. When a friends list refresh completes, clear pending portrait requests and stop polling before rebuilding list items.
3. In `BuildFriendItems`, after assigning the friend's `FBPUniqueNetId`, attempt portrait resolution:
   - If cached, set `FriendPortraitTexture` immediately.
   - Otherwise call `GetSteamFriendAvatar`.
4. If avatar result is `AsyncLoading`, enqueue the friend in `PendingFriendPortraits`, call `RequestSteamFriendInfo`, and start a short polling timer.
5. Poll pending portraits until they resolve, updating list data objects and clearing the timer when done.

### WorldEvents
- None. UI updates only through list data object notifications; no GameplayMessageSubsystem usage.

### Critical Constraints
- Steam-only portraits: only attempt retrieval for Steam unique net IDs.
- Cache portraits across Socials screen opens.
- Missing/invalid avatars must show a blank image (no placeholder).
- Client/UI only: do not add server authority changes or gameplay state mutations.

### Edge Cases
- Friend entry lacks a valid unique net ID: skip portrait lookup and keep blank.
- Steam API not initialized or avatar fetch fails: leave blank without error UI.
- Avatar remains async for extended time: list stays responsive; polling continues until resolved or list refreshes.
- Friends list refresh while polling: clear pending list and restart for the new items.

### Acceptance Criteria
- Opening the Socials screen shows display names and Steam portraits when available.
- Portraits may appear after the list is shown (async loading).
- Friends without portraits remain blank.
- Portraits are cached between openings of the Socials screen.
- Steam-only behavior is enforced.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRListDataObjectLobbyFriend::SetFriendPortraitTexture` notifies list entries via `OnListDataModified`.
- [x] `UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar` and `RequestSteamFriendInfo` are callable from the `LOD` module.
- [ ] `GetSteamFriendAvatar` returns `AsyncLoading` until the avatar is available, then returns `OnSuccess` on subsequent calls.
- [ ] `ULocalPlayerSubsystem::GetWorld()` is valid for polling while the Socials screen is open.

---

## Rejected Approaches

### Approach: Use soft object pointers for portraits
**Tried**: Considered storing Steam avatars as `TSoftObjectPtr<UTexture2D>` to rely on `UCommonLazyImage` asset loading.
**Failed because**: Steam avatars are runtime-created transient textures, not asset paths.
**Lesson**: Cache `UTexture2D*` in the subsystem and update list data objects directly.

---

## Prototype Validation

### Round 1
**Tested**: Added cache/pending fields and polling logic in `UEMRLobbyFriendsSubsystem`, calling `UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar` and updating data objects.
**Worked**: Data object modification pathway exists to refresh list entries; Steam avatar API is available in the plugin headers.
**Failed**: Not executed in runtime; no live Steam call validation.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Added polling-based retry plan and cache key derived from `FUniqueNetId::ToString()`.

### Round 2
**Tested**: Re-applied the subsystem changes with explicit `TimerManager.h` include for `FTimerHandle` and `AdvancedSteamFriendsLibrary.h` include in the cpp.
**Worked**: Header-level `FTimerHandle` requires a full include; approach remains consistent with subsystem patterns.
**Failed**: Not executed in runtime; still no live Steam call validation.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Clarified required includes in implementation steps.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs and prototype round 1

### v2
- Clarified include requirements and added prototype round 2

---

## Blocker
