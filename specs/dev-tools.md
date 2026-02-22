# Feature: Dev tools

## Status: APPROVED

## Requirements

### Problem
Development and testing are slowed down by needing to manually set up gameplay states (patients, Nightshift outcomes, revenue/reputation, Hub upgrades, and game speed) during iteration. The team needs a fast in-game dev-tools panel that can be opened quickly during play to trigger common test actions.

### What the Player Can Do
Any player in the session (including multiplayer sessions) can:

- Open and close a dev-tools panel using an input action during gameplay.
- See an easily accessible list of dev actions presented as buttons.
- Trigger these actions from the panel:
  - Spawn a patient
  - Win the current Nightshift (ends the Nightshift as a win)
  - Lose the current Nightshift (ends the Nightshift as a loss)
  - Earn `1000` TotalRevenue
  - Earn `10` Reputation
  - Lose `10` Reputation
  - Speed up the game by `x2`
  - Slow down the game by `x2`
  - Reroll upgrades in Hub
  - Give a specific upgrade
- Use the same dev-tools entry point in PIE and packaged builds.
- Use “Give a specific upgrade” through a simple list of upgrades.
- Stack repeated speed changes (for example `1x -> 2x -> 4x`) with no hard limit.
- Receive clear feedback when an action is not valid in the current context (for example Hub-only actions outside the Hub upgrade selection phase).

### Acceptance Criteria
- A player can open and close the dev-tools panel via a dedicated input action in PIE.
- A player can open and close the same dev-tools panel via the same input action in packaged builds.
- The panel is available in all packaged builds (not PIE-only).
- The panel shows the 10 requested actions as accessible controls.
- Any player can trigger the listed actions (not host-only from a UX perspective).
- Pressing each control produces an immediate, visible result or a clear “not available in current context” response.
- “Win the Nightshift” ends the current Nightshift as a win outcome.
- “Lose the Nightshift” ends the current Nightshift as a loss outcome.
- “Reroll the upgrades in Hub” only works during the Hub upgrade selection phase and is clearly blocked outside that phase.
- “Give a specific upgrade” allows selecting a specific upgrade from a simple list before applying it.
- Repeated speed-up / slow-down presses stack cumulatively and remain usable without an enforced cap.
- The dev-tools menu structure supports adding more actions later without redesigning the whole UX.

### Out of Scope
- Final production-facing cheat/admin systems or anti-cheat/security hardening.
- New gameplay balance rules or redesigning Nightshift/Hub progression.
- Large UI polish pass (visual styling can be minimal as long as it is usable).
- Non-button dev tooling (console command suite, external launcher tools, etc.) unless needed to support the button list.

### Open Questions (if any)
None at this stage.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Gameplay input actions live here, including the existing game-menu toggle input action.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Binds enhanced input actions and forwards game-menu toggle to the player controller.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Owns gameplay menu API (`ToggleGameplayMenu`) and game-menu widget references.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Existing local-only pattern for showing/hiding a CommonUI gameplay menu via `UEMRUIManagerSubsystem`.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - CommonUI stack push/remove entry points used for runtime menus.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - Widget stack orchestration pattern for activatable widgets.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - Authoritative Nightshift control API, including `NotifyNightShiftFinished()` and existing test hook `ForceNightShiftFailureByReputationForTests()`.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Nightshift finish/failure flow and telemetry/reputation handling paths.
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - Hub authoritative flow for nightshift selection and upgrade voting.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Upgrade vote generation/application flow (`StartHubUpgradeVote`, `ApplyWinningUpgradeAndStartNightShift`).
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated run state (run phase, hub decision stage, total revenue, reputation, active upgrades).
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Authority-guarded setters for run state and active upgrade stacks.
- `Source/LOD/Public/Data/EMRRunUpgradeDefinition.h` - Upgrade identity/display data (`UpgradeId`, `DisplayName`, `UpgradeTag`) relevant to “Give specific upgrade”.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Runtime patient spawning subsystem API (spawn request / immediate spawn paths).
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Actual patient spawn execution path used during Nightshift runtime.
- `Source/LOD/Public/UI/DEPRECATEDEMRNightShiftDebugWidget.h` - Existing debug UI precedent (older UMG debug widget).
- `Source/LOD/Private/UI/DEPRECATEDEMRNightShiftDebugWidget.cpp` - Example of in-game debug display pulling Nightshift and spawn subsystem state.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` - Existing economy effect assets for granting money/reputation.
- `Source/LOD/Public/GAS/EMRTags.h` - SetByCaller tags include `GrantMoney`, `GrantReputation`, and `RemoveReputation`.

### Existing Patterns
- Gameplay input is bound in `AEMRPlayerCharacter` and forwarded to `AEMRPlayerController` for UI orchestration.
- Runtime menus use CommonUI activatable widgets pushed/removed through `UEMRUIManagerSubsystem`.
- Run progression and upgrade state are authoritative in GameMode/GameState and replicated outward.
- Hub upgrade offers are generated/applied in `AEMRHubGameMode`; active upgrades are tracked on `AEMRNightShiftGameState`.
- Hub “upgrade selection phase” likely maps to the replicated Hub decision stage (`UpgradeVoting`) in `AEMRNightShiftGameState`.
- There is at least one existing explicit Nightshift test hook (`ForceNightShiftFailureByReputationForTests`) in `AEMRNightShiftGameMode`.
- No obvious existing cheat-manager/console-command based dev-tools framework was found in `Source/LOD` (based on quick scan).

### Terminology
- `Hub`: Between-nightshift phase where players select the next Nightshift and vote on upgrades.
- `Nightshift`: Main gameplay phase (`InNightShift`) managed by `AEMRNightShiftGameMode`.
- `Hub Upgrade Vote` / `UpgradeVoting`: Hub stage where offered upgrades are voted on and a winner is applied.
- `RunGS` / `AEMRNightShiftGameState`: Replicated run-state source for revenue, reputation, run phase, hub decision stage, and active upgrades.
- `TotalRevenue` / `Reputation`: Team economy values surfaced via the run game state / team attributes.

---

## Technical Specs

### Architecture Decision
- Implement this as an in-project runtime feature inside the existing `LOD` module (not a plugin).
- Rationale:
  - It needs direct integration with existing `AEMRPlayerCharacter` input binding, `AEMRPlayerController` UI orchestration, and Hub/Nightshift `GameMode` authority paths.
  - A plugin would add packaging/module overhead without reducing coupling to the authoritative gameplay classes for this first version.
  - We can keep coupling controlled by adding small explicit dev hooks on GameModes and routing all requests through typed controller RPCs.

### Affected Files
- `specs/dev-tools.md` (this spec; technical plan / validation history)
- `Source/LOD/Public/Developer/EMRDeveloperToolsTypes.h` (new)
- `Source/LOD/Public/UI/Dev/EMRDeveloperToolsWidget.h` (new)
- `Source/LOD/Private/UI/Dev/EMRDeveloperToolsWidget.cpp` (new)
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Public/Framework/EMRHubGameMode.h`
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
- `Content/.../Input/IA_ToggleDevTools.uasset` (new input action asset; exact folder chosen by user)
- `Content/.../*.uasset` existing gameplay input mapping context asset referenced by `AEMRPlayerCharacter::GameplayInputMappingContext` (editor update to map the new action)
- Player-character Blueprint/Class Defaults asset that assigns `ToggleDeveloperToolsInputAction` (editor update; exact asset path depends on project content organization)

### Data Structures
```cpp
// Source/LOD/Public/Developer/EMRDeveloperToolsTypes.h
UENUM(BlueprintType)
enum class EEMRDeveloperToolAction : uint8
{
    SpawnPatient,
    WinNightShift,
    LoseNightShift,
    EarnRevenue1000,
    EarnReputation10,
    LoseReputation10,
    SpeedUpGameX2,
    SlowDownGameX2,
    RerollHubUpgrades,
    GiveSpecificUpgrade
};

USTRUCT(BlueprintType)
struct FEMRDeveloperToolActionRequest
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "EMR|DevTools")
    EEMRDeveloperToolAction Action = EEMRDeveloperToolAction::SpawnPatient;

    // Used only for GiveSpecificUpgrade in v1.
    UPROPERTY(BlueprintReadWrite, Category = "EMR|DevTools")
    FGameplayTag UpgradeTag;
};

USTRUCT(BlueprintType)
struct FEMRDeveloperToolActionResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    EEMRDeveloperToolAction Action = EEMRDeveloperToolAction::SpawnPatient;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    bool bSuccess = false;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    FString Message;
};

USTRUCT(BlueprintType)
struct FEMRDeveloperToolUpgradeOption
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    FGameplayTag UpgradeTag;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    FName UpgradeId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|DevTools")
    FString DisplayLabel;
};
```

```cpp
// Source/LOD/Public/UI/Dev/EMRDeveloperToolsWidget.h
UCLASS()
class LOD_API UEMRDeveloperToolsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    void InitializeForController(AEMRPlayerController* InOwningController);
    void ApplyActionResult(const FEMRDeveloperToolActionResult& Result);
    void ApplyUpgradeOptions(const TArray<FEMRDeveloperToolUpgradeOption>& InOptions);

private:
    void EnsureWidgetHierarchy();
    void RebuildUpgradeCombo();
    void RequestAction(EEMRDeveloperToolAction Action, FGameplayTag OptionalUpgradeTag = FGameplayTag());
    void SetStatusMessage(const FString& InMessage, bool bWasSuccess);

    UFUNCTION() void HandleSpawnPatientClicked();
    UFUNCTION() void HandleWinNightShiftClicked();
    UFUNCTION() void HandleLoseNightShiftClicked();
    UFUNCTION() void HandleEarnRevenueClicked();
    UFUNCTION() void HandleEarnReputationClicked();
    UFUNCTION() void HandleLoseReputationClicked();
    UFUNCTION() void HandleSpeedUpClicked();
    UFUNCTION() void HandleSlowDownClicked();
    UFUNCTION() void HandleRerollUpgradesClicked();
    UFUNCTION() void HandleGiveSpecificUpgradeClicked();
    UFUNCTION() void HandleRefreshUpgradeListClicked();

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRPlayerController> CachedOwningEMRPlayerController;

    UPROPERTY(Transient)
    TObjectPtr<UScrollBox> RootScrollBox = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> RootVerticalBox = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> UpgradeComboBox = nullptr;

    TArray<FEMRDeveloperToolUpgradeOption> UpgradeOptions;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h (additions)
UFUNCTION(Server, Reliable)
void Server_RequestDeveloperToolAction(const FEMRDeveloperToolActionRequest& Request);

UFUNCTION(Server, Reliable)
void Server_RequestDeveloperToolUpgradeOptions();

UFUNCTION(Client, Reliable)
void Client_ReceiveDeveloperToolActionResult(const FEMRDeveloperToolActionResult& Result);

UFUNCTION(Client, Reliable)
void Client_ReceiveDeveloperToolUpgradeOptions(const TArray<FEMRDeveloperToolUpgradeOption>& Options);

void ToggleDeveloperTools();

private:
void ShowDeveloperTools();
void HideDeveloperTools();
void NotifyDeveloperToolResult_Local(const FEMRDeveloperToolActionResult& Result);
bool ExecuteDeveloperToolAction_Server(const FEMRDeveloperToolActionRequest& Request, FEMRDeveloperToolActionResult& OutResult);
bool ApplyDeveloperEconomyDelta_Server(float RevenueDelta, float ReputationDelta, FString& OutError) const;
bool ApplyDeveloperTimeDilationScale_Server(float Multiplier, FString& OutMessage) const;
bool CollectDeveloperUpgradeOptions_Server(TArray<FEMRDeveloperToolUpgradeOption>& OutOptions, FString& OutError) const;
UEMRDeveloperToolsWidget* GetActiveDeveloperToolsWidget() const;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|DevTools")
TSubclassOf<UEMRDeveloperToolsWidget> DeveloperToolsWidgetClass;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|DevTools")
int32 DeveloperToolsWidgetZOrder = 200;

UPROPERTY(Transient)
TObjectPtr<UEMRDeveloperToolsWidget> ActiveDeveloperToolsWidget = nullptr;
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h (additions)
void HandleToggleDeveloperToolsInput(const FInputActionValue& InputActionValue);

UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> ToggleDeveloperToolsInputAction = nullptr;
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h (additions)
UFUNCTION(BlueprintCallable, Category="EMR|Tests")
void ForceNightShiftSuccessForTests();

bool ApplyRunUpgradeStackForTests(FGameplayTag UpgradeTag, int32 StackDelta, FString& OutMessage);
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h (additions)
bool RerollActiveHubUpgradeVoteOffersForTests(FString& OutMessage);
bool ApplySpecificRunUpgradeForTests(FGameplayTag UpgradeTag, FString& OutMessage);
bool CollectRunUpgradeOptionsForTests(TArray<FEMRDeveloperToolUpgradeOption>& OutOptions, FString& OutMessage) const;
```

### Implementation Steps
1. Add shared dev-tools request/result types.
- Create `EMRDeveloperToolsTypes.h` with typed action enum, request/result structs, and upgrade option struct.
- Keep this header engine/runtime-only (no editor-only types).

2. Add a code-only runtime dev-tools widget (no required UMG asset for v1).
- Implement `UEMRDeveloperToolsWidget` as a `UUserWidget` that builds its hierarchy in C++ using `WidgetTree`.
- Use standard UMG controls (`UScrollBox`, `UVerticalBox`, `UButton`, `UTextBlock`, `UComboBoxString`) so the feature is usable without authoring a widget Blueprint.
- Provide a status line for success/error feedback.
- Use fixed dedicated buttons for the fixed 9 direct actions and one combo-box + button pair for “Give specific upgrade” (avoids dynamic `UButton::OnClicked` sender-routing complexity in v1).
- Use a combo-box + action button for “Give specific upgrade” (simple list requirement).

3. Add local dev-tools UI toggle and RPC plumbing in `AEMRPlayerController`.
- Add local-only `ToggleDeveloperTools` / `ShowDeveloperTools` / `HideDeveloperTools`.
- In controller constructor, default `DeveloperToolsWidgetClass = UEMRDeveloperToolsWidget::StaticClass()` (still editor-overridable).
- Create widget with `CreateWidget<UEMRDeveloperToolsWidget>` and `AddToViewport(DeveloperToolsWidgetZOrder)`.
- Reuse existing local-controller checks pattern (same style as reticle/game menu helpers).
- Add server RPC `Server_RequestDeveloperToolAction` and client RPC result callback.
- Add server RPC `Server_RequestDeveloperToolUpgradeOptions` and client RPC list callback.
- On client result receipt, forward to widget + on-screen debug text (`Debug::Print`) for immediate feedback.

4. Bind a new gameplay input action in `AEMRPlayerCharacter`.
- Add `ToggleDeveloperToolsInputAction` property and optional binding in `SetupPlayerInputComponent`.
- Forward to `AEMRPlayerController::ToggleDeveloperTools()` with local-controller guard, matching `ToggleGameplayMenu` pattern.
- Do not require the action to exist for compilation (optional bind if asset is not assigned yet).

5. Implement authoritative dev-tool action execution in `AEMRPlayerController`.
- Route all action requests through one server dispatcher function with switch on `EEMRDeveloperToolAction`.
- Resolve context from authority world (`AEMRHubGameMode`, `AEMRNightShiftGameMode`, `AEMRNightShiftGameState`, `UEMRNightShiftSpawnSubsystem`).
- For each action:
  - `SpawnPatient`: valid only in Nightshift with spawn subsystem present; call `RequestImmediateSpawn()`.
  - `WinNightShift`: valid only in Nightshift; call new `AEMRNightShiftGameMode::ForceNightShiftSuccessForTests()`.
  - `LoseNightShift`: valid only in Nightshift; call existing `ForceNightShiftFailureByReputationForTests()`.
  - `EarnRevenue1000`: apply `GrantMoney` effect (+1000) through Team ASC + `UEMREconomySystemGenerics`.
  - `EarnReputation10`: apply `GrantReputation` effect (+10).
  - `LoseReputation10`: apply `RemoveReputation` effect using existing set-by-caller pattern (negative magnitude same as current Nightshift penalty usage).
  - `SpeedUpGameX2`: multiply global time dilation by `2.0`.
  - `SlowDownGameX2`: multiply global time dilation by `0.5`.
  - `RerollHubUpgrades`: valid only in Hub `UpgradeVoting`; call new HubGameMode dev hook.
  - `GiveSpecificUpgrade`: valid in Hub only for v1; call new HubGameMode dev hook using requested upgrade tag.
- Every branch returns a structured success/failure result string (no silent failures).

6. Add explicit dev hooks in `AEMRNightShiftGameMode` for safe authoritative behavior.
- Add `ForceNightShiftSuccessForTests()`:
  - Authority-only.
  - Validate `RunGS` and `RunPhase == InNightShift`.
  - Ensure a win condition by raising total revenue to at least current cycle quota (`SetTotalRevenue(Max(Current, Quota))`).
  - Call `NotifyNightShiftFinished()` to end the Nightshift through the normal finish flow.
- Add `ApplyRunUpgradeStackForTests(...)`:
  - Authority-only.
  - Validate tag and `RunGS`.
  - Call `RunGS->AddActiveRunUpgradeStack`.
  - If currently `InNightShift`, call existing protected `ApplyRunUpgradesToNightShiftActors()` so runtime actor state reflects the upgrade immediately.

7. Add explicit dev hooks in `AEMRHubGameMode` for upgrade reroll/grant/list.
- `CollectRunUpgradeOptionsForTests(...)`:
  - Load from `RunUpgradePool` (same source as upgrade vote generation).
  - Return unique valid-tag upgrades with display label derived from `DisplayName`, fallback to `UpgradeId`/asset name.
- `ApplySpecificRunUpgradeForTests(FGameplayTag UpgradeTag, ...)`:
  - Authority-only, validate `RunGS`, valid tag, and presence in `RunUpgradePool`.
  - Call `RunGS->AddActiveRunUpgradeStack(UpgradeTag, 1)`.
  - Do not trigger travel or alter the current vote winner automatically.
- `RerollActiveHubUpgradeVoteOffersForTests(...)`:
  - Authority-only.
  - Valid only when `RunGS->GetHubDecisionStage() == UpgradeVoting`, vote is active, and `PendingNightShiftSelectionForVote` is valid.
  - Regenerate upgrade offers for the same pending Nightshift selection.
  - Reset vote counts, voter map, vote timer, and replicated `FEMRHubUpgradeVoteState`.
  - Keep stage as `UpgradeVoting` and preserve pending Nightshift selection.

8. Refactor Hub upgrade-vote offer generation just enough to support reroll safely.
- Extract the reusable “build/apply upgrade vote offers for selected Nightshift” logic from `StartHubUpgradeVote(...)` into a private helper (or equivalent internal path).
- Reuse the helper from both `StartHubUpgradeVote(...)` and `RerollActiveHubUpgradeVoteOffersForTests(...)`.
- Preserve all existing filtering rules (max purchases, map capacity caps, item-dispenser sales threshold, unique tags).

9. Upgrade list refresh flow in the widget.
- On widget open (`NativeConstruct` / controller init), request upgrade options from server.
- Add a “Refresh Upgrades” button to reload the simple list if the player opens dev tools before Hub upgrade context is ready.
- When upgrade list request fails (e.g., not in Hub), show status message and leave combo-box empty.

10. Editor wiring for input action (mandatory follow-up).
- Create `IA_ToggleDevTools` input action asset.
- Add mapping to the gameplay IMC used by the player character.
- Assign `ToggleDeveloperToolsInputAction` in the player-character Blueprint defaults.
- No widget asset is required for v1 because the dev-tools panel is code-built.

### WorldEvents
- No new GameplayMessageSubsystem / “WorldEvent” publisher is introduced for v1.
- Authoritative state mutations use existing systems:
  - GameMode methods for Nightshift/Hub progression actions.
  - `AEMRNightShiftGameState` setters / upgrade-stack APIs.
  - Team ASC + economy GameplayEffects for revenue/reputation changes.
  - World settings/global time dilation for game speed.
- Cross-system signal documentation:
  - Publisher: `UEMRDeveloperToolsWidget` (local UI) -> Signal: local button click -> Subscriber: `AEMRPlayerController` (local client, game thread).
  - Publisher: `AEMRPlayerController` (client) -> Signal: `Server_RequestDeveloperToolAction` RPC -> Subscriber: `AEMRPlayerController` (server authority).
  - Publisher: `AEMRPlayerController` (server) -> Signal: `Client_ReceiveDeveloperToolActionResult` RPC -> Subscriber: `AEMRPlayerController` + `UEMRDeveloperToolsWidget` (owning client).
  - Publisher: `AEMRPlayerController` (server) -> Signal: `Client_ReceiveDeveloperToolUpgradeOptions` RPC -> Subscriber: `UEMRDeveloperToolsWidget` (owning client).

### Critical Constraints
- All gameplay-affecting dev-tool actions must execute on the server (`HasAuthority()` path).
- UI must remain non-authoritative; it only sends requests and displays results.
- Feature must remain available in PIE and packaged builds (no `#if WITH_EDITOR` gating around the core functionality).
- Keep controller-to-GameMode coupling limited to explicit dev-hook methods; do not access Hub/Nightshift private internals directly from `AEMRPlayerController`.
- `RerollHubUpgrades` must only succeed during Hub `UpgradeVoting` stage and must fail clearly otherwise.
- `WinNightShift` / `LoseNightShift` must end the Nightshift through existing authoritative finish/failure flows (not a client-only shortcut).
- New editor-exposed `UPROPERTY` fields must use parent category `EMR`.

### Edge Cases
- Dev tools opened before `AEMRNightShiftGameState` exists: show panel and report unavailable actions until state becomes available.
- Player presses dev action during travel (`PendingTravelURL` set / seamless travel in progress): return failure to avoid mutating transitioning state.
- Economy config not loaded (`UEMREconomySystemGenerics` missing): revenue/reputation actions fail with explicit message.
- Nightshift spawn subsystem absent (wrong map/phase): `SpawnPatient` fails clearly.
- `SpeedUp/SlowDown` produces extremely small or large time dilation due repeated stacking: allowed per requirement, but action result should report the current applied value.
- `GiveSpecificUpgrade` selected with empty combo / stale tag: fail clearly without mutation.
- `ActiveRunUpgradeStacks` is not directly replicated to clients; client UI must not assume accurate stack counts without server-confirmation message.
- Hub reroll invoked when there is no pending selected Nightshift (unexpected state): fail and leave current vote unchanged.
- Listen server local player may trigger both local UI and server path in same process: keep local-controller and authority checks explicit to avoid duplicate execution.

### Acceptance Criteria
- Any player can open/close the dev-tools panel via a dedicated input action in PIE and packaged builds.
- Panel exposes the 10 requested actions, including a simple upgrade list for “Give specific upgrade”.
- Every action returns immediate visible success/failure feedback.
- Nightshift-only actions fail clearly in non-Nightshift contexts; Hub-only actions fail clearly outside valid Hub context.
- `LoseNightShift` uses the reputation-failure path and ends the Nightshift.
- `WinNightShift` ends the Nightshift through the normal authoritative finish flow with a forced win condition.
- `RerollHubUpgrades` only works during `UpgradeVoting` and refreshes the active upgrade offers/timer state for the same pending Nightshift selection.
- Revenue/reputation dev actions use the existing Team ASC + economy effect patterns (not client-side direct value hacks).

## Assumptions
- [x] Existing API surface compiles for immediate spawn (`UEMRNightShiftSpawnSubsystem::RequestImmediateSpawn`), economy effects via Team ASC, nightshift failure hook, and `UGameplayStatics` global time dilation calls.
- [x] A code-only `UUserWidget` dev panel is a viable v1 path (existing runtime-built widget precedent + Round 2 compile validation for `WidgetTree`/`UButton`/`UComboBoxString` APIs).
- [ ] Global time dilation changes initiated on the server replicate/behave consistently for all clients in multiplayer packaged sessions without extra per-client RPC correction.
- [ ] `NotifyNightShiftFinished()` called after forcing quota satisfaction is sufficient to guarantee the intended “win” branch under all Nightshift states (including non-overtime edge timing).
- [ ] Refactoring Hub upgrade-vote offer generation into a reusable helper can be done without behavior regression in the normal non-dev path.
- [ ] The chosen player-character Blueprint/content path for `ToggleDeveloperToolsInputAction` is writable/available for editor wiring.
- [ ] `GiveSpecificUpgrade` being Hub-only in v1 is acceptable UX (Nightshift context will show explicit “unavailable” feedback).

## Rejected Approaches

### Approach: Implement as a separate plugin module first
**Tried**: Evaluated a plugin-based dev-tools module to maximize separation.  
**Failed because**: v1 still requires direct integration with current player input bindings, runtime UI ownership, and private/protected Hub/Nightshift flow details; pluginization adds setup overhead without reducing the hard coupling points.  
**Lesson**: Start in-module with explicit dev hooks and typed interfaces, then extract later if the feature expands.

### Approach: Console commands / CheatManager only (no UI)
**Tried**: Considered implementing all actions as console/cheat commands.  
**Failed because**: The requirement is explicitly a button list that is easily accessible in PIE and packaged builds for all players.  
**Lesson**: Keep console/cheat routes optional; the primary interface must be in-game UI buttons.

### Approach: Let `AEMRPlayerController` directly manipulate Hub upgrade-vote internals
**Tried**: Considered controller-side casts and direct access to pending selection / vote state internals for reroll behavior.  
**Failed because**: Required data (`PendingNightShiftSelectionForVote`, vote timer/voter caches) is private to `AEMRHubGameMode`, and bypassing encapsulation would be brittle even if made public.  
**Lesson**: Add small explicit HubGameMode dev hooks and keep authority logic localized there.

### Approach: Require a UMG Widget Blueprint for the first version
**Tried**: Considered a CommonUI/UMG asset-first implementation for styling and layout.  
**Failed because**: v1 primarily needs functionality, and a required widget asset increases editor dependency before the action logic is validated.  
**Lesson**: Use a code-built `UUserWidget` for v1; upgrade to a styled widget asset later if needed.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-focused prototype file (`Source/LOD/Private/Tests/EMRDevToolsPrototype.cpp`) exercising existing API composition for:
- immediate patient spawn (`UEMRNightShiftSpawnSubsystem::RequestImmediateSpawn`)
- Team ASC economy effects (`GrantMoney`, `GrantReputation`, `RemoveReputation`)
- Nightshift public hooks (`NotifyNightShiftFinished`, `ForceNightShiftFailureByReputationForTests`)
- global time dilation (`UGameplayStatics::Get/SetGlobalTimeDilation`)  
**Worked**:
- Targeted Rider rebuild of the temporary prototype file succeeded (no compile errors surfaced by Rider build tool).
- Existing API surface is sufficient for spawn/economy/nightshift-failure/time-dilation actions without introducing new subsystem dependencies.
- Confirms the controller can use existing Team ASC + economy effect patterns instead of client-side direct attribute hacks.  
**Failed**:
- Prototype did not cover UI widget construction/runtime behavior.
- Prototype did not validate Hub reroll / give-specific-upgrade because those need new explicit `AEMRHubGameMode` dev hooks.
- Rider build diagnostics were limited in this environment (success status returned, but detailed compiler messages unavailable).  
**Wrong Assumptions**:
- None invalidated in this round.  
**Spec Changes**:
- Locked the decision to add explicit dev hooks on `AEMRHubGameMode` / `AEMRNightShiftGameMode` rather than overloading controller responsibilities.
- Confirmed server-side economy mutations should use existing GAS effect patterns.

### Round 2
**Tested**: Temporary compile-focused widget prototype file (`Source/LOD/Private/Tests/EMRDevToolsWidgetPrototype.cpp`) that builds a runtime UMG hierarchy in C++ using `WidgetTree` + `UScrollBox` + `UVerticalBox` + `UButton` + `UTextBlock` + `UComboBoxString`.  
**Worked**:
- Targeted Rider rebuild of the widget prototype file succeeded.
- `WidgetTree->ConstructWidget<>()` + runtime root assignment works with the planned control set.
- `UComboBoxString` simple-list API (`ClearOptions`, `AddOption`, `SetSelectedIndex`) composes cleanly for the upgrade selector requirement.  
**Failed**:
- Prototype did not validate click-binding behavior (`OnClicked` delegates) or final interaction flow inside a real `UEMRDeveloperToolsWidget` instance.
- Prototype did not validate visual layout/readability in runtime.  
**Wrong Assumptions**:
- None invalidated in this round.  
**Spec Changes**:
- Kept the code-only widget decision for v1.
- Locked the v1 UI interaction model to fixed direct-action buttons + combo-box selection for specific upgrade (instead of a generic dynamic button list).

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added initial Technical Specs, assumptions, rejected approaches, and prototype validation round 1 (compile-focused API validation).
- `v0.3` - Refined v1 UI structure (fixed buttons + combo-box), added controller default widget-class fallback, and recorded prototype validation round 2 for runtime-built UMG APIs.
