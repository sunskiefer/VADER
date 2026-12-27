# VADER for Windows and Linux (VST3 + VST2)

The same VADER engine as on the Force, as a desktop plugin, with the orbit screen (glowing shape, orbit line, light
trail, the two balls, corner bars) drawn in the plugin's own window.

## Install

| | VST3 | VST2 |
|---|---|---|
| **Windows** (64-bit: `-windows-x86_64.zip`; 32-bit hosts: `-windows-i686.zip`, since 0.10.2) | copy the folder `VADER.vst3` to `C:\Program Files\Common Files\VST3\` | copy `VADER-vst2.dll` to your VST2 folder (for example `C:\Program Files\VSTPlugins\`) |
| **Linux** (x86_64) | copy the folder `VADER.vst3` to `~/.vst3/` | copy `VADER-vst2.so` to `~/.vst/` |

Then rescan plugins in your host. VADER is an instrument (no audio input, stereo out, MIDI in).

## Shapes folder

- Windows: `%APPDATA%\VADER\Shapes`
- Linux: `~/.local/share/VADER/Shapes` (`$XDG_DATA_HOME` is honoured)

The example shapes are put there the first time the plugin runs (once; the file `.examples_installed` marks it).
Your own pictures (PNG, JPG), SVG and OBJ files can stay where they are (0.11.1): click **FILE** on the ORBIT or IMAGE page,
then **ADD FOLDER**, and open any file in the folder you want. That file loads, and the folder is in the list from then on, under its own name,
with its subfolders; WAV files in it are in the SAMPLES lists too. The folders are remembered in `folders.txt` next to the
Shapes folder: delete a line there to take one out. Nothing is copied or moved. Names may be any length and in any letters.

Since 0.10.6 the zip also carries a `Shapes` folder, like `Samples`: inside the VST3 bundle (`VADER.vst3/Contents/Resources/Shapes`)
and beside the VST2 file (`Shapes` or `VADER Shapes`). Files in those folders are listed too, so a shape can travel with the
plugin; RESCAN (ORBIT page) picks up files added while the plugin runs.

## The window

Resizable (it starts at 1280 x 668). The tabs on top are the pages of the Force's screen: MAIN, CORNERS, ORBIT,
IMAGE, ARP, FX, MODE, VOICES, PLAY, TRAVEL, SAMPLES and SCREEN, which is the orbit view full size. Drag a control to change it, use the mouse wheel for
fine steps, click twice quickly to reset it. Lists (preset, shape, modes) open as a popup; Esc closes it. The 133 presets come in sheets of 60: BACK, NEXT or the mouse wheel; a click on the one you are on loads it again as saved. The page
layouts and the parameters come from the same sources as the Force build, so they never drift apart. See the
[user guide](USER_GUIDE.md) for what every control does.

## PLUG: the window as the Force's screen

Press **PLUG** (top, next to the top line) and the desktop VADER becomes a mirror of the VADER running on your Force:

- The screen shows the Force's shape, orbiter, balls and every mode's movement, exactly as the Force computes them
  (the Force sends its screen data 60 times a second; nothing is simulated on the PC), drawn in the window's full
  quality.
- Every control shows the Force's value, and the top line is the Force's top line (the control last touched there).
- Turn a control here and the Force changes at once: a mirror both ways. If both sides move the same control at the
  same moment, the Force wins.
- The desktop plugin is silent while plugged in: the Force makes the sound.

How it connects: the PC and the Force must be on the same network (Wi-Fi or wired; the Force's network settings are in
MPC's PREFERENCES). PLUG first looks for the Force by itself (a broadcast on the local network); the address it finds,
or one you typed, is remembered in `force_address.txt` next to the Shapes folder, and used next time. If nothing is
found ("NO FORCE FOUND"), **right-click PLUG**, type the Force's address (the one shown on VADER's ORBIT page under
COMPANION SCREEN, without the `http://` and the port; `address:port` also works) and press Enter. Esc cancels.

The top line while plugging: FINDING THE FORCE... / PLUGGING IN... / CAN'T REACH <address> (it keeps trying while PLUG
is on) / FORCE HAS VADER x.y.z (the Force runs another version: both must run the same one, the parameters have to
match). Click PLUG again to unplug; the window goes back to its own engine.

While plugged in (0.11.1) the window turns to the page you open on the device, and the device to the page you open in the window (0.11.2; on
an MPC, open each page there once by hand first). The SCREEN page is only in the window. Also, the lists of files, samples and slots are the
device's own. How it knows the page: each page's picture has a few marked pixels in two corners, and the plugin looks for them in
the picture on the display, a few times a second, only while a computer is plugged in. If a device doesn't let it look, the
pages just don't follow. A file named `pagefollow.off` in the plugin's folder on the device switches it off.

## The screen on a phone or tablet

The ORBIT page shows an address under COMPANION SCREEN (0.11.1). Open it in the browser of a phone, tablet or another computer
on the same network and it shows VADER's screen, like the Force's. It is there once the window has been opened. While plugged in, the address is the
device's. Windows may ask once whether your DAW may use the network: allow it for private networks.

The link uses the Force plugin's web port (6731, the companion screen's), so nothing else on the Force is touched:
SSH, other plugins, the companion page on the phone all keep working beside it. Up to 8 devices (phones and desktops
together) can be plugged in at once. The screen data is a few kilobytes a second; a loaded picture goes once.

## Presets, and moving them to the Force

Save your own sounds with **MY PRESETS** (ORBIT page, bottom right): turn SLOT, press SAVE. They are files,
`USER 001.vader` and so on, in the `User Presets` folder next to the `Shapes` folder:
Windows `%APPDATA%\VADER\User Presets`, Linux `~/.local/share/VADER/User Presets`.

The Force plugin uses the same files: copy them into `L'Cronx - VST - VADER/User Presets/` on the Force, turn SLOT to the
number and press LOAD. If a sound uses your own shape, picture or samples, copy those files to the Force too.
Presets stored by a DAW (its own preset menu or the project) are not these files and do not load on the Force.
This path has not been tried on a real Force yet.

## In the host

- Every control is an automatable parameter (the global settings first, then the sound, then the buttons).
- Presets: a VST3 host that shows a plugin's program list shows the 133 names there; a VST2 host doesn't (DPF gives it one
  program). The full sound is saved with the project and in the host's own presets.
- A saved project or host preset loads as it was saved (0.11.1). Until 0.11.0 a host could save a button as pressed, and loading
  then pressed it: RANDOMIZE changed the sound. Files saved that way load right in 0.11.1.
- Any host sample rate works: the engine runs at 44.1 kHz and the plugin resamples (Kaiser windowed sinc, error
  better than -94 dB on the tones tested) and reports its latency. At exactly 44.1 kHz nothing is resampled.
- MIDI timing is sample-accurate, and the arpeggiator follows the host's tempo and position.
- CPU: about 5 to 6 % of one core with 10 voices.

## Build

```
desktop/build.sh linux        # build/desktop/bin/        needs cmake, g++, python3, X11 + OpenGL dev packages
desktop/build.sh windows      # build/desktop-win/bin/    cross-compile, needs g++-mingw-w64-x86-64-posix
desktop/build.sh windows32    # build/desktop-win32/bin/  the 32-bit Windows plugins, needs g++-mingw-w64-i686-posix
desktop/build.sh package 0.7.0   # dist/*.zip
test/desktop_test.sh          # loads the VST2 in a small host and plays it
```

No Steinberg SDK is needed: DPF provides the VST2 and VST3 interfaces from clean-room headers.

## What was tested

- Linux: Steinberg's VST3 validator (47 of 47 checks), the VST2 host test, screenshots of every page under Xvfb.
- Windows: cross-compiled; the VST2 DLL host test and screenshots of every page ran under Wine. **Not yet tried on
  real Windows and not in a real DAW**, and the VST3 on Windows was not run. Please report what you find.
- `.github/workflows/desktop.yml` builds both; it has not run yet.

## Limits

- 64-bit x86 only. No macOS build.
- The host sees one program (DPF's VST2 limit); use the PRESET parameter or the PRESET field in the window.
- The QR code and the name `vader.local` are the device's only; the address is on the ORBIT page.

Third-party code: see [THIRD_PARTY.md](../desktop/THIRD_PARTY.md). VST is a trademark of Steinberg Media Technologies GmbH.
