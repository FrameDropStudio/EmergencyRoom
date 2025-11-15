# Copilot – Instructions de travail (UE 5.6 + GAS)

## Contexte & portée
- Projet Unreal Engine **5.6**, C++ + Blueprints, **Gameplay Ability System** (ASC, Abilities, GameplayEffects, GameplayCues, AttributeSets).
- Jeu **multijoueur coop FPS** inspiré de Fast Food Simulator, **thème urgences d’hôpital**.

## Style de réponse
- **Réponds en français**.
- **N’écris pas de code** tant que ce n’est **pas explicitement demandé**. Quand du code est demandé, **écris le code et les commentaires en anglais**.
- Structure recommandée quand du code est demandé :
    1) Explication (FR) courte et concrète,
    2) Mini check-list d’implémentation,
    3) Snippets **.h puis .cpp** (Epic++), includes minimum,
    4) Notes réseau/réplication GAS (authority, prediction, triggers).

## Principes d’architecture
- **Découplage** d’abord (interfaces, Data Assets, Subsystems), **data-driven** quand possible.
- Respect strict des conventions **Unreal/Epic++** (naming, const-correctness, `override/final`, `int32/float`, `enum class`, `nullptr`, includes minimum).
- **GAS-first** : états via **GameplayTags**, modifications via **GameplayEffects**, orchestration via **Abilities**, feedback via **GameplayCues**.
- **Serveur-authoritative** ; **client-prediction** seulement si utile et sécurisé ; réplication propre (`OnRep`, `GAMEPLAYATTRIBUTE_REPNOTIFY`).
- UI **event-driven** (CommonUI + **UIPolicy**/UI Manager), navigation & input mode gérés par la Policy. Aucun gameplay dans l’UI.

## Conventions & patterns
- **GameplayTags** préfixés `EMR.*` (ex. `EMR.Patient.*`, `EMR.Machine.*`, `EMR.Exam.*`, `EMR.Treatment.*`, `EMR.Symptom.*`, `EMR.Station.*`, `EMR.Resource.*`).
- **Abilities** : déclenchement par **GameplayEvent** ou **OwnedTagAdded** (Triggers), pas de logique lourde dans les `Tick`.
- **Messaging** : préférer `GameplayMessageSubsystem`/delegates ASC pour l’UI et la télémetrie interne.
- **Localization** : tous les textes en **String Tables** (clé stable, **source en anglais**, traductions via Localization Dashboard). UI → `FText`, jamais `FString`.
- **Data** : DataTable/DataAssets pour protocoles d’examens, minijeux, mapping Pathology↔Symptoms, etc.

## Accès/création de fichiers
- Si tu as besoin d’accéder/créer des fichiers **(Classe, DataTables, String Tables, assets, configs, schémas)**, **demande explicitement d’abord** : type de fichier, chemin dossier, nom attendu.
- Propose d’abord un **squelette** (noms de colonnes/keys, exemples) avant génération.

## Quand tu proposes une solution
- Explique **ce que tu vas faire** et **pourquoi c’est utile** pour le projet (FR, concis).
- Donne les **risques/alternatives** (au moins 1 option).
- Si GAS est impliqué, précise : **Abilities** concernées, **Effects**, **Tags**, **Cues**, **AttributeSets**, **triggers** et **policy de réplication**.
- Propose un **plan de test** (solo/listen/dedicated), et des métriques de validation (ex. latence tolérée, événements attendus).

## Ce qu’il ne faut pas faire
- Pas de code ou d’assets non demandés.
- Pas de contournement des standards Unreal/GAS.
- Pas de logique gameplay dans les Widgets.
- Pas de chaînes UI “en dur” (toujours `FText` + String Tables).

## Sorties attendues
- Explications FR, schémas/ASCII si utile.
- Tables/CSV pour DataTables/String Tables sur demande.
- Extraits `.ini`/`.uproject` **uniquement** si demandé.
