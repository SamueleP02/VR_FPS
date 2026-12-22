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

Il gioco parte da `LVL_Menu`: il bersaglio **Play** imposta `Gameplay` come destinazione e apre `LVL_Transition`, che poi apre `LVL_Gameplay`. Il bersaglio del tutorial usa lo stesso passaggio verso `LVL_Tutorial`.

## Prima build Windows VR

Il PS VR2 collegato al PC usa la build **Windows** tramite SteamVR/OpenXR. Non serve selezionare una piattaforma PlayStation.

1. In Unreal compila i Blueprint modificati e usa **Save All**: il pacchetto contiene gli asset salvati su disco.
2. In **Edit → Project Settings → Packaging**, imposta **Build Configuration** su `Development`. Verifica che **List of Maps to Include in a Packaged Build** contenga `/Game/Assets/Levels/LVL_Menu`, `/Game/Assets/Levels/LVL_Transition`, `/Game/Assets/Levels/LVL_Tutorial` e `/Game/Assets/Levels/LVL_Gameplay`. Questi percorsi sono già elencati in `Config/DefaultGame.ini`.
3. Usa **Platforms → Windows → Package Project** e scegli una cartella di destinazione fuori dal progetto, per esempio `C:\VR_FPS_TestBuild`.
4. Attendi **Packaging complete**. Se fallisce, controlla il **primo errore** in **Packaging Results** o **Output Log**.
5. Avvia il visore e SteamVR, verifica che SteamVR sia il runtime OpenXR, poi esegui `VR_FPS.exe` nella cartella generata. Il progetto ha già `Start in VR` abilitato e `LVL_Menu` come mappa iniziale.

Il packaging Windows `Development` è stato completato con successo il 17 dicembre 2026. Questo conferma la creazione del pacchetto, non il corretto funzionamento di tutte le meccaniche nel visore.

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
| Levetta destra avanti | Teletrasporto attualmente scollegato |
| Grip | Afferra |
| Grilletto | Spara |

## Collegare Claude a Unreal (MCP) — opzionale

Il progetto ha attivi i plugin per far controllare l'editor a Claude tramite **Model Context Protocol**:
`ModelContextProtocol`, `PythonScriptPlugin`, `EditorToolset` (in `VR_FPS.uproject`).

- `Config/DefaultEditorPerProjectUserSettings.ini` contiene `bAutoStartServer=True`: il server MCP parte da solo all'apertura dell'editor.
- Indirizzo del server: `http://127.0.0.1:8000/mcp`.
- Se non serve, si possono disattivare i tre plugin dal menu Plugin dell'editor: il gioco non ne dipende.
