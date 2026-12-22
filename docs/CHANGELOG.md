# Changelog

## 2026-12-22 — Menu, tutorial e transizione VR

- Aggiunti `LVL_Transition` e `LVL_Tutorial`, i widget `WBP_Loading`, `WBP_TakeTheWeapon` e `WBP_Tutorial`, e gli attori `BP_LoadingScreen` e `BP_StartingTable`. Il widget del tavolo guarda il giocatore e viene nascosto quando la pistola è afferrata.
- I bersagli `BP_MenuWall` e `BP_TutorialWall` impostano rispettivamente `Gameplay` e `Tutorial`, poi aprono `LVL_Transition`. Il livello intermedio legge la destinazione dalla Game Instance e apre la mappa corrispondente.
- Introdotta `UXRGameInstance` con `SetTargetLevelByEnum`, `GetTargetLevel` e `GetTargetLevelAsEnum`. L'enum `E_TargetLevels` e la conversione verso i nomi delle mappe vivono in `XRTargetLevel.h/.cpp`; un Core Redirect conserva il vecchio nome dell'enum per gli asset salvati.
- Allineati i percorsi delle mappe iniziali e l'elenco delle mappe da includere nel pacchetto a `Content/Assets/Levels/`.

## 2026-12-17 — Prima build Windows VR e stato del perk

- Completato con successo il packaging Windows `Development` del progetto. La procedura per ripeterlo è in [SETUP.md](SETUP.md).
- Aggiunti l'asset `WBP_GameOver`, che mostra round e punti, e `SG_PlayerTops`. Il totale dei punti guadagnati e il suo salvataggio persistente richiedono ancora verifica: `BP_XRGameState.IncreasePoints` assegna a `MaxPoints` il saldo aggiornato.
- Documentato il percorso attuale del perk: acquisto tramite tablet, limite della tasca impostato a 10, notifica al widget e acquisto separato dei caricatori mancanti.
- Resta da diagnosticare la mancata vendita di caricatori dopo l'acquisto del perk nei round successivi al primo. Vedi [PAWN_VR.md](PAWN_VR.md).
- Allineata la documentazione al Pawn attuale: `ApplyGravity` e l'avvio del teletrasporto sono scollegati nell'Event Graph.

## 2026-12-17 — Round, caricatori, perk e recupero dell'arma

- Il GameMode C++ avvia il primo round dopo 1 secondo e invia `OnRoundStarted` con il numero corrente anche al round 1. Gestisce spawn, conteggio dei vivi e riuso degli zombie dal pool.
- Dal round 4, nei round pari, gli zombie usano la velocità di corsa; il Blend Space passa dalla camminata alla corsa in base alla velocità.
- Il Pawn tiene i caricatori nella tasca alla gamba, li configura secondo il tipo dell'arma corrente e aggiorna il conteggio delle munizioni. Il negozio verifica disponibilità e punti prima di aggiungerli; il perk può cambiare la riserva.
- Il Pawn conserva l'ultima arma raccolta. Dopo un rilascio, ogni 3 secondi controlla se manca un'arma in mano e, se possibile, riafferra quella lasciata con una mano libera.
- I caricatori lasciati fuori dalla tasca ascoltano l'inizio dei round per disattivarsi.

Dettagli in [ARCHITETTURA.md](ARCHITETTURA.md) e [PAWN_VR.md](PAWN_VR.md).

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
