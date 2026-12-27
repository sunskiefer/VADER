# Changelog

## 0.11.4 (Force, MPC and desktop, one release)

**Tried by the author** on an Akai Force (MPC OS 3.9.1) and in a DAW on Windows, with PLUG between the two (2026-12-27).

- Two SunsKiefer presets load their own file: NRML TN 1 loads `lightning.svg` and SNTH SLF 1 loads `VALEN.png` (both loaded `wave.svg`).
  SNTH SLF 1 sounds different for it: its shape follows the loaded file. Nothing else changed.
- To know: the other SunsKiefer presets load `wave.svg` (two load `gear.png`), the file named in them when they were saved. The 20
  spirograph pictures and `VALEN.png` are in the FILE list: load one and save the preset to keep it with the sound.

## 0.11.3 (Force, MPC and desktop, one release)

**Not tried on a device yet** (offline, 2026-12-27).

- **The 111 SunsKiefer presets sound as they were made.** 0.11.2 played `vader 54` in every corner whose saved sample number is past the
  last file; in the version they were made on (0.10.1) such a corner plays its voice, and it does again. All 111 were compared by sound with
  0.10.1. Nothing else changed.

## 0.11.2 (Force, MPC and desktop, one release)

**Not tried on a device yet** (offline, 2026-12-26). 0.11.1 was tried by the author on an Akai Force and in a DAW: what was wrong is fixed here.

- **A preset opens on the timbre it was made on** (47 of them on TIMBRE B) and uses the voice count it was saved with.
- **Changing preset no longer floods the host.** It reported 560 values in one block of sound, 2900 from MPC's own preset menu; now only what
  changed, 12 at a time. The delay's memory is not wiped in one go any more, and the FOURIER shape is drawn from a table.
- The sample of the preset before no longer sounds while the new one loads.
- **PLUG, pages**: the device's page was never found on a real device (a mistake in how VADER looked for its display); fixed. And the
  other way is new: a page opened on the desktop is opened on the device, by a tap on its tab. Only while VADER is on the screen and no
  finger is on it. On touchscreens other than the Force's, a page has to be opened by hand there once first.
- 21 pictures more in the FILE list.

## 0.11.1 (Force, MPC and desktop, one release)

**Not tried on a device yet.** Offline (2026-12-26): see the end of this entry.

- **Presets and projects come back exactly as saved.** A sound now saves the name and folder of its shape or picture **and of its
  four samples**, and finds them by name, also when the list changed or the sound moved between the computer and the
  Force. A file that isn't there is shown as NOT FOUND with its name; no other file is put in its place, and a corner without its sample plays its
  voice. The numbers older versions saved are still read.
- **Loading never presses buttons.** A DAW could save RANDOMIZE, LOAD or RESCAN as pressed, and loading the project or
  preset pressed them again, which changed the sound. Files saved that way load right now.
- **The 111 SunsKiefer presets** are made again from their repaired files, each with its own shape and samples. Nothing of the preset
  before is left over (a picture loaded earlier used to stay and change the sound).
- **Changing preset is silent at once**: notes, delay, HOLD, chorus and reverb of the old sound stop, without a click. A preset with HOLD
  loops the first notes you play.
- **The preset list on the device**: tap the name, all 133 are there. One click of the data wheel is one preset (it jumped).
- **A proper FILE list**: folders open, a tapped file loads, names of any length work, files stay in their folders. The desktop has ADD
  FOLDER for any folder of the computer.
- The data wheel works on the lists of presets, files and samples while they are open.
- **PLUG**: the desktop turns to the page opened on the device, and shows the device's own files. MIDI CC 22 and 23 turn the desktop's pages on
  every page (they only did on MAIN and SCREEN).
- **The desktop shares its screen** with phones and tablets, as the device does; the address is on its ORBIT page (0.11.0 had an empty box there).
- Two VADERs in one project could disturb each other's sound on a computer with several cores: fixed.
- PLUG needs 0.11.1 on both sides.

Checked offline: the engine, names, preset, voice, wheel, page, server and PLUG tests; as ARM code (32 and 64-bit) under qemu the engine, names, preset, voice, server and PLUG tests.
All 111 original DAW files load in the Linux VST2 with every value, shape and sample as saved.

## 0.11.0 (Force, MPC and desktop, one release)

Not released. Tried by the author on an Akai Force and in a DAW: what was wrong is fixed in 0.11.1. Offline (2026-12-25): the engine, preset, voice, server and PLUG tests pass as ARM code
under qemu, and the desktop window was plugged into the ARM build and worked both ways.

- **A new look on every page**, on the Force, the MPCs and in the desktop window: one moulded near-black slab, the blue
  light under the slider slots, handles and buttons of the same material, the font Outfit. Every control stays where it
  was. The picture in the middle of MAIN is untouched.
- **133 presets**: the 111 SunsKiefer presets join VADER's 22. Each gives exactly the values it was saved with; where one
  asked for a sample that never existed, the corner's voice plays, as it did when the sound was made.
- **Four PRO voices** on the VOICES page, from PrLogueXXL: PRO VCO, PRO NOISE, PRO WAVES (KORG's wavetables) and PRO VPM.
  They come last in the VOICE list, so saved sounds keep their voices. Their TYPE and WAVE read as names.
- **The sample's START, END and LENGTH are on the VOICES page**, with CORNER SELECT, under the four voices. The WINDOW page
  is gone: eleven pages.
- The envelope on MAIN is one joined line with a soft light under it (it was a row of strokes).
- MPC's own numbers and names on the pages are larger. The preset field shows the longest names whole (it lost its
  caption, PRESET).
- Desktop: the preset list opens in sheets of 60 (it listed 16). The words are drawn by the window, so they stay sharp at
  any size.
- MIDI CC and NRPN control work as before.
- To know: the VOICE and PRESET lists are longer, so host automation recorded on those two parameters in 0.10.x points at
  another entry. Saved projects and MY PRESETS are not affected. PLUG needs 0.11.0 on both sides.

## 0.10.7 (Force and desktop, one release)

Pictures on the IMAGE page work the way the page promises. **Not tried on a device yet** (offline only, 2026-11-20: every
change checked by running the plugin's own loader on 12 test pictures).

- **A picture is the IMAGE, not the shape.** Loading a PNG or JPG now feeds the IMAGE page only (BRIGHT, HUE, COLOUR,
  DEPTH read it under the orbiter) and the orbit stays on the shape you have; the file field says `LOADED (IMAGE)`.
  Before, the picture's outline also took over the USER shape. SVG and OBJ still load as the USER shape. The picture is
  saved with the project and MY PRESETS (`image` line) and loads back after the shape.
- MY PRESETS and projects come back exactly as saved: with their picture or shape file, or with none. Factory presets
  leave the loaded file alone.
- A LOAD pressed while another file is still loading (a preset bringing its file back, a big picture) now waits its
  turn; it used to be dropped without a word.
- One loaded file at a time: loading a picture replaces a loaded shape file (SVG/OBJ) and loading a shape file replaces
  the picture; the FILE field shows what is loaded.
- The loaded picture is drawn (dim) under **any** shape, on the desktop window, the phone screen and the Force's live
  screen; it used to show only while the shape was USER, so with the change above it would not have shown at all.
- Desktop: the dropdowns show their value again. Since 0.10.3 every dropdown without a caption had its whole parameter
  name drawn inside the box (SUBORBIT DIRECTION, SUBORBIT SHAPE, A RATIO MODE, SAMPLE A MODE, ...), which squeezed the
  value to a few pixels on top of the arrow. Force: unchanged (its dropdowns were right).
- **BRIGHT reads brightness.** It used to score colours on a spectrogram scale (black, blue, purple, red, orange,
  yellow, white), so a bright green or cyan picture read as nearly black and the BRIGHT meter stayed empty. Now black is
  0, white is 100 and every colour counts by how bright it is.
- **Smooth readings.** Each cell of the picture map is the average of its patch of the picture (it was one pixel, which
  made BRIGHT, HUE and COLOUR flicker over any textured picture).
- **Big files load.** The file size limit goes from 4 MB to 96 MB; pictures up to 24 megapixels (a bigger one says
  "picture too big (over 24 megapixels)").
- **Cleaner outlines from pictures.** The small picture is softened before the shape is found, so halftone dots, grain
  and hairline drawings trace as the shape they make up instead of a scribble.
- OBJ shapes are unchanged: at most 4096 points and 8192 edges, walked as one line; a mesh from a 3D program is far over
  that, use the outline of the picture (PNG/JPG/SVG) or a light wireframe instead.
## 0.10.6 (Force and desktop, one release)

**Not tried on a device yet** (offline only, 2026-11-20).

- Desktop: the zip carries a **Shapes** folder like Samples: `VADER.vst3/Contents/Resources/Shapes` and `Shapes` beside the
  VST2 file. The plugin lists shapes from there as well as from its own Shapes folder (`%APPDATA%\VADER\Shapes`,
  `~/.local/share/VADER/Shapes`). Force: unchanged (the plugin folder's Shapes as before).

## 0.10.5 (Force and desktop, one release)

**Not tried on a device yet** (offline only, 2026-11-20).

- Desktop fix: the per-corner envelope of 0.10.4 did not work in the desktop plugin. A generated header defined the
  engine's parameter count twice, so the desktop dropped every value the engine changed by itself past the first 14
  parameters: ATTACK / DECAY / SUSTAIN / RELEASE never switched to the selected corner's values, and a moved line landed
  in whichever corner was shown. Now the lines follow CORNER SELECT (A, B, C, D each their own; ALL moves all four).
  The Force build was not affected; the same sequence is now a test on both (test/corner_env_test.c, the desktop host test).

## 0.10.4 (Force and desktop, one release)

**Not tried on a device yet** (offline only, 2026-11-20).

- MAIN page: the envelope is **per corner**. With CORNER SELECT on A, B, C or D, ATTACK / DECAY / SUSTAIN / RELEASE (and
  the envelope line in the box) are that corner's own envelope; on ALL they move every corner together, as before. Each
  corner's voice (or sample) runs its own envelope, so one corner can swell slowly while another plucks. The line names
  follow the selection on the Q-Link screens (ATTACK B, ATTACK ALL). Projects and presets saved by earlier versions load
  with their one envelope on all four corners, so they sound the same until a corner is edited. (New parameters are
  appended; nothing else on the page moved.)

## 0.10.3 (Force and desktop, one release)

**Not tried on a device yet** (offline only, 2026-11-20).

- SAMPLES page: each corner's SAMPLE is a **dropdown with a scrollbar** instead of a number line. Tap the field and the
  list drops over the page: ten files at a time, the chosen one marked, OFF first. Scroll with the bar (drag it), the
  data wheel (touch the bar first), the UP / DOWN tiles, or the mouse wheel on the desktop; tap a file to pick it; CLOSE
  closes. Nothing else on the page moved. (New parameters are appended, so saved projects keep their values.)
- Desktop: the window is pure black like the Force (the navy gradient and the screen's tint are gone); text stays
  white, blue only as the glow on lines and lit tiles.

## 0.10.2 (Force and desktop, one release)

**Not tried on a device yet** (offline only, 2026-11-20).

- SAMPLES page: each corner's MODE list has **OFF**, and it decides what the corner plays. OFF: only the corner's voice
  (VOICES page). ONE SHOT or a LOOP, with a SAMPLE chosen: only the sample; while it loads, or when its file is not
  found, the corner is silent, never the voice. (Before, a corner fell back to its voice whenever its sample was not
  loaded, so a SAMPLE number past the last file played the voice.) MODE now starts OFF, and the SAMPLE line stops at the
  last file found. OFF is the last entry of the list, so projects saved by earlier versions keep their mode.
- Same sound, same pages and same zips as 0.10.1 otherwise.

## 0.10.1 (Force and desktop, one release)

The same plugin as 0.10.0, packaged the way the Open MPC catalog reads it. **Not tried on a device yet** (offline only,
2026-11-13).

- Three zips, made with the catalog's current release tools (`third_party/open-mpc-release`):
  `VADER-0.10.1-mpc-armv7.zip` (32-bit MPCs and the Force, with `install.sh`), `VADER-0.10.1-mpc-aarch64.zip` (the
  64-bit MPCs: Live III, XL, One G2, Key G2, with `install.sh`) and `VADER-0.10.1-mpc-sdk.zip` (one folder for every MPC
  on MPC OS 3.10.1 or later: copy it into `VST2 Plugins`).
- Each plugin folder now has a `plugin.json`, so MPC OS 3.10.1 lists it when it is copied by hand.
- In the `-mpc-sdk.zip` folder the two binaries, `Shapes` and `Samples` sit in the folder itself (0.10.0's zip had them
  in `VST/` and `Content/`; VADER still finds its files in either layout).

## 0.10.0 (Force and desktop, one release)

VADER for the newer MPCs and for Akai's plugin format (MPC OS 3.10.1). Same sound, pages, presets, PLUG and companion
screen as 0.9.2. **Not tried on a device yet**: checked offline only (2026-11-13), see the README's Status.

- **A 64-bit build**, for the 64-bit MPCs (MPC Live III, XL and later). The 32-bit build (MPC X, Live, Live II, One,
  Key 61/37, Force) is the same code.
- **A second zip, `VADER-0.10.0-mpc-sdk.zip`**: the plugin as one folder in Akai's format (`plugin.json`, `version.xml`,
  `VST/vader-arm32.so` and `VST/vader-arm64.so`, `Plugin Skins`, `Content/Shapes` and `Content/Samples`). On MPC OS 3.10.1
  or later, turn on External Plugin Support and copy the folder into `VST2 Plugins` on a drive; `INSTALL.txt` in the zip
  has the steps. It passes the checker of Akai's MPC Plugin SDK (`tools/validate.py`).
- **`VADER-0.10.0-mpc-armv7.zip` stays as it was** (`install.sh`, `uninstall.sh`, the Shapes and Samples folders beside
  the plugin), for a modded MPC or Force and the catalog.
- VADER finds its shapes and samples in the folder's `Content` (Akai's layout) or beside the plugin (the old layout).
- The MPC host writes to the first parameter and straight back every time it prepares a plugin. That parameter is the
  selected corner's OVERTONE GEN 1: with CORNER SELECT on ALL, that would have set every corner's GEN 1 to corner A's on
  each load. VADER now recognises that pair of writes and ignores it (`test/nudge_test.c`).
- MPC allows 32 Q-Link tabs in all and VADER had 35, so three Q-Link sub-pages of the ARP page are gone: STEP OCT 1-8,
  STEP OCT 9-16 and HUMAN. Their controls are still on the ARP page, by touch.
- The Force and the desktop plugin must run the same version to PLUG, so update both to 0.10.0 together.

## 0.9.2 (Force and desktop, one release)

Same sound and behaviour as 0.9.1; **only the picture on MAIN changed**.

- The new VADER logo (the blue grid room with the glowing triangle) now fills the middle of the Force plugin's MAIN page, where the vectors were meant to be. Tap it to swap to the QR code and back, as before.
- The Force and the desktop plugin must run the same version to PLUG, so update both to 0.9.2 together.

## 0.9.1 (Force and desktop, one release)

Same sound and behaviour as 0.9.0; **only the license changed**. Tried on the Force (and the desktop plugin on a real Windows PC). The desktop zips now include the example samples, and desktop releases are full releases.

- VADER's own code (the Force plugin and the desktop plugins) is now licensed under the PolyForm Noncommercial License 1.0.0
  instead of MIT: free to use, change and share for any noncommercial purpose, not for sale. The release zips carry that
  license in their manifest. Earlier releases (0.9.0 and before) were published under MIT and stay as they were.
- Third-party code bundled in VADER (LXR-02 Open-Source, Braids/Plaits and others) stays the property of its authors under
  their own licences; the credits are in the README and `desktop/THIRD_PARTY.md`.
- The Force and the desktop plugin must run the same version to PLUG, so update both to 0.9.1 together.

## 0.9.0 (Force and desktop, one release)

Built for the Force (ARM) and the desktop plugins from the same sources. **Not yet tested on a device.**

- **PLUG**: the desktop VADER (Windows, Linux) as a mirror of the VADER on the Force. Press PLUG in the desktop window:
  the Force's screen (shape, orbiter, balls, every mode's movement, 60 frames a second, computed on the Force), its
  controls and its top line appear in the window, and every control moved in the window changes the Force at once (the
  Force wins when both move the same control at the same time). The desktop plugin is silent while plugged in. The Force
  is found on the network by a broadcast, or by an address typed after a right-click on PLUG (remembered in
  `force_address.txt` next to the Shapes folder). Both sides must run the same version. docs/DESKTOP.md.
- The Force plugin's web server (the companion screen's port 6731) now also carries the mirror (path `/mirror`), answers
  "VADER PLUG?" on UDP 6731 so a desktop can find it, and moves to 6732..6739 when 6731 is taken (the ORBIT page and the
  QR code show the port in use). The phone page is unchanged (30 frames a second).
- The engine notes which parameters changed since the last block, for the mirror; nothing else in the sound changed.

## 0.8.0 (Force and desktop, one release)

Built for the Force (ARM) and the desktop plugins from the same sources. **Not yet tested on a device.**

- **MODE page** (27 modes, three layers of eight knobs each, named live): PATH, CHASE, RECAMAN, METEOR RAIN, KEPLER,
  ROSETTE, FIGURE 8, LORENZ, ROSSLER, THOMAS, AIZAWA, PENDULUM, BOUNCE, RIPPLE, MAGNET, BOIDS, PARTICLE WAVE, OPTIMIZE,
  TRANSFER ORBIT, GRAVITY WELLS, SERPENTINE DRAGON, PARAMECIA, MEDUSA, FLATWORMS, ETHEREAL RAY, CLUMP SWARM, THUNDER.
- **35 maths shapes** beside the old ones (N-gon, butterfly, superformula, Lissajous, rose, limacon, cardioid,
  spirograph, spirals, torus knot, Mobius, harmonograph, pi Lissajous, epicycles, pulse, ADSR, polyhedra, Hilbert, Koch,
  Fourier, squeeze, de Broglie, Cotes, Poinsot, atomic, mandala, stacked spirograph, times table, toy gears), each
  with four shape numbers.
- **VOICES page**: each corner can be VADER's own generators or one of 14 voices from LXRXXL ZYNTH (the ZYNTH voices
  and tables carry their own licences, see third_party and src/zynth).
- **SAMPLES and WINDOW pages**: one WAV per corner (any rate 8-192 kHz, 8/16/24/32-bit or float, up to 30 s), played
  one-shot or looped over 1-4 bars of the tempo, rooted on C2; start, end and length controls for the selected corner.
  54 example samples ("vader 1" to "vader 54") and six sample presets.
- **PLAY page**: SELF PLAY (the orbiter plays notes from a scale), DRONE chords, POLY/DUAL/MONO, RANDOMIZE with UNDO,
  VOICE LIMIT and a CPU readout.
- **TRAVEL page**: speed LFO and curves, stop at corners, part of the path, soft turn, stretch/skew/morph/centre,
  Warp pad with reset, Focus (steer by hand), aftertouch to suborbit, MIDI CC 20/21 centre point, sound balls and
  kaleidoscope copies, suborbit direction/shape.
- **ARP**: octave per step, octave walk, humanize, chain. **FX**: the delay is now the ZYNTH delay.
- **Per corner**: GEN 2 ratio (musical or prime) and a limiter.
- **Screens**: show the real orbiter, extra balls, kaleidoscope copies and the path start/end markers.
- Desktop: the left/right arrow keys turn the pages.
- Not in this release: the freehand drawing (dropped), the modulator plugin (a later version). See docs/USER_GUIDE.md.

## Unreleased: desktop plugins (planned 0.7.0)

Desktop only; the Force plugin is unchanged. Tested on Linux, and on Windows under Wine only (not on real Windows).

- **VADER as a VST3 and a VST2 plugin for Windows and Linux.** The same engine, with the orbit screen (shape glow,
  orbit line, light trail, balls, corner bars) drawn in the plugin's own resizable window, and all six pages of the
  Force's panel plus a full-size SCREEN page. 147 automatable parameters, 16 presets, sample-accurate MIDI, the
  arpeggiator on the host's tempo, any host sample rate (the engine stays at 44.1 kHz behind a high-quality
  resampler, with its latency reported). Shapes folder: `%APPDATA%\VADER\Shapes` or `~/.local/share/VADER/Shapes`.
  See [docs/DESKTOP.md](docs/DESKTOP.md). Built with `desktop/build.sh`; no Steinberg SDK needed.
- The engine publishes the corner weights and the IM meters in its live view (the Force build is unaffected).

## 0.6.1 (2026-10-25)

Tested on an Akai Force.

- **The MAIN page's middle is a switch**: it starts on the VADER logo; tap it and it swaps to the QR code of the
  companion screen, tap again and it is the logo. The last choice is remembered (it is not part of a preset). The QR
  code is now neon blue dots on black, with blue corner markers and a bolder VADER mark, so it blends with the panel.
- The MOTION button is gone from MAIN (the companion screen's motion stays on).
- The companion screen draws the shape bigger: the square now fills more of a long, short phone screen.

## 0.6.0 (2026-10-24)

Not yet tested on a device.

- **The companion screen.** VADER's screen is now drawn on your phone, tablet or laptop: open the address shown on
  the ORBIT page (or scan the QR code on MAIN with the phone's camera) on the same Wi-Fi, and the page draws the shape,
  the orbit line, the orbiter with its light trail and the two balls, smoothly, with a FULLSCREEN button; on a phone it
  draws in landscape whichever way the phone is held. "Add to Home Screen" gives it an icon that opens it full screen
  like an app. Apple devices can also type `vader.local`. Several devices can watch at once. The Force sends 30 small
  messages a second and draws nothing itself: the sound gets the whole machine.
- **LOAD SHAPE on the page**: send a picture (PNG, JPG), an SVG or an OBJ from the phone to the Force; it lands in the
  Shapes folder and plays at once.
- **The MAIN page, redone**: three columns of bigger controls (bigger names, values and lines), and in the middle,
  instead of the screen, the QR code of the companion screen around the VADER mark, in the panel's colours. The tile
  screen (the 3000 pieces of 0.4.x) and its 288 MB of pictures are gone: the plugin loads faster and MPC redraws
  nothing while you play. MOTION now only switches the companion screen's motion.
- The live screen of 0.5.x (the overlay plane) stays in the code as an experiment, off unless a file `overlay.on` is in
  the plugin's folder.
- Fixed: a hang at start when the parameter list grew past the lookup table.

## 0.5.3 (2026-10-23)

- No tearing on the live screen: each frame is copied into the plane's buffer right after the display's vertical
  blank (a plain wait, MPC is not involved), and only the rows that changed. 0.5.2 copied at any moment, so a spinning
  shape showed two turns at once and seemed to fall apart.

## 0.5.2 (2026-10-23)

- The live screen no longer calls the display for every frame: its plane is set once when it is shown, and each frame
  is drawn in ordinary memory and copied into the plane's buffer in one pass. MPC's own screen updates never wait on
  it (0.5.0's per-frame plane swaps waited for the display's refresh, and MPC's drawing queued behind them: laggy
  readouts while the sound stayed in time). Thread priority as in 0.5.0 (0.5.1's low priority was worse).
- Looking for the screen box on the display: MPC's picture is mapped for one look and released at once (a mapping
  kept pinned MPC's buffer), and the whole-picture search runs at most twice a second (it reads a lot of display
  memory: leaving the MAIN page lagged while it ran ten times a second); otherwise only the box's last place is
  checked, eight pixels.

## 0.5.1 (2026-10-23)

- The live screen's thread runs at a low priority: MPC's own screen and touch come first on the core they share (the
  audio has cores of its own), so a busy moment drops a frame of the live screen instead of making MPC lag. 25 frames a
  second, a lighter bloom.

## 0.5.0 (2026-10-23)

Not yet tested on a device: this build is the try.

- **The live screen**: VADER draws its screen itself, straight onto a hardware overlay plane of the display, so MPC
  redraws nothing while it moves. The plugin runs inside MPC, and uses the display handle MPC already holds (no change
  to the firmware, no patch, no service: the same install as always). The drawing: the shape as an anti-aliased glowing
  line (3D shapes shaded by depth), the orbit line faint, the orbiter's light trail as a smooth fading curve, the two
  balls as soft-edged spheres with a glow, a loaded picture dimly under its shape, a bloom over the lights, scanlines
  and a vignette; 30 frames a second, slower by itself when the device is slower. The tile screen rests (empty) while
  it is up and carries on as before when it isn't.
- Where the screen box is on the display, and whether it is on screen at all, VADER reads from the picture MPC shows:
  two marker pixels in the skin's glass layer at the box's corners. The live screen hides itself on the other pages,
  when the SHAPE list is open over it, and whenever the markers can't be seen.
- Everything it finds and does goes to `overlay.log` in the plugin's folder (the display's planes and formats, the
  plane it took, where the box is, frame times, any error). A file `overlay.off` in the plugin's folder keeps the live
  screen off. Screen captures through MPC Remote don't show it (the display chip composes it, not MPC).
- With two VADER instances in one project, the first one up has the live screen; the other keeps the tile screen.

## 0.4.5 (2026-10-23)

Not yet tested on a device.

- **No more crackle with MOTION on.** 0.4.4 asked MPC to redraw 35 to 47 screen pieces every 40 ms (about 1000 a
  second; MPC redraws each one itself, which is the CPU you saw): the orbit line was redrawn as its start phase
  drifted, and the light trail re-levelled every tile along it each frame. Now the drawing is the same (the dotted
  orbit line, the light trail, the two balls at 25 frames a second) but:
  - the orbit line is worked out once, when the shape, its picture frame, ORBIT SIZE, ROTATE, SUBORBIT SIZE or the
    speed ratio changes, and then left alone;
  - the light trail is the last 14 tiles the orbiter crossed (the newest 6 bright, the rest softer): only the tile it
    enters and the one that falls off the end change;
  - the corner bars and the IMAGE meters report about 8 times a second, in steps of 5;
  - and a hard ceiling: at most 10 screen pieces a poll (250 a second), the balls first, then the trail, then the bars,
    meters and envelope, then the shape's and the orbit line's tiles in turn. A new shape or size spreads its redraw
    over a second or two instead of a burst.
  In steady play that is 4 to 8 pieces a poll (100 to 200 a second), the level of 0.4.1.
- A fresh instance, and one whose state was just restored, report only the pieces that show something (not every one
  of the 1500 screen parameters).
- A preset change no longer re-sends the whole screen.

## 0.4.4 (2026-10-23)

Not yet tested on a device.

- **The orbit line is drawn as many small dots** and always closes on itself: its loops are counted as a whole number
  per orbit, so it has no loose ends. Sharp points in it are the orbiter really turning back.

## 0.4.3 (2026-10-23)

Not yet tested on a device.

- **Two sharp balls**: the path point and the orbiter are each one sharp round dot with no glow (the orbiter 32 px, the
  path point 22 px), on layers of their own over the screen's glass. Each ball's colour shows its size, in 6 steps:
  the path point's follows ORBIT SIZE (yellow, amber, orange, red, rose, pink), the orbiter's SUBORBIT SIZE (blue, sky,
  cyan, aqua, green, lime). The orbiter passes behind the path point on the upper half of its circle.
- The balls always stay whole inside the screen: near the top or bottom edge they stop at the edge instead of
  reaching over the panel.
- **An unbroken orbit line**: every piece of the screen's lines now runs from a fixed place on a tile's edge to
  another, and the next tile starts at that same place, so the orbit line, the light trail and drawn shapes join up
  with no breaks or steps. The orbit line is faint and thin, and has a second layer of its own where it crosses itself
  or the shape, so crossings don't leave gaps. It stays still while nothing changes.
- Screen reports are budgeted (at most 48 tiles a poll, the moving ones first), so a big redraw no longer comes as one
  burst.
- Wrapper: mpc-vst-plugins #486 (no UpdateDisplay for a plain host write, so Q-Links move parameters on the automation
  screen), #487 (at most one UpdateDisplay per 50 ms), #488 (params.lock: parameters keep their index; the new ball
  parameters are appended).

## 0.4.2 (2026-10-17)

- **The orbit line and the light trail**: the screen draws the orbiter's whole path over one orbit (with its suborbit
  loops) as a faint thin line, and the part the orbiter has just passed lights up: bright and thick right behind it,
  then a softer tail, then the faint line. It is worked out from the orbit and suborbit speeds, so it follows the real
  curve and turns, grows, spins and tilts with the shape. It has its own layer, so it no longer cuts the shape's line.
- **ROTATE, 3D SPIN, 3D TILT and ORBIT ENV on the MAIN page** (the SHAPE section). With ALT on, that section shows
  VIBRATO / TREMOLO, and the ORBIT section DETUNE, GLIDE, VELOCITY and VOLUME. New Q-Link set MAIN 3.

## 0.4.1 (2026-10-17)

- PNG and JPG outlines are smoothed (the traced pixels made a staircase), so a loaded picture draws as a clean line.
- The page previews show your shape as MPC shows it once it has read the pictures VADER writes.

## 0.4.0 (2026-10-17)

Not yet tested on a device.

- **IMAGE page**: a picture plays the sound. A PNG or JPG loaded as the shape is also the IMAGE. Four MODs, each FROM a
  source (BRIGHT on a spectrogram colour scale, HUE, COLOUR, DEPTH as a landscape slope, TURN of the outline, HEADING
  of the outline) TO a destination (CUTOFF, RESO, OCTAVE in whole octaves, PITCH in semitones, GEN 1, GEN 2, BLEND,
  LEVEL), with AMOUNT (-100..+100), SMOOTH and a live NOW meter. Per timbre; saved with projects and MY PRESETS.
- **Finer screen pictures**: 12 size steps for the built-in shapes and fine turn steps over each shape's symmetry (a
  STAR every 12 degrees); CUBE and ICOSA ready-drawn while they spin. Drawn as solid glowing lines again.
- **25 screen updates a second** (was 10): the orbiter and the trail move more smoothly.
- **Your own shape on the screen (experiment)**: loading a 2D shape writes its pictures into the plugin's skin folder;
  close and reopen the VADER window to see whether MPC shows them.
- Fixed: PNG and JPG outlines were traced wrongly (a picture could load as a tiny square); they now follow the shape.
- Fixed: the fader strip was taller than MPC allows.

## 0.3.2 (2026-10-17)

- **No more clicks when you turn ORBIT SIZE**: ORBIT SIZE, SUBORBIT SIZE and ROTATE now glide to their new value
  (about 40 ms) instead of jumping in steps, in every patch.
- The cloud of dots is gone; the suborbit's trail line is back (bright cyan line pieces behind the orbiter).
- The orbiter stays a round dot.

## 0.3.1 (2026-10-16)

- The orbiter's trail line is gone (it was drawn in coarse pieces and looked ragged); the trail is the fading cloud of
  dots behind the orbiter.
- The orbiter is one round dot that moves in 2 px steps and is never cut at a tile's edge.

## 0.3.0 (2026-10-16)

Not yet tested on a device.

- **Stipple screen**: a layer of fine dots under the lines. They cloud around the shape, follow the orbiter as a
  fading trail and gather at each corner as loud as that corner is heard. The shape and the trail are drawn as chains
  of dots. The dot layer is 16 x 8 tiles whose density blends smoothly into its neighbours (no blocks).
- **Black boxes, white text**: every field, list and button is black; names and captions are white.
- **Bigger text**: no small help text on the pages; labels never drop below 17 px (short names on MAIN:
  GEN 1, GEN 2, BLEND, CUTOFF, RESO, DLY TIME, FEEDBACK, CH SPEED, CH DEPTH, CH COLOUR).
- Lighter glass over the screen, for more contrast.

## 0.2.1 (2026-10-16)

- Packed under **L'Cronx**: the plugin folder is now `L'Cronx - VST - VADER` and MPC lists the maker as L'Cronx.
  If you installed 0.2.0, run its `uninstall.sh` first (copy out `User Presets` if you saved any), then install 0.2.1.
- The installer handles a ' in the folder name.

## 0.2.0 (2026-10-16)

Not yet tested on a device.

- **The screen, sharper**: the built-in 2D shapes are ready-drawn glowing pictures (following ORBIT SIZE and ROTATE in
  steps). The tiles are finer (32 × 16) and hold straight pieces at 24 angles, so lines stay straight; the orbiter and
  the path point move in small steps. A glass layer (scanlines, darker edges) on top. The square is drawn at its true
  proportions.
- **Black** background behind everything.
- **MY PRESETS** on the ORBIT page: 999 slots of your own (SLOT, SAVE, LOAD), files in `User Presets/`.
- **Shapes from the card**: a `VADER Shapes` folder on the SD card or a USB drive is read too.
- Fixed: notes kept sounding forever after changing preset. A preset change now stops every note, and a note-off always
  finds its note.
- Fixed: loading a shape file could fail with "can't open the file".

## 0.1.0 (2026-10-16)

First release: not yet tested on a device.

- Four corners, each two overtone generators (32 additive spectra, band-limited), a blend (MIX, AM, PM, AM+PM, PD, RING,
  FOLD) and a filter (LP12, LP24, BP, HP, LADDER) after the blend or on either generator.
- The orbiter: 15 built-in shapes (two in 3D), a USER shape from SVG, OBJ, PNG or JPG files, the suborbit, rotation,
  3D spin and tilt, tempo sync, retrigger, the envelope on the orbit's size. SHAPE SOUND plays the shape as audio.
- Two timbres, layered or split; 8 or 16 voices; unison up to 8, glide, vibrato, tremolo.
- Arpeggiator with a 16-step pattern, synced to MPC.
- Drive, chorus, ping-pong delay (TAP), reverb, master resonance.
- 16 presets in MPC's PRESET menu.
- Five pages (MAIN, CORNERS, ORBIT, ARP, FX) with line controls, a strip showing the last control touched, and a live
  line screen: the shape, the orbiter's trail and the envelope.

- Suborbit shape MOBIUS: swings across the path with a half turn per lap (twisted ribbon).
- Kaleidoscope: every second copy is now mirrored (not only rotated), in the sound and on the screens.
- IMAGE page: new sources LINE COLOUR and LINE WAVE (colour along the line, for spirographs).
- FOURIER shape: new LOADED option rebuilds your loaded shape from circles.
- Desktop: MIDI CC 22 / CC 23 turn to the previous / next page.
- MOBIUS suborbit now follows the path's 3D Frenet frame (twists in depth on 3D shapes, flat on 2D ones).
- Desktop zips now include the example samples (inside VADER.vst3, and a Samples folder beside the VST2 file); the plugin finds them without copying.
