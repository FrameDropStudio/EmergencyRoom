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

Contexte général

Jeu coop en ligne sous Unreal Engine 5.6, avec GAS.

Tous les chiffres importants sont partagés par l’équipe (pas de stats individuelles utiles pour le gameplay principal).

Aucune progression n’est conservée entre les runs : chaque nouvelle partie repart de zéro (comme Lethal Company / Repo).

1. Système économique global

Tout est centralisé sur le GameState, qui possède un AbilitySystemComponent avec un TeamAttributeSet.

Dans UTeamAttributeSet (côté équipe), on veut au minimum :

TotalRevenue

Somme globale et cumulative de tout l’argent généré depuis le début du run.

Sert uniquement aux vérifications de quotas de cycle.

Ne diminue jamais.

Budget

Argent disponible pour acheter des upgrades entre les gardes.

Augmente de la même manière que TotalRevenue quand on génère du revenu.

Diminue quand on achète un upgrade.

Règles :

Quand un patient est correctement traité → côté serveur :

TotalRevenue += X

Budget += X
(via un GameplayEffect appliqué à l’ASC du GameState).

Quand les joueurs achètent une amélioration :

Budget -= Cost

TotalRevenue ne bouge pas.

Les quotas ne regardent jamais Budget, seulement TotalRevenue.
Dépenser ne peut donc pas rendre le quota “mathématiquement impossible”, ça rend juste les gardes suivantes plus dures faute d’upgrades.

2. Structure d’un run : cycles, gardes, directeur

Un run est structuré en cycles, chaque cycle étant composé de 3 gardes :

CurrentCycleIndex : 0 → 1 → 2 (3 cycles max avant le boss).

GuardIndexInCycle : 0 → 1 → 2 (3 gardes par cycle).

Pour chaque cycle, on a un quota global de revenus :

CurrentCycleQuota : valeur de TotalRevenue à atteindre avant la fin de la 3ᵉ garde du cycle.

CurrentCycleStartRevenue : valeur de TotalRevenue au début du cycle (utile pour UI / debug).

Déroulé d’un run

Début de run

CurrentCycleIndex = 0

GuardIndexInCycle = 0

TotalRevenue = 0

Budget = 0

Initialiser CurrentCycleQuota pour le cycle 0.

CurrentCycleStartRevenue = 0.

Chaque garde

On joue une “garde” : arrivée de patients, tri, diagnostics, mini-jeux de traitement.

TotalRevenue et Budget augmentent via les patients.

À la fin de la garde (timer fini ou condition de fin) :

GuardIndexInCycle++.

Si GuardIndexInCycle < 3 (garde 1 ou 2 du cycle)

Entrer en phase inter-garde :

Écran de récap de la garde.

Phase de boutique : les joueurs dépensent Budget pour acheter des upgrades (via GameplayEffects sur le GameState, ou sur d’autres ASC si nécessaire).

Le serveur génère une liste de 3–4 gardes possibles pour la prochaine garde (cf. UGuardDefinition plus bas).

Les joueurs choisissent la prochaine garde.

Si GuardIndexInCycle == 3 (fin de 3ᵉ garde du cycle)

Vérifier le quota de cycle :

Si TotalRevenue >= CurrentCycleQuota → cycle réussi :

CurrentCycleIndex++

GuardIndexInCycle = 0

CurrentCycleStartRevenue = TotalRevenue

Si CurrentCycleIndex < 3 :

Calculer le nouveau CurrentCycleQuota pour ce cycle.

Phase d’inter-cycle (récompenses éventuelles + choix de la prochaine garde du cycle suivant).

Si CurrentCycleIndex == 3 :

Le run a réussi les 3 cycles → débloquer la mission du directeur (bDirectorUnlocked = true).

Sinon (TotalRevenue < CurrentCycleQuota) :

Run échouée :

Flag bRunFailed = true

Tuer l’équipe / écran de fin / retour lobby.

Ne rien persister (toutes les upgrades sont perdues).

Mission du directeur

Quand bDirectorUnlocked == true, proposer un contrat spécial de garde : “Bureau du Directeur”.

Cette mission a une logique spécifique (plus orientée boss / setpiece).

Si les joueurs tuent le directeur → fin de run “réussie”.

S’ils meurent → fin de run échouée.

3. GameState & variables importantes

AER_GameState doit gérer et répliquer :

Indices :

int32 CurrentCycleIndex; // 0, 1, 2

int32 GuardIndexInCycle; // 0, 1, 2

Quotas de cycle :

float CurrentCycleQuota;

float CurrentCycleStartRevenue;

Progression :

bool bRunFailed;

bool bDirectorUnlocked;

Garde actuelle + sélection :

UGuardDefinition* CurrentGuardDefinition;

TArray<UGuardDefinition*> AvailableNextGuards;

float RemainingTime; // timer de la garde

AbilitySystemComponent + UTeamAttributeSet :

TotalRevenue

Budget

Reputation etc.

Le GameMode est responsable de :

Initialiser le GameState en début de run.

Choisir les AvailableNextGuards en début et entre les gardes.

Appeler la logique de fin de garde :

Incrémenter GuardIndexInCycle.

Gérer la bascule inter-garde / fin de cycle / passage au boss / fin de run.

4. Gardes comme “contrats” (équivalent des planètes Lethal Company)

On veut une DataAsset UGuardDefinition représentant une garde possible :

FText DisplayName;

FText Description;

int32 DangerRating;
→ niveau de dangerosité, pour l’UI (1–5 par ex.).

ERevenuePotentialLevel ou équivalent
→ “Faible / Moyen / Élevé / Très élevé”, ou deux floats ExpectedRevenueMin / ExpectedRevenueMax.

FGameplayTagContainer Tags;
→ ex : Guard.MatchFootball, Guard.Grève, etc. pour configurer le type de patients, événements, etc.

Important :
Les quotas sont gérés au niveau du cycle, pas dans UGuardDefinition.
Les GuardDefinition servent à :

définir la difficulté et le profil d’une garde (types de patients, événements, rythme),

donner une info vague aux joueurs (danger + potentiel de revenus) pour qu’ils choisissent.

Au début de la run et entre les gardes :

Le serveur sélectionne quelques UGuardDefinition et les met dans AvailableNextGuards.

Les joueurs votent / choisissent une garde.

Le serveur set CurrentGuardDefinition pour la prochaine garde.

5. Philosophie UI / expérience joueur

Montrer clairement :

le cycle en cours (1/3, 2/3, 3/3),

le nombre de gardes déjà jouées dans ce cycle (garde 1/3, 2/3, 3/3),

TotalRevenue et CurrentCycleQuota (sous forme de barre de progression).

Budget est affiché séparément comme monnaie de boutique (inter-gardes).

Pour les gardes à choisir :

afficher un niveau de danger (icônes),

un potentiel de revenus (texte vague ou étoiles),

une description narrative (“match de foot terminé, afflux de blessés alcoolisés”, etc.),

pas d’info chiffrée exacte sur les revenus.