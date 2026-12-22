# Velvet Vault

A heist comedy for the Pebble Time 2 (emery) and the round Pebble Round 2
(gabbro). Vera, Pip and Onyx take the silliest things out of the silliest safes,
and you feel and hear when the lock is right. 24 safes in six places, a safe of the
day and an endless mode. It is all made up: the locks are puzzles.

![Velvet Vault](store/banner-720x320.png)

## Controls

| What | How |
|---|---|
| **Tilt left/right** | turns the lock; more tilt = faster, almost flat = step by step |
| **DOWN** / **UP** | the same with buttons (clockwise / counter-clockwise); hold = faster |
| **SELECT** | confirm, knock, other ring |
| **BACK** | pause; once more = stop |

How you hold the watch when a safe begins is "straight". A tap on the screen works
like SELECT.

## Gameplay

- **Dial:** turn the way the arrows point until you feel the heavy double click,
  then SELECT. Soft clicks are lying.
- **Knock:** knock back the rhythm. UP or DOWN plays it again.
- **Hot & cold:** the faster it ticks, the closer you are.
- **Pins:** lift every pin until it catches (UP = lift).
- **Laser:** keep the beam in the green box, which moves.
- **Lights:** repeat the lights; they sit where the buttons are.
- **Two rings:** first the outer ring, which takes the inner one along; then SELECT
  and the inner one.

The first safes of each kind show the right spot with a green light and a clear
tone. Later there is only a slightly lower click and a longer double buzz. If sound
and vibration are both off (Quiet Time too), the game shows the spot after all.

**When the guard comes** with a lamp: let go and keep still. Three alarms and you
are caught. Stars: safe open, no alarm, in time. Your loot buys tools, one per
heist: a stethoscope, a slow clock, a smoke bomb or an extra heart.

**Options:** sound, vibration, tilt strength, and HINTS: ALL (always shows the
spot, for children), NORMAL (less and less help) or OFF (only the buzz gives it
away).

The game was tried on a Pebble Time 2. The Pebble Round 2 version has only been
tested in the emulator; that watch has no speaker, so it is silent there.

## Building

```sh
pebble build
python3 tools/release.py               # build/VelvetVault-release.pbw, for the store
GAME_MUTE=1 pebble build               # for the emulator, which has no speaker
GAME_MUTE=1 GAME_TEST=1 pebble build   # a robot plays every safe
GAME_MUTE=1 GAME_OPEN=1 pebble build   # everything open
python3 tools/gen_art.py               # all pictures and letters (python3-cairo, numpy, Lato)
tools/sim.sh 300                       # a computer player with human reactions plays everything
```

Always build a release without those flags.

`src/c/lock.c`, `run.c` and `drive.c` are the game itself, without Pebble
functions. The tilt and vibration settings are at the top of `drive.c`, times and
loot in `run.c`, and how hard each lock is in `lock.c`.

Letters: Lato Black, SIL Open Font License 1.1.

More pictures and the store text are in [store/](store/). Dutch version of this
page: [README.nl.md](README.nl.md).

## License

MIT, see [LICENSE](LICENSE).
