# Acid Drip: bassline synth, DRIFT, KEYS, SFX and drum machine

Acid Drip is a DIY groovebox with five instruments: a 16-step acid bassline synth, a second synth voice (DRIFT), a chord and note synth (KEYS), a sound-effects synth (SFX) and a 16-pattern drum machine. It uses an RP2040 (Raspberry Pi Pico), the Mozzi audio library, a 320 × 240 colour screen and 16 Cherry MX pads.

<p align="center">
  <a href="https://www.instructables.com/Acid-Drip-a-Acid-Bassline-Synth-Running-on-a-Raspb/"><img src="https://img.shields.io/badge/Build%20guide-Instructables-orange?style=for-the-badge" alt="Build guide on Instructables" /></a>
  &nbsp;
  <a href="https://youtu.be/anotb2mvv04"><img src="https://img.shields.io/badge/Video-YouTube-red?style=for-the-badge" alt="Video on YouTube" /></a>
</p>

<!-- V6 photos: replace the three images below when the new photos are ready. -->
<p align="center">
  <img src="DVJM1456.JPG" width="32%" alt="Acid Drip, angle view" />
  &nbsp;
  <img src="KKUL8226.JPG" width="32%" alt="Acid Drip, front view" />
  &nbsp;
  <img src="CHRJ9214.JPG" width="32%" alt="Acid Drip, perspective view" />
</p>

> **Note:** The photos show an older build. Photos of the V6 build are coming soon. Until then, here are the V6 board and front panel in KiCad's 3D view:

<p align="center">
  <img src="docs/images/V6_board_front_3D.png" width="48%" alt="V6 board, front (3D view)" />
  &nbsp;
  <img src="docs/images/V6_board_back_3D.png" width="48%" alt="V6 board, back (3D view)" />
</p>

<p align="center">
  <img src="docs/images/V6_front_panel_3D.png" width="60%" alt="V6 front panel (3D view)" />
</p>

To see how the controls line up, open the [V6 main board](https://ecadforge.app/?url=https%3A%2F%2Fgithub.com%2Flonesoulsurfer%2FAcid_Drip_Bassline_and_Drum_Synth%2Fblob%2Fmain%2Fhardware%2FV6%2FKiCad_PCB%2FAcid_Synth_6.kicad_pcb&view=pcb) and [V6 front panel](https://ecadforge.app/?url=https%3A%2F%2Fgithub.com%2Flonesoulsurfer%2FAcid_Drip_Bassline_and_Drum_Synth%2Fblob%2Fmain%2Fhardware%2FV6%2FFront_Panel%2FAcid_Synth_panel.kicad_pcb&view=pcb) side by side in your browser.

## Board versions

| Board | Status | Files | Firmware |
|-------|--------|-------|----------|
| **V6** | Current | [hardware/V6](hardware/V6/) | The `V6-board` `.uf2` file in the [latest release](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest) |
| **V5** | Archived | [archive/V5](archive/V5/) | The `V5-board` `.uf2` file in the [latest release](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest). See [V5 board](#v5-board-archived). |

> **Important:** Use the `.uf2` file for **your** board. The V6 file does not work correctly on a V5 board: on the V5 board, GP8 is the screen reset.

## What is new in V6

**The board**

- **Own sync jack.** The sync jack has its own pin (GP8), with a 1K resistor and two BAT43 clamp diodes. On the V5 board, sync and audio shared GP2 through a switch. The V6 board has no sync switch, and the drums, DRIFT, KEYS and SFX always play on their own output.
- **Sync is a setting.** Set SYNC OFF, IN or OUT on the SETTINGS page (hold pads 1+9, then pads 14 / 15 / 16), at any time. There is no power-on menu.
- **GP8 freed for sync.** On the V5 board, GP8 was the screen reset. On the V6 board, the screen reset is on the Pico RUN pin, so the screen resets with the Pico. This frees GP8, and GP8 is now the sync pin. GP2 is now only audio.
- **New front panel.** The labels show the new chords: DRUM (9+10), SYNTHS (11+12), CHAINING (13+14) and MIX EDIT (15+16).

**The firmware (6.4)**

- **Two new synth engines since V5:**
  - **KEYS:** play chords or notes on the pads, in the key of the acid pattern. 5 sounds (PAD, STAB, ORGN, EPNO, MOOG), an arpeggiator, LATCH and a looper.
  - **SFX:** 8 live sound effects (SIREN, LASER, PWM, MOOG, TALK, ZAP, BOMB, WAH) with their own echo, tempo sync, GLIDE and LATCH.
- **MIX page** (pads 15+16): a level and a mute for each engine (DRUMS, ACID, DRIFT, KEYS, SFX), plus acid DRIVE.
- New chords: pads 11+12 go through the synth screens ACID → DRIFT → KEYS → SFX, pads 13+14 start pattern chaining.
- The whole session is saved automatically, with UNDO (pads 7+8+1), new acid sounds, step FX, drum ROLL and more. The [CHANGELOG](CHANGELOG.md) lists every change.

## Download the firmware

<p align="center">
  <a href="https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest"><img src="https://img.shields.io/badge/Download-latest%20firmware%20(.uf2)-2ea44f?style=for-the-badge" alt="Download the latest firmware" /></a>
</p>

The latest release has two `.uf2` files. Download the one for your board:

- `AcidDrip-v6.4.1-V6-board.uf2` for the **V6 board**
- `AcidDrip-v6.4.1-V5-board.uf2` for the **V5 board**

> **Warning:** Do not use **Code → Download ZIP** to get the firmware. That ZIP has the source code only. It does not have the `.uf2` file. Get the `.uf2` file from the [latest release](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest).

## Build guide and video

The full build guide, with photos of each step, is on Instructables: [Acid Drip on Instructables](https://www.instructables.com/Acid-Drip-a-Acid-Bassline-Synth-Running-on-a-Raspb/).

[![Acid Drip demo video](https://img.youtube.com/vi/anotb2mvv04/maxresdefault.jpg)](https://youtu.be/anotb2mvv04)

Click the image to watch the video on YouTube.

## What you need (V6 board)

### Hardware

| Part | Details |
|------|---------|
| Microcontroller | Raspberry Pi Pico (RP2040). Not a Pico 2. |
| Screen | ILI9341, 2.8 in, 320 × 240, SPI |
| Pads | 16 × Cherry MX switches (2 rows of 8) |
| Pots | CUTOFF, RESONANCE, DELAY (decay) and MIX |
| Audio out | One 3.5 mm jack. Acid (GP15) and the drums, DRIFT, KEYS and SFX (GP2) meet at the mix node. The MIX pot sets the GP2 level. |
| Sync in or out | A second 3.5 mm jack on GP8. In or out is a setting. |
| Power | 5 V on the JST connector (J3), with a power switch. The parts list has a battery, charger and boost converter. |

All files for the V6 board are in [hardware/V6](hardware/V6/):

| Folder | Contents |
|--------|----------|
| [KiCad_PCB](hardware/V6/KiCad_PCB/) | KiCad files for the PCB (KiCad 10) |
| [Front_Panel](hardware/V6/Front_Panel/) | KiCad and Inkscape files for the front panel. The panel is a PCB. |
| [Gerber_Files](hardware/V6/Gerber_Files/) | Gerber files for the PCB and the front panel, ready to order |
| [Parts_List](hardware/V6/Parts_List/) | Parts list (PDF and Excel) |

The schematic is [Schematic_V6.png](hardware/V6/Schematic_V6.png) (also as [PDF](hardware/V6/Schematic_V6.pdf)).

### Wiring (V6 board)

```
TFT   : SCK=GP6  SDA=GP7  DC=GP10  CS=GP13  RST=Pico RUN pin
Pots  : CUT=GP26  RES=GP27  DCY=GP28
Sync  : IN/OUT=GP8 (1K + BAT43 clamp diodes)
Audio : Acid=GP15   Drums/DRIFT/KEYS/SFX=GP2

Top row pads (steps 1-8):
  GP14=pad1  GP12=pad2  GP11=pad3  GP16=pad4
  GP17=pad5  GP19=pad6  GP20=pad7  GP21=pad8

Bottom row pads (steps 9-16 / FUNC select):
  GP0=pad9   GP1=pad10  GP3=pad11  GP4=pad12
  GP5=pad13  GP9=pad14  GP18=pad15 GP22=pad16
```

The V5 board has the same pads and pots. Only the screen reset (GP8) and sync (GP2, shared with audio) are different.

### Software (only if you compile the firmware yourself)

- Arduino IDE 2
- Board package: **Raspberry Pi Pico/RP2040** by Earle Philhower
- Libraries (install them with the Library Manager):
  - **Mozzi** (version 2)
  - **Adafruit GFX Library**
  - **Adafruit ILI9341**

## Install the firmware

A `.uf2` file is the firmware, ready to use. You do not need the Arduino IDE to install it. You copy it to the Pico, as you copy a file to a USB stick.

> **Important:** The `.uf2` file is for the **Raspberry Pi Pico (RP2040)**. It does not work on a Pico 2 (RP2350). For a different RP2040 board, compile the firmware yourself (see [Compile the firmware](#compile-the-firmware-for-developers)).

### Step 1: Download the file

1. Go to the [latest release](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest).
2. In the **Assets** list, click the `.uf2` file. Your browser downloads it.

Take the file for your board: `V6-board` or `V5-board`. For older firmware, see [V5 board (archived)](#v5-board-archived).

### Step 2: Copy the file to the Pico

Use method A if you can reach the **BOOTSEL** button on the Pico. Use method B if the Pico is inside a case.

#### Method A: with the BOOTSEL button

1. Disconnect the USB cable from Acid Drip.
2. Push and hold the **BOOTSEL** button. It is the small white button on the Pico.
3. While you hold the button, connect the USB cable to your computer.
4. Release the button. A drive with the name **RPI-RP2** opens on your computer.
5. Drag the `.uf2` file onto the **RPI-RP2** drive.
6. Wait about 5 seconds. The drive closes, the Pico restarts, and Acid Drip starts.

Windows can show a message that the drive was not ejected correctly. You can ignore this message.

If the **RPI-RP2** drive does not open:

- Disconnect the USB cable and do the steps again. Push the button **before** you connect the cable.
- Use a different USB cable. Some cables supply only power and do not send data.

#### Method B: without the BOOTSEL button (Windows)

This method uses a tool from the Arduino IDE. You must install the Arduino IDE and the **Raspberry Pi Pico/RP2040** board package first. See [Software](#software-only-if-you-compile-the-firmware-yourself).

1. Connect Acid Drip to your computer with the USB cable.
2. Close the Arduino IDE.
3. Find the COM port of Acid Drip. Open **Device Manager** and look under **Ports (COM & LPT)**. An example is `COM5`.
4. Open the folder that has the `.uf2` file in File Explorer.
5. Click in the address bar. Type `powershell` and push **Enter**. A PowerShell window opens in that folder.
6. Paste these lines. Change `COM5` to your COM port, and change the file name to the name of your file.
7. Push **Enter**.

```powershell
$base = "$env:LOCALAPPDATA\Arduino15\packages\rp2040"
$py = (Get-ChildItem "$base\tools\pqt-python3" -Recurse -Filter "python3*.exe" | Select-Object -First 1).FullName
$tool = (Get-ChildItem "$base\hardware\rp2040" -Recurse -Filter uf2conv.py | Sort-Object FullName -Descending | Select-Object -First 1).FullName
& $py -I $tool --serial COM5 --family RP2040 --deploy ".\AcidDrip-v6.4.1-V6-board.uf2"
```

8. Wait about 10 seconds. Acid Drip restarts with the new firmware.

This is the same method that the Arduino IDE uses when you click **Upload**.

> **Note:** Your session and your 4 save slots are at the end of the flash memory. A new `.uf2` file does not write to that area, so your saves stay. If a pattern is important to you, write it down before you install new firmware.

## Compile the firmware (for developers)

1. Install the software in [Software](#software-only-if-you-compile-the-firmware-yourself).
2. Open `src/Acid_Drip_Drum_Acid_Drift_V6/Acid_Drip_Drum_Acid_Drift_V6.ino`. The other files in that folder open as tabs.
3. Set the board near the top of the file: `#define BOARD_V6 1` for the **V6 board**, or `#define BOARD_V6 0` for the **V5 board**.
4. In the **Tools** menu, set these values:
   - **Board:** Raspberry Pi Pico
   - **Flash Size:** 2MB (no FS)
   - **CPU Speed:** 200 MHz
   - **Optimize:** Small (-Os) (standard)
   - **USB Stack:** Pico SDK
5. Connect the Pico.
6. Click **Upload**.

## How to play

### First steps

1. Connect USB power. Acid Drip starts on the ACID screen. Nothing plays.
2. Push pads **1+2** together. The acid pattern plays. Push pads 1+2 again to stop it.
3. Tap pads 1-16 to turn steps on and off.
4. Turn **CUT**, **RES** and **DCY** to change the sound.
5. Push pads **9+10** together for the drums. Push pads 1+2 to start the drums. Push pads 9+10 again to go back.
6. Hold pads **11+12** together for the next synth: ACID, then DRIFT, then KEYS, then SFX.
7. Push pads **7+8** together for FUNC mode. The bottom row selects a page (sound, riff, tempo and more). The top row selects a value.

Acid Drip saves your session automatically when everything is stopped. While it plays, hold pads **8+16** for 1 second to save. When the dot at the top right of the screen is green, you can disconnect the power. The next time you start Acid Drip, your session comes back.

If you load a slot or a riff by mistake, hold pads **7+8** and tap pad **1** (UNDO).

To start again from the beginning, hold pads **1+2** for 1 to 4 seconds, then release them. The patterns of all engines reset. Your 4 save slots, the acid SETTINGS and MODE pages and the MIX levels stay.

### Manual and quick reference

The [user manual](docs/MANUAL.md) tells you how to use the acid synth, DRIFT, KEYS, SFX, the beat machine, saving, FUNC mode, MIX EDIT and sync.

The [quick reference guide](Acid_Drip_Quick_Reference_Guide.pdf) is a short summary (PDF). It is for firmware 6.2 and does not have SFX and the new chords yet. The manual is up to date.

## V5 board (archived)

The V5 board is the board before V6. Its files are in [archive/V5](archive/V5/): KiCad, front panel, Gerber files, parts list and schematic. They are kept for people who have a V5 board. For a new build, use the V6 board.

Firmware for the V5 board:

| Firmware | Where | Notes |
|----------|-------|-------|
| **6.3 and later** | The `V5-board` `.uf2` file in the [latest release](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/latest) | All the new features, including SFX. Built from the same source as the V6 file. Tested on a V5 board. |
| **6.2.0** | [Release 6.2.0](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/tag/v6.2.0) | The last firmware made only for the V5 board (ACID, DRIFT, KEYS, drums). |
| **V5 (5.x) and V4** | [Release 5.1.0](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/tag/v5.1.0) | The original V5 firmware (ACID, DRIFT, drums). Source code and `.uf2` files. |

On the V5 board, sync uses GP2 and the sync switch: hold pad 14 at power-on for the SYNC MODE menu. See [Sync in and sync out](docs/MANUAL.md#sync-in-and-sync-out). The V5 front panel shows the old chords (9+10+11 for the synths, 12+13 for chaining). With firmware 6.3, use 11+12 and 13+14.

## Files in this repository

| Folder or file | Contents |
|----------------|----------|
| `src/` | Firmware source. One source for both boards (`BOARD_V6`). Older versions are in the releases. |
| `hardware/V6/` | V6 board: KiCad, front panel, Gerber files and parts list |
| `archive/V5/` | V5 board (archived): KiCad, front panel, Gerber files, parts list and schematic |
| `Acid_Drip_Quick_Reference_Guide.pdf` | Short summary of the controls (firmware 6.2) |
| `docs/MANUAL.md` | User manual |
| `CHANGELOG.md` | Changes in each firmware version |

## Credits

- The acid synth engine is adapted from [Badass Bass](https://github.com/Tschibo00/BadAssbasSSynth) by Tschibo00 ([video](https://www.youtube.com/watch?v=MvDILHYImc4)).
- The drum engine is adapted from [DrumKid](https://github.com/mattybrad/drumkid) by Matt Bradshaw ([video](https://www.youtube.com/watch?v=509iZGjnVhM)).
- Acid Drip uses the [Mozzi](https://sensorium.github.io/Mozzi/) audio library.
- Hardware design and firmware: Marcus ([lonesoulsurfer](https://github.com/lonesoulsurfer)).

## Support

Do you like this project? You can support my work on [GitHub Sponsors](https://github.com/sponsors/lonesoulsurfer).

## Licence

- **Firmware** (the `src/` folder): [GNU General Public License v3.0](LICENSE). The acid engine comes from Badass Bass, which uses GPL-3.0. Thus the firmware must also use GPL-3.0.
- **Hardware** (PCB, front panel, Gerber files and schematic): [CERN Open Hardware Licence v2, Strongly Reciprocal](LICENSE-HARDWARE).
- [LICENSING.md](LICENSING.md) gives the details and the licences of the code that Acid Drip uses.
