# Automation Harness Usage

This guide explains how to drive the end-to-end patient loop automatically using the automation harness introduced for EMR.

## Prerequisites
- The server must own the automation flow (commands are server-only).
- The `LOD` module must be loaded (game runtime).
- Ensure your automation scenario asset is cooked or available in the editor content paths.

## Creating an Automation Scenario asset
1. In the Content Browser, create a **Primary Data Asset** of class `EMRAutomationScenario` (`LOD` module).
2. Fill the fields:
   - **ScenarioTag**: unique gameplay tag used to identify the scenario from console commands.
   - **RunsToExecute**: number of full patient loops to replay before stopping.
   - **ExpectedAutomationBots**: number of player controllers to automate; one driver is attached per controller.
   - **DelayBetweenRuns**: pause (seconds) between completed runs.
   - **PatientProfileTags** (optional): gameplay tags to bias patient selection for this scenario.
   - **ExamSteps**: list of exam gameplay tags to trigger during the Exams phase (e.g., `Gameplay.Exam.Radiology`).
3. Save the asset. Note its asset path (e.g., `/Game/Automation/Scenarios/Auto_Default.Auto_Default`).

## Setting a default scenario
If you want a default scenario when no path is provided:
1. Open **Project Settings → Game Instance → Automation Harness Subsystem** (or select your `GameInstance` blueprint that owns `UEMRAutomationHarnessSubsystem`).
2. Set **DefaultScenario** to your scenario asset soft reference. This is used when `StartAutomationRun` is called without parameters.

## Starting an automation run (console)
Use these exec commands from the **server** console (PIE or dedicated server):

- `StartAutomationRun` — runs the default scenario set on the subsystem.
- `StartAutomationRun <AssetPath>` — loads a specific scenario by asset path. Example:
  - `StartAutomationRun /Game/Automation/Scenarios/Auto_Default.Auto_Default`

When invoked, the subsystem:
1. Loads the scenario (default or from the provided path).
2. Attaches/creates `UEMRAutomationDriverComponent` on each connected `AEMRPlayerController`.
3. Each driver begins executing `RunsToExecute` patient loops, driving the phases:
   - Call patient → Reception → Exams (plays each `ExamSteps` tag) → Treatment → Exit.
4. At the end of each loop, a snapshot (timing + notes) is recorded for reporting.

## Observing the run
- Watch the log output: each driver logs the gameplay tag events it sends with the `[AutomationDriver]` prefix, and the harness logs scenario start/dump messages with `[AutomationHarness]`.
- The driver ticks every 0.25s and advances automatically; no user input is required once started.

## Stopping automation
- To halt a driver early, remove/disable the `UEMRAutomationDriverComponent` on the relevant `PlayerController`, or stop ticking via code/Blueprint calling `StopAutomation()`.
- Automation stops automatically after `RunsToExecute` loops.

## Dumping reports
After runs complete (or during), call:

- `DumpAutomationReport`

This writes `Saved/AutomationLogs/AutomationReport.csv` containing rows: `RunIndex,DurationSeconds,Notes`. Notes include phase transitions and any textual markers recorded by the driver.

## Multiplayer considerations
- One driver is attached per connected `AEMRPlayerController`. Ensure you spawn/possess controllers before starting a run so the expected number of bots are available.
- All automation logic is authority-only; run the commands on the server to avoid being ignored.
