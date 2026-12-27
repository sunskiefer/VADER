# Which file do I need?

| Your computer | Your DAW | Download |
|---|---|---|
| **Windows** | 64-bit (nearly every DAW today) | `VADER-0.11.4-desktop-windows-x86_64.zip` |
| **Windows** | an old 32-bit DAW or host | `VADER-0.11.4-desktop-windows-i686.zip` |
| **Linux** | 64-bit | `VADER-0.11.4-desktop-linux-x86_64.zip` |
| **Akai Force or MPC** | | not here: the [v0.11.4 release](https://github.com/sunskiefer/VADER/releases/tag/v0.11.4) |

Each zip holds both plugins: **VST3** is `VADER.vst3`, **VST2** is `VADER-vst2`. Install the one your DAW reads. There is no Mac version.

**PLUG** links this window to the VADER on your Force or MPC, Gen 1 or Gen 2. Both sides must have 0.11.4.

## New in 0.11.4

- **The 111 SunsKiefer presets sound as they were made**: they open on their own timbre, with their own voice count, samples and voices.
- **Changing preset is light**: only what is different is reported, a few values at a time, and the sample of the preset before never sounds.
- **PLUG turns pages both ways**: open a page on the device and the desktop follows; open one on the desktop and the device follows.
- 21 pictures more in the FILE list.

## New in 0.11.1

- Your sounds come back as saved: the shape or picture and all four samples, by name. A missing file is named, never replaced.
- Loading a preset or project never presses a button (RANDOMIZE could change the sound).
- Changing preset cuts the old sound at once: no delay or reverb tail.
- The window shares its screen with phones and tablets: the address is on the ORBIT page.
- FILE opens folders, loads names of any length, and leaves your files where they are.
- PLUG: the desktop follows the page you open on the device and lists the device's own files.
- ADD FOLDER: any folder of your computer joins the lists.

And from 0.11.0, which was not released:

The new look, 133 presets (111 new, by SunsKiefer), four PRO voices from PrLogueXXL, and the sample's START, END and LENGTH on the VOICES page. The preset list opens in sheets of 60. It has everything the Force version has.

![VADER desktop: the orbit screen on the MAIN page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-main.png)

![The full-size SCREEN page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-screen.png)

![ORBIT page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-orbit.png)
![CORNERS page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-corners.png)
![IMAGE page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-image.png)
![FX page](https://raw.githubusercontent.com/sunskiefer/VADER/main/docs/img/desktop/vader-desktop-fx.png)

Install steps, folders and limits: docs/DESKTOP.md (also inside each zip as README.md).

**Tested (0.11.4):** Windows 64-bit: played by the author in a DAW (VST3), with PLUG to an Akai Force (2026-12-27). Linux: the VST2 host test, the window, and PLUG against both MPC builds in an emulator. Windows 64-bit: the VST2 opened and drew under Wine. The 32-bit Windows plugins and the Windows VST3s are built but were not opened. Earlier versions were played on a real Windows PC by the author. Please report what you find.
