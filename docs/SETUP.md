# Setup: clonare, aprire e giocare in VR

## Requisiti

- Unreal Engine **5.8**
- Visual Studio con il carico di lavoro C++ per giochi (per compilare il modulo `VR_FPS`)
- **Git LFS** (gli asset `.uasset`/`.umap` sono su LFS)
- Visore OpenXR. Testato con **PS VR2 su PC** (adattatore PC + SteamVR)

## Clonare

```
git lfs install
git clone https://github.com/SamueleP02/VR_FPS.git
cd VR_FPS
git lfs pull
```

**Problema noto (Git 2.45.1):** il clone può fallire con un errore sull'hook `post-checkout` di LFS ("active post-checkout hook").
Soluzione: dentro la cartella clonata esegui `git lfs pull` (completa il checkout), oppure aggiorna Git (`winget upgrade Git.Git`).
Controllo: `git status` pulito e nessun file `.uasset` piccolo da ~130 byte (sarebbe un puntatore LFS non scaricato).

## Aprire e avviare

1. Doppio clic su `VR_FPS.uproject` (la prima volta compila il C++).
2. Avvia SteamVR e accendi il visore.
3. Nell'editor: **Play → VR Preview**.

Il gioco parte da `LVL_Menu`: spara al bersaglio **Play** per entrare in `LVL_Gameplay`.

## PS VR2 su PC

- Runtime OpenXR: **SteamVR**.
- Se usi il driver non ufficiale **PSVR2Toolkit** per la calibrazione dell'area di gioco: per sistemare il pavimento usa *Refine map* e poi *Save*, **senza** *Clear*.
  Un'area cancellata e non salvata può far partire il gioco troppo in alto o capovolto.
- Il gioco comunque ricalcola l'altezza degli occhi a 1,75 m all'avvio (vedi [PAWN_VR.md](PAWN_VR.md)): **stai in piedi e dritto nel primo secondo**.

## Comandi

| Comando | Azione |
|---|---|
| Levetta sinistra | Cammina |
| Levetta destra sinistra/destra | Ruota a scatti |
| Levetta destra avanti | Teletrasporto |
| Grip | Afferra |
| Grilletto | Spara |

## Collegare Claude a Unreal (MCP) — opzionale

Il progetto ha attivi i plugin per far controllare l'editor a Claude tramite **Model Context Protocol**:
`ModelContextProtocol`, `PythonScriptPlugin`, `EditorToolset` (in `VR_FPS.uproject`).

- `Config/DefaultEditorPerProjectUserSettings.ini` contiene `bAutoStartServer=True`: il server MCP parte da solo all'apertura dell'editor.
- Indirizzo del server: `http://127.0.0.1:8000/mcp`.
- Se non serve, si possono disattivare i tre plugin dal menu Plugin dell'editor: il gioco non ne dipende.
