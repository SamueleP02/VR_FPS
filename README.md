# VR_FPS

Sparatutto VR a ondate di zombie, fatto con **Unreal Engine 5.8** (C++ + Blueprint) e **OpenXR**.
Il giocatore parte dal menu, attraversa un livello di transizione e può entrare nel tutorial o nella partita, dove affronta round di zombie sempre più numerosi.
Uccidendo gli zombie guadagna punti, che spende ai "wall shop" per comprare armi e caricatori.

I round alternano zombie che camminano e, dal round 4 nei round pari, zombie che corrono.
Il giocatore porta una riserva di caricatori nella tasca: il loro tipo segue l'arma usata.
Se lascia tutte le armi, l'ultima arma raccolta può tornare automaticamente in una mano libera.

## Documentazione

| File | Contenuto |
|---|---|
| [docs/ARCHITETTURA.md](docs/ARCHITETTURA.md) | Struttura del progetto: livelli, GameMode, C++, Blueprint, input, cartelle |
| [docs/PAWN_VR.md](docs/PAWN_VR.md) | Il giocatore (`BP_XRPawn`): movimento, telefono, caricatori e recupero dell'arma |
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

Per creare una build Windows VR di prova, segui la sezione **Prima build Windows VR** in [docs/SETUP.md](docs/SETUP.md).

## Struttura in breve

```
Source/VR_FPS/           C++: GameMode, Game Instance e destinazioni dei livelli
Content/Assets/          Blueprint, livelli, widget, armi e dati del gioco
Content/XRFramework/     Template VR di Unreal: input e alcuni Blueprint di supporto
Content/MappaZombie/     Materiali della mappa
Content/Weapons/         Modelli delle armi
Content/Fab/             Asset scaricati da Fab (zombie Mixamo, telefono, ...)
Config/                  Impostazioni del progetto
docs/                    Questa documentazione
```
