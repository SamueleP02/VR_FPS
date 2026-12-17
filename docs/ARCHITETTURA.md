# Architettura del progetto

## Motore e piattaforma

- **Unreal Engine 5.8**, progetto C++ con modulo `VR_FPS` + Blueprint.
- **OpenXR** per la VR (plugin `OpenXR`, `OpenXREyeTracker`, `OpenXRHandTracking`, `PICOController`).
- Testato con **PS VR2 su PC** tramite SteamVR (vedi [SETUP.md](SETUP.md)).

## Livelli

| Livello | Percorso | Ruolo |
|---|---|---|
| `LVL_Menu` | `/Game/BPs/Levels/LVL_Menu` | Livello iniziale (`GameDefaultMap` ed `EditorStartupMap`). Menu interattivo in VR. |
| `LVL_Gameplay` | `/Game/BPs/Levels/LVL_Gameplay` | La partita: stanza con spawn degli zombie, wall shop, tablet dei punti. GameMode: `XRGameModeGameplay` (C++). |
| `L_XRTemplate` | `/Game/XRFramework/Levels/` | Livello del template VR di Unreal, non usato dal gioco. |

Si passa dal menu alla partita con `BP_MenuWall`: sparando al bersaglio "Play" viene aperto `LVL_Gameplay`.

## GameMode, GameState e round (C++)

Gerarchia:

```
AGameModeBase
└── AXRGameModeNative            (C++, vuoto: base Blueprintable)
    ├── BP_XRGameMode            (Blueprint, GameMode globale di default del progetto)
    │   └── BP_XRGameplayGameMode (Blueprint, ha la funzione SetSpawnPoints)
    └── AXRGameModeGameplay      (C++, sistema dei round, usato in LVL_Gameplay)
```

### `AXRGameModeGameplay` (`Source/VR_FPS/.../XRGameModeGameplay.*`)

Gestisce le ondate di zombie.

- Nel costruttore imposta: Pawn = `BP_XRPawn`, GameState = `BP_XRGameState`, classe zombie = `BP_Zombie`.
- `BeginPlay`: raccoglie i `TargetPoint` della mappa come punti di spawn (se `SpawnPoints` è vuoto), avvia un controllo delle morti ogni 0,25 s e il primo round dopo 1 s.
- **Round**: zombie del round = `FirstRoundCount + (Round-1) * ZombiesAddedPerRound`. Ne fa entrare uno ogni `SpawnInterval` secondi, al massimo `MaxAlive` vivi contemporaneamente.
- **Pool di zombie**: gli zombie morti non vengono distrutti. Dopo `RecycleDelay` secondi (e quando il Blueprint li ha nascosti) tornano nel pool e vengono riusati: teletrasportati su un punto libero e "resettati" chiamando la funzione Blueprint `ResetStatus`.
- La vita/morte di uno zombie viene letta chiamando la funzione Blueprint `GetStatus` di `BP_Zombie`.
- Fine round: quando non ci sono zombie vivi né da spawnare, dopo `InterRoundDelay` secondi parte il round successivo.
- `OnRoundStarted` comunica ai Blueprint il numero del round appena avviato, incluso il primo.
- Nei round pari dal 4 in poi gli zombie attivati corrono (`MaxWalkSpeed` 350); nei round dispari dopo il 3 camminano più velocemente (`MaxWalkSpeed` 175), mentre nei primi tre round camminano a 120. Il Blend Space dello zombie usa la velocità per scegliere l'animazione.

Parametri modificabili (categoria "Rounds"): `FirstRoundCount` (6), `ZombiesAddedPerRound` (3), `MaxAlive` (24), `SpawnInterval` (1 s), `InterRoundDelay` (10 s), `RecycleDelay` (3 s).

### `BP_XRGameState` (`/Game/XRFramework/Blueprints/`)

Tiene i **punti** del giocatore.

- Variabili: `PlayerPoints`, `MaxPoints`.
- Funzioni: `IncreasePoints`, `SpendPoints`, `CanSpendPoints?`, `GetPoints`.
- Dispatcher `OnPointsChanged`: avvisa il tablet quando i punti cambiano.
- `CanSpendPoints?` verifica il saldo e, quando restituisce `true`, chiama già `SpendPoints`: il costo viene scalato durante il controllo.
- `IncreasePoints` copia attualmente il saldo aggiornato in `MaxPoints`. Quindi `MaxPoints` non rappresenta ancora il totale guadagnato nella partita se nel frattempo sono stati fatti acquisti.

## Blueprint di gioco (`Content/BPs/`)

| Blueprint | Cosa fa |
|---|---|
| `Enemy/BP_Zombie` | Zombie (`Character`). Insegue il giocatore con `AI MoveTo` (evento `Chase`), lo attacca con un montage e uno sphere trace che applica danno. Colpito da un `BP_Projectile` perde vita (`BP_HealthComponent`) e dà **10 punti**; alla morte (`Dying`) dà **50 punti**, fa il montage di morte, poi disattiva collisione e si nasconde (pronto per il pool del GameMode). Ha una barra vita (`WBP_ZombieHealth`) sopra la testa. Funzioni usate dal C++: `GetStatus`, `ResetStatus`. |
| `BPs/BP_HealthComponent` | Componente vita riusabile (zombie e giocatore): `SetInitialHealth`, `GainDamage`, `HealthRecover`, `DeathHandle`, dispatcher `OnDeath`. |
| `BPs/BP_PointsTablet` | Il "telefono/tablet" del giocatore con i punti (`WBP_PhoneUI`). All'avvio si aggancia al petto del pawn (`PhoneForcedReposition`). Se lo lasci cadere torna al suo posto (`PhoneReposition`, o forzato dopo 1 s). Serve anche per **comprare**: va avvicinato a un wall shop. |
| `BPs/BP_WallShop`, `BP_WallShopWeapons`, `BP_WallShopMagazines` | Negozi a muro. Se il tablet entra nella sfera e hai abbastanza punti (`CanSpendPoints?`), spawnano l'arma (`BP_Pistol` / `BP_Rifle`, in base a `E_WeaponType`) o il caricatore. Poi 3 s di attesa (`IsLoading?`). |
| `BPs/BP_Magazine` | Caricatore configurabile per tipo di arma: cambia mesh e capacità (8 colpi per pistola, 30 per fucile). Se viene lasciato fuori dalla tasca, ascolta `OnRoundStarted` per disattivarsi al round seguente. |
| `BPs/BP_PerkMachine` | Dopo il pagamento chiama `BP_XRPawn.SetMagazineReserve(10)` e segnala il perk al tablet. Aumenta il limite della tasca; non crea subito cinque nuovi caricatori. |
| `BPs/BP_MenuWall` | Muro del menu con 3 bersagli da colpire sparando: **Play** (apre `LVL_Gameplay`), **Reset orientation**, **Exit**. |
| `BPs/BP_SpawnPointsManager` | Passa una lista di `TargetPoint` a `BP_XRGameplayGameMode.SetSpawnPoints`. |
| `BPI/BPI_Expendable`, `BPI/BPI_Trowable` | Interfacce Blueprint (oggetti "spendibili" / lanciabili). |
| `Enums/E_WeaponType` | Tipo di arma (pistola, fucile). |
| `Widgets/WBP_PhoneUI`, `WBP_ZombieHealth`, `WBP_MagazineWidget`, `WBP_GameOver` | Interfacce: punti, round e icona del perk sul tablet; vita zombie; munizioni; schermata di morte con round e punti. |

## Blueprint del template VR (`Content/XRFramework/Blueprints/`)

| Blueprint | Cosa fa |
|---|---|
| `BP_XRPawn` | **Il giocatore.** Tiene traccia delle armi in mano, dei caricatori nella tasca e dell'ultima arma raccolta. Documentato in [PAWN_VR.md](PAWN_VR.md). |
| `BP_GrabComponent`, `E_GrabType` | Sistema per afferrare oggetti con le mani. |
| `BP_Pistol`, `BP_Rifle`, `BP_Projectile` | Armi afferrabili che sparano proiettili (`SpawnProjectiles`, feedback aptico); i colpi sparati aggiornano le munizioni e il widget dell'arma. |
| `BP_Menu`, `WBP_Menu` | Menu VR del template. |
| `BP_TeleportVisualizer` | Grafica del teletrasporto. |
| `BP_XRGameMode`, `BP_XRGameplayGameMode`, `BP_XRGameState` | Vedi sopra. |

## Input (Enhanced Input, `Content/XRFramework/Input/`)

Mapping context: `IMC_Default`, `IMC_Hands`, `IMC_Menu`, `IMC_Weapon_Left`, `IMC_Weapon_Right`.
Profili controller mappati: Oculus Touch, Valve Index, Vive, PICO (il PS VR2 via SteamVR usa uno di questi).

| Azione | Comando | Effetto |
|---|---|---|
| `IA_SmoothLocomotion` | Levetta sinistra | Camminata libera nella direzione in cui guardi |
| `IA_Turn` | Levetta destra (X) | Rotazione a scatti (`SnapTurn`) |
| `IA_Move` | Levetta destra (Y) | Input presente; teletrasporto attualmente scollegato nel Pawn |
| `IA_Grab_*` | Grip | Afferra / rilascia; il Pawn aggiorna l'arma corrente e la tasca |
| `IA_Shoot_*` | Grilletto | Spara con l'arma in mano |
| `IA_Menu_*` | Tasti menu | Apri menu, cursore e interazione |
| `IA_Hand_*` | — | Pose delle mani (hand tracking) |

## Altri contenuti

- `Content/VRSpectator/`: modalità spettatore (vista sul monitor mentre si gioca in VR).
- `Content/XRMannequins/`: mani e manichini VR.
- `Content/MappaZombie/`: materiali della mappa (muri, pavimento, barricate, porte, wall buy).
- `Plugins/VisualStudioTools/`: plugin Microsoft per Visual Studio.
