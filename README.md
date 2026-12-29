# Helm & Ito

<img src="manual/img/hero.gif" width="480" alt="Stems rise in front of a low sun over the sea as notes are played">

*Helm* is Dutch for marram, the grass that holds a dune. *Ito* is Japanese for thread or string. (Until 29 December 2026 it was
called Hanami, and some file paths still say so.)

A string synth for the M-VAVE FM-1: Karplus-Strong strings, a real bow, and a small dithered coast that is played by
the sound. It began as a layout after FL Studio's Sakura (touch → string → body → effects); it is not a copy.

**Install it:** see "Put it on the FM-1". **What is tested**, and what is not, is under that name.

**[Read the manual](https://rwlakloplak.github.io/helm-ito/manual/)**. It explains every feature, with filmed screens and recordings. (Offline: open
`manual/index.html`.)

## Try it first, without flashing

Build the browser version (`web`, under "Make it yours"), then:

```powershell
python -m http.server 8791 --bind 127.0.0.1 --directory out\web
```

Open http://127.0.0.1:8791 in Chrome or Edge, switch it on and play. Ctrl+C stops the server.

## The four gestures

On the HOME page K1–K4 are not single parameters. Each moves many at once, on top of the sound you picked.

| Knob | From → to | What it links |
|---|---|---|
| K1 HAND | PLUCK → BRUSH → BOW → BREATH | Noise, attack, brightness, bow grip, speed and place |
| K2 MATTER | MOSS → WOOD → SILK → GLASS → ICE | Ring time, damping, brightness, body, tuning of string 2. The middle (SILK) is the sound itself |
| K3 WIND | STILL → STORM | How far pitch, touch, brightness, bow and panning stray. In a storm the wind sounds the strings by itself |
| K4 FRAY | WHOLE → DUST | How often strings jump to harmonics, drop out or stutter. Stutters are parts of a sixteenth |

The knobs have weight. Turn one and it glides on, flick it and it runs, turn back to catch it. Hold SEL for exact steps.

**HOME again** grows a variation: 25 settings stray a little, and the landscape changes with them. **SEL + HOME** undoes it.

**Try:** hold a chord and move HAND slowly from PLUCK to BOW. Set MATTER to ICE and WIND to STORM, then just hold keys. Turn
FRAY up on something bowed.

## What you see is what the engine does

| On screen | Comes from |
|---|---|
| A stem at each key | That note's two strings, bent as the wave inside them. It sinks as the note fades |
| Gold line across a stem | The bow, longer when it presses harder |
| Petals | The touch: pale for a click, deep pink for noise |
| Sun or moon | Output level. They change places every ten minutes |
| The tree | BODY picks the kind, SIZE its size, RING its leaves, BODY MIX its flowers; they open as the eight resonators ring |
| Grass and clouds | HAND: short and heaped for PLUCK, long with strokes of light for BOW, flying seeds for BREATH |
| Bending helm, stems, tree | WIND and the LFO |
| Waves | The LFO: shape, rate and how much it moves |
| Reflections beside the sun's path | Chorus |
| Glints on the water | Delay: each is an echo of a note |
| Buckthorn berries | Eight twigs, eight voices: lit while that string sounds |
| Clouds, boat | Drift on WIND and reverb |
| The handwriting | Written anew each time a page opens; wobbles softly, more with the output level; leans with WIND, frays with FRAY |
| A pool in the dunes | The ostinato: a lily pad for each step |
| Butterflies | The hands |
| Blown sand, rain, lightning | WIND from GUSTY to STORM; lightning is FRAY tearing in a storm |
| Stars | Silence: they fade as the sound rises |
| Birds | A hard strike |
| Mist in the dunes | Reverb: DECAY its height, COLOR its light, REVERB how much |
| Slipped, miscoloured bands, a red stem | FRAY tearing the sound at that moment |
| Colours | MATTER: green for moss, dusk for silk, blue for ice |

Every sound has its own hills and tree. Settings show in silence too: the waves, the mist and the tree stay as you set them.

**Visitors** come on their own, every 16 to 38 seconds, and are the one thing the engine does not drive: two cats (about one
time in four), two people far off on the ridge (about one in fourteen), a seal, a hare, geese, a kite, a shooting
star in silence, a heron while the ostinato plays, a dragonfly. They react to what you play.

**The settings pages** are HOME from closer by. One `scene()` draws the place, and a camera glides to the part a page shapes:
EDIT the sand, SEL two stems, ENV the dunes, LFO the sea, FX the tree, the water and the mist. The camera is `look()` in
`screen.inc`; the kinds of tree are the table `KIND`, one line for each body.

## The screen

The four knobs' values are on top, beside the real knobs; the one you turn lights up. Below the picture: the name, the note,
the map (laid out like the buttons; the tulip is where you are), a bud for each page of this button, and one line that says
what you are touching.

Notes outside the 27 keys, from a full piano, stand further back: lower ones to the left, higher ones to the right.

## Few strings (SEL, page NECK)

| Knob | |
|---|---|
| STRINGS | 1 to 7: that many single-note strings. FREE: a string for every key, as before |
| SLIDE | How long a bend takes |
| HAMMER | How hard a bent note is struck as well. 0: not at all |

When every string is taken, one more key bends the nearest string to it; let go and it bends back to the key still held. A
string that has gone silent is plucked anew. The hands and the ostinato pluck again instead of bending.

## The hands (ARP) and the ostinato (SEQ)

| Hands | |
|---|---|
| FAN | How a strum spreads. Left: from the top down. Middle: at once. Right: from the bottom up. Further out it speeds up |
| ANCHOR | A drone the thumb returns to. Left: low. Middle: none. Right: high |
| WEAVE | Two hands: hocket, 3:2, 4:3, 5:4 |
| RING | Left: choked. Middle: as the sound is. Right: everything rings on |

| Ostinato | |
|---|---|
| CELL | Plays 7 to 3 steps of the phrase; "5 +1" starts one step later each round |
| DRIFT | How often steps wander. Locked steps never do |
| PULL | How surely it returns to its root |
| RATCHET | Accents burst into rolls |

**Record a phrase:** REC, play it on the pads or over MIDI, then REC or PLAY: it goes round at once. Keys may overlap; what is
struck within 55 ms is a chord. A steady rhythm is kept, rests and all, and sets TEMPO; a hesitant one is laid out evenly.
SELECT leaves a rest by hand. REC while it plays puts notes into the nearest step. Up to 16 steps.

## Past safe

Knobs with a knot near the end of their vine stop at 100%. Wait a moment, turn on, and they go to 109%: FEEDBK grows, reverb
DECAY never ends, RESO whistles. The vine darkens and tears. MIDI CC stay within 100%.

## Pads and MIDI keys

GLO, third page. PADS and MIDI KEYS each have a curve; MIDI has a RANGE in dB and LEAN BY (aftertouch, wheel, breath CC 2 / 11,
or how hard the key is hit). The page shows where the last note landed. It is kept with the instrument, not with a sound.

## Panel

| Control | Does |
|---|---|
| K1–K4 | The four values on the screen. Slow turns go by ones, fast turns by more |
| SELECT | Next / previous page |
| ALGORITHM | Body: FLAT, GUITAR, KOTO, VIOLIN, CELLO, HARP, BANJO, BELL |
| PRESET | 8 factory sounds, then 16 of yours |
| HOME | The gestures. Again: a new variation. With SEL held: undo it |
| EDIT | How the string is excited (click ↔ noise, filters, drive, position) |
| SEL | Decay, damp, mix; then string 1, string 2, pickup, NECK (few strings). Hold it while turning a knob for fine steps |
| ENV | Touch, string and free envelopes |
| LFO | LFO; UNDERTOW (the LFO on each string and on the blossoms by itself); modulation matrix |
| FX | Body, resonators, chorus, delay, reverb |
| ARP / SEQ | The hands / the ostinato |
| GLO | Output, tuning, KEYS (how pads and MIDI keys feel) |
| SAVE | Once to open, PRESET picks the slot, SAVE again to save. Any other button cancels |
| PLAY | On the ARP pages: the hands on / off. Elsewhere: the ostinato |
| A page button held | Turn a knob, let go: you are back where you were |
| REC | Record a phrase / keep it and play it. Hold 1.2 s to clear it |
| OCT− / OCT+ | Two octaves each way |

Press harder on a held key to bow the string. The top 7 keys have velocity but no pressure. A string with PHASE − has a
free end, which a bow cannot hold: it gets noise under pressure, and both ends are fixed when HAND is on BOW.

MIDI CC: 20–23 the gestures, 24–27 the hands, 28–31 the ostinato, 1 wheel, 64 sustain, 16 touch, 17 decay, 18 damp, 19 body mix, 71–77 sound, 91 / 93 / 94 effects.
There is no Bluetooth and no external MIDI clock.

## Put it on the FM-1

This replaces the firmware that is on it, at your own risk. Sounds and projects saved there may be lost,
and Helm & Ito cannot read those of other firmwares.

1. Back up your projects and presets.
2. Know your way back first: have M-VAVE's official firmware and updater ready.
3. Check which firmware is on it. If it is M-VAVE's **Open** firmware (it reports `FM1_OFFICIAL_OPEN` or
   `FM1_COMMUNITY_…`), put the stock firmware back first: the installer refuses to go over it.
4. Download the newest `.fwsc` from this project's Releases. In the folder where you put it, get the installer, which is part of
   fm1-base (you need Git and Python):

```powershell
git clone https://github.com/charlesvestal/fm1-base
```

```powershell
python -m pip install mido==1.3.3 python-rtmidi==1.5.8
```

5. Connect by USB, close other music programs, and ask the FM-1 who it is. This writes nothing:

```powershell
python fm1-base\tools\fm1_install.py --info
```

6. Install. It shows the package and the device, and asks before it writes:

```powershell
python fm1-base\tools\fm1_install.py helm-ito-1.0.1.fwsc
```

Keep it powered and connected until it restarts. If it is cut off, run step 6 again: it finishes the write.
M-Flasher may work with this file too, but that is not checked.

**First minute:** turn MASTER low, play one note, then a chord of 8 on BOWED BLOSSOM, then the ostinato with its pond on screen (the most to draw). Listen for crackles. If the
chip falls behind, it drops to fewer voices (never below 4) and gets them back after 3 seconds of silence.

The FM-1 now shows up over USB as "Helm & Ito FM-1": choose it again in your DAW.

Sounds you saved with earlier versions stay, with what is new at rest.

## Make it yours

Start Docker Desktop. Then, from this folder, make the build tools once (this downloads them, and takes a while):

```powershell
docker build -t fm1-dev docker
```

After that,

```powershell
docker run --rm --network none -v "${PWD}:/src" fm1-dev sh /src/docker/build.sh host
```

runs the tests (pictures and sounds land in `out\shots`),

```powershell
docker run --rm --network none -v "${PWD}:/src" fm1-dev sh /src/docker/build.sh web
```

makes the browser version, and

```powershell
docker run --rm --network none -v "${PWD}:/src" fm1-dev sh /src/docker/build.sh device
```

makes `out\helm-ito.fwsc`. For a version to share, use `release 1.0.1` instead of `device`: it gets that number in its name and
its identity (`FM-1_4356` and the version). (`build.ps1` does the same, where Windows allows scripts to run.)

Good first changes:

- **Colours:** `seasons()` in `screen.inc`. `S` is the sky and `L` the land: three seasons of six colours, dark to light.
  `A` is the accent, the colour opposite to the season's own. Change one row, build `web`, turn MATTER.
- **The visitors:** `visitors.inc`. They are drawn in letters, one per fat pixel, and `paint()` says what colour a letter is. How
  often each comes is the line with `invite(r < ...` in `visits()`.
- **How things sway:** the three `spring(...)` lines in `live()`. The first number is how quick, the second how soon it rests.
- **The handwriting:** `GLYPHS` in `tools/make_hand.py`. Each letter is a few points on a grid. Run it, paste its two tables into
  `hand.inc`. The style is one word there: `HW_GROW`, `HW_ETCH` or `HW_SCRIBBLE`.
- **How far past safe:** `PMAX` in `dsp/params.h`, and which knobs have it: `PD` in `app.c`.
- **Grain of the dither:** `SIGMA` in `tools/vac.c`, which makes `dither.inc`.
- **What a gesture does:** `voice_ctl` in `dsp/eng.c`. Look for `brush`, `bowk`, `mt` and `wind`: each is one link.
- **A sound:** `presets.inc`. Each is a list of *parameter, value* pairs, 0–127, and holds only what differs from the default.

| File | Holds |
|---|---|
| `presets.inc` | The 8 factory sounds |
| `dsp/params.h` | Every parameter, and what its 0–127 means |
| `dsp/eng.c` | The sound. `string_loop` is Karplus-Strong and the bow |
| `screen.inc` | The landscape and the map |
| `visitors.inc` | The cats, the two on the ridge and the others |
| `hand.inc` | The hand-drawn letters |
| `dither.inc` | The void-and-cluster dither map |
| `app.c` | Knobs, buttons, pages, saving |
| `manual/` | The manual. `page.html` is the text, `clips/` the filmed scripts, `make.py` puts it together |

## What is tested

- Tuning: 28 plucked cases within 0.25 cents, 20 bowed cases within 4 cents.
- Decay: ring time within 2% of what DECAY asks for.
- 3,000 random sounds with chords: no overload, no stuck sound.
- MIDI keys: 23 to 25 dB from velocity 20 to 127, plucked and bowed; the pads as they were.
- Recording from pads and MIDI, overlapping, in rhythm, unsteady, while playing, after a restart.
- 120 sounds past safe: within full scale, and silent again once turned back.
- Few strings: bends land within 0.3 cents plucked and bowed, without a new pluck or a click; never more voices than strings.
- Every visitor, every settings page, every setting that shapes HOME, and the change from sun to moon and back, in the simulator.
- Turning a gesture while a note sounds: no clicks.
- Knobs, bowing, variations, tearing, saving, old saved sounds, hands, ostinato and all 8 sounds, in the simulator.
- The firmware file passes fm1-base's build checks for size and memory.

BOWED BLOSSOM was fitted to Sakura's "Bowed 6" by measurement, on three notes over two octaves: harmonics within about 4 dB
on average, noise 29 against 31 dB below the note, slow level drift 1.2 against 1.4 dB. It is this engine's own bow and body, not a
copy of the preset, and nobody has compared the two by ear yet.

Played on a real FM-1 by its maker. How hard it works the FM-1's processor has not been measured: if you hear crackles, please say
on which page and with which sound.

## Licence and thanks

The code and the hand lettering (`hand.inc`) were written with Claude, Anthropic's AI.

MPL-2.0 (`LICENSE`; what else is in the built firmware: `NOTICE`). Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp). Structure after
[Sakura](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/Sakura.htm) by Image-Line.
Not made or approved by M-VAVE or Image-Line.
