# Navigation Intent Mapping

This document explains why the project benefits from a data-driven mapping between `FGameplayTag` destination identifiers and `FNavigationTargetData` when driving AI navigation intents with the Gameplay Message Subsystem (GMS). The mapping is now loaded by `UEMRNavigationIntentSubsystem` from the `NavigationIntentMappingTable` entry on `UEMRSubsystemConfig` and pushed through the Gameplay Message Subsystem so AI controllers can react without polling.

## Why keep a `FGameplayTag -> FNavigationTargetData` table?
- **Stable identifiers, flexible targets**: AI logic and GMS channels can rely on stable gameplay tags such as `Nav.Intent.Reception` or `Nav.Intent.ExamQueue.Bloodwork`, while level designers remain free to retarget those intents to a different actor, component, or location without touching code.
- **Centralized configuration**: The table becomes the single source of truth for destinations (queues, rooms, beds, exits). When a new exam type or treatment area is added, you only add a row instead of updating every Behavior Tree or subscriber.
- **Authority-friendly**: On the server, the publisher that observes tag changes can resolve the target once from the table and send the resolved data in the GMS payload, so subscribers do not perform ad-hoc world scans. This keeps AI deterministic and avoids client-side authority leaks.
- **Runtime safety and fallbacks**: `FNavigationTargetData` can carry both a soft reference to an actor and a fallback `FVector` on the navmesh. If the actor is missing (unloaded, destroyed), AI can still move to the fallback location without crashing the Behavior Tree.
- **Extensible payloads**: As needs grow (e.g., reserving a specific queue slot or bed index), the struct can evolve to include reservation tokens, radii, or priority flags without changing the public tag used across the project.

## How it pairs with the Gameplay Message Subsystem
1. **Publish**: When a patient’s state tag changes (after reception, exam validation, treatment, or required-exam failure), the authoritative system looks up the destination in the table and publishes a GMS message (e.g., on channel `Nav.Intent.<Tag>`) containing the resolved `FNavigationTargetData` and the patient.
2. **Subscribe**: AI Controllers subscribe to channels relevant to their patient. Upon message reception, they write the target actor/location into the Blackboard and trigger movement—no polling BT services required.
3. **Maintainability**: Designers and engineers can add new flows (new exam rooms or discharge points) purely by editing data. Code that listens for tag changes and emits/consumes messages remains unchanged, limiting regression risk.

## Practical tips
- Store the table in a DataTable or config asset loaded by a `UGameInstanceSubsystem` at startup. Expose it to the editor so designers can tweak targets per map.
- Treat gameplay tags as the contract between systems (reception, queues, treatment); treat `FNavigationTargetData` as the implementation detail that can evolve alongside the level.
- Log mismatches (missing row for a tag) at startup to catch configuration gaps early, especially in multiplayer sessions where missing destinations can desync AI.
