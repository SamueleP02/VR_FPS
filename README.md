# VR_FPS

Sparatutto VR a ondate di zombie, fatto con **Unreal Engine 5.8** (C++ + Blueprint) e **OpenXR**.
Il giocatore parte dal livello menu, entra nel livello di gioco e affronta round di zombie sempre più numerosi.
Uccidendo gli zombie guadagna punti, che spende ai "wall shop" per comprare armi e caricatori.

## Documentazione

| File | Contenuto |
|---|---|
| [docs/ARCHITETTURA.md](docs/ARCHITETTURA.md) | Struttura del progetto: livelli, GameMode, C++, Blueprint, input, cartelle |
| [docs/PAWN_VR.md](docs/PAWN_VR.md) | Il giocatore (`BP_XRPawn`): movimento, rotazione, gravità, altezza occhi, telefono |
| [docs/SETUP.md](docs/SETUP.md) | Come clonare, aprire, avviare in VR (PS VR2 / SteamVR) e collegare Claude via MCP |
| [docs/CHANGELOG.md](docs/CHANGELOG.md) | Elenco delle modifiche fatte al progetto |

## Avvio rapido

1. Clona il repository **con Git LFS** (gli asset sono su LFS):
   ```
   git lfs install
   git clone https://github.com/SamueleP02/VR_FPS.git
   ```
2. Apri `VR_FPS.uproject` con Unreal Engine 5.8 (la prima volta compila il modulo C++ `VR_FPS`).
3. Accendi il visore e SteamVR (runtime OpenXR).
4. Nell'editor: **Play → VR Preview**. Il gioco parte da `LVL_Menu`.

Dettagli e problemi noti in [docs/SETUP.md](docs/SETUP.md).

## Struttura in breve

```
Source/VR_FPS/           C++: GameMode con il sistema dei round di zombie
Content/BPs/             Blueprint del gioco: zombie, shop, tablet punti, livelli, widget
Content/XRFramework/     Template VR di Unreal (modificato): pawn, armi, grab, input, GameMode/GameState
Content/MappaZombie/     Materiali della mappa
Content/Weapons/         Modelli delle armi
Content/Fab/             Asset scaricati da Fab (zombie Mixamo, telefono, ...)
Config/                  Impostazioni del progetto
docs/                    Questa documentazione
```
