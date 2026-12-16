# Acid Drip: user manual (firmware 6.4)

This manual tells you how to play Acid Drip. For the hardware, the build and the firmware download, see the [README](../README.md).

## Contents

- [The screens](#the-screens)
- [Saving](#saving)
- [Acid synth](#acid-synth)
- [DRIFT synth](#drift-synth)
- [KEYS](#keys)
- [SFX](#sfx)
- [Beat Machine](#beat-machine)
- [MIX EDIT](#mix-edit)
- [Sync in and sync out](#sync-in-and-sync-out)
- [How the firmware works](#how-the-firmware-works)

---

## The screens

Acid Drip has five engines: ACID, DRIFT, KEYS, SFX and the drums. Each has its own screen. All of them can play at the same time; the screen only selects which engine the pads and pots control.

| Chord | Result |
|-------|--------|
| Pads 9+10 (hold 0.5 s) | Go to the drums. From the drums, go back. |
| Pads 11+12 (hold 0.5 s) | Go to the next synth screen: ACID → DRIFT → KEYS → SFX → ACID. From the drums: back to the synth screen. |
| Pads 1+2 | Play or stop the engine on the screen (not on KEYS, see [KEYS](#keys)). |

The pots use **pickup** everywhere: a pot does nothing until you move it past its current value, so a value never jumps when you change screens or pages.

---

## Saving

### The session

Everything is saved: patterns, sounds, tempo, MODE and SETTINGS, MIX levels, drums, DRIFT and KEYS. When you switch on, the session comes back, stopped and ready to play.

The dot at the top right of the screen shows the state:

- **Green:** saved. It is safe to switch off.
- **Orange:** a change is not saved yet.

When everything is stopped, Acid Drip saves automatically after about 1 second.

While it plays, Acid Drip does not save automatically. A save stops the processor for about 50 ms, and that can make a short sound on the output. To save while it plays, hold **pads 8+16 for 1 second**. The screen shows **SAVING**, then **SAVED**. The save waits for a quiet moment in the acid line (up to 1.5 seconds). Pads 8+16 work on the acid, DRIFT and drum screens, but not on KEYS.

> Before you switch off, make sure that the dot is green: stop everything, or push pads 8+16.

### Undo (pads 7+8+1)

Hold **pads 7+8**, then tap **pad 1**. The screen shows **UNDO** and the session goes back to how it was before the last load. Push the same pads again to go forward again (redo). If there is nothing to undo, the screen shows **NOTHING TO UNDO**.

UNDO works after these actions: a slot load, RIFF, an Acid Walks pattern, a DRIFT PATT load and RESET ALL. It brings back everything: patterns, sounds, tempo, MIX, MODE and SETTINGS, DRIFT REC, the drum REC layer, and the play/stop state of each engine.

- If you try riffs or slots one after the other and do not change anything between them, UNDO goes back to what you had before the first one.
- There is one step of undo. It is lost when you switch off.
- UNDO does not work on the KEYS screen (pads 1, 7 and 8 are keys there).

### Save slots

There are 4 save slots. Each slot holds all the engines: acid, DRIFT, drums and KEYS, and whether each engine was playing.

- Hold **pads 7+8**, then **tap pad 3, 4, 5 or 6** to load slot 1, 2, 3 or 4.
- Hold **pads 7+8**, then **hold pad 3, 4, 5 or 6 for 1 second** to save to slot 1, 2, 3 or 4. A slot save is written at once, also while Acid Drip plays.

This works the same on every screen. The dots above pads 3-6 show which slots have data. Loading a slot also starts or stops each engine as it was when you saved. An engine with no data in the slot does not change. A tap on an empty slot shows "empty" and loads nothing.

To clear the acid part of all 4 slots, hold **pads 3+4+5+6** for 4 seconds on the acid or DRIFT screen. After 1 second the screen shows a countdown. Let go before it ends and nothing is cleared. On the drum screen, the same chord clears the drum part.

### Reset all

Hold **pads 1+2** for 1 to 4 seconds. The screen shows **RESET ALL?**. Let go to reset the patterns and sounds of all the engines, the tempo and the drum REC layer. Hold for more than 4 seconds to cancel. Reset all works on the acid, DRIFT and drum screens. UNDO brings the session back.

Reset all does not change:

- the save slots
- the acid SETTINGS page and MODE page
- the MIX levels
- the drum ROLL sounds and ROLL/TAP

---

## Acid synth

### Pad layout

```
+---------+---------+---------+---------+---------+---------+---------+---------+
|    1    |    2    |    3    |    4    |    5    |    6    |    7    |    8    |
|  step 1 |  step 2 |  step 3 |  step 4 |  step 5 |  step 6 |  step 7 |  step 8 |
+---------+---------+---------+---------+---------+---------+---------+---------+
|    9    |   10    |   11    |   12    |   13    |   14    |   15    |   16    |
|  MODE   |  RIFF   |  SOUND  |  WALK   |   FX    |  TEMPO  |  PLEN   |  PAT>   |
+---------+---------+---------+---------+---------+---------+---------+---------+
  (the bottom row labels are for FUNC mode; normally the bottom row is steps 9-16)
```

### Pots

CUT = filter cutoff, RES = resonance, DCY = envelope decay.

### Step editing

| Action | Result |
|--------|--------|
| Tap a pad | Step on or off |
| Hold a pad, then let go (no pot moved) | Accent on or off |
| Hold a pad + turn CUT | Note of the step (in the scale) |
| Hold a pad + turn RES | Slide out of the step: OFF / 303 / MED / LNG / STP |
| Hold a pad + turn DCY | Bar condition: ALL (every bar) / NOT4 / 1:2 / 4:4 |

While you hold a step, the pots change only that step.

### Chords (acid screen)

| Chord | Action |
|-------|--------|
| Pads 1+2 | Play / stop. Hold 1-4 s for [Reset all](#reset-all). |
| Pads 7+8 | FUNC mode on or off. On the PLEN or FX page: back to the FUNC page list |
| Pads 7+8 + tap pad 1 | [Undo](#undo-pads-781) |
| Pads 8+16 (hold 1 s) | [Save now](#the-session) |
| Pads 1+9 (hold 1 s) | SETTINGS page on or off |
| Pads 13+14 | Pattern chaining |
| Pads 9+11+13+15 (hold 1 s) | Acid Walks on or off |
| Pads 15+16 (hold 1 s) | [MIX EDIT](#mix-edit) on or off |

### FUNC mode (pads 7+8)

Tap a bottom-row pad to choose a page. Then tap a top-row pad (1-8) to choose a value.

| Pad | Page | Values (pads 1-8) |
|-----|------|-------------------|
| 9 | MODE | See [MODE page](#mode-page) |
| 10 | RIFF | Pad 1 = OFF: back to the pattern you had before the first riff. Pads 2-8 load a riff: ROLL / TALK / FUNK / MINI / JUMP / RAVE / POLY |
| 11 | SOUND | SAW / SYNC / SSAW / PWM / CSAW / FM / CZ / SUBSQ, see below |
| 12 | WALK | OFF / BOUNCE / PROG / TURN / LIFT / ROTATE / MUTATE / RANDOM |
| 13 | FX | FX assign, see below |
| 14 | TEMPO | 100 / 110 / 120 / 128 / 133 / 138 / 145 / 160 BPM. Tap the TEMPO pad in time to set a tap tempo. Or turn CUT to set any tempo from 60 to 200 BPM. |
| 15 | PLEN | Pattern length: pads 1-8 = 1 / 2 / 3 / 4 / 6 / 8 / 12 / 16 steps. Or turn CUT to set any length from 1 to 16. |
| 16 | PAT> | Play order: FWD / CW / ALT / REV / SKIP2 / SKIP3 / PING / RND, see below |

**SOUND** sets the acid oscillator. All sounds except CSAW go through the 303 filter (CUT and RES).

| Sound | What it is |
|-------|------------|
| SAW | Saw wave, the classic 303 sound |
| SYNC | Hard-sync saw. The 303 envelope sweeps the sync, so each note starts bright and falls back. |
| SSAW | Supersaw: three detuned saws |
| PWM | Pulse wave with a moving width |
| CSAW | Saw through a comb filter. CUT sweeps the comb (a flanger sweep). RES makes it ring. |
| FM | 2-operator FM. Each note starts as a metallic growl and becomes round. |
| CZ | Casio CZ-style phase distortion: a vocal, "talking" sweep. CUT sets the sweep, the envelope moves it on each note. |
| SUBSQ | Square wave with a sub-octave square. CUT sets the sub level. |

The envelope settings (DPTH and SPD on the SETTINGS page) change how much SYNC, FM and CZ move.

**PAT>** sets the order in which the steps play. Every order starts on its own first step on beat 1 and stays locked to the bar, so it stays in time with the drums and the swing.

| Order | Steps (16-step pattern) |
|-------|-------------------------|
| FWD | 1 to 16 |
| CW | 1 to 8 and back: 1-8, 8-1 (always pads 1-8) |
| ALT | Odd steps, then even steps: 1, 3 … 15, 2, 4 … 16 |
| REV | 16 to 1 |
| SKIP2 | Every other step: 1, 3 … 15, twice in a bar |
| SKIP3 | Every third step, round the pattern: 1, 4, 7 … |
| PING | 1 to 16 and back: 1-16, 16-1 (two bars) |
| RND | A random active step |

CW and PING play the end step twice, so each loop is a whole number of bars.

**WALK** moves the key of the riff in a pattern of bars. A walk starts at the next start of the pattern and changes only at the start of a pattern:

| Walk | What it does |
|------|--------------|
| BOUNCE | 2 bars home, 2 bars up 2 semitones |
| PROG | Minor i → VI → VII → i, 2 bars each |
| TURN | 3 bars home, bar 4 up a 4th |
| LIFT | 3 bars home, bar 4 up an octave with accents, then a slide down |
| ROTATE | 3 bars home, bar 4 starts the riff 4 steps later |
| MUTATE | For 3 bars some notes move a little; bar 4 plays the original |
| RANDOM | Every other 2 bars a random move, then home |

### MODE page

FUNC → pad 9. These settings change how the acid voice plays:

| Pad | Setting |
|-----|---------|
| 1 / 2 / 3 | Synth swing OFF / HALF / FULL. The synths follow the drum SWNG knob (OFF, half of it, or all of it). |
| 4 / 5 | Envelope CLASSIC (303 style) or CLEAN |
| 6 | Accent sweep on or off: accents that come one after another build up, as on a 303 |
| 7 | Accent strength LOW / MED / HIGH (each tap moves to the next) |
| 8 | DRIVE: distortion into the filter, on or off |

### SETTINGS page (pads 1+9)

Hold pads 1+9 for 1 second. The pots then set:

| Pot | Setting |
|-----|---------|
| CUT | DPTH: envelope depth |
| RES | TONE: the brightness limit of the filter |
| DCY | SPD: envelope speed |

On the **V6 board**, pads 14 / 15 / 16 on this page set SYNC to OFF / IN / OUT. See [Sync in and sync out](#sync-in-and-sync-out).

Hold pads 1+9 again to go back. The settings are saved.

### FX assign (FUNC → pad 13)

1. Tap a top-row pad to choose an effect: None / Oct Up / Ratchet x2 / Ratchet x3 / Flip / Dive / Chance / Rnd Note.
2. Tap any pad 1-16 to put that effect on that step.
3. Tap the chosen effect pad again to deselect it.
4. Hold pad 1 to clear the effects from all steps.
5. Pads 7+8 go back to the FUNC page list.

| Effect | What it does |
|--------|--------------|
| Oct Up | The step plays an octave higher |
| Ratchet x2 | The note plays again at the half step |
| Ratchet x3 | The note plays three times in the step |
| Flip | The octave above at the half step (the 303 octave flick) |
| Dive | The step starts an octave up and dives down onto its note |
| Chance | The step plays on about half of the passes |
| Rnd Note | A different note of the scale on each pass (up to 3 scale steps away) |

### Pattern chaining (pads 13+14)

Link the 4 save slots into a longer sequence of up to 16 positions, in any order, with repeats.

1. Press pads 13+14 together. The chain builder opens.
2. Tap pads 3/4/5/6 to add slot 1/2/3/4 to the chain. Tap a pad again to repeat that slot.
3. Press pads 13+14 again. The chain starts to play.

Each position plays one full loop of that slot's pattern, then the next position starts. At the end, the chain starts again. "CH" shows next to the slot dots while a chain plays. Pads 7+8 cancel a chain that you are building. Pads 13+14 at any other time start a new chain. Chains are not saved.

### Acid Walks (easter egg)

Hold **pads 9+11+13+15** for 1 second. A hidden bank of 8 patterns opens, after classic acid tracks. Each has its own key, tempo, length and sound. Pads 1-8 choose a pattern. Hold the same 4 pads again to go back.

---

## DRIFT synth

DRIFT is a second synth voice with its own 16-step pattern and 16 sound engines. Its notes follow the acid line (see FOLW), so it is always in key with acid. DRIFT plays through the GP2 output with the drums and KEYS.

Go to DRIFT with **pads 11+12** from the acid screen.

### Pads and pots

- The 16 pads turn DRIFT's steps on and off.
- Pads 1+2 play and stop DRIFT.
- **CUT = OCT:** octave, -2 to +2.
- **RES = AMT:** the character of the engine. It is different for each engine (the screen shows its name, for example IDX, FOLD or DTUN).
- **DCY:** decay, 25 ms to 2 s.

### FUNC mode (DRIFT)

Pads 7+8 open DRIFT's own FUNC page:

| Pad | Page | Values (pads 1-8) |
|-----|------|-------------------|
| 9 | SND1 | SUBSIN / DTSQR / FMBEL / RINGM / CLICK / FOLDR / PWM / UNISN |
| 10 | SND2 | SAW / SUBDIV / PLUK / VOWEL / ARPG / GONG / WOBBLE / GATE |
| 11 | FOLW | Pitch mode, see below |
| 12 | ECHO | OFF / 8D / 1/4 / 4D / 1/2 / 8FB / 4FB / 2FB |
| 13 | VERB | OFF / SML / MED / BIG / HALL / MEDW / BIGW / WASH |
| 14 | PATT | 8 pattern slots, see below |
| 15 | EVOL | OFF / ANSW / ROTA / DROP / FILL / THRW / SWEL / WILD, see below |
| 16 | REC | Knob recorder, see below |

All 16 engines play at about the same loudness, so you can change engines while you play.

### What RES (AMT) does on each engine

| Engine | Label | RES |
|--------|-------|-----|
| SUBSIN | SHMR | Adds an octave-up sine on top of the sub |
| DTSQR | DTUN | Two squares. 0 = one square, up = detuned, wide and beating |
| FMBEL | IDX | FM brightness |
| RINGM | MIX | Clean sine to full ring-mod clang |
| CLICK | CLK | Noise click on each hit, from a short tick to a 24 ms chiff |
| FOLDR | FOLD | Wavefold drive |
| PWM | MOD | 0 = plain square, up = the pulse width moves deeper and faster |
| UNISN | DTUN | Three sines. 0 = one sine, up = wider detune |
| SAW | WDTH | Two saws, wider |
| SUBDIV | ROOT | Sub-octave square, then the root on top, then the octave up |
| PLUK | TONE | Soft to hard pluck |
| VOWEL | VOWL | "ah" to "ee" |
| ARPG | SPD | Arpeggio speed |
| GONG | METL | Bell to sheet metal |
| WOBBLE | RATE | Wobble bass (saw through a swept resonant filter), wobble speed 1 to 12 Hz |
| GATE | CHOP | Chop speed |

### FOLW (pitch modes)

| Mode | What DRIFT plays |
|------|------------------|
| OCTF | The acid note, every other hit an octave up |
| CNTR | Contrary motion: when acid goes up, DRIFT goes down |
| HARM | A 3rd above acid (a 6th on alternate bars) |
| FARP | An arpeggio of the chord on acid's current note |
| FOLW | The acid note |
| PDL | A drone on the root of the key, low |
| CANN | A canon: what acid played two steps before |
| TRNG | A random melody in the key that repeats. Tap again for a new one. |

### PATT (pattern slots)

8 slots (S1-S8) for DRIFT's own step patterns. Tap a slot to load it. Hold a slot to save the current pattern to it. These slots hold the steps only; the notes come from FOLW.

### EVOL

EVOL plays the pattern as it is for 3 bars, then changes bar 4, then comes back:

| Mode | Bar 4 |
|------|-------|
| ANSW | The line moves up in the scale (call and response) |
| ROTA | The rhythm moves 2 steps later |
| DROP | Half the hits drop out |
| FILL | The last 4 steps fill with a scale run up to the next bar |
| THRW | The last hit goes into a long echo (a dub throw) |
| SWEL | AMT rises over the bar, then snaps back |
| WILD | A different one each time |

### REC (knob recorder)

FUNC → pad 16 opens REC. Tap pad 16 to start recording. Tap again to stop.

While REC is on, move a pot: the recording of that pot starts when you move it and lasts one pattern loop. If you still move the pot at the end, the recording doubles to 2 bars (then 4). Then it plays back by itself, with every detail of the movement. A pot that you did not record stays live.

Hold pad 16 (on the REC page) to clear all recordings.

---

## KEYS

KEYS is a synth that you play live on the pads, in the key of the acid pattern. Go to KEYS with **pads 11+12** from the DRIFT screen.

### Pads

| Pad | Function |
|-----|----------|
| 1-8 | Keys: degrees I II III IV V VI VII I' of the current key. They follow the key of acid, and the WALK moves. |
| 9 | LOOP: play or stop the loop (the loop stays) |
| 10 | BAR: which passes of the loop play: ALL / NOT4 / 1:2 / 4:4 |
| 11 | VOICE: CLOSE / SMTH / WIDE. SMTH picks the chord shape nearest the last one, so chord changes are smooth. |
| 12 | SOUND: PAD / STAB / ORGN / EPNO |
| 13 | MODE: TRIAD / 7TH / NOTE / ARP |
| 14 | OCT: each tap steps the octave down to -2, then back up to +2 |
| 15 | REC: the looper, see below |
| 16 | LATCH: keys keep sounding after you let go. Tap the same key again to stop it. |

In TRIAD and 7TH, one pad plays one chord. In NOTE, one pad plays one note (up to 4 at once). In ARP, the chord plays as a rising 16th-note arpeggio in time with the sequencer.

### Pots

CUT = attack (1 ms to about 2 s), RES = release, DCY = ECHO.

ECHO is a dotted-8th (3/16) echo in time with the tempo. Turn DCY fully down for no echo. Turn it up for louder repeats and a longer tail. The KEYS volume is on the [MIX page](#mix-edit) (pad 4).

### Looper (pad 15)

1. Tap pad 15. It flashes (READY). Recording starts with the first key that you play: that key is step 1 of the loop. If nothing plays, the clock starts.
2. Tap pad 15 again to close the loop. It closes at the end of the bar you are in, counted from your first key. The loop is 1 to 4 bars long (it closes itself at 4).

Keys go to the nearest 16th of the beat that you **hear**. Every key keeps its place in the bar, also after you stop and start again. KEYS stays in time with the drums and DRIFT, also when acid does not play.
3. While the loop plays, tap pad 15 to record on top (overdub). Tap again to stop the overdub.
4. Hold pad 15 for 0.7 seconds to clear the loop.

The loop plays on every screen. A key that you hold plays over the loop.

Pads 1+2 are keys on this screen, so they do not play or stop the engines here, and Reset all does not work on KEYS.

---

## SFX

SFX is a sound-effects synth that you play live on the pads: sirens, lasers, zaps and other classic acid and dub effects. Go to SFX with **pads 11+12** from the KEYS screen. Pads 9+10 go to the drums.

### Pads

| Pad | Function |
|-----|----------|
| 1-8 | Sounds: SIREN / LASER / PWM / MOOG / TALK / ZAP / BOMB / WAH |
| 9 | ECHO: OFF / 1/8 / 3/16 / 1/4, in time with the tempo (on release) |
| 10 | FDBK: echo feedback LOW / MID / HIGH (on release) |
| 11 | SYNC: ON = rates and lengths follow the tempo. OFF = free (on release) |
| 12 | PLAY: HOLD = a sound plays while you hold the pad. ONE = a sound plays once and stops by itself (on release) |
| 13 | OCT: -1 / 0 / +1 |
| 14 | MODE: POLY (up to 4 sounds at once) / MONO (a new sound stops the old one) |
| 15 | GLIDE: OFF / SHORT / LONG. Pitch changes slide. |
| 16 | LATCH: a sound keeps playing after you let go. Tap its pad again to stop it. |

PWM, MOOG, TALK, ZAP and WAH always play in the key and scale of the acid pattern. BOMB always plays once.

With LATCH on, pads 9-15 become a keyboard: they play the latched sounds on the 7 notes of the acid scale. The screen chords (9+10, 11+12) do not work while LATCH is on. Turn LATCH off first.

### Pots

CUT = pitch (2 octaves up or down). RES and DCY change with the sound. The bar labels on the screen show what they do:

| Sound | RES | DCY |
|-------|-----|-----|
| SIREN | LFO rate | Release |
| LASER | Dive depth | Dive time |
| PWM | PWM speed | Brightness |
| MOOG | Sweep rate | Resonance |
| TALK | Vowel (OO OH AH EH EE) | Morph |
| ZAP | Fire rate | Release |
| BOMB | Fall depth | Fall time |
| WAH | Wah speed | Strum length |

For the rate pots, turn right for faster.

SFX has its own echo. It plays through the GP2 output with the drums, DRIFT and KEYS.

> The SFX settings are not saved yet. They go back to the defaults at power-on.

---

## Beat Machine

Press **pads 9+10** together from any screen to go to the drums. Press 9+10 again to go back. Every engine keeps playing when you change screens.

### Drum Instruments (8 tracks)

| Pad | Instrument |
|-----|-----------|
| 1 | Kick |
| 2 | Hi-hat (closed) |
| 3 | Snare |
| 4 | Rim |
| 5 | Tom |
| 6 | Bass 2 |
| 7 | Clap |
| 8 | Open hat |

### Pattern Selection

Short-tap any pad (1-16) to load that beat pattern. The current pattern name and number are shown on the display. Pads 1-5 double as drum edit pads (see below): a short tap selects the pattern, a long hold enters drum editing. Pattern 16 loads when you release the pad (pads 8+16 are the save chord).

### Per-Drum Editing

Hold any of pads 1-5 (kick/hat/snare/rim/tom) and turn the pots:

- **CUT** -> pitch (exponential, pot centre = natural speed, each 64 units = one octave)
- **RES** -> decay length (exponential envelope from a 4ms blip to full sample tail)
- **DCY** -> volume

Pot pickup prevents value jumps when grabbing a control: each pot only responds once it has been physically moved past its position at the moment the pad was grabbed. Per-drum settings reset on pattern change and are saved with slots.

> Bass 2, Clap, and Open Hat (pads 6-8) cannot be edited via hold+pot. Pattern selection is their only pad function.

### Beat Machine FUNC Mode (pads 7+8)

| Label | Function | Detail |
|-------|----------|--------|
| PTCH | Global pitch | Transposes all drums together; stacks on top of per-drum pitch |
| DRIV | Drive / saturation | Exponential pre-gain into a hard-knee saturator; top of the knob also adds bit crush |
| FILT | Bipolar DJ filter | Centre = bypass; below centre = lowpass sweep; above centre = highpass sweep |
| CHNC | Chance | Centre = as-is; below = thins existing hits (anchors held solid); above = adds ghost hits on empty steps |
| HMNZ | Humanize | Adds random velocity spread and per-hit micro-timing jitter; centre = robotic |
| SWNG | Swing | Delays odd 16th steps up to 60% of the step interval for a swung feel |
| ACNT | Accent depth | Centre = flat; above centre = on-beat emphasis; below centre = off-beat (pushed) emphasis |
| ROLL | Play the drums by hand | See ROLL below |

### ROLL (FUNC -> pad 16)

Play the drums by hand, on the 1/16 grid. What you play is always in time.

| Pad | Function |
|-----|----------|
| 1-5 | KICK / SNARE / CLAP / HAT / TOM |
| 6 | ROLL or TAP. **ROLL:** hold a pad and the drum repeats every 1/16 until you release it. **TAP:** one hit for each push. |
| 7 | REC on or off |
| 8 | Hold 1 second: clear the REC layer |

- A push that comes a little late (up to about 40 ms) still plays on that 1/16.
- **REC:** tap pad 7, then play. Your hits are recorded into a 2-bar layer that loops on top of the drum pattern. Each pass adds to the layer. Tap pad 7 again to stop recording. The layer plays on every screen.
- **Pots:** CUT, RES and DCY set the pitch, length and volume of the **roll sound** of the last drum that you pushed. Roll, tap and REC hits use the roll sound. The drum pattern keeps its own sound.
- When you play a drum (or the layer plays it) on a step, the pattern's hit of that drum on that step does not play.
- Pads 7+8 together still close FUNC mode.
- The REC layer, the roll sounds and ROLL/TAP are kept when you switch off. They are not part of the 4 save slots. RESET ALL clears the layer but keeps the roll sounds.

### Preset Patterns

16 patterns selectable from the pad grid:

| # | Short name | Full name |
|---|-----------|-----------|
| 1 | BASC | BASIC |
| 2 | HOUS | HOUSE |
| 3 | TECH | TECHNO |
| 4 | ACID | ACID TRACK |
| 5 | HSOC | HI STATE |
| 6 | FUNK | FUNKY |
| 7 | SWNG | SWING |
| 8 | BKBT | BREAKBEAT |
| 9 | MINM | MINIMAL |
| 10 | LATN | LATIN |
| 11 | PCFC | PACIFIC ST |
| 12 | BLMN | BLUE MONDAY |
| 13 | DNBT | DRUM N BASS |
| 14 | VOOD | VOODOO RAY |
| 15 | GBLD | BUILD DOWN |
| 16 | ELEC | ELECTRO |

### Save / Load (drum mode)

Same gesture as the acid synth: hold pads 7+8, then tap pads 3-6 to load from slot 1-4 or hold pads 3-6 for one second to save. It saves and loads all the engines together (see [Save slots](#save-slots)), from whichever screen you use. Per-drum pitch/length/volume, global FUNC parameters, tempo, swing and the selected pattern are all stored as part of it. The ROLL layer is not.

Holding pads 3+4+5+6 together for 4 seconds while in drum mode (and not holding pads 7+8) wipes the drum beat out of all 4 slots at once, the drum version of the acid clear-all. After 1 second the screen shows a countdown; let go before it ends and nothing is cleared. It only clears the drum part of each slot.

---

## MIX EDIT

Hold **pads 15+16** for 1 second. The MIX page opens. It has a level bar for each engine:

| Pad | Engine | Mute pad |
|-----|--------|----------|
| 1 | DRUMS | 9 |
| 2 | ACID | 10 |
| 3 | DRIFT | 11 |
| 4 | KEYS | 12 |
| 5 | SFX | 13 |
| 6 | A.DRV (acid drive) | - |

1. Push a pad 1-6 to pick a bar. It turns orange.
2. Turn **CUT** to set its level. The level only starts to move when you turn CUT, so picking an engine does not change it.
3. Push a pad 9-13 to mute or unmute that engine. A muted bar is grey and shows MUTE.

**A.DRV** (pad 6) is acid's drive. At the bottom (white tick), acid sounds as it did in 6.3 with the acid level at full. Turn CUT up for more drive: acid gets louder, squarer and harder. The ACID bar (pad 2) then sets acid's real volume. If you used a low acid level in 6.3, that setting is now your drive, so acid sounds the same.

The white tick next to each bar is the normal level. For DRUMS, DRIFT, KEYS and SFX it is at 2/3: above it is louder (up to +12 dB). For ACID it is at the top, because acid can only be turned down.

Hold pads 15+16 again to go back. The levels are saved. The mutes are not saved: everything is unmuted at power-on.

The MIX pot on the board (LEVEL on some panels) sets the level of everything on GP2 (drums, DRIFT, KEYS, SFX) against acid (GP15).

---

## Sync in and sync out

Sync works differently on the two boards.

### V6 board

The sync jack has its own pin (GP8), so the audio always plays on its normal outputs. There is no sync switch.

1. Hold **pads 1+9** for 1 second. The SETTINGS page opens.
2. Tap **pad 14** = SYNC OFF, **pad 15** = SYNC IN, **pad 16** = SYNC OUT.
3. Hold pads 1+9 again to go back. The setting is saved.

You can change it at any time.

- **Sync in:** Acid Drip follows an external clock on the sync jack: one pulse per beat (4 steps). It plays the 4 steps evenly between pulses.
- **Sync out:** Acid Drip sends a clock to other gear: one 15 ms pulse per beat (every 4 steps).

### V5 board

GP2 is shared by the drums/DRIFT/KEYS/SFX audio and the sync jack. A switch on the board selects which one gets the pin.

- **Normal (no sync):** hold nothing at power-on. Set the switch to audio.
- **Sync in:** hold **pad 14** at power-on. The SYNC MODE menu opens. Press **pad 1**. Set the switch to SYNC.
- **Sync out:** hold **pad 14** at power-on, then press **pad 2**. Set the switch to SYNC.

In sync mode on the V5 board, the drums, DRIFT, KEYS and SFX play through the acid output (GP15) with acid, because GP2 is busy with the sync signal.

> The switch and the power-on choice must match. If the switch is set to SYNC but Acid Drip starts in normal mode, audio goes into the sync line.

---

## How the firmware works

The RP2040 has two cores:

- **Core 0:** the Mozzi audio engine for acid (GP15), the pads, the pots and the sequencer.
- **Core 1:** the screen, and the audio for the drums, DRIFT, KEYS and SFX. It mixes them and sends them to GP2 with a separate `PWMAudio` DMA output.

The acid sequencer sends the timing to all engines, so they always stay in time.

All settings are in one 4 KB area at the end of the flash memory. A flash write stops both cores for about 50 ms. So Acid Drip writes automatically only when everything is stopped. While it plays, it writes only when you ask (pads 8+16 or a slot save), at a quiet moment in the acid line.
