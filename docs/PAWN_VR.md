# Il giocatore: `BP_XRPawn`

Percorso: `/Game/XRFramework/Blueprints/BP_XRPawn`. È il pawn di **entrambi** i livelli (menu e gameplay).
Classe padre: `Pawn` (non `Character`), quindi niente CharacterMovement: gravità e pavimento sono gestiti a mano.

## Componenti

```
Capsule (root, mezza altezza 44, raggio 22)
├── VROrigin                 origine del tracking VR
│   ├── Camera               la testa (segue il visore)
│   ├── MotionControllerLeft/RightGrip, ...Aim
│   ├── HandLeft / HandRight
│   └── WidgetInteractionLeft / Right
├── PhoneSlot (sfera)        dove sta il tablet dei punti
│   └── PhonePlaceHolder     mesh fantasma del telefono (socket "PhoneHolder")
├── TeleportTraceNiagaraSystem
└── ...
FloatingPawnMovement         movimento con la levetta
BP_HealthComponent           vita del giocatore
MagazineSlot                punto di aggancio dei caricatori alla gamba
```

## Variabili aggiunte (categoria Default, modificabili nei valori predefiniti)

| Variabile | Valore | Significato |
|---|---|---|
| `TargetEyeHeight` | 175 | Altezza degli occhi dal pavimento, in cm |
| `PhoneChestDrop` | 45 | Quanto sotto gli occhi sta il telefono (cm) |
| `PhoneForwardOffset` | 20 | Quanto davanti al corpo sta il telefono (cm) |
| `VerticalVelocity` | 0 | Velocità verticale (uso interno della gravità) |
| `bIsGrounded` | false | Vero quando il giocatore è appoggiato al pavimento |

## Ordine di esecuzione

**BeginPlay** → vita iniziale → se il visore è attivo: `Sequence`
1. tracking origin `LocalFloor`, comandi console, mapping context di input
2. nasconde la schermata di caricamento
3. **timer 1 s → `CalibrateEyeHeight`** *(aggiunto)*

**Event Tick** → `UpdatePhoneSlot` → `UpdateMagazineSlot`. Il nodo `ApplyGravity` esiste ma nell'attuale Event Graph è scollegato.

## Movimento

### Camminata (levetta sinistra)
`IA_SmoothLocomotion` → `Add Movement Input` avanti/destra calcolati dalla rotazione (yaw) della camera, valore della levetta diviso 1,2.
`FloatingPawnMovement` ha **Constrain To Plane = attivo, normale (0,0,1)**: la levetta muove solo in orizzontale, così urtando zombie o oggetti la capsula non viene spinta in alto.

### Gravità e pavimento — funzione `ApplyGravity(DeltaSeconds)`
La funzione è presente, ma il suo nodo di chiamata è attualmente scollegato: la logica seguente descrive cosa farebbe se venisse richiamata ogni frame.
1. Line trace verso il basso (2 m, canale Visibility) dal centro della capsula.
2. Altezza "appoggiato" = punto del pavimento + **69 cm** (44 di mezza capsula + **25 di margine**).
   Il margine tiene la capsula 25 cm sopra il pavimento: gli oggetti bassi (armi a terra, caricatori, gradini) passano sotto e la capsula non resta mai incastrata nel pavimento.
3. Se sei vicino al pavimento e non stai salendo → ti aggancia a quell'altezza, `VerticalVelocity = 0`, `bIsGrounded = true`.
4. Altrimenti → cadi: `VerticalVelocity -= 980 * DeltaSeconds`, senza mai scendere sotto il pavimento. `bIsGrounded = false`.
5. Un "pavimento" più di 25 cm sopra la posizione attuale viene ignorato (evita di salire sopra oggetti tenuti in mano).

Limiti: le scale vere (gradini > 25 cm) non si salgono camminando.

### Rotazione (levetta destra) — funzione `SnapTurn`
Ruota il pawn di `SnapTurnDegrees` e poi lo sposta in modo che la testa resti nello stesso punto del mondo.
**Modifica:** la correzione di posizione passa per `Break Vector` → `Make Vector(X, Y, 0)`, quindi è solo orizzontale. Prima, con il `VROrigin` spostato in verticale dalla calibrazione, ogni rotazione spostava il pawn anche in alto/basso.

### Teletrasporto (levetta destra avanti)
Le funzioni del template (`StartTeleportTrace`, `TeleportTrace`, `TryTeleport`, ...) restano nel Blueprint, ma l'input `IA_Move` non le avvia nell'Event Graph attuale.

## Altezza degli occhi — funzione `CalibrateEyeHeight`

Chiamata una volta, 1 secondo dopo l'avvio (solo con il visore attivo).
Legge l'altezza del visore rispetto al `VROrigin` e sposta **solo in verticale** il `VROrigin`:

```
VROrigin.Z relativo = TargetEyeHeight − 69 − altezza visore
```

Così, stando in piedi, gli occhi sono a 175 cm dal pavimento indipendentemente dall'altezza reale o dalla calibrazione del pavimento del visore.
Dopo la calibrazione, se ti chini o ti accovacci davvero, nel gioco ti abbassi.
Non tocca il tracking del visore, non ricentra e non cambia la rotazione.

> **Importante:** nel primo secondo di gioco stai in piedi e dritto, altrimenti l'altezza viene calcolata male per tutta la partita.

## Telefono / tablet al petto — funzione `UpdatePhoneSlot`

Ogni frame posiziona `PhoneSlot` (e quindi il tablet agganciato):
- **45 cm sotto la camera** (`PhoneChestDrop`), cioè al petto;
- **20 cm davanti** (`PhoneForwardOffset`) nella direzione del corpo (quella del pawn, che cambia con la levetta destra, non con la testa: girando la testa per guardarlo, il telefono non scappa).

Il vecchio calcolo originale (`ScoreBoardLocation` = posizione relativa della camera × 0,7 → `SetRelativeLocation` del `PhoneSlot`) è ancora nel grafico ma **scollegato**: con la calibrazione dell'altezza metteva il telefono sopra la testa.

## Vita del giocatore

`BP_HealthComponent` + eventi `AnyDamage`, `PlayerDead`, `Recovering` (recupero vita con `HealthRecoveryTimer`), variabili `Health`, `IsDead?`, `CanRecover?`.

## Armi e caricatori

Il Pawn registra quale componente viene tenuto da ciascuna mano (`HeldComponentLeft` e `HeldComponentRight`). Quando afferra un'arma, salva l'attore come `CurrentWeapon` e `LastGrabbedWeapon`. Il tipo letto tramite `BPI_Weapon` viene passato a `ChangePocketMagazineType`: i caricatori già presenti nella tasca vengono riconfigurati e il conteggio delle munizioni viene aggiornato. In questo modo la tasca segue l'arma selezionata anche quando cambia il modello.

`CurrentMagazine` contiene i caricatori agganciati al `MagazineSlot`. `AddMagazines` crea quelli mancanti fino alla riserva consentita (`MagazineReserve`); `RemoveMagazinefromPool` li toglie quando vengono usati. L'acquisto passa prima dal controllo `CanBuyMgzs`, poi dalla verifica dei punti nello shop. Il perk può modificare la riserva tramite `SetMagazineReserve`.

### Perk e acquisto dei caricatori

`BP_PerkMachine` usa `SetMagazineReserve(10)` dopo il controllo dei punti. La funzione cambia il limite della tasca e invia `OnPerkTaken` al tablet, che mostra l'icona. Non riempie la tasca: gli eventuali caricatori mancanti vanno comprati allo shop.

`CanBuyMgzs` restituisce `CurrentMagazine.Length < MagazineReserve`. Nello shop il controllo è eseguito prima di `CanSpendPoints?`, che scala già i punti se il saldo è sufficiente; solo dopo viene chiamato `AddMagazines`. Il costo dello shop raddoppia dopo ogni acquisto riuscito e `IsLoading?` impedisce un altro acquisto per 3 secondi.

**Problema da verificare:** comprando il perk nei round successivi al primo, lo shop può non vendere altri caricatori e non scala i punti. Per capire quale condizione blocca la vendita, controllare durante il tentativo `IsLoading?`, `MagazineReserve`, `CurrentMagazine.Length`, `Cost` e il saldo del giocatore. Il cambio round in C++ non reimposta `MagazineReserve`.

### Recupero dell'ultima arma

Quando viene rilasciata l'ultima arma raccolta, `HandleWeaponDropped` memorizza il suo componente di grab e avvia un controllo ogni 3 secondi. `RegainWeapon` verifica che l'attore esista ancora e che nessuna mano impugni già un'arma. Se c'è una mano libera, riafferra **lo stesso attore** con `TryGrab`, aggiorna la mano e `CurrentWeapon`, riconfigura i caricatori e annulla il timer. Gli oggetti già tenuti nelle mani non vengono rilasciati. Un nuovo grab manuale di un'arma annulla il timer precedente.

## Non ancora fatto

- **Salto** (previsto sul tasto Croce destro: azione `IA_Jump` + spinta verticale se `bIsGrounded`).
