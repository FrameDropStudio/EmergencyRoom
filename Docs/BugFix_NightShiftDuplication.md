# 🐛 Analyse des bugs de duplication dans le flow NightShift

## Problèmes identifiés

### 1️⃣ **PrepareNextNightShiftSelection appelé 2 fois au travel**

**Logs concernés :**
```
LogTemp: [NightShiftFlow][GameMode] PrepareNextNightShiftSelection - Starting
// ... après le travel ...
LogTemp: [NightShiftFlow][GameMode] Resuming in Hub phase
LogTemp: [NightShiftFlow][GameMode] PrepareNextNightShiftSelection - Starting  // ← DUPLICATION
```

**Cause :**  
Dans `AEMRGameMode::BeginPlay()`, après avoir restauré l'état depuis `ProgressionSubsystem`, on appelle `HandleRestoredRunState()` qui :
1. Détecte qu'on est en phase `Hub`
2. Rappelle `PrepareNextNightShiftSelection()`

**Mais** cette fonction a **déjà été appelée** sur la map HubMap **avant** le travel (via `HubGameMode::Server_StartNightShiftFromSelection`).

**Impact :**  
- Duplication inutile de la génération de NightShifts
- Potentiellement différents NightShifts sélectionnés entre le Hub et BaseMap

---

### 2️⃣ **CacheFromGameState appelé 4 fois**

**Logs concernés :**
```
LogTemp: [NightShiftFlow][Subsystem] CacheFromGameState - Phase=0, Cycle=0, NightShift=0  // 1
LogTemp: [NightShiftFlow][Subsystem] CacheFromGameState - Phase=0, Cycle=0, NightShift=0  // 2
LogTemp: [NightShiftFlow][Subsystem] CacheFromGameState - Phase=0, Cycle=0, NightShift=0  // 3
LogTemp: [NightShiftFlow][Subsystem] CacheFromGameState - Phase=0, Cycle=0, NightShift=0  // 4
```

**Appels détectés :**
1. `HubGameMode::Server_StartNightShiftFromSelection` → avant travel
2. `HubGameMode::BeginPlay` → `SyncRunStateToSubsystem()`
3. `EMRGameMode::BeginPlay` (BaseMap) → `ApplyToGameState` → détecte changement → cache à nouveau
4. `EMRGameMode::HandleRestoredRunState` → `PrepareNextNightShiftSelection` → `SyncRunStateToSubsystem()`

**Impact :**  
- Overhead inutile
- Confusion dans les logs

---

### 3️⃣ **UI de sélection NightShift sur BaseMap**

**Logs concernés :**
```
// Après le travel vers BaseMap (map de gameplay)
LogTemp: [NightShiftSelection] RefreshNightShifts - Starting refresh
LogTemp: [NightShiftSelection] BuildEntriesFromGameState - RunGameState found, RunPhase: 0
LogTemp: [NightShiftSelection] Added 3 entries to ListView
```

**Cause :**  
Le widget `WBP_NightShiftSelection` (ou équivalent) est **présent sur BaseMap**, alors qu'il ne devrait exister **que sur HubMap**.

**Impact :**  
- UI de sélection visible en pleine partie
- Confusion gameplay

---

## 🛠️ Corrections à apporter

### Fix 1 : Ne pas rappeler PrepareNextNightShiftSelection après travel

**Fichier :** `EMRGameMode.cpp`

**Problème :**  
```cpp
void AEMRGameMode::HandleRestoredRunState()
{
    // ...
    switch (RunGS->GetRunPhase())
    {
    case EER_RunPhase::Hub:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Resuming in Hub phase"));
        PrepareNextNightShiftSelection();  // ← DUPLICATION, déjà fait avant le travel
        break;
    }
}
```

**Solution :**  
Vérifier si on vient d'un **travel depuis Hub** ou d'un **load de sauvegarde** :

```cpp
void AEMRGameMode::HandleRestoredRunState()
{
    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS)
    {
        return;
    }

    switch (RunGS->GetRunPhase())
    {
    case EER_RunPhase::Hub:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] Resuming in Hub phase"));
        
        // Si on vient d'un travel, les NightShifts sont déjà préparés
        if (RunGS->GetAvailableNextNightShifts().Num() > 0)
        {
            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][GameMode] NightShifts already prepared (%d), skipping preparation"),
                RunGS->GetAvailableNextNightShifts().Num());
        }
        else
        {
            // Sinon (load save), préparer maintenant
            PrepareNextNightShiftSelection();
        }
        break;

    case EER_RunPhase::InNightShift:
    {
        // ... reste inchangé
    }
    }
}
```

---

### Fix 2 : Réduire les appels à CacheFromGameState

**Fichier :** `EMRGameMode.cpp` + `EMRHubGameMode.cpp`

**Problème :**  
Chaque `SyncRunStateToSubsystem()` appelle `CacheFromGameState`, même si rien n'a changé.

**Solution :**  
Ajouter un flag "dirty" dans `RunGameState` pour ne cacher que si nécessaire :

```cpp
// Dans AEMRRunGameState
private:
    bool bStateHasChanged = false;

public:
    void MarkStateDirty() { bStateHasChanged = true; }
    void ClearStateDirty() { bStateHasChanged = false; }
    bool IsStateDirty() const { return bStateHasChanged; }
```

```cpp
// Dans AEMRGameMode::SyncRunStateToSubsystem()
void AEMRGameMode::SyncRunStateToSubsystem()
{
    AEMRRunGameState* RunGS = GetRunGameState();
    if (!RunGS || !RunGS->IsStateDirty())
    {
        return; // Pas de changement, skip
    }

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->CacheFromGameState(RunGS);
        RunGS->ClearStateDirty();
    }
}
```

**Alternative simple (sans flag) :**  
Supprimer `SyncRunStateToSubsystem()` de `HubGameMode::BeginPlay`, car déjà fait dans `Server_StartNightShiftFromSelection`.

---

### Fix 3 : Supprimer l'UI de sélection de BaseMap

**Fichier :** `BP_RunGameMode` (Blueprint de la map BaseMap)

**Problème :**  
Le widget `WBP_NightShiftSelection` est ajouté au HUD de BaseMap.

**Solution :**  
1. Ouvrir `BP_RunGameMode` (BaseMap).
2. Dans `Event Graph` → `BeginPlay`, vérifier qu'il n'y a **pas** de `Create Widget WBP_NightShiftSelection`.
3. Si présent, **supprimer**.
4. Ce widget ne doit exister **que** dans `BP_HubGameMode`.

---

## 📋 Checklist de correction

- [ ] **Fix 1** : Ajouter condition dans `HandleRestoredRunState()` pour éviter duplication de `PrepareNextNightShiftSelection`.
- [ ] **Fix 2a** : Supprimer `SyncRunStateToSubsystem()` de `HubGameMode::BeginPlay()`.
- [ ] **Fix 2b** (optionnel) : Implémenter système de "dirty flag" dans `RunGameState`.
- [ ] **Fix 3** : Vérifier que `WBP_NightShiftSelection` n'est **pas** créé sur BaseMap.
- [ ] **Test** : Lancer une run complète et vérifier les logs → pas de duplication.

---

## 🧪 Logs attendus après correction

```
LogTemp: [NightShiftFlow][HubGameMode] Server_StartNightShiftFromSelection called
LogTemp: [NightShiftFlow][HubGameMode] Selection accepted: DA_NightShift_Standard
LogTemp: [NightShiftFlow][Subsystem] PendingNightShift set to DA_NightShift_Standard
LogTemp: [NightShiftFlow][Subsystem] CacheFromGameState - Phase=0, Cycle=0, NightShift=0  // ← 1 seul appel
LogTemp: [GameMode] BeginPlay - Restored run from ProgressionSubsystem
LogTemp: [NightShiftFlow][Subsystem] ApplyToGameState - Restoring Phase=0
LogTemp: [NightShiftFlow][GameMode] Resuming in Hub phase
LogTemp: [NightShiftFlow][GameMode] NightShifts already prepared (3), skipping preparation  // ← Pas de duplication
LogTemp: [HubGameMode] BeginPlay - GameState has 3 available NightShifts
// PAS de logs [NightShiftSelection] sur BaseMap
```

---

## 🔍 Tests de régression

1. **Travel Hub → NightShift** : vérifier qu'on ne prépare les NightShifts qu'**une fois**.
2. **Load Save** : vérifier que si on load une save en phase Hub, `PrepareNextNightShiftSelection` **est bien appelé**.
3. **Fin de NightShift** : vérifier que retour au Hub appelle bien `PrepareNextNightShiftSelection`.
4. **UI** : vérifier que l'UI de sélection n'apparaît **jamais** sur BaseMap.

