# Velvet Vault

De Kluis: een kraak-komedie voor de Pebble Time 2 (en Pebble Round 2). Vera, Pip en Onyx
halen de gekste dingen uit de gekste kluizen, en jij voelt en hoort wanneer het slot goed staat.
24 kluizen op zes plekken, een kluis van de dag en een eindeloze reeks. Alles is verzonnen:
de sloten zijn puzzels.

## Spelen

| Wat | Hoe |
| --- | --- |
| **Kantelen links/rechts** | draait aan het slot; meer kantelen = sneller, bijna vlak = stap voor stap |
| **OMLAAG** / **OMHOOG** | hetzelfde met knoppen (met de klok mee / tegen de klok in); vasthouden = sneller |
| **SELECT** | bevestigen, kloppen, andere ring |
| **TERUG** | pauze; nog eens = stoppen |

Hoe je het horloge vasthoudt als een kluis begint, is "recht". Een tik op het scherm werkt als SELECT.

- **Dial**: draai de kant van de pijlen op tot je de zware dubbele klik voelt, dan SELECT. Zachte klikjes liegen.
- **Knock**: klop het ritme na. OMHOOG of OMLAAG laat het nog eens horen.
- **Hot & cold**: hoe sneller het tikt, hoe dichterbij.
- **Pins**: til elke pin op tot hij pakt (OMHOOG = optillen).
- **Laser**: hou de straal in het groene vak, dat beweegt.
- **Lights**: doe de lampjes na; ze zitten waar de knoppen zitten. In je pols: één, twee of drie tikjes.
- **Two rings**: eerst de buitenste ring, die draait de binnenste mee; dan SELECT en de binnenste.

De eerste kluizen van elke soort tonen de juiste plek nog met groen licht en een duidelijke toon. Vanaf niveau 3
is er alleen een klikje dat iets lager klinkt, plus de langere dubbele tril. Sommige kluizen staan bovendien in het donker.
Staan geluid én trillen uit (ook door Quiet Time), dan toont het spel ze toch.
**Komt de bewaker** met zijn lamp: loslaten en stilhouden tot hij weg is.

Drie alarmlampjes = betrapt. Sterren: kluis open, geen enkel alarm, en binnen de tijd van het
sterretje op de balk. Met de buit koop je hulpmiddelen; per kraak gaat er één mee:
stethoscoop (duidelijker klikken, licht aan), trage klok, rookbom (jaagt de bewaker twee keer weg), extra hart.

De **kluis van de dag** is op elk horloge dezelfde. In **endless** geeft elke kluis tijd terug, steeds minder.

Opties: geluid, trillen (zacht/sterk), hoe sterk kantelen werkt, en HINTS:
ALL (altijd groen licht en een duidelijke toon, voor kinderen), NORMAL (steeds minder hulp) of OFF (alle klikken
klinken gelijk: alleen de tril verraadt de plek).

## Voor wie verder kijkt

```
python3 tools/gen_art.py               # alle tekeningen en letters (python3-cairo, numpy, Lato)
tools/sim.sh 300                       # een computerspeler met menselijke reacties speelt alles; meet ook
                                       # of het slot niet doordraait door zijn eigen getril
GAME_MUTE=1 pebble build               # voor de emulator, die heeft geen luidspreker
GAME_MUTE=1 GAME_TEST=1 pebble build   # een robot speelt alle kluizen en logt het geheugen
GAME_MUTE=1 GAME_OPEN=1 pebble build   # alles open
python3 tools/release.py               # build/VelvetVault-release.pbw
```

`src/c/lock.c`, `run.c` en `drive.c` zijn het spel zelf, zonder Pebble-functies. Bijstellen op het echte horloge:
- `drive.c`: `DEAD_ON`, `DEAD_OFF` en `GAIN` (kantelen), `SETTLE_MS` en `STALE_MS` (sensor negeren na een tril),
  `TICK_GAP` en de tabel in `feel()` (lengte van elke tril in ms);
- `run.c`: tijd, sterrentijd, bewaker en buit per kluis; `lock.c`: hoe moeilijk elk slot per niveau is.

Letters: Lato Black, SIL Open Font License 1.1.
