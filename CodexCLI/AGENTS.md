# CodexCLI – Agent Notes

This folder contains the configuration for the agents and commands used by CodexCLI.

## Purpose
Provide the global guidance needed for CodexCLI to function without duplicating rules already defined in the agent or command files.

## Structure
- `agents/`: optional role or agent definitions used by custom workflows.
- `commands/`: orchestrators and workflows (e.g., `feature.md`, `push.md`).
- `ARCHITECTURE.md`: technical overview of the project.


## Global rules
- Files in `agents/` and `commands/` are the source of truth for detailed behavior. **Do not repeat those rules here.**
- Keep this note short and focused on high-level folder guidance.
- Keep additions generic and compatible with existing commands.
- When Unreal Engine API behavior is uncertain, consult the local UE source at `K:\GameDev\UE_5.7` before deciding on an approach.

## When to edit this folder
- Add a new agent: create a file in `agents/` and update the orchestrator if needed.
- Add a new command: create a file in `commands/` following the YAML front-matter + instructions format.
- Avoid inserting generic execution rules here; they belong in the relevant agent/command file.
