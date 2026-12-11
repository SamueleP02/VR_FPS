# Changelog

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
