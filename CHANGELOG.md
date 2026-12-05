# Changelog

Each section is one firmware version. When the number in the `VERSION` file changes on `main`, GitHub publishes a release automatically. The section for that version becomes the release notes.

## 6.1.0

Firmware V6, update. It runs on the same board (hardware version 2). Your saves stay.

- **UNDO (pads 7+8 + tap pad 1):** go back to before the last slot load, RIFF, Acid Walks pattern, DRIFT PATT load or RESET ALL. Push again to redo.
- **Save now (pads 8+16, hold 1 s):** saves while Acid Drip plays. There is no automatic save while playing any more: the 50 ms flash write could make a short squeak. Acid Drip still saves automatically when everything is stopped.
- **RESET ALL** now keeps the acid SETTINGS and MODE pages, the MIX EDIT levels and the drum roll sounds. It resets the patterns.
- **New acid sounds:** SYNC (hard-sync saw), FM (2-operator FM) and CZ (Casio CZ-style phase distortion) replace SQR, CSQR and CSIN. Saves that used the old sounds now play the new ones.
- **CSAW:** CUT now sweeps the comb at every RES setting.
- **Drums, ROLL replaces FILL (FUNC, pad 16):** play kick, snare, clap, hat and tom by hand on the 1/16 grid. ROLL or TAP mode, a 2-bar REC layer that loops over the pattern, and a separate roll sound for each drum on the pots.
- **Drums:** pattern 16 now loads when you release the pad.
- **Display:** no more flashing of the strips on the drum FUNC pages when you turn the pots or tap pads.

## 6.0.0

Firmware V6. It runs on the same board as V5 (hardware version 2).

- **KEYS:** a third synth screen. Play chords or notes on the pads, in the key of the acid pattern. It has 4 sounds (PAD, STAB, ORGN, EPNO), an arpeggiator, LATCH and a looper.
- **Pads 9+10+11** now go through the synth screens in turn: ACID, DRIFT, KEYS, then ACID again.
- **The session is saved automatically.** Everything (patterns, sounds, tempo, settings, MIX, drums, DRIFT and KEYS) comes back when you switch on. A dot at the top right shows green when it is safe to switch off.
- **Reset all:** hold pads 1+2 for 1 to 4 seconds, then let go. This replaces the old reset of one engine. The 4 save slots are kept.
- **Acid MODE page** (FUNC, pad 9) replaces the KEY page: synth swing, CLASSIC or CLEAN envelope, accent sweep, accent strength and DRIVE.
- **Acid SETTINGS** (hold pads 1+9): envelope depth, tone and envelope speed.
- **Acid sound:** a new voice, new riffs and new WALK modes. Step editing now sets the slide and a bar condition with the pots.
- **DRIFT:** new pitch modes and EVOL modes, a PLUK (plucked string) engine, the same loudness for every engine, and a REC that records every detail of a knob movement.
- **Drums:** pattern 16 is now a preset, ELECTRO. The custom drum pattern editor was removed.
- **Sync:** sync in and sync out use one pulse per beat.
- **Less hiss:** the firmware sets the Pico's power supply to low-noise mode (GP23).
- The release now has one `.uf2` file, for V6. The V4 and V5 files are still in [release 5.1.0](https://github.com/lonesoulsurfer/Acid_Drip_Bassline_and_Drum_Synth/releases/tag/v5.1.0).

## 5.1.0

- The release now has a `.uf2` file for each firmware version (V4 and V5). GitHub builds the files automatically.
- The V5 firmware has many fixes and changes after release 5.0.0.
- Licences added: GPL-3.0 for the firmware and CERN-OHL-S-2.0 for the hardware.

## 5.0.0

- DRIFT: a second synth voice.
- Pattern chaining for the acid save slots.
- MIX EDIT: set the level of each engine.
- A custom drum pattern that you can edit.
- Sync in and sync out.
