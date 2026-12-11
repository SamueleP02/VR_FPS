# Modifiche: reset orientamento, munizioni, borsetta, caricatori, presa armi

Data: 11/12/2026 · Branch git: `feature/pawn-vr-altezza-gravita` · Motore: UE 5.8, Blueprint, OpenXR.

Questo documento elenca **tutto** ciò che è stato fatto, **come** è stato fatto (nodo per nodo, per poterlo rifare a mano) e **quali file** sono stati toccati. In fondo: errori trovati nel log dell'ultima partita e cosa manca.

---

## 0. Riepilogo veloce

| # | Funzionalità | Dove |
|---|---|---|
| 1 | Reset orientamento automatico a inizio partita | `BP_XRPawn` |
| 2 | Munizioni stile CoD: 8 / 24 (pistola), 30 / 90 (fucile) | `BP_Pistol`, `BP_XRPawn` |
| 3 | Nessuna ricarica automatica, nessun tasto di ricarica | `BP_Pistol` |
| 4 | Borsetta al fianco sinistro: unica fonte di caricatori | `BP_XRPawn` |
| 5 | Negozio munizioni a muro riempie la borsetta (max 10 caricatori) | `BP_WallShopMagazines`, `BP_XRPawn` |
| 6 | Caricatore fisico visibile dentro l'arma | `BP_Pistol` |
| 7 | A 0 colpi il caricatore vuoto cade da solo e sparisce dopo 2 s | `BP_Pistol` |
| 8 | Caricatore estraibile e reinseribile a mano (mantiene i colpi) | `BP_Pistol`, `BP_XRPawn` |
| 9 | Cubo della borsetta nascosto (resta visibile solo il caricatore) | `BP_XRPawn` |
| 10 | Presa armi a interruttore (1 clic prendi, 1 clic lasci) | `BP_XRPawn` |

---

## 1. File toccati

Modificati da me (Blueprint, tutti salvati):

| File | Cosa |
|---|---|
| `Content/XRFramework/Blueprints/BP_XRPawn.uasset` | reset orientamento, tutta la borsetta, presa a interruttore |
| `Content/XRFramework/Blueprints/BP_Pistol.uasset` | munizioni, caricatore visibile, inserimento/estrazione/caduta |
| `Content/XRFramework/Blueprints/BP_Rifle.uasset` | figlio di BP_Pistol: solo valori di default (`Magazine` = 30) e ricompilazione |
| `Content/BPs/BPs/BP_WallShopMagazines.uasset` | il negozio riempie la borsetta invece di creare un caricatore |
| `docs/CHANGELOG.md` | voci per ogni modifica |
| `docs/MODIFICHE_munizioni_borsetta_presa.md` | questo documento |

**Non** modificati da me ma letti: `BP_Magazine`, `WBP_MagazineWidget`, `BP_GrabComponent`, `BP_XRGameState` (funzione `CanSpendPoints?`).

> Attenzione: `git status` mostra modificati anche `BP_Magazine`, `BP_MenuWall`, `BP_PointsTablet`, `BP_SpawnPointsManager`, `BP_WallShopWeapons`, `BP_Zombie`, `WBP_MagazineWidget`, `BP_GrabComponent`, `BP_XRGameState`, `WBP_Menu`. In questa sessione non li ho cambiati io: vengono da lavori precedenti o da salvataggi dell'editor. Controllali prima di committare.

Backup fatti prima delle modifiche (copie dei .uasset):
- `Saved/Backup_munizioni_20261211_2132/` — Pistol, Rifle, XRPawn, WallShopMagazines, Magazine, WBP_MagazineWidget
- `Saved/Backup_borsetta_2156/` — Pistol, Rifle, XRPawn, WallShopMagazines

Per tornare allo stato precedente: chiudi l'editor e copia i file del backup sopra quelli in `Content/`.

---

## 2. Concetti da sapere prima di rifarlo

- **Enum `E_WeaponType`**: Pistol = 0, Rifle = 1. Nel pawn il tipo è salvato come **byte** (`PouchType`), per confrontarlo usa `Byte to Enum E_WeaponType` o il byte diretto.
- **Nodi puri (senza pin exec)** vengono ricalcolati ogni volta che qualcuno legge il loro output. Se calcoli un valore e poi modifichi una variabile che lo influenza, rileggerlo dà un valore diverso. Salva prima il valore in una **variabile locale**.
- **AND in Blueprint non è "corto circuito"**: `IsValid(X) AND X.Qualcosa` legge `X.Qualcosa` anche se X non è valido → errore "Accesso nullo". Usa **due Branch annidati** (vedi §10).
- **Sistema di presa** (`BP_GrabComponent`): `TryGrab` attacca l'attore al motion controller e mette `bIsHeld` = true. `TryRelease` lo stacca e, se `bSimulateOnDrop` (deciso al BeginPlay in base alla fisica), riattiva la fisica. Il pawn trova gli oggetti con uno sphere trace sul canale **PhysicsBody**: un oggetto senza collisione non è afferrabile.
- **Componenti di `BP_Magazine`**: `Megazine` (mesh, QueryAndPhysics) e `GrabComponentSnap`. Variabili: `Ammo`, `MegazineType` (Expose on Spawn). Al BeginPlay imposta mesh e `Ammo` (8 o 30) in base al tipo.

---

## 3. Reset orientamento a inizio partita (`BP_XRPawn`)

1. Nuova funzione **`ResetOrientationAtStart`**:
   - `Reset Orientation and Position` (Yaw = 0)
   - `Set Timer by Function Name` → Function Name `CalibrateEyeHeight`, Time `0.5`, Looping false.
2. Nel **BeginPlay**, il nodo `Set Timer by Function Name` che chiamava `CalibrateEyeHeight` dopo 1 s ora chiama **`ResetOrientationAtStart`** dopo **0.5 s**.

Risultato: 0,5 s dopo l'avvio si resetta l'orientamento, dopo altri 0,5 s si calibra l'altezza occhi.

---

## 4. Borsetta (`BP_XRPawn`)

### 4.1 Variabili

| Nome | Tipo | Default | Uso |
|---|---|---|---|
| `PistolReserve` | Integer | 0 | colpi pistola nella borsetta |
| `RifleReserve` | Integer | 0 | colpi fucile nella borsetta |
| `PistolMagSize` | Integer | 8 | colpi per caricatore pistola |
| `RifleMagSize` | Integer | 30 | colpi per caricatore fucile |
| `PouchStartMags` | Integer | 3 | caricatori dati all'acquisto dell'arma |
| `PouchMaxMags` | Integer | 10 | caricatori dati dal negozio (riempimento) |
| `PouchType` | Byte | 0 | tipo di caricatore mostrato nella borsetta |
| `PouchDrop` | Float | 70 | cm sotto la camera |
| `PouchSide` | Float | 25 | cm a sinistra |
| `PouchActor` | Static Mesh Actor (ref) | — | il cubo segnaposto |
| `PouchMag` | BP_Magazine (ref) | — | caricatore pronto nella borsetta |
| `TakenMag` | BP_Magazine (ref) | — | caricatore preso dalla borsetta e ancora in mano |

### 4.2 Funzioni di supporto

- **`GetReserve(Type: Byte) → Reserve: Integer`**: `Select Int (A = RifleReserve, B = PistolReserve, PickA = Type == 1)` → Return.
- **`GetMagSize(Type: Byte) → MagSize: Integer`**: uguale con `RifleMagSize` / `PistolMagSize`.
- **`SetReserve(Type: Byte, Value: Integer)`**: Branch `Type == 1` → True: `Set RifleReserve = Max(Value, 0)`; False: `Set PistolReserve = Max(Value, 0)`.
- **`UpdateWeaponsHUD()`**: `Get All Actors Of Class (BP_Pistol)` → For Each → `UpdateAmmoWidget` sull'elemento.

### 4.3 Cubo e posizione

- **`SpawnPouch()`** (chiamata dal BeginPlay):
  1. `Spawn Actor from Class` (StaticMeshActor), Transform = posizione del pawn, Collision = Always Spawn.
  2. `Set PouchActor`.
  3. Su `StaticMeshComponent` del nuovo attore: `Set Mobility (Movable)`, `Set Static Mesh (/Engine/BasicShapes/Cube)`.
  4. `Set Actor Scale 3D (0.12, 0.12, 0.18)`.
  5. `Set Actor Enable Collision (false)`.
  6. `Set Actor Hidden In Game (true)` → cubo invisibile.
- **`UpdatePouchSlot()`** (ogni Tick): se `PouchActor` è valido → `Set Actor Location And Rotation(PouchActor, Location = Camera.WorldLocation − (0,0,PouchDrop) − ActorRightVector × PouchSide, Rotation = ActorRotation)`.

### 4.4 Caricatore pronto nella borsetta

- **`RefreshPouch()`**: Branch su `IsValid(PouchActor) AND GetReserve(PouchType) > 0 AND NOT IsValid(PouchMag) AND NOT IsValid(TakenMag)`. Se vero:
  1. `Spawn Actor from Class (BP_Magazine)`, Transform = posizione PouchActor + (0,0,12), rotazione PouchActor, Always Spawn, **MegazineType** = `Byte to Enum E_WeaponType(PouchType)`.
  2. `Set Ammo` (sul caricatore) = `Min(GetMagSize(PouchType), GetReserve(PouchType))`.
  3. Su `Megazine` del caricatore: `Set Simulate Physics (false)`, `Set Collision Response to Channel (Pawn, Ignore)`.
  4. `Attach Actor To Actor` (al PouchActor, regole **Keep World** per posizione/rotazione/scala → il caricatore resta a grandezza normale).
  5. `Set PouchMag`.
- **`ClearPouchMag()`**: se `PouchMag` valido → `Destroy Actor`, `Set PouchMag = None`.
- **`CheckPouchTaken()`**: se `PouchMag` valido **e** `PouchMag.GrabComponentSnap.bIsHeld` →
  `SetReserve(PouchType, GetReserve(PouchType) − PouchMag.Ammo)`, `TakenMag = PouchMag`, `PouchMag = None`, `UpdateWeaponsHUD`.
- **`CheckTakenDropped()`**: se `TakenMag` valido e **non** tenuto →
  `SetReserve(TakenMag.MegazineType, riserva + TakenMag.Ammo)`, `Destroy Actor(TakenMag)`, `TakenMag = None`, `UpdateWeaponsHUD`.
  (Se lo lasci senza inserirlo, i colpi tornano nella borsetta.)
- **`CheckPulledMags()`**: `Get All Actors Of Class (BP_Pistol)` → For Each → `CheckMagPulled` (funzione dell'arma, §5.5).
- **`UpdatePouch()`** (ogni Tick): `CheckPulledMags` → `CheckPouchTaken` → `CheckTakenDropped` → `RefreshPouch`.
- **`AdoptTakenMag(Mag: BP_Magazine)`**: `Set TakenMag = Mag` (usata dall'arma quando estrai un caricatore).

### 4.5 Riempire / tipo

- **`FillPouch(Type)`** (negozio): `SetReserve(Type, GetMagSize(Type) × PouchMaxMags)` → `ClearPouchMag` → `UpdateWeaponsHUD` → `RefreshPouch`.
- **`GivePouchStart(Type)`** (acquisto arma): `SetReserve(Type, Max(GetReserve(Type), GetMagSize(Type) × PouchStartMags))` → `ClearPouchMag` → `UpdateWeaponsHUD` → `RefreshPouch`. Usa Max per non togliere colpi se ne hai già di più.
- **`ChangePouchType(Type)`**: Branch `Type != PouchType` → `Set PouchType = Type` → `ClearPouchMag` → `RefreshPouch`.
  > Non chiamarla `SetPouchType`: va in conflitto col setter automatico della variabile `PouchType` e finisce per chiamare se stessa.

### 4.6 Collegamenti nell'Event Graph

- **BeginPlay**: sulla Sequence esistente aggiunto un pin `Then 3` → `SpawnPouch`.
- **Event Tick**: dopo `UpdatePhoneSlot` → `UpdatePouchSlot` → `UpdatePouch`.

---

## 5. Arma (`BP_Pistol`, ereditato da `BP_Rifle`)

### 5.1 Variabili

- Esistenti usate: `Ammo` (colpi nell'arma), `Magazine` (capienza: Pistol 8, **Rifle 30** impostato sul default di BP_Rifle), `WeaponType`, `AsWBPMegazineWidget`.
- Nuova: **`InsertedMag`** (BP_Magazine ref) = caricatore visibile inserito.
- Rimosse (versione intermedia con ricarica automatica, poi scartata): `ReserveAmmo`, `ReserveMags`, `Reloading?`, `ReloadTime` e funzioni `StartReload`, `FinishReload`, `AddReserveAmmo`.

### 5.2 Funzioni

- **`UpdateAmmoWidget()`**: `SetCurrentAmmo(ToText(Ammo))`; poi `Cast To BP_XRPawn(Get Player Pawn 0)` → `SetMaxAmmo(ToText(pawn.GetReserve(WeaponType)))`. Il widget mostra `colpi nell'arma / colpi nella borsetta`.
- **`InitAmmo()`** (chiamata nel BeginPlay dopo `SetMaxAmmo`): `Ammo = Magazine` → `AttachVisualMag` → Cast al pawn → `ChangePouchType(WeaponType)` → `GivePouchStart(WeaponType)` → `UpdateAmmoWidget` (anche nel ramo Cast Failed).
- **`AfterShot()`**: `Ammo = Max(Ammo − 1, 0)` → `UpdateAmmoWidget` → Branch `Ammo <= 0` → `EjectMag`.
- **`AttachVisualMag()`**: Sequence
  - Then 0: se `InsertedMag` valido → `Destroy Actor`.
  - Then 1: `Spawn Actor (BP_Magazine)` alla posizione dell'arma, `MegazineType = WeaponType`, Always Spawn → su `Megazine`: `Set Simulate Physics (false)`, `Set Collision Response to Channel (Pawn, Ignore)` → `Attach Actor To Actor (Parent = Self, Socket = MegazineSocket, Snap To Target, Snap To Target, Keep Relative, Weld = false)` → `Set InsertedMag`.
  - La collisione resta attiva apposta: serve per poterlo afferrare ed estrarre.
- **`EjectMag()`**: se `InsertedMag` valido → `Detach From Actor (Keep World ×3)` → `Set Ammo (caricatore) = 0` → su `Megazine`: `Collision Response (Pawn, Ignore)`, `Set Simulate Physics (true)` → `Set Life Span (2.0)` → `InsertedMag = None`.
- **`AbsorbMagazine(OtherActor)`** (inserimento): `Cast To BP_Magazine` → Branch su
  `mag.MegazineType == WeaponType` **AND** `NOT IsValid(InsertedMag)` **AND** `mag.GrabComponentSnap.bIsHeld` →
  `Ammo = mag.Ammo` → `Destroy Actor(mag)` → `AttachVisualMag` → `UpdateAmmoWidget`.
- **`CheckMagPulled()`** (estrazione, chiamata ogni Tick dal pawn): se `InsertedMag` valido **e** tenuto in mano →
  `InsertedMag.Ammo = Ammo` → `Ammo = 0` → `InsertedMag = None` → `GiveMagToPawn(m)` → `UpdateAmmoWidget`.
  ⚠️ Rifalla con **due Branch annidati** (vedi §10, errore 1).
- **`GiveMagToPawn(Mag)`**: Cast al pawn → se `pawn.TakenMag` **non** valido → `pawn.AdoptTakenMag(Mag)`. Così, se lo lasci andare, i colpi tornano nella borsetta.
- **`NotifyPouchType()`**: Cast al pawn → `ChangePouchType(WeaponType)`.

### 5.3 Modifiche nei grafi esistenti

- **`SpawnProjectiles`**: tolti i vecchi nodi che sincronizzavano le munizioni col caricatore e la macro `DecrementInt`. Dopo `PlayHapticEffect` → **`AfterShot`**.
- **EventGraph**:
  - `On Component Begin Overlap (MagazineLocation)`: scollegato dalla vecchia logica; ora → `AbsorbMagazine(OtherActor)`.
  - `On Component End Overlap (MagazineLocation)`: scollegato dalla vecchia logica (non fa più nulla).
  - `OnGrabbed (GrabComponentSnap)`: inserito `NotifyPouchType` subito dopo l'evento, prima della catena esistente.
  - BeginPlay: dopo `SetMaxAmmo` → `InitAmmo`.
- L'evento di sparo (`IA_Shoot_*`) non è stato cambiato: spara solo se `Ammo > 0`.

---

## 6. Negozio munizioni (`BP_WallShopMagazines`)

- Nuova funzione **`FillPlayerPouch()`**: `Cast To BP_XRPawn(Get Player Pawn 0)` → `FillPouch(MegazineType)`.
- In `On Component Begin Overlap (Sphere)`: il nodo `Spawn Actor (BP_Magazine)` è stato **eliminato** e al suo posto c'è `FillPlayerPouch`. Restano il controllo punti (`CanSpendPoints?`) e il ritardo `IsLoading?` di 3 s.

---

## 7. Presa armi a interruttore (`BP_XRPawn`)

- **`IsLeftWeapon() → IsWeapon: Boolean`**: `IsValid(HeldComponentLeft) AND ClassIsChildOf(GetClass(HeldComponentLeft.GetOwner), BP_Pistol)`.
  ⚠️ Rifalla con un Branch (vedi §10, errore 2).
- **`IsRightWeapon()`**: uguale con `HeldComponentRight`.
- **`ToggleDropLeft()`**: `HeldComponentLeft.TryRelease` → `Set HeldComponentLeft = None`. **`ToggleDropRight()`** uguale.
- **Eventi** (per ciascuna mano):
  - `IA_Grab_Left_Pressed` → `IsLeftWeapon` → Branch: **True** → `ToggleDropLeft`; **False** → la presa originale (`GetGrabComponentNearMotionController` → `TryGrab` → …).
  - `IA_Grab_Left_Released` → `IsLeftWeapon` → Branch: **True** → nulla (l'arma resta in mano); **False** → il rilascio originale (`TryRelease` …).
  - Stessa cosa per `Right`.
- I caricatori restano "tieni premuto".

---

## 8. Valori da regolare

| Cosa | Dove | Valore |
|---|---|---|
| Caricatori all'acquisto | `BP_XRPawn.PouchStartMags` | 3 |
| Caricatori dal negozio | `BP_XRPawn.PouchMaxMags` | 10 |
| Altezza borsetta | `BP_XRPawn.PouchDrop` | 70 cm sotto gli occhi |
| Lato borsetta | `BP_XRPawn.PouchSide` | 25 cm a sinistra (negativo = destra) |
| Capienza caricatore | `BP_Pistol.Magazine` / `BP_Rifle.Magazine` | 8 / 30 |
| Capienza nella borsetta | `BP_XRPawn.PistolMagSize` / `RifleMagSize` | 8 / 30 (tienili uguali a sopra) |
| Tempo prima che sparisca il caricatore vuoto | `EjectMag` → `Set Life Span` | 2 s |

---

## 9. Problemi risolti durante il lavoro

| Problema | Causa | Soluzione |
|---|---|---|
| Munizioni infinite | La macro `DecrementInt` sulla variabile non decrementava come previsto | Sostituita con `Ammo = Max(Ammo − 1, 0)` in `AfterShot` |
| La riserva restava sempre 24 | Il `Min()` puro veniva ricalcolato dopo aver già riempito l'arma → 0 | Variabile locale (poi tutta la ricarica automatica è stata tolta) |
| `SetPouchType` chiamava se stessa | Nome uguale al setter della variabile | Rinominata `ChangePouchType` |
| Caricatore nella borsetta invisibile | Attaccato al cubo con scala 0,12 e dentro il cubo | Keep World + 12 cm sopra il cubo |
| `BP_Rifle` con valori 0 | I nuovi default del padre non passano al figlio già esistente | Impostati direttamente sul default di BP_Rifle |

---

## 10. Analisi del log dell'ultima partita (21:37 → 21:42)

File: `Saved/Logs/VR_FPS.log`, righe 11575–22654. Nessun crash. Errori Blueprint trovati:

### Errore 1 — `CheckMagPulled` (5363 volte, ogni frame)
```
Accesso nullo che tenta di leggere la proprietà InsertedMag ... Nodo: Ramo  Grafico: CheckMagPulled
```
- **Causa**: il Branch usa `IsValid(InsertedMag) AND InsertedMag.GrabComponentSnap.bIsHeld`. L'AND legge sempre tutti e due i lati, quindi quando l'arma non ha caricatore (dopo la caduta a 0) legge un oggetto nullo. Succede a ogni frame per ogni arma senza caricatore.
- **Effetto**: funzionalmente innocuo (il risultato è comunque false), ma riempie il log e rallenta.
- **Correzione**:
  ```
  Branch( IsValid(InsertedMag) )
    True → Branch( InsertedMag.GrabComponentSnap.bIsHeld )
             True → ... (resto uguale)
  ```

### Errore 2 — `IsLeftWeapon` / `IsRightWeapon` (circa 160 volte, a ogni pressione o rilascio del grip)
```
Accesso nullo che tenta di leggere la proprietà HeldComponentLeft ... Grafico: IsLeftWeapon
Tentativo di accesso a GrabComponentSnap tramite HeldComponentLeft, ma GrabComponentSnap non è valida (in attesa di uccisione)
```
- **Causa A**: stesso problema dell'AND: con la mano vuota `GetOwner` viene chiamato su un componente nullo.
- **Causa B**: quando inserisci un caricatore nell'arma, il caricatore viene distrutto ma `HeldComponentLeft` continua a puntare al suo componente distrutto.
- **Effetto**: innocuo (IsValid restituisce false), ma riempie il log.
- **Correzione**:
  ```
  IsLeftWeapon:
    Branch( IsValid(HeldComponentLeft) )
      True  → Return( ClassIsChildOf(GetClass(GetOwner(HeldComponentLeft)), BP_Pistol) )
      False → Return( false )
  ```
  Facoltativo ma consigliato: in `AbsorbMagazine`, prima di `Destroy Actor(mag)`, fai rilasciare il caricatore alla mano (o azzera `HeldComponentLeft/Right` se puntano al suo `GrabComponentSnap`).

Altri avvisi nel log, non legati a queste modifiche: `Requesting 10 bit swapchain, but not supported` (visore, innocuo) e `Unable to find RecastNavMesh` (manca un NavMesh nel livello, solo se servisse il crowd following degli zombie).

> Queste due correzioni **non sono applicate**: l'editor era chiuso quando ho analizzato il log.

---

## 11. Cosa ti serve ancora / da verificare

1. **Applicare le correzioni del §10** (o rifarle direttamente giuste).
2. **Provare in VR**: posizione comoda della borsetta, presa del caricatore, inserimento, estrazione e reinserimento, caduta a 0.
3. **Rischio noto**: il caricatore inserito è afferrabile, quindi afferrando l'arma potresti prendere il caricatore. Se succede: permetti l'estrazione solo quando l'arma è già tenuta dall'altra mano.
4. **Due armi dello stesso tipo**: la borsetta mostra il tipo dell'ultima arma impugnata; i colpi di riserva sono condivisi per tipo (pistola / fucile).
5. **Git**: controlla i file modificati che non sono miei (§1) prima di committare.
