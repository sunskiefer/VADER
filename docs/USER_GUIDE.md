# VADER user guide

VADER is an orbit-based vector synthesizer for MPC OS (Akai Force, MPC). This guide goes through how it makes sound,
every page and control, the Q-Links, shapes and pictures of your own, and some recipes.

- [How VADER makes sound](#how-vader-makes-sound)
- [The strip at the top](#the-strip-at-the-top)
- [MAIN page](#main-page)
- [CORNERS page](#corners-page)
- [ORBIT page](#orbit-page)
- [IMAGE page](#image-page)
- [ARP page](#arp-page)
- [FX page](#fx-page)
- [Your own shapes](#your-own-shapes)
- [Two timbres](#two-timbres)
- [Presets and saving](#presets-and-saving)
- [Q-Links](#q-links)
- [MIDI](#midi)
- [Recipes](#recipes)
- [Tips and troubleshooting](#tips-and-troubleshooting)

## How VADER makes sound

```
   A ───────────────── B        Every note plays all four corners at once.
   │    ·  ·  ·  ·     │        Each corner:  GEN 1 ─┐
   │  ·    path    ·   │                             ├─ BLEND ─ FILTER ─ LEVEL
   │  ·  ●───◌     ·   │                      GEN 2 ─┘
   │    ·  ·  ·  ·     │        ● the path point travels round the SHAPE
   C ───────────────── D        ◌ the orbiter circles it (the SUBORBIT)
                                What you hear: the four corners mixed by where ◌ is.
```

**Corners.** There are four, A (top left), B (top right), C (bottom left) and D (bottom right). Each is a small synth
of its own:
- **GEN 1 and GEN 2**, two overtone generators. Each knob sweeps through 32 harmonic spectra (below), blending smoothly
  from one to the next.
- **BLEND** joins them in one of seven ways (BLEND MODE), by an amount (BLEND):

| Mode | What it does |
|---|---|
| MIX | crossfades from GEN 1 to GEN 2 |
| AM | GEN 2 shapes GEN 1's level (tremolo at audio rate: sidebands) |
| PM | GEN 2 bends GEN 1's phase (FM-like brightness, bells, growls) |
| AM+PM | both at once |
| PD | GEN 2 bends GEN 1's waveform shape (phase distortion, Casio CZ-like sweeps) |
| RING | GEN 1 times GEN 2, mixed in (metallic, inharmonic with a detuned GEN 2) |
| FOLD | the two added and folded back (bright, buzzy as BLEND goes up) |

- **FILTER**: LP12 (soft low-pass), LP24 (steep low-pass), BP (band-pass), HP (high-pass) or LADDER (a resonant
  low-pass that saturates). **FILTER ON** places it: POST (after the blend), GEN 1 or GEN 2 (on that generator before
  the blend). This is the corner matrix.
- **OCTAVE** moves the whole corner, **GEN 2 TUNE** (semitones) and **GEN 2 FINE** (cents) move GEN 2 against GEN 1.
  Fifths, octaves and odd intervals change the character a lot, especially with AM, PM and RING.
- **LEVEL** sets how loud the corner is.

**The 32 spectra** each OVERTONE GEN sweeps through, from 0 to 100: SINE, SOFT, SQUARE, SAW, BRIGHT, HOLLOW, PULSE 10,
PULSE 20, PULSE 30, PULSE 40, VOX A, VOX E, VOX I, VOX O, VOX U, ORGAN 1 to 4, BELL, COMB, OCTAVES, FIFTHS, GLASS, REED,
BUZZ, AIR, HIGHS, PRIMES, SPREAD, FORMANT, METAL. Every 3 or so steps of the knob is the next one; in between, the two
neighbours are mixed. Each spectrum is built from up to 64 harmonics and thinned out for high notes, so nothing folds back
into noise.

**The orbiter.** A point, the *path point* (a ball on the screen, its colour set by ORBIT SIZE), travels round the SHAPE at ORBIT SPEED. A second
point, the *orbiter* (a bigger ball, its colour set by SUBORBIT SIZE), circles the path point (SUBORBIT SIZE, SUBORBIT SPEED). Where the orbiter is sets the mix
of the four corners: in the top-left corner you hear only A, in the middle all four equally. ORBIT SIZE scales the
shape: small keeps the orbiter near the middle (all four mixed), large reaches the corners. This movement is VADER's
modulation: there are no LFOs to patch, the shape *is* the modulation.

**Envelope.** An ADSR per corner shapes the level of each note (0.10.4): pick a corner with CORNER SELECT and the four lines are its own envelope; ALL moves all four together. The loudest corner's envelope can grow or shrink the orbit (ORBIT ENV).

## The strip at the top

On every page:
- **VADER**, then the **readout**: the name and value of the last control you touched, and its line. Controls of a
  timbre show `[A]` or `[B]`; the main page's corner knobs also show the corner (A, B, C, D or ALL).
- **PRESET**: tap the name: the list of all 133 presets opens. Tap a row to load it, turn the data wheel to go to the
  next or the one before (one click, one preset), drag the bar or use UP / DOWN to look further, CLOSE when done. The wheel
  works with the list closed too, once you have touched the field. In the desktop window the list is in sheets; BACK, NEXT
  or the mouse wheel turn them, and a click on the preset you are on loads it again as it was saved.
- **TIMBRE A / TIMBRE B**: which timbre the pages edit. See [Two timbres](#two-timbres).

![the preset list](img/list_presets.png)

## MAIN page

![MAIN](img/main_star.png)

**ENVELOPE** (left, top). The box draws the envelope as a line, from the four controls under it. Since 0.10.4 the
envelope is per corner: with **CORNER SELECT** on A, B, C or D the four lines (and the drawn line) are that corner's own
envelope, and the Q-Link screen names them for it (ATTACK B); on **ALL** they move every corner together, the way one
envelope worked before. A slow corner and a plucky corner can share one orbit. Projects saved before 0.10.4 load with
their envelope on all four corners.
- **ATTACK**: rise time, 1 ms to 6 s. **DECAY**: fall to the sustain level, 5 ms to 10 s.
- **SUSTAIN**: the level held while the key is down. **RELEASE**: fade after the key is let go, 5 ms to 10 s.

**ORBIT** (with ALT off):
- **ORBIT SPEED**: how fast the path point goes round the shape, about one turn every 50 s up to 20 times a second
  (audio-ish buzz at the top). With ORBITER SYNC on, the speed comes from MPC's tempo instead (ORBIT SYNC on the ORBIT
  page).
- **ORBIT SIZE**: the shape's size in the square. 0 is the middle only.
- **SUBORBIT SIZE**: the radius of the circle the orbiter makes round the path point.
- **SUBORB SPEED**: how fast it circles (0.05 to 30 times a second; synced: 1 to 16 times per orbit).

**SHAPE** (with ALT off): how the shape itself moves. Every one changes which corners the orbiter visits, so the sound.
- **ROTATE**: turns the shape in the square. A STAR turned a little visits the corners at different points of its orbit.
- **3D SPIN**: how fast a 3D shape (CUBE, ICOSA, an OBJ file) spins. Its outline changes as it turns, so the orbit
  never quite repeats.
- **3D TILT**: how far a 3D shape leans towards you (its depth): flat-on at 0, seen from the edge at 100.
- **ORBIT ENV**: the envelope grows the orbit with each note (above 0), or shrinks it (below 0).

With **ALT on**, the same places show the voice and the vibrato:
- ORBIT section: **DETUNE** (unison spread), **GLIDE** (portamento), **VELOCITY** (how much playing harder is louder),
  **VOLUME** (the timbre's level).
- SHAPE section: **VIB SPEED** and **VIB DEPTH** (pitch, up to a semitone; the mod wheel adds to it), **TREM SPEED**
  and **TREM DEPTH** (level). With V/T sync on (SYNC section), the speeds pick note values from 1 bar to 1/48.

**DELAY** (left, bottom; ALT: **CHORUS**): **DLY TIME** and **FEEDBACK**, with ALT on **CH SPEED** and **CH DEPTH**;
the rest of the delay and chorus is on the [FX page](#fx-page).

**SHAPE** (middle, top): a list: tap it to open, tap a shape to pick.

**The logo / QR code** (middle): it starts as the VADER logo; tap it and it swaps to the QR code (the companion
screen's address, neon blue on black), tap again for the logo. The last choice is remembered. With the QR code showing, point the phone's camera at it and
tap the link it offers: the phone's browser opens VADER's screen (see [The companion screen](#the-companion-screen)).
The code is drawn when the Force has a network address; without one it shows only the mark, and the ORBIT
page's COMPANION SCREEN line says NO NETWORK.

**CORNER SELECT**: A, B, C, D or ALL: the corner the five corner knobs under it edit. ALL sets all four at once (and
shows corner A's value).

**The corner knobs** (ALT off): **GEN 1**, **GEN 2** (the two overtone generators), **BLEND**, **CUTOFF**, **RESO**,
for the corner(s) picked with CORNER SELECT. With ALT on, the same knobs are **DRIVE**, **DRV COLOUR**, **REV SIZE**,
**REV COLOUR** and **MSTR RESO** (resonance added to every corner's filter).

**ALT** switches the second functions.

ORBIT SIZE, SUBORBIT SIZE and ROTATE glide to a new value in about 40 ms, so turning them never clicks.

**MIXER**: REVERB, CHORUS and DELAY levels, and VOLUME (the master).

**ARPEGGIATOR**: ACTIVE, LATCH, DIR (direction), RATE and NOTE LENGTH. See the [ARP page](#arp-page).

**SYNC**:
- **RETRIG**: each note starts its own orbit from the start of the shape (off: every note joins the orbit already
  running).
- **ORBITER**: the orbit follows MPC's tempo. While MPC plays, its position is locked to the song position, so it lands
  the same way every bar.
- **V/T** (vibrato / tremolo): vibrato and tremolo speeds in note values.
- **TAP**: tap twice in time to set the delay time (with DELAY sync on, it picks the nearest note value).
- **DELAY**, **CHORUS**: the delay time and chorus speed follow the tempo.

## CORNERS page

![CORNERS](img/corners.png)

All four corners side by side, every control: GEN 1, GEN 2, OCTAVE (-2 to +2), GEN 2 TUNE (-24 to +24 semitones),
GEN 2 FINE (-50 to +50 cents), LEVEL, BLEND (mode list) and BLEND amount, FILTER (type list) and RESONANCE, CUTOFF, and
FILTER ON (POST, GEN 1, GEN 2). The Q-Links have one sub-page per corner.

## ORBIT page

![ORBIT](img/orbit.png)

**ORBITER**: SHAPE, ORBIT SPEED, ORBIT SIZE, SUBORBIT SIZE, SUBORBIT SPEED, ROTATE, ORBIT ENV, and for the 3D shapes
(CUBE, ICOSA, OBJ files) **3D SPIN** (how fast it turns) and **3D TILT** (how far it leans towards you). RETRIG and
ORBITER SYNC as on MAIN; **SYNC TO** sets how long one orbit takes when synced: 4 BARS, 2 BARS, 1 BAR, 1/2, 1/4, 1/8, 1/16.

**SHAPE SOUND**: plays the shape itself as a sound, at the note's pitch: its x as the left channel, its y as the right.
On an oscilloscope in X/Y mode, it draws the shape. A STAR sounds buzzy, a CIRCLE pure, a SPIRO rich. It turns with
ROTATE and 3D SPIN.

**SHAPE FILES**: tap **FILE** and the list opens: `+` is a folder (tap it to go in, `< BACK` to come out), the rest are files;
**tap a file and it loads**. The data wheel or the Q-Link steps through the files; **LOAD** then loads the one shown (an SVG or OBJ
becomes the USER shape of the timbre you are editing, a PNG or JPG the picture of the IMAGE page). **RESCAN** reads the
folders again after you added files. The field shows the file's name, LOADING..., NOT FOUND with the name of a file a preset
asks for, or why a file couldn't be read.

**VOICE**: OCTAVE (the timbre, -2 to +2), VOLUME (the timbre), DETUNE (unison spread, up to ±40 cents), GLIDE
(portamento), VELOCITY (how much velocity changes the level; 0: none), UNISON (1, 2, 4 or 8 voices per note, spread in
pitch and stereo).

**TIMBRES**: KEYS PLAY (LOWER, AUTO, UPPER), WITH KEYS ON AUTO (DUAL or SPLIT), SPLIT NOTE, VOICES (8 or 16). See
[Two timbres](#two-timbres).

**MY PRESETS**: SLOT, SAVE, LOAD: your own presets, 999 slots. See [Presets and saving](#presets-and-saving).

## IMAGE page

![IMAGE](img/image.png)

The IMAGE page lets a **picture** play the sound. Load a PNG or JPG: as the orbiter moves over the shape you have,
VADER reads the picture under it (how bright, which colour, how colourful, uphill or downhill) and the shape of
the orbit line itself (turning, heading), and four MODs send those readings to the sound.

### Loading a picture

**PICTURE**: FILE, **LOAD**, **RESCAN**: the same file list as the ORBIT page. Load a PNG or JPG: the picture becomes the
**IMAGE** the MODs read and the file field shows its name; the orbit stays on the SHAPE you have (a STAR orbiting
over your photo works), so the picture is never traced into a shape (0.10.7; before, its outline also took over the USER
shape). The picture stays the IMAGE when you pick another SHAPE and until you load another PNG or JPG. Loading an SVG or
OBJ changes the shape but keeps the picture. Pictures up to 96 MB and 24 megapixels load.

The picture is fitted to the square and it turns with ROTATE and grows with
ORBIT SIZE together with the shape. Where the orbiter leaves the picture, it reads black (0).

### The four MODs

Each MOD has four controls:
- **FROM**: what it reads (the source, below).
- **TO**: what it changes (the destination, below).
- **AMOUNT**: how much, from -100 to +100. Below 0 it works the other way round (brighter = lower cutoff, for example).
- **SMOOTH**: how fast it follows. Low: every detail of the picture, quick and rhythmic. High: slow sweeps, up to about a
  second. TURN and OCTAVE usually want a low SMOOTH; HUE and DEPTH sound best with some.

**NOW** shows the source live, as the newest note reads it: watch it while you play to see what the picture is doing.
DEPTH and HEADING sit in the middle (50) when flat or level.

### FROM: the sources

| Source | What it reads | Range | Use it for |
|---|---|---|---|
| **BRIGHT** | the picture's brightness under the orbiter: black 0, white 100, every colour by how bright it is (a dim green and a bright green read differently). Each reading is the average of the patch of picture under the orbiter, not one pixel. | 0 to 100 | the filter opening in the light parts and closing in the dark; louder in bright areas |
| **HUE** | where the colour sits round the colour wheel: red 0, yellow, green, cyan, blue, magenta, back to red at 100. Grey reads 0. | 0 to 100 | different colours, different notes or blends: a rainbow picture becomes a melody with TO PITCH |
| **COLOUR** | how colourful: grey and black 0, a pure colour 100 | 0 to 100 | colourful parts of the picture pushing the sound further (more GEN 2, more resonance) |
| **DEPTH** | the picture as a landscape (bright = high, dark = low): the slope the orbiter is travelling on. Going uphill reads above 50, downhill below. | -100 to +100 | sounds that climb and dive as the orbiter crosses the picture: TO PITCH or TO CUTOFF |
| **TURN** | how sharply the outline turns at the path point: a straight line 0, a sharp corner 100 | 0 to 100 | a filter accent at every corner of the shape: a STAR gives five per orbit, in time with ORBITER sync |
| **HEADING** | which way the outline is running: up +100, sideways 0 (50 on the meter), down -100 | -100 to +100 | a sound that rises on the way up the shape and falls on the way down |

TURN and HEADING read the **outline**, so they work with every shape, built-in or your own, with or without a picture.
BRIGHT, HUE, COLOUR and DEPTH need a picture (PNG or JPG) loaded.

### TO: the destinations

| Destination | What it changes | At AMOUNT 100 |
|---|---|---|
| **CUTOFF** | every corner's filter cutoff | up to 6 octaves higher |
| **RESO** | every corner's filter resonance | up to full resonance added |
| **OCTAVE** | the pitch, in **whole octaves** | up to 2 octaves (it jumps, it doesn't slide) |
| **PITCH** | the pitch, in **semitones** | up to 12 semitones (it jumps from note to note) |
| **GEN 1** | every corner's OVERTONE GEN 1 (which overtone pattern) | across the whole range |
| **GEN 2** | every corner's OVERTONE GEN 2 | across the whole range |
| **BLEND** | every corner's BLEND (how much GEN 2 mixes or modulates GEN 1) | across the whole range |
| **LEVEL** | the volume | AMOUNT above 0: quiet where the source is low, full where it is high. Below 0: the opposite. |

The MODs add to where the knobs are: set the knobs for the sound in the dark parts of the picture, and the MOD for how
far the bright parts take it. Two MODs can go to the same place (their amounts add up).

The MODs are part of the timbre: each timbre (A and B) has its own four, saved with the project and in MY PRESETS.

### Starting points

- **A picture plays the filter**: load `crescent.png`. MOD 1: FROM BRIGHT, TO CUTOFF, AMOUNT +60, SMOOTH 20. Set the
  CUTOFF knobs (MAIN page) low. The sound opens wherever the orbiter crosses the white, and closes on the crescent.
  Raise SUBORBIT SIZE: the suborbit dips in and out of the bright area, a rhythmic wah.
- **Accents on the corners**: shape STAR, ORBITER sync on, SYNC TO 1 BAR. MOD 2: FROM TURN, TO CUTOFF, AMOUNT +70,
  SMOOTH 10: five filter hits per bar. Try TO RESO, or TO LEVEL at AMOUNT -50 for a gated feel.
- **A melody from colours**: load a colourful picture (stripes of colour work best). MOD 3: FROM HUE, TO PITCH, AMOUNT
  +40, SMOOTH 0: each colour band is a different note. ORBIT SPEED sets the tempo of the melody.
- **Hills and valleys**: load a photo with soft light and dark areas. MOD 4: FROM DEPTH, TO PITCH, AMOUNT +25, SMOOTH
  40, or TO CUTOFF for a sweep that follows the landscape.
- **Octave jumps**: FROM BRIGHT, TO OCTAVE, AMOUNT +50, SMOOTH 0: one octave up in the bright parts.
- **The character of the sound from the picture**: FROM COLOUR, TO GEN 2, AMOUNT +50; FROM BRIGHT, TO RESO, AMOUNT +40:
  vivid areas change the overtones, bright areas ring.
- **Breathing level**: FROM BRIGHT, TO LEVEL, AMOUNT +80, SMOOTH 50: the sound swells in the light and fades in the dark.

Pictures that work well: high contrast, big areas of light and dark or of colour, not too much fine detail (the picture is
read at 64 x 64 points). Simple bold shapes still give the cleanest outline.

## ARP page

![ARP](img/arp.png)

- **ACTIVE**: the keys you hold are played one after another instead of together.
- **LATCH**: the notes keep playing after you let go; the next chord replaces them.
- **OCTAVES**: 1 to 4 octaves up. **NOTE LENGTH**: how long each note lasts within its step.
- **STEPS**: how many steps of the pattern loop (1 to 16).
- **DIRECTION**: UP, DOWN, UP-DOWN, RANDOM, ORDER (the order you pressed them), CHORD (all held notes on every step).
- **RATE**: 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, from MPC's tempo. While MPC plays, steps sit on MPC's grid; stopped, they
  run at the last tempo.
- **STEP PATTERN**: each step **ON** (plays), **ACC** (plays louder), **TIE** (holds the last note through this step),
  **OFF** (rests).

The arpeggiator feeds both timbres the way the keys do (KEYS PLAY).

## FX page

![FX](img/fx.png)

In this order after the voices:
- **DRIVE**: AMOUNT (soft saturation, level kept), COLOUR (dark to bright before it saturates).
- **CHORUS**: SPEED, DEPTH, COLOUR (darker below the middle; above it, brighter with some feedback for a flanger edge),
  SYNC TO TEMPO.
- **DELAY**: TIME (10 ms to 1.5 s), FEEDBACK, SYNC (then DIVISION: 4 BARS to 1/16), TAP. A stereo ping-pong with darker
  repeats.
- **REVERB**: SIZE (room to hall, up to 8 s), COLOUR (dark to bright).
- **FILTERS**: MASTER RESONANCE adds resonance to all four corners' filters.
- **MIXER**: the REVERB, CHORUS and DELAY levels, and VOLUME. A soft limiter at the end keeps VADER from clipping.

## The companion screen

VADER's screen is drawn by your phone, tablet or laptop, in its browser, from what the Force sends it: the Force itself
draws nothing while you play, so the sound gets the whole machine.

1. Put the device on the same Wi-Fi as the Force (the Force's network settings are in MPC's PREFERENCES).
2. Scan the QR code on VADER's MAIN page with the phone's camera (iPhone and Android cameras read it as they are), or
   type the address shown on the ORBIT page under COMPANION SCREEN (`http://<address>:6731/`). Apple devices can type
   `vader.local` instead.
3. The page draws the shape as a glowing line (3D shapes shaded by depth), the orbit line, the orbiter with its light
   trail and the two balls in their size colours, and the four corner bars. It follows the newest note of the timbre
   you are editing. Tap **FULLSCREEN** for the whole screen; on a phone the picture is always landscape: hold the phone
   sideways. The buttons fade out; tap the picture to see them again.
4. **Add to Home Screen** (the browser's share or menu button) gives it an icon that opens it full screen like an app,
   so next time it is one tap. If the Force gets another address from the router, scan the code again.
5. **LOAD SHAPE** sends a picture (PNG, JPG), an SVG or an OBJ from the phone to the Force: it lands in VADER's Shapes
   folder, shows in the SHAPE FILES list, and plays at once as the edited timbre's shape (see
   [Your own shapes](#your-own-shapes) for what makes a good one). Up to 16 MB.

The desktop plugin has the same page (0.11.1): open its window and use the address on its ORBIT page. Windows may ask once
whether your DAW may use the network: allow it for private networks.

Several devices can watch at once. The page needs only the local network, nothing from the internet.

### PLUG: the desktop VADER as the Force's screen

Since 0.9 the desktop plugin (Windows and Linux, see [DESKTOP.md](DESKTOP.md)) has a **PLUG** button: press it and
the window on your PC becomes the Force's VADER, screen and controls. The Force sends what it draws (the shape, the
orbiter, the balls, every mode's movement, 60 times a second) and every value that changes; the PC draws it large
and sharp, and a control moved on the PC changes the Force at once. The Force keeps making the sound; the PC plugin is
silent while plugged in. PLUG finds the Force on the network by itself; if not, right-click PLUG and type the address
from the ORBIT page. Both must run the same VADER version. While plugged in, the window turns to the page you open on the
Force (0.11.1), and the Force turns to the page you open on the desktop (0.11.2: it taps the page's tab on its own screen; on an MPC,
open each page there once by hand first). Its lists of files are the Force's own.

## Your own shapes

Put files in either place:
- the `Shapes` folder of the plugin (`L'Cronx - VST - VADER/Shapes/` in the Synths folder it is installed in);
- a folder called **`VADER Shapes`** at the top of your SD card or USB drive (make it on your computer, copy your files in,
  put the card or drive in the Force). Its files show with the drive's name in front, like `[CARD] logo.svg`.

Subfolders work, two levels deep. On the ORBIT page: press **RESCAN** if you just added files, tap **FILE**, open the
folder, tap the file. In the desktop window the list also has **ADD FOLDER**: open any file in a folder of yours and that
folder is in the list from then on (see [DESKTOP.md](DESKTOP.md#shapes-folder)).

**Names.** Files need no special name. Keep them where they are, and call them what you like: any length, spaces, any
letters. A long name is shown with its middle left out (`a very long pic...final 07.png`) and loads whole. The ending
says what it is: `.png`, `.jpg`, `.jpeg`, `.svg`, `.obj` for shapes and pictures, `.wav` for samples. Other kinds (`.webp`,
`.heic`, `.gif`) are not listed: save them as PNG or JPG first. VADER lists up to 500 files.

![the FILE list](img/list_files.png)

| Format | What VADER uses |
|---|---|
| **SVG** | the lines: `path` (all commands, curves smoothed into lines), `polygon`, `polyline`, `line`, `rect`, `circle`, `ellipse`. Every part is joined in drawing order into one line. Transforms are ignored. |
| **OBJ** | the wireframe: every edge of every face (`f`) and line (`l`), walked as one line. It turns in 3D like CUBE and ICOSA (3D SPIN, 3D TILT). |
| **PNG, JPG** | the outline of the biggest shape in the picture, light or dark, whichever is the smaller part (a black logo on white, or a white one on black). |

Tips:
- **One continuous line works best.** Several separate parts are joined by straight jumps, which the orbiter crosses.
- **Simple, bold pictures** trace best: a silhouette, a logo, a hand-drawn closed line. Photos rarely give a clean shape.
- Size and position don't matter: every shape is centred and fitted in the square, keeping its proportions.
- A wide shape reaches the side corners (A/C and B/D); a tall one the top and bottom corners. Rotate it (ROTATE) to
  change which corners it visits.
- The project and every preset save the file's name and folder. When it opens again, VADER loads the file again, also when
  it has moved to another folder. If it isn't there (or the card is out), the field says NOT FOUND with its name, no other
  file takes its place, and the timbre plays a CIRCLE. Put it back and press RESCAN: it loads.
- A PNG or JPG is also the IMAGE the [IMAGE page](#image-page) reads.

### Your shape on the screen (an experiment)

When you load a 2D shape (SVG, PNG, JPG), VADER draws its outline the way the built-in shapes are drawn (8 sizes, 8 turns)
and writes those pictures into its own skin folder (`L'Cronx - VST - VADER/Plugin Skins/vd_user_1.png` to
`vd_user_8.png`). Loading takes a moment longer (the field shows LOADING...).

MPC reads a plugin's pictures when the plugin window opens, so:
1. LOAD the file.
2. Close the VADER window and open it again.
3. If MPC read the new pictures, your shape is now drawn as crisply as the built-in ones.

If it still shows the old pictures, MPC keeps what it loaded until something else makes it read them again (opening a
project, restarting MPC). Please report what you see: it decides whether this stays.

If the plugin's folder can't be written, VADER skips this and the screen draws your shape with line pieces as before.

Examples included: `lightning.svg`, `infinity.svg`, `wave.svg`, `pyramid.obj`, `torus.obj`, `crescent.png`, `gear.png`.

## Two timbres

VADER holds two complete sounds, **timbre A** and **timbre B**. **TIMBRE A / TIMBRE B** in the top strip picks which one
the pages edit. Everything is per timbre except the effects, the mixer, the arpeggiator and the play settings.

**KEYS PLAY** (ORBIT page):
- **LOWER**: only timbre A plays.
- **UPPER**: only timbre B plays.
- **AUTO**: both, as **DUAL** (layered: every key plays both) or **SPLIT** (keys below SPLIT NOTE play A, from it up B).

**VOICES**: 8 or 16 notes at once. With both timbres playing, each gets half. Unison uses one voice per unison voice.

Loading a timbre from a preset: presets set both timbres (most set B the same as A).

## New in 0.8

**MODE.** Pick a mode and the orbiter follows a simulation instead of the shape. The eight knobs change name with the
mode; ALT-style layers 1-3 hold more knobs. Each mode keeps its own values in the preset. Modes with many dots (BOIDS,
PARAMECIA, CLUMP SWARM) play the crowd's centre; the other dots show on the screen.

![the MODE page](img/mode.png)

**VOICES.** Each corner plays VADER's own generators (SYNTH) or a ZYNTH voice (ANALOG, TRIO, WAVE, CHIP, MACRO, WHEEL,
VOICE, NOISE, TONE, METAL, BAZZ, DRONE, TEXTURE, FX) with four character knobs, named live. The filter stays VADER's own.

The **PRO voices** (0.11.0) are the oscillators of my PrLogueXXL synth. The envelope, the filter and the effects are VADER's.

| Voice | Its four sliders |
|---|---|
| **PRO VCO** | WAVE (SQR, TRI, SAW), SHAPE (the square's width, the triangle's folds, the saw's even harmonics), VCO 2 PITCH (-12 to +12 semitones), CROSS MOD (oscillator 1 moves the pitch of oscillator 2) |
| **PRO NOISE** | TYPE (HIGH, LOW, PEAK, DEC: a stepped digital noise), COLOUR (where it sits), WIDTH, KEY TRACK (how much it follows the keys) |
| **PRO WAVES** | WAVE A (A1 to C14) and WAVE B (D1 to F16), KORG's wavetables; MIX blends the two, SHAPE adds the sub wave and drifts B against A |
| **PRO VPM** | TYPE (16: SIN1-4, SAW1-2, SQU1-2, FAT1-2, AIR1-2, DCY1-2 decay by themselves, CRP creeps in, THR is a throat), DEPTH, RATIO, FEEDBACK |

**The sample window** (0.11.0: it had a page of its own, WINDOW) is at the bottom of this page, for the corner picked in
CORNER SELECT (ALL: every corner). START and END cut the sample; LENGTH plays only that part of the cut. A loop fits what
is left to its bars. The three sliders and CORNER SELECT are on the Q-Links as the set SAMPLE.

![the VOICES page](img/voices.png)

**SAMPLES.** Put WAV files in the plugin's `Samples` folder (or `VADER Samples` on a card or drive) and press rescan.
Pick one per corner from its SAMPLE dropdown (0.10.3): tap the field, the list drops down with a scrollbar (drag it,
turn the data wheel for the next file, or UP / DOWN), tap a file, CLOSE. MODE decides what the corner plays (0.10.7): OFF, only the corner's voice from the VOICES page;
ONE SHOT (plays it once) or LOOP 1-4 BARS (fits it to the tempo), only the sample, never the voice (silence while the
file loads). A sound saves its samples by name (0.11.1): if one isn't on this device the field says NOT FOUND with its name
and the corner plays its voice, never another sample. MODE starts OFF; the SAMPLE stays when you switch to OFF. Every sample is rooted on C2 and follows
the keys from there. START, END and LENGTH, at the bottom of the VOICES page, cut the selected corner's sample. Files up to 30 s;
the example set is named vader 1 to vader 54 (docs/SAMPLE-NAMES.txt lists the originals).

![the SAMPLES page](img/samples.png)

**PLAY.** SELF PLAY fires notes from a scale by itself, DRONE holds a chord, VOICE MODE is POLY, DUAL or MONO,
RANDOMIZE makes a new sound (HOW FAR sets the change) and UNDO brings the last one back. VOICE LIMIT caps the notes and
the CPU readout shows the load.

![the PLAY page](img/play.png)

**TRAVEL.** Speed LFO, curves and stop at corners; the part of the path used (START/END show as yellow markers); soft
turn; stretch, skew, morph, centre; the Warp pad; Focus; SOUND BALLS (the simulation's balls on the one sound);
KALEIDOSCOPE copies (visual; KALEIDOSCOPE SOUND averages their positions into the sound); the suborbit ball's own
direction and shape.

![the TRAVEL page](img/travel.png)

**Per corner.** GEN 2 RATIO sets the second generator as a musical or prime ratio (each prime folded into one octave)
instead of semitones; LIMITER is a soft ceiling for that corner.

## Presets and saving

133 presets, in the field at the top right of every page. 0 to 21 are VADER's own. Presets 16 to 21 are the sample presets: SAMPLE DRONES, SAMPLE ATMOS, SAMPLE PADS, SAMPLE BELLS, SAMPLE PLAY and SAMPLE TEXTURES.

| # | Preset | |
|---|---|---|
| 0 | INIT ORBIT | the starting point: a star, four different corners |
| 1 | GLASS STAR | high, glassy spectra with ring and PM, big reverb |
| 2 | DARK FIGURE | ladder filters, low, driven: a bass/lead |
| 3 | VOX CIRCLE | the vowel spectra in a circle: a choir-ish pad |
| 4 | BELL CUBE | PM bells on a turning cube |
| 5 | PWM ROSE | the pulse widths, two unison voices |
| 6 | FM SPIRAL | PM and AM+PM in every corner, the spiral reaching further out |
| 7 | ARP HEART | the arpeggiator with a step pattern, synced orbit |
| 8 | DUAL PAD | timbre B an octave up, layered (KEYS on AUTO, DUAL) |
| 9 | SPLIT BASS/LEAD | timbre A a bass below the split, B a lead above |
| 10 | METAL ICOSA | ring and fold on a turning icosahedron |
| 11 | SWEEP LISSA | four filter settings, swept by a Lissajous figure |
| 12 | ORGAN SQUARE | the organ spectra, tremolo, chorus |
| 13 | FOLD ZIGZAG | fold in every corner, more towards D |
| 14 | AIR SPIRO | airy spectra on a spirograph, long reverb |
| 15 | SHAPE SCOPE | the SHAPE SOUND up front |

The **SunsKiefer presets** (0.11.0), 111 sounds made on the desktop version:

| Presets | Names |
|---|---|
| 22 | ATRK MDNSS 1 |
| 23 to 24 | BSS SLF 1, 2 |
| 25 | CRY BB CRY 1 |
| 26 | DLY BNC PIAN 1 |
| 27 to 33 | DLY ELC PIAN 1, 2, 3, 4, 5, 6, 7 |
| 34 to 39 | DUB SKY 1, 2, 3, 4, 5, 6 |
| 40 to 48 | EURK 01, 02, 03, 04, 05, 06, 07, 08, 09 |
| 49 to 61 | EVLV DRK ZMMR 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10.1, 11, 12 |
| 62 to 65 | FX DGTL WARS 1, 2, 3, 4 |
| 66 to 70 | FX EXPLS 1, 2, 3, 4, 5 |
| 71 | FX RSR 1 |
| 72 to 75 | FX SLF 1, 2, 3, 4 |
| 76 to 79 | FX SPRO 1, 2, 3, 4 |
| 80 | HLUM FADE 1 |
| 81 to 84 | MNTR 1, 2, 3, 4 |
| 85 | MSK BOX 1 |
| 86 | NRML TN 1 |
| 87 | NSE SELF OM 1 |
| 88 | NSE SELF TNDR 1 |
| 89 to 90 | ORB OSC BD 1, 2 |
| 91 | ORB OSC DUB 1 |
| 92 | ORB PERC BTRFL 1 |
| 93 | ORB PERC HRSE 1 |
| 94 to 97 | ORB PERC MLD 1, 2, 3, 4 |
| 98 | ORQ SNR 1 |
| 99 to 100 | PRC FX 1, 2 |
| 101 to 104 | PRC TKN 1, 2, 3, 4 |
| 105 to 108 | SNTH BLW 1, 2, 3, 4 |
| 109 | SNTH BNC BF 1 |
| 110 | SNTH BNC ORC 1 |
| 111 to 112 | SNTH BNC TKN 1, 2 |
| 113 | SNTH MKCH 1 |
| 114 to 122 | SNTH SLF 1, 2, 3, 4, 5, 6, 7, 8, 8.1 |
| 123 to 126 | SNTH THN VC 1, 2, 3, 4 |
| 127 | SNTH TkN 1 |
| 128 to 129 | VOC 01, 02 |
| 130 to 132 | WRLD INST 1, 2, 3 |

Some of them play a drawing that comes with VADER (`wave.svg`, `gear.png`) and samples of the example set: the preset loads
them by itself. A preset made without a file has none: whatever was loaded before is gone, so it always sounds the same.

A preset keeps what you are editing (timbre, corner), the ALT switch and the voice count.

**MY PRESETS** (ORBIT page, bottom right): 999 slots for your own sounds.
- **Save**: turn **SLOT** to a number (it shows `empty` or `saved`), press **SAVE**. It shows `SAVED`. Saving to a
  slot that has a sound replaces it.
- **Load**: turn SLOT to a saved one, press **LOAD**. It shows `LOADED` (or `EMPTY SLOT`).
- A slot holds everything: both timbres, the effects, the arpeggiator, and the names of the loaded shape or picture and of the
  four samples.
- They are files in `L'Cronx - VST - VADER/User Presets/` (`USER 001.vader` ...): copy that folder to back them up
  or to take them to another Force.
- **Between the Force and the desktop plugins (VST3/VST2, Windows and Linux):** the same files work in both. Copy the
  `USER ###.vader` files across and load them with MY PRESETS. Desktop folders: Windows `%APPDATA%\VADER\User Presets`,
  Linux `~/.local/share/VADER/User Presets`. A sound that uses your own shape, picture or samples stores their
  names, not the files, so copy those files across too (into any of the folders VADER lists). Presets saved in a DAW's own preset menu or project are not
  these files and do not load on the Force.

Your sound is also saved with the MPC project or program, as with any plugin.

Changing preset (or loading a slot or a project) stops the old sound at once: its notes, its delay (HOLD too), its chorus and
its reverb (0.11.1). A preset with the delay on HOLD first records what you play, one TIME long, and loops that.

## Q-Links

Each page has its own Q-Links. On the Force, the knob row shows the first 8 of a set; the second bank the next 8.

| Page | Set | Q-Links 1-8 | Q-Links 9-16 |
|---|---|---|---|
| MAIN | MAIN 1 | GEN 1, GEN 2, BLEND, CUTOFF, RESO, ORBIT SPEED, ORBIT SIZE, SUBORBIT SIZE | ATTACK, DECAY, SUSTAIN, RELEASE, SUBORB SPEED, REVERB, DELAY, VOLUME |
| MAIN | MAIN 3 | ROTATE, 3D SPIN, 3D TILT, ORBIT ENV, DETUNE, GLIDE, VELOCITY, VOLUME | |
| MAIN | MAIN 2 | DELAY TIME, DELAY FEEDBK, CHORUS SPEED, CHORUS DEPTH, CHORUS COLOUR, VIB SPEED, VIB DEPTH, TREM SPEED | TREM DEPTH, NOTE LENGTH, CHORUS, DRIVE AMOUNT, DRIVE COLOUR, REVERB SIZE, REVERB COLOUR, MASTER RESO |
| CORNERS | CORNER A to D | GEN 1, GEN 2, BLEND, CUTOFF, RESONANCE, LEVEL, GEN 2 TUNE, GEN 2 FINE | OCTAVE, BLEND MODE, FILTER, FILTER ON |
| ORBIT | ORBIT | ORBIT SPEED, ORBIT SIZE, SUBORBIT SIZE, SUBORBIT SPEED, ROTATE, ORBIT ENV, 3D SPIN, 3D TILT | SHAPE, SHAPE SOUND, DETUNE, GLIDE, OCTAVE, VOLUME, VELOCITY, FILE |
| IMAGE | IMAGE | MOD 1-4 AMOUNT, MOD 1-4 SMOOTH | MOD 1-4 FROM, MOD 1-4 TO |
| ARP | ARP | ACTIVE, LATCH, DIRECTION, RATE, OCTAVES, NOTE LENGTH, STEPS | |
| ARP | STEPS 1-8, STEPS 9-16 | the steps | |
| FX | FX | DRIVE AMOUNT, DRIVE COLOUR, CHORUS SPEED, CHORUS DEPTH, CHORUS COLOUR, DELAY TIME, DELAY FEEDBACK, REVERB SIZE | REVERB COLOUR, MASTER RESONANCE, REVERB, CHORUS, DELAY, VOLUME, DIVISION, CHORUS SYNC |

A Q-Link on a main-page corner knob edits the corner picked with CORNER SELECT. Double-tap any line to set its value
precisely (MPC's knob overlay).

## MIDI

- Notes, velocity, pitch bend (±2 semitones), mod wheel (adds vibrato), sustain pedal, all notes off.
- **CC 20 to 35** move the MAIN page's first Q-Link set (CC 20-23 the first column...), and **NRPN** n sets parameter n,
  for controllers and MPC's own automation (the mpc-vst-plugins conventions).
- Every control can be automated in MPC like any plugin parameter. The screen's parts are parameters too (SCREEN 1 to
  512, ENV LINE, CORNER MIX, READOUT LINE): they are VADER's display, so don't automate those.

## Recipes

- **Evolving pad**: VOX CIRCLE, ORBIT SPEED low, SUBORBIT SIZE up, ATTACK and RELEASE long. Set corner C to a high GEN 2
  TUNE (19) for shimmer.
- **Rhythmic morph**: ORBITER sync on, SYNC TO 1 BAR, shape SQUARE: each side of the square is a beat on a different
  corner pair. Try ZIGZAG or STAR at 1/2.
- **Bell to growl**: BELL CUBE, then ORBIT ENV negative: the orbit shrinks as the note sounds, so it starts at the
  corners and ends in the middle mix.
- **Wobble bass**: DARK FIGURE, ORBITER sync on, SYNC TO 1/4, CORNER SELECT A, FILTER CUTOFF low; corner D's cutoff
  high: the figure-8 sweeps between them.
- **Draw your sound**: draw a closed line in any vector editor, save as SVG, LOAD it, then SHAPE SOUND up: hear the
  drawing, and let it move the corners at the same time.
- **Picture as a sequencer**: see the [IMAGE page's starting points](#starting-points).
- **3D motion**: load `torus.obj`, 3D SPIN up, 3D TILT around 60: the projected path changes as it turns, so the orbit
  never quite repeats.

## Tips and troubleshooting

- **No sound**: check LEVEL on the CORNERS page, the timbre's VOLUME on the ORBIT page, the MIXER VOLUME, and KEYS PLAY
  (UPPER plays only timbre B).
- **Only one corner sounds**: ORBIT SIZE high and SUBORBIT SIZE low make the orbiter visit the corners one at a time;
  lower ORBIT SIZE to mix more.
- **Clicks on fast orbits**: that's the mix changing very fast (ORBIT SPEED near the top is meant to buzz). Lower it, or
  raise SUBORBIT SIZE so the jumps are smoothed.
- **"NO FILES FOUND"**: put files in the plugin's Shapes folder or `VADER Shapes` on the card, and press RESCAN.
- **A MOD does nothing**: its AMOUNT is 0, or (BRIGHT, HUE, COLOUR, DEPTH) no PNG or JPG has been loaded yet. Watch NOW
  on the IMAGE page: if it doesn't move, the orbiter isn't crossing anything (try a bigger ORBIT SIZE or SUBORBIT SIZE).
- **A file won't load**: the field says why (not an SVG/OBJ/PNG/JPG, no lines found, no shape found in the picture).
  Pictures: use a high-contrast silhouette.
- **CPU**: lower VOICES to 8, UNISON to 1. The screen on the Force costs nothing since 0.6.0 (the phone draws it).
