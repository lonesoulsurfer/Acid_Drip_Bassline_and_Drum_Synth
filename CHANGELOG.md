# Changelog

Each section is one firmware version. When the number in the `VERSION` file changes on `main`, GitHub publishes a release automatically. The section for that version becomes the release notes.

## 6.4.1

- **KEYS looper timing:** keys that you played on the beat were often recorded one 16th late. The looper did not allow for the 50 ms that the sound takes to reach the jack. Worse at faster tempos. Fixed, for recording and overdub.
- **KEYS looper start:** the loop now starts on your first key (step 1), not on the nearest bar. So a loop no longer starts with silent steps. Each key keeps its place in the bar, also after a stop and start.
- **DRIFT, RES (AMT) now works on every engine:**
  - **DTSQR and UNISN:** the second voice was locked to the first, so the detune did nothing. Now real detune. UNISN has three voices. Saves that used these two engines sound a little different.
  - **CLICK:** the click is now up to 24 ms long (was 1.5 ms).
  - **PWM:** RES now sets how deep and fast the pulse width moves (label MOD).
  - **SUBDIV:** RES now goes from the sub only, to sub + root, to sub + root + octave up.
- **DRIFT WOBBLE** (SND2, pad 7) replaces CRUSH: a wobble bass. RES sets the wobble speed. Saves that used CRUSH now play WOBBLE.

## 6.4.0

- **New MIX page** (pads 15+16): a level bar for each of the five engines. Pads 1-5 pick DRUMS, ACID, DRIFT, KEYS or SFX, and CUT sets its level. SFX has a level for the first time. MIX EDIT used to have only three levels (acid, DRIFT, drums).
- **Acid DRIVE and VOLUME:** pad 6 on the MIX page (A.DRV) sets acid's drive, the loud, square sound you got before by turning the old acid level down. Pad 2 (ACID) is now acid's real volume. Your saved acid level becomes the drive, so acid sounds the same after the update. The old acid level made acid louder when you turned it down. That is fixed.
- **Mute:** on the MIX page, pads 9-13 mute or unmute the same five engines. Mutes are not saved.
- **KEYS:** the DCY pot is now **ECHO**, a dotted-8th echo in time with the tempo. The KEYS volume moved to the MIX page. Older saves load with the echo off, and with KEYS and SFX at the normal level. Saves from the 6.4 test files reset the KEYS and SFX levels once.

## 6.3.0

Firmware for the new **V6 board** and the **V5 board**. The release has one `.uf2` file for each board. Use the file that matches your board (see the README). Saves from 6.2.0 should stay: the save format only adds new settings.

- **V6 board support.** The screen reset moved to the Pico RUN pin. This freed GP8, which is now the sync jack's own pin, so GP2 is only audio. On the V6 board, set SYNC OFF / IN / OUT on the SETTINGS page (hold pads 1+9, then pads 14 / 15 / 16), at any time. There is no sync switch and no power-on menu.
- **SFX:** a fourth synth screen with 8 live sound effects: SIREN, LASER, PWM, MOOG, TALK, ZAP, BOMB and WAH. It has its own echo, tempo sync, POLY or MONO, GLIDE and LATCH (LATCH turns pads 9-15 into a keyboard in the acid scale). The SFX settings are not saved yet.
- **KEYS:** a fifth sound, MOOG: PAD saws through a resonant filter that sweeps up and down every 2 bars.
- **New chords**, to match the V6 front panel:
  - Pads **11+12** (hold): synth screens ACID → DRIFT → KEYS → SFX. Was 9+10+11. From the drums, 11+12 also goes back to the synth screen.
  - Pads **13+14**: pattern chaining. Was 12+13.
  - Pads **9+11+13+15** (hold 1 s): Acid Walks. Was 11+12+13+14.
  - Pads 9+10 (DRUMS) and 15+16 (MIX EDIT) do not change.
- **TEMPO page:** turn CUT to set any tempo from 60 to 200 BPM.
- **PLEN page:** pads 1-8 set 1 / 2 / 3 / 4 / 6 / 8 / 12 / 16 steps, or turn CUT for any length from 1 to 16. Pads 7+8 leave FUNC, as on the TEMPO page.
- **Drums:** pads 11 and 12 now select their pattern when you let go, so the 11+12 chord does not change the pattern.

> **V5 board owners:** the V5 front panel labels show the old chords (9+10+11 and 12+13). Use the list above. The V5 `.uf2` file is built from the same source as the V6 file, and is tested on a V5 board.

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

## 6.2.0

Firmware V6, for the same board (hardware version 2).

- **PAT> now sits on the beat.** Every play order starts on its own first step on beat 1 and stays locked to the bar and the drums. Before, REV started on step 15, SKIP3 on step 3, and CW and PING started in the wrong place and slid against the drums. With swing on, the wrong 16ths were swung.
- **CW and PING** now play their end step twice (1-8-8-1 and 1-16-16-1), so each loop is a whole number of bars.
- **RIFF:** pad 1 is now **OFF**. It brings back the pattern you had before the first riff. The riffs are on pads 2-8. DARK was removed.
- **Step FX:** new effects: Ratchet x2, Ratchet x3, Flip, Dive, Chance and Rnd Note. They replace Retrigger, Stutter and the four chord steps. Saved patterns keep their FX on the same steps.
- **Pads 7+8 on the PLEN or FX page** now go back to the FUNC page list. Press 7+8 again to leave FUNC.
- **Clear slots (pads 3+4+5+6)** now needs a 4 second hold, with a countdown on the screen. Let go before the end and nothing is cleared.
- **Drums:** on the CHNC page, a tap no longer changes the value. Only the CUT pot does.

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
