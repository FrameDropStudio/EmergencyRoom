# Multiplayer End-to-End Testing Plan

This document describes how to exercise the cooperative emergency-room gameplay with automated multi-client sessions. It focuses on Unreal 5.6 tooling so the game can be tested without manual human players.

## Goals
- Spin up a dedicated server plus multiple automated clients to cover full run flows (Hub → NightShift selection → Garde → failure/success → return).
- Drive gameplay using deterministic bot inputs that simulate human coordination (movement, interactions, ability usage via GAS).
- Produce repeatable logs and assertions for success criteria (reputation, patient quotas, revenue accumulation, end-of-run branching).

## Tooling Overview
- **Gauntlet**: orchestrates dedicated server + N clients; supports scripted steps per client role.
- **Functional Tests**: in-map tests to validate transitions, quotas, and failure modes with assertions.
- **Automation Spec (C++)**: optional layer to coordinate cross-map travel and gather results from GameState/ProgressionSubsystem.
- **Replay capture**: turn on network replays during Gauntlet runs for later debugging.

### Built-in automation helpers (implemented)
- **Exec driver**: `UEMRTestDriverSubsystem` exposes commands callable from console/Gauntlet:
  - `EMR_Test_SelectNightShiftByIndex <OfferIndex>`: forces hub selection using current offers.
  - `EMR_Test_FinishNightShift`: immediately triggers NightShift completion.
  - `EMR_Test_ForceReputationDrop <Delta>`: simulates abandon/failure by subtracting reputation.
  - `EMR_Test_LogRunState`: dumps authoritative run stats for diagnostics.
- **Test bots**: pass `-TestBots` on clients to attach `UEMRTestBotComponent` that auto-selects the first offer in hub and repeatedly calls waiting patients during NightShift runtime.
- **Gauntlet controller**: `UEMRGauntletController` issues the above exec commands to progress hub → NightShift → finish without UI interactions.

## Map and Flow Coverage
1. **Hub cycle start**
   - Load Hub map with server + 3 clients.
   - Validate run restoration/initialization (ProgressionSubsystem phase `Hub`).
   - Select NightShift via scripted widget interaction or console command binding that mirrors UI selection.
2. **Travel to Garde**
   - Ensure server initiates seamless travel to the selected Garde map; clients confirm `OnPostLogin` and `OnSeamlessTravelFinished` events.
   - Verify `GameState` received restored state (revenues, quotas, budgets) from subsystem.
3. **Runtime Garde loop**
   - Spawn patient pools and tick difficulty scaling; bots use ability inputs:
     - Move to triage zones.
     - Use GAS abilities to treat/route patients (press mapped input actions).
     - Handle abandon flow by leaving patients unattended to trigger reputation loss.
   - Assertions: revenue accumulation, patient abandon counter, reputation thresholds.
4. **End of Garde**
   - Trigger quota success and failure branches:
     - Success: meet revenue/quota before timer; expect summary UI, state saved, travel back to Hub.
     - Failure: drop reputation below threshold; expect fail summary and run termination.
5. **Final mission / run end**
   - For runs entering mission finale, repeat with finale map and ensure end-of-run screen triggers; collect accumulated stats.

## Bot Input Strategy
- Implement a **GAS-driven AIController** or **Gameplay Ability** that mirrors player inputs:
  - Move using pathing to key interactable actors (triage desk, beds, lab).
  - Activate abilities via `AbilitySystemComponent->TryActivateAbilityByClass` on timers to mimic human cadence.
  - Respond to blackboard goals broadcast by the server (e.g., new patient spawned, quota shortfall, reputation danger).
- Expose a console flag (`-TestBots`) to spawn these controllers instead of default player controllers during automation runs.
- For UI interactions (Hub selection, summaries), expose server RPCs or console exec functions that simulate widget button presses so bots can progress without viewport input.

## Automation Implementation Steps
1. **Gauntlet test class** (`Plugins/Gauntlet/Source/...`)
   - Derive from `UGauntletTestController`.
   - Start dedicated server with travel to Hub map.
   - Spawn 3 clients; assign roles (Leader selects shift, two responders focus on treatment).
   - Implement `TickTest` to drive per-phase logic using RPC helpers and to check assertions.
2. **Functional Test actors** (`Content/Tests/`)
   - Create blueprint functional tests for:
     - Run initialization & progression state.
     - Reputation loss on patient abandon.
     - Quota success path.
   - Each test exposes `AssertTrue/AssertEqual` nodes that Gauntlet can trigger via console commands.
3. **Server-side helpers**
   - Add exec functions on `GameMode` or a dedicated `UTestDriverSubsystem` to:
     - Force NightShift selection by ID.
     - Skip timers to accelerate end-of-garde.
     - Query progression state for assertions (revenues, quotas, reputation).
4. **Continuous Integration Hook**
   - Add a CI step that runs Gauntlet headless:
     ```bash
     # Example command (adjust paths/targets)
     RunGauntlet.sh -UnrealRoot="/path/to/Engine" \
       -Test=E2E.EmergencyRoom.MultiClient \
       -Role=Server -Role=Client -Role=Client -Role=Client \
       -Map=/Game/Maps/Hub \
       -Log -ResumeOnFailure=false -AllowStdOutLog
     ```
   - Artifacts: logs per role, replay files, JSON summary of assertions.

## Metrics and Outputs
- **Logs**: per-role logs tagged with player index and phase.
- **JSON Summary**: Gauntlet result file including assertion outcomes and key metrics (revenue, reputation, patients treated/abandoned).
- **Replays**: network replays for visual debugging when a test fails.
- **Perf counters**: optional stat capture (`stat unitgraph`, `stat net`) during runs to monitor network stability under bot load.

## Extending Coverage
- Add variant tests with higher patient density and different NightShift selections to stress difficulty scaling.
- Simulate disconnect/reconnect by terminating one client mid-run and validating slot rejoin behavior.
- Run with packet loss emulation (`-PktLag`, `-PktLoss`) to ensure GAS ability replication tolerates adverse network conditions.

## Maintenance Tips
- Keep bot behaviors data-driven (behavior trees or data assets) so they evolve with gameplay changes.
- Ensure test-only exec functions are gated by `WITH_EDITOR` or automation flags to avoid shipping in builds.
- When new features are added (new abilities, patient types, maps), add corresponding functional tests and extend the Gauntlet script to cover them.

## Implémentation pas-à-pas dans Unreal
1) **Vérifier que le code est au bon endroit**
   - Les classes sont déjà dans le module `LOD` :
     - Subsystem d’exec : `Source/LOD/Public/Subsystems/EMRTestDriverSubsystem.h` et `.cpp` (instance GameInstance, commandes console).
     - Bot d’automatisation : `Source/LOD/Public/Automation/EMRTestBotComponent.h` et `.cpp` (component ajouté côté client local avec `-TestBots`).
     - Contrôleur Gauntlet : `Source/LOD/Public/Automation/EMRGauntletController.h` et `.cpp` (scripts de test côté Gauntlet).
   - Le `LOD.Build.cs` référence déjà les modules Automation/Gauntlet/FunctionalTesting lorsque *DeveloperTools* ou une configuration non-shipping est ciblée.

2) **Regénérer les fichiers projet**
   - Dans l’éditeur ou via `GenerateProjectFiles.bat`/`.sh`, regénérez le projet pour que les nouveaux headers/cpp soient pris en compte.
   - Ouvrez ensuite l’éditeur et assurez-vous que le module `LOD` compile (Build → Build Solution ou `UnrealEditor-Cmd` avec `-run=Cook` est optionnel pour tester la compilation).

3) **Activer le composant bot côté clients**
   - Le `AEMRPlayerController` attache automatiquement `UEMRTestBotComponent` **uniquement** quand le jeu est lancé avec le flag `-TestBots` sur la ligne de commande du client.
   - Exemple (client autonome) :
     ```bash
     ./UnrealEditor.exe Moba.uproject -game -TestBots -windowed -ResX=1280 -ResY=720
     ```
   - En Gauntlet, ajoutez `-TestBots` dans les rôles client de votre `Gauntlet.Automation.cs` ou dans les paramètres de ligne de commande passés aux rôles.

4) **Utiliser les commandes console/exec**
   - Toutes les commandes sont exposées via `UEMRTestDriverSubsystem` et fonctionnent en non-shipping (PIE, Editor, Development, Test) :
     - `EMR_Test_SelectNightShiftByIndex <Index>` : sélectionne une offre de garde dans le hub.
     - `EMR_Test_FinishNightShift` : termine immédiatement la garde en cours.
     - `EMR_Test_ForceReputationDrop <Delta>` : baisse la réputation d’équipe.
     - `EMR_Test_LogRunState` : journalise l’état serveur (phase, budget, revenus, réputation, temps restant).
   - Vous pouvez les appeler dans la console (client local ou serveur dédié avec `Log` ouvert) ou depuis Gauntlet via `Controller.SendCommand`.

5) **Brancher le contrôleur Gauntlet**
   - La classe `UEMRGauntletController` (dans `Source/LOD/Public/Automation`) sert de point d’entrée pour vos tests E2E :
     - Elle enchaîne la sélection d’une garde puis force sa fin à l’aide des exec ci-dessus.
     - Ajoutez un test Gauntlet (p. ex. `E2E.EmergencyRoom.MultiClient`) qui instancie ce contrôleur :
       ```csharp
       public class E2E_EmergencyRoom_MultiClient : GauntletTest
       {
           public override bool RunTest(GauntletTestContext Context)
           {
               var controller = Context.CreateController<UEMRGauntletController>();
               controller.SetRoleCount(serverCount: 1, clientCount: 3);
               controller.SetInitialMap("/Game/Maps/Hub");
               return controller.Run();
           }
       }
       ```
     - Lancer depuis la racine du moteur/Unreal :
       ```bash
       RunGauntlet.sh -UnrealRoot="/path/to/Engine" -Test=E2E.EmergencyRoom.MultiClient -Map=/Game/Maps/Hub -Role=Server -Role=Client -Role=Client -Role=Client -Log
       ```

6) **Scénarios typiques pour valider le flux**
   - **Validation manuelle rapide** :
     1. Lancez un serveur dédié :
        ```bash
        ./UnrealEditor-Cmd.exe Moba.uproject /Game/Maps/Hub?listen -server -log
        ```
     2. Lancez un client avec bots :
        ```bash
        ./UnrealEditor.exe Moba.uproject 127.0.0.1 -game -TestBots -log
        ```
     3. Dans la console (serveur ou client), tapez `EMR_Test_LogRunState` pour vérifier l’état, puis `EMR_Test_SelectNightShiftByIndex 0` si la sélection ne s’est pas faite, et enfin `EMR_Test_FinishNightShift` pour conclure la garde.
   - **Flux de réputation** : en garde, utilisez `EMR_Test_ForceReputationDrop 25` pour déclencher un échec et vérifier le résumé d’échec.

7) **Points d’attention**
   - Les commandes exec et le bot ne sont actifs que hors build Shipping (`IsAutomationAllowed`).
   - Le bot se contente d’appeler les patients en attente : pour un comportement plus riche, branchez un Behavior Tree sur un AIController custom ou étendez `UEMRTestBotComponent`.
   - Si vous ajoutez de nouvelles offres ou widgets de sélection, conservez `Server_SelectNightShiftByIndex` pour la compatibilité des tests.
