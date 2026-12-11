# Changelog

## 2026-12-11 — Borsetta munizioni (ricarica solo a mano)

Sostituisce il sistema "riserva + ricarica automatica" descritto più sotto.

- **Acquisto arma**: caricatore pieno nell'arma + borsetta piena di quel tipo (pistola 8 + 24, fucile 30 + 90). Totale 4 caricatori.
- **Niente ricarica automatica.** A 0 l'arma non spara. Si ricarica solo a mano: prendi il caricatore dalla **borsetta sul fianco sinistro** (cubo segnaposto, 70 cm sotto gli occhi, 25 cm a sinistra) e lo infili nel punto del caricatore dell'arma.
- L'arma accetta il caricatore solo se: è dello stesso tipo, l'arma è a 0, e il caricatore è tenuto in mano.
- Quando afferri il caricatore dalla borsetta, i suoi colpi vengono tolti dalla borsetta (24 → 16). Se lo lasci senza inserirlo, i colpi tornano nella borsetta.
- Nella borsetta c'è sempre un caricatore pronto finché ci sono colpi; il tipo è quello dell'ultima arma impugnata.
- **Negozio munizioni a muro** (`BP_WallShopMagazines`): non crea più un caricatore, riempie al massimo la borsetta di quel tipo.
- Widget arma: `colpi nell'arma / colpi nella borsetta`.

Dettagli tecnici:
- `BP_XRPawn`: variabili `PistolReserve`, `RifleReserve`, `PistolMagSize` (8), `RifleMagSize` (30), `PouchMaxMags` (3), `PouchType`, `PouchDrop` (70), `PouchSide` (25), `PouchActor`, `PouchMag`, `TakenMag`. Funzioni `SpawnPouch` (BeginPlay), `UpdatePouchSlot` + `UpdatePouch` (Tick), `RefreshPouch`, `CheckPouchTaken`, `CheckTakenDropped`, `FillPouch`, `ChangePouchType`, `ClearPouchMag`, `GetReserve`, `SetReserve`, `GetMagSize`, `UpdateWeaponsHUD`.
- `BP_Pistol`: rimossi `StartReload`, `FinishReload`, `AddReserveAmmo` e le variabili `ReserveAmmo`, `ReserveMags`, `Reloading?`, `ReloadTime`. `InitAmmo` riempie la borsetta; `NotifyPouchType` su OnGrabbed; `AbsorbMagazine` carica l'arma vuota.
- Backup prima della modifica: `Saved/Backup_borsetta_*`.

### Presa armi a interruttore

- Le armi (`BP_Pistol` e figli, quindi anche il fucile) ora si prendono con una pressione del grip e si lasciano con una seconda pressione: non serve più tenere premuto.
- I caricatori e gli altri oggetti restano "tieni premuto per tenere".
- `BP_XRPawn`: nuove funzioni `IsLeftWeapon` / `IsRightWeapon` (l'oggetto in mano è un'arma?) e `ToggleDropLeft` / `ToggleDropRight`. Sugli eventi `IA_Grab_*_Pressed`: se la mano tiene un'arma → la lascia, altrimenti presa normale. Su `IA_Grab_*_Released`: se la mano tiene un'arma → non fa nulla.

### Caduta automatica a 0 + estrazione manuale

- Ripristinata `EjectMag`: quando l'arma arriva a 0 colpi il caricatore vuoto si stacca, cade e sparisce dopo 2 s (chiamata da `AfterShot`).
- Resta possibile estrarre a mano il caricatore prima che si svuoti e reinserirlo (stesso caricatore, con i colpi rimasti).

### Caricatore estraibile a mano, limite alzato, cubo nascosto

- **Niente caduta automatica**: rimossa `EjectMag`. Il caricatore inserito nell'arma ora si afferra e si estrae a mano (`CheckMagPulled`, controllato ogni frame dal pawn tramite `CheckPulledMags`). Porta con sé i colpi rimasti nell'arma, che va a 0.
- L'arma accetta un caricatore quando **non ne ha uno inserito** (non più "solo a 0").
- Un caricatore estratto e lasciato andare: se non stai già tenendo un caricatore della borsetta, i suoi colpi tornano nella borsetta (`GiveMagToPawn` → `AdoptTakenMag`); altrimenti resta a terra e si può riprendere.
- **Limite borsetta**: all'acquisto dell'arma 3 caricatori (`PouchStartMags`, `GivePouchStart`); il negozio a muro riempie fino a **10 caricatori** (`PouchMaxMags` = 10 → pistola 80, fucile 300).
- **Cubo della borsetta nascosto** (`SetActorHiddenInGame`): resta visibile solo il caricatore pronto al fianco.

### Correzioni caricatori visibili

- **Caricatore nella borsetta invisibile**: veniva creato con la scala del cubo (0,12) e dentro il cubo. Ora ha scala normale e sta 12 cm sopra il cubo (`RefreshPouch`).
- **Caricatore fisico nell'arma**: nuove funzioni `AttachVisualMag` / `EjectMag` e variabile `InsertedMag` in `BP_Pistol`. Alla creazione dell'arma e a ogni ricarica viene agganciato un caricatore al socket `MegazineSocket` (senza collisioni, solo visivo). A 0 colpi il caricatore vuoto cade dall'arma e sparisce dopo 2 s.

## 2026-12-11 — Reset orientamento all'avvio + munizioni stile CoD

### Reset orientamento automatico (`BP_XRPawn`)

- Nuova funzione **`ResetOrientationAtStart`**: chiama `ResetOrientationAndPosition` e dopo 0,5 s `CalibrateEyeHeight`.
- Il timer del BeginPlay ora chiama `ResetOrientationAtStart` dopo 0,5 s (prima chiamava `CalibrateEyeHeight` dopo 1 s). Vale per ogni livello, quindi anche all'avvio di `LVL_Gameplay`.

### Munizioni: caricatore + riserva (`BP_Pistol`, ereditato da `BP_Rifle`)

- Comprata l'arma: caricatore pieno + **3 caricatori di riserva** (4 in totale). Pistola 8 colpi (8 / 24), fucile 30 (30 / 90).
- Il widget dell'arma mostra `colpi nel caricatore / colpi di riserva`.
- Caricatore vuoto → **ricarica automatica** dopo `ReloadTime` (1,5 s), prendendo i colpi dalla riserva.
- Un caricatore comprato al `BP_WallShopMagazines`, avvicinato al punto del caricatore dell'arma (stesso tipo), viene "assorbito": i suoi colpi vanno nella riserva (massimo 3 caricatori) e l'oggetto sparisce. Se la riserva è piena non viene preso.
- Nuove variabili: `ReserveAmmo`, `ReserveMags` (3), `Reloading?`, `ReloadTime` (1,5). `Magazine` ora è la capienza del caricatore (pistola 8, fucile 30).
- Nuove funzioni: `InitAmmo`, `UpdateAmmoWidget`, `StartReload`, `FinishReload`, `AfterShot`, `AddReserveAmmo`, `AbsorbMagazine`.
- `SpawnProjectiles`: dopo ogni colpo chiama `AfterShot`; a caricatore vuoto chiama `StartReload`. Scollegata la vecchia sincronizzazione con il caricatore fisico.
- Scollegata la vecchia logica di inserimento fisico del caricatore (overlap `MagazineLocation`, i nodi sono ancora nel grafo ma non eseguiti).
- Backup dei Blueprint prima della modifica: `Saved/Backup_munizioni_*`.

### Correzioni (stesso giorno)

- **Munizioni infinite**: il colpo veniva scalato con la macro `DecrementInt`, che non aggiornava `Ammo`. Ora `AfterShot` fa `Ammo = Max(Ammo - 1, 0)` esplicitamente; macro rimossa da `SpawnProjectiles`. Finiti caricatore e riserva, l'arma non spara più: servono caricatori dal negozio.
- **`BP_Rifle`** non aveva ereditato i nuovi valori (`ReserveMags` 0, `ReloadTime` 0 → non ricaricava): impostati `ReserveMags` 3, `ReloadTime` 2.
- **Caricatore fisico**: inserendolo nell'arma i colpi vanno nella riserva e parte subito il cambio caricatore se l'arma non è piena. Limite: 4 caricatori in totale (caricatore inserito + riserva), quindi viene accettato anche con la riserva a 24 se il caricatore inserito non è pieno.

## 2026-12-11 — Pawn VR: altezza, gravità, rotazione, telefono

Tutte le modifiche di gioco sono in `Content/XRFramework/Blueprints/BP_XRPawn.uasset` (solo Blueprint, nessun C++).
Dettagli tecnici in [PAWN_VR.md](PAWN_VR.md).

### Problemi risolti

| Problema | Causa | Soluzione |
|---|---|---|
| Giocando, le collisioni facevano salire il giocatore da terra | `FloatingPawnMovement` non ha gravità: gli urti spingevano in alto e niente riportava giù | Movimento della levetta solo orizzontale (**Constrain To Plane**, normale 0,0,1) + nuova funzione **`ApplyGravity`** nel Tick |
| Non si passava sopra oggetti piccoli (es. una pistola a terra) e a volte non si camminava proprio | La capsula appoggiata esattamente sul pavimento si incastrava | La capsula resta **25 cm sopra il pavimento** (altezza "appoggiato" = pavimento + 69) |
| Altezza della testa sbagliata / dipendente dalla calibrazione del visore | Nessuna calibrazione | Nuova funzione **`CalibrateEyeHeight`**: occhi a **175 cm** (`TargetEyeHeight`), 1 s dopo l'avvio |
| Girando con la levetta destra il giocatore saliva fino a uscire dalla mappa | `SnapTurn` applicava anche in verticale la correzione di posizione | In `SnapTurn` la correzione usa solo X e Y (`Break Vector` → `Make Vector(X, Y, 0)`) |
| Il telefono/tablet compariva sopra la testa | Il vecchio calcolo (`ScoreBoardLocation`, camera × 0,7) non teneva conto del `VROrigin` spostato | Nuova funzione **`UpdatePhoneSlot`**: telefono 45 cm sotto gli occhi e 20 cm davanti. Vecchio calcolo scollegato |

### Aggiunte a `BP_XRPawn`

- Funzioni: `ApplyGravity`, `CalibrateEyeHeight`, `UpdatePhoneSlot`.
- Variabili: `VerticalVelocity`, `bIsGrounded`, `TargetEyeHeight` (175), `PhoneChestDrop` (45), `PhoneForwardOffset` (20).
- Event Tick: `ApplyGravity` → `UpdatePhoneSlot` (il vecchio posizionamento del telefono non viene più eseguito).
- BeginPlay: nuova uscita del `Sequence` con timer di 1 s → `CalibrateEyeHeight`.
- `FloatingPawnMovement`: `bConstrainToPlane = true`, `PlaneConstraintNormal = (0,0,1)`.
- `SnapTurn`: aggiunti `Break Vector` e `Make Vector` sulla correzione di posizione.

### Strumenti di sviluppo

- `VR_FPS.uproject`: attivati i plugin `ModelContextProtocol`, `PythonScriptPlugin`, `EditorToolset` (per collegare Claude all'editor via MCP).
- `Config/DefaultEditorPerProjectUserSettings.ini`: avvio automatico del server MCP.

### Da fare

- Salto sul tasto Croce destro.
