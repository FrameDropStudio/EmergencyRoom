# Feature: Proximity Voice Chat

## Status: APPROVED

## Requirements

### Problem
Players need reliable, high-quality proximity voice communication in every multiplayer phase, with clear self-check tools and full control over microphone behavior and each remote speaker.

### What the Player Can Do
- The player can talk and be heard by nearby players in all phases (hub/lobby/match/in-game menu contexts where voice is active).
- The player hears remote voices spatially (direction and distance).
- The player can choose `Push to Talk` or `Open Mic`.
- The player can choose their microphone input device.
- The player can adjust their own microphone volume.
- The player can optionally enable mic monitor preview to hear their own microphone locally.
- The player has a dedicated push-to-talk keybind exposed in Controls settings.
- In the in-game menu, the player can see all other players with:
  - a per-player volume slider
  - a mute/unmute button
- The player sees a microphone activity dot in menu UI that turns green when voice is detected.
- The player keeps per-player remote volume and mute preferences across sessions.

### Acceptance Criteria
- Proximity voice is active during all intended multiplayer phases.
- Voice audibility scales with distance and includes clear positional cues.
- Audio options include:
  - microphone input device selection
  - microphone volume
  - microphone mode (`Push to Talk` / `Open Mic`)
  - mic monitor preview toggle
- Controls options include a dedicated push-to-talk keybind entry (using editor-defined input action).
- In-game menu includes a remote-player voice list with per-player volume and mute controls.
- Per-player mute affects only the selected remote player.
- Per-player volume updates are audible immediately.
- Local mic activity indicator dot is visible in menu and turns green on detected voice input.
- Per-player mute/volume preferences persist after closing/reopening the game.
- Voice input/output is processed to reduce clipping and harsh peaks during loud speech.
- Proximity distance/falloff behavior is tunable through editable game variables (no code changes required for tuning).
- Initial platform scope is Steam only.

### Out of Scope
- Non-Steam voice backends.
- Text chat, transcription, moderation/reporting workflows.
- Voice recording/replay/history.
- Lip-sync or facial animation from voice input.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h` - Existing audio settings already include `ProximityChatVolume`, `MicrophoneVolume`, `MicrophoneMode`; natural place for monitor toggle and voice tuning values.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Applies sound mix and option cvars; integration point for applying monitor/talk mode behavior.
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp` - Builds Audio and Controls tabs; current pattern for adding new audio options and key remap entries.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - In-game menu widget surface for player list voice controls and mic activity dot.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Existing game menu wiring for button actions and focus behavior.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Local gameplay UI owner; likely bridge between voice runtime and menu UI.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Menu/HUD lifecycle and local controller flow.
- `Source/LOD/LOD.Build.cs` - Dependency baseline for networking/online/audio integration.
- `Config/DefaultEngine.ini` - Steam subsystem is active and platform scope-aligned.
- `Moba.uproject` - Confirms plugin baseline for Steam/online sessions.

### Existing Patterns
- Options are data-driven with `UEMRListDataObject*` entries and dynamic getter/setter bindings to `UEMRGameUserSettings`.
- Immediate setting application uses existing options infrastructure (`SetShouldApplySettingsImmediately(true)`).
- Controls tab already supports key remap data objects, so push-to-talk should follow the same remap pattern.
- Gameplay menu/hud flow is managed through `UEMRUIManagerSubsystem` stacks and `AEMRPlayerController`.

### Terminology
- `AudioTabCollection`, `VolumeCategoryCollection`, `SoundCategoryCollection`
- `ControlTabCollection`, key remap data objects
- `ProximityChatVolume`, `MicrophoneVolume`, `MicrophoneMode`
- `PushToTalk`, `OpenMic`
- `GameMenuStackTag`, `GameHudStackTag`

## Technical Specs

### Architecture
- Implement a reusable runtime plugin `ProximityVoice` (project plugin) that owns proximity voice runtime, per-player preferences persistence, and UI-facing delegates.
- Keep gameplay authority unchanged: Steam voice transport remains OSS voice; feature logic is local-player orchestration only.
- Use `UVOIPTalker` + `FVoiceSettings` for remote spatialization/effects so directional/proximity voice quality is asset-driven.
- Integrate with existing options stack by extending `UEMRGameUserSettings` and `UEMROptionsDataRegistry`.
- Keep menu/UI decoupled: `UEMRGameplayMenuWidget` consumes plugin subsystem read models/delegates; no direct online subsystem calls in widgets.

### Affected Files
- `Plugins/ProximityVoice/ProximityVoice.uplugin` - new reusable runtime plugin descriptor.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/ProximityVoiceRuntime.Build.cs` - module dependencies (`OnlineSubsystem`, `OnlineSubsystemUtils`, `Voice`, `AudioMixer`, `Engine`, `UMG`).
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceTypes.h` - shared structs/delegates for roster, preferences, local mic state.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceDeveloperSettings.h` - editable voice tuning (distance/falloff, attenuation/effects assets, thresholds, polling rates) under `EMR` categories.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceSaveGame.h` - save payload for per-remote-player volume/mute.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceTalkerComponent.h` - custom `UVOIPTalker` wrapper to apply per-player gain/mute when voice starts.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceLocalPlayerSubsystem.h` - local runtime orchestrator and UI API.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/*.cpp` - implementation.
- `Moba.uproject` - enable `ProximityVoice` plugin.
- `Source/LOD/LOD.Build.cs` - add dependency on `ProximityVoiceRuntime`.
- `Config/DefaultEngine.ini` - add voice config flags:
  - `[Voice] bEnabled=true`
  - `[OnlineSubsystem] bHasVoiceEnabled=true`
- `Source/LOD/Public/UI/Frontend/EMRGameUserSettings.h` - add persisted user-facing voice settings (mic monitor, preferred input device, etc.).
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - apply voice CVars/runtime calls through plugin subsystem.
- `Source/LOD/Private/UI/Frontend/Data/EMROptionsDataRegistry.cpp` - add Audio tab entries for input device and monitor toggle; keep PTT/OpenMic option.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - add voice roster view-model bindings and mic-test dot binding hooks.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - bind/unbind voice subsystem delegates; relay mute/volume changes.

### Data Structures
```cpp
USTRUCT(BlueprintType)
struct FProximityVoiceRemotePreference
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category="EMR|Voice")
    float Volume = 1.0f; // 0..2

    UPROPERTY(BlueprintReadWrite, Category="EMR|Voice")
    bool bMuted = false;
};

USTRUCT(BlueprintType)
struct FProximityVoiceRemotePlayerView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="EMR|Voice")
    FString PlayerId;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Voice")
    FText DisplayName;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Voice")
    bool bIsTalking = false;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Voice")
    float VoiceLevel = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Voice")
    FProximityVoiceRemotePreference Preference;
};

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Proximity Voice Settings"))
class PROXIMITYVOICERUNTIME_API UProximityVoiceDeveloperSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, Config, Category="EMR|Voice|Spatialization")
    TObjectPtr<USoundAttenuation> VoiceAttenuation = nullptr;

    UPROPERTY(EditDefaultsOnly, Config, Category="EMR|Voice|Spatialization")
    TObjectPtr<USoundEffectSourcePresetChain> VoiceSourceEffects = nullptr;

    UPROPERTY(EditDefaultsOnly, Config, Category="EMR|Voice|Spatialization")
    float MaxVoiceDistance = 2500.0f;

    UPROPERTY(EditDefaultsOnly, Config, Category="EMR|Voice|Spatialization")
    float FullVolumeDistance = 250.0f;

    UPROPERTY(EditDefaultsOnly, Config, Category="EMR|Voice|Mic")
    float MicActivityThreshold = 0.05f;
};

UCLASS()
class PROXIMITYVOICERUNTIME_API UProximityVoiceTalkerComponent : public UVOIPTalker
{
    GENERATED_BODY()
public:
    void SetRemotePreference(const FProximityVoiceRemotePreference& InPreference);
    virtual void OnTalkingBegin(UAudioComponent* AudioComponent) override;
    virtual void OnTalkingEnd() override;
    float GetLastEnvelope() const;
private:
    TWeakObjectPtr<UAudioComponent> ActiveAudioComponent;
    FProximityVoiceRemotePreference CachedPreference;
};

UCLASS()
class PROXIMITYVOICERUNTIME_API UProximityVoiceLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void ApplyVoiceSettings(const class UEMRGameUserSettings& InSettings);
    void SetPushToTalkActive(bool bPressed);
    void SetRemotePlayerVolume(const FString& RemotePlayerId, float InVolume);
    void SetRemotePlayerMuted(const FString& RemotePlayerId, bool bMuted);
    void SetMicMonitorEnabled(bool bEnabled);
    bool SetPreferredInputDevice(const FString& DeviceId);

    TArray<FString> GetAvailableInputDevices() const;
    TArray<FProximityVoiceRemotePlayerView> GetRemotePlayersView() const;
    bool IsLocalMicActive() const;
};
```

### Implementation Steps
1. Create plugin skeleton and runtime module (`ProximityVoiceRuntime`) with settings/types/talker/subsystem/savegame files.
2. Implement local player subsystem bootstrap:
   - Resolve `IOnlineVoice`.
   - Register/start local talker based on OpenMic/PTT mode.
   - Poll `GameState->PlayerArray` and keep remote talker registry in sync across map travel/phase changes.
3. Implement remote talker runtime:
   - For each remote `APlayerState`, create/register `UProximityVoiceTalkerComponent`.
   - Apply `FVoiceSettings` (`ComponentToAttachTo`, `AttenuationSettings`, `SourceEffectChain`).
   - Attach to remote pawn mesh/root when available; retry on delayed possession.
4. Implement per-player preference persistence:
   - Save slot keyed by local user id (same pattern as `UEMRLobbyCharacterSelectionSubsystem`).
   - Store map `RemotePlayerId -> FProximityVoiceRemotePreference`.
   - Apply saved volume/mute immediately when talker appears.
5. Implement local controls:
   - OpenMic/PTT behavior via `StartNetworkedVoice` / `StopNetworkedVoice`.
   - Mic monitor via `PatchLocalTalkerOutputToEndpoint` and `DisconnectAllEndpoints`.
   - Mic activity dot by polling local talking state and thresholded mic signal.
6. Integrate with settings/options:
   - Extend `UEMRGameUserSettings` with `PreferredMicInputDevice` and `bMicMonitorEnabled`.
   - In `ApplyAudioSettings`, set `voice.MicInputGain`, `voice.SilenceDetectionThreshold`, and call subsystem apply methods.
   - Add options entries in `EMROptionsDataRegistry` for device selection and monitor toggle.
7. Integrate Game Menu UI:
   - Expose roster list data + local mic activity from subsystem.
   - Bind slider/button actions to `SetRemotePlayerVolume` / `SetRemotePlayerMuted`.
   - Reflect live talk state in list and green mic test indicator.
8. Add Steam voice config to `DefaultEngine.ini` and verify plugin initialization in all multiplayer phases.

### WorldEvents
- `UProximityVoiceLocalPlayerSubsystem` publishes:
  - `OnVoiceRosterChanged` when remote players join/leave or preference changes.
  - `OnRemoteTalkingStateChanged` when a remote player starts/stops talking.
  - `OnLocalMicActivityChanged` for menu mic dot updates.
- `UEMRGameplayMenuWidget` subscribes/unsubscribes on activate/deactivate and never mutates authoritative gameplay state.

### Critical Constraints
- Server-authoritative gameplay remains untouched; voice control is local and must not replicate gameplay state mutations.
- UI never calls OSS voice directly; all calls flow through subsystem APIs.
- Spatialization/effects must be asset-driven (`USoundAttenuation`, source effect chain), not hard-coded values.
- Plugin must remain reusable: no hard references to project-specific assets/classes inside plugin code.
- Editor-exposed settings use `EMR|...` category hierarchy.
- If input-device switching cannot be applied at runtime through Steam voice provider, feature is not considered complete.

### Edge Cases
- Local player has no valid mic device: subsystem reports unavailable state and keeps OpenMic/PTT controls disabled.
- Selected input device no longer exists: fallback to default device and keep saved preference for future reconnect.
- Remote player joins while menu is open: roster updates live without reopening menu.
- Remote player leaves: remove roster row and cached active audio component safely.
- Pawn/mesh not ready when player state appears: retry attachment until valid component exists.
- PTT pressed while menu active: transmit toggles still work.
- Seamless/non-seamless travel: rebind game state, rebuild talker registry, reapply local settings.

### Acceptance Criteria
- Voice runs in all multiplayer phases with no manual re-enable after travel.
- Proximity voice is directional and distance-based, and tuning values are editable from plugin settings.
- Audio options expose mic mode, mic monitor, input-device choice, mic volume.
- Controls tab shows dedicated PTT mapping entry once the editor input action is marked player-mappable.
- Game menu displays remote player voice list with live talk state, per-player volume, and mute toggle.
- Per-player volume/mute persist across sessions per local user profile.
- Loud voices do not hard-clip in playback path when configured source effects include limiter/compressor.

## Assumptions
- [x] `UVOIPTalker` + `FVoiceSettings` in UE 5.7 support proximity spatialization and source effect chain for remote voice playback.
- [x] Steam OSS `IOnlineVoice` supports `StartNetworkedVoice`, `StopNetworkedVoice`, `MuteRemoteTalker`, endpoint patching, and remote amplitude queries.
- [x] Existing Options data registry architecture can add new dynamic audio entries without redesign.
- [ ] Runtime input-device switching for Steam voice capture is available through an approved provider path (see requirement challenge below).
- [ ] PTT input action is created in editor and configured as player-mappable so it appears in controls remap UI.
- [ ] Voice attenuation/source effect assets (including limiter/compressor) will be authored and assigned by content team.

## Rejected Approaches

### Approach: Public `IOnlineVoice`-only device switching
**Tried**: Find a public method on `IOnlineVoice` to enumerate/set mic input device.  
**Failed because**: UE 5.7 public `IOnlineVoice` API does not expose capture-device selection.  
**Lesson**: Device selection needs a provider bridge beyond plain public OSS voice methods.

### Approach: Replace Steam OSS voice path with EOS VoiceChat
**Tried**: Evaluate `VoiceChat`/`EOSVoiceChat` plugin for device APIs (`GetAvailableInputDeviceInfos`, `SetInputDeviceId`).  
**Failed because**: This introduces EOS voice backend dependency and diverges from strict Steam-only scope for this feature.  
**Lesson**: Keep Steam OSS transport for now; treat device-selection bridge explicitly.

### Approach: Store per-remote-player volume/mute in `UGameUserSettings`
**Tried**: Reuse current scalar/string settings model.  
**Failed because**: It is not keyed for unbounded remote player IDs and is awkward for map-like persistence.  
**Lesson**: Use a dedicated `USaveGame` map keyed by remote unique id.

## Prototype Validation

### Round 1
**Tested**: Compile-oriented prototype calling Steam OSS voice methods and creating `UVOIPTalker` in project code.  
**Worked**: `RegisterLocalTalker`, `StartNetworkedVoice`, `StopNetworkedVoice`, remote mute/unmute, remote amplitude, mic/remote output patch APIs, and `UVOIPTalker` registration are available in UE 5.7 headers.  
**Failed**: No public API on `IOnlineVoice` to set capture input device directly.  
**Wrong Assumptions**: Existing `MicrophoneVolume` game setting currently drives sound class only, not voice capture gain path.  
**Spec Changes**: Added explicit plugin subsystem responsibilities and separate per-player preference persistence.

### Round 2
**Tested**: Engine-source verification of voice internals/config and VOIP settings path (`VoiceConfig`, `VoiceEngineImpl`, `VoiceCaptureWindows`).  
**Worked**: Confirmed required config flags (`[Voice] bEnabled`, `[OnlineSubsystem] bHasVoiceEnabled`), mic gain/silence CVars, and VOIP spatial/effects path are valid.  
**Failed**: Steam OSS public interface still lacks direct capture-device selection; provider bridge remains required.  
**Wrong Assumptions**: Assumed mic input selection might already be surfaced via OSS public API.  
**Spec Changes**: Added requirement challenge for input-device switching and promoted it to critical constraint.

## Requirement Challenge
- The requirement “player can choose input device” is fully achievable only if we confirm an implementation path for Steam capture-device switching in runtime.
- Proposed decision for development:
  - Option A: Approve a Steam voice provider bridge (implementation in plugin/provider layer) so selected mic device is applied at runtime. **Selected by user on 2026-02-08.**
  - Option B: Keep Steam public OSS-only implementation and accept fallback to OS default input device (does not fully satisfy requirement).

## Changelog
- `v0.1` - Added initial plugin-first technical design, affected files, data structures, and implementation steps.
- `v0.2` - Refined after two prototype rounds; added config prerequisites, rejected approaches, and explicit input-device challenge.
- `v0.3` - User approved Option A (Steam provider bridge for runtime input-device switching) and spec advanced to READY.
