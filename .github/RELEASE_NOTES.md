# Which file do I need?

| Your device | Its MPC OS | Download |
|---|---|---|
| **Akai Force, MPC X, Live, Live II, One, Key 61, Key 37** (Gen 1), modded | any 3.x, **3.9.1 included** | `VADER-0.11.4-mpc-armv7.zip` |
| **MPC Live III, XL, One G2, Key G2** (Gen 2), modded | any 3.x | `VADER-0.11.4-mpc-aarch64.zip` |
| **Any of the devices above, not modded** | **3.10.1 or later only** | `VADER-0.11.4-mpc-sdk.zip` |
| **Windows or Linux computer** (VST3 and VST2) | | the [desktop-0.11.4 release](https://github.com/sunskiefer/VADER/releases/tag/desktop-0.11.4) |

Take **one** file. It is the same VADER in all of them: same sound, pages and presets.

- **Modded** means you can log in to the device over SSH (MockbaMod, for example) or you use the Open MPC Plugin Manager. The Plugin Manager picks the right file for you. By hand, follow `INSTALL.md` inside the zip.
- **Not modded:** on the MPC open Preferences, Enhancements (Beta), and turn on Enable Enhancements and External Plugin Support. Copy the `L'Cronx - VST - VADER` folder from the zip into a folder named `VST2 Plugins` at the top of a USB stick, an SD card or the internal drive.
- MPC OS 2.x is not supported.
- **PLUG** (the desktop window as the screen of your Force or MPC) works with all three MPC files. The desktop and the device must both have 0.11.4.

## New in 0.11.4

- **The 111 SunsKiefer presets sound as they were made**: they open on their own timbre, with their own voice count, samples and voices.
- **Changing preset is light**: only what is different is reported, a few values at a time, and the sample of the preset before never sounds.
- **PLUG turns pages both ways**: open a page on the device and the desktop follows; open one on the desktop and the device follows.
- 21 pictures more in the FILE list.

## New in 0.11.1

- Your sounds come back as saved: the shape or picture and all four samples, by name. A missing file is named, never replaced.
- Loading a preset or project never presses a button (RANDOMIZE could change the sound).
- Changing preset cuts the old sound at once: no delay or reverb tail.
- Tap the preset name for the whole list; one click of the wheel is one preset.
- FILE opens folders, loads names of any length, and leaves your files where they are.
- PLUG: the desktop follows the page you open on the device and lists the device's own files.
- A new look on every page and in the desktop window. Every control stays where it was.
- 133 presets, 111 of them new, by SunsKiefer.
- Four PRO voices from PrLogueXXL: two oscillators with cross modulation, noise, KORG's wavetables, and phase modulation in 16 types.
- The sample's START, END and LENGTH are on the VOICES page. The WINDOW page is gone.

**Tested:** 0.11.4 was tried by the author on an Akai Force (MPC OS 3.9.1), with PLUG to the desktop plugin on Windows (2026-12-27). Not yet tried on the newer MPCs; 0.10.7 was, on an MPC Live III (3.10.1).

How to use it: [the user guide](https://github.com/sunskiefer/VADER/blob/main/docs/USER_GUIDE.md). Older versions: [CHANGELOG.md](https://github.com/sunskiefer/VADER/blob/main/CHANGELOG.md). Licence: PolyForm Noncommercial 1.0.0; the licences of the code by others are in the zip's `Licenses` folder.
