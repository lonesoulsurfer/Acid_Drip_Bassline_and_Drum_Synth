/*
 * =====================================================================
 *        Acid Drip 6.4 — RP2040 groovebox: ACID + DRIFT + KEYS + SFX + DRUMS
 *        Acid synthesis engine ported from reference "Badass Bass"
 * =====================================================================
 *
 * TABS (all in this sketch folder — the folder name must match this file)
 *   Acid_Drip_Drum_Acid_Drift_V6.ino   acid voice, sequencer, UI, saving
 *   BeatMachine2.ino                  drum machine (see its header)
 *   Drift.ino                         DRIFT voice — 16 engines
 *   Keys.ino                          KEYS chords / looper / arp (see its header)
 *   SFX.ino                           SFX sound effects voice (see its header)
 *   beats.h, sample0-7.h              drum patterns and samples
 *
 * PADS (2 rows of 8) — acid screen
 *   ┌─────┬─────┬─────┬─────┬─────┬─────┬──────┬──────┐
 *   │  1  │  2  │  3  │  4  │  5  │  6  │  7   │  8   │   steps 1-8
 *   ├─────┼─────┼─────┼─────┼─────┼─────┼──────┼──────┤
 *   │  9  │ 10  │ 11  │ 12  │ 13  │ 14  │  15  │  16  │   steps 9-16
 *   │MODE │RIFF │SOUND│WALK │ FX  │TEMPO│PLEN  │PAT>  │   (FUNC labels)
 *   └─────┴─────┴─────┴─────┴─────┴─────┴──────┴──────┘
 *
 * STEP EDIT
 *   Short press         : step on/off
 *   Hold & release      : accent (no pot moved while held)
 *   Hold + CUT pot      : step note (scale-quantised)
 *   Hold + RES pot      : slide OUT of this step: OFF / 303 / MED / LNG / STP
 *   Hold + DCY pot      : bar condition ALL / NOT4 / 1:2 / 4:4
 *   (while a step is held the pots edit only that step)
 *
 * CHORDS
 *   1+2       PLAY/STOP the engine on screen (fires on release)
 *             hold 1-4 s, let go = RESET ALL (screen says RESET ALL?);
 *             hold past 4 s = cancelled. Not on KEYS. Save slots are kept.
 *   7+8       FUNC mode on/off. On PLEN or FX it goes back to page select
 *             (7+8 again leaves FUNC)
 *   7+8 held + tap pad 3-6   load slot 1-4 (acid + DRIFT + drums + KEYS)
 *   7+8 held + hold pad 3-6  save slot 1-4 (1 s)
 *   8+16 hold 1 s            SAVE NOW (also while playing). Not on KEYS.
 *   7+8 held + tap pad 1     UNDO the last load / riff / walk / PATT /
 *                            reset (tap again = redo). Not on KEYS.
 *   1+9       acid SETTINGS page: CUT = DPTH (env depth), RES = TONE
 *             (brightness ceiling), DCY = SPD (env speed).
 *             V6 board: pads 14 / 15 / 16 here = SYNC OFF / IN / OUT
 *   9+10      DRUMS screen (and back)
 *   11+12     hold: synth screens ACID -> DRIFT -> KEYS -> SFX -> ACID
 *   13+14     press together: pattern CHAINING (pads 3-6 build the chain)
 *   15+16     MIX page: pads 1-5 pick DRUMS / ACID / DRIFT / KEYS / SFX,
 *             CUT sets its level; pads 9-13 mute the same five
 *   9+11+13+15 hold 1 s: Acid Walks (hidden bank of 8 classic-acid patterns)
 *
 * FUNC MODE (7+8) — bottom row picks the page, top row pads 1-8 choose:
 *   9  MODE   1-3 synth swing OFF/HALF/FULL (synths follow the drum SWNG
 *             knob), 4-5 acid env CLASSIC/CLEAN, 6 accent sweep on/off,
 *             7 accent strength LOW/MED/HIGH, 8 DRIVE (into the filter)
 *   10 RIFF   OFF ROLL TALK FUNK MINI JUMP RAVE POLY
 *             OFF = back to the pattern you had before the first riff
 *             (riff edits are dropped; 7+8+1 UNDO gets them back)
 *   11 SOUND  SAW SYNC SSAW PWM CSAW FM CZ SUBSQ
 *   12 WALK   OFF BOUNCE PROG TURN LIFT ROTATE MUTATE RANDOM
 *   13 FX     FX ASSIGN: pick an effect on pads 1-8 (None, Oct Up,
 *             Ratchet x2, Ratchet x3, Flip, Dive, Chance, Rnd Note), then tap steps
 *             1-16 to assign it. Long-hold pad 1 = clear all.
 *   14 TEMPO  100 110 120 128 133 138 145 160, tap the TEMPO pad, or
 *             turn CUT (60-200 BPM)
 *   15 PLEN   pattern length: pads 1-8 = 1 2 3 4 6 8 12 16, or turn CUT
 *             for any length 1-16. 7+8 leaves FUNC (like TEMPO).
 *   16 PAT>   FWD CW ALT REV SKIP2 SKIP3 PING RND
 *             Every mode starts on its own first step on beat 1 and stays
 *             locked to the bar. CW (pads 1-8) and PING play their end step
 *             twice (1..8,8..1 / 1..16,16..1) so they fit whole bars.
 *
 * DRIFT SCREEN — FUNC pages SND1 SND2 FOLW ECHO VERB PATT EVOL REC.
 *   Pots: CUT = octave, RES = per-engine AMOUNT, DCY = decay.
 *   REC records pot movement into the loop.
 *
 * SAVING
 *   The whole session (patterns, sounds, tempo, MODE/settings, MIX, drums,
 *   KEYS, DRIFT) is saved automatically and restored at power-on, stopped.
 *   Dot top-right: GREEN = saved, safe to switch off; ORANGE = not yet.
 *   It saves when everything is stopped (~1 s after). While playing, hold
 *   pads 8+16 for 1 s to save (SAVING... / SAVED). A slot save also writes
 *   at once.
 *
 * BOARD — set BOARD_V6 below to match your PCB (one source, two boards):
 *   BOARD_V6 1  V6 board: TFT RST on the Pico RUN pin, SYNC jack on GP8.
 *                Sync is a setting (SETTINGS page, 1+9) and can be changed
 *                at any time; GP2 is always audio.
 *   BOARD_V6 0  V5 board: TFT RST = GP8, SYNC shares GP2 with audio.
 *                Hold pad 14 at power-on for the Sync menu (as before).
 *   Do NOT run a V6-board build (BOARD_V6 1) on a V5 board: GP8 is the
 *   TFT reset there. The releases have one .uf2 file for each board.
 *
 * WIRING
 *   TFT   : SCK=GP6, SDA=GP7, DC=GP10, CS=GP13, RST=RUN (V6 board) / GP8 (V5 board)
 *   Pots  : CUT=GP26, RES=GP27, DCY=GP28
 *   Audio : GP15 = acid (Mozzi PWM); GP2 = drums + DRIFT + KEYS (DMA PWM,
 *           4x oversampled). GP15 -> 10K and GP2 -> 1K + level pot meet
 *           at the mix node. The level pot only sets the GP2 level; use
 *           MIX EDIT (15+16) to set each engine's level.
 *   Sync  : V6 board = GP8 (1K + clamp diodes to the jack; IN or OUT).
 *           V5 board = GP2, chosen at power-on (hold pad 14).
 *   GP23  : held high = Pico regulator in low-noise mode (see setup())
 *   Pads, top row    : GP14=1  GP12=2  GP11=3  GP16=4  GP17=5  GP19=6  GP20=7  GP21=8
 *   Pads, bottom row : GP0=9   GP1=10  GP3=11  GP4=12  GP5=13  GP9=14  GP18=15 GP22=16
 * =====================================================================
 */

// =====================================================================
// BOARD SELECT — see BOARD in the header above.
// =====================================================================
#ifndef BOARD_V6
#define BOARD_V6 1          // 1 = V6 board, 0 = V5 board
#endif
// True only on the V5 board, where sync and drum/DRIFT/KEYS audio share GP2.
#define SYNC_SHARES_GP2 (!BOARD_V6)

// =====================================================================
// MOZZI CONFIG - must precede all includes
// =====================================================================
#include "MozziConfigValues.h"
#define MOZZI_AUDIO_MODE     MOZZI_OUTPUT_PWM
#define MOZZI_ANALOG_READ    MOZZI_ANALOG_READ_NONE
#define MOZZI_AUDIO_PIN_1    15
#define MOZZI_AUDIO_RATE     16384
#define MOZZI_CONTROL_RATE   256

#include <Mozzi.h>
// Forward declaration: the Arduino IDE auto-generates function prototypes near
// the top of the sketch; sessionBuild(SessionBlock&)'s needs the type to exist.
struct SessionBlock;
// Same reason for these: the IDE's auto-prototypes for functions taking them by
// reference (patchFill/Apply, mixFill/Apply, filterFill/Apply, liveBuild, and
// the drum/KEYS fill/apply in the other tabs) land above their definitions.
struct Patch; struct MixSettings; struct MixExtra; struct FilterSettings; struct LiveBlock;
struct Ch2SettingsX; struct Ch2AutoX; struct UndoSnap;
// UNDO (pads 7+8+1) — defined after sessionService(), used earlier by the loads.
void undoCapture(); void undoMark(); bool undoSwapDo();
struct BmPatch; struct KySlot;
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <EEPROM.h>
#include <math.h>   // expf/logf — ch2's decay-time-to-multiplier calc in triggerCh2Pulse()

// =====================================================================
// BENCH INSTRUMENTATION — TEMPORARY, pre-CHORD-engine only.
// =====================================================================
// Measures real spare headroom on core 0's audio path (this file's
// updateAudio(), GP15/acid) and core 1's audio path
// (BeatMachine2.ino's bmFillDrumBufferTo(), GP2/drift+drums) BEFORE any
// new engine work starts, so "how much CPU is actually free" is a
// measurement, not a guess.
//
// Deliberately does NOT touch flash-resident code from inside the
// __not_in_flash_func() audio functions: time_us_32() is a pico-sdk
// static inline that reads the hardware timer register directly (no
// call into flash), so it's safe to use here for the same reason the
// rest of updateAudio()/bmFillDrumBufferTo() has to stay flash-free —
// see the XIP-contention notes elsewhere in this file. Reporting
// (Serial prints, float math) happens ONLY from loop1() on core 1,
// never inside the timed sections themselves, so the act of measuring
// doesn't perturb what's being measured.
//
// Remove or set to 0 once the CHORD engine's core-placement and voice
// budget are decided — this isn't meant to ship.
#define BENCH_AUDIO_HEADROOM 0   // Dec 2026: off for release (set 1 to measure again)

#if BENCH_AUDIO_HEADROOM
#include "pico/time.h"

// One "window" = one second's worth of audio-rate samples, so reported
// numbers are already per-second — easy to eyeball without maths.
#define BENCH_WINDOW_SAMPLES MOZZI_AUDIO_RATE

// ---- core 0 (updateAudio / GP15 / acid) — written ONLY on core 0 ----
static uint32_t bench0_windowStart    = 0;
static uint32_t bench0_callsInWindow  = 0;
static uint32_t bench0_sumUsInWindow  = 0;
static uint32_t bench0_maxUsInWindow  = 0;

// Latest-window snapshot — updated once/sec, read by core 1's reporter.
// A torn read here costs at worst one stale field for one report cycle;
// this is a debug counter, not anything audio-critical, so that's fine.
volatile uint32_t bench0_avgUs  = 0;
volatile uint32_t bench0_maxUs  = 0;
volatile uint32_t bench0_callHz = 0;


// Call at the very top of updateAudio(), before any early return, so
// silent/idle samples still count — an average that only sees "busy"
// samples would understate real headroom.
static inline void __not_in_flash_func(benchAudioEnter)(uint32_t &t0) {
  t0 = time_us_32();
}

// Call at EVERY return point of updateAudio(), passing the t0 from
// benchAudioEnter(). No branches beyond the once-per-window reset, no
// allocation — kept cheap on purpose since this runs every sample.
static inline void __not_in_flash_func(benchAudioExit)(uint32_t t0) {
  uint32_t dt = time_us_32() - t0;
  bench0_callsInWindow++;
  bench0_sumUsInWindow += dt;
  if (dt > bench0_maxUsInWindow) bench0_maxUsInWindow = dt;
  if (bench0_callsInWindow >= BENCH_WINDOW_SAMPLES) {
    bench0_avgUs = bench0_sumUsInWindow / bench0_callsInWindow;
    bench0_maxUs = bench0_maxUsInWindow;
    uint32_t now  = time_us_32();
    uint32_t span = now - bench0_windowStart;   // real elapsed us this window
    // 64-bit: 16384 * 1e6 overflows uint32 — that wrap is why this read
    // "3499Hz" while audio was in fact running at the full 16384Hz.
    bench0_callHz = span ? (uint32_t)(((uint64_t)bench0_callsInWindow * 1000000ULL) / span) : 0;
    bench0_windowStart   = now;
    bench0_callsInWindow = 0;
    bench0_sumUsInWindow = 0;
    bench0_maxUsInWindow = 0;
  }
}
#endif // BENCH_AUDIO_HEADROOM

// DRIFT REC automation save block. Defined up here, ABOVE the first function
// in the file, on purpose: the Arduino IDE auto-generates prototypes for
// every function and inserts them just before the first function body, so
// any function taking this struct (ch2AutoXFill / ch2AutoXLoad) gets a
// prototype that must already see the type. Don't move it back down.
// (Dec 2026: and keep it OUTSIDE the BENCH_AUDIO_HEADROOM block — inside it,
// setting the bench to 0 broke the build.)
#define CH2_AUTO_LEN    64     // 4 bars x 16 steps; storage index = bar*16 + step
struct Ch2AutoX {
  uint8_t valid;               // CH2AUTOX_VALID
  uint8_t bars;                // 1, 2 or 4
  uint8_t val[3][CH2_AUTO_LEN];
};

// ── Beat Machine 2 — forward declarations ────────────────────────────
extern bool   bmMode;
extern bool   bmFullDirty;
extern bool   bmDotsDirty;     // drum-screen slot-dot repaint (deferred-commit indicator)
extern void   bmInit();
extern void   bmUpdateControl();
extern void   bmDoDraw();
extern void   bmStartAudio();
int32_t       __not_in_flash_func(ch2RenderSample)();   // DRIFT render — defined in Drift.ino; RAM-resident, see there
int32_t       __not_in_flash_func(kyRenderSample)();    // KEYS render — defined in Keys.ino; RAM-resident
extern volatile bool kyMode;   // KEYS screen is showing (Keys.ino)
extern void   kyInit();
extern void   kyEnter();
extern void   kyUpdateControl();
extern void   kyDoDraw();
extern volatile bool kyFullDirty;
extern void   kyStepHook();     // KEYS looper/ARP clock — every sequencer step
extern void   kyLoopResync();   // KEYS looper — transport (re)start
extern void   kyService();      // KEYS — every control tick, any screen
extern bool   kyLoopWantsClock(); // KEYS loop is recording/playing — keep the shared clock running
// SFX — fourth synth screen (SFX.ino)
int32_t       __not_in_flash_func(sfxRenderSample)();   // SFX render — RAM-resident
extern volatile bool sfxMode;  // SFX screen is showing
extern void   sfxInit();
extern void   sfxEnter();
extern void   sfxUpdateControl();
extern void   sfxDoDraw();
extern void   kyEchoService();  // KEYS echo (Keys.ino)
extern void   sfxService();     // SFX — every control tick, any screen (tempo -> sync/echo)
extern void   sfxResetAll();
extern void   sfxStepHook();    // SFX drum grid — every sequencer step
extern volatile bool sfxFullDirty;
// ── TIMING ENGINE (see AUDIO EVENT QUEUE in BeatMachine2.ino) ──────────
extern void   aqPush(uint8_t type, uint32_t t, uint8_t c, uint16_t b, uint32_t a);
extern void   aqServiceSync();     // sync mode: apply due events on core 0
// Master clock. Every 16th has an IDEAL time — its grid time plus swing on
// odd 16ths — stamped into gStepTimeUs before advanceStep() runs, and
// gEvT/gEvTValid let anything triggered inside that step (drums, DRIFT,
// KEYS loop/ARP) schedule from it instead of "whenever this got noticed".
volatile uint32_t gStepTimeUs = 0;   // ideal (swung) time of the step being processed
uint32_t gEvT = 0;
bool     gEvTValid = false;
uint32_t gStepIdx = 0;               // index of the NEXT step since PLAY (0 = even)
volatile uint8_t gSwingPct = 0;      // master-clock swing (all engines). Kept at 0: SWNG is drums-only (BeatMachine2 bmTriggerStep)
// SYNTH SWING (Dec 2026): acid, DRIFT and KEYS ARP/loop follow the drum SWNG
// knob, scaled by this setting (filter page, pad 15; saved with the filter
// settings). The clock and the step display stay straight; only the NOTES
// on swung 16ths move — DRIFT/KEYS via their event timestamps, acid via a
// sample-counted deferred trigger (acidPrepTrig / acidApplyTrig).
uint8_t  gSynthSwing      = 0;          // 0 OFF, 1 HALF, 2 FULL
uint32_t gSynthSwingOffUs = 0;          // this step's synth delay (0 on even 16ths)
uint32_t gSynthSwingAmtUs = 0;          // the swing delay itself (for step lengths)
extern byte bmStoredSwing; extern bool bmPlaying; extern byte bmDrumPos;
struct AcidTrig {
  uint8_t  kind;            // 0 none, 1 note, 2 rest
  bool     slideIn, accent, slideOut;
  uint16_t f; int32_t fQ8; uint32_t blepInv;
  float    slideK, slideLog, slideTgtLog;
  int16_t  envCut, envRes, accVol;
};
static AcidTrig gAcidTrig;
static volatile uint16_t gAcidTrigCnt = 0;      // samples to go (0 = nothing pending)
uint32_t gAcidStepUs = 0, gAcidStepLenUs = 0;   // acid's own (swung) step start/length, for FX
void acidApplyTrig();                           // defined after triggerNote()
static void acidPrepTrig(uint8_t freqIdx, bool accent, bool slideIn, uint8_t slideLen, bool slideOut);

static inline uint32_t evNowT() { return gEvTValid ? gEvT : micros(); }
extern bool   kySlotHasData[4];
extern void   kyCheckSlots();
extern void   kySavePatch(uint8_t slot);
extern void   kyLoadPatch(uint8_t slot);
extern bool   bmAlarmStarted;  // true once GP2 audio hardware is initialized —
                               // gates every bmFillDrumBuffer call (NOT debug)
extern void   bmClearPadState();
extern bool   bmPotLocked;
extern uint8_t bmPotPickup;
extern void     bmTriggerStep(uint8_t step);
extern byte     bmStepDiv;
extern byte     bmPulseNum;
extern uint16_t bmStepNum;
extern byte     bmDrumPos;
extern bool   bmPlaying;
extern bool   bmPlayChanged;
extern void   bmFillDrumBuffer();
extern int32_t bmRenderDrumSample();  // one drum-bus sample (GP15 fold-in for sync mode)
extern void   bmFillDrumBufferMax();  // full pre-fill — ONLY for EEPROM.commit() (both cores
                                      // stall during flash erase, fills can't be threaded).
                                      // Never use before draws: see bmFillScreenFed()
extern void   bmPrintFed(const char* s);
extern void   bmFillScreenFed(uint16_t color);  // banded full-screen clear — ALWAYS use
                                                // instead of tft.fillScreen() once audio is
                                                // running; the atomic ~103ms clear both
                                                // underruns GP2 and XIP-stalls core 0/Mozzi  // print char-by-char, topping up GP2 between chars —
                                          // REQUIRED for any string over ~20 chars: one atomic
                                          // print() of a long string is 40-80ms of per-pixel GFX
                                          // SPI, which outspends the ring buffer in a single call
extern void   bmDrawDrumFlash();
extern uint32_t bmLastFlashDraw;
extern float    bmStoredTempo;
extern bool     bmPChord[16];
extern bool     bmPState[16];
extern void   bmSavePatch(uint8_t slot);
extern void   bmLoadPatch(uint8_t slot);
extern bool   bmPatchWasPlaying(uint8_t slot);
extern void   bmStartDrums();
extern void   bmStopDrums();
extern bool   bmSlotHasData[4];
extern void   bmCheckSlots();
extern void   bmResetToBasic();

#define BM_SW_A  8   // pad 9 (index 8) — mode switch pad A
#define BM_SW_B  9   // pad 10 (index 9) — mode switch pad B
bool     bmAcidWasRunning = false;  // legacy — no longer used for logic (kept to avoid extern breakage)
// acidPlaying: true when the acid sequencer should fire notes AND render
// on GP15 (see updateAudio() — GP15 is acid-only; DRIFT lives on GP2).
// Independent of bmPlaying and of driftPlaying.
// seq.running = acidPlaying || driftPlaying || bmPlaying — the shared clock
// ticks whenever ANY module wants it, and stopping one never kills another's
// clock.
bool     acidPlaying      = false;

// driftPlaying: DRIFT's own play/stop state, exactly mirroring acidPlaying
// but for the DRIFT voice, which renders on GP2 (bmFillDrumBufferTo() in
// BeatMachine2.ino, summed with drums there) — see the DRIFT OUTPUT
// comment near ch2SynthMode's declaration. Acid and DRIFT can play
// SIMULTANEOUSLY, blended at the PCB's mix node; pads 11+12 swap
// ch2SynthMode, which decides which one the pad/pot surface currently
// EDITS, not which one is audible. Each has its own independent play/stop
// state, which is why this can't just reuse acidPlaying: start acid, swap
// edit focus to DRIFT (11+12), start DRIFT too (pads 1+2) — both should
// now be audible together (mix pot permitting), and stopping one (pads 1+2
// again) must not touch the other's state.
bool     driftPlaying     = false;


// Easter egg: hold pads 9+11+13+15 (indices 8,10,12,14 — every other pad of
// the bottom row) together for ~1s to toggle "Acid Walks" — a value strip of
// 8 classic-acid-inspired patterns.
// 6.3 remap (was 11+12+13+14): no pair inside this chord is a chord of its
// own (9+11, 9+13, 9+15, 11+13, 11+15, 13+15 are all free), so a slow
// 4-finger press can never fire a 2-pad chord on the way. No top-row pads,
// so pressing it again to leave the Walks bank (where pads 1-8 load a
// pattern on press) cannot load a pattern by accident.
#define WALK_PAD_A 8   // pad 9
#define WALK_PAD_B 10  // pad 11
#define WALK_PAD_C 12  // pad 13
#define WALK_PAD_D 14  // pad 15
#define WALK_HOLD_MS 1000
bool     walksMode    = false;  // true while the Acid Walks value strip is shown
bool     walksArmed   = false;  // chord held, waiting for WALK_HOLD_MS
uint32_t walksArmMs   = 0;
uint8_t  curWalk      = 0;      // currently-loaded Acid Walks pattern index

// PATTERN CHAINING: quick double-tap of pads 13+14 (indices 12-13) toggles
// between:
//   - chain-build mode: pads 3-6 (slots 1-4) tap-append to a play order,
//     up to 16 positions, repeats allowed
//   - chain playback: on exit, the built chain auto-plays, advancing to
//     the next chain position after each slot's pattern completes one
//     full loop (tick-counted against seq.len, so it works under any
//     rrMode, not just plain FWD)
// Session-only — not saved to EEPROM. Tapping the gesture again at any
// time (whether currently building or currently chain-playing) drops
// whatever chain exists and starts a fresh build.
//
// (Up to 6.2 this was 12+13 and shared two pads with the old 11+12+13+14
// WALK chord, which needed an abort rule. On 6.3 the two chords share no
// pads, so that rule is gone.)
#define CHAIN_PAD_A 12          // pad 13
#define CHAIN_PAD_B 13          // pad 14
#define CHAIN_HOLD_MS 150       // short delay before the toggle commits
bool     chainMode      = false;  // chain-builder UI/input active
bool     chainArmed     = false;  // 13+14 landed, waiting out CHAIN_HOLD_MS
uint32_t chainArmMs     = 0;
bool     chainActive    = false;  // a built chain is currently playing back
uint8_t  chain[16]      = {0};    // slot index (0-3) per chain position
uint8_t  chainLen       = 0;      // number of filled chain positions
uint8_t  chainPos       = 0;      // current playback position within the chain
uint16_t chainTickCount = 0;      // steps elapsed since the last chain advance

// ACCENT — was previously live-tunable (hold pads 15+16, tweak on CUT/RES/
// DECAY). Locked to a fixed value instead: the difference it made was
// small, and it freed pads 15+16 for MIX EDIT below.
// ---- Filter envelope depth (303 "wah"/squelch sweep) ----------------------
// The squelch is the cutoff ENVELOPE sweeping the filter, not static
// resonance. These set how far the filter opens on note-on before decaying
// back down. They were tiny (30/40 cutoff, 0/200 res) — a nudge, not a sweep —
// which is why hardware never sounded like the reference render. Deepened here.
// IMPORTANT: the envelope ADDS to the CUT pot. For the sweep to be audible you
// must play with the CUT pot LOW (dark rest) so the envelope has room to open
// it — exactly like a real 303 (cutoff down, env-mod up). With CUT high the
// envelope just slams into the 255 ceiling and you hear no wah.
#define ENV_CUTOFF_NORMAL    90    // SEED: normal-note cutoff env peak — sweep depth
#define ENV_RES_NORMAL       50    // normal-note resonance env peak (fixed, not a knob)
#define ACCENT_RES_FIXED    200    // accent peak resonance boost (capped at gResCap in the cascade)
#define ENV_DECAY_NORMAL      5    // SEED: normal env decay divisor (HIGHER = slower/longer sweep)
#define ACCENT_DECAY_FIXED   10    // accent envelope decay divisor (1-20) — "mid"
#define ACID_LPF_RESDIV_SEED 200   // SEED: resonance divisor, moderate default in musical range 150-256

// ---- Runtime-tweakable filter params (SETTINGS mode: hold pads 1+2+3) ------
// These start at the SEED values above and are overwritten by EEPROM on boot
// if a saved block exists. In SETTINGS mode the three pots drive them live:
//   CUT pot   -> gEnvCutNorm  (sweep DEPTH; accent auto-scales to 2x, capped 255)
//   DECAY pot -> gEnvDecayDiv (sweep SPEED; higher divisor = slower "waaow")
//   RES pot   -> gResDiv      (resonance; gResCap auto-tracks at x1.4 so the
//                              cascade can never reach the ~8kHz squeal band)
int16_t gEnvCutNorm  = ENV_CUTOFF_NORMAL;
int16_t gEnvDecayDiv = ENV_DECAY_NORMAL;
int16_t gResDiv      = ACID_LPF_RESDIV_SEED;
int16_t gResCap      = (ACID_LPF_RESDIV_SEED * 7) / 5;   // recomputed whenever gResDiv changes
int16_t gResTrim     = 110;   // HP-filter input body-trim, driven by the front RES pot (110=full body)
// recomputeResCap only feeds the CASCADE fallback's squeal cap now; the HP
// filter's resonance + body-trim come live from the front-panel RES pot
// (gAcidResCoeffQ8 / gResTrim, set in updateControl).
static inline void recomputeResCap() {
  gResCap = (int16_t)((gResDiv * 7) / 5);
}

// ---- SETTINGS mode: hold pads 1 + 9 for ~1s (mirrors MIX EDIT) ------------
// 1 & 9 are physically adjacent and free as a pair — 1+2 is the PLAY chord and
// 9+10 is the LAYER chord, but 1+9 isn't claimed by anything.
#define SET_PAD_A 0    // pad 1
#define SET_PAD_B 8    // pad 9
#define SET_HOLD_MS 1000
bool     setEditMode  = false;   // true while CUT/RES/DECAY pots trim filter params
bool     setEditArmed = false;   // chord held, waiting for SET_HOLD_MS
uint32_t setEditArmMs = 0;
int      setPotSnap[3] = {-1,-1,-1};        // raw pot at entry (soft takeover)
bool     setPotLive[3] = {false,false,false};

// MIX EDIT: hold pads 15+16 (indices 14-15) together for ~1s to toggle a
// mode where the CUT/RES/DECAY pots trim the output level of each of the
// three synth engines independently — CUT=acid, RES=DRIFT, DECAY=drums.
// This is a DIGITAL trim on top of the physical summing pot (which only
// blends acid/GP15 against DRIFT+drums/GP2 as one combined pair) — it's
// what actually lets DRIFT be balanced against drums, which the pot alone
// can't do. Values save to EEPROM on exit, same pattern accent used to.
#define MIX_PAD_A 14  // pad 15
#define MIX_PAD_B 15  // pad 16
#define MIX_HOLD_MS 1000
bool     mixEditMode  = false;  // true while CUT/RES/DECAY pots trim engine levels
bool     mixEditArmed = false;  // chord held, waiting for MIX_HOLD_MS
uint32_t mixEditArmMs = 0;
// POT PICKUP. Without this, entering MIX EDIT snapped all three levels to
// wherever the physical pots happened to be sitting — so the saved mix you
// came in to inspect was destroyed by the act of opening the page, and you
// could not nudge one engine without the other two jumping too. Each pot
// now stays inert until it is MOVED past a threshold from its position at
// entry, so opening MIX EDIT is non-destructive and you adjust exactly the
// engine you touch. Same soft-takeover idea as the drum machine's
// bmFillPotLock/bmFillPotRef pair.
int      mixPotSnap[3] = {-1,-1,-1};   // raw pot at entry; -1 = not yet armed
bool     mixPotLive[3] = {false,false,false};
// Set true while in drum mode. Drums bypass the per-engine pot-ownership
// block (updateControl returns at the bmMode guard, above it), so a
// synth->drums->synth round trip never trips that block's ctx-change test
// and the still-live pots overwrite the stored values on return. This flag
// forces the pickup to re-arm the first time we're back in acid/DRIFT.
bool     gPotCtxReArm = false;
#define  MIX_PICKUP_DELTA 24           // raw ADC counts (~2.3% of travel)
// Same threshold reused by the per-engine pot ownership in updateControl().
#define  POT_PICKUP_DELTA MIX_PICKUP_DELTA
// MIX_UNITY: the raw 0-255 level value that means "unchanged, original
// volume". It is now the SAME for all three engines, so all three pots
// behave identically: unity at 2/3 travel, attenuation below, up to ~1.5x
// boost above.
//
// Acid used to be the exception — unity pinned at the TOP of its travel,
// attenuate-only — because its raw waveform rides close to full 0-255
// scale and any boost hard-clipped into buzzing. That asymmetry is why
// mixing acid felt worse than mixing drums or DRIFT: its pot had a
// different neutral position from the other two, and it could only ever
// be pulled DOWN, never pushed up against them. The fix is to give acid
// the soft-clip limiter that DRIFT and drums already have (see the acid
// gain block in updateAudio), which buys the same clean headroom they
// use — so the special case can go entirely.
#define MIX_UNITY       170   // DRIFT and drums: unity at 2/3 travel, boost above
// ACID: unity at the TOP — attenuate-only. Tried symmetric (unity at 2/3 +
// soft-clip boost above) and measured it: acid's output stage already swings
// rail to rail (its VCA is a DC shift into the 0/255 clip, not a multiply),
// so any gain other than exactly 1.0 engaged the soft clip and SQUASHED the
// peaks (128 -> ~105). Result: acid was loudest at exactly 2/3 and got
// slightly QUIETER above it (-1.5 dB just past 2/3, -0.1 dB at full) — the
// "never gets loud / feels reversed" pot. Software can't make a full-scale
// 8-bit pin louder; it can only stop making it quieter.
#define MIX_UNITY_ACID  255
// 6.4: mixAcidLevel is acid's DRIVE now (the old ACID bar, saved in the same
// place, so an existing setup keeps its sound). 255 = clean (no drive); lower
// = the old bar's "lower" = more drive. The MIX page shows it upside down
// (A.DRV, CW = more drive). mixAcidVol is acid's real volume (pad 2).
uint8_t  mixAcidLevel  = MIX_UNITY_ACID;
uint8_t  mixAcidVol    = 255;
uint16_t gAcidDriveQ8  = 256;   // from mixAcidLevel; 256 = clean, never 0
uint8_t  mixDriftLevel = MIX_UNITY;
uint8_t  mixDrumLevel  = MIX_UNITY;
// Derived Q8 gain constants actually applied at audio rate (256 = unity).
// Recomputed by recomputeMixGains() whenever a level above changes —
// keeps the division out of the audio-rate render paths.
uint16_t mixAcidGainQ8  = 256;
uint16_t mixDriftGainQ8 = 256;
uint16_t mixDrumGainQ8  = 256;
// 6.4 MIX page: one level per engine (pads 1-5 pick it, CUT sets it) and a
// mute per engine (pads 9-13). Order on the page: DRUMS ACID DRIFT KEYS SFX.
#define MIXE_DRUM  0
#define MIXE_ACID  1
#define MIXE_DRIFT 2
#define MIXE_KEYS  3
#define MIXE_SFX   4
#define MIXE_N     5          // engines (levels + mutes)
#define MIXE_DRV   5          // 6th MIX column: acid DRIVE (pad 6), no mute
#define MIXP_COLS  6
uint8_t  mixKeysLevel = MIX_UNITY;
uint8_t  mixSfxLevel  = MIX_UNITY;
uint16_t mixKeysGainQ8 = 256;
uint16_t mixSfxGainQ8  = 256;
volatile uint8_t mixMuteMask = 0;   // bit = MIXE_*; RAM only (clear at power-on)
uint8_t  mixSel = MIXE_DRUM;        // engine CUT sets on the MIX page
bool     pMixEat[16] = {false};      // pad pressed on the MIX page: its release does nothing
static uint8_t* mixLevelPtr(uint8_t e) {
  switch (e) {
    case MIXE_DRUM:  return &mixDrumLevel;
    case MIXE_ACID:  return &mixAcidVol;
    case MIXE_DRV:   return &mixAcidLevel;
    case MIXE_DRIFT: return &mixDriftLevel;
    case MIXE_KEYS:  return &mixKeysLevel;
    default:         return &mixSfxLevel;
  }
}
// SQUARE-LAW taper below unity, linear boost above it.
//
// These were linear in amplitude, which is a poor fader law because
// hearing is logarithmic: measured over acid's travel, the top HALF of
// the pot spanned only 6 dB — it felt like nothing was happening — while
// everything audible was crammed into the bottom fifth, where it dropped
// off a cliff. Squaring approximates a log taper for one multiply: half
// travel becomes -12 dB instead of -6, quarter travel -24 instead of -12.
// That spreads the useful range across the whole sweep, which is the
// single biggest reason these pots felt hard to set.
//
// ABOVE unity the boost is dB-linear up to maxDb at full travel. It used to
// be a linear 1.0-1.5x (+3.5 dB) applied AFTER the drum bus's soft clip and
// then clipped AGAIN on the GP2 sum — a loud kick already sat on the clip
// knee, so full travel bought ~1 dB. That's the "drums quiet even with MIX
// on full" problem. Drums and DRIFT now get +12 dB of real boost feeding the
// bus limiter (bmBusLimit below), which turns it into genuine loudness.
// Acid has no boost at all — see MIX_UNITY_ACID.
#define MIX_MAX_DB_BUS   12.0f
static uint16_t mixGainFor(uint8_t level, uint8_t unity, float maxDb) {
  if (level >= unity) {
    if (unity >= 255) return 256;                                  // no room to boost
    float db = maxDb * (float)(level - unity) / (float)(255 - unity);
    return (uint16_t)(256.0f * powf(10.0f, db / 20.0f) + 0.5f);    // unity .. +maxDb
  }
  uint32_t norm = ((uint32_t)level * 256U) / unity;                // 0..255 below unity
  return (uint16_t)((norm * norm) >> 8);                           // square law
}
void recomputeMixGains() {
  const uint8_t mm = mixMuteMask;   // a muted engine gets gain 0
  mixAcidGainQ8  = (mm & (1 << MIXE_ACID))  ? 0 : mixGainFor(mixAcidVol,    MIX_UNITY_ACID, 0.0f);   // real volume, attenuate-only
  { uint16_t g = mixGainFor(mixAcidLevel, MIX_UNITY_ACID, 0.0f); gAcidDriveQ8 = g ? g : 1; }   // DRIVE (exactly the old bar's maths)
  mixDriftGainQ8 = (mm & (1 << MIXE_DRIFT)) ? 0 : mixGainFor(mixDriftLevel, MIX_UNITY, MIX_MAX_DB_BUS);
  mixDrumGainQ8  = (mm & (1 << MIXE_DRUM))  ? 0 : mixGainFor(mixDrumLevel,  MIX_UNITY, MIX_MAX_DB_BUS);
  mixKeysGainQ8  = (mm & (1 << MIXE_KEYS))  ? 0 : mixGainFor(mixKeysLevel,  MIX_UNITY, MIX_MAX_DB_BUS);
  mixSfxGainQ8   = (mm & (1 << MIXE_SFX))   ? 0 : mixGainFor(mixSfxLevel,   MIX_UNITY, MIX_MAX_DB_BUS);
}

// ── BUS LIMITER ─────────────────────────────────────────────────────
// Replaces the two stacked static soft-clips (drum bus, then drums+DRIFT
// sum). A soft clip only bends peaks — it can't make anything louder, and
// stacked twice it ate any boost you gave it. This is a real peak limiter:
// instant attack (a sample that would exceed the ceiling sets the gain so
// it lands exactly ON the ceiling — no overs, nothing to clip), ~60 ms
// release back to unity. Push drums into it and the quiet parts of every
// hit (body, tail, ghost notes) come up while peaks stay put — that's what
// actually sounds louder. Heavier settings pump DRIFT under the kick, like
// any bus compressor; back the faders off if you don't want that.
// Each output path owns its own state (GP2 on core 1, sync-mode GP15 on
// core 0 — never both at once). Inline so it lands in the RAM callers.
#define BUS_LIM_CEIL     30000     // ~ -0.8 dBFS
#define BUS_LIM_REL_SH      10     // release: 1/1024 per sample ≈ 62 ms at 16384 Hz
// Final bus stage, no memory: linear to BUS_SC_KNEE, then a smooth curve that
// approaches BUS_SC_CEIL. Unlike the limiter it never turns the WHOLE bus down
// for 60 ms after a peak, so a loud kick can't make KEYS/DRIFT pump. The
// limiter below now runs on the DRUMS alone, before they are summed.
#define BUS_SC_KNEE 20000
#define BUS_SC_CEIL 32000
static inline int32_t __not_in_flash_func(busSoftClip)(int32_t x) {
  uint32_t a = (uint32_t)((x < 0) ? -x : x);
  if (a <= BUS_SC_KNEE) return x;
  uint32_t e = a - BUS_SC_KNEE; if (e > 300000u) e = 300000u;       // keeps e*r inside 32 bits
  const uint32_t r = BUS_SC_CEIL - BUS_SC_KNEE;
  int32_t y = (int32_t)(BUS_SC_KNEE + (e * r) / (e + r));
  return (x < 0) ? -y : y;
}
static inline int32_t __not_in_flash_func(bmBusLimit)(int32_t x, uint32_t &gQ16) {
  int32_t y  = (int32_t)(((int64_t)x * (int64_t)gQ16) >> 16);
  int32_t ay = (y < 0) ? -y : y;
  if (ay > BUS_LIM_CEIL) {
    uint32_t ax = (uint32_t)((x < 0) ? -x : x);
    gQ16 = ((uint32_t)BUS_LIM_CEIL << 16) / ax;       // hardware divider, only when over
    y    = (x < 0) ? -BUS_LIM_CEIL : BUS_LIM_CEIL;
  }
  gQ16 += (65536U - gQ16) >> BUS_LIM_REL_SH;           // release toward unity
  return y;
}



// =====================================================================
// PINS
// =====================================================================
#define TFT_CS    13
#if BOARD_V6
#define TFT_RST   -1   // V6 board: TFT RST is on the Pico RUN pin. With -1,
                       // Adafruit_ILI9341::begin() sends a software reset
                       // (SWRESET), so a soft reboot (UF2 upload, watchdog)
                       // still resets the panel even though RUN stays high.
#else
#define TFT_RST    8
#endif
#define TFT_DC    10
#define TFT_MOSI   7
#define TFT_SCK    6
#define POT_CUT   26
#define POT_RES   27
#define POT_DECAY 28
#if BOARD_V6
#define SYNC_PIN   8   // V6 board: own jack (1K + BAT43 clamps), IN or OUT
#else
#define SYNC_PIN   2   // V5 board: shared with drum/DRIFT/KEYS audio
#endif

// SYNC IN pulse detection — interrupt-driven, not polled. DIN-sync-style
// clock pulses (24 PPQN, the TB-303/909 standard) are commonly only 1-2ms
// wide; polling at MOZZI_CONTROL_RATE (~3.9ms/cycle, see below) risks
// missing narrow pulses entirely, especially at higher tempos. An ISR
// catches every rising edge regardless of width or CPU timing; the
// control-rate code just checks and clears this flag once per cycle.
volatile bool     gSyncPulseFlag  = false;
volatile uint32_t gSyncPulseMicros = 0;   // micros() at the last rising edge —
                                          // stamped in the ISR so tempo isn't
                                          // quantized to the 256Hz control loop.
void syncPulseISR() { gSyncPulseMicros = micros(); gSyncPulseFlag = true; }

// 16 pads — top row (steps 1-8): applies FUNC values / FX assign phase 1+2
//           bottom row (steps 9-16): selects FUNC function in FUNC mode
// Chord: pads 1+2 (indices 0+1) = PLAY/STOP, pads 7+8 (indices 6+7) = FUNC toggle
const uint8_t PAD_PINS[16] = {
  14,12,11,16,17,19,20,21,   // pads 1-8  (steps 1-8,  top row) — pad1=GP14, pad3=GP11 (swapped)
   0, 1, 3, 4, 5, 9,18,22    // pads 9-16 (steps 9-16, bottom row)
};

#define PAD_PLAY_A  0   // pads 1+2 pressed together = PLAY/STOP
#define PAD_PLAY_B  1
#define PAD_FUNC_A  6   // pads 7+8 pressed together = FUNC toggle
#define PAD_FUNC_B  7

// =====================================================================
// DISPLAY
// =====================================================================
#define SW 320
#define SH 240

// This forces MADCTL's MY (Y-mirror) bit on top of setRotation(3)'s own
// MADCTL value. Reason unconfirmed — possibly needed for a specific panel
// variant with reversed row addressing, but that has NOT been verified.
// What IS confirmed: on a standard ILI9341 panel this fights with
// setRotation(3) and produces the wrong orientation (see repo issue #2).
// Comment this out if your screen looks wrong after setRotation(3) with
// it enabled.
#define PANEL_NEEDS_Y_MIRROR

// Colour palette (RGB565)
#define C_BG    0x0000
#define C_WHT   0xFFFF
#define C_RED   0xF800
#define C_GRN   0x07E0
#define C_YEL   0xFFE0
#define C_CYN   0x07FF
#define C_ORG   0xFC60
#define C_DGR   0x4208
#define C_MGR   0x8410
#define C_BLU   0x001F
#define C_MGN   0xF81F  // magenta — accent indicator

// Step-grid colors (303-style warm amber, replacing plain greys for step cells)
#define C_AMB   0xFC60  // orange — active note bar fill, cursor cell background (matches title 'I')
#define C_AMBBG 0x3922  // dark amber-brown — active step cell background (non-cursor)
#define C_AMBBR 0x59C2  // amber-brown — empty step cell border
// DRIFT-EDIT step tints — subtle TEAL-shifted versions of the amber cell
// colours, shown ONLY while ch2EditMode is active (the "you are editing
// DRIFT" signal). Green raised, blue kept LOW: this is the key correction.
// The first version cooled toward blue, which collided with the azure
// trigger RING (0x04BF, blue-dominant) — a ringed step in edit was
// blue-on-blue and the ring vanished. Teal (green-dominant) is a clearly
// different hue from the ring's blue, so both read at once. Backgrounds/
// border only; rings, note bars and the bright playhead cell unchanged.
#define C_DR_BR  0x3AC5  // empty border  (teal, was C_AMBBR)
#define C_DR_BG  0x1A25  // inactive bg   (teal, was C_AMBBG)
#define C_DR_ACC 0x110C  // accent bg     (was C_MGND)
#define C_MGND  0x3009  // dark magenta — accent step cell background
#define C_CH2   0x04BF  // azure — channel-2 identity: trigger ring
                        // (drawStepCellEx) + ch2 FUNC value-strip tiles.
                        // Colour history, so nobody repeats it:
                        //  - C_ORG rejected: same 0xFC60 value as C_AMB —
                        //    an orange ring vanishes on active cells.
                        //  - violet 0xA81F rejected ON HARDWARE: it is
                        //    R21/G0/B31 vs accent magenta's R31/G0/B31 —
                        //    literally dim magenta, indistinguishable from
                        //    accent steps at arm's length.
                        // Azure (0,150,255) has ZERO red so it cannot muddle
                        // with the magenta family, sits between deep blue
                        // (0x001F, dim label borders) and cyan (0x07FF,
                        // small glide/FX dots) with clear daylight to both,
                        // and is near-complementary to amber — it pops
                        // hardest on exactly the cells that matter.

Adafruit_ILI9341 tft = Adafruit_ILI9341(&SPI, TFT_DC, TFT_CS, TFT_RST);

// =====================================================================
// NOTE FREQUENCY TABLE
// =====================================================================
// Placed in RAM (see updateAudio comment) — avoids XIP contention with core 1's SPI traffic
// CONCERT_TUNING 1: A=440 equal temperament. The original table (0) sits
// ~82 cents SHARP of concert pitch — the note labelled C plays almost a C#.
// Harmless alone, wrong against any other instrument (sync mode!). Values
// are 2*round(4*Hz), so the "/2" both voices apply is exact: acid
// (16-bit phase) = Hz, DRIFT (32-bit phase) = 4x Hz — the two stay exactly
// locked as before; max error vs ideal is 5.1 cents (lowest notes,
// limited by acid's integer phase increment). Index 24 = C3 (130.81 Hz),
// the nearest concert C to the old pitch, so the register barely moves.
// Set 0 to restore the original table for an A/B.
#define CONCERT_TUNING 1
#if CONCERT_TUNING
const uint16_t __not_in_flash("audiotables") noteFreq[60] = {
  262,278,294,312,330,350,370,392,416,440,466,494,
  524,554,588,622,660,698,740,784,830,880,932,988,
  1046,1108,1174,1244,1318,1396,1480,1568,1662,1760,1864,1976,
  2094,2218,2350,2490,2638,2794,2960,3136,3322,3520,3730,3952,
  4186,4434,4698,4978,5274,5588,5920,6272,6644,7040,7458,7902,
};
#else
const uint16_t __not_in_flash("audiotables") noteFreq[60] = {
  274,291,308,326,346,366,388,411,436,461,489,518,
  549,581,616,652,691,732,776,822,871,923,978,1036,
  1097,1163,1232,1305,1383,1465,1552,1644,1742,1845,1955,2071,
  2195,2325,2463,2610,2765,2930,3104,3288,3484,3691,3910,4143,
  4389,4650,4927,5220,5530,5859,6207,6577,6968,7382,7821,8286,
};
#endif

// =====================================================================
// WAVETABLES
// =====================================================================
const uint8_t __not_in_flash("audiotables") sinetable[256] = {
  127,130,133,136,139,142,145,148,151,154,157,160,163,166,169,172,
  175,178,181,184,186,189,192,194,197,200,202,205,207,209,212,214,
  216,218,221,223,225,227,229,230,232,234,235,237,239,240,241,243,
  244,245,246,247,248,249,250,250,251,252,252,253,253,253,253,253,
  254,253,253,253,253,253,252,252,251,250,250,249,248,247,246,245,
  244,243,241,240,239,237,235,234,232,230,229,227,225,223,221,218,
  216,214,212,209,207,205,202,200,197,194,192,189,186,184,181,178,
  175,172,169,166,163,160,157,154,151,148,145,142,139,136,133,130,
  127,123,120,117,114,111,108,105,102,99,96,93,90,87,84,81,
  78,75,72,69,67,64,61,59,56,53,51,48,46,44,41,39,
  37,35,32,30,28,26,24,23,21,19,18,16,14,13,12,10,
  9,8,7,6,5,4,3,3,2,1,1,0,0,0,0,0,
  0,0,0,0,0,0,1,1,2,3,3,4,5,6,7,8,
  9,10,12,13,14,16,18,19,21,23,24,26,28,30,32,35,
  37,39,41,44,46,48,51,53,56,59,61,64,67,69,72,75,
  78,81,84,87,90,93,96,99,102,105,108,111,114,117,120,123
};

const uint8_t __not_in_flash("audiotables") noisetable[64] = {
  232,175,188,102,142,3,70,116,17,139,22,155,54,118,84,22,
  251,228,160,233,30,32,6,125,16,216,122,189,95,232,135,205,
  181,97,90,80,76,170,0,4,123,183,46,163,185,40,47,208,
  145,67,219,87,74,140,213,10,72,51,29,142,230,63,204,123
};

const uint8_t __not_in_flash("audiotables") compressortable[256] = {
  0,1,3,5,7,9,10,12,14,16,18,19,21,23,25,27,
  28,30,32,34,36,37,39,41,43,45,46,48,50,52,54,55,
  57,59,61,63,64,66,68,70,72,73,75,77,79,81,82,84,
  86,88,90,91,93,95,97,99,100,102,104,106,108,109,111,113,
  115,117,118,120,122,124,126,127,129,131,133,135,136,138,140,142,
  144,145,147,149,151,153,154,156,158,160,162,163,165,167,169,171,
  172,174,176,178,180,181,183,185,187,189,190,192,194,196,198,199,
  201,203,205,207,208,210,212,214,216,217,219,221,223,225,226,228,
  228,228,228,228,228,229,229,229,229,229,230,230,230,230,230,231,
  231,231,231,231,232,232,232,232,233,233,233,233,233,234,234,234,
  234,234,235,235,235,235,235,236,236,236,236,237,237,237,237,237,
  238,238,238,238,238,239,239,239,239,239,240,240,240,240,241,241,
  241,241,241,242,242,242,242,242,243,243,243,243,243,244,244,244,
  244,245,245,245,245,245,246,246,246,246,246,247,247,247,247,247,
  248,248,248,248,249,249,249,249,249,250,250,250,250,250,251,251,
  251,251,251,252,252,252,252,252,253,253,253,253,254,254,254,255
};

// Per-sound pot mapping ranges [CUT_LO, CUT_HI, RES_LO, RES_HI]
// Resonance smoothing curve — applied to positive gResonance values only.
// Maps linear 0-508 through a power-1.6 curve so the resonance peak builds
// gradually from zero instead of jumping abruptly at the midpoint of the pot.
// Negative gResonance (damping side) is left linear and unchanged.
// Usage: if (gResonance > 0) gResonance = resCurve[gResonance];
const uint16_t __not_in_flash("audiotables") resCurve[512] = {
    0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  2,  2,
    2,  2,  2,  3,  3,  3,  3,  4,  4,  4,  4,  5,  5,  5,  5,  6,
    6,  6,  7,  7,  7,  8,  8,  8,  9,  9,  9, 10, 10, 11, 11, 11,
   12, 12, 12, 13, 13, 14, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18,
   18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25, 25, 26,
   26, 27, 27, 28, 29, 29, 30, 30, 31, 31, 32, 32, 33, 34, 34, 35,
   35, 36, 37, 37, 38, 38, 39, 40, 40, 41, 41, 42, 43, 43, 44, 45,
   45, 46, 47, 47, 48, 48, 49, 50, 50, 51, 52, 53, 53, 54, 55, 55,
   56, 57, 57, 58, 59, 60, 60, 61, 62, 62, 63, 64, 65, 65, 66, 67,
   68, 68, 69, 70, 71, 71, 72, 73, 74, 74, 75, 76, 77, 78, 78, 79,
   80, 81, 82, 82, 83, 84, 85, 86, 86, 87, 88, 89, 90, 91, 91, 92,
   93, 94, 95, 96, 97, 97, 98, 99,100,101,102,103,104,104,105,106,
  107,108,109,110,111,112,112,113,114,115,116,117,118,119,120,121,
  122,123,124,125,125,126,127,128,129,130,131,132,133,134,135,136,
  137,138,139,140,141,142,143,144,145,146,147,148,149,150,151,152,
  153,154,155,156,157,158,159,160,161,162,163,164,165,167,168,169,
  170,171,172,173,174,175,176,177,178,179,180,182,183,184,185,186,
  187,188,189,190,191,193,194,195,196,197,198,199,200,201,203,204,
  205,206,207,208,209,211,212,213,214,215,216,218,219,220,221,222,
  223,225,226,227,228,229,230,232,233,234,235,236,238,239,240,241,
  243,244,245,246,247,249,250,251,252,254,255,256,257,258,260,261,
  262,263,265,266,267,268,270,271,272,274,275,276,277,279,280,281,
  282,284,285,286,288,289,290,291,293,294,295,297,298,299,301,302,
  303,305,306,307,309,310,311,313,314,315,317,318,319,321,322,323,
  325,326,327,329,330,331,333,334,336,337,338,340,341,342,344,345,
  347,348,349,351,352,354,355,356,358,359,361,362,363,365,366,368,
  369,370,372,373,375,376,378,379,380,382,383,385,386,388,389,391,
  392,393,395,396,398,399,401,402,404,405,407,408,410,411,412,414,
  415,417,418,420,421,423,424,426,427,429,430,432,433,435,436,438,
  439,441,442,444,446,447,449,450,452,453,455,456,458,459,461,462,
  464,465,467,469,470,472,473,475,476,478,480,481,483,484,486,487,
  489,491,492,494,495,497,498,500,502,503,505,506,508,508,508,508,
};

const int soundRange[11][4] = {
  // {RES min, RES max, CUT min, CUT max}. CUT min>max would REVERSE the
  // pot for that sound. Sound 7 was the only one written that way
  // (1023,0), so on NOISE+COMB alone the cutoff pot ran backwards —
  // clockwise closed the filter while every other sound opened it. Fixed
  // to 0,1023 to match the other ten. The "CUT reversed" notes on 4/5/6
  // were also wrong: those rows are 0->1020, i.e. not reversed at all.
  {718,200,  70,1020},   // 0  SAW+LPF
  {718,200,  70,1020},   // 1  SYNC+LPF (was SQR)
  {718,200,  70,1020},   // 2  SSAW+LPF (was SINE+LPF — a filter has nothing to work on with a sine)
  {670,270,  80,1020},   // 3  NOISE+LPF
  {1020,250, 0,1020},    // 4  CSAW  — RES reversed
  {718,200,  70,1020},   // 5  FM+LPF   (was CSQR)
  {718,200,  70,1020},   // 6  CZ+LPF   (was CSIN, then FOLD)
  {1023,0,   0,1023},    // 7  NOISE+COMB — RES reversed (CUT was 1023,0: fixed)
  {1023,0,   0,1023},    // 8  PWM
  {1023,0,   0,1023},    // 9  SUB SQUARE — RES=filter resonance(reversed), CUT=sub mix
  {0,1023,   0,1023},    // 10 WAVESHAPE
};

int restrictValue(int val, int mn, int mx) {
  long temp = mx - mn;
  temp *= (val < 0 ? 0 : (val > 1023 ? 1023 : val));
  temp /= 1023;
  return (int)(temp + mn);
}

// =====================================================================
// SYNTHESIS STATE
// =====================================================================
volatile uint16_t gFreq      = 287;
volatile uint16_t gTarget    = 287;
volatile int32_t  gFreqFP    = 287 << 8;  // 8.8 fixed-point; gFreq = gFreqFP >> 8
volatile int32_t  gGlideStep = 0;
volatile bool     gGlide     = false;
volatile bool     gPorta     = false;     // portamento — reserved for future use
// ── 303 SLIDE ENGINE ────────────────────────────────────────────────
// Slide is an RC lag in PITCH (log-frequency), like the 303's slide cap:
// fast at first, easing into the target. Control rate steps it in log2
// space; the audio path interpolates linearly between control ticks so
// there's no 4ms staircase. All of this lives on core 0 (updateControl and
// updateAudio never preempt each other), so no volatile/locking needed.
static float    gSlideLog    = 0.0f;   // current pitch, log2(freq Q8)
static float    gSlideTgtLog = 0.0f;   // target pitch,  log2(freq Q8)
static float    gSlideK      = 0.2f;   // per-control-tick approach factor
static int32_t  aFreqQ8      = 287 << 8;   // audio-side freq, Q8 (owned by audio)
static int32_t  gFreqQ8End   = 287 << 8;   // where the audio ramp stops this tick
static int32_t  gFreqQ8Ramp  = 0;          // per-sample Q8 increment
static uint8_t  cntFrac      = 0;          // fractional phase (Q8) for the ramp
bool     gSlideOut    = false;   // last played step slides into the next one
uint8_t  gSlideOutLen = 0;       // ...with this length code
bool     gSlideHold   = false;   // gate held: amp decay paused (303 legato)
bool     gAcidStepOn  = false;   // current step actually sounded (condition passed)
// Pattern-pass counter for step bar conditions. A "bar" here is one pass
// through the pattern, counted from the first pattern start after PLAY —
// so on an 8-step pattern, 1:2 means every other time round.
uint16_t gPass       = 0;
bool     gPassArmed  = false;
bool     gPassPartial= false;   // steps played before the first pattern start (REV, resumes)
// Slide time constants (ms) for codes 0..2; code 3 = synced to step length.
// ~3 tau = "basically there": 303 ≈ 55ms, MED ≈ 120ms, LNG ≈ 270ms.
static const uint8_t SLIDE_TAU_MS[3] = {18, 40, 90};
static const char* const SLIDE_NAMES[5]  = {"OFF","303","MED","LNG","STP"};
static const char* const COND_NAMES[4]  = {"ALL","NOT4","1:2","4:4"};
volatile uint8_t  gPortaSpeed= 4;

volatile int16_t  gCutoff           = 64;
volatile int16_t  gCutoffDisplay    = 64;   // 0-255 for bar display (raw pot, no envelope)
volatile int16_t  gResonance        = 0;
volatile int16_t  gResonanceDisplay = 512;  // 0-1023 for bar display (512 = mid)

// STEP-HIGHLIGHT TRACKING — a single shared source of truth for "which
// step cell is currently drawn as highlighted", used by drawMain()'s full
// redraw, updateMain()'s incremental chase, and loop1()'s inline chase.
// Previously these each kept their own independent static tracker, which
// desynced whenever a full redraw (e.g. an automatic chain-pattern switch)
// interrupted the normal per-tick chase: drawMain()'s 16-cell loop takes
// real time to run, and since drawStepCell() checks seq.cur live on every
// call, whichever cell coincided with seq.cur at ITS OWN draw moment got
// highlighted — but no other tracker knew about it, so it never got erased
// and stayed lit indefinitely. gDisplayCurOverride freezes seq.cur for the
// duration of drawMain()'s loop so exactly one cell is highlighted per
// pass, and gHighlightedStep is the single shared "last known highlighted
// cell" used everywhere so any tracker can correctly erase it later.
int16_t  gDisplayCurOverride = -1;   // >=0 while drawMain()'s loop is running
uint8_t  gHighlightedStep    = 255;  // 255 = none highlighted yet
bool     gSkipMainScreenClear = false;  // one-shot: skip drawMain()'s fillScreen() when
                                          // already on the main screen (no other screen's
                                          // remnants to wipe) — set before an in-place
                                          // refresh like a chain auto-advance to cut TFT time

volatile int16_t  gVolSub    = 500;
volatile int16_t  gEnvCutoff = 0;    // envelope filter boost — peaks on note-on, decays with DCY
volatile int16_t  gEnvRes    = 0;    // accent resonance envelope boost — peaks on accented note-on, decays with DCY
volatile bool     gAccentActive = false;  // true while the current note's accent envelope is decaying
// ACCENT SWEEP (Dec 2026). On a real 303 the accent envelope charges a
// capacitor, so accents close together STACK: each pushes the cutoff a bit
// higher than the last (the rising "wow" on accent runs). Every accent adds
// a share of the remaining headroom to gAccSweep; it drains between them.
// Added straight onto the cutoff in computeAcidSample(). Always on.
#define ACC_SWEEP_MAX     72      // cutoff units at full charge
#define ACC_SWEEP_CHARGE  96      // Q8 share of headroom per accent (~37%)
#define ACC_SWEEP_TAU_MS  300     // drain time constant
volatile int16_t  gAccSweep = 0;
volatile bool     gAccSweepOn = true;     // MODE pad 6
static inline void __not_in_flash_func(accSweepCharge)() {
  if (!gAccSweepOn) return;
  gAccSweep += (int16_t)(((ACC_SWEEP_MAX - gAccSweep) * ACC_SWEEP_CHARGE) >> 8);
}
// ── MODE page (FUNC page 1; was KEY, then a post-filter DRIVE that was
// inaudible — the filter already hard-clips its output at full scale, so a
// clipper after it had nothing left to do). All saved with the filter
// settings (FilterSettings.modeBits).
//   pads 1-3 synth swing OFF/HALF/FULL   pads 4-5 env CLASSIC/CLEAN
//   pad 6 accent sweep on/off            pad 7 accent LOW/MED/HIGH (cycles)
//   pad 8 DRIVE on/off
// DRIVE pushes the signal ACID_DRIVE_IN harder INTO the filter (LPF sounds),
// so the resonance and the output clip bite earlier — an overdriven filter,
// not a pedal after it. Comb sounds have no LPF and are unaffected.
volatile bool    gAcidDriveOn = false;
#define ACID_DRIVE_IN  640                 // Q8 filter-input gain when on (2.5x)
// Accent strength. Measured (host render): the accent's cutoff PEAK already
// sits above the TONE ceiling (gHpCutMax) at MED, so scaling the peak changes
// nothing. Strength therefore sets what the ceiling doesn't hide: how LONG the
// accent sweep stays open (decay divisor; lower = longer), how much resonance
// it adds, and — CLEAN only — how much louder it is. (CLASSIC's "volume" is a
// DC shift into the clipper: a bigger shift pins more of the wave on the rail
// and comes out QUIETER, so CLASSIC keeps the original -60.)
volatile uint8_t gAccentLvl = 1;           // 0 LOW, 1 MED (= the original), 2 HIGH
static const int16_t __not_in_flash("audiotables") ACC_VOL[3]    = {-30, -60, -90};
static const int16_t __not_in_flash("audiotables") ACC_RES[3]    = {120, 200, 300};
static const uint8_t ACC_DCY[3] = {16, 10, 5};    // accent filter-env decay divisor
// The TONE ceiling (gHpCutMax) caps the cutoff, and normal notes already reach
// it — so an accent (and the accent sweep) could open the filter no further.
// An accent now LIFTS the ceiling for as long as its own envelope lasts: lift =
// accent env x ACC_LIFT_Q8[strength] + the sweep charge, capped absolutely at
// ACID_HP_ACC_CEIL (TONE itself already goes to 190 safely).
static const int16_t __not_in_flash("audiotables") ACC_LIFT_Q8[3] = {40, 72, 112};
#define ACID_HP_ACC_CEIL 210
extern volatile bool gAcidEnvClean;   // defined with the acid output stage below
static const int16_t __not_in_flash("audiotables") ACC_CUT_Q8[3] = {320, 512, 768};   // accent cutoff peak x1.25 / x2 / x3
static inline int16_t accEnvCut()   { return (int16_t)min(((int)gEnvCutNorm * ACC_CUT_Q8[gAccentLvl % 3]) >> 8, 255); }
static inline int16_t accVolSub()   { return gAcidEnvClean ? ACC_VOL[gAccentLvl % 3] : (int16_t)-60; }
static inline int16_t accRes()      { return ACC_RES[gAccentLvl % 3]; }
volatile uint8_t  gSound     = 0;
volatile int32_t  gCzRQ8   = 256;      // CZ: resonance ratio from the CUT pot (Q8, 1x..~6x), envelope adds on top
volatile int32_t  gCzCapQ8 = 256 * 12; // CZ: highest ratio for this note (keeps the resonance below ~3 kHz)
volatile uint8_t  gEffect    = 0;
volatile int16_t  gDecaySpeed= 2;
int16_t  lastDecaySpeed = 2;  // frozen gDecaySpeed value while mixEditMode is active
volatile uint32_t gLastStepMs= 0;

static uint16_t cnt = 0;
volatile int16_t filtA = 0;
volatile int16_t filtB = 0;
// 303-style 24 dB/oct filter for the LPF sounds (0/1/2/3/8/9). Built as TWO of
// the original proven-squelchy 2-pole SVF stages in series (filtA/filtB =
// stage 1, filtA2/filtB2 = stage 2). This replaced an int32 4-pole ladder that
// could NOT self-oscillate in this 8-bit fixed-point env — force-maxed it only
// reached ~1/4 the amplitude the 2-pole rails to, so it never squelched on
// hardware however it was tuned. The cascade keeps the topology that actually
// resonates here and just doubles the slope. Set ACID_LPF_4POLE to 0 to fall
// back to the single 2-pole (12 dB/oct) in one line.
#define ACID_LPF_4POLE 1
volatile int16_t filtA2 = 0, filtB2 = 0;
// ---- Higher-precision filter (ACID_LPF_HP) --------------------------------
// Same dual-2-pole SVF topology, but run with Q8 int32 states so the resonant
// peak can build past the old +/-127 wall, then a SOFT-CLIP maps it to 8-bit so
// the peak saturates musically instead of hard-clipping/buzzing. This is what
// finally gives RES an audible, cutoff-tracking sweep (~4.5->9 dB vs the old
// filter's flat ~3.5 dB) and makes drive usable. RES trades a little body for
// the peak (gResTrim) — correct resonant-filter behaviour. Set to 0 to fall
// back to the 8-bit cascade above for an instant A/B on hardware.
#define ACID_LPF_HP 1
#define ACID_HP_CUT_MAX  170   // HP cutoff ceiling. Scream flavour "C": raised from 150 so DPTH opens
                               // brighter and the resonant peak sits high enough to bite when hard-
                               // clipped, still short of the Nyquist alias-squeak zone.
#define ACID_HP_RES_MAX  270   // HP resonance coefficient ceiling (Q8; 270/256 = 1.05). Past ~0.90 the
                               // hard-clipped peak SCREAMS (303-style) rather than just resonating.
                               // Front-panel RES pot drives up to here (see gAcidResCoeffQ8).
volatile int32_t HA1 = 0, HB1 = 0, HA2 = 0, HB2 = 0;   // Q8 states
// SOUND change / pattern or walk load used to zero all acid filter memory
// (and the filter envelope) on the spot — mid-note that's an instant jump
// in the waveform: a click. Now it's flagged and done at the start of the
// next non-legato note, where the new attack masks it (triggerNote()).
volatile bool gAcidFiltReset = false;
volatile int16_t gAcidResCoeffQ8 = 60;   // HP resonance coefficient (Q8), live from the front RES pot
volatile int16_t gSlopeBlend = 255;      // HP filter slope: 0 = 12dB/oct (rounder), 255 = 24dB/oct (steeper). Fixed at 24dB now.
volatile int16_t gHpCutMax   = ACID_HP_CUT_MAX;  // live HP cutoff ceiling = TONE/brightness (SETTINGS RES lane), 110..190
#define ACID_LPF_QLIM (600 << 8)                        // state ceiling (headroom for the peak)
// Musical soft-clip: linear body up to +/-96, smooth knee to +/-127, then ceiling.
static inline int32_t acidSoftClip(int32_t x) {
  int32_t a = x < 0 ? -x : x, y;
  if      (a <= 96)  y = a;
  else if (a <= 480) y = 96 + (((a - 96) * 42) >> 9);
  else               y = 127;
  return x < 0 ? -y : y;
}
static int8_t    combBuf[256];   // comb delay line — SIGNED, pre-envelope (see the comb case)
// ── ACID VOICE v2 (Dec 2026) ───────────────────────────────────────────
// Amp envelope mode (SETTINGS page, pad 16; saved with the filter settings):
//  CLASSIC — the original Acid303 trick: the wave is shifted DOWN by gVolSub
//            and clipped at 0, so notes "decay" by being clipped away, sit on
//            the bottom rail between notes, and thump on every note-on.
//  CLEAN   — a real VCA: the wave is SCALED by the same envelope, centred on
//            silence. No thump, no clipped tails, real accent level, ~2x the
//            usable headroom. Same decay timing either way.
volatile bool    gAcidEnvClean = false;
#define ACID_ENV_CLASSIC_TAG 0xC0       // FilterSettings.envMode values (anything else = CLASSIC)
#define ACID_ENV_CLEAN_TAG   0xC1
#define ACID_CLEAN_K  360               // CLEAN gain: s*amp*K>>16 (amp 225 at a normal note) — measured to
                                        // match CLASSIC's audible (>60Hz) level; accents go ~3dB above
volatile int16_t gCombFbQ8 = 0;         // comb feedback 0..243 (Q8), from the RES pot + accent
static uint16_t  cnt2 = 0, cnt3 = 0;    // SUPERSAW's detuned saws (+/-9 cents)
static uint16_t  syncCnt = 0;           // SYNC's slave saw (reset each carrier cycle)
static uint8_t   syncFrac = 0;
static uint8_t   cnt2Frac = 0, cnt3Frac = 0;
static uint8_t   subFlip = 0;           // SUB SQUARE: toggles on every carrier wrap = exact octave down, phase-locked
// PolyBLEP residual, Q15. t = phase (Q16), dt = phase increment per sample,
// inv = 2^24/dt. Smooths the step at a waveform edge over one sample either
// side so the naive saw/square/pulse stop aliasing (the gritty non-harmonic
// "fizz" that sat only ~17dB under the note with the filter open).
// NO DIVIDE here: inv comes from gBlepInv, worked out at control rate (and on
// every note-on), so the RAM-resident audio path never calls the divide
// routine. During a slide it lags by under a tick, which only nudges the
// smoothing width a hair.
volatile uint32_t gBlepInv = (1u << 24) / 523;
static inline void acidBlepInvFor(uint32_t inc) { gBlepInv = (1u << 24) / (inc ? inc : 1); }
static inline int32_t __not_in_flash_func(acidBlep)(uint16_t t, uint32_t dt, uint32_t inv) {
  if (dt == 0 || dt >= 32768) return 0;
  if (t < dt) {
    int32_t x = (int32_t)(((uint32_t)t * inv) >> 9); if (x > 32767) x = 32767;
    return 2 * x - ((x * x) >> 15) - 32768;
  }
  uint32_t r = 65536u - t;
  if (r <= dt) {
    int32_t x = (int32_t)((r * inv) >> 9); if (x > 32767) x = 32767; x = -x;
    return ((x * x) >> 15) + 2 * x + 32768;
  }
  return 0;
}
static inline int16_t __not_in_flash_func(acidSaw)(uint16_t c, uint32_t dt, uint32_t inv) {     // falling saw +127..-128, jump +255 at wrap
  return (int16_t)(127 - (c >> 8) + ((255 * acidBlep(c, dt, inv)) >> 16));
}
static inline int16_t __not_in_flash_func(acidSqr)(uint16_t c, uint32_t dt, uint32_t inv) {     // +100 first half, -100 second
  return (int16_t)(((c < 32768) ? 100 : -100) + ((100 * acidBlep(c, dt, inv)) >> 15) - ((100 * acidBlep((uint16_t)(c + 32768), dt, inv)) >> 15));
}
// Final stage for every acid sound: s is the bipolar signal (nominal +/-127).
static inline uint8_t __not_in_flash_func(acidOutEnv)(int32_t s) {
  if (!gAcidEnvClean) {
    int32_t v = s - gVolSub + 128;
    return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
  }
  int32_t amp = 255 - gVolSub;               // 225 normal, 315 accent, 0 = silent (same timeline as CLASSIC)
  if (amp <= 0) return 128;
  int32_t v = (s * amp * ACID_CLEAN_K) >> 16;
  return (uint8_t)(acidSoftClip(v) + 128);
}
static uint8_t   combPtr = 0;

volatile uint32_t lfoPos   = 0;
volatile int      lfoOffset= 0;
volatile uint8_t  phaseSw  = 128;

volatile uint16_t vFreq[8];
volatile uint16_t vCnt[8];
volatile uint16_t subFreq = 144;  // (unused since v2 — the sub is derived from the carrier's wraps)
volatile uint16_t subMix  = 0;    // Sub Square mix balance 0-1023 (sound 9)
volatile uint8_t  numV  = 1;
volatile uint8_t  volStd= 128;
volatile uint8_t  volClp= 128;


// =====================================================================
// SEQUENCER
// =====================================================================
#define NUM_STEPS 16

struct Step {
  uint8_t note;
  bool    active;
  bool    accent;
  bool    glide;      // SLIDE OUT: this note is held and slides into the next
                      // step that plays (303 semantics — see triggerNote())
  uint8_t effect;
  uint8_t slideLen;   // 0=303 1=MED 2=LNG 3=STP (whole step) — only used if glide
  uint8_t cond;       // bar condition, ordered by how often it plays:
                      // 0=ALL  1=NOT4 (bars 1-3 of 4)  2=1:2 (every 2nd)  3=4:4 (bar 4 only)
                      // (same bits and densities as the old 100/75/50/25 % chance)
};

struct Sequencer {
  Step    steps[NUM_STEPS];
  uint8_t origNote[NUM_STEPS];  // working notes — rootNote transposed to current key
  uint8_t rootNote[NUM_STEPS];  // permanent store — always relative to key=C, never mutated
  uint8_t cur;
  uint8_t len;
  bool    running;
  uint16_t tempo;
  uint32_t interval;
  uint32_t lastUs;
  uint8_t  octave;
  uint8_t  sound;
  int8_t   trans;
  uint8_t  arpPos;
  uint8_t  key;
  uint8_t  scale;
  uint8_t  algo;
};

// =====================================================================
// PRESET PATTERNS
// =====================================================================
// PresetPattern (slide-INTO glide array) is still the layout the Acid
// Walks below use. The RIFF presets have their own layout: flags use the
// SAME bit layout as saved patches, so they can express everything a step
// can do now —
//   bit0 on   bit1 accent   bit2 slide OUT (303 rule)   bits3-4 slide length
//   (0=303 1=MED 2=LNG 3=STP)   bits5-6 bar condition (0=ALL 1=NOT4 2=1:2 3=4:4)
// Riffs v2 (Dec 2026): the v1 set all used the same C/Eb/F/G (+Bb) inside a
// 7-semitone range, accented mostly on the beat (on top of the kick), and
// 6 of their 22 slides went into rests (silent). RAVE — the one that got
// used — is kept byte-for-byte; the other seven each do one distinct thing.
// Dec 2026: DARK removed. RIFF pad 1 is now OFF; riffs sit on pads 2-8,
// PRESETS[i] is on pad i+2. curPreset is not saved, so no saved data moves.
#define NUM_PRESETS 7
struct PresetPattern {
  uint8_t note[16];
  uint8_t flags[16];   // bit0=active, bit1=accent
  uint8_t glide[16];
  uint8_t effect[16];
};
struct RiffPattern {
  uint8_t note[16];
  uint8_t flags[16];   // patch-style flags, see above
  uint8_t effect[16];  // 0 none 1 OCT+ 2 RTRG 3 STUT 4-7 chord steps
};

const RiffPattern PRESETS[NUM_PRESETS] = {
// R0: ROLL — rolling 16ths: root pedal, 3-3-2 accent groove (off the kick), two short slide phrases
{ {24,24,36,24,24,27,29,24,24,24,36,34,31,24,27,24}, {3,1,1,3,1,5,3,1,3,1,1,7,1,1,7,1}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// R1: TALK — the squelch showcase: stepwise line, slides chained into phrases (incl. MED), rests to breathe, last note every 2nd bar
{ {24,27,31,29,24,24,36,34,24,24,27,24,31,34,36,31}, {3,5,13,1,0,5,7,1,3,5,1,0,13,5,3,65}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// R2: FUNK — sparse syncopation: off-beat accents, ghost notes every 2nd bar, a bar-4 pickup, octave pops, a retrigger roll
{ {24,24,24,36,24,24,27,29,24,24,36,24,24,34,36,31}, {3,0,65,3,0,1,5,3,0,1,65,3,0,5,3,97}, {0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0} },
// R3: MINI — hypnotic near-static loop that changes across 4 bars: bar conditions on a handful of steps
{ {24,24,24,27,24,24,27,24,24,24,24,27,24,29,27,24}, {3,1,65,1,1,33,5,1,1,65,3,1,1,97,5,1}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// R4: JUMP — octave yelps: MED slides up and down the octave, reaches the high Bb
{ {24,24,36,24,27,27,39,31,24,36,24,29,34,46,36,24}, {3,13,1,1,3,13,1,1,3,5,1,1,15,1,5,3}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// R5: RAVE — unchanged: pumping 16ths, accent on every 8th, octave hits, all active
{ {24,36,24,27,36,24,34,36,24,36,27,36,29,36,34,39}, {3,1,3,1,3,1,3,1,3,1,3,1,3,1,3,3}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// R6: POLY — 3-against-4: a 3-step cell (accent/octave/slide) x4 then a 4-step tail - phases against the kick
{ {24,36,31,24,36,31,24,36,31,24,36,34,31,27,29,24}, {3,1,5,3,1,5,3,1,5,3,1,5,3,1,5,1}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
};

// RIFF page tile that is lit: 0 = OFF, 1-7 = PRESETS[curPreset-1].
uint8_t curPreset = 0;

// =====================================================================
// EASTER EGG — "ACID WALKS" (8 patterns inspired by classic acid/303 tracks)
// Hold pads 9+11+13+15 together for ~1s to activate. Same PresetPattern
// layout as PRESETS above (absolute semitones, key=C). These are original
// interpretations in the spirit of each track, not transcriptions.
// =====================================================================
#define NUM_WALKS 8
const PresetPattern WALK_PATTERNS[NUM_WALKS] = {
// W0: DAFNK — Daft Punk "Da Funk"-style: the real 303 riff is in G minor,
// using only G (root), A#/Bb (m3), C (4th), D#/Eb (m6), and F (m7) — D and
// A are omitted. The famous opening is a single rest on step 1 (the "only
// muted note... creates a very effective rest... every time it loops"),
// with an octave turnaround to G3 on the last step before looping back.
{ {31,31,34,31,29,31,34,36, 31,31,27,31,34,29,31,43}, {0,1,1,1,3,1,1,1,3,1,1,1,3,1,1,3}, {0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2} },
// W1: ACIDTR — Phuture "Acid Tracks"-style: 8-step near-static hypnotic
// core (the magic in the original comes from live filter/resonance tweaks
// on a near-static loop, not the notes), steps 8-15 a subtle variation
{ {24,24,24,24,27,24,24,24, 24,24,24,24,29,24,24,27}, {1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,1}, {0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0}, {0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0} },
// W2: ILUVU — Donna Summer "I Feel Love"-style: the real riff isn't a
// plain octave alternation — it's a "doubles" cell (root, octave, then
// the 5th and b7th a step below the root) that gives it harmonic
// movement and a percolating, rolling feel. C3 anchors every off-beat
// (the delay-doubled note), while the low note cycles C2-C2-G1-Bb1.
{ {24,36,24,36,19,36,22,36, 24,36,24,36,19,36,22,36}, {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// W3: CNFUSE — New Order "Confusion"-style: this is a documented
// transcription of the Pump Panel Reconstruction's 303 line (the version
// used in Blade) — G2-dominant with a drop to G1, then a section in
// A#1/A#2 (Bb), square wave, two slides and accents on steps 5/8/10/15.
{ {31,31,31,31,31,19,31,31,34,31,22,22,22,34,31,22}, {1,1,1,1,3,1,1,3,1,3,1,1,1,1,3,1}, {1,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0}, {0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0} },
// W4: HISTAT — Josh Wink "Higher State of Consciousness"-style: aggressive,
// heavy accents and octave jumps with occasional glide "squeals" rather
// than glide on every other step (clearer articulation, less mushy)
{ {24,24,36,24,27,24,36,29,24,24,36,24,31,24,36,34}, {3,1,3,1,3,1,3,1,3,1,3,1,3,1,3,3}, {0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,1}, {0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0} },
// W5: ACPRNC — Hardfloor "Acperience 1"-style: documented key is G major
// (was C minor). G2 anchors the riff with excursions to A2 (2nd), B2
// (3rd), D3 (5th up) and F3 (maj 7th colour tone), selective slides for
// movement, and a descending diatonic run (F3-D3-B2-A2) in the back half.
{ {31,31,31,33,35,31,31,38,31,31,33,31,41,38,35,33}, {3,1,1,1,3,1,1,1,3,1,1,1,3,1,1,1}, {0,0,1,0,0,0,0,1,0,0,1,0,0,1,1,0}, {0,0,0,0,0,0,0,0,0,4,0,0,0,0,0,0} },
// W6: SPASTK — Plastikman "Spastik"-style: tight rolling 8-step pulse with
// stutter-rests and a sudden octave-jump accent — denser than the original
// 2-hit version while keeping the minimal, glitchy character
{ {24,24,24,24,24,24,36,24, 24,24,24,24,24,24,29,24}, {1,1,0,1,1,0,3,1,1,1,0,1,1,0,3,1}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,3,0,0,0,0,0,0,0,3,0} },
// W7: PACIFC — 808 State "Pacific State"-style: the real bassline is a
// "snaking 16th-note" SH-101 line in D minor with octave jumps giving it
// "syncopated funk" (the original was C-major arpeggiated, wrong key and
// too smooth). D2 is the anchor, with octave jumps to D3 and movement
// through the D minor triad (D-F-A) plus the G passing tone.
{ {26,26,38,29,26,33,29,26,26,38,31,29,26,33,31,29}, {3,1,1,3,1,1,1,3,3,1,1,3,1,1,1,3}, {0,1,0,0,1,0,1,0,0,1,0,0,1,0,1,0}, {0,0,0,0,0,0,0,0,0,0,0,0,0,5,0,0} },
};
const char* VSTRIP_WALKS[NUM_WALKS] = {"DAFNK","ACIDTR","ILUVU","CNFUSE","HISTAT","ACPRNC","SPASTK","PACIFC"};
// Full names shown in the CUT/RES label area when a walk is active
const char* WALK_FULLNAMES[NUM_WALKS] = {"DA FUNK","ACID TRACKS","I FEEL LOVE","CONFUSION","HIGHER STATE","ACPERIENCE 1","SPASTIK","PACIFIC STATE"};
// Tempos matching each track (BPM)
const uint16_t WALK_TEMPOS[NUM_WALKS] = {111, 120, 125, 134, 130, 125, 126, 125};
// Pattern lengths (steps) — shorter, tighter loops for tracks built on
// hypnotic repeating cells (Da Funk, Acid Tracks, I Feel Love, Spastik),
// full 16 for tracks with a longer evolving phrase (Confusion, Higher
// State, Acperience 1, Pacific State)
const uint8_t  WALK_LENS[NUM_WALKS]   = {16, 8, 8, 16, 16, 16, 8, 16};
// Sound engine per track — chosen for tonal character:
//   0=SAW+LPF (classic acid), 1=SQR+LPF (hollow/punchy), 2=SINE+LPF (smooth),
//   4=CSAW+COMB (metallic/ringing resonance)
const uint8_t  WALK_SOUNDS[NUM_WALKS] = {1, 0, 1, 1, 0, 0, 1, 1};

// Default pattern: C2 C2 C2 Eb2 C2 C3 G2 F2 C2 G2 F2 G2 C3 C2 C3 Eb3
// (key=0, scale=CHROM, octave=1 — absolute semitones)
Sequencer seq = {
  {
    {24,true,false,false,0},{24,true,false,false,0},
    {24,true,false,false,0},{27,true,false,false,0},
    {24,true,false,false,0},{36,true,false,false,0},
    {31,true,false,false,0},{29,true,false,false,0},
    {24,true,false,false,0},{31,true,false,false,0},
    {29,true,false,false,0},{31,true,false,false,0},
    {36,true,false,false,0},{24,true,false,false,0},
    {36,true,false,false,0},{39,true,false,false,0},
  },
  {24,24,24,27,24,36,31,29,24,31,29,31,36,24,36,39},  // origNote working copy
  {24,24,24,27,24,36,31,29,24,31,29,31,36,24,36,39},  // rootNote permanent (key=C)
  0,16,false,120,0,0,1,0,0,0,0,0,0
};

// =====================================================================
// PATCH SAVE / LOAD  (EEPROM emulated in RP2040 flash)
// =====================================================================
#define NUM_SLOTS   4
#define SLOT_OVL_UNDO   0xFE   // ui.slotOverlaySlot / bmSlotOverlaySlot: UNDO banner
#define SLOT_OVL_NOUNDO 0xFD   //   "NOTHING TO UNDO"
#define EEPROM_SIZE 4096  // 3840 -> 4096: + LIVE session block at 3784 (whole session restored at power-on).
                          // 2752 -> 3840: + 1028-byte DRIFT REC full-detail block at 2752 (Ch2AutoHiSave).
                          //   Max for the RP2040 EEPROM emulation is 4096 (one flash sector).
                          // 2688 -> 2752: + 64-byte SESSION block at 2688 (drum + KEYS settings
                          //   remembered across power cycles — see SESSION below).
                          // 2112 -> 2688: + 4 x 140-byte KEYS slot blocks at 2112 (Keys.ino).
                          // 1064 -> 2112: room for FILTER_ADDR's move (it
                          // collided with BM_CUSTOM_ADDR) and the 4-bar DRIFT
                          // REC blocks (CH2AUTOX). Still inside the one 4KB
                          // flash sector the RP2040 EEPROM emulation reserves,
                          // and EEPROM.begin() keeps every existing byte where
                          // it was, so nothing saved before moves.
                          // History: was 1024 — bumped again to reserve 40 fresh bytes at
                          // the tail (addresses 1024-1063) for the CUSTOM drum
                          // pattern's own persisted slot. See BM_CUSTOM_ADDR in
                          // BeatMachine2.ino — placed right at the old 1024
                          // boundary since everything below 1024 is already
                          // claimed (SLOT/ACCENT/CH2/CH2_SLOT/CH2_EUC/MIX). RP2040
                          // EEPROM emulation reserves a full flash sector
                          // regardless of the size requested here, so this is free.
#define PATCH_VALID 0xAC   // magic byte — slot has valid data
// Whether acid was playing when this slot was saved, packed into the spare
// top bit of p.rrMode (rrMode only ever uses values 0-7, bits 0-2 — see
// constrain() in loadPatch()). Deliberately NOT a new struct field: Patch
// contains a uint16_t (tempo), so appending a field grows sizeof(Patch) by
// 2 bytes (alignment padding), not 1 — which cascades forward through the
// macro-computed ACCENT_ADDR/CH2_ADDR chain and lands CH2_ADDR exactly on
// BM_EEPROM_BASE (256). Confirmed by hand: PATCH_SIZE 60->62 pushes
// CH2_ADDR from 248 to 256. See the BmPatch comment below for the same
// class of collision already hit once and reverted — not repeating it here.
#define PATCH_PLAYING_BIT 0x08

struct Patch {
  uint8_t valid;
  uint8_t note[NUM_STEPS];
  uint8_t flags[NUM_STEPS];  // bit0=active, bit1=accent, bit2=glide
  uint8_t effect[NUM_STEPS];
  uint8_t key, scale, sound, octave, len; int8_t trans; uint8_t algo;
  uint16_t tempo;
  uint8_t kwMode, rrMode;  // rrMode (PAT> playback order) — reuses the byte formerly named swingAmt
};
#define PATCH_SIZE   ((int)sizeof(Patch))
#define SLOT_ADDR(s) ((s) * PATCH_SIZE)

// Accent envelope settings — stored in their own slot, just past the 4
// pattern slots, so they persist independently of pattern saves/loads.
#define ACCENT_VALID   0xAE   // magic byte — accent settings slot has valid data
#define ACCENT_ADDR    (NUM_SLOTS * PATCH_SIZE)
struct AccentSettings {
  uint8_t valid;
  int16_t envCutoff;  // 0-255
  int16_t envRes;     // 0-400
  int16_t decayDiv;   // 1-10
};
#define ACCENT_SETTINGS_SIZE ((int)sizeof(AccentSettings))

// Channel 2 tuning — own slot just past the accent settings, same reasoning:
// persists independently of pattern saves/loads and of accent tuning.
// Magic byte bumped 0xC2->0xC3: struct gained `sound`, so an old slot from
// before the multi-engine update is correctly treated as "no saved data"
// rather than being misread.
#define CH2_VALID   0xC3
#define CH2_ADDR    (ACCENT_ADDR + ACCENT_SETTINGS_SIZE)
struct Ch2Settings {
  uint8_t valid;
  int8_t  octave;       // -2..+2
  int16_t detuneCents;  // 0-50
  uint8_t wave;         // legacy — superseded by `sound`, kept so old field layout math stays obvious
  uint8_t sound;        // 0-7, selects ch2 synth engine — see CH2_SND_NAMES
  uint8_t amount;       // 0-255, generic live "character" knob (was the DCY-pot wave toggle)
};
#define CH2_SETTINGS_SIZE ((int)sizeof(Ch2Settings))

// CH2 settings v2 — EXTENDED blob, relocated to the tail of EEPROM.
// WHY RELOCATED: the original Ch2Settings at CH2_ADDR (248) ends at byte
// 256 — EXACTLY where BM_EEPROM_BASE starts the four drum patch slots.
// Zero headroom: growing the old struct in place would corrupt drum
// slot 1's valid byte. Drum slots span 256..399 (4 x 36), so this blob
// lives at 400 with 112 bytes of room. The legacy 248 blob is read ONCE
// as a migration source (see loadCh2Settings) and is otherwise dead
// space — do NOT reuse it for anything else.
#define CH2X_VALID  0xCC   // bumped 0xCB->0xCC: struct gained `playing` (play
                           // state on save). Confirmed by hand this doesn't
                           // change sizeof(Ch2SettingsX) — it lands in
                           // pre-existing tail alignment padding (still 78
                           // bytes) — but the byte there in OLD saves is
                           // whatever uninitialized padding happened to be
                           // in RAM at save time, not a safe false default,
                           // so old blobs must still be treated as invalid.
#define CH2X_ADDR   400
struct Ch2SettingsX {
  uint8_t  valid;        // CH2X_VALID
  int8_t   octave;       // -2..+2
  int16_t  detuneCents;  // 0-50
  uint8_t  sound;        // 0-7 engine (legacy `wave` dropped — superseded)
  uint8_t  amount;       // 0-255 per-engine character
  uint8_t  pitchMode;    // 0-7: OFF,INV,RNDH,CHRD,FOLW,PDL,ECH1,WALK
  uint8_t  decaySel;     // 0-7 index into CH2_ENVM
  uint16_t steps;        // ch2Steps[] bitmap, bit i = step i — the pattern
                         // itself now survives power cycles
  uint8_t  echoSel;      // reserved (round 2) — 0 = OFF
  uint8_t  verbSel;      // reserved (round 2) — 0 = OFF
  uint8_t  autoRec;         // REC: bit L set = lane L has a pot-motion recording
  int8_t   stepNote[16];    // NOTE per-step pitch: chord-tone interval, 127 = none
  uint8_t  autoVal[3][16];  // REC: recorded raw>>2 per lane (OCT/AMT/DCY) per step
  uint8_t  playing;         // driftPlaying at save time — lands in what was
                             // trailing alignment padding, confirmed by hand
                             // (struct stays 78 bytes). See CH2X_VALID bump.
};
#define CH2X_SETTINGS_SIZE ((int)sizeof(Ch2SettingsX))
static_assert(sizeof(Ch2SettingsX) == 78, "Ch2SettingsX size changed — recheck 400+size <= 512");
static_assert(CH2X_ADDR + sizeof(Ch2SettingsX) <= 512, "Ch2SettingsX overruns EEPROM");

bool     slotHasData[4]  = {false,false,false,false};
int8_t   lastLoadedSlot  = -1;   // -1 = none loaded this session
volatile bool saveCommit = false;
volatile uint32_t gSaveReqMs = 0;   // millis() of the last save request
// SAVE NOW (Dec 2026): pads 8+16 held 1 s, or a slot save. While playing,
// the flash write only happens on request (the automatic save while playing
// is gone: its ~50 ms freeze is the likely cause of the occasional squeak).
// loop1 commits at the next quiet moment in the acid line (max ~1.5 s wait).
volatile bool    gSaveNowReq = false;
volatile uint8_t gSaveMsg    = 0;    // 1 SAVING..., 2 SAVED (drawn by loop1 over any screen)
// DEFERRED FLASH COMMIT. EEPROM.put() only writes the RAM copy, and every
// load path (loadPatch / loadCh2Patch / bmLoadPatch / chain) reads that same
// RAM copy via EEPROM.get() — so a save is usable the instant it's made. The
// flash write itself (EEPROM.commit(), which freezes BOTH cores for tens of
// ms and drops out GP15) is held back by loop1() until every transport has
// been stopped for COMMIT_IDLE_MS. Power off while playing = saves made since
// the last stop are lost; the slot dots show those pending slots in orange.
#define COMMIT_IDLE_MS 600
volatile uint8_t gSlotPendingMask = 0;   // bit s = slot s saved to RAM, not yet in flash
volatile bool    gCommitDone      = false;  // core1 -> redraw slot dots after a commit
uint8_t  saveSlotPending = 255;
uint32_t saveSlotDownMs  = 0;
#define  SAVE_HOLD_MS 1000

// Per-slot DRIFT (channel 2) storage — same Ch2SettingsX layout as the
// single always-on CH2X blob above, but one copy per numbered slot (0-3),
// living well past everything else now that EEPROM_SIZE is 1024. This is
// what makes save/load "combined": acid (SLOT_ADDR), drums (BM_SLOT_ADDR,
// in BeatMachine2.ino) and DRIFT (here) all get their own region indexed
// by the same slot number, and saveAllToSlot()/loadAllFromSlot() below
// touch all three together regardless of which screen you triggered the
// save/load gesture from.
#define CH2_SLOT_VALID   CH2X_VALID
#define CH2_SLOT_BASE    512
#define CH2_SLOT_ADDR(s) (CH2_SLOT_BASE + (s) * (int)sizeof(Ch2SettingsX))
static_assert(CH2_SLOT_BASE + 4 * (int)sizeof(Ch2SettingsX) <= EEPROM_SIZE, "ch2 slot region overruns EEPROM");
bool     ch2SlotHasData[4] = {false,false,false,false};

// PATT — user-savable custom pattern slots for the DRIFT PATT page
// (S1..S8 tiles). Originally this was EUC, a fixed floor-euclidean fill
// E(k,16), k = tile+1 — good for E5-E8 (5-8 pulses/16), rarely useful for
// E1-E4 (1-4 pulses is a pretty narrow creative space). The fixed fills are
// gone entirely now: all 8 slots start BLANK, long-holding a tile SAVES
// whatever is currently painted into ch2Steps as that slot's pattern, and
// a plain tap LOADS it back (blank if nothing's been saved there yet).
// Lives in the unused gap between the CH2_SLOT region (ends 824) and
// MIX_ADDR (900) — see the address map above.
#define CH2_EUC_VALID 0xE1
#define CH2_EUC_ADDR  824
struct Ch2EucSlots {
  uint8_t  valid;
  uint8_t  savedMask;   // bit i set = slot i holds a saved custom pattern
  uint16_t steps[8];    // custom pattern per slot (bit i = step i), valid
                         // only where savedMask's matching bit is set
};
#define CH2_EUC_SLOTS_SIZE ((int)sizeof(Ch2EucSlots))
static_assert(CH2_EUC_ADDR + sizeof(Ch2EucSlots) <= 900, "Ch2EucSlots overruns MIX_ADDR");
uint8_t  ch2EucSavedMask       = 0;        // RAM mirror of Ch2EucSlots.savedMask
uint16_t ch2EucCustom[8]       = {0};      // RAM mirror of Ch2EucSlots.steps[]

// MIX SETTINGS — per-engine output trim (acid/DRIFT/drums), tuned via
// MIX EDIT (hold pads 15+16), same slot-independent persistence pattern
// as accent settings used to be: one global value, not per-numbered-slot.
// Bumped 0xC7 -> 0xC8: acid unity moved from 255 to MIX_UNITY (170), so a
// saved acidLevel of 255 now means +1.5x boost rather than "normal". Old
// saves would load as a blaring acid channel; a new magic byte makes them
// fail validation and fall back to the (now symmetric) defaults instead.
//
// Bumped 0xC8 -> 0xC9: acid unity moved BACK to the top of travel (255),
// attenuate-only — see MIX_UNITY_ACID. 0xC8 saves are CONVERTED on load
// (not discarded) so your acid level sounds the same after the update.
#define MIX_VALID     0xC9
#define MIX_VALID_C8  0xC8
#define MIX_ADDR   900
struct MixSettings {
  uint8_t valid;
  uint8_t acidLevel;
  uint8_t driftLevel;
  uint8_t drumLevel;
};
#define MIX_SETTINGS_SIZE ((int)sizeof(MixSettings))
// 6.4: KEYS and SFX levels. A separate block right after MixSettings (and at
// the END of LiveBlock), so the older blocks keep their exact layout.
#define MIXX_VALID 0xA8   // 0xA7 = 3-byte test block (no acidVol): reset to defaults
#define MIXX_ADDR  (MIX_ADDR + 4)
struct MixExtra {
  uint8_t valid;
  uint8_t keysLevel;
  uint8_t acidVol;
  uint8_t sfxLevel;
};
static_assert(sizeof(MixSettings) == 4, "MixSettings layout changed - MIXX_ADDR and LiveBlock depend on it");
static_assert(MIXX_ADDR + sizeof(MixExtra) <= 1024, "MixExtra overlaps BM_CUSTOM_ADDR (1024)");
static_assert(MIX_ADDR + sizeof(MixSettings) <= EEPROM_SIZE, "MixSettings overruns EEPROM");
static_assert(MIX_ADDR + sizeof(MixSettings) <= 1024, "MixSettings overlaps BM_CUSTOM_ADDR (1024)");
// Acid patches + accent + legacy ch2 block end EXACTLY at 256, where the drum
// slots start (BM_EEPROM_BASE) — zero headroom. Growing Patch breaks this.
static_assert(CH2_ADDR + CH2_SETTINGS_SIZE <= 256, "Acid patch/accent/ch2 region overruns the drum slots at 256");

// FILTER SETTINGS — the runtime filter params tuned via SETTINGS mode (hold
// pads 1+2+3). Lands in the fresh reserved bytes past MIX_ADDR. Magic byte so
// an un-initialised EEPROM (or an older build) falls back to the SEED defaults.
#define FILTER_VALID 0xF3
// MOVED 1024 -> 1064. 1024 is also BM_CUSTOM_ADDR (BeatMachine2.ino): the
// two structs overlapped, so saving SETTINGS wiped the drum CUSTOM pattern
// and saving CUSTOM wiped these filter values (each failed the other's
// magic byte and fell back to defaults). Filter settings were the one to
// move: three tuning values, re-set once from SETTINGS mode.
#define FILTER_ADDR  1064
struct FilterSettings {
  uint8_t valid;
  int16_t envCut;    // gEnvCutNorm  (0-255)
  int16_t decayDiv;  // gEnvDecayDiv (2-20)
  int16_t cutMax;    // gHpCutMax  (110-190; was slopeB pre-0xF3)
  uint8_t envMode;   // ACID_ENV_CLEAN_TAG = CLEAN, anything else (incl. old saves) = CLASSIC
  uint8_t synthSwing;// 0xD0 | 0..2 (anything else, incl. old saves = OFF)
  uint8_t modeBits;  // 0xE0 | drive(b0) | sweepOff(b1) | accentLvl(b2-3); else defaults
  uint8_t syncSel;   // V6 board: 0xB0 | SYNC_SEL_* (anything else, incl. old saves = OFF).
                     // Sits in what was the struct's padding byte: size is unchanged.
};
static_assert(sizeof(FilterSettings) == 12, "FilterSettings changed size — LiveBlock/UndoSnap layout would move");
static_assert(FILTER_ADDR + sizeof(FilterSettings) <= EEPROM_SIZE, "FilterSettings overruns EEPROM");
static_assert(FILTER_ADDR + sizeof(FilterSettings) <= 1088, "FilterSettings overlaps the DRIFT REC blocks (CH2AUTOX_BASE)");
static_assert(FILTER_ADDR >= 1024 + 40, "FilterSettings overlaps BM_CUSTOM_ADDR's reserved 40 bytes");

// DRIFT REC, 4-bar extension. Ch2SettingsX keeps its 16-step autoVal (bar 1)
// so old saves and old firmware still read sensibly; this block carries the
// full recording + its length. Index 0 = the always-on blob (CH2X_ADDR),
// 1-4 = numbered slots. Written/read alongside its Ch2SettingsX every time.
#define CH2AUTOX_VALID  0xA4
#define CH2AUTOX_BASE   1088
// (struct Ch2AutoX and CH2_AUTO_LEN live near the top of the file — see there)
#define CH2AUTOX_ADDR(i) (CH2AUTOX_BASE + (i) * (int)sizeof(Ch2AutoX))
static_assert(CH2AUTOX_BASE >= FILTER_ADDR + (int)sizeof(FilterSettings), "CH2AUTOX overlaps FilterSettings");
static_assert(CH2AUTOX_ADDR(5) <= EEPROM_SIZE, "CH2AUTOX blocks overrun EEPROM");

// =====================================================================
// UI / MENU
// =====================================================================
enum FuncSel {
  FUNC_NONE=-1,
  FUNC_KEY=0, FUNC_PAT, FUNC_SOUND, FUNC_WALK, FUNC_FX, FUNC_TEMPO, FUNC_PLEN, FUNC_PATMODE
};

const char* SNAMES[] = {
  "SAW+LPF","SQUARE+LPF","SUPERSAW+LPF","NOISE+LPF",
  "SAW+COMB","SQUARE+COMB","SINE+COMB","NOISE+COMB",
  "PULSE LFO","MULTI SQUARE","WAVESHAPE"
};

// Indices 8-11 are legacy entries unreachable from the UI
// Step FX v2 (Dec 2026). Same numbers as before, so saved patterns keep
// their FX on the same steps (4-7 were the chord steps, now Flip/Dive/
// Chance/Rnd Note).
const char* FXNAMES[] = {
  "None","Oct Up","Ratchet x2","Ratchet x3",
  "Flip","Dive","Chance","Rnd Note",
  "Compressor","Overdrive","Sine Modulate","Bit Crush"
};
const char* FXSHORT[8] = {"","OCT","RT2","RT3","FLIP","DIVE","50%","RND"};   // step grid labels

const char* NNAMES[]    = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
const char* SCNAMES[]   = {"CHROMATIC","MAJOR","MINOR","PENTATONIC","BLUES"};
const char* FUNCNAMES[] = {"MODE","RIFF","SOUND","WALK","FX","TEMPO","PLEN","PAT>"};

// =====================================================================
// KEY WALK
// =====================================================================
// v2. Every mode is locked to the PATTERN START and counted in bars of 16
// steps: the walk arms on the next pattern start after you select it (or
// after PLAY), and changes only ever happen at a pattern start — never in
// the middle of the riff (v1 counted 32 steps from the moment you picked
// it, so changes landed wherever that happened to be). The walk's pitch
// offset lives in kwOffset, NOT seq.trans, so saving mid-walk can't bake a
// transposed key into the pattern.
// kwMode: 0=OFF
//   1=BNCE  home 2 bars -> +2 2 bars
//   2=PROG  minor i -> VI -> VII -> i, 2 bars each (0, -4, -2, 0)
//   3=TURN  3 bars home, bar 4 up a 4th (turnaround)
//   4=LIFT  3 bars home, bar 4 up an octave with accents, slides back down
//   5=ROTA  3 bars home, bar 4 plays the riff starting 4 steps later
//   6=MUTA  notes nudge a scale step (or an octave) each pass for 3 bars,
//           bar 4 plays the original — non-destructive, nothing stored
//   7=RND   every other 2 bars: random +4th / -5th / -2 / +m3, then home
// Saved patches from v1 (no 0x80 marker on kwMode) map: 4TH->TURN,
// OCTWAVE->LIFT, 5TH/MIN3RD/VAMP3->PROG, BOUNCE->BNCE, RND->RND.
uint8_t  kwMode      = 0;
bool     kwForceAccent = false;  // OCTWAVE: force accent on the octave-hit step
bool     kwForceGlide  = false;  // LIFT: slide back down into bar 1
int8_t   kwOffset    = 0;      // semitones the walk adds to acid (and DRIFT's tonic)
uint16_t kwClock     = 0;      // steps since bar 0 (counted only once armed)
bool     kwArmed     = false;  // waiting for the next pattern start to begin bar 0
uint16_t kwLastBar   = 0xFFFF;
uint8_t  kwRot       = 0;      // ROTA: play-index rotation this bar
bool     kwMutLive   = false;  // MUTA: mutations audible this bar
int8_t   kwMut[16]   = {0};    // MUTA: per-step offset, ±1..2 scale degrees, or 12 = octave up
int8_t   kwRndDest   = 0;      // RND: destination for the current away-phase
uint8_t  gStepNote   = 0;      // note the current step actually played (ratchets reuse it)
bool     gStepAcc    = false;  // its accent (ratchets repeat it)
uint8_t  gDiveNote   = 0;      // DIVE: the note the step dives down to
static inline int acidTrans() { return (int)seq.trans + (int)kwOffset; }
void kwResync() {
  kwArmed = false; kwClock = 0; kwLastBar = 0xFFFF;
  kwOffset = 0; kwRot = 0; kwMutLive = false; kwRndDest = 0;
  for (uint8_t i = 0; i < 16; i++) kwMut[i] = 0;
  kwForceAccent = false; kwForceGlide = false;
}

const char* KWNAMES[] = {
  "OFF","BOUNCE","PROG","TURN",
  "LIFT","ROTATE","MUTATE","RANDOM"
};

// Value strip tile labels (max 5 chars)
const char* VSTRIP_KEY[8] = {"C","D","Eb","F","G","Ab","Bb","B"};   // (KEY page retired; kept for reference)
const char* VSTRIP_PAT[8] = {"OFF","ROLL","TALK","FUNK","MINI","JUMP","RAVE","POLY"};   // pad 1 = OFF (DARK removed Dec 2026)
const char* VSTRIP_OCT[8] = {"CHROM","MAJ","MIN","PENT","BLUES","OCT0","OCT1","OCT2"};
const char* VSTRIP_SND[8] = {"SAW","SYNC","SSAW","PWM","CSAW","FM","CZ","SUBSQ"};   // Dec 2026: SYNC, FM, CZ replace SQR, CSQR, CSIN (same sound numbers 1, 5, 6)
const char* VSTRIP_WLK[8] = {"OFF","BNCE","PROG","TURN","LIFT","ROTA","MUTA","RND"};
const char* VSTRIP_FX[8]  = {"NONE","OCT+","RTRG","STUT","MSTP","mSTP","D7ST","DMST"};
const char* VSTRIP_PLN[8] = {"1","2","3","4","6","8","12","16"};
const char* VSTRIP_PMD[8] = {"FWD","CW","ALT","REV","SKIP2","SKIP3","PING","RND"};

const uint16_t TEMPO_PRESETS[8] = {100,110,120,128,133,138,145,160};
const char*    VSTRIP_BPM[8]    = {"100","110","120","128","133","138","145","160"};

// =====================================================================
// SCALES
// =====================================================================
const uint8_t SCALE_CHROMATIC[] = {0,1,2,3,4,5,6,7,8,9,10,11};
const uint8_t SCALE_MAJOR[]     = {0,2,4,5,7,9,11};
const uint8_t SCALE_MINOR[]     = {0,2,3,5,7,8,10};
const uint8_t SCALE_PENTA[]     = {0,2,4,7,9};
const uint8_t SCALE_BLUES[]     = {0,3,5,6,7,10};

const uint8_t* SCALES[]    = {SCALE_CHROMATIC,SCALE_MAJOR,SCALE_MINOR,SCALE_PENTA,SCALE_BLUES};
const uint8_t  SCALE_LENS[]= {12,7,7,5,6};
#define SCALE_OCTS 3

uint8_t scalePosCount() { return SCALE_LENS[seq.scale] * SCALE_OCTS; }

// scaleNote(stepIdx): maps origNote through current scale using chromatic degree-index mapping.
// origNote is never mutated — switching back to CHROM restores the exact original pitch.
uint8_t scaleNote(uint8_t stepIdx) {
  uint8_t raw = seq.origNote[constrain((int)stepIdx, 0, NUM_STEPS-1)];
  if (seq.scale == 0) return constrain((int)raw, 0, 59);

  int base = (int)seq.key + (int)seq.octave * 12;
  int rel  = (int)raw - base;
  int reg  = rel / 12;
  int pc   = rel % 12;
  if (pc < 0) { pc += 12; reg--; }
  reg = constrain(reg, 0, 2);

  uint8_t to_len = SCALE_LENS[seq.scale];
  uint8_t mapped = (uint8_t)(((uint16_t)pc * to_len + 6) / 12);
  if (mapped >= to_len) mapped = to_len - 1;

  int result = (int)seq.key + (int)SCALES[seq.scale][mapped]
               + reg * 12 + (int)seq.octave * 12;
  return (uint8_t)constrain(result, 0, 59);
}

// Convert scale position index to absolute semitone
uint8_t scalePosToAbs(uint8_t pos) {
  uint8_t len = SCALE_LENS[seq.scale];
  uint8_t oct = pos / len;
  uint8_t deg = pos % len;
  int n = (int)seq.key + (int)SCALES[seq.scale][deg] + (int)oct*12 + (int)seq.octave*12;
  return (uint8_t)constrain(n, 0, 59);
}

// Snap cache: rawNote (0-59) → nearest scale position index (for CUT-pot note editor)
uint8_t snapCache[60];
bool    snapCacheDirty = true;

void rebuildSnapCache() {
  uint8_t total = scalePosCount();
  for (uint8_t n = 0; n < 60; n++) {
    uint8_t best = 0; int bestDist = 9999;
    for (uint8_t p = 0; p < total; p++) {
      int d = abs((int)scalePosToAbs(p) - (int)n);
      if (d < bestDist) { bestDist = d; best = p; }
    }
    snapCache[n] = best;
  }
  snapCacheDirty = false;
}

uint8_t snapToScale(uint8_t rawNote) {
  if (snapCacheDirty) rebuildSnapCache();
  return snapCache[constrain((int)rawNote, 0, 59)];
}

// Snap absolute semitone to nearest note in current scale
uint8_t snapAbsToScale(uint8_t absNote) {
  uint8_t total = scalePosCount();
  uint8_t bestNote = absNote; int bestDist = 9999;
  for (uint8_t p = 0; p < total; p++) {
    uint8_t candidate = scalePosToAbs(p);
    int d = abs((int)candidate - (int)absNote);
    if (d < bestDist) { bestDist = d; bestNote = candidate; }
  }
  return bestNote;
}

// =====================================================================
// UI STATE
// =====================================================================
struct UI {
  uint8_t  editStep;
  bool     dirty;
  bool     fullDirty;
  bool     editDirty;
  bool     funcDirty;
  bool     cellsDirty;
  bool     barDirty;
  bool     valDirty;
  bool     infoDirty;
  uint8_t  cellIdx;
  uint32_t lastMs;
  // Save/load overlay
  bool     slotOverlay;       // true = show save/load banner
  uint8_t  slotOverlaySlot;   // slot number 0-3
  bool     slotOverlaySave;   // true=save, false=load
  bool     slotOverlayEmpty;  // true=load of empty slot  (slotOverlaySlot = SLOT_OVL_UNDO / _NOUNDO: UNDO banner)
  bool     slotOverlayCleared;// true=show "ACID SLOTS CLEARED" banner (core1-rendered)
  uint32_t slotOverlayMs;     // millis() when overlay was triggered
  uint8_t  slotProgress;      // 0-100, fill % during hold-to-save
  bool     slotProgressShow;  // true = show progress bar (holding)
};
UI ui = {0,true,true,false,false,false,false,false,false,0,0,
         false,0,false,false,false,0,0,false};

// Preset tables (and pre-v6 saves) mark a glide on the step being glided
// INTO. The slide engine uses 303 semantics — the flag sits on the step
// that slides OUT — because that's the only way to know, at the moment a
// note starts, whether to hold its gate (the next step can be random in
// PAT> RND mode, so "look ahead" isn't possible). Shift each flag back one
// step inside the pattern length so every slide lands where it always did.
void presetSlidesToSlideOut(const uint8_t* slideIn, uint8_t len) {
  if (len == 0 || len > NUM_STEPS) len = NUM_STEPS;
  for (uint8_t i = 0; i < len; i++) {
    if (slideIn[i]) seq.steps[(i == 0) ? (len - 1) : (i - 1)].glide = true;
  }
}

// ─── RIFF OFF (Dec 2026) ───────────────────────────────────────────────
// The first riff you pick copies the acid pattern here. More riffs after it
// keep that copy, so OFF always goes back to what you had BEFORE the first
// riff. Only the pattern fields loadPreset() writes are kept (notes, step
// flags, length, key) — tempo, sound, WALK, PAT> are not touched by a riff,
// so they stay as they are now. Any other acid load (slot, chain, Acid
// Walks, RESET ALL, UNDO, power-on) makes the copy invalid: you are not
// "in a riff" any more, and the tile goes back to OFF. RAM only.
struct RiffBackup {
  Step    steps[NUM_STEPS];
  uint8_t origNote[NUM_STEPS];
  uint8_t rootNote[NUM_STEPS];
  uint8_t len;
  uint8_t key;
};
static RiffBackup gRiffBack;
static bool       gRiffBackValid = false;

void riffForget() { gRiffBackValid = false; curPreset = 0; }

void loadPreset(uint8_t idx) {
  if (idx >= NUM_PRESETS) return;
  if (!gRiffBackValid) {                       // first riff: keep the pattern for OFF
    memcpy(gRiffBack.steps,    seq.steps,    sizeof gRiffBack.steps);
    memcpy(gRiffBack.origNote, seq.origNote, sizeof gRiffBack.origNote);
    memcpy(gRiffBack.rootNote, seq.rootNote, sizeof gRiffBack.rootNote);
    gRiffBack.len = seq.len;
    gRiffBack.key = seq.key;
    gRiffBackValid = true;
  }
  curPreset = idx + 1;
  const RiffPattern& p = PRESETS[idx];
  seq.key = 0;  // presets stored in key=C; reset key so rootNote == origNote
  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    const uint8_t f = p.flags[i];
    seq.steps[i].note     = p.note[i];
    seq.rootNote[i]       = p.note[i];   // permanent C-relative store
    seq.origNote[i]       = p.note[i];   // working copy (same as root since key=C)
    seq.steps[i].active   = f & 1;
    seq.steps[i].accent   = (f >> 1) & 1;
    seq.steps[i].glide    = (f >> 2) & 1;  // already slide-OUT — no conversion
    seq.steps[i].slideLen = (f >> 3) & 3;
    seq.steps[i].cond   = (f >> 5) & 3;
    seq.steps[i].effect   = p.effect[i];
  }
  seq.len = 16;
  ui.dirty=true; ui.fullDirty=true; ui.cellsDirty=true; ui.cellIdx=0; ui.infoDirty=true;
}

// RIFF pad 1. Returns true if it changed the pattern.
bool riffOff() {
  if (!gRiffBackValid) { curPreset = 0; ui.dirty = true; return false; }
  memcpy(seq.steps,    gRiffBack.steps,    sizeof seq.steps);
  memcpy(seq.origNote, gRiffBack.origNote, sizeof seq.origNote);
  memcpy(seq.rootNote, gRiffBack.rootNote, sizeof seq.rootNote);
  seq.key = gRiffBack.key;
  seq.len = (gRiffBack.len >= 1 && gRiffBack.len <= NUM_STEPS) ? gRiffBack.len : NUM_STEPS;
  if (seq.cur >= seq.len) seq.cur = 0;
  riffForget();
  snapCacheDirty = true;
  ui.dirty=true; ui.fullDirty=true; ui.cellsDirty=true; ui.cellIdx=0; ui.infoDirty=true;
  return true;
}

// EASTER EGG: load one of the 8 Acid Walks patterns (same layout as loadPreset)
void loadWalk(uint8_t idx) {
  if (idx >= NUM_WALKS) return;
  riffForget();
  curWalk = idx;
  const PresetPattern& p = WALK_PATTERNS[idx];
  seq.key = 0;
  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    seq.steps[i].note   = p.note[i];
    seq.rootNote[i]     = p.note[i];
    seq.origNote[i]     = p.note[i];
    seq.steps[i].active = p.flags[i] & 1;
    seq.steps[i].accent = (p.flags[i] >> 1) & 1;
    seq.steps[i].glide  = false;
    seq.steps[i].slideLen = 0;
    seq.steps[i].cond   = 0;
    seq.steps[i].effect = p.effect[i];
  }
  presetSlidesToSlideOut(p.glide, WALK_LENS[idx]);
  seq.len = WALK_LENS[idx];
  if (seq.cur >= seq.len) seq.cur = 0;
  seq.tempo    = WALK_TEMPOS[idx];
  seq.interval = bpm2us(seq.tempo);
  seq.sound    = WALK_SOUNDS[idx];
  noInterrupts();
  gSound     = seq.sound;
  gAcidFiltReset = true;   // filter memory cleared at the next note start (no mid-note click)
  interrupts();
  ui.dirty=true; ui.fullDirty=true; ui.cellsDirty=true; ui.cellIdx=0; ui.infoDirty=true; ui.valDirty=true; ui.barDirty=true;
}

// =====================================================================
// BUTTON STATE
// =====================================================================
#define DB        20
#define LG       500    // long-press threshold (ms)
#define RPT_DELAY 300
#define RPT_RATE   80

bool     pState[16]={false}, pLast[16]={false}, pLong[16]={false};
uint32_t pDeb[16]={0}, pDown[16]={0};
uint8_t  pCycle[16]={0};
bool     pNoteEdit[16]={false};
uint8_t  pStepEdit[16]={0};      // 1 = hold+RES slide edit engaged, 2 = hold+DCY bar-condition edit
bool     pHoldArmed[16]={false}; // held past LG with no edit: release toggles accent
int16_t  pResSnap[16], pDcySnap[16];  // RES/DCY (live) at the moment the pad went down
bool     gStepHoldLock = false;  // a step is being held: acid pots edit the step, not the voice
#define  STEP_EDIT_DELTA 48      // pot travel (of 1023) that engages a hold+RES/DCY edit
uint8_t  pLastPotStep[16]={255};
bool     pChord[16]={false};

bool     funcMode = false;
FuncSel  funcSel  = FUNC_NONE;

uint32_t tapLastMs = 0;
uint8_t  tapCount  = 0;
uint32_t tapSumMs  = 0;
#define  TAP_TIMEOUT 2000

bool    fxAssignMode  = false;
bool    fxAssignHasFx = false;
bool    fxAssignFresh = false;
uint8_t fxAssignFx    = 0;

// PATMODE: 0=fwd 1=fwd1-8 2=fwd9-16 3=rev 4=rev1-8 5=rev9-16 6=pingpong 7=random
uint8_t rrMode    = 0;
bool    rrPingFwd = true;   // (no longer used by PAT> — kept for old references)
// PAT> position (Dec 2026). PAT> order is now a pure function of how many
// steps have played since the pattern (re)started, so every mode starts on
// its own first step on beat 1 and stays locked to the bar. It used to walk
// from wherever seq.cur was, starting from seq.cur = len-1: REV began on
// step 15, SKIP3 on step 3, PING on 15 going down, CW on 7 going down — the
// riff sat 1-3 steps off the drums, and swing then pushed the wrong 16ths.
uint32_t gPatPos       = 0;      // steps since the pattern restarted (next to play)
bool     gPatLoopStart = false;  // the step just chosen is the first of a cycle

bool     syncIn=false, syncOk=false;
bool     syncMode=false;     // true = sync active (either direction).
                              //  V5 board:   chosen at power-on (hold pad 14);
                              //              GP2 then carries sync, not audio.
                              //  V6 board: the SYNC setting on the SETTINGS
                              //              page (1+9, pads 14/15/16); GP8 is
                              //              its own pin, audio is untouched.
bool     syncOutMode=false;  // direction, valid only when syncMode is true:
                              // false = SYNC IN (listens for an external
                              // clock). true = SYNC OUT (one gate every
                              // SYNC_STEPS_PER_PULSE steps from our tempo).
// V6 board SYNC setting: 0 = OFF, 1 = IN, 2 = OUT. Saved with the SETTINGS page
// (FilterSettings.syncSel) and in the session block. Applied to the pin
// only by applySync() — never by filterApply(), so UNDO and slot loads
// can't change the sync pin under you.
#define SYNC_SEL_OFF 0
#define SYNC_SEL_IN  1
#define SYNC_SEL_OUT 2
uint8_t  gSyncSel = SYNC_SEL_OFF;
void syncPulseISR();
// ── SYNC CLOCK MODEL: DIRECT ──────────────────────────────────────────
// Matches the rest of the synth ecosystem (Freaq / Bass_Synth / Medusa):
// SYNC OUT emits one clean digital gate per step (digitalWrite HIGH, pulled
// LOW after a fixed width); SYNC IN advances the sequencer directly, one step
// per incoming pulse — no tempo measurement, no PPQN-per-quarter math.
//
// The previous model was PWM/PPQN-based: it drove GP2 with analogWrite() as a
// pulse *train* and derived tempo by measuring pulse intervals. At a low pulse
// rate the audio-rate PWM carrier reads as a steady DC-ish voltage, not a gate
// (the "constant output, not a pulse" symptom), and the tempo-derivation never
// lined up with per-step-clocked gear. Both are replaced below.
#define  SYNC_STEPS_PER_PULSE  4    // Sequencer 16th-note steps per sync pulse.
                                     // Your gear clocks 1 pulse per BEAT and acid
                                     // sequences 16ths (4 per beat), so 1 pulse =
                                     // 4 steps: SYNC IN subdivides each pulse into
                                     // 4 evenly-timed steps at the measured tempo;
                                     // SYNC OUT emits 1 gate every 4 steps. Set 1
                                     // for a per-16th-step clock, 2 for per-8th.
#define  SYNC_OUT_PULSE_MS     15   // SYNC OUT: gate width per step, in ms. GP2
                                     // goes HIGH on each step and is pulled LOW
                                     // this long after — a genuine digital gate
                                     // (digitalWrite), same as every synth here.
uint32_t syncOutPulseOffMs = 0;      // millis() at which to pull the sync-out gate
                                     // low; 0 = idle (line held low).
uint8_t  syncOutStepCtr    = 0;      // steps since the last sync-out gate — emits
                                     // one gate every SYNC_STEPS_PER_PULSE steps.

// ── DRIFT OUTPUT ──────────────────────────────────────────────────────
// Settled behavior: ACID lives on GP15 (this file's updateAudio()), alone,
// always. DRIFT, KEYS and drums live on GP2 (BeatMachine2.ino's
// bmFillDrumBufferTo()), additively summed there. GP15 (through 10K) and GP2
// (through 1K + the level pot) meet at the analog mix node on the PCB.
// The level pot is a variable resistor in the GP2 path only: it sets how
// loud the GP2 group is, from about equal to acid (pot at max) to louder
// than acid (pot at min). It never mutes GP2 and never changes acid.
// For a real per-engine balance use MIX EDIT (15+16): CUT = acid,
// RES = DRIFT, DCY = drums — those trims CAN take drums/DRIFT below acid.
// Pads 11+12 swap ch2SynthMode, which decides which engine the pad/pot
// SURFACE currently edits — it has no bearing on which is audible.
//
// (An earlier attempt summed DRIFT digitally into GP15 at a fixed ratio;
// it was moved back to GP2 so DRIFT is in the GP2 group with drums/KEYS.)

// CHANNEL 2 "DRIFT" (second synth voice) — RUNTIME-selected: hold pads
// 11+12 (the SYNTH chord; 9+10 is drums). The old pad-11-at-boot
// selection is gone.
// ch2SynthMode means "DRIFT is the current EDIT FOCUS" — which screen is
// showing, which pads/pots are wired to which engine's parameters. It does
// NOT mean "DRIFT is audible" — that's acid's/DRIFT's own play flags
// (below) plus the physical mix pot, entirely independent of which one
// ch2SynthMode currently points at. Toggling it swaps which of
// acidPlaying/driftPlaying the pads-1+2 chord controls, but leaves the
// OTHER one's play state (and audibility) completely untouched.
volatile bool ch2SynthMode = false;  // RUNTIME edit-focus selection
                                     // (volatile: core 0 flips it
                                     // mid-session, core 1's fill loop
                                     // reads it too). No longer a boot-time
                                     // flag — selected by the 11+12
                                     // SYNTH chord.

// seqIsRunningForDisplay(): "is the shared step position walking" from
// the perspective of the playhead cursor and DRIFT's live-play gestures
// (KBRD transpose, quantized note-record) — a UI-display question, about
// whichever engine's screen is currently showing (ch2SynthMode), NOT about
// audio mixing (that's the physical mix pot's job, independent of this
// flag). NOT the same question as seq.running, which also has to account
// for drums (bmPlaying) and BOTH engines regardless of which is on screen.
// Whichever of acid/DRIFT is currently the edit focus (ch2SynthMode) is
// the one whose own play flag answers this — the other one's flag may
// still be true (and audible, if the pot includes its output) but isn't
// what's walking the cursor on the screen you're looking at right now.
bool seqIsRunningForDisplay() {
  return ch2SynthMode ? driftPlaying : acidPlaying;
}

bool     ch2EditMode    = false;  // viewing/editing channel 2: pads toggle ch2Steps[],
                                    // CUT/RES/DCY live-control octave/detune/amount
bool     layerArmed     = false;  // pads 9+10 landed; waiting out LAYER_HOLD_MS
uint32_t layerArmMs = 0;
#define  LAYER_HOLD_MS 500        // short hold before 9+10 (DRUMS) or 11+12
                                  // (synth screens) fires
// SYNTH chord (pads 11+12, 6.3 remap — was 9+10+11). Its own pair, so it
// no longer has to share pads 9/10 with DRUMS, and nothing waits for a
// third pad. Same short hold as the layer chord.
#define SYNTH_PAD_A 10            // pad 11
#define SYNTH_PAD_B 11            // pad 12
bool     synthArmed     = false;  // pads 11+12 landed; waiting out LAYER_HOLD_MS
uint32_t synthArmMs     = 0;
// Same pads on the DRUM screen: 11+12 held = back to the synth screen
// (armed by BeatMachine2.ino's pad scan, fired in updateControl()).
bool     drumSynthArmed = false;
uint32_t drumSynthArmMs = 0;

// LAYER chord (pads 9+10): DRUMS screen, and back. Called from both this
// file's and BeatMachine2.ino's pad scans (one translation unit) so either
// screen fires it the same way. doModeSwitch() just toggles bmMode; entering
// or leaving is never refused (drums additively share GP2 with DRIFT, never
// displacing it, and don't touch acid on GP15 at all).
void fireLayerChord() {
  doModeSwitch();   // sets its own dirty flags / FIFO redraw
}
// SYNTH chord (pads 11+12): synth screens ACID -> DRIFT -> KEYS -> SFX -> ACID.
// Swaps which engine is the EDIT FOCUS (ch2SynthMode) — which one the pad/pot
// surface controls. It does NOT change which engines are audible, and does
// not touch any play/stop state (acidPlaying / driftPlaying). KEYS -> SFX is
// handled inside kyUpdateControl() (Keys.ino), with the same pads.
void fireSynthChord() {
  // Both pads were chord fuel: eat their releases and clear any residue
  // (a note-edit or hold-arm the first pad may have opened on its own).
  for (uint8_t k = SYNTH_PAD_A; k <= SYNTH_PAD_B; k++) {
    pChord[k] = true; pCycle[k] = 0; pNoteEdit[k] = false; pLastPotStep[k] = 255;
    pHoldArmed[k] = false; pStepEdit[k] = 0;
  }
  if (!ch2SynthMode) {
    // ACID -> DRIFT. GP2 is already running from boot (see setup()), so
    // this only changes which engine the pads/pots control.
    ch2SynthMode = true;
    ch2EditMode  = true;
  } else {
    // DRIFT -> KEYS: persist DRIFT, hand the surface to the KEYS screen.
    if (ch2EditMode) saveCh2Settings();
    ch2SynthMode = false;
    ch2EditMode  = false;
    kyEnter();     // takes the pads/pots/screen; pushes its own redraw (4)
    return;
  }
  ui.dirty=true; ui.fullDirty=true; ui.barDirty=true; ui.infoDirty=true;
}
// Sound-engine selection lives on the CH2 FUNC page (SND, slot 1) while
// ch2EditMode is on — ch1's FUNC_SOUND is ch1's in every mode (the old
// ch2SynthMode hijack of FUNC+11 is gone). CH2 EDIT itself (this
// hold-chord) stays a plain STEP-only toggle for ch2Steps[], and yields
// to funcMode so the two don't fight over the same pads (see the
// ch2EditMode press/release branches).
bool     ch2Steps[NUM_STEPS]  = {false}; // on/off per step — the rhythmic pulse layer
// NOTE: per-step pitch for DRIFT, recorded live. Value is a CHORD-TONE
// INTERVAL INDEX (0..CH2_KB_KEYS-1 — ROOT/3RD/5TH/OCT/2ND/4TH/7TH/-OCT,
// see ch2KbIntervalSemis), so a recorded step tracks key AND chord
// changes, not a fixed pitch. Sentinel 127 = "no recorded note, follow
// the PITCH mode" (the default for every step, so existing patterns and
// ARP/WALK are unchanged). Tapping a NOTE key plays it immediately AND,
// if the sequencer is running, records it onto the step under the
// playhead — so playing a few notes builds a loop that repeats on its
// own from then on.
#define CH2_STEP_NONE 127
int8_t   ch2StepNote[NUM_STEPS] = { CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,
                             CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,
                             CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,
                             CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE,CH2_STEP_NONE };
// DRIFT is hard-locked to exactly 16 steps by TWO things: the 16 physical
// pads map 1:1 to steps (see the ch2Steps toggle in the pad handlers), and
// ch2Steps is persisted as a uint16_t bitmap (Ch2SettingsX.steps). Bumping
// NUM_STEPS above 16 would silently drop high steps on save and leave them
// unreachable from the pads; below 16 would leave pads pointing past the
// arrays. Widening DRIFT needs a pad remap AND a wider save format — until
// then this assert turns "someday" memory/data corruption into a build error.
static_assert(NUM_STEPS == 16, "DRIFT step count is locked to 16: 16 pads map 1:1 to steps and ch2Steps saves as a uint16_t bitmap.");
#define CH2_KB_KEYS   8           // top-row pads = 8 chord-tone intervals
int16_t  ch2KbNoteOverride = -1;  // >=0: a live NOTE press, exact note for the
                                  // next triggerCh2Pulse; -1 = normal (core0 only)
int8_t   ch2Octave      = -1;     // -2..+2 octaves relative to channel 1's root key, via CUT pot (live)
uint16_t ch2EnvMLive = 0;         // live per-sample decay multiplier from pot 3
                                  // (0 = not yet set; triggerCh2Pulse falls back)
uint16_t ch2DcyDisplay = 512;     // raw DCY pot (0-1023) for the DRIFT bar fill
uint16_t ch2OctDisplay = 512;     // raw OCT pot (0-1023) — bar tracks the VALUE
uint16_t ch2AmtDisplay = 512;     // raw AMT pot (0-1023)   driving the sound, so
                                  // recorded automation animates the bar and a
                                  // turned-but-recorded pot does NOT move it
int16_t  ch2DetuneCents = 18;     // 0-30 cents, LIVE on RES pot for DTSQR/UNISN only — was the
                                    // this; UNISN uses it to space its second voice off the first
uint8_t  ch2Wave         = 0;     // legacy 0/1 sub-sine/detuned-square toggle — superseded by ch2Sound,
                                    // kept only so old boards mid-flash-update don't reference a removed symbol
uint8_t  ch2Sound        = 0;     // 0-7 — selected synth engine, see CH2_SND_NAMES, chosen on the SOUND page
uint8_t  ch2Amount       = 128;   // 0-255, generic live "character" knob via DCY pot (live) — meaning is
                                    // per-engine: FM index, fold drive, ring wet/dry, PWM duty, click length...
#define  CH2_NUM_SOUNDS 16
const char* CH2_SND_NAMES[CH2_NUM_SOUNDS] = {
  "SUBSIN", "DTSQR", "FMBEL", "RINGM", "CLICK", "FOLDR", "PWM", "UNISN",
  "SAW", "SUBDIV", "PLUK", "VOWEL", "ARPG", "GONG", "WOBBLE", "GATE"
};
// CH2_SND_NAMES index reference:
//   0 SUBSIN — sub sine; ch2Amount blends in an octave-up sine (0 = pure
//              sub, max = 50/50 sub+shimmer — the sub stays the foundation)
//   1 DTSQR  — TWO detuned squares (root + ch2DetuneCents via ratio, same
//              scheme as UNISN) summed — real beating/width at any pitch
//   2 FMBEL  — 2-op FM bell/cowbell, ch2Amount = mod index (brightness)
//   3 RINGM  — ring-mod clang (inharmonic carrier x modulator), ch2Amount = wet/dry
//   4 CLICK  — sub sine + short noise-burst attack transient, ch2Amount = burst length/level
//   5 FOLDR  — wavefolded sine, ch2Amount = fold drive
//   6 PWM    — square with ENVELOPE-SWEPT duty: ch2Amount sets the base
//              width, each pulse opens ~25% wider on attack and narrows
//              into the tail — movement per hit, not a static hollow
//   7 UNISN  — two detuned sines summed (thicker sub/pad), uses ch2DetuneCents for spread
//  ── SND2 (pad 2) ──
//   8 SAW    — naive ramp; ch2Amount blends in a second detuned ramp
//              (supersaw-lite width), same trick as DTSQR/UNISN
//   9 SUBDIV — TRUE sub-octave square (divide-by-2 flip-flop) as the
//              FOUNDATION; ch2Amount stacks the root square on top
//              (octaver pedal), 0 = pure sub — never a bare sine
//  10 PLUK   — Karplus-Strong plucked string (replaced NOIZ): tuned
//              delay-line physical model, natural string decay; ch2Amount
//              (TONE) = pluck brightness, soft thumb -> hard pick
//  11 VOWEL  — fixed-ratio formant stack (root + 2 partials), ch2Amount
//              crossfades "ah"-ish -> "ee"-ish ratios
//  12 ARPG   — internal chiptune arpeggio (root/+7st/+12st cycling on its
//              own phase accumulator), ch2Amount sets the cycle speed
//  13 GONG   — inharmonic FM; ch2Amount sets the RATIO (3.6:1 bell ->
//              7.1:1 sheet metal). The index decays a quarter as fast as
//              the amplitude and never reaches zero, so the metal partial
//              genuinely outlasts the hit at every DCY setting
//  14 WOBBLE — (6.4, replaced CRUSH) saw through an LFO-swept resonant lowpass, ch2Amount = wobble rate
//     (old CRUSH note:) sample-and-hold decimation of the sine (time-domain lo-fi,
//              vs FOLDR's amplitude-domain fold), ch2Amount sets hold length
//  15 GATE   — amplitude chopped by a fast internal (non-harmonic) gate,
//              ch2Amount sets the chop rate — stutter/tremolo texture

// ── CH2 FUNC PAGE ────────────────────────────────────────────────────
// In ch2SynthMode + ch2EditMode, FUNC gets channel 2's OWN 8 slots —
// mirroring how drum mode owns its FUNC set. ch1's FUNC row (KEY/RIFF/
// SOUND/...) is untouched and fully reachable whenever ch2EditMode is
// off; the old FUNC_SOUND hijack (SOUND controlling ch2Sound whenever
// ch2SynthMode was on, leaving ch1's engine unreachable all session)
// is removed — ch2 engine select now lives here as slot 0 (SND1).
// funcSel deliberately stays FUNC_NONE while ch2FuncSel is driving, so
// none of the funcSel==FUNC_PLEN / FUNC_TEMPO special cases at the pad
// call sites can misfire on ch2 slot numbers.
// SND1/SND2 split ch2Sound's 16 engines across two adjacent pads rather
// than a bank-toggle on one — tap either pad, tiles for that half light
// up directly, nothing to flip through first. NOTE (manual note entry)
// is gone — PITCH modes and PATT already cover melodic generation,
// so it had the weakest claim on the freed slot; FOLW (really the whole
// PITCH-mode page, not just literal follow) moved here from slot 1.
const char* CH2FUNCNAMES[8] = {"SND1","SND2","FOLW","ECHO","VERB","PATT","EVOL","REC"};
// DRIFT pot-3 (DCY) label per engine — its "amount" means something
// different on each: order matches ch2Sound 0-15, see CH2_SND_NAMES's
// index reference above. Kept <=4 chars for the bar-label column.
const char* CH2_AMT_LABELS[CH2_NUM_SOUNDS] = {
  "SHMR","DTUN","IDX","MIX","CLK","FOLD","MOD","DTUN",
  "WDTH","ROOT","TONE","VOWL","SPD","METL","RATE","CHOP"
};
// PITCH MODES v2. Built around FOLW — it works because it is tied to the
// notes acid actually plays — so six of the eight are FOLW plus one musical
// transformation. All are diatonic via the scale inference (ch2EffScale).
//   0 OCTF  FOLW, every other hit an octave up (acid-house octave bounce)
//   1 CNTR  contrary motion: acid steps up N scale degrees, DRIFT steps down N
//   2 HARM  FOLW a diatonic 3rd above (twin lead); a 6th above on alternate bars
//   3 FARP  arpeggio of the triad built on ACID'S CURRENT NOTE (R-3-5-8)
//   4 FOLW  plain follow (unchanged; must stay slot 4 — saved by index)
//   5 PDL   pedal-point drone on the tonic (root-root-5th-octave), low register
//   6 CANN  canon: plays what acid played two steps ago (an 8th behind)
//   7 TRNG  Turing-style locked random melody in the riff's scale — repeats
//           so it becomes a hook; re-tap the tile for a new one (seed saved)
// Old saves: modes 4 (FOLW) and 5 (PDL) mean the same; the rest now load as
// the new mode in that slot.
const char* CH2_VS_PITCH[8] = {"OCTF","CNTR","HARM","FARP","FOLW","PDL","CANN","TRNG"};
// KBRD key labels — chord-tone intervals, see ch2KbIntervalSemis(). Kept
// as its own table (rather than reusing CH2_VS_PITCH) since KBRD has no
// FOLW/CHRD/PDL/WALK slots — it's 8 playable/recordable intervals.
const char* CH2_KB_NAMES[8]  = {"ROOT","3RD","5TH","OCT","2ND","4TH","7TH","-OCT"};
const char* CH2_VS_DCY[8]   = {"25","60","120","250","400","700","1.2S","2S"};
// Per-sample envelope multipliers for {25,60,120,250,400,700,1200,2000}ms
// decay-to--60dB at 16384Hz: envM = 65536*exp(ln(0.001)/(t*16384)).
// Precomputed — the old code ran expf() on every trigger for no reason.
const uint16_t CH2_ENVM[8]  = {64440,65077,65306,65426,65467,65497,65513,65522};
uint8_t ch2FuncSel   = 255;  // 255 = none; 0-7 = CH2FUNCNAMES index
uint8_t ch2PitchMode = 4;    // 0-7, see CH2_VS_PITCH — default FOLW
// CNTR: previous acid note + previous DRIFT note (-1 = start of a cycle,
// reset at the top of every pattern loop so the counter-line repeats).
int16_t ch2CntrSrc = -1, ch2CntrOut = -1;
// TRNG: 16 scale-degree offsets, generated from a 5-bit seed that is saved
// in the spare top bits of the pitchMode byte (no save-format change).
int8_t  ch2TrngDeg[16];
uint8_t ch2TrngSeed  = 0;
bool    ch2TrngReady = false;
// Free-running DRIFT step counter — HARM switches 3rd/6th every 16 steps.
uint16_t ch2BarSteps = 0;
uint8_t ch2DecaySel  = 4;    // default 400ms — matches the old fixed feel
uint8_t ch2ArpPos    = 0;    // CHRD/PDL cycle position, advances per trigger
// Base phase the arp cycle restarts from at the top of each pattern cycle.
// Repeatability: ch2ArpPos free-ran, so unless the hit count per bar
// happened to be a multiple of the cycle length the tone landing on a
// given step drifted every bar and never lined up twice. Also the hook a
// future pattern-rotation feature would use to rotate CHRD/PDL's TONE
// ASSIGNMENT in sync with a rotated ch1 pattern — nothing in this file
// currently writes anything other than 0 here, so that's aspirational
// for now, not live behavior.
uint8_t ch2ArpPhase  = 0;
int8_t  ch2WalkDeg   = 0;    // WALK: current scale-degree offset (also
                              // doubles as "distance from root" for the
                              // v2 gravity bias, see ch2IntervalSemis)

// ── CH2 ECHO ─────────────────────────────────────────────────────────
// Tempo-synced delay on the ch2 voice only, rendered on core 1 inside
// bmFillDrumBufferTo() (see the echo block there). Division presets, not
// milliseconds — free-time echo fights a step sequencer's groove.
// 16KB buffer = 500ms ceiling: a 1/4-note delay is exact down to 120 BPM
// and clamps to ~500ms below that (still musical, just no longer a true
// quarter). Power-of-two length so core 1 wraps with a mask, not a div.
// If the linker ever reports RAM overflow, this buffer is the first
// thing to shrink — drop to 4096/int16 and accept the 250ms ceiling.
#define CH2_ECHO_LEN 16384           // samples; MUST stay a power of two.
                                     // Doubled from 8192 when the preset set
                                     // gained 4D and 1/2 divisions: a half-
                                     // note at 120 BPM is a full second, and
                                     // a tile that silently clamps to half
                                     // its labeled time is a lie. 32KB —
                                     // the largest RAM object in the build;
                                     // still the first thing to shrink if
                                     // the linker reports overflow.
int16_t  ch2EchoBuf[CH2_ECHO_LEN];   // 16KB BSS — zeroed at boot
volatile uint16_t ch2EchoDelay = 0;  // samples, 0 = echo off; core0 writes, core1 reads
volatile uint8_t  ch2EchoFb    = 0;  // feedback, Q8 (x/256)
uint8_t  ch2EchoSel = 0;             // 0-7, see CH2_VS_ECHO
// 16TH and 8TH removed after hardware testing: at typical tempos those
// delays (125/250ms) land UNDER the pulse's own decay tail (default
// 400ms) — the repeat is masked by the still-ringing source. Not a bug,
// physics: echoes shorter than the source's decay hide inside it.
// Replaced with LONGER divisions (4D, 1/2) that ring into clear air.
// 8FB kept: an 8th WITH feedback repeats past the tail, so it was
// always audible.
const char* CH2_VS_ECHO[8] = {"OFF","8D","1/4","4D","1/2","8FB","4FB","2FB"};

// ── CH2 VERB ─────────────────────────────────────────────────────────
// Lo-fi Schroeder reverb on the ch2 voice only, rendered on core 1 after
// the echo (repeats get reverberated) and before bmSoftClip. 4 parallel
// feedback combs with one-pole damping in each loop → 2 series allpasses.
// Comb lengths are PRIMES scaled from Schroeder's classic 30-41ms to
// 16384Hz — mutually prime so the resonant modes interleave instead of
// stacking into one metallic pitch. At this rate/width it is knowingly
// grainy and dark — dusty-spring territory, not a hall; that's the
// instrument's aesthetic, accepted up front.
#define CH2_VERB_C0 487
#define CH2_VERB_C1 541
#define CH2_VERB_C2 641
#define CH2_VERB_C3 677
#define CH2_VERB_A0 83
#define CH2_VERB_A1 29
#define CH2_VERB_DAMP 112   // Q8 one-pole damping in each comb loop (~0.44)
struct Ch2VerbBufs {        // one struct so BeatMachine2 externs ONE symbol
  int16_t c0[CH2_VERB_C0], c1[CH2_VERB_C1], c2[CH2_VERB_C2], c3[CH2_VERB_C3];
  int16_t a0[CH2_VERB_A0], a1[CH2_VERB_A1];
};
Ch2VerbBufs ch2VerbBufs;                  // ~4.9KB BSS — zeroed at boot
volatile uint8_t ch2VerbFbQ8  = 0;        // comb feedback (room size), Q8
volatile uint8_t ch2VerbWetQ8 = 0;        // wet mix, Q8; 0 = verb off entirely
uint8_t ch2VerbSel = 0;                   // 0-7, see CH2_VS_VERB
const char* CH2_VS_VERB[8] = {"OFF","SML","MED","BIG","HALL","MEDW","BIGW","WASH"};

// ── CH2 EUC / HARM / STUT — sequencer-side, no DSP ───────────────────
// EUC: per-slot user pattern loader, WRITTEN INTO ch2Steps — destructive
// on purpose, it's a groove preset loader. All 8 slots start blank; hold a
// tile to save the current ch2Steps into it, tap to load it back (see
// ch2LoadEucSlot/Ch2EucSlots above). ch2EucSel is display-only (highlights
// the last slot loaded/saved this session); the PATTERN is what persists,
// via ch2EucCustom[]/Ch2EucSlots in EEPROM.
uint8_t ch2EucSel  = 255;  // 255 = no highlight
const char* CH2_VS_EUC[8]  = {"S1","S2","S3","S4","S5","S6","S7","S8"};
// EUC hold-to-save gesture, one tile at a time — heldMs/ch2GestPad/
// ch2GestArmed (declared just below) are shared across every ch2 FUNC page.
#define CH2_EUC_SAVE_HOLD_MS 600
#define CH2_EUC_FLASH_MS     300
int8_t   ch2EucFlashTile = -1;     // tile to pulse white after a save, -1 = none
uint32_t ch2EucFlashMs   = 0;
// ── CH2 LIVE PLAYABILITY ─────────────────────────────────────────────
// A HELD key on the KBRD page transposes the running DRIFT line — you
// perform, live, without touching the recorded pattern. ch2GestSince/
// ch2GestPad/ch2GestArmed time every top-row hold and are shared across
// every ch2 FUNC page (KBRD transpose, EUC/PATT's hold-to-save, formerly
// HARM's bar-count programming) — one hold-timer, many pages reading it.
int16_t  ch2XposeSemis   = 0;    // live transpose applied to DRIFT playback
int8_t   ch2XposeKey     = -1;   // top-row pad driving it, -1 = none
uint32_t ch2GestSince    = 0;    // when the currently-held top-row pad went down
int8_t   ch2GestPad      = -1;   // which top-row pad is being timed
bool     ch2GestArmed    = false;// this hold already fired its one-shot action
// EVOLVE v2: replaces the v1 shadow-array mutator entirely (swap/nudge/
// duplicate/remove — see git history). v1 mutated a persistent shadow copy
// of the pattern one small step at a time, independently per mutation
// event; it never converged on anything predictable, and there was no way
// to get "this specific thing happens, then reverts, then a different
// specific thing happens" out of it — every mode was the same generic
// algorithm at a different dial setting.
//
// v2 is a ROOT/EXCURSION cadence instead: the pattern plays exactly as
// recorded for a fixed number of bars (root), then a mode-specific effect
// applies for a fixed number of bars (excursion), then back to root, on
// repeat. Each of the 7 presets is now a genuinely distinct, named effect
// (octave shifts, an extra step, a stutter, or combinations), not one
// algorithm scaled by intensity.
//
// Implemented as a LIVE OVERLAY, same principle as the old HARM offset and
// ch2XposeSemis: nothing in ch2Steps/ch2StepNote is ever touched. This
// replaces v1's shadow-copy approach (ch2EvoSteps/ch2EvoStepNote/
// ch2EvoAdded, all gone) with something structurally simpler — an
// excursion's parameters are computed fresh when it STARTS and just stop
// being read when it ENDS, so there's no persistent divergent state to
// resync or accidentally leave stale. That simplicity is deliberate: v1
// shipped two real bugs from having too much state to keep synchronized.
uint8_t ch2EvolSel = 0;    // 0 = OFF, 1-7 = mode preset, see CH2_VS_EVOL
// EVOLVE v3. Same ROOT/EXCURSION cadence and same live-overlay principle as
// v2 (ch2Steps / ch2StepNote are never written — an excursion only changes
// what gets READ while it runs, so reverting can't desync). What changed is
// what an excursion DOES: v2 shifted octaves or added one random step, which
// changes register, not phrasing. v3's variations change rhythm, melody
// contour or timbre for one bar of a 4-bar phrase, then come back:
//   ANSW  the line moves up 2 (then 4, alternating) SCALE DEGREES — a
//         call-and-response sequence, always in key
//   ROTA  the rhythm shifts 2 (then 1) steps later, same notes
//   DROP  half the hits drop out (off-16ths, or off-8ths if there are none)
//   FILL  the last 4 steps fill in with a scale run up into the downbeat
//   THRW  dub throw: the bar's last hit goes into a high-feedback echo that
//         rings over the downbeat, then drains away
//   SWEL  the per-engine AMT (detune on DTSQR/UNISN) ramps up across the bar
//         and snaps back on the downbeat
//   WILD  a different one of the above each time
// Cadence is 3 bars as recorded + 1 bar varied for every mode — dance music
// is phrased in 4s, so the change lands where the ear expects one.
const char* CH2_VS_EVOL[8] = {"OFF","ANSW","ROTA","DROP","FILL","THRW","SWEL","WILD"};
#define CH2_EVO_ANSW 1
#define CH2_EVO_ROTA 2
#define CH2_EVO_DROP 3
#define CH2_EVO_FILL 4
#define CH2_EVO_THRW 5
#define CH2_EVO_SWEL 6
#define CH2_EVO_WILD 7
struct Ch2EvoPreset { uint8_t rootBars; uint8_t excBars; uint8_t kind; };
const Ch2EvoPreset CH2_EVO_PRESET[8] = {
  {3, 1, 0},             // 0 OFF — unused, guarded out before lookup
  {3, 1, CH2_EVO_ANSW},
  {3, 1, CH2_EVO_ROTA},
  {3, 1, CH2_EVO_DROP},
  {3, 1, CH2_EVO_FILL},
  {3, 1, CH2_EVO_THRW},
  {3, 1, CH2_EVO_SWEL},
  {3, 1, CH2_EVO_WILD},
};

bool     ch2EvoInExcursion = false;   // which segment of the cadence we're in
uint16_t ch2EvoStepsInSeg  = 0;       // steps elapsed in the current segment
uint8_t  ch2EvoKind        = 0;       // kind running THIS excursion (WILD resolves here), 0 = none
int8_t   ch2EvoDegShift    = 4;       // ANSW: degrees this excursion (alternates 2/4; starts so 1st = 2)
int8_t   ch2EvoRot         = 1;       // ROTA: steps this excursion (alternates 2/1; 1st = 2)
bool     ch2EvoDropOdd     = true;    // DROP: drop off-16ths (true) or off-8ths (false)
uint8_t  ch2EvoLastWild    = 0;       // WILD: last pick, so it never repeats twice running
int16_t  ch2EvoFillBase    = -1;      // FILL: note the run climbs from
int16_t  ch2LastOutIdx     = -1;      // last note index DRIFT played (FILL's starting point)
// THRW: phase 1 = throwing (high feedback), 2 = draining (feedback 0 so the
// line empties without a hard cut), 0 = normal echo. ch2ApplyEcho() leaves
// the echo alone while a throw owns it.
uint8_t  ch2ThrowPhase     = 0;
uint8_t  ch2ThrowSteps     = 0;
// SWEL overlay on ch2Amount / ch2DetuneCents. The *Last values detect a pot
// (or REC automation) moving the parameter mid-swell: if it changed, that
// becomes the new base instead of being overwritten on restore.
bool     ch2SwelOn = false;
uint8_t  ch2SwelBase = 0, ch2SwelLast = 0;
int16_t  ch2SwelBaseDet = 0, ch2SwelLastDet = 0;

void ch2ApplyEcho();   // defined further down; THRW hands the echo back to it
inline bool ch2EvoIs(uint8_t k) { return ch2EvolSel && ch2EvoInExcursion && ch2EvoKind == k; }

// ROTA: which REAL step's content plays at position i.
inline uint8_t ch2EvoSrcStep(uint8_t i) {
  if (ch2EvoIs(CH2_EVO_ROTA) && seq.len)
    return (uint8_t)((i + seq.len - (uint8_t)(ch2EvoRot % seq.len)) % seq.len);
  return i;
}
// True during the LAST lap of the excursion (so FILL/THRW act at the end of
// the bar even when seq.len < 16 makes the excursion several laps long).
// ch2EvoStepsInSeg = steps already elapsed in this segment, at trigger time.
inline bool ch2EvoFinalLap(uint8_t i) {
  uint16_t needed = (uint16_t)CH2_EVO_PRESET[ch2EvolSel].excBars * 16;
  uint16_t endCount = ch2EvoStepsInSeg + (uint16_t)(seq.len - 1 - i) + 1;
  return endCount >= needed;
}
inline bool ch2EvoIsFillStep(uint8_t i) {
  return ch2EvoIs(CH2_EVO_FILL) && seq.len >= 4 && i >= seq.len - 4 && i < seq.len && ch2EvoFinalLap(i);
}
inline bool ch2EvoStepOn(uint8_t i) {
  if (ch2EvoIsFillStep(i)) return true;
  bool on = ch2Steps[ch2EvoSrcStep(i)];
  if (on && ch2EvoIs(CH2_EVO_DROP))
    if (ch2EvoDropOdd ? (i & 1) : ((i & 3) == 2)) on = false;
  return on;
}
inline int8_t ch2EvoNoteAt(uint8_t i) {
  if (ch2EvoIsFillStep(i)) return CH2_STEP_NONE;   // FILL supplies its own pitch
  uint8_t sIdx = ch2EvoSrcStep(i);
  return ch2Steps[sIdx] ? ch2StepNote[sIdx] : CH2_STEP_NONE;
}
// THRW fires on the excursion's last hit: final lap, and nothing later in it.
bool ch2EvoIsLastHit(uint8_t i) {
  if (!ch2EvoIs(CH2_EVO_THRW) || !ch2EvoFinalLap(i)) return false;
  for (uint8_t j = i + 1; j < seq.len; j++) if (ch2EvoStepOn(j)) return false;
  return true;
}

void ch2SwelRestore() {
  if (!ch2SwelOn) return;
  if (ch2Amount == ch2SwelLast)         ch2Amount      = ch2SwelBase;
  if (ch2DetuneCents == ch2SwelLastDet) ch2DetuneCents = ch2SwelBaseDet;
  ch2SwelOn = false;
}
// Called every DRIFT step during a SWEL excursion, BEFORE that step's hit.
void ch2SwelStep() {
  if (!ch2SwelOn) return;
  if (ch2Amount != ch2SwelLast)         ch2SwelBase    = ch2Amount;        // pot moved — adopt it
  if (ch2DetuneCents != ch2SwelLastDet) ch2SwelBaseDet = ch2DetuneCents;
  uint16_t needed = (uint16_t)CH2_EVO_PRESET[ch2EvolSel].excBars * 16;
  uint32_t prog = ((uint32_t)(ch2EvoStepsInSeg + 1) * 256UL) / needed;   // 0..256 across the bar
  if (prog > 256) prog = 256;
  ch2Amount      = (uint8_t)(ch2SwelBase + (((uint32_t)(255 - ch2SwelBase) * prog) >> 8));
  ch2DetuneCents = (int16_t)(ch2SwelBaseDet + (((int32_t)(30 - ch2SwelBaseDet) * (int32_t)prog) >> 8));
  ch2SwelLast = ch2Amount; ch2SwelLastDet = ch2DetuneCents;
}

void ch2ThrowStart() {
  if (ch2EchoDelay == 0) memset(ch2EchoBuf, 0, sizeof(ch2EchoBuf));  // echo was off: no stale tail
  uint32_t d = (3UL * 245760UL) / (uint32_t)seq.tempo;              // dotted 8th
  ch2EchoDelay  = (uint16_t)constrain(d, (uint32_t)1, (uint32_t)(CH2_ECHO_LEN - 1));
  ch2EchoFb     = 200;                                               // ~-2dB per repeat
  ch2ThrowPhase = 1;
  ch2ThrowSteps = 12;                                                // rings over the downbeat
}
// Once per DRIFT step. Phase 1 -> 2 drops feedback to 0 but KEEPS the delay
// so the line plays itself out (no hard cut); phase 2 -> 0 hands the echo
// back to the user's ECHO setting.
void ch2ThrowTick() {
  if (!ch2ThrowPhase) return;
  if (ch2ThrowSteps) { ch2ThrowSteps--; return; }
  if (ch2ThrowPhase == 1) { ch2ThrowPhase = 2; ch2EchoFb = 0; ch2ThrowSteps = 16; }
  else                    { ch2ThrowPhase = 0; ch2ApplyEcho(); }
}

// Called once, the instant an excursion BEGINS (root -> excursion).
void ch2EvoStartExcursion() {
  uint8_t k = CH2_EVO_PRESET[ch2EvolSel].kind;
  if (k == CH2_EVO_WILD) {
    uint8_t r;
    do { r = (uint8_t)(1 + random(6)); } while (r == ch2EvoLastWild);
    ch2EvoLastWild = r; k = r;
  }
  ch2EvoKind = k;
  switch (k) {
    case CH2_EVO_ANSW: ch2EvoDegShift = (ch2EvoDegShift == 2) ? 4 : 2; break;
    case CH2_EVO_ROTA: ch2EvoRot      = (ch2EvoRot == 2) ? 1 : 2;      break;
    case CH2_EVO_DROP: {
      bool anyOdd = false;
      for (uint8_t i = 1; i < seq.len; i += 2) if (ch2Steps[i]) { anyOdd = true; break; }
      ch2EvoDropOdd = anyOdd;
    } break;
    case CH2_EVO_FILL: ch2EvoFillBase = -1; break;
    case CH2_EVO_SWEL:
      ch2SwelOn = true;
      ch2SwelBase = ch2SwelLast = ch2Amount;
      ch2SwelBaseDet = ch2SwelLastDet = ch2DetuneCents;
      break;
    default: break;
  }
  ui.dirty = true;   // nothing on screen shows excursion state; no cell sweep
}

// Called once, the instant an excursion ENDS. Every overlay gates on
// ch2EvoKind, so clearing it IS the revert; SWEL has a value to put back.
// A THRW in flight keeps ringing on its own counter — that's the point.
void ch2EvoEndExcursion() {
  ch2SwelRestore();
  ch2EvoKind = 0;
  ui.dirty = true;
}
// Force back to ROOT and zero the cadence — called wherever the real pattern
// changes under EVOLVE (record, clear, PATT load, patch load, grid edit) or
// the mode changes. Also cancels a throw so it can't outlive EVOLVE.
void ch2EvoResetCadence() {
  if (ch2EvoInExcursion) ch2EvoEndExcursion();
  ch2SwelRestore();
  ch2EvoKind = 0;
  if (ch2ThrowPhase) { ch2ThrowPhase = 0; ch2ThrowSteps = 0; ch2ApplyEcho(); }
  ch2EvoInExcursion = false;
  ch2EvoStepsInSeg  = 0;
}


// Hold threshold. Must clear a normal record-tap on the KBRD page
// (~50-100ms) so a quick note entry doesn't blip the line.
#define CH2_XPOSE_HOLD_MS   180
// NOTE page press-flash. Declared up here rather than beside ch2NotePlay()
// because ch2PollLiveGestures() (below, but earlier in the file) now sets
// them too — a global has to be declared before its first use in the TU.
uint32_t gCh2NotePressMs  = 0;   // millis() of the last NOTE key press
uint8_t  gCh2NotePressIdx = 0;   // which key, for the press-flash above

// ── CH2 REC (pot-motion recorder) — TOGGLE model. Short-tap the REC pad
// (16) to start/stop recording; long-press to clear. While recording,
// any pot you move arms its lane and its motion is captured per step.
bool ch2Recording = false;

// ── POT-MOTION RECORDER ──────────────────────────────────────────────
// Three lanes matching the DRIFT pots: 0=OCT(cut), 1=AMT(res), 2=DCY.
// Hold pad 16 (REC) and move a pot: that lane arms on movement and its
// value is written to the current playhead step each control tick, so one
// loop of the pattern captures the motion. Release REC and recorded lanes
// play back per step (advanceStep) while un-recorded pots stay live. Re-tap
// the REC pad to clear all lanes. Stored as raw pot >> 2 (0-255/step).
uint8_t  ch2AutoVal[3][CH2_AUTO_LEN] = {{0}};  // recorded value per lane, index = bar*16 + step
uint8_t  ch2AutoRec   = 0;           // bit L set = lane L has a recording
uint8_t  ch2RecActive = 0;           // bit L set = actively recording now (transient)
int      ch2RecSnap[3] = {-1,-1,-1}; // raw pot at REC-arm, for move detection
bool     ch2PrevRecArmed = false;
uint32_t gCh2RecClrFlashMs = 0;      // clear-all ack flash timer

// ── REC v2: TAKES ──────────────────────────────────────────────────
// Why v1 kept only "a small section": while REC was on, every armed lane
// wrote the knob's CURRENT value into the playhead step on every tick, for
// as long as REC stayed on — moving or not. So the loop after a sweep
// overwrote the sweep with a flat line, and anything longer than one
// pattern loop recorded over its own start.
//
// Now a lane records a TAKE: it begins the moment you move the knob, records
// what the knob does (moving or still — still = "hold the final value") for
// exactly one recording length, then ends where it began and plays back.
// If the knob is STILL MOVING when the take gets back to its start, the
// recording doubles in length instead (1 -> 2 -> 4 bars) and keeps going,
// so a long sweep is captured whole. Other lanes are repeated to fill the
// new length, so they don't change.
//
// "Bar" = one pattern loop (seq.len steps). Positions are counted in steps
// in playback order, so this assumes forward playback; in REV/random modes
// a take still records in time order and replays forward.
uint8_t  ch2AutoBars = 1;              // recording length: 1, 2 or 4 pattern loops
uint8_t  ch2AutoBar  = 0xFF;           // playback bar 0..bars-1; 0xFF = restart at the next loop top
uint8_t  ch2TakeBuf[3][CH2_AUTO_LEN];  // the take being recorded, in time order
uint8_t  ch2TakeLen[3]   = {0,0,0};    // steps captured so far
uint8_t  ch2TakeStart[3] = {0,0,0};    // where it began (absolute step in the recording)
int      ch2RecRaw[3]    = {0,0,0};    // latest knob value per lane (DRIFT pot block)
int      ch2RecPrevRaw[3]= {-1,-1,-1}; // movement detector reference
uint32_t ch2RecMoveMs[3] = {0,0,0};    // last real movement
#define  CH2_REC_STILL_MS 300          // no movement this long = not moving

// ── REC v3: FULL DETAIL (Dec 2026) ─────────────────────────────────
// v2 kept ONE value per step, sampled the instant the step began, and
// played it back as a jump (OCT, DCY) or a one-step ramp (AMT). Anything the
// knob did inside a step was lost — a fast flick became a slow ramp or
// vanished — so neither the speed nor the shape of a move came back.
// AMT and DCY now record CH2_SUB points per step (8 = every ~16 ms at 120
// BPM) and play back gliding between them at control rate. OCT stays one
// value per step: it only matters at the moment a note starts.
// ch2AutoVal[] (per step) is still kept for every lane — it's what the save
// slots hold; ch2AutoHi[] is the detail for AMT/DCY. Index = stepIdx*8+sub.
#define CH2_SUB 8
uint8_t  ch2AutoHi[2][CH2_AUTO_LEN * CH2_SUB];   // lanes 1 (AMT), 2 (DCY)
uint8_t  ch2TakeHi[2][CH2_AUTO_LEN * CH2_SUB];   // take in time order
uint8_t  ch2SubCur[2][CH2_SUB];                  // the step in progress
int8_t   ch2SubLast[2] = {-1, -1};               // highest sub written this step
// Sub position inside the current step, from the master clock (0..7) and the
// same position in Q8 (for playback interpolation).
inline uint16_t ch2SubPosQ8() {
  if (!seq.interval) return 0;
  uint32_t el = micros() - seq.lastUs;
  if (el >= seq.interval) return (uint16_t)(CH2_SUB * 256 - 1);
  return (uint16_t)(((uint64_t)el * (CH2_SUB * 256)) / seq.interval);
}
// Collect lane L's (1/2) current value into the step in progress.
inline void ch2SubCollect(uint8_t L, int raw) {
  if (L == 0) return;
  const uint8_t h = L - 1, v = (uint8_t)(raw >> 2);
  int8_t sub = (int8_t)(ch2SubPosQ8() >> 8);
  if (ch2SubLast[h] < 0) { for (int8_t k = 0; k <= sub; k++) ch2SubCur[h][k] = v; }
  else for (int8_t k = (int8_t)(ch2SubLast[h] + 1); k <= sub; k++) ch2SubCur[h][k] = v;
  ch2SubCur[h][sub] = v;              // newest wins within a sub
  if (sub > ch2SubLast[h]) ch2SubLast[h] = sub;
}
// Close the step in progress into the take (fill the unvisited tail).
inline void ch2SubFlush(uint8_t L, uint8_t stepInTake) {
  if (L == 0) return;
  const uint8_t h = L - 1;
  uint8_t last = (ch2SubLast[h] >= 0) ? ch2SubCur[h][ch2SubLast[h]] : (uint8_t)(ch2RecRaw[L] >> 2);
  for (int8_t k = (int8_t)(ch2SubLast[h] + 1); k < CH2_SUB; k++) ch2SubCur[h][k] = last;
  if (stepInTake < CH2_AUTO_LEN) memcpy(&ch2TakeHi[h][stepInTake * CH2_SUB], ch2SubCur[h], CH2_SUB);
  ch2SubLast[h] = -1;
}

inline uint8_t ch2AutoSpb() { return (seq.len && seq.len <= 16) ? seq.len : 16; }
inline uint8_t ch2AutoTotal() { return (uint8_t)(ch2AutoBars * ch2AutoSpb()); }
inline uint8_t ch2AutoIdx(uint8_t a) { uint8_t spb = ch2AutoSpb(); return (uint8_t)((a / spb) * 16 + (a % spb)); }
inline uint8_t ch2AutoAbsNow() {
  uint8_t b = (ch2AutoBar == 0xFF || ch2AutoBar >= ch2AutoBars) ? 0 : ch2AutoBar;
  return (uint8_t)(b * ch2AutoSpb() + (seq.cur < ch2AutoSpb() ? seq.cur : 0));
}
// Detail from per-step values (slot loads / older saves): glide step to step.
void ch2AutoHiFromSteps() {
  const uint8_t total = ch2AutoTotal();
  for (uint8_t h = 0; h < 2; h++)
    for (uint8_t a = 0; a < total; a++) {
      int v0 = ch2AutoVal[h + 1][ch2AutoIdx(a)], v1 = ch2AutoVal[h + 1][ch2AutoIdx((uint8_t)((a + 1) % total))];
      for (uint8_t k = 0; k < CH2_SUB; k++)
        ch2AutoHi[h][ch2AutoIdx(a) * CH2_SUB + k] = (uint8_t)(v0 + ((v1 - v0) * k) / CH2_SUB);
    }
}
// Restart playback from bar 1 at the next loop top (transport / DRIFT start, loads).
void ch2AutoResync() { ch2AutoBar = 0xFF; }

// Grow the recording, repeating the existing bars into the new ones.
void ch2AutoExpand(uint8_t newBars) {
  for (uint8_t L = 0; L < 3; L++)
    for (uint8_t b = ch2AutoBars; b < newBars; b++)
      for (uint8_t i = 0; i < 16; i++)
        ch2AutoVal[L][b * 16 + i] = ch2AutoVal[L][(b % ch2AutoBars) * 16 + i];
  for (uint8_t h = 0; h < 2; h++)
    for (uint8_t b = ch2AutoBars; b < newBars; b++)
      memcpy(&ch2AutoHi[h][b * 16 * CH2_SUB], &ch2AutoHi[h][(b % ch2AutoBars) * 16 * CH2_SUB], 16 * CH2_SUB);
  ch2AutoBars = newBars;
}

void ch2TakeBegin(uint8_t L, int raw) {
  ch2RecActive   |= (uint8_t)(1 << L);
  ch2TakeStart[L] = ch2AutoAbsNow();
  ch2TakeBuf[L][0] = (uint8_t)(raw >> 2);
  ch2TakeLen[L]   = 1;
  if (L) { ch2SubLast[L - 1] = -1; ch2SubCollect(L, raw); }   // detail for this step starts now
  ch2RecMoveMs[L] = millis();
  ui.valDirty = true;
}

// Write the take into the lane. Everything after the last captured step,
// round to where the take began, holds the final value.
void ch2TakeCommit(uint8_t L) {
  uint8_t bit = (uint8_t)(1 << L);
  if (!(ch2RecActive & bit)) return;
  ch2RecActive &= (uint8_t)~bit;
  uint8_t n = ch2TakeLen[L];
  if (L && n && ch2SubLast[L - 1] >= 0) ch2SubFlush(L, (uint8_t)(n - 1));   // step in progress
  if (n) {
    uint8_t total = ch2AutoTotal(), last = ch2TakeBuf[L][n - 1];
    for (uint8_t k = 0; k < total; k++)
      ch2AutoVal[L][ch2AutoIdx((uint8_t)((ch2TakeStart[L] + k) % total))] = (k < n) ? ch2TakeBuf[L][k] : last;
    if (L) {
      const uint8_t h = L - 1;
      const uint16_t n8 = (uint16_t)n * CH2_SUB, tot8 = (uint16_t)total * CH2_SUB;
      const uint8_t lastHi = ch2TakeHi[h][n8 - 1];
      for (uint16_t k = 0; k < tot8; k++) {
        const uint8_t a = (uint8_t)((ch2TakeStart[L] + k / CH2_SUB) % total);
        ch2AutoHi[h][ch2AutoIdx(a) * CH2_SUB + (k % CH2_SUB)] = (k < n8) ? ch2TakeHi[h][k] : lastHi;
      }
    }
    ch2AutoRec |= bit;
  }
  ch2TakeLen[L] = 0;
  ch2RecSnap[L] = ch2RecRaw[L];   // re-arming this lane needs NEW movement, not "knob isn't where REC started"
  ui.valDirty = true;
}
void ch2TakeFinishAll() { for (uint8_t L = 0; L < 3; L++) ch2TakeCommit(L); }

// Once per DRIFT step, after the bar counter has moved, BEFORE playback.
void ch2TakeStep() {
  if (!ch2RecActive) return;
  for (uint8_t L = 0; L < 3; L++) {
    if (!(ch2RecActive & (1 << L))) continue;
    if (L) ch2SubFlush(L, (uint8_t)(ch2TakeLen[L] - 1));         // the step that just ended, in detail
    if (ch2TakeLen[L] >= ch2AutoTotal()) {                       // back where it began
      bool moving = (millis() - ch2RecMoveMs[L]) < CH2_REC_STILL_MS;
      if (moving && ch2AutoBars < 4) {
        ch2AutoExpand((uint8_t)(ch2AutoBars * 2));               // keep going, twice as long
        // Re-point playback at where we really are in the longer recording.
        uint8_t a = (uint8_t)((ch2TakeStart[L] + ch2TakeLen[L]) % ch2AutoTotal());
        ch2AutoBar = (uint8_t)(a / ch2AutoSpb());
      } else {
        ch2TakeCommit(L);
        continue;
      }
    }
    ch2TakeBuf[L][ch2TakeLen[L]++] = (uint8_t)(ch2RecRaw[L] >> 2);
    if (L) ch2SubCollect(L, ch2RecRaw[L]);                       // new step's first detail point
  }
}

// Wipe all recorded motion (REC long-press, DRIFT reset).
void ch2AutoClear() {
  ch2AutoRec = 0; ch2RecActive = 0; ch2AutoBars = 1; ch2AutoBar = 0xFF;
  for (uint8_t L = 0; L < 3; L++) { ch2TakeLen[L] = 0; for (uint8_t i = 0; i < CH2_AUTO_LEN; i++) ch2AutoVal[L][i] = 0; }
  memset(ch2AutoHi, 0, sizeof ch2AutoHi); ch2SubLast[0] = ch2SubLast[1] = -1;
}

// Persist / restore the 4-bar block that rides alongside a Ch2SettingsX.
void ch2AutoXFill(Ch2AutoX& x) {
  memset(&x, 0, sizeof(x));
  x.valid = CH2AUTOX_VALID; x.bars = ch2AutoBars;
  for (uint8_t L = 0; L < 3; L++) for (uint8_t i = 0; i < CH2_AUTO_LEN; i++) x.val[L][i] = ch2AutoVal[L][i];
}
// Call AFTER the legacy 16-step copy: if this save has no 4-bar block (older
// firmware), the 16 steps it just loaded become a 1-bar recording.
void ch2AutoXApply(const Ch2AutoX& x);
void ch2AutoXLoad(uint8_t i) {
  Ch2AutoX x; EEPROM.get(CH2AUTOX_ADDR(i), x);
  ch2AutoXApply(x);
}
void ch2AutoXApply(const Ch2AutoX& x) {
  ch2RecActive = 0;
  for (uint8_t L = 0; L < 3; L++) ch2TakeLen[L] = 0;
  if (x.valid == CH2AUTOX_VALID && (x.bars == 1 || x.bars == 2 || x.bars == 4)) {
    ch2AutoBars = x.bars;
    for (uint8_t L = 0; L < 3; L++) for (uint8_t k = 0; k < CH2_AUTO_LEN; k++) ch2AutoVal[L][k] = x.val[L][k];
  } else {
    ch2AutoBars = 1;
  }
  ch2AutoBar = 0xFF;
  ch2AutoHiFromSteps();   // slots hold per-step values: glide between them (the current take may override, see loadCh2Settings)
}

// Apply a raw pot value (0-1023) to a DRIFT lane's parameter. Shared by
// live reads, recording, and playback so all three map identically.
void ch2ApplyPotRaw(uint8_t lane, int raw) {
  raw = constrain(raw, 0, 1023);
  switch (lane) {
    case 0: ch2Octave = (int8_t)((raw * 5L) / 1024) - 2; ch2OctDisplay = (uint16_t)raw; break;
    case 1:
      ch2Amount = (uint8_t)(raw >> 2);   // 6.4: every engine, DTSQR/UNISN included (they detune from it now)
      ch2AmtDisplay = (uint16_t)raw;
      break;
    case 2: {                                                     // log decay 25ms..2s
      float t = 0.025f * powf(80.0f, (float)raw / 1023.0f);
      ch2EnvMLive   = (uint16_t)(65536.0f * expf(logf(0.001f) / (t * (float)AUDIO_RATE)));
      ch2DcyDisplay = (uint16_t)raw;
    } break;
  }
}

// DRIFT decay persistence. Decay became a live pot (ch2EnvMLive) but was
// never saved — Ch2SettingsX.decaySel still held the old, now-unread preset
// index. So after a boot or slot load DRIFT decay sat at the 400ms fallback
// until you visited the DRIFT screen, then jumped to the knob: DRIFT sounded
// different depending on whether you'd opened its screen. Packed into that
// same byte with NO layout/magic change, so existing saves stay valid:
//   bit7 set   -> bits 0-6 = raw DCY pot >> 3 (128 steps over the log range)
//   bit7 clear -> legacy save, no decay stored: leave decay as it is
#define CH2_DCY_SAVED_FLAG 0x80
uint8_t ch2PackDecay() {
  if (!ch2EnvMLive) return ch2DecaySel & 7;   // decay never set — save legacy byte
  return (uint8_t)(CH2_DCY_SAVED_FLAG | (ch2DcyDisplay >> 3));
}
void ch2UnpackDecay(uint8_t v) {
  if (v & CH2_DCY_SAVED_FLAG) ch2ApplyPotRaw(2, (int)(v & 0x7F) << 3);
}
// Bars read ch2OctDisplay / ch2AmtDisplay, which only ch2ApplyPotRaw() set —
// so after a load the DRIFT bars showed the PREVIOUS sound's values. Re-derive
// them from the loaded parameters (inverse of ch2ApplyPotRaw's lanes 0/1).
void ch2SyncDisplays() {
  ch2OctDisplay = (uint16_t)(((int)ch2Octave + 2) * 1024 / 5 + 102);   // centre of the octave band
  ch2AmtDisplay = (uint16_t)((uint16_t)ch2Amount << 2);
}

// Per-step automation playback: for each recorded lane not being actively
// recorded, apply its stored value for the current step. Runs whenever
// DRIFT plays (edit mode or under the acid screen).
void ch2AutoPlayback() {
  if (!ch2AutoRec) return;
  uint8_t idx = ch2AutoIdx(ch2AutoAbsNow());
  for (uint8_t L = 0; L < 3; L++)
    if ((ch2AutoRec & (1 << L)) && !(ch2RecActive & (1 << L)))
      ch2ApplyPotRaw(L, (L ? (int)ch2AutoHi[L - 1][idx * CH2_SUB] : (int)ch2AutoVal[L][idx]) << 2);
}

// Smooth AMT playback: glide between this step's value and the next step's
// across the step, at control rate, instead of jumping once per step. AMT is
// the only lane worth it — it shapes a note WHILE it sounds. OCT can only
// jump; DCY is read when a note starts. Lane 1 is plain assignments, cheap.
// v3: AMT and DCY glide through the full-detail recording (8 points per
// step), interpolated at control rate. DCY is recomputed only when its value
// actually changes (its mapping uses float exp/pow).
void ch2AutoSmooth() {
  if (!driftPlaying || !seq.running || !seq.interval) return;
  static int lastDcy = -1;
  const uint8_t total = ch2AutoTotal();
  const uint8_t a = ch2AutoAbsNow();
  const uint16_t q = ch2SubPosQ8();
  const uint8_t sub = (uint8_t)(q >> 8), fr = (uint8_t)q;
  for (uint8_t L = 1; L <= 2; L++) {
    if (!(ch2AutoRec & (1 << L)) || (ch2RecActive & (1 << L))) { if (L == 2) lastDcy = -1; continue; }
    const uint8_t h = L - 1;
    // Each recorded point is the knob at the END of its 1/8-step slice, so it
    // belongs one slice later: glide from point g-1 to point g across slice g
    // (measured on the host: without this, playback ran ~10 ms early).
    const uint16_t tot8 = (uint16_t)total * CH2_SUB;
    const uint16_t g  = (uint16_t)(a * CH2_SUB + sub);
    const uint16_t g0 = (uint16_t)((g + tot8 - 1) % tot8);
    const int v0 = ch2AutoHi[h][ch2AutoIdx((uint8_t)(g0 / CH2_SUB)) * CH2_SUB + (g0 % CH2_SUB)];
    const int v1 = ch2AutoHi[h][ch2AutoIdx(a) * CH2_SUB + sub];
    const int v = v0 + (((v1 - v0) * fr) >> 8);
    if (L == 1) ch2ApplyPotRaw(1, v << 2);
    else if (v != lastDcy) { lastDcy = v; ch2ApplyPotRaw(2, v << 2); }
  }
}

// Last note ch1 actually SOUNDED (0-59 noteFreq index), captured inside
// triggerNote() so it includes ratchets, stutters, and effect-transposed
// pitches (Oct Up, chord-step arps). -1 until the first audible note.
// The FOLLOW-family pitch modes (INV/RNDH/FOLW) read this instead of
// the current step's STORED note, so ch2 tracks what you actually hear —
// a silent ch1 step no longer yanks ch2 to a pitch that was never played.
// Last note index ch1 ACTUALLY fired (captured in triggerNote(), the one
// choke point every ch1 voice pass goes through — steps, riffs, walks).
// -1 until the first note of the session; the FOLLOW family falls back
// to the current step's stored note only in that window. int16_t on
// purpose: a uint8_t with a 255 sentinel would make the >=0 check
// always-true and pin the follow to a garbage top note before ch1 ever
// plays.
int16_t gLastCh1Note = -1;
// CANN: what acid had sounded by the start of the previous step / this step.
// Shifted at the top of every advanceStep(), so gCanonPrev is the note acid
// played two steps ago. Falls back to the pattern's own note when acid is
// stopped, so CANN still moves.
int16_t gCanonPrev = -1, gCanonCur = -1;

// Publish verb params for the current preset. No tempo dependency, so
// unlike echo this only needs calling from apply + load — not per trigger.
void ch2ApplyVerb() {
  // WET retuned upward alongside the structural sum>>2 -> sum>>1 fix in
  // the DSP (see BeatMachine2): the original scaling left the wet path
  // ~30dB below dry — inaudible under a playing pattern. Now lands
  // roughly -15dB (SML) to -6dB (WASH): present without swamping.
  //                     OFF SML MED BIG HALL MEDW BIGW WASH
  static const uint8_t FB[8]  = {0,154,184,205,220, 184, 205, 225};
  static const uint8_t WET[8] = {0, 96,120,140,140, 190, 190, 240};
  uint8_t s = ch2VerbSel & 7;
  ch2VerbFbQ8  = FB[s];
  ch2VerbWetQ8 = WET[s];
}
volatile uint32_t ch2Phase    = 0;      // oscillator phase accumulator
volatile uint32_t ch2PhaseInc = 0;      // phase increment per sample, set on trigger
volatile uint16_t ch2Env      = 0;      // 8.8 fixed-point envelope level — 0 = silent
volatile uint16_t ch2EnvM     = 65490;  // per-sample decay multiplier (~400ms to near-silent at 16384Hz)
volatile uint32_t ch2DetuneRatioQ16 = 65536;  // Q16 second-voice ratio (1 + cents/1731), set every
                                              // trigger — shared by BOTH dual-osc engines (DTSQR, UNISN)
volatile uint16_t ch2ClickCount = 0;     // CLICK: samples of noise-burst attack remaining
volatile uint16_t ch2ClickLen   = 1;     // CLICK: burst length this note (for its decay)
volatile uint32_t ch2Phase2     = 0;     // DTSQR / UNISN: 2nd voice, its OWN accumulator (6.4)
volatile uint32_t ch2Phase3     = 0;     // UNISN: 3rd voice
volatile uint8_t  ch2NoiseIdx   = 0;     // CLICK + NOIZ: running index into noisetable[] for the burst
#define  CH2_CLICK_LEN_MAX 400           // CLICK: longest burst at ch2Amount==255, ~24ms @16384Hz (6.4: was 24 = 1.5ms, inaudible)
// ── SND2 (engines 8-15) new persistent state — see Drift.ino's engine
// switch for how each is used, and triggerCh2Pulse() for where they're
// reset. Same cost class as ch2ClickCount/ch2NoiseIdx above.
volatile uint8_t  ch2SubDivFlip = 0;     // SUBDIV: divide-by-2 flip-flop
volatile int16_t  ch2CrushHold  = 0;     // CRUSH: currently-held sample value
volatile uint8_t  ch2CrushCtr   = 0;     // CRUSH: samples remaining before the next hold
volatile uint32_t ch2ArpgPhase  = 0;     // ARPG: its own phase accumulator
volatile uint8_t  ch2ArpgStep   = 0;     // ARPG: which of the 3 ratios is current (0-2)
volatile uint16_t ch2ArpgCtr    = 0;     // ARPG: samples remaining at the current step (needs >255)
volatile uint16_t ch2GongIdx    = 0;     // GONG: independent FM-index decay
volatile uint32_t ch2NoiseLfsr  = 0x1234567;  // xorshift32 noise state (never 0) — PLUK excitation seed
volatile uint16_t ch2KsDelayQ8  = 64 * 256;   // PLUK: string period in samples, Q8 (core 0 writes)
volatile bool     ch2KsPluck    = false;      // PLUK: raised on trigger; core 1 builds the excitation
volatile int16_t  ch2NoiseLp    = 0;     // NOIZ: one-pole lowpass state (colour filter)
volatile uint32_t ch2NoisePhase = 0;     // NOIZ: clock accumulator — sets noise pitch from the note
volatile uint32_t ch2VowP1      = 0;     // VOWEL: formant-1 phase (absolute Hz, not a ratio)
volatile uint32_t ch2VowP2      = 0;     // VOWEL: formant-2 phase
volatile uint32_t ch2GatePhase  = 0;     // GATE: chop phase, free-running and pitch-independent
uint32_t syncMs=0;
#define  SYNCTOUT 2000

// Legacy sync state from the old PPQN tempo-derivation model — no longer used
// by the direct-clock engine (see SYNC_STEPS_PER_PULSE). syncPulse is retained
// only because a few reset sites still write it (harmless); nothing reads it.
uint8_t  syncPulse   = 0;

// =====================================================================
// HELPERS
// =====================================================================
uint32_t    bpm2us(uint16_t b)  { return 60000000UL / b / 4; }
// FUNC TEMPO page: CUT pot range (6.3). Tap tempo still reaches 40-300.
#define TEMPO_POT_MIN 60
#define TEMPO_POT_MAX 200
// Set when a preset pad or tap tempo writes seq.tempo / a PLEN pad writes
// seq.len. The CUT pot then goes inert until it is MOVED again. Without
// this, ADC noise on a resting pot re-wrote its own value on top of the
// preset/tap a moment later — presets and tap looked dead.
bool gTempoPotReArm = false;
bool gPlenPotReArm  = false;
const char* nName(uint8_t i)    { return NNAMES[i % 12]; }
uint8_t     nOct(uint8_t i)     { return i / 12; }

// =====================================================================
// FUNCTION BUTTON MAPS
// =====================================================================
const uint8_t KEY_MAP[8]    = {0,2,3,5,7,8,10,11};  // C D Eb F G Ab Bb B
const uint8_t SOUND_MAP[8]  = {0,1,2,8,4,5,6,9};    // pad4=PWM(8), pad8=Sub Square(9)
const uint8_t PLEN_MAP[8]   = {1,2,3,4,6,8,12,16};
const uint8_t FX_CYCLE[]    = {0,1,2,3,4,5,6,7};
#define FX_CYCLE_LEN (sizeof(FX_CYCLE)/sizeof(FX_CYCLE[0]))
const uint8_t FX_PAD_MAP[8] = {0,1,2,3,4,5,6,7};    // None OctUp Retrig Stutter MajStep MinStep Dom7Step DimStep

// =====================================================================
// NOTE TRIGGER
// =====================================================================
// slideIn: the previous note that played asked to slide into this one.
// Then it's LEGATO, the 303 way: no new attack — amp and filter envelopes
// carry on from where they are — and the pitch glides there exponentially.
// Same pitch + slideIn = a tie (the note simply keeps going).
// slideLen: 0=303 1=MED 2=LNG 3=STP (the old full-step glide).
void triggerNote(uint8_t freqIdx, bool accent, bool slideIn, uint8_t slideLen) {
  gLastCh1Note = freqIdx;  // FOLW source — see declaration
  uint16_t f = noteFreq[constrain((int)freqIdx, 0, 59)] / 2;
  int32_t  fQ8 = (int32_t)f << 8;

  // Only legato if the old note is genuinely still sounding — after a stop,
  // a rest or a fully decayed note there's nothing to connect to, and a
  // "legato" note with no attack would be silent.
  bool legato = slideIn && seq.running && gVolSub < 300;

  if (legato && fQ8 != aFreqQ8) {
    float tauMs;
    if (slideLen >= 3) tauMs = (float)seq.interval / 4000.0f;   // ~98% by the step's end
    else               tauMs = (float)SLIDE_TAU_MS[slideLen];
    if (tauMs < 4.0f) tauMs = 4.0f;
    gSlideK      = 1.0f - expf(-(1000.0f / MOZZI_CONTROL_RATE) / tauMs);
    gSlideLog    = log2f((float)max((int32_t)256, aFreqQ8));   // from wherever we are now (mid-slide ok)
    gSlideTgtLog = log2f((float)fQ8);
    gTarget      = f;
    gGlide       = true;
  } else if (!legato) {
    gFreq       = f;
    gFreqFP     = fQ8;
    gTarget     = f;
    gGlide      = false;
    aFreqQ8     = fQ8;
    gFreqQ8End  = fQ8;
    gFreqQ8Ramp = 0;
    cnt         = 0;
    cntFrac     = 0;
    subFlip     = 0;          // SUB SQUARE starts in phase with the carrier, every note
    acidBlepInvFor(f);        // PolyBLEP width for the new pitch, before its first sample
    cnt2 = 0x5555; cnt3 = 0xAAAA; cnt2Frac = cnt3Frac = 0;   // SUPERSAW: spread start phases, same every note
    syncCnt = 0; syncFrac = 0;
  }
  // (legato onto the same pitch: tie — touch nothing)

  if (!legato) {
    if (gAcidFiltReset) {            // deferred SOUND-change / load reset (see its declaration)
      filtA = filtB = 0; filtA2 = filtB2 = 0; HA1 = HB1 = HA2 = HB2 = 0;
      gAcidFiltReset = false;
    }
    gVolSub    = accent ? accVolSub() : 30;  // accent = boosted above full volume (MODE pad 7 sets how much)
    gEnvCutoff = accent ? accEnvCut() : gEnvCutNorm;  // 303 cutoff sweep (needs CUT pot low); accent auto-scales
    gEnvRes    = accent ? accRes()    : ENV_RES_NORMAL;     // resonance sweep (caps at gResCap)
    gAccentActive = accent;  // accented notes get a slower filter-envelope decay (303-style "wah")
    if (accent) accSweepCharge();
  } else if (accent) {
    // Accent on a slid-into note: no re-attack (that would click and break
    // the phrase), but the resonance swells — the 303 accent-slide squeal.
    if (gEnvRes < accRes()) gEnvRes = accRes();
    gAccentActive = true;
    accSweepCharge();
  }
  gLastStepMs= millis();
}

// CHANNEL 2 — a rhythmic pulse layer, not a melodic voice. Fires from
// advanceStep() whenever ch2Steps[seq.cur] is on, independent of whatever
// channel 1 is doing on that same step (channel 2 has no notes of its own
// to trigger — see triggerCh2Pulse() below). Pitch always tracks channel
// 1's current root key, so changing key never leaves channel 2 clashing.
// Publish echo params for the current preset + CURRENT tempo. Called from
// ch2FuncApply (immediate response to a tile press) and from every
// triggerCh2Pulse (so tempo changes — FUNC TEMPO, tap tempo — retune the
// delay time without any extra plumbing at the tempo call sites; between
// triggers the tail simply rings at the old time, which is fine).
// One integer divide per trigger; core 1 reads the two volatiles.
void ch2ApplyEcho() {
  if (ch2ThrowPhase) return;   // an EVOLVE THRW owns the echo until it drains
  // preset:            OFF  8D 1/4  4D 1/2  8FB 4FB 2FB
  static const uint8_t M[8]  = {0,  3,  4,  6,  8,  2,  4,  8};  // x 16th
  static const uint8_t FB[8] = {0, 76, 76, 76, 76,168,168,168};  // Q8
  uint8_t s = ch2EchoSel & 7;
  if (M[s] == 0) { ch2EchoDelay = 0; ch2EchoFb = 0; return; }
  // samples per 16th at AUDIO_RATE 16384: (60/tempo/4)*16384 = 245760/tempo
  uint32_t d = ((uint32_t)M[s] * 245760UL) / (uint32_t)seq.tempo;
  ch2EchoDelay = (uint16_t)constrain(d, (uint32_t)1, (uint32_t)(CH2_ECHO_LEN - 1));
  ch2EchoFb    = FB[s];
}

// ── DRIFT HARMONY: the scale DRIFT harmonises against ─────────────────
// With an explicit scale (MAJ/MIN/PENT/BLUES) that's simply SCALES[]. The
// problem was CHROMATIC — the DEFAULT, and what every preset/walk loads in.
// It used to pass intervals straight through, so "3RD" was always a MAJOR
// 3rd and "7TH" a MAJOR 7th: CHRD/PDL/ECH1 and the NOTE keys played E and B
// natural against acid riffs that are almost all C-minor (Eb, Bb). WALK
// took random CHROMATIC steps. That's the "DRIFT sounds out of tune".
// In chromatic mode the effective scale is now inferred from the notes the
// acid pattern actually uses: start from natural minor (the acid default)
// and flip each ambiguous degree to its other form only if the pattern uses
// that form and not the default one — so a major riff gets major thirds,
// a phrygian riff gets its b2, and a riff that never says gets minor.
// Tonic = key + trans, so KEY WALK transpositions move DRIFT with acid.
//
// Chromatic mode also infers the riff's tonal CENTRE: the most-played pitch
// class, with notes ON THE BEAT (steps 1/5/9/13) counted triple — a plain
// count picks E for a C-E-G-E arpeggio, the beat weighting picks C. Ties go
// to the first active step's note. Several Acid Walks are written
// in G or D but load with key=C, so harmonising "around the key" put DRIFT
// around the wrong note. With an explicit scale, the key IS the tonic.
static uint8_t ch2PatternCentre() {          // pitch class relative to seq.key
  if (seq.scale != 0) return 0;
  uint8_t cnt[12] = {0}; int8_t first = -1;
  for (uint8_t i = 0; i < seq.len && i < NUM_STEPS; i++) {
    if (!seq.steps[i].active) continue;
    uint8_t pc = (uint8_t)((((int)seq.origNote[i] - (int)seq.key) % 12 + 12) % 12);
    cnt[pc] += ((i & 3) == 0) ? 3 : 1;          // downbeat weighting
    if (first < 0) first = (int8_t)pc;
  }
  if (first < 0) return 0;
  uint8_t best = (uint8_t)first;
  for (uint8_t pc = 0; pc < 12; pc++) if (cnt[pc] > cnt[best]) best = pc;
  return best;
}
static int16_t ch2Tonic() {
  return (int16_t)seq.key + (int16_t)acidTrans() + (int16_t)ch2PatternCentre();
}

static uint8_t ch2EffScale(uint8_t* out) {
  if (seq.scale != 0) {
    uint8_t L = SCALE_LENS[seq.scale];
    for (uint8_t k = 0; k < L; k++) out[k] = SCALES[seq.scale][k];
    return L;
  }
  uint8_t ctr = ch2PatternCentre();
  uint16_t used = 0;
  for (uint8_t i = 0; i < seq.len && i < NUM_STEPS; i++)
    if (seq.steps[i].active)
      used |= (uint16_t)1 << ((((int)seq.origNote[i] - (int)seq.key - (int)ctr) % 12 + 24) % 12);
  // Base: major if the riff has a major 3rd and no minor 3rd, else natural
  // minor (the acid default). Then flip any degree the riff clearly uses in
  // its other form — e.g. a b7 over a major 3rd gives mixolydian.
  bool major = (used >> 4 & 1) && !(used >> 3 & 1);
  uint16_t m = major ? 0xAB5 : 0x5AD;               // 0,2,4,5,7,9,11  /  0,2,3,5,7,8,10
  static const uint8_t PAIR[4][2] = {{1,2},{3,4},{8,9},{10,11}};
  for (uint8_t k = 0; k < 4; k++) {
    uint8_t lo = PAIR[k][0], hi = PAIR[k][1];
    uint8_t d = (m >> lo & 1) ? lo : hi;            // the form the base scale has
    uint8_t a = (d == lo) ? hi : lo;                // the other form
    if ((used >> a & 1) && !(used >> d & 1)) m = (uint16_t)((m & ~(1u << d)) | (1u << a));
  }
  uint8_t L = 0;
  for (uint8_t pc = 0; pc < 12; pc++) if (m >> pc & 1) out[L++] = pc;
  return L;
}

// Fold an index into the 0-59 note table by OCTAVES. The old constrain()
// collapsed everything past either end onto one note — at OCT -2, or with
// INV, whole phrases turned into a single repeated bottom C.
static int16_t ch2Fold(int16_t idx) {
  while (idx < 0)  idx += 12;
  while (idx > 59) idx -= 12;
  return idx;
}

// Snap an absolute note to the nearest in-scale note (ties go down).
static int16_t ch2SnapToScale(int16_t idx) {
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  int16_t t = ch2Tonic();
  int16_t rel = idx - t;
  int16_t oct = (rel >= 0) ? rel / 12 : -((11 - rel) / 12);
  int16_t best = idx; int bestD = 99;
  for (int8_t o = -1; o <= 1; o++)
    for (uint8_t k = 0; k < L; k++) {
      int16_t cand = t + (oct + o) * 12 + sc[k];
      int d = abs(cand - idx);
      if (d < bestD || (d == bestD && cand < best)) { bestD = d; best = cand; }
    }
  return best;
}

// Move an absolute note by N scale DEGREES (diatonic step), after snapping.
static int16_t ch2DiatonicStep(int16_t idx, int8_t degs) {
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  int16_t t   = ch2Tonic();
  int16_t rel = ch2SnapToScale(idx) - t;
  int16_t oct = (rel >= 0) ? rel / 12 : -((11 - rel) / 12);
  int16_t pc  = rel - oct * 12;
  int16_t j = 0;
  for (uint8_t k = 0; k < L; k++) if (sc[k] == pc) { j = k; break; }
  j += degs;
  while (j < 0)  { j += L; oct--; }
  while (j >= L) { j -= L; oct++; }
  return t + oct * 12 + sc[j];
}

// Absolute scale-degree number of a note (after snapping), and back. Used
// by CNTR (contrary motion is measured in degrees, not semitones) and TRNG.
static int16_t ch2DegreeOf(int16_t idx) {
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  int16_t rel = ch2SnapToScale(idx) - ch2Tonic();
  int16_t oct = (rel >= 0) ? rel / 12 : -((11 - rel) / 12);
  int16_t pc  = rel - oct * 12, j = 0;
  for (uint8_t k = 0; k < L; k++) if (sc[k] == pc) { j = k; break; }
  return oct * (int16_t)L + j;
}
static int16_t ch2DegreeNote(int16_t deg, int16_t base) {   // base = tonic-relative register
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  int16_t oct = (deg >= 0) ? deg / L : -(((int16_t)L - 1 - deg) / L);
  int16_t j   = deg - oct * (int16_t)L;
  return base + oct * 12 + sc[j];
}

// TRNG: deterministic from the seed, so a saved patch replays the same hook.
// A bounded random walk in scale degrees, anchored to the root (or the 5th)
// on steps 1 and 9 so it always sounds like it belongs to the key.
void ch2TrngGenerate(uint8_t seed) {
  uint32_t r = 0x9E3779B9UL ^ ((uint32_t)(seed + 1) * 2654435761UL);
  int8_t d = 0;
  for (uint8_t i = 0; i < 16; i++) {
    r = r * 1664525UL + 1013904223UL;
    if ((i & 7) == 0) d = ((r >> 20) & 3) == 0 ? 4 : 0;
    else              d = (int8_t)constrain((int)d + (int)((r >> 24) % 5) - 2, -2, 9);
    ch2TrngDeg[i] = d;
  }
  ch2TrngReady = true;
}

// Nearest in-scale semitone to a target interval — so "3RD"/"5TH" (and the
// ARP/WALK cycles built on them) are always consonant in the CURRENT scale:
// major 3rd in MAJ, minor 3rd in MIN, the P4 blues gives you instead of a
// 3rd, etc. Chromatic now uses the pattern-inferred scale (see above).
static int8_t ch2NearestScaleSemi(int8_t target) {
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  int8_t best = 0; int bestD = 127;
  for (uint8_t k = 0; k < L; k++) {
    int d = abs((int)sc[k] - (int)target);
    if (d < bestD) { bestD = d; best = (int8_t)sc[k]; }
  }
  return best;
}

// Semitone offset for a KBRD key (0..CH2_KB_KEYS-1). Same relative-interval
// idea as PITCH mode (ROOT/3RD/5TH/OCT via ch2NearestScaleSemi so they stay
// consonant in the current scale), rounded out with 2ND/4TH/7TH/-OCT. This
// replaces the old "8 chromatic scale degrees" mapping — a KBRD key is now
// a CHORD TONE, so a recorded step follows key/scale changes instead of
// locking to a fixed degree.
static int16_t ch2KbIntervalSemis(uint8_t idx) {
  switch (idx) {
    default:
    case 0: return 0;                        // ROOT
    case 1: return ch2NearestScaleSemi(4);    // 3RD
    case 2: return ch2NearestScaleSemi(7);    // 5TH
    case 3: return 12;                        // OCT
    case 4: return ch2NearestScaleSemi(2);    // 2ND
    case 5: return ch2NearestScaleSemi(5);    // 4TH
    case 6: return ch2NearestScaleSemi(11);   // 7TH
    case 7: return -12;                       // -OCT
  }
}

// Semitone offset for the current PITCH mode. Advances CHRD/PDL/ECH1/WALK
// state per TRIGGER (not per step) and wraps — the agreed behavior: no
// bar reset (ch2ArpPos itself is however re-synced to ch2ArpPhase at the
// top of every pattern cycle — see the seq.cur==0 check at the
// triggerCh2Pulse call site). Core-0 only (called from advanceStep's
// trigger path), so the state needs no cross-core care.
// Only reached for the key-relative modes (3, 5, 6, 7) — modes 1,2,4 are
// the FOLLOW family and OFF (0) has its own branch (needs an absolute
// note, not a relative offset) — all handled directly in triggerCh2Pulse
// before this is ever called.
static int16_t ch2IntervalSemis() {
  // Only PDL (mode 5) is key-relative now — see CH2_VS_PITCH. Pedal-point
  // drone: mostly root with a periodic lift, root-root-5th-octave.
  int8_t fifth = ch2NearestScaleSemi(7);
  const int8_t cyc[4] = {0, 0, fifth, 12};
  int16_t sm = cyc[ch2ArpPos & 3];
  ch2ArpPos = (ch2ArpPos + 1) & 3;
  return sm;
}

// Map a KBRD key (interval index 0..CH2_KB_KEYS-1, see ch2KbIntervalSemis)
// to an absolute note index in ch1's current key/scale — so the keyboard
// is always in tune and follows key AND CHORD (root/3rd/5th/etc) changes,
// not just scale changes.
// Deliberately does NOT apply HARM here (that was the first version's bug —
// this function is only reached by the RECORDED-note and live-NOTE-press
// paths, not FOLLOW or ARP/WALK, so an offset applied here was inaudible on
// any pattern using those). HARM itself is gone now, replaced by EVOLVE.
// EVOLVE's octave overlay is applied once in triggerCh2Pulse instead,
// AFTER this function returns and after the FOLLOW/ARP paths compute their
// own pitch — same single-call-site principle HARM used, but unlike HARM
// (and unlike EVOLVE v1's shadow-mutation, which only ever touched the
// recorded-note path) it now genuinely applies to every pitch path
// equally, since it's an offset added at the end rather than something
// baked into stored per-step data.
static uint8_t ch2KeyDegreeToNote(uint8_t deg) {
  // + seq.trans: KEY WALK transposes acid; recorded DRIFT notes must follow.
  int base = (int)ch2Tonic() + (int)seq.octave * 12 + (int)ch2Octave * 12;
  int note = base + (int)ch2KbIntervalSemis(deg);
  return (uint8_t)ch2Fold((int16_t)note);
}

// Full reset for DRIFT (channel 2) — same "hold pads 1+2 for ~1s" gesture
// as drums (bmDoReset) and the acid sequencer (inline FACTORY RESET
// below), but scoped to ch2 only: channel 1's pattern, drums, and the
// shared clock are all untouched — DRIFT just goes back to a blank
// pattern at its default sound/pitch/fx, same as re-entering fresh.
void ch2DoReset() {
  for (uint8_t i = 0; i < NUM_STEPS; i++) { ch2Steps[i] = false; ch2StepNote[i] = CH2_STEP_NONE; }
  ch2Octave      = -1;
  ch2DetuneCents = 18;
  ch2Sound       = 0;
  ch2Amount      = 128;
  ch2PitchMode   = 4;            // FOLW
  ch2DecaySel    = 4;
  ch2EnvMLive    = 0;           // back to the default 400ms decay
  ch2DcyDisplay  = 512;
  ch2SyncDisplays();
  ch2EchoSel     = 0;
  ch2VerbSel     = 0;
  ch2AutoClear();
  ch2ApplyEcho();               // republish so a live echo tail doesn't linger stale
  funcMode   = false;
  ch2FuncSel = 255;
  ch2EvolSel = 0; ch2EvoResetCadence();     // a reset stops EVOLVE and returns it to root
  ch2XposeSemis = 0; ch2XposeKey = -1;      // and drops any live transpose
  ui.dirty = true; ui.fullDirty = true; ui.infoDirty = true;
}

// Poll-based live gestures for the ch2 top row. This reads the PHYSICAL pad
// state rather than hooking press/release because the top row dispatches
// unevenly — pads 3-6 apply on PRESS while 1/2/7/8 defer to RELEASE (they
// double as the PLAY/FUNC chord pads). A poll sees all eight identically and
// can measure hold duration, which neither dispatch path can. Called once per
// updateControl() pass, after the pad scan.
void ch2PollLiveGestures() {
  // Keep the flash animation moving. Pure elapsed-time state — nothing here
  // blocks — but SOMETHING has to keep asking for a repaint while a pulse is
  // mid-flight, or the tile would just sit at whichever colour happened to
  // be on screen when the last unrelated redraw fired. (HARM used to have a
  // second, longer commit-flash pair here too — EVOLVE is a plain tap-select
  // page like ECHO/VERB, nothing to commit, so just EUC's remains.)
  if (ch2EucFlashTile >= 0) {
    if (millis() - ch2EucFlashMs >= CH2_EUC_FLASH_MS) ch2EucFlashTile = -1;
    ui.valDirty = true;
  }

  // Any exit from the ch2 FUNC pages drops the transpose — otherwise a
  // held key at the moment you leave would leave DRIFT stuck off-key.
  if (!ch2EditMode || !funcMode) {
    if (ch2XposeSemis || ch2XposeKey >= 0) {
      gCh2NotePressMs = 0;   // same reason as the release branch below
      ui.dirty = true; ui.valDirty = true;
    }
    ch2XposeSemis = 0; ch2XposeKey = -1; ch2GestPad = -1; ch2GestArmed = false;
    return;
  }

  int8_t held = -1;
  for (uint8_t i = 0; i < CH2_KB_KEYS; i++) if (pState[i]) { held = (int8_t)i; break; }

  if (held < 0) {                       // nothing held — release the gesture
    // EUC tap = LOAD. Deferred to release for the same reason HARM's old
    // manual-select used to be: the top row dispatches unevenly (pads 3-6
    // on press, 1/2/7/8 on release), so only release can tell a genuine
    // tap from the start of a hold. !ch2GestArmed means the hold-to-save
    // branch below did NOT fire for this press, so it's a genuine tap.
    // (EVOLVE, unlike HARM, doesn't need a release-deferred branch here at
    // all — it's a plain tap-select page like ECHO/VERB, dispatched
    // through the ordinary ch2FuncApply path, no hold gesture of its own.)
    if (ch2FuncSel == 5 && ch2GestPad >= 0 && !ch2GestArmed) {
      undoCapture(); ch2LoadEucSlot((uint8_t)ch2GestPad); undoMark();
      ui.dirty = true; ui.valDirty = true; ui.barDirty = true;
    }
    if (ch2XposeSemis || ch2XposeKey >= 0) {
      // A transpose hold just ended. Expire the press-flash as well, or the
      // value strip keeps showing the key you were HOLDING for whatever is
      // left of its 1s window instead of reverting to the step's recorded
      // note. gCh2NotePressMs was stamped back on the PRESS, so a hold of
      // ~180ms-1s got released with the flash still live — which is exactly
      // why this looked intermittent: hold past 1s and the flash had already
      // expired on its own, so those releases reverted correctly. Only
      // cleared when a transpose actually engaged; a quick record-tap never
      // reaches the 180ms threshold and keeps its full "just picked" flash.
      gCh2NotePressMs = 0;
      ui.dirty = true; ui.valDirty = true;
    }
    ch2XposeSemis = 0; ch2XposeKey = -1; ch2GestPad = -1; ch2GestArmed = false;
    return;
  }

  uint32_t now = millis();
  if (held != ch2GestPad) {             // new pad — restart the hold timer
    ch2GestPad = held; ch2GestSince = now; ch2GestArmed = false;
    ch2XposeSemis = 0; ch2XposeKey = -1;
    // NOTE's press-flash (formerly slot 2) lived here — gone with the page.
    // PITCH (now slot 2) is a plain tap-select page, no gesture polling needed.
  }
  // PAD_PLAY_A/PAD_PLAY_B (pads 1+2) double as tiles S1/S2 on this same
  // gesture tracker. A two-finger PLAY/STOP release lands asynchronously —
  // the first pad up drops out of `held`, and the loop above picks up the
  // still-down second pad as if it were a brand-new press, arming a tap
  // that fires the instant it releases too. pChord[] stays true for
  // whichever PLAY pad hasn't released yet for exactly this window, so use
  // it to latch suppression instead: once any part of a PLAY chord touches
  // this press, ch2GestArmed stays true for the rest of it, blocking the
  // tap-load/select AND the hold-save below for PATT specifically — the
  // only page below still driven by this poll's tap/hold logic. (EVOLVE,
  // unlike HARM before it, doesn't need this: it dispatches through the
  // plain ch2FuncApply tap path, same as ECHO/VERB, so pads 1/2 landing
  // async here doesn't affect it at all.) A genuine solo tap or hold on
  // S1/S2 (PAD_PLAY_B never joins) never sees pChord[held] true, so it's
  // unaffected.
  if (held >= 0 && pChord[held]) ch2GestArmed = true;
  uint32_t heldMs = now - ch2GestSince;

  // EUC page: long-hold a tile to SAVE whatever pattern is currently
  // painted into ch2Steps as that slot's custom pattern (overwriting
  // whatever was there before — blank or a previous save). ch2GestArmed
  // suppresses the tap-load handled in the release branch above, so a
  // hold never also fires a load on release.
  if (ch2FuncSel == 5 && !ch2GestArmed && heldMs >= CH2_EUC_SAVE_HOLD_MS) {
    ch2GestArmed = true;
    uint16_t bits = 0;
    for (uint8_t i = 0; i < NUM_STEPS; i++) if (ch2Steps[i]) bits |= (uint16_t)1 << i;
    ch2EucCustom[held]  = bits;
    ch2EucSavedMask    |= (uint8_t)(1 << held);
    ch2EucSel           = held;
    ch2EucFlashTile     = (int8_t)held;
    ch2EucFlashMs       = now;
    saveCh2EucSlots();
    ui.dirty = true; ui.valDirty = true; ui.barDirty = true;
  }
}

// Play DRIFT immediately at a NOTE key (live audition) and, if the
// sequencer is running, RECORD it onto the step NEAREST the playhead —
// play a few notes while it loops and the pattern remembers them. Also
// flashes the pressed key in the value strip for ~1s (gCh2NotePressMs)
// so you can SEE what you just picked, independent of playhead tracking.
// (gCh2NotePressMs / gCh2NotePressIdx are declared up with the ch2 live
// gesture state, since ch2PollLiveGestures() also writes them.)
// Nearest-step quantize: a press near the END of the current step's
// window (>60% elapsed) almost always MEANT the step about to start —
// human reaction time to what you hear lands late, not early. Pushing
// it forward in that window makes "hit exactly when you want" far more
// forgiving without adding any perceptible lag when you nail it. Shared
// by NOTE recording and REC automation recording.
uint8_t ch2QuantizedTargetStep() {
  uint8_t target = seq.cur;
  if (seq.interval > 0) {
    uint32_t elapsed = micros() - seq.lastUs;
    if (elapsed * 10 > (uint32_t)seq.interval * 6) target = (seq.cur + 1) % seq.len;
  }
  return target;
}

void ch2NotePlay(uint8_t idx) {
  ch2KbNoteOverride = (int16_t)ch2KeyDegreeToNote(idx);  // triggerCh2Pulse reads this once
  triggerCh2Pulse();
  ch2KbNoteOverride = -1;
  gCh2NotePressMs  = millis();
  gCh2NotePressIdx = idx;
  ui.dirty = true; ui.valDirty = true;   // redraw the value strip NOW — this is
                                          // the actual fix: without valDirty the
                                          // press-flash below never got drawn
  if (seqIsRunningForDisplay()) {
    uint8_t target = ch2QuantizedTargetStep();
    // Clobber policy: overwriting the step you're AIMING at (seq.cur) is
    // intended overdub — the last note you played on it wins. But the
    // forward quantize (target = cur+1) exists only to catch a late reaction
    // onto an UPCOMING step; it must not silently overwrite a note already
    // recorded there. If it bumped us forward onto an occupied step, fall
    // back to seq.cur rather than steal a note we weren't aiming at.
    if (target != seq.cur && ch2StepNote[target] != CH2_STEP_NONE)
      target = seq.cur;
    ch2Steps[target]    = true;
    ch2StepNote[target] = (int8_t)idx;
    if (ch2EvolSel) ch2EvoResetCadence();   // recording snaps EVOLVE back to root —
                                             // a stale extra-step index could point
                                             // at a step whose content just changed
    ui.dirty = true; ui.editDirty = true; ui.editStep = target;
  }
}

// Staged DRIFT notes for the timing engine (ring; a slot is consumed well
// before it can come round again — at most a few notes per step).
#define CH2_TRIG_SLOTS 8
struct Ch2Trig { uint32_t phaseInc, detune, lfsr; uint16_t ksDelay, envM, click; uint8_t noiseIdx, pluck, amt; };
Ch2Trig ch2TrigStage[CH2_TRIG_SLOTS];
uint8_t ch2TrigW = 0;

void triggerCh2Pulse() {
  int16_t idx2;
  if (ch2KbNoteOverride >= 0) {
    // Live NOTE press — exact note, bypasses PITCH mode entirely.
    idx2 = ch2KbNoteOverride;
  } else if (ch2EvoNoteAt(seq.cur) != CH2_STEP_NONE) {
    // This step has a RECORDED note (or, under EVOLVE ROTA, the rotated
    // step's recorded note — see ch2EvoNoteAt). Overrides PITCH mode.
    idx2 = (int16_t)ch2KeyDegreeToNote((uint8_t)ch2EvoNoteAt(seq.cur));
  } else if (ch2PitchMode == 5) {
    // PDL — key-relative drone, deliberately in the LOW register (unison with
    // acid's root), where a pedal belongs. ch2Tonic() includes seq.trans so
    // it follows KEY WALK.
    idx2 = ch2Tonic() + (int16_t)seq.octave * 12 + (int16_t)ch2Octave * 12
         + ch2IntervalSemis();
  } else {
    // Everything else is FOLW-based: start from the note acid last actually
    // SOUNDED (gLastCh1Note, captured in triggerNote so it includes ratchets
    // and FX pitches), falling back to the pattern's own note when acid is
    // stopped or hasn't played yet.
    int16_t src = (gLastCh1Note >= 0)
                ? gLastCh1Note
                : (int16_t)constrain((int)scaleNote(seq.cur) + acidTrans(), 0, 59);
    switch (ch2PitchMode) {
      case 0:                                    // OCTF — octave bounce
        idx2 = src + ((ch2ArpPos & 1) ? 12 : 0);
        ch2ArpPos = (ch2ArpPos + 1) & 1;
        break;
      case 1: {                                  // CNTR — contrary motion
        int16_t out;
        if (ch2CntrSrc < 0) out = src;           // cycle start: unison
        else {
          int16_t dd = ch2DegreeOf(src) - ch2DegreeOf(ch2CntrSrc);
          out = ch2DiatonicStep(ch2CntrOut, (int8_t)constrain(-dd, -14, 14));
          while (out > src + 12) out -= 12;      // keep it within an octave of acid
          while (out < src - 12) out += 12;
        }
        ch2CntrSrc = src; ch2CntrOut = out;
        idx2 = out;
      } break;
      case 2:                                    // HARM — diatonic 3rd (6th on alternate bars)
        idx2 = ch2DiatonicStep(src, ((ch2BarSteps >> 4) & 1) ? 5 : 2);
        break;
      case 3: {                                  // FARP — triad on acid's note
        static const int8_t ARP[4] = {0, 2, 4, 7};   // root, 3rd, 5th, octave (degrees)
        idx2 = ch2DiatonicStep(src, ARP[ch2ArpPos & 3]);
        ch2ArpPos = (ch2ArpPos + 1) & 3;
      } break;
      case 6:                                    // CANN — acid two steps ago
        idx2 = (gCanonPrev >= 0) ? gCanonPrev : src;
        break;
      case 7: {                                  // TRNG — locked random hook
        if (!ch2TrngReady) ch2TrngGenerate(ch2TrngSeed);
        // Same register as the follow modes (acid's octave), so swapping
        // between FOLW and TRNG doesn't jump an octave.
        int16_t base = ch2Tonic() + (int16_t)seq.octave * 12 + 12;
        idx2 = ch2DegreeNote(ch2TrngDeg[seq.cur & 15], base);
      } break;
      default: idx2 = src; break;                // 4 FOLW
    }
    idx2 += (int16_t)ch2Octave * 12;
  }
  // EVOLVE pitch overlays (not for a live NOTE press — that's your hands).
  if (ch2KbNoteOverride < 0) {
    if (ch2EvoIsFillStep(seq.cur)) {
      // FILL: scale run up from wherever DRIFT last was, one degree a step.
      if (ch2EvoFillBase < 0)
        ch2EvoFillBase = (ch2LastOutIdx >= 0) ? ch2LastOutIdx : idx2;
      idx2 = ch2DiatonicStep(ch2EvoFillBase, (int8_t)(seq.cur - (seq.len - 4) + 1));
    } else if (ch2EvoIs(CH2_EVO_ANSW)) {
      idx2 = ch2DiatonicStep(idx2, ch2EvoDegShift);   // the answer phrase
    }
  }
  // Live transpose from a held KBRD key. Not applied to a live NOTE press
  // (that IS the note you pressed — shifting it would double-count).
  if (ch2KbNoteOverride < 0) idx2 += ch2XposeSemis;
  idx2 = ch2Fold(idx2);   // fold by octaves — clamping collapsed notes onto one pitch
  ch2LastOutIdx = idx2;   // FILL climbs from here

  uint16_t f2 = noteFreq[idx2] / 2;

  // NOTE: DTSQR used to bake its cents-detune into f2 here (one mistuned
  // oscillator). It is now a true TWO-oscillator engine like UNISN —
  // osc 1 at pitch, osc 2 derived live via ch2DetuneRatioQ16 — so the
  // trigger-side offset is gone. Both dual-voice engines (DTSQR, UNISN)
  // leave f2/ch2PhaseInc at true pitch; anything else would put osc 1
  // sharp of ch1 and osc 2 sharp of THAT.

  // TIMING ENGINE: everything this note does to the audio state is STAGED
  // below and applied by the rendering core on the exact sample it's due
  // (ch2ApplyStaged), instead of being written into live state core 1 is
  // rendering from. Same values, same order as before.
  Ch2Trig& tg = ch2TrigStage[ch2TrigW];
  tg.phaseInc = (uint32_t)(((uint64_t)f2 << 32) / AUDIO_RATE);

  // UNISN's second voice, computed as phase2 = ch2Phase * ratio each sample
  // (see bmFillDrumBuffer) rather than a separate accumulator — exact and
  // one less piece of cross-core state to keep in sync.
  // Detune is LIVE on the RES pot again, but ONLY while DTSQR/UNISN is the
  // selected engine (see the pot read). For the other six engines RES
  // drives AMOUNT instead and ch2DetuneCents just holds its last value —
  // harmless, since only these two engines read the ratio.
  tg.detune = (uint32_t)(65536 + ((uint32_t)65536 * (uint32_t)ch2DetuneCents) / 1731);

  // CLICK's noise-burst attack — length scales with ch2Amount so the DCY
  // pot controls "how much click" live. Zero for every other engine, so
  // this is a no-op there.
  // 6.4: square law, 2 samples (a tick) .. 400 (~24 ms, a chiff).
  tg.click    = (ch2Sound == 4) ? (uint16_t)(2 + ((uint32_t)ch2Amount * ch2Amount * (CH2_CLICK_LEN_MAX - 2)) / 65025UL) : 0;
  tg.amt      = ch2Amount;   // DTSQR / UNISN: start phase of voices 2/3
  tg.noiseIdx = (uint8_t)(millis() & 0x3F);  // cheap re-seed so repeated hits don't sound identical

  // SND2 engines' own state — reset unconditionally regardless of which
  // engine is selected, same as ch2ClickCount effectively is above; cheap,
  // and harmless for the 7 engines that don't read them.
  // (SUBDIV flip, CRUSH counter: reset in ch2ApplyStaged)
  // ARPG: step starts at 2, NOT 0. The counter also starts at 0, so the very
  // first sample of a note takes the "advance" branch — from step 0 that
  // landed on step 1, i.e. every note began on the FIFTH instead of the root.
  // Starting at 2 means the first advance wraps to 0 and the note opens on
  // the root, which is what an arpeggio is supposed to do.
  // (ARPG / GONG / VOWEL / GATE resets: in ch2ApplyStaged)
  // NOIZ: re-seed per hit so repeated notes aren't bit-identical, but never
  // to 0 — an xorshift register seeded 0 is a fixed point and outputs
  // silence forever. OR in a constant so the millis() term can't zero it.
  tg.lfsr = (uint32_t)millis() | 0x9E3779B9UL;   // (NOIZ filter + clock reset: in ch2ApplyStaged)

  ch2ApplyEcho();    // retune echo to the current tempo — see ch2ApplyEcho()

  // PLUK: string period for this note. Delay = fs/f minus the loop
  // averager's half sample. Strings above 1.6kHz pluck an octave lower —
  // a 6-8 sample loop can't hold pitch (Drift.ino case 10). Raised BEFORE
  // ch2Env below so core 1 never renders the new note from the old string.
  tg.pluck = 0;
  if (ch2Sound == 10) {
    uint32_t fk = f2 ? f2 : 1;
    while (fk > 1600) fk >>= 1;
    uint32_t dq = ((uint32_t)AUDIO_RATE * 256UL) / fk - 128;
    tg.ksDelay = (uint16_t)constrain(dq, (uint32_t)512, (uint32_t)(254 * 256));
    tg.pluck   = 1;
  }

  // (ch2Env = full level on trigger: in ch2ApplyStaged)
  // Decay time now comes from the CH2 FUNC DCY page (8 fixed presets,
  // 25ms..2s — reaching click and drone extremes the old 80-500ms pot
  // sweep never could). BEHAVIOR CHANGE, deliberate: ch2Amount (DCY pot)
  // no longer alters pulse length — it previously double-dutied as BOTH
  // decay time and per-engine character, so e.g. raising FM brightness
  // also lengthened the pulse. Amount is now pure engine character.
  // Table is precomputed (see CH2_ENVM) — no per-trigger expf().
  // Decay is now a LIVE pot (pot 3), computed in updateControl into
  // ch2EnvMLive — no longer the DCY FUNC preset table. That FUNC slot is
  // freed (next feature). Fallback to the mid table entry if the pot
  // path hasn't run yet (first trigger at boot before any control pass).
  tg.envM = ch2EnvMLive ? ch2EnvMLive : CH2_ENVM[4];

  aqPush(2 /*AEV_CH2*/, evNowT() + (gEvTValid ? gSynthSwingOffUs : 0), ch2TrigW, 0, 0);   // step notes swing, live NOTE presses don't
  ch2TrigW = (uint8_t)((ch2TrigW + 1) & (CH2_TRIG_SLOTS - 1));
}

// Rendering core: apply a staged DRIFT note at its sample. Same writes, same
// order as triggerCh2Pulse() used to make directly (PLUK's string period
// before ch2Env, so the new note never renders from the old string).
void __not_in_flash_func(ch2ApplyStaged)(uint8_t slot) {
  const Ch2Trig& tg = ch2TrigStage[slot & (CH2_TRIG_SLOTS - 1)];
  ch2PhaseInc       = tg.phaseInc;
  ch2Phase          = 0;          // restart phase for a clean attack transient
  ch2DetuneRatioQ16 = tg.detune;
  ch2ClickCount     = tg.click;
  ch2ClickLen       = tg.click ? tg.click : 1;
  ch2Phase2         = (uint32_t)tg.amt << 22;            // DTSQR/UNISN: 0 at AMT 0 (one voice), 1/4 cycle at max
  ch2Phase3         = (uint32_t)0 - ((uint32_t)tg.amt << 21);
  ch2NoiseIdx       = tg.noiseIdx;
  ch2SubDivFlip     = 0;          // SUBDIV starts each note on the low half
  ch2CrushCtr       = 0;          // CRUSH recomputes immediately
  ch2ArpgPhase = 0; ch2ArpgStep = 2; ch2ArpgCtr = 0;   // ARPG opens on the root (see note above)
  ch2GongIdx        = 0xFFFF;     // GONG's independent index decay starts at full
  ch2VowP1 = 0; ch2VowP2 = 0;     // VOWEL formants restart
  ch2GatePhase      = 0;          // GATE opens un-chopped
  ch2NoiseLfsr      = tg.lfsr;    // never 0 (OR'd constant)
  ch2NoiseLp        = 0;
  ch2NoisePhase     = 0;
  if (tg.pluck) { ch2KsDelayQ8 = tg.ksDelay; ch2KsPluck = true; }
  ch2Env            = 0xFFFF;     // full level
  ch2EnvM           = tg.envM;
}

// =====================================================================
// KEY WALK
// =====================================================================
// Called at every pattern start once armed, with the bar number since the
// walk began. Sets kwOffset / kwRot / MUTA state for the coming pass.
static void kwOnLoopStart(uint16_t bar) {
  const bool    newBar = (bar != kwLastBar);
  const uint8_t b4     = bar & 3;
  kwLastBar = bar;
  kwRot = 0; kwMutLive = false;
  switch (kwMode) {
    case 1:  // BNCE
      kwOffset = ((bar >> 1) & 1) ? 2 : 0;
      break;
    case 2: { // PROG  i -> VI -> VII -> i (down a M3 / down a tone keeps the register put)
      static const int8_t P[4] = {0, -4, -2, 0};
      kwOffset = P[(bar >> 1) & 3];
    } break;
    case 3:  // TURN
      kwOffset = (b4 == 3) ? 5 : 0;
      break;
    case 4: { // LIFT
      int8_t o = (b4 == 3) ? 12 : 0;
      if (o == 0 && kwOffset == 12) kwForceGlide = true;   // slide back down into bar 1
      kwOffset = o;
    } break;
    case 5:  // ROTA
      kwOffset = 0;
      if (b4 == 3) kwRot = (seq.len >= 8) ? 4 : (seq.len / 2);
      break;
    case 6:  // MUTA
      kwOffset = 0;
      if (b4 == 3) break;                                   // bar 4: the original, untouched
      if (newBar && b4 == 0) for (uint8_t i = 0; i < 16; i++) kwMut[i] = 0;   // fresh cycle
      { // 1-2 nudges per pass, on steps that actually play
        uint8_t actv[16], n = 0;
        for (uint8_t i = 0; i < seq.len && i < 16; i++) if (seq.steps[i].active) actv[n++] = i;
        uint8_t k = 1 + (uint8_t)random(2);
        while (n && k--) {
          uint8_t i = actv[random(n)];
          if (random(4) == 0) kwMut[i] = (kwMut[i] == 12) ? 0 : 12;            // octave flip
          else {
            int v = (kwMut[i] == 12 ? 0 : kwMut[i]) + (random(2) ? 1 : -1);  // scale step
            kwMut[i] = (int8_t)constrain(v, -2, 2);
          }
        }
      }
      kwMutLive = true;
      break;
    case 7:  // RND
      if ((bar >> 1) & 1) {
        if (newBar && (bar & 1) == 0) {                      // entering an away-phase
          static const int8_t D[4] = {5, -5, -2, 3};
          kwRndDest = D[random(4)];
        }
        kwOffset = kwRndDest;
      } else kwOffset = 0;
      break;
    default:
      kwOffset = 0;
      break;
  }
  ui.dirty = true;
}

// Once per advanceStep, after seq.cur has moved to the step about to play.
static void kwTick() {
  const bool    loopStart = gPatLoopStart;   // first step of a PAT> cycle (see patStepAt)
  if (!kwArmed) {
    if (!loopStart) return;            // wait for the riff's own beat 1
    kwArmed = true; kwClock = 0;
  }
  if (loopStart) kwOnLoopStart(kwClock / 16);
  // LIFT: accent the downbeats of the octave bar
  if (kwMode == 4 && kwOffset == 12 && (kwClock & 3) == 0) kwForceAccent = true;
  kwClock++;
}

// =====================================================================
// STEP ADVANCE
// =====================================================================
// Step for play position t (0 = first step after a restart), and whether t is
// the first step of a cycle. Every cycle length below is a whole number of
// steps that lines up with the bar for the usual lengths (8 or 16):
//   FWD/ALT/REV/SKIP3/RND: len   SKIP2: len/2 (rounded up)
//   CW: 16 (pads 1-8 and back)   PING: 2*len
// CW and PING play their end steps twice (1..8,8..1 / 1..16,16..1). Without
// the repeat their cycles were 14 and 30 steps, so they slid 2 steps against
// the drums every cycle and never sat on the beat.
static uint8_t patStepAt(uint32_t t, bool* loopStart) {
  const uint8_t len  = seq.len ? seq.len : 1;
  const uint8_t last = len - 1;
  uint16_t per = len;
  uint8_t  s   = 0;
  switch (rrMode) {
    case 1: {  // CW — pads 1-8 and back, regardless of seq.len
      per = 16;
      const uint8_t k = (uint8_t)(t % 16);
      s = (k < 8) ? k : (uint8_t)(15 - k);
      break;
    }
    case 2: {  // ALT — odd steps first (1,3,5..), then even (2,4,6..)
      const uint8_t k  = (uint8_t)(t % len);
      const uint8_t ne = (uint8_t)((len + 1) / 2);
      s = (k < ne) ? (uint8_t)(2 * k) : (uint8_t)(2 * (k - ne) + 1);
      break;
    }
    case 3:    // REV
      s = (uint8_t)(last - (t % len));
      break;
    case 4:    // SKIP2 — every other step
      per = (uint16_t)((len + 1) / 2);
      s = (uint8_t)(2 * (t % per));
      break;
    case 5:    // SKIP3 — every third step, wrapping round the pattern
      s = (uint8_t)((3u * (uint32_t)(t % len)) % len);
      break;
    case 6: {  // PING — 1..len, len..1
      if (len == 1) { per = 1; s = 0; break; }
      per = (uint16_t)(2 * len);
      const uint16_t k = (uint16_t)(t % per);
      s = (k < len) ? (uint8_t)k : (uint8_t)(per - 1 - k);
      break;
    }
    case 7: {  // RND — random active step; the cycle is still len steps long
      uint8_t actv[16]; uint8_t n = 0;
      for (uint8_t i = 0; i < len; i++) if (seq.steps[i].active) actv[n++] = i;
      if (n == 0) { s = seq.cur; break; }
      s = actv[random(n)];
      if (s == seq.cur && n > 1) s = actv[random(n)];
      break;
    }
    default:   // FWD
      s = (uint8_t)(t % len);
      break;
  }
  *loopStart = (t % per) == 0;
  return s;
}

uint8_t nextPatStep() {
  bool ls;
  const uint8_t s = patStepAt(gPatPos, &ls);
  gPatLoopStart = ls;
  gPatPos++;
  return s;
}

// Before the first pattern start after PLAY (gPassArmed false) we're in a
// partial pass — treat it as bar 1.
static bool acidCondPasses(uint8_t c) {
  const uint16_t p = gPassArmed ? gPass : 0;
  switch (c & 3) {
    case 1:  return (p & 3) != 3;   // NOT4
    case 2:  return (p & 1) == 1;   // 1:2 — the 2nd of every pair
    case 3:  return (p & 3) == 3;   // 4:4 — bar 4 only
    default: return true;           // ALL
  }
}

void advanceStep() {
  uint8_t prevCur = seq.cur;
  seq.cur = nextPatStep();
  // CANN history — see gCanonPrev. gLastCh1Note here = what acid had sounded
  // by the end of the previous step.
  gCanonPrev = gCanonCur;
  gCanonCur  = (gLastCh1Note >= 0) ? gLastCh1Note
             : (int16_t)constrain((int)scaleNote(prevCur) + acidTrans(), 0, 59);
  // Drum triggers always fire when the clock ticks — bmTriggerStep() gates
  // internally on bmPlaying so silent when drums are stopped.
  bmTriggerStep(seq.cur);

  // CHANNEL 2: fires on its own step pattern, independent of whatever
  // channel 1 is doing on this same step (it always follows channel 1's
  // current step position/length/order exactly — no note of its own,
  // just rhythm — see triggerCh2Pulse()'s comment for why).
  // NOTE page: only poke the value strip while the "CLEARED" flash is
  // actually up, so it can time itself out. Repainting EVERY step (the
  // old behavior) redrew all 8 tiles several times a second — that was
  // the visible flashing. The key labels are static and don't need a
  // per-step refresh; a live key press already sets valDirty itself.
  // REC page: refresh while armed (banner tracks arm state + lit lanes) and
  // during its clear-flash. Cheap single-banner redraw, not the tile loop.
  // Only when what the banner SHOWS changes — it used to repaint every step
  // while recording, which is pointless SPI work on the audio core.
  if (ch2EditMode && funcMode && ch2FuncSel == 7) {
    static uint16_t lastSig = 0xFFFF;
    const bool clr = gCh2RecClrFlashMs && (millis() - gCh2RecClrFlashMs) < 700;
    const uint16_t sig = (uint16_t)((ch2Recording ? 1 : 0) | (clr ? 2 : 0) | ((ch2AutoRec & 7) << 2) |
                                    ((ch2RecActive & 7) << 5) | ((uint16_t)ch2AutoBars << 8));
    if (sig != lastSig) { lastSig = sig; ui.valDirty = true; }
  }
  // REC automation — replay whatever was recorded onto THIS step, before
  // the normal ch2 hit, regardless of which function page happens to be
  //
  // A play flag is REQUIRED here, not just "DRIFT exists". advanceStep()
  // ticks whenever seq.running is true, so with no gate at all DRIFT would
  // fire on any tick — drum- or acid-driven — whether or not it was ever
  // told to play. This matches how drums already work: bmTriggerStep()
  // gates internally on bmPlaying. Each engine checks its own play flag.
  // Gating the whole block (not just the trigger) also stops recorded pot
  // motion replaying and stops AUTO-WALK silently mutating the pattern
  // while you're stopped.
  //
  // DRIFT wants to fire exactly when its own play flag says go
  // (driftPlaying) — symmetric with acid's own gate (acidPlaying, used
  // further down in this function). ch2SynthMode is NOT part of this gate:
  // acid and DRIFT can play simultaneously now (see updateAudio()), so
  // ch2SynthMode means only "which one the pads/pots currently edit", not
  // "which one is audible" — requiring it here would silence DRIFT's notes
  // the moment you switched editing focus back to acid's screen, even
  // while it kept playing in the mix.
  bool ch2WantsToFire = driftPlaying;
  if (ch2WantsToFire) {
    // Restart the arp cycle from the current phase at the top of every
    // pattern cycle, so CHRD/PDL/INV/ECH1 repeat identically bar to bar
    // instead of drifting with the hit count (they all reuse ch2ArpPos —
    // CHRD/PDL/ECH1 as a cycle position, INV as its pivot-rotation index).
    if (seq.cur == 0) {
      ch2ArpPos = ch2ArpPhase; ch2CntrSrc = -1;   // pitch modes repeat per loop
      ch2AutoBar = (ch2AutoBar == 0xFF) ? 0 : (uint8_t)((ch2AutoBar + 1) % ch2AutoBars);  // REC bar
    }
    ch2TakeStep();                     // REC: capture this step / end or extend a take
    ch2AutoPlayback();                 // apply recorded pot motion for this step
    ch2ThrowTick();                    // EVOLVE THRW: count down / drain the echo throw
    if (ch2EvoIs(CH2_EVO_SWEL)) ch2SwelStep();   // before the hit, so it hears this step's value
    if (ch2EvoStepOn(seq.cur)) {
      triggerCh2Pulse();
      if (ch2EvoIsLastHit(seq.cur)) ch2ThrowStart();
    }
    ch2BarSteps++;

    // EVOLVE SCHEDULER — once the current segment (root or excursion) has
    // run its assigned number of bars (in real 16-step bars, same fixed
    // unit HARM's auto-walk used, independent of seq.len for the same
    // reason: a length-3 pattern laps 5.3x per 16-step bar, so counting
    // LAPS instead would make "N bars" mean something different at every
    // pattern length), flip to the other segment. ch2EvoStepsInSeg counts
    // every step UNCONDITIONALLY, but the flip itself still only ever
    // happens at seq.cur==len-1 — never mid-loop — so root/excursion
    // transitions always land on a bar boundary, same "changes land on the
    // LAST step of the pattern" timing HARM used, for the same reason: a
    // few steps late on an odd pattern length beats an audible stumble.
    if (ch2EvolSel != 0) {
      ch2EvoStepsInSeg++;
      if (seq.len && seq.cur == (uint8_t)(seq.len - 1)) {
        const Ch2EvoPreset& p = CH2_EVO_PRESET[ch2EvolSel];
        uint16_t needed = (uint16_t)(ch2EvoInExcursion ? p.excBars : p.rootBars) * 16;
        if (ch2EvoStepsInSeg >= needed) {
          ch2EvoStepsInSeg = 0;
          ch2EvoInExcursion = !ch2EvoInExcursion;
          if (ch2EvoInExcursion) ch2EvoStartExcursion(); else ch2EvoEndExcursion();
        }
      }
    }
  }


  // PATTERN CHAINING: count ticks against the *current* seq.len rather than
  // watching for seq.cur to wrap back to 0 — that wrap point isn't reliable
  // under every rrMode (RND can land on 0 at any time, PINGPONG wraps at
  // both ends), so a plain elapsed-step counter is correct regardless of
  // which play algorithm is active. Re-reads seq.len each time, so it
  // self-corrects to whichever length the newly-loaded slot uses.
  if (chainActive && chainLen > 0) {
    chainTickCount++;
    if (chainTickCount >= seq.len) {
      chainTickCount = 0;
      chainPos = (chainPos + 1 >= chainLen) ? 0 : chainPos + 1;
      gSkipMainScreenClear = true;  // already on the main screen — skip the redundant wipe
      loadPatch(chain[chainPos]);
      // Also reload DRIFT's pattern/settings for this unified slot —
      // chain[] holds indices into the same 4 unified save slots
      // loadAllFromSlot() draws from (each one holds acid + DRIFT + drums
      // together), but loadPatch() only ever touched the acid side. That
      // meant chaining built from the DRIFT screen advanced the visible
      // chain position and the acid pattern underneath just fine, but
      // DRIFT itself never budged — same sound the whole way through,
      // because nothing was ever telling it to change. loadCh2Patch()
      // already no-ops safely if this particular slot never had DRIFT
      // data saved into it (see its own ch2SlotHasData guard), so this is
      // safe to call unconditionally here regardless of which screen the
      // chain was built from. Drums deliberately NOT included — chaining
      // has never touched the drum pattern, and unlike DRIFT (which was
      // reported as silently stuck), that's not something anyone's
      // flagged as broken.
      loadCh2Patch(chain[chainPos]);
      // Force playback to the new pattern's own step 0, rather than
      // wherever seq.cur happened to be under the OLD pattern. Without
      // this, loadPatch() swaps every step's note/active/effect data but
      // leaves seq.cur untouched, so the newly-loaded pattern picks up
      // mid-way through itself instead of announcing itself from the top
      // — easy to mistake for "nothing changed", especially if that
      // carried-over position lands on a quiet or similar-sounding step.
      // Set directly to 0 (not len-1) since the note-firing code just
      // below in this same advanceStep() call reads seq.steps[seq.cur]
      // for THIS tick — we want that read to land on the new pattern's
      // first step immediately, not schedule it for next tick.
      seq.cur = 0;
      gPatPos = 1; gPatLoopStart = true;   // PAT> order restarts with the new pattern
    }
  }

  {  // pattern-pass counter for bar conditions (same start rule as the walk)
    if (gPatLoopStart) {
      if (gPassArmed) gPass++;
      else { gPassArmed = true; gPass = gPassPartial ? 1 : 0; }   // a partial first pass counts as bar 1
    } else if (!gPassArmed) gPassPartial = true;
  }
  kyStepHook();     // KEYS looper + ARP (Keys.ino) — runs on every screen
  sfxStepHook();    // SFX drum grid for SYNC (SFX.ino) — every screen
  if (kwMode > 0) kwTick();

  // Acid note logic only fires when acid is independently playing.
  // seq.running means the shared clock is ticking (either acid or drums
  // active); acidPlaying means acid should actually produce notes.
  if (!acidPlaying) { gSlideOut = false; gSlideHold = false; gAcidStepOn = false; return; }

  // ROTA plays the riff from a rotated start; everything below reads `ps`.
  const uint8_t ps = (kwRot && seq.len) ? (uint8_t)((seq.cur + kwRot) % seq.len) : seq.cur;
  Step& s = seq.steps[ps];
  gEffect     = s.effect;
  gLastStepMs = millis();

  int bn = (int)scaleNote(ps) + acidTrans();
  if (kwMutLive && kwMut[ps]) {        // MUTA: octave flip or scale-step nudge
    if (kwMut[ps] == 12) { if (bn + 12 <= 59) bn += 12; }
    else bn = ch2DiatonicStep((int16_t)bn, kwMut[ps]);
  }
  uint8_t baseNote = constrain(bn, 0, 59);
  if (s.effect == 1) baseNote = constrain((int)baseNote + 12, 0, 59);  // Oct Up
  // effect 3 = Stutter: handled in updateControl sub-step block, no pitch change here

  // Step FX v2. Timed ones (2 ratchet x2, 3 ratchet x3, 4 flip, 5 dive) do
  // their second part in acidTimedFx(); here only the note and the chance.
  uint8_t ni = baseNote;
  seq.arpPos = 0;
  if (s.effect == 5) {
    // DIVE — the step starts an octave up and dives down onto its note
    gDiveNote = baseNote;
    ni = (uint8_t)min((int)baseNote + 12, 59);
  } else if (s.effect == 7) {
    // RND NOTE — a different note of the scale on each pass (up to 3 steps
    // either way), so the riff moves but always stays in key
    ni = (uint8_t)constrain((int)ch2DiatonicStep((int16_t)baseNote, (int8_t)((int)random(7) - 3)), 0, 59);
  }

  // Bar condition: a step whose condition fails is a rest this pass — and
  // any slide waiting to land on it just ends. CHANCE (FX 6): the step plays
  // on about half of the passes, at random.
  bool plays = s.active && acidCondPasses(s.cond) && !(s.effect == 6 && random(2));
  gAcidStepOn = plays;
  gStepNote   = ni;
  gStepAcc    = s.accent || kwForceAccent;
  if (gAcidTrigCnt) { gAcidTrigCnt = 0; acidApplyTrig(); }   // a late swung note never overlaps the next step
  // acid's own step timing (FX measure from here): swung 16ths start later and
  // are shorter; the 16th before a swung one is longer.
  const uint32_t swOff = gSynthSwingOffUs;
  gAcidStepUs    = gStepTimeUs + swOff;
  gAcidStepLenUs = swOff ? seq.interval - swOff : seq.interval + gSynthSwingAmtUs;
  if (swOff) {
    // SWUNG: prepare now, apply from updateAudio() after an exact sample count.
    if (plays) {
      bool acc     = s.accent || kwForceAccent;
      bool slideIn = gSlideOut || kwForceGlide;
      acidPrepTrig(ni, acc, slideIn, gSlideOut ? gSlideOutLen : 0, s.glide);
      gSlideOut    = s.glide;
      gSlideOutLen = s.slideLen;
    } else {
      gAcidTrig.kind = 2;
      gSlideOut = false;
    }
    uint32_t n = (uint32_t)(((uint64_t)swOff * AUDIO_RATE) / 1000000UL);
    gAcidTrigCnt = (uint16_t)(n ? (n > 65535 ? 65535 : n) : 1);
  } else {
  if (plays) {
    bool acc     = s.accent || kwForceAccent;
    bool slideIn = gSlideOut || kwForceGlide;
    triggerNote(ni, acc, slideIn, gSlideOut ? gSlideOutLen : 0);
    gSlideOut    = s.glide;
    gSlideOutLen = s.slideLen;
  } else {
    gVolSub   = 500;
    gSlideOut = false;
  }
  gSlideHold = gSlideOut;   // hold the gate through a slide-out step
  }
  kwForceAccent = false;
  kwForceGlide  = false;

  ui.dirty = true;
  ui.barDirty = true;
}

// =====================================================================
// PAD HANDLERS
// =====================================================================
void doPadPress(uint8_t p) {
  if (p < NUM_STEPS) { ui.editStep = p; ui.dirty = true; }
}

void doPadRelease(uint8_t p) {
  if (p < NUM_STEPS) {
    if (!pNoteEdit[p] && !pStepEdit[p] && !pLong[p]) {
      seq.steps[p].active = !seq.steps[p].active;
      ui.editStep = p; ui.dirty = true; ui.editDirty = true;
    } else if (pHoldArmed[p] && !pNoteEdit[p] && !pStepEdit[p]) {
      // Held past LG and no pot touched → accent. Fires on RELEASE (not at
      // the threshold) so a hold that turns into a RES/DCY edit after the
      // threshold doesn't also flip accent behind your back.
      doPadLong(p);
    } else if (pStepEdit[p] || pNoteEdit[p]) {
      ui.editStep = p; ui.dirty = true; ui.editDirty = true;   // drop the edit overlay
    }
  }
  pNoteEdit[p] = false; pLastPotStep[p] = 255;
  if (p < 16) { pStepEdit[p] = 0; pHoldArmed[p] = false; }
}

void doPadLong(uint8_t p) {
  if (p >= NUM_STEPS) return;
  Step& s = seq.steps[p];
  ui.editStep = p;
  // Hold-and-release = accent, every time. Slide and bar condition have their own
  // hold+pot gestures (RES / DCY) — no hidden alternating cycle any more.
  s.accent = !s.accent;
  ui.dirty = true; ui.editDirty = true;
}

// =====================================================================
// PATCH SAVE / LOAD
// =====================================================================
// Fill / apply split out so the LIVE session block (power-on restore) can use
// exactly the slot format. savePatch()/loadPatch() behave as before.
void patchFill(Patch& p) {
  memset(&p, 0, sizeof p);
  p.valid = PATCH_VALID;
  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    p.note[i]   = seq.steps[i].note;
    // bit0 active  bit1 accent  bit2 slide-out  bits3-4 slide length
    // bits5-6 bar condition  bit7 = v6 format (slide-OUT semantics). Pre-v6
    // saves have bit7 clear and are converted on load.
    p.flags[i]  = (seq.steps[i].active ? 1 : 0)
                | (seq.steps[i].accent ? 2 : 0)
                | (seq.steps[i].glide  ? 4 : 0)
                | ((seq.steps[i].slideLen & 3) << 3)
                | ((seq.steps[i].cond   & 3) << 5)
                | 0x80;
    p.effect[i] = seq.steps[i].effect;
  }
  p.key    = seq.key;    p.scale   = seq.scale;
  p.sound  = seq.sound;  p.octave  = seq.octave;
  p.len    = seq.len;    p.trans   = seq.trans;
  p.algo   = seq.algo;   p.tempo   = seq.tempo;
  p.kwMode = kwMode | 0x80;   // 0x80 = walk v2 numbering (see KEY WALK)
  p.rrMode = rrMode | (acidPlaying ? PATCH_PLAYING_BIT : 0);
}

void savePatch(uint8_t slot) {
  if (slot >= NUM_SLOTS) return;
  Patch p;
  patchFill(p);
  EEPROM.put(SLOT_ADDR(slot), p);
  // Acid save writes the acid slot ONLY. Drum patterns live in their own
  // EEPROM region and are saved exclusively from drum mode. Acid and drum
  // slots are fully independent even when they share a slot number.
  saveCommit = true; gSaveReqMs = millis();
  slotHasData[slot] = true;
}

void patchApply(const Patch& p) {
  riffForget();   // slot / chain / UNDO / power-on load: not in a riff any more
  // Reset key to C on load — patches store absolute notes, rootNote = origNote at key=C
  // Key can be changed after loading via FUNC→KEY
  seq.key = 0;
  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    seq.steps[i].note   = p.note[i];
    seq.rootNote[i]     = p.note[i];   // permanent C-relative store
    seq.origNote[i]     = p.note[i];   // working copy
    seq.steps[i].active = p.flags[i] & 1;
    seq.steps[i].accent = p.flags[i] & 2;
    seq.steps[i].effect = p.effect[i];
  }
  if (p.flags[0] & 0x80) {           // v6 save: slide-out + length + condition
    for (uint8_t i = 0; i < NUM_STEPS; i++) {
      seq.steps[i].glide    = p.flags[i] & 4;
      seq.steps[i].slideLen = (p.flags[i] >> 3) & 3;
      seq.steps[i].cond   = (p.flags[i] >> 5) & 3;
    }
  } else {                           // pre-v6: glide-INTO flags, no extras
    uint8_t slideIn[NUM_STEPS];
    for (uint8_t i = 0; i < NUM_STEPS; i++) {
      slideIn[i] = (p.flags[i] & 4) ? 1 : 0;
      seq.steps[i].glide = false; seq.steps[i].slideLen = 0; seq.steps[i].cond = 0;
    }
    presetSlidesToSlideOut(slideIn, p.len);
  }
  seq.key      = p.key;    seq.scale    = p.scale;
  seq.sound    = p.sound;  seq.octave   = p.octave;
  seq.len      = p.len;    seq.trans    = p.trans;
  seq.algo     = p.algo;   seq.tempo    = p.tempo;
  seq.interval = bpm2us(seq.tempo);
  // Saved notes are the WORKING notes (already shifted to p.key). rootNote
  // must be the key=C equivalent, or the next KEY change shifts them a
  // second time (saved in D, loaded, switched to E -> two semitones out).
  // Same shortest-path delta FUNC_KEY and the note editor use.
  {
    int keyDelta = (int)(seq.key % 12); if (keyDelta > 6) keyDelta -= 12;
    for (uint8_t i = 0; i < NUM_STEPS; i++)
      seq.rootNote[i] = (uint8_t)constrain((int)p.note[i] - keyDelta, 0, 59);
  }
  if (p.kwMode & 0x80) kwMode = p.kwMode & 7;
  else {                                    // v1 numbering -> nearest v2 mode
    static const uint8_t KW_V1_TO_V2[8] = {0, 3, 4, 2, 1, 2, 2, 7};
    kwMode = KW_V1_TO_V2[p.kwMode & 7];
  }
  rrMode       = constrain((uint8_t)(p.rrMode & 0x07), (uint8_t)0, (uint8_t)7);
  // Note: p.rrMode's top bit (PATCH_PLAYING_BIT) carries whether acid was
  // playing when this was saved. Deliberately NOT applied here — loadPatch()
  // is also called mid-playback by pattern chaining (loadPatch(chain[...]))
  // where forcing acidPlaying would be wrong. Only loadAllFromSlot() (the
  // actual user-facing slot-load gesture) applies it — see patchWasPlaying().
  rrPingFwd    = true;  // reset ping-pong direction so playback starts forward
  kwResync();

  noInterrupts();
  gSound     = seq.sound;
  gAcidFiltReset = true;   // filter memory cleared at the next note start (no mid-note click)
  interrupts();

  snapCacheDirty = true;
  ui.dirty=true; ui.fullDirty=true; ui.infoDirty=true;
}

void loadPatch(uint8_t slot) {
  if (slot >= NUM_SLOTS || !slotHasData[slot]) return;
  Patch p;
  EEPROM.get(SLOT_ADDR(slot), p);
  if (p.valid != PATCH_VALID) return;
  patchApply(p);
  lastLoadedSlot = (int8_t)slot;
  // Acid load restores the acid slot ONLY. Drum patterns are loaded
  // exclusively from drum mode — loading an acid slot never activates a
  // drum pattern and never overrides the tempo with a drum patch's tempo.
  ui.dirty=true; ui.fullDirty=true; ui.infoDirty=true;
}

// Was acid playing when this slot was saved? Reads PATCH_PLAYING_BIT out of
// the saved rrMode byte. Used only by loadAllFromSlot() — see the note in
// loadPatch() on why this isn't applied there directly.
bool patchWasPlaying(uint8_t slot) {
  if (slot >= NUM_SLOTS || !slotHasData[slot]) return false;
  Patch p;
  EEPROM.get(SLOT_ADDR(slot), p);
  if (p.valid != PATCH_VALID) return false;
  return (p.rrMode & PATCH_PLAYING_BIT) != 0;
}

void checkSlots() {
  for (uint8_t s = 0; s < NUM_SLOTS; s++) {
    uint8_t v;
    EEPROM.get(SLOT_ADDR(s), v);
    slotHasData[s] = (v == PATCH_VALID);
    uint8_t cv;
    EEPROM.get(CH2_SLOT_ADDR(s), cv);
    ch2SlotHasData[s] = (cv == CH2_SLOT_VALID);
  }
  bmCheckSlots();
  kyCheckSlots();
}

// =====================================================================
// DRIFT (CHANNEL 2) PER-SLOT SAVE / LOAD
// Mirrors saveCh2Settings()/loadCh2Settings() below, but reads/writes the
// per-slot region above instead of the single always-on CH2X blob. Kept
// separate from that blob on purpose: the always-on blob is DRIFT's
// "last edited" state, restored every power-on regardless of slots;
// these are DRIFT's saved state per numbered slot, only touched by the
// save/load gesture.
// =====================================================================
void ch2PatchFill(Ch2SettingsX& c) {
  memset(&c, 0, sizeof c);   // padding zeroed too: UNDO compares these with memcmp
  c.valid       = CH2_SLOT_VALID;
  c.octave      = ch2Octave;
  c.detuneCents = ch2DetuneCents;
  c.sound       = ch2Sound;
  c.amount      = ch2Amount;
  c.pitchMode   = (uint8_t)(ch2PitchMode | (ch2TrngSeed << 3));   // bits 3-7 = TRNG seed
  c.decaySel    = ch2PackDecay();   // live DCY pot value, see ch2PackDecay()
  c.steps       = 0;
  for (uint8_t i = 0; i < NUM_STEPS; i++) if (ch2Steps[i]) c.steps |= (uint16_t)1 << i;
  c.echoSel = ch2EchoSel;
  c.verbSel = ch2VerbSel;
  c.autoRec = ch2AutoRec;
  for (uint8_t L=0;L<3;L++) for (uint8_t i=0;i<NUM_STEPS;i++) c.autoVal[L][i] = ch2AutoVal[L][i];
  for (uint8_t i = 0; i < NUM_STEPS; i++) c.stepNote[i] = ch2StepNote[i];
  c.playing = driftPlaying ? 1 : 0;
}

void saveCh2Patch(uint8_t slot) {
  if (slot >= NUM_SLOTS) return;
  Ch2SettingsX c;
  ch2PatchFill(c);
  EEPROM.put(CH2_SLOT_ADDR(slot), c);
  { Ch2AutoX x; ch2AutoXFill(x); EEPROM.put(CH2AUTOX_ADDR(slot + 1), x); }   // full 4-bar REC
  ch2SlotHasData[slot] = true;
  saveCommit = true; gSaveReqMs = millis();
}

// Was DRIFT playing when this slot was saved? Used only by loadAllFromSlot()
// to force play state — deliberately NOT applied inside loadCh2Patch()
// itself, which (unlike loadPatch()) currently has no other call sites, but
// keeping the same separation-of-concerns as the acid/drum equivalents so
// a future caller doesn't inherit a surprise side effect.
bool ch2PatchWasPlaying(uint8_t slot) {
  if (slot >= NUM_SLOTS || !ch2SlotHasData[slot]) return false;
  Ch2SettingsX c;
  EEPROM.get(CH2_SLOT_ADDR(slot), c);
  if (c.valid != CH2_SLOT_VALID) return false;
  return c.playing != 0;
}

void ch2PatchApply(const Ch2SettingsX& c, const Ch2AutoX& x);
void loadCh2Patch(uint8_t slot) {
  if (slot >= NUM_SLOTS || !ch2SlotHasData[slot]) return;
  Ch2SettingsX c;
  EEPROM.get(CH2_SLOT_ADDR(slot), c);
  if (c.valid != CH2_SLOT_VALID) return;
  Ch2AutoX x; EEPROM.get(CH2AUTOX_ADDR(slot + 1), x);
  ch2PatchApply(c, x);
}
// Slot load and UNDO share this. x = the full 4-bar REC that rides with c.
void ch2PatchApply(const Ch2SettingsX& c, const Ch2AutoX& x) {
  ch2Octave      = constrain(c.octave,      (int8_t)-2,  (int8_t)2);
  ch2DetuneCents = constrain(c.detuneCents, (int16_t)0,  (int16_t)30);
  ch2Sound       = (c.sound >= CH2_NUM_SOUNDS) ? 0 : c.sound;
  ch2Amount      = c.amount;
  ch2PitchMode   = c.pitchMode & 7;
  ch2TrngSeed    = c.pitchMode >> 3;  ch2TrngGenerate(ch2TrngSeed);
  ch2DecaySel    = c.decaySel  & 7;
  ch2UnpackDecay(c.decaySel);   // restores live decay if this save carries it
  ch2EchoSel     = c.echoSel   & 7;
  ch2VerbSel     = c.verbSel   & 7;
  ch2ApplyVerb();
  ch2ApplyEcho();
  ch2AutoRec = c.autoRec;
  for (uint8_t L=0;L<3;L++) for (uint8_t i=0;i<NUM_STEPS;i++) ch2AutoVal[L][i] = c.autoVal[L][i];
  ch2AutoXApply(x);             // full 4-bar REC if this save has it (else the 16 steps above = 1 bar)
  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    ch2Steps[i]    = (c.steps >> i) & 1;
    ch2StepNote[i] = c.stepNote[i];
  }
  ch2SyncDisplays();      // bars show the LOADED sound, not the previous one
  ch2EvoResetCadence();   // loading a patch replaces the pattern out from
                           // under EVOLVE — always reset, not just when
                           // it's on, so a stale extra-step from the
                           // PREVIOUS patch can't leak in if EVOLVE gets
                           // turned on later this session.
}

// =====================================================================
// COMBINED SAVE / LOAD — one gesture, either screen, all three engines.
// Previously save/load only touched whichever engine's screen you were
// on (acid screen -> acid pattern only, drum screen -> drum beat only),
// and DRIFT wasn't part of the slot system at all. Now a single slot
// save captures acid + drums + DRIFT together, whatever each currently
// has dialled in, regardless of which screen triggered it — and load
// brings back whichever of the three actually have data in that slot.
// Called from both the acid-mode gesture handler below and the
// drum-mode one in BeatMachine2.ino.
// =====================================================================
void saveAllToSlot(uint8_t slot) {
  savePatch(slot);      // acid pattern + sound
  saveCh2Patch(slot);   // DRIFT pattern + settings
  bmSavePatch(slot);    // drum beat + kit (BeatMachine2.ino)
  kySavePatch(slot);    // KEYS sound + settings + loop (Keys.ino)
  saveCommit = true; gSaveReqMs = millis();    // flash write deferred to loop1()
  gSaveNowReq = true;                          // a slot save is deliberate: write it now, even while playing
  gSlotPendingMask |= (uint8_t)(1 << slot);   // orange dot until it reaches flash
}

void applyPlayStates(bool wantAcid, bool wantDrift, bool wantDrums);
void loadAllFromSlot(uint8_t slot) {
  undoCapture();            // 7+8+1 brings back what was here before this load
  if (slotHasData[slot])    loadPatch(slot);
  if (ch2SlotHasData[slot]) loadCh2Patch(slot);
  if (bmSlotHasData[slot])  bmLoadPatch(slot);
  if (kySlotHasData[slot])  kyLoadPatch(slot);   // before the clock decision below

  // Force each engine's play/stop state to exactly what it was when this
  // slot was saved — a saved-stopped engine goes silent even if it's
  // currently playing, and vice versa (confirmed this is what's wanted,
  // not a softer "only turn things on" version). An engine with no data
  // in this slot is left exactly as it currently is, same as the pattern
  // load above only touching engines that actually have data here.
  bool wantAcid  = slotHasData[slot]    ? patchWasPlaying(slot)    : acidPlaying;
  bool wantDrift = ch2SlotHasData[slot] ? ch2PatchWasPlaying(slot) : driftPlaying;
  bool wantDrums = bmSlotHasData[slot]  ? bmPatchWasPlaying(slot)  : bmPlaying;
  applyPlayStates(wantAcid, wantDrift, wantDrums);
  undoMark();
}

// Start/stop acid, DRIFT and drums (and the shared clock) to the wanted states.
// Used by slot load and by UNDO.
void applyPlayStates(bool wantAcid, bool wantDrift, bool wantDrums) {

  // Shared clock: wanted if ANY of the three ends up playing. Only reset
  // phase/position when actually starting it from fully stopped — mirrors
  // the exact reset done by the acid/DRIFT/drum START handlers elsewhere.
  bool clockWanted = wantAcid || wantDrift || wantDrums || kyLoopWantsClock();
  if (clockWanted && !seq.running) {
    seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync(); gStepIdx = 0;
    seq.cur = seq.len - 1; gPatPos = 0;
    seq.lastUs = micros();
    syncPulse = 0;
    if (chainActive) chainTickCount = 0;
  } else if (!clockWanted) {
    seq.running = false;
  }

  acidPlaying  = wantAcid;
  driftPlaying = wantDrift;

  // Drums: only call the start/stop helpers on an actual transition, so an
  // engine that's ALREADY in the right state doesn't get its position
  // reset for no reason (bmStartDrums() zeroes bmDrumPos etc.).
  if (wantDrums && !bmPlaying)      bmStartDrums();
  else if (!wantDrums && bmPlaying) bmStopDrums();

  ui.dirty = true; ui.fullDirty = true; ui.infoDirty = true; ui.barDirty = true;
}

// True if slot has ANY saved data — acid, DRIFT, or drums — used by both
// gesture handlers to decide "load" vs "empty slot" on a short tap.
bool comboSlotHasData(uint8_t slot) {
  if (slot >= NUM_SLOTS) return false;
  return slotHasData[slot] || ch2SlotHasData[slot] || bmSlotHasData[slot] || kySlotHasData[slot];
}

// =====================================================================
// MIX SETTINGS SAVE / LOAD — separate EEPROM slot, persists across
// pattern saves/loads and power cycles. Replaces the old accent-settings
// persistence (accent is now fixed, see ACCENT_*_FIXED above).
// =====================================================================
void mixFill(MixSettings& m) {
  memset(&m, 0, sizeof m);
  m.valid      = MIX_VALID;
  m.acidLevel  = mixAcidLevel;
  m.driftLevel = mixDriftLevel;
  m.drumLevel  = mixDrumLevel;
}
void mixApply(const MixSettings& m) {
  if (m.valid != MIX_VALID) return;
  mixAcidLevel = m.acidLevel; mixDriftLevel = m.driftLevel; mixDrumLevel = m.drumLevel;
  recomputeMixGains();
}
void mixxFill(MixExtra& x) {
  memset(&x, 0, sizeof x);
  x.valid = MIXX_VALID; x.keysLevel = mixKeysLevel; x.sfxLevel = mixSfxLevel; x.acidVol = mixAcidVol;
}
void mixxApply(const MixExtra& x) {   // older saves: no block -> KEYS/SFX at unity
  if (x.valid != MIXX_VALID) return;
  mixKeysLevel = x.keysLevel; mixSfxLevel = x.sfxLevel; mixAcidVol = x.acidVol;
  recomputeMixGains();
}
void saveMixSettings() {
  MixSettings m;
  mixFill(m);
  EEPROM.put(MIX_ADDR, m);
  MixExtra x; mixxFill(x);
  EEPROM.put(MIXX_ADDR, x);
  saveCommit = true; gSaveReqMs = millis();
}

void loadMixSettings() {
  MixSettings m;
  EEPROM.get(MIX_ADDR, m);
  if (m.valid == MIX_VALID_C8) {
    // Old layout: acid unity at 170 with a (broken) boost above it. Below
    // 170 the square-law gain depends only on level/unity, so rescaling to
    // the new unity keeps the exact same gain; at/above 170 it was never
    // louder than unity (see MIX_UNITY_ACID), so it becomes full = unity.
    m.acidLevel = (m.acidLevel >= MIX_UNITY) ? 255
                : (uint8_t)(((uint16_t)m.acidLevel * 255U + MIX_UNITY / 2) / MIX_UNITY);
    m.valid = MIX_VALID;
  }
  { MixExtra x; EEPROM.get(MIXX_ADDR, x); mixxApply(x); }
  if (m.valid != MIX_VALID) return;  // no saved settings — keep defaults (unity)
  mixAcidLevel  = m.acidLevel;
  mixDriftLevel = m.driftLevel;
  mixDrumLevel  = m.drumLevel;
  recomputeMixGains();
}

void filterFill(FilterSettings& f) {
  memset(&f, 0, sizeof f);
  f.valid    = FILTER_VALID;
  f.envCut   = gEnvCutNorm;
  f.decayDiv = gEnvDecayDiv;
  f.cutMax   = gHpCutMax;
  f.envMode  = gAcidEnvClean ? ACID_ENV_CLEAN_TAG : ACID_ENV_CLASSIC_TAG;
  f.synthSwing = (uint8_t)(0xD0 | (gSynthSwing % 3));
  f.modeBits   = (uint8_t)(0xE0 | (gAcidDriveOn ? 1 : 0) | (gAccSweepOn ? 0 : 2) | ((gAccentLvl % 3) << 2));
  f.syncSel    = (uint8_t)(0xB0 | (gSyncSel % 3));
}
// SYNC setting from a saved block — boot only (loadFilterSettings, then the
// session block). Sets gSyncSel; setup() then calls applySync(). Kept out of
// filterApply() so UNDO / slot loads never change the sync pin.
static void syncSelFrom(const FilterSettings& f) {
  if (f.valid != FILTER_VALID) return;
  gSyncSel = ((f.syncSel & 0xF0) == 0xB0 && (f.syncSel & 0x0F) <= 2) ? (f.syncSel & 0x0F) : SYNC_SEL_OFF;
}
void saveFilterSettings() {
  FilterSettings f;
  filterFill(f);
  EEPROM.put(FILTER_ADDR, f);
  saveCommit = true; gSaveReqMs = millis();
}

// =====================================================================
// SESSION — drum + KEYS settings remembered across power cycles
// =====================================================================
// MIX, the filter page (incl. CLEAN/CLASSIC) and DRIFT already have their own
// global blocks. The drum FUNC values + per-drum kit edits and the KEYS sound
// settings used to live ONLY inside the 4 save slots, so a power cycle put
// them back to defaults. This block holds "how you left them": it's refreshed
// in the EEPROM RAM copy once the values have been unchanged for 2 s (so a
// pot being turned, or a jittery one, doesn't churn it), and reaches flash
// with every other save — once all transports have been stopped COMMIT_IDLE_MS
// (a flash write freezes both cores, so never while playing). Loading a slot
// changes these values too, so the slot's settings become the remembered ones.
// SUPERSEDED (Dec 2026) by the LIVE block below, which holds the whole session.
// This block is only read once, as a fallback, on the first boot after that update.
#define SESSION_ADDR   2688
#define SESSION_VALID  0x5E
#define SESSION_BM_N   40
#define SESSION_KY_N   16
struct SessionBlock { uint8_t valid, ver; uint8_t bm[SESSION_BM_N]; uint8_t ky[SESSION_KY_N]; };
static_assert(SESSION_ADDR >= 2112 + 4 * 140, "SESSION overlaps the KEYS slots");
static_assert(SESSION_ADDR + sizeof(SessionBlock) <= EEPROM_SIZE, "SESSION overruns EEPROM_SIZE");
extern void bmSessionGet(uint8_t* b); extern void bmSessionSet(const uint8_t* b);
extern void kySessionGet(uint8_t* b); extern void kySessionSet(const uint8_t* b);
static SessionBlock sessLast;          // (legacy — read once as a fallback, see sessionLoad)
static void sessionBuild(SessionBlock& s) {
  memset(&s, 0, sizeof s);
  s.valid = SESSION_VALID; s.ver = 1;
  bmSessionGet(s.bm); kySessionGet(s.ky);
}
// ─── LIVE SESSION (Dec 2026) ───────────────────────────────────────────
// The WHOLE session comes back at power-on: acid pattern + sound + tempo +
// WALK/PAT>, drum beat + kit + FUNC values, KEYS sound + loop, MIX levels and
// the filter/MODE settings — in the same formats the 4 save slots use. DRIFT
// has its own current-state blocks (CH2X / CH2AUTOX 0 / CH2HI), now refreshed
// every second from updateControl() instead of only on leaving the DRIFT
// screen. Same rules as before: refreshed in the EEPROM RAM copy once the
// session has been unchanged for 2 s, reaching flash only when everything has
// been stopped COMMIT_IDLE_MS. Play states are NOT kept (they'd cost a flash
// write per stop): power-on comes back stopped, ready to play.
// Hold pads 1+2 for 1 s on ACID / DRIFT / DRUMS = reset all (fullSessionReset).
#define LIVE_ADDR   3784
#define LIVE_VALID  0x1E
#define LIVE_BM_N   40
#define LIVE_KY_N   140
struct LiveBlock {
  uint8_t valid, ver;
  Patch acid;
  MixSettings mix;
  FilterSettings filt;
  uint8_t bm[LIVE_BM_N];
  uint8_t ky[LIVE_KY_N];
  MixExtra mixx;          // 6.4 — at the END so older LIVE blocks keep their layout
};
static_assert(LIVE_ADDR + sizeof(LiveBlock) <= EEPROM_SIZE, "LIVE overruns EEPROM_SIZE");
// SFX screen settings (SFX.ino) — 16 bytes in the free tail after LIVE
// (LIVE is 258 bytes: 3784..4041).
#define SFX_SAVE_ADDR 4064
static_assert(LIVE_ADDR + sizeof(LiveBlock) <= SFX_SAVE_ADDR, "SFX save block overlaps LIVE");
static_assert(SFX_SAVE_ADDR + 16 <= EEPROM_SIZE, "SFX save block overruns EEPROM_SIZE");
extern void sfxLoad();
extern bool sfxSaveService(uint32_t now);   // true = wrote to the EEPROM RAM copy
extern bool bmGp2Quiet();                   // BeatMachine2.ino: GP2 mix near-silent ~250 ms
static_assert(EEPROM_SIZE <= 4096, "RP2040 EEPROM emulation is one 4 KB sector");
extern void bmLiveGet(uint8_t* b); extern void bmLiveSet(const uint8_t* b);
extern void kyLiveGet(uint8_t* b); extern void kyLiveSet(const uint8_t* b);
extern float bmStoredTempo;
void filterApply(const FilterSettings& f);   // defined with loadFilterSettings() below
static LiveBlock liveLast;             // what's in the EEPROM RAM copy now
volatile bool liveForceSave = false;   // set by fullSessionReset(): write now, don't wait 2 s
volatile bool gLivePending  = false;   // a change is settling (not yet in the EEPROM RAM copy) — SAVED dot
static void liveBuild(LiveBlock& L) {
  memset(&L, 0, sizeof L);
  L.valid = LIVE_VALID; L.ver = 1;
  patchFill(L.acid);
  L.acid.rrMode &= (uint8_t)~PATCH_PLAYING_BIT;   // play state not kept (see above)
  mixFill(L.mix);
  mixxFill(L.mixx);
  filterFill(L.filt);
  bmLiveGet(L.bm); kyLiveGet(L.ky);
}
void sessionLoad() {                   // setup(): AFTER bmInit() + kyInit() (+ the mix/filter/DRIFT loads)
  static LiveBlock L; EEPROM.get(LIVE_ADDR, L);
  if (L.valid == LIVE_VALID && L.ver == 1) {
    bmLiveSet(L.bm);                   // drums first: it also sets the tempo...
    patchApply(L.acid);                // ...acid last, so its exact tempo wins
    bmStoredTempo = (float)seq.tempo;
    kyLiveSet(L.ky);
    mixApply(L.mix);
    mixxApply(L.mixx);
    filterApply(L.filt);
    syncSelFrom(L.filt);
  } else {                             // first boot after the update: the old SESSION block
    SessionBlock s; EEPROM.get(SESSION_ADDR, s);
    if (s.valid == SESSION_VALID && s.ver == 1) { bmSessionSet(s.bm); kySessionSet(s.ky); }
  }
  liveBuild(liveLast);                 // baseline = what's live now
  sfxLoad();                           // SFX screen settings (SFX.ino)
}
// loop1() (core 1), before the deferred commit. Reads core-0 state (a torn read
// just looks like a change and is caught again on the next pass).
void sessionService() {
  static uint32_t lastPoll = 0, changedMs = 0;
  static LiveBlock cur, cand;           // ~260 B each: static, not on core 1's stack
  const uint32_t now = millis();
  if (now - lastPoll < 250) return;
  lastPoll = now;
  if (sfxSaveService(now)) { saveCommit = true; gSaveReqMs = millis(); }   // SFX settings (SFX.ino)
  liveBuild(cur);
  if (liveForceSave) {                 // a reset: store it now
    liveForceSave = false;
    EEPROM.put(LIVE_ADDR, cur); liveLast = cur; gLivePending = false; saveCommit = true; gSaveReqMs = millis();
    return;
  }
  if (memcmp(&cur, &liveLast, sizeof cur) == 0) { gLivePending = false; return; }
  if (!gLivePending || memcmp(&cur, &cand, sizeof cur) != 0) { cand = cur; changedMs = now; gLivePending = true; return; }
  if (now - changedMs >= 2000) {       // stable for 2 s → into the EEPROM RAM copy
    EEPROM.put(LIVE_ADDR, cur);
    liveLast = cur; gLivePending = false;
    saveCommit = true; gSaveReqMs = millis();                 // flash write when everything's stopped
  }
}

// ─── UNDO: pads 7+8+1 (Dec 2026) ───────────────────────────────────────
// Every action that replaces what you are working on — slot load (from the
// ACID, DRIFT or drum screen), RIFF, an Acid Walks pattern, DRIFT PATT load and
// RESET ALL — first copies the whole session here. 7+8+1 brings it back; press
// it again to go forward to the loaded one (a swap). One step, RAM only: it is
// gone at power-off.
// Auditioning: tap riffs (or slots) one after another without changing
// anything between them, and UNDO still goes back to what you had BEFORE the
// first one — a load only replaces the undo copy when the session has changed
// since the previous load (gUndoAfter = the state right after that load).
extern void kyUndoGet(uint8_t* b);
extern void bmRollPack(uint8_t* b); extern void bmRollUnpack(const uint8_t* b);
struct UndoSnap {
  uint8_t      valid;
  uint8_t      drums;                          // drums playing
  LiveBlock    live;                           // acid (with play bit) + MIX + MODE/SETTINGS + drums + KEYS (with loop play state)
  Ch2SettingsX ch2;                            // DRIFT pattern + sound + settings + play state
  Ch2AutoX     ch2x;                           // DRIFT REC, 4 bars
  uint8_t      ch2hi[2][CH2_AUTO_LEN * CH2_SUB];  // DRIFT REC, full detail
  uint8_t      roll[40];                       // drum ROLL page: REC layer, roll sounds, ROLL/TAP
};
static UndoSnap gUndo, gUndoTmp, gUndoAfter;   // ~1.9 KB each, static (not on the stack)
static void undoBuild(UndoSnap& u) {
  memset(&u, 0, sizeof u);                     // padding zeroed: undoCapture() compares with memcmp
  u.valid = 1;
  u.drums = bmPlaying ? 1 : 0;
  liveBuild(u.live);
  patchFill(u.live.acid);                      // again, WITH the play bit this time
  kyUndoGet(u.live.ky);                        // again, WITH the loop's play state
  ch2PatchFill(u.ch2);
  ch2AutoXFill(u.ch2x);
  memcpy(u.ch2hi, ch2AutoHi, sizeof u.ch2hi);
  bmRollPack(u.roll);
}
static void undoApply(const UndoSnap& u) {
  bmLiveSet(u.live.bm);                        // same order as sessionLoad(): drums set the tempo...
  patchApply(u.live.acid);                     // ...acid last, so its tempo wins
  bmStoredTempo = (float)seq.tempo;
  kyLiveSet(u.live.ky);
  mixApply(u.live.mix);
  mixxApply(u.live.mixx);
  filterApply(u.live.filt);
  ch2PatchApply(u.ch2, u.ch2x);
  memcpy(ch2AutoHi, u.ch2hi, sizeof ch2AutoHi);   // after ch2PatchApply (it rebuilds this from the 4 bars)
  bmRollUnpack(u.roll);
  applyPlayStates((u.live.acid.rrMode & PATCH_PLAYING_BIT) != 0, u.ch2.playing != 0, u.drums != 0);
  saveMixSettings(); saveFilterSettings();     // EEPROM RAM copy; flash when everything is stopped
  ui.dirty = true; ui.fullDirty = true; ui.cellsDirty = true; ui.cellIdx = 0;
  ui.infoDirty = true; ui.valDirty = true; ui.barDirty = true;
  if (bmMode) bmFullDirty = true;
}
void undoCapture() {                           // call BEFORE a load
  undoBuild(gUndoTmp);
  if (gUndoAfter.valid && gUndo.valid && memcmp(&gUndoTmp, &gUndoAfter, sizeof gUndoTmp) == 0) return;
  gUndo = gUndoTmp;
}
void undoMark() { undoBuild(gUndoAfter); }     // call AFTER a load
// 7+8+1. Returns false if there is nothing to undo yet.
bool undoSwapDo() {
  if (!gUndo.valid) return false;
  undoBuild(gUndoTmp);
  undoApply(gUndo);
  gUndo = gUndoTmp;                            // press again = back to the loaded one
  gUndoAfter.valid = 0;                        // the next load copies what is here now
  return true;
}

void filterApply(const FilterSettings& f);
void loadFilterSettings() {
  FilterSettings f;
  EEPROM.get(FILTER_ADDR, f);
  filterApply(f);
  syncSelFrom(f);
}
void filterApply(const FilterSettings& f) {
  if (f.valid != FILTER_VALID) return;   // no saved settings — keep SEED defaults
  gEnvCutNorm  = constrain(f.envCut,   (int16_t)0,  (int16_t)255);
  gEnvDecayDiv = constrain(f.decayDiv, (int16_t)2,  (int16_t)20);
  gHpCutMax    = constrain(f.cutMax,   (int16_t)110, (int16_t)190);
  gAcidEnvClean = (f.envMode == ACID_ENV_CLEAN_TAG);
  gSynthSwing   = ((f.synthSwing & 0xF0) == 0xD0 && (f.synthSwing & 0x0F) <= 2) ? (f.synthSwing & 0x0F) : 0;
  if ((f.modeBits & 0xF0) == 0xE0 && ((f.modeBits >> 2) & 3) <= 2) {
    gAcidDriveOn = f.modeBits & 1;  gAccSweepOn = !(f.modeBits & 2);  gAccentLvl = (f.modeBits >> 2) & 3;
  } else { gAcidDriveOn = false; gAccSweepOn = true; gAccentLvl = 1; }
}

// =====================================================================
// CHANNEL 2 SETTINGS SAVE / LOAD — separate EEPROM slot, same pattern as
// accent settings above
// =====================================================================
// Full-detail current take (AMT/DCY), riding with save block 0. 'sum' ties it
// to the per-step data it was recorded with, so a mismatched block (e.g. the
// per-step data was replaced by older firmware) is ignored, not misapplied.
#define CH2HI_ADDR   2752
#define CH2HI_VALID  0xB3
struct Ch2AutoHiSave { uint8_t valid, bars; uint16_t sum; uint8_t v[2][CH2_AUTO_LEN * CH2_SUB]; };
static_assert(CH2HI_ADDR + sizeof(Ch2AutoHiSave) <= LIVE_ADDR, "DRIFT REC detail block overlaps the LIVE session block");
static_assert(CH2HI_ADDR >= 2688 + 64, "DRIFT REC detail block overlaps SESSION");
static_assert(CH2HI_ADDR + sizeof(Ch2AutoHiSave) <= EEPROM_SIZE, "DRIFT REC detail block overruns EEPROM_SIZE");
static_assert(EEPROM_SIZE <= 4096, "RP2040 EEPROM emulation is limited to one 4 KB sector");
static uint16_t ch2AutoStepSum() {
  uint16_t s = ch2AutoBars;
  for (uint8_t L = 1; L < 3; L++) for (uint8_t i = 0; i < CH2_AUTO_LEN; i++) s = (uint16_t)(s * 31 + ch2AutoVal[L][i]);
  return s;
}

void saveCh2Settings() {
  // v2 blob at the EEPROM tail — see Ch2SettingsX for why it moved.
  // Now also persists the ch2 STEP PATTERN, so rings/pattern survive a
  // power cycle. Saved on ch2 edit-mode exit, same trigger as before.
  Ch2SettingsX c;
  memset(&c, 0, sizeof(c));   // zero any alignment padding so the "unchanged?" compare below is byte-reliable
  c.valid       = CH2X_VALID;
  c.octave      = ch2Octave;
  c.detuneCents = ch2DetuneCents;
  c.sound       = ch2Sound;
  c.amount      = ch2Amount;
  c.pitchMode   = (uint8_t)(ch2PitchMode | (ch2TrngSeed << 3));   // bits 3-7 = TRNG seed
  c.decaySel    = ch2PackDecay();   // live DCY pot value, see ch2PackDecay()
  c.steps       = 0;
  for (uint8_t i = 0; i < NUM_STEPS; i++) if (ch2Steps[i]) c.steps |= (uint16_t)1 << i;
  c.echoSel = ch2EchoSel;
  c.verbSel = ch2VerbSel;
  c.autoRec = ch2AutoRec;
  for (uint8_t L=0;L<3;L++) for (uint8_t i=0;i<NUM_STEPS;i++) c.autoVal[L][i] = ch2AutoVal[L][i];
  for (uint8_t i = 0; i < NUM_STEPS; i++) c.stepNote[i] = ch2StepNote[i];
  c.playing = 0;   // unused by this always-on blob (that's saveCh2Patch's job) —
                     // zeroed explicitly rather than left as uninitialized stack data
  // Skip the flash write when nothing actually changed. saveCh2Settings()
  // fires on EVERY drift->acid edit-focus switch, and each EEPROM.commit()
  // erases a flash sector — a both-core freeze (~tens of ms). GP2 is pre-filled
  // to ride that out (bmFillDrumBufferMax before the commit in loop1), but the
  // GP15/Mozzi buffer on core 0 can't be, so acid crackles when the freeze
  // lands on a peak — the "slight crackle when the screen changes" on
  // drift->acid. It also wears flash. If the persisted blob already matches
  // what we'd write, there is nothing to do: no put, no saveCommit, no freeze,
  // no crackle. (A genuine edit still saves — and a lone commit after real
  // changes is the expected, occasional cost.)
  Ch2SettingsX existing;
  EEPROM.get(CH2X_ADDR, existing);
  Ch2AutoX x, xOld;                       // the 4-bar REC block counts as a change too
  ch2AutoXFill(x);
  EEPROM.get(CH2AUTOX_ADDR(0), xOld);
  static Ch2AutoHiSave hNew, hOld;        // 1 KB each: static, not on the stack
  hNew.valid = CH2HI_VALID; hNew.bars = ch2AutoBars; hNew.sum = ch2AutoStepSum();
  memcpy(hNew.v, ch2AutoHi, sizeof hNew.v);
  EEPROM.get(CH2HI_ADDR, hOld);
  if (memcmp(&existing, &c, sizeof(c)) == 0 && memcmp(&xOld, &x, sizeof(x)) == 0 &&
      memcmp(&hOld, &hNew, sizeof hNew) == 0) return;
  EEPROM.put(CH2X_ADDR, c);
  EEPROM.put(CH2AUTOX_ADDR(0), x);
  EEPROM.put(CH2HI_ADDR, hNew);
  saveCommit = true; gSaveReqMs = millis();
}

void loadCh2Settings() {
  Ch2SettingsX c;
  EEPROM.get(CH2X_ADDR, c);
  if (c.valid == CH2X_VALID) {
    ch2Octave      = constrain(c.octave,      (int8_t)-2,  (int8_t)2);
    ch2DetuneCents = constrain(c.detuneCents, (int16_t)0,  (int16_t)30);
    ch2Sound       = (c.sound >= CH2_NUM_SOUNDS) ? 0 : c.sound;
    ch2Amount      = c.amount;
    ch2PitchMode   = c.pitchMode & 7;
    ch2TrngSeed    = c.pitchMode >> 3;  ch2TrngGenerate(ch2TrngSeed);
    ch2DecaySel    = c.decaySel  & 7;
    ch2UnpackDecay(c.decaySel);
    ch2EchoSel     = c.echoSel   & 7;
    ch2VerbSel     = c.verbSel   & 7;
    ch2ApplyVerb();   // no tempo dependency — safe to publish at load
    // Publish now so a pattern that starts playing before any FUNC touch
    // already has its echo. seq.tempo may still be the boot default here
    // (patch not loaded yet) — the per-trigger ch2ApplyEcho() self-corrects
    // on the first pulse, so a momentarily mis-timed tail is the worst case.
    ch2ApplyEcho();
    ch2AutoRec = c.autoRec;
    for (uint8_t L=0;L<3;L++) for (uint8_t i=0;i<NUM_STEPS;i++) ch2AutoVal[L][i] = c.autoVal[L][i];
    ch2AutoXLoad(0);              // full 4-bar REC if saved by this firmware
    { static Ch2AutoHiSave h; EEPROM.get(CH2HI_ADDR, h);         // full-detail take, if it matches
      if (h.valid == CH2HI_VALID && h.bars == ch2AutoBars && h.sum == ch2AutoStepSum())
        memcpy(ch2AutoHi, h.v, sizeof ch2AutoHi); }
    for (uint8_t i = 0; i < NUM_STEPS; i++) {
      ch2Steps[i]       = (c.steps >> i) & 1;
      ch2StepNote[i]    = c.stepNote[i];      // per-step NOTE pitch (127 = none)
    }
    ch2SyncDisplays();
    ch2EvoResetCadence();   // same reasoning as the other patch-load site — always,
                             // not just when EVOLVE is on (see that comment)
    return;
  }
  // MIGRATION — one-shot: no v2 blob yet, fall back to the legacy 0xC3
  // blob at 248 for the fields it had; new fields keep their defaults.
  // First ch2 edit-mode exit writes a v2 blob and this path never runs
  // again. The legacy region is then dead space — do not reuse.
  Ch2Settings o;
  EEPROM.get(CH2_ADDR, o);
  if (o.valid != CH2_VALID) return;  // nothing saved anywhere — defaults
  ch2Octave      = constrain(o.octave,      (int8_t)-2,  (int8_t)2);
  ch2DetuneCents = constrain(o.detuneCents, (int16_t)0,  (int16_t)30);
  ch2Sound       = (o.sound >= CH2_NUM_SOUNDS) ? 0 : o.sound;
  ch2Amount      = o.amount;
  ch2SyncDisplays();
}

// EUC PATTERN SLOTS SAVE / LOAD — see Ch2EucSlots. save fires immediately
// from the hold gesture (ch2PollLiveGestures); load fires once at boot.
void saveCh2EucSlots() {
  Ch2EucSlots e;
  e.valid     = CH2_EUC_VALID;
  e.savedMask = ch2EucSavedMask;
  for (uint8_t s = 0; s < 8; s++) e.steps[s] = ch2EucCustom[s];
  EEPROM.put(CH2_EUC_ADDR, e);
  saveCommit = true; gSaveReqMs = millis();   // actual flash write deferred to core1 (loop1)
}

void loadCh2EucSlots() {
  Ch2EucSlots e;
  EEPROM.get(CH2_EUC_ADDR, e);
  if (e.valid != CH2_EUC_VALID) return;  // nothing saved yet — ch2EucSavedMask
                                          // stays 0, so every slot loads blank
  ch2EucSavedMask = e.savedMask;
  for (uint8_t s = 0; s < 8; s++) ch2EucCustom[s] = e.steps[s];
}

// =====================================================================
// FUNC MODE — bottom row selects function
// =====================================================================
void doFuncSelect(uint8_t padIdx) {
  if (padIdx < 8 || padIdx > 15) return;

  // CH2 EDIT owns the FUNC row: select from CH2FUNCNAMES via ch2FuncSel.
  // funcSel stays FUNC_NONE the whole time (see CH2 FUNC PAGE comment at
  // the declarations) so no ch1 special case can misfire — including the
  // tap-tempo repeat check just below, which must not see ch2 presses.
  if (ch2EditMode) {
    uint8_t newFunc = padIdx - 8;
    // No "re-tap NOTE = clear the melody" secondary action any more. It was
    // hidden, destructive and easy to fire by accident — you go to press
    // NOTE, you're already on NOTE, and the melody is gone with no warning.
    // Nothing is lost by dropping it: exiting FUNC and tapping a pad off
    // does exactly the same thing per step (the ch2 pad toggle clears
    // ch2StepNote on OFF), and that route is the obvious one to try rather
    // than a gesture you have to be told about.
    ch2FuncSel = newFunc;
    // barDirty too: the x=224 column carries PATT's gesture legend, which
    // must appear on entering that page and be wiped on leaving it.
    ui.dirty=true; ui.funcDirty=true; ui.cellIdx=0; ui.valDirty=true; ui.barDirty=true;
    return;
  }

  FuncSel newSel = (FuncSel)(padIdx - 8);

  // Repeated TEMPO pad press = tap tempo
  if (newSel == FUNC_TEMPO && funcSel == FUNC_TEMPO) {
    uint32_t nowT = millis();
    uint32_t gap  = nowT - tapLastMs;
    if (tapLastMs == 0 || gap > TAP_TIMEOUT) {
      tapCount = 1; tapSumMs = 0;
    } else {
      tapSumMs += gap; tapCount++;
      uint16_t newTempo = (uint16_t)constrain(
          (long)60000 * (tapCount-1) / (long)tapSumMs, 40, 300);
      seq.tempo    = newTempo;
      seq.interval = bpm2us(seq.tempo);
    }
    tapLastMs = nowT;
    gTempoPotReArm = true;   // CUT pot must move again to take over
    ui.dirty=true; ui.barDirty=true; ui.valDirty=true; ui.infoDirty=true;
    return;
  }

  fxAssignMode  = false;
  fxAssignHasFx = false;
  funcSel = newSel;

  if (funcSel == FUNC_FX) {
    fxAssignMode  = true;
    fxAssignFresh = true;
    funcMode      = false;
  }
  if (funcSel == FUNC_TEMPO) {
    tapLastMs = 0; tapCount = 0; tapSumMs = 0;
  }

  if (fxAssignMode) { ui.dirty=true; ui.fullDirty=true; }
  else              { ui.dirty=true; ui.funcDirty=true; ui.cellIdx=0; ui.valDirty=true; }
}

// EUC — load slot's pattern into ch2Steps (destructive, "groove preset
// loader"). Loads the saved custom pattern if this slot has one; otherwise
// the slot is BLANK (all steps off) — there's no more built-in euclidean
// fill to fall back to, so an unsaved slot just clears the grid.
// Skips the grid redraw entirely when the pattern doesn't actually change
// (e.g. tapping across several still-unsaved/blank slots in a row, or
// re-tapping the slot that's already loaded) — cellsDirty repaints all 16
// step cells in sequence, which reads as the grid "flashing" if it fires
// on every tap regardless of whether anything's different. ECHO/VERB/etc
// never touch cellsDirty at all, which is why only PATT had this problem.
void ch2LoadEucSlot(uint8_t slot) {
  uint16_t bits = (ch2EucSavedMask & (uint8_t)(1 << slot)) ? ch2EucCustom[slot] : 0;
  uint16_t cur  = 0;
  for (uint8_t i = 0; i < NUM_STEPS; i++) if (ch2Steps[i]) cur |= (uint16_t)1 << i;
  if (bits != cur) {
    for (uint8_t i = 0; i < NUM_STEPS; i++) ch2Steps[i] = (bits >> i) & 1;
    ui.cellsDirty = true; ui.cellIdx = 0;  // whole grid changed — rings everywhere
    ch2EvoResetCadence();   // rhythm changed under EVOLVE — always reset, same
                             // "don't let stale state leak into a later ON"
                             // reasoning as the patch-load sites
  }
  ch2EucSel = slot;
}

// CH2 FUNC — top row applies value for the selected ch2 function.
// All 8 slots live: SND1 / SND2 / FOLW / ECHO / VERB / PATT / EVOL / REC.
void ch2FuncApply(uint8_t slot) {
  if (ch2FuncSel > 7 || slot > 7) return;
  switch (ch2FuncSel) {
    case 0:  // SND1 — engine select, lower half (0-7)
      ch2Sound = (uint8_t)constrain((int)slot, 0, 7);
      // Pot-2's DRIFT label is engine-specific (CH2_AMT_LABELS). Request a
      // bar repaint via the dirty flag — NEVER draw here: ch2FuncApply()
      // runs on core 0 (pad handler) and ALL TFT/SPI must happen on core 1
      // (see loop1). A direct drawBarLabels() here raced core 1 on the SPI
      // bus and white-screened the panel. drawBars()'s RES-row refresh is
      // keyed on prevCh2Snd, so it repaints the amount label on core 1.
      ui.dirty = true; ui.barDirty = true;
      break;
    case 1:  // SND2 — engine select, upper half (8-15). Split across two
             // adjacent pads rather than a bank-toggle on one SND page —
             // tap either pad, its 8 tiles light up directly.
      ch2Sound = (uint8_t)constrain((int)slot + 8, 8, CH2_NUM_SOUNDS - 1);
      ui.dirty = true; ui.barDirty = true;
      break;
    case 2:  // PITCH (moved here from slot 1; NOTE, previously slot 2,
             // is gone — see the CH2 FUNC PAGE comment up top for why).
             // Reset motion state so CHRD/PDL/INV/ECH1/WALK all start
             // predictably instead of inheriting wherever the counter
             // was left by whatever mode was active before.
      // TRNG: every tap rolls a new hook (5-bit seed, saved with the patch).
      if (slot == 7) { ch2TrngSeed = (uint8_t)((ch2TrngSeed + 1 + random(31)) & 31); ch2TrngGenerate(ch2TrngSeed); }
      ch2PitchMode = slot;
      ch2ArpPos = 0; ch2WalkDeg = 0; ch2ArpPhase = 0; ch2CntrSrc = -1;
      break;
    case 3: {  // ECHO
      // Clear the delay line when enabling from OFF — otherwise a stale
      // tail from whenever echo was last on replays out of nowhere. The
      // memset races core 1's per-sample reads, but the loser only reads
      // zeros-in-progress for a few samples: inaudible, and only on the
      // explicit user gesture of turning echo on.
      bool wasOff = (ch2EchoSel == 0);
      ch2EchoSel = slot;
      if (wasOff && slot != 0) memset(ch2EchoBuf, 0, sizeof(ch2EchoBuf));
      ch2ApplyEcho();
      break;
    }
    case 4: {  // VERB — same OFF->ON clear rationale as ECHO above
      bool wasOff = (ch2VerbSel == 0);
      ch2VerbSel = slot;
      if (wasOff && slot != 0) memset(&ch2VerbBufs, 0, sizeof(ch2VerbBufs));
      ch2ApplyVerb();
      break;
    }
    case 5:  // EUC — now driven entirely from ch2PollLiveGestures(): a tap
             // LOADS the slot (custom saved pattern if there is one, else
             // blank) on release, a long hold SAVES ch2Steps into it.
             // Deliberately does nothing here: pads 3-6 dispatch on press,
             // 1/2/7/8 on release, so this path alone can't yet tell a tap
             // from the start of a hold — unlike EVOLVE (case 6) below,
             // which has no hold gesture of its own and dispatches here
             // normally.
      break;
    case 6: {  // EVOLVE — OFF + 7 named modes, plain tap-select same shape
               // as ECHO/VERB above. ANY change (OFF->ON, or switching from
               // one mode to another) snaps back to root and zeroes the bar
               // counter — otherwise switching e.g. STUT->WILD mid-excursion
               // would apply WILD's octave overlay while still counting
               // bars against STUT's cadence, which is nonsense.
      if (slot != ch2EvolSel) ch2EvoResetCadence();
      ch2EvolSel = slot;
      break;
    }
    case 7:  // REC — pot-motion recorder (Part 2); no value-tile action.
      break;
    default: return;
  }
  ui.dirty = true; ui.valDirty = true; ui.infoDirty = true;
}

// FUNC MODE — top row applies value for selected function
void doFuncApply(uint8_t slot) {
  // CH2 EDIT routes here from the same pad call sites; must branch before
  // the FUNC_NONE guard below, since funcSel is deliberately FUNC_NONE
  // for the whole ch2 FUNC session.
  if (ch2EditMode) {
    // NOTE (formerly slot 2) is gone, and its keyboard-not-tiles dispatch
    // went with it — PITCH (now slot 2) is a plain tile-apply page like
    // ECHO/VERB/EUC, so it needs nothing special here.
    ch2FuncApply(slot);
    return;
  }

  if (funcSel == FUNC_NONE) return;

  switch (funcSel) {
    case FUNC_KEY: {   // now MODE (the old KEY transpose is below, unreachable)
      switch (slot) {
        case 0: case 1: case 2: gSynthSwing = (uint8_t)slot; break;
        case 3: gAcidEnvClean = false; break;
        case 4: gAcidEnvClean = true;  break;
        case 5: gAccSweepOn = !gAccSweepOn; if (!gAccSweepOn) gAccSweep = 0; break;
        case 6: gAccentLvl = (uint8_t)((gAccentLvl + 1) % 3); break;
        case 7: gAcidDriveOn = !gAcidDriveOn; break;
        default: break;
      }
      saveFilterSettings();   // RAM copy + deferred commit (flash only when stopped)
      ui.dirty = true; ui.barDirty = true;
      break;
    }
    case 0xFE: {   // retired KEY transpose — kept so the logic isn't lost
      int newKey = KEY_MAP[slot] % 12;
      int delta  = newKey - 0;  // rootNote is always stored relative to key=C (0)
      // delta from C to newKey — use shortest path around the octave
      if (delta >  6) delta -= 12;
      if (delta < -6) delta += 12;
      seq.key = (uint8_t)newKey;
      // Recalculate origNote from rootNote + key delta (no accumulation possible)
      for (uint8_t i = 0; i < NUM_STEPS; i++) {
        seq.origNote[i] = (uint8_t)constrain((int)seq.rootNote[i] + delta, 0, 59);
        seq.steps[i].note = seq.origNote[i];
      }
      snapCacheDirty = true;
      ui.dirty=true; ui.cellsDirty=true; ui.cellIdx=0;
      break;
    }
    case FUNC_PAT:
      if (slot == 0) {                               // OFF: back to the pre-riff pattern
        if (gRiffBackValid) { undoCapture(); riffOff(); undoMark(); }   // 7+8+1 = back to the riff (with your edits)
        else riffOff();                              // no riff active: nothing to restore
      } else if (slot <= NUM_PRESETS) {
        undoCapture(); loadPreset(slot - 1); undoMark();   // 7+8+1 = back to your pattern
      }
      break;
    case FUNC_SOUND:
      // ch2's engine select used to hijack this slot whenever ch2SynthMode
      // was on — leaving ch1's engine UNREACHABLE for the whole session.
      // It now lives on the CH2 FUNC page (slot 1, via ch2FuncApply), so
      // SOUND is ch1's again in every mode.
      seq.sound = SOUND_MAP[constrain(slot, 0, 7)];
      noInterrupts();
      gSound = seq.sound;
      gAcidFiltReset = true;   // filter memory cleared at the next note start (no mid-note click)
      interrupts();
      ui.dirty = true;
      break;
    case FUNC_WALK:
      kwMode = constrain(slot, 0, 7);
      kwResync();                         // arms on the next pattern start
      // OFF also clears any transpose a v1 walk baked into a saved pattern
      // (v1 wrote its offset straight into seq.trans and saved it).
      if (kwMode == 0) seq.trans = 0;
      ui.dirty = true;
      break;
    case FUNC_PATMODE:
      rrMode    = constrain(slot, 0, 7);
      rrPingFwd = true;
      break;
    case FUNC_TEMPO:
      seq.tempo    = TEMPO_PRESETS[constrain(slot, 0, 7)];
      seq.interval = bpm2us(seq.tempo);
      tapCount = 0; tapLastMs = 0; tapSumMs = 0;
      gTempoPotReArm = true;   // CUT pot must move again to take over
      ui.dirty=true; ui.barDirty=true;
      break;
    default: break;
  }
  ui.valDirty = true;
  ui.infoDirty= true;
}

void doFXAssign(uint8_t padIdx) {
  if (!fxAssignHasFx) {
    if (padIdx < 8) {
      fxAssignFx    = FX_PAD_MAP[padIdx];
      fxAssignHasFx = true;
      ui.dirty=true; ui.fullDirty=true;
    }
    return;
  }

  // Tap the currently selected FX button again to deselect
  if (padIdx < 8 && FX_PAD_MAP[padIdx] == fxAssignFx) {
    fxAssignHasFx = false;
    ui.dirty=true; ui.fullDirty=true;
    return;
  }

  // Assign or toggle FX on tapped step
  if (padIdx < NUM_STEPS) {
    seq.steps[padIdx].effect = (seq.steps[padIdx].effect == fxAssignFx) ? 0 : fxAssignFx;
    ui.dirty=true; ui.fullDirty=true;
  }
}

// =====================================================================
// DISPLAY — STEP CELL
// =====================================================================
// drawStepCellEx: withLabel=false is the playhead-chase variant — skips the
// row-1 FUNC label repaint (fill + border + centred text, the single most
// expensive part of a bottom-row cell) because the label never changes when
// only the cursor moves. This halves bottom-row chase cost, which combined
// with the bmFillDrumBuffer() top-up below is what stops GP2 underrunning
// (heard as crackle mixed into the acid output) now that the drum/ch2 ring
// runs at a real ~31ms backlog instead of the accidental ~383ms.
// All original call sites go through the drawStepCell() wrapper unchanged.
void drawStepCellEx(uint8_t i, bool withLabel) {
  // Top up GP2 before the longest per-tick blocking draw. Called here (not
  // at call sites) so every path — chase, cellsDirty, funcDirty, editDirty,
  // drawMain's loop — is covered by one change. Cheap no-op when topped.
  bmFillDrumBuffer();

  const int bW=36, bH=58, bSp=3, sX=4;
  const int rY[2] = {38, 98};
  const int BAR_TOP=6, BAR_H=44, IND_Y_OFF=50;

  Step& s   = seq.steps[i];
  int row   = i / 8, col = i % 8;
  int bx    = sX + col*(bW+bSp);
  int by    = rY[row];
  uint8_t curForDisplay = (gDisplayCurOverride >= 0) ? (uint8_t)gDisplayCurOverride : seq.cur;
  bool isActive  = (i == curForDisplay && seqIsRunningForDisplay());
  uint8_t stepEd   = pStepEdit[i];                 // 1 = slide edit, 2 = condition edit
  bool noteEditing = pNoteEdit[i] || stepEd;       // yellow ring for any step edit
  bool holdArmed   = pHoldArmed[i] && !noteEditing;

  // Erase — bottom row extends 22px to cover the label strip below, but
  // ONLY when the label is being repainted this call. The chase variant
  // must stop at bH+3, not bH+4: the label strip starts at by+bH+2
  // (LBL_Y), and a bH+4 erase from by-1 reaches exactly that row — it
  // would shave the label's top border by 1px on every playhead pass.
  // bH+3 still covers the active-step indicator line (by+bH..by+bH+1)
  // and the selection/edit rings (bottom edge by+bH+1).
  int eraseH = (row==1) ? (withLabel ? bH+22 : bH+3) : bH+4;
  tft.fillRect(bx-1, by-1, bW+3, eraseH, C_BG);

  // Cell background. In DRIFT EDIT the non-playhead backgrounds/border use
  // the cooled azure tints (isActive/playhead cell stays bright C_AMB so
  // it still reads as the cursor). This whole-grid wash is the DRIFT-edit
  // indicator; it vanishes the moment you leave edit even if DRIFT keeps
  // playing under the acid screen.
  uint16_t cBg  = ch2EditMode ? C_DR_BG  : C_AMBBG;
  uint16_t cAcc = ch2EditMode ? C_DR_ACC : C_MGND;
  uint16_t cBr  = ch2EditMode ? C_DR_BR  : C_AMBBR;
  if (s.active) tft.fillRoundRect(bx, by, bW, bH, 3, isActive ? C_AMB : (s.accent ? cAcc : cBg));
  else          tft.drawRoundRect(bx, by, bW, bH, 3, cBr);
  if (s.accent && s.active && !isActive) tft.drawRoundRect(bx, by, bW, bH, 3, C_MGN);

  if (noteEditing) tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_YEL);
  else if (holdArmed) tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_WHT);  // release = accent

  // CH2 trigger ring — violet outer border on any step with a channel-2
  // pulse programmed. Reads ch2Steps[] LIVE, so it renders in CH2 EDIT and
  // persists automatically when dropping back to normal ch1 editing —
  // through playhead passes, FUNC toggles, and full redraws — with no
  // extra state to maintain. Precedence: the yellow note-edit ring wins
  // while a note is being held (transient editing state trumps a static
  // marker); on row 1 the red FUNC-selected ring is drawn later in the
  // label section and overwrites this one naturally. Geometry is the
  // shared outer-ring slot, already inside every erase variant's bounds,
  // so toggling a step OFF erases the ring with no special casing.
  if (ch2SynthMode && ch2Steps[i] && !noteEditing)
    tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_CH2);

  // Note bar
  if (s.active) {
    int noteBarH = constrain((BAR_H * constrain((int)s.note, 0, 59)) / 59, 3, BAR_H);
    int barTop   = by + BAR_TOP + (BAR_H - noteBarH);

    uint16_t barColor;
    if (noteEditing)    barColor = C_YEL;
    else if (isActive)  barColor = s.accent ? C_RED : C_GRN;
    else if (s.accent)  barColor = C_MGN;
    else                barColor = C_AMB;

    tft.fillRect(bx+2, barTop, bW-4, noteBarH, barColor);

    if (!pNoteEdit[i] && !stepEd) {
      uint8_t cn = scaleNote(i);
      tft.setTextSize(1);
      int nw = (strlen(nName(cn)) + 1) * 6;
      int tx = bx + (bW - nw) / 2;
      int ty;
      if (noteBarH >= 12) {
        tft.setTextColor(C_BG);
        ty = barTop + (noteBarH - 7) / 2;
      } else {
        tft.setTextColor(barColor);
        ty = barTop - 8;
      }
      ty = constrain(ty, by+BAR_TOP, by+IND_Y_OFF-7);
      tft.setCursor(tx, ty);
      tft.print(nName(cn)); tft.print(nOct(cn));
    }
  }

  // Step number
  tft.setTextSize(1);
  tft.setTextColor(s.active ? C_WHT : C_AMBBR);
  tft.setCursor(bx+2, by+1);
  tft.print(i+1);

  // Condition badge, top-right: "!4" (not bar 4) / "2" (every 2nd) / "4" (bar 4 only)
  if (s.cond && s.active) {
    static const char* const CB[4] = {"","!4"," 2"," 4"};
    tft.setTextColor(C_GRN);
    tft.setCursor(bx+bW-13, by+1);
    tft.print(CB[s.cond & 3]);
  }

  // Hold+RES / Hold+DCY edit readout — replaces the note name while editing
  if (stepEd) {
    const char* t1 = (stepEd == 1) ? "SLD" : "BAR";
    const char* t2 = (stepEd == 1) ? SLIDE_NAMES[s.glide ? (s.slideLen & 3) + 1 : 0]
                                   : COND_NAMES[s.cond & 3];
    tft.fillRect(bx+2, by+12, bW-4, 24, C_BG);
    tft.drawRect(bx+2, by+12, bW-4, 24, C_YEL);
    tft.setTextColor(C_YEL);
    tft.setCursor(bx + (bW - (int)strlen(t1)*6) / 2, by+15); tft.print(t1);
    tft.setCursor(bx + (bW - (int)strlen(t2)*6) / 2, by+25); tft.print(t2);
  }

  // Indicator dots
  int indY = by + IND_Y_OFF + 3;
  // Slide-out: cyan bar on the right edge, longer = longer slide, with a
  // tip poking into the gap toward the next step (that's where it goes).
  if (s.glide  && s.active) {
    static const uint8_t SLIDE_BAR_W[4] = {5, 8, 11, 14};   // (not "SW" — that's the screen-width macro)
    int w = SLIDE_BAR_W[s.slideLen & 3];
    tft.fillRect(bx+bW-w, indY+1, w, 3, C_CYN);
    tft.fillTriangle(bx+bW-1, indY-1, bx+bW-1, indY+5, bx+bW+1, indY+2, C_CYN);
  }
  if (s.effect > 0)           tft.fillCircle(bx+5,   indY+2, 3,       C_CYN);
  if (s.accent && s.active)   tft.fillCircle(bx+bW/2,indY+2, 3,       C_MGN);

  // Active step indicator line
  if (isActive) tft.fillRect(bx, by+bH, bW, 2, C_GRN);

  // FUNC label strip under bottom-row pads (row 1 only). Skipped in the
  // chase variant — the erase above didn't touch the strip, so the label
  // on screen is still valid. The isSelected red outline is the one thing
  // that DOES live inside the bH+4 erase zone (it rings the cell itself),
  // so it must be repainted in both variants or a selected FUNC cell would
  // lose its ring every time the playhead passes through it.
  if (row == 1) {
    bool isSelected = ch2EditMode
      ? (funcMode && ch2FuncSel == (uint8_t)(i - 8))
      : (funcMode && (funcSel != FUNC_NONE) && ((int)(i-8) == (int)funcSel));
    if (withLabel) {
      const int LBL_Y = by + bH + 2;
      const int LBL_H = 18;
      // CH2 EDIT swaps the label set — ch2's own FUNC page, ch1's row
      // untouched everywhere else. ch2EditMode entry/exit sets fullDirty,
      // so the swap repaints without any extra plumbing.
      const char* fn = ch2EditMode ? CH2FUNCNAMES[i - 8] : FUNCNAMES[i - 8];

      bool funcActive = funcMode && !isSelected;

      uint16_t lblBg  = isSelected ? C_BG  : (funcActive ? C_RED  : 0x000F);
      uint16_t lblBdr = isSelected ? C_RED : (funcActive ? C_RED  : C_BLU);
      uint16_t lblTxt = isSelected ? C_RED : (funcActive ? C_WHT  : C_CYN);

      tft.fillRect(bx, LBL_Y, bW, LBL_H, lblBg);
      tft.drawRect(bx, LBL_Y, bW, LBL_H, lblBdr);
      tft.setTextColor(lblTxt); tft.setTextSize(1);
      int fw = strlen(fn) * 6;
      tft.setCursor(bx + (bW - fw) / 2, LBL_Y + 6);
      tft.print(fn);
    }
    if (isSelected) tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_RED);
  }
}

// Original entry point — full repaint including the row-1 label strip.
// Every pre-existing call site uses this unchanged; only the playback
// cursor-chase paths call drawStepCellEx(i, false) directly.
void drawStepCell(uint8_t i) { drawStepCellEx(i, true); }

// drawFuncCell: repaints ONLY the bottom-row (row 1) FUNC label strip and the
// cell's perimeter ring for cell i (8..15) — the step body (background, note
// bar, number, indicator dots) is left untouched. Entering/leaving FUNC and
// moving the FUNC selection change only those two things (the body is invariant
// under funcMode), so the funcDirty batcher uses this INSTEAD of a full
// drawStepCell: the old path erased each cell to background and repainted it,
// which is the flash of the whole bottom row you see on every 7+8 press.
// The perimeter ring at (bx-1,by-1) is SHARED by the yellow note-edit ring, the
// violet CH2-step ring and the red FUNC-selected ring — the order below is the
// exact draw order from drawStepCellEx, so no marker is lost and no stale ring
// is left when the selection clears (the none case erases that slot to C_BG).
void drawFuncCell(uint8_t i) {
  bmFillDrumBuffer();  // GP2 top-up — same discipline as every other draw path

  const int bW=36, bH=58, bSp=3, sX=4;
  const int rY[2] = {38, 98};
  int col = i % 8;
  int bx  = sX + col*(bW+bSp);
  int by  = rY[1];                 // row 1 only

  bool noteEditing = pNoteEdit[i] || pStepEdit[i];
  bool isSelected  = ch2EditMode
    ? (funcMode && ch2FuncSel == (uint8_t)(i - 8))
    : (funcMode && (funcSel != FUNC_NONE) && ((int)(i-8) == (int)funcSel));

  // Perimeter ring — reproduce drawStepCellEx's draw order exactly. When none
  // apply the slot is erased to C_BG (drawStepCellEx did this via its full
  // fillRect erase, which this path deliberately skips).
  bool wantYellow = noteEditing;
  bool wantViolet = !noteEditing && ch2SynthMode && ch2Steps[i];
  bool wantRed    = isSelected;
  if (!wantYellow && !wantViolet && !wantRed) {
    tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_BG);
  } else {
    if (wantYellow)      tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_YEL);
    else if (wantViolet) tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_CH2);
    if (wantRed)         tft.drawRoundRect(bx-1, by-1, bW+2, bH+2, 4, C_RED);
  }

  // FUNC label strip (self-erasing within its own rect) — verbatim from the
  // withLabel branch of drawStepCellEx so colours/geometry stay identical.
  const int LBL_Y = by + bH + 2;
  const int LBL_H = 18;
  const char* fn = ch2EditMode ? CH2FUNCNAMES[i - 8] : FUNCNAMES[i - 8];
  bool funcActive = funcMode && !isSelected;
  uint16_t lblBg  = isSelected ? C_BG  : (funcActive ? C_RED  : 0x000F);
  uint16_t lblBdr = isSelected ? C_RED : (funcActive ? C_RED  : C_BLU);
  uint16_t lblTxt = isSelected ? C_RED : (funcActive ? C_WHT  : C_CYN);
  tft.fillRect(bx, LBL_Y, bW, LBL_H, lblBg);
  tft.drawRect(bx, LBL_Y, bW, LBL_H, lblBdr);
  tft.setTextColor(lblTxt); tft.setTextSize(1);
  int fw = strlen(fn) * 6;
  tft.setCursor(bx + (bW - fw) / 2, LBL_Y + 6);
  tft.print(fn);
}

// =====================================================================
// DISPLAY — VALUE STRIP
// =====================================================================
void drawValStrip() {
  bmFillDrumBuffer();  // text-heavy strip, redrawn on every FUNC selection and pot tick

  const int VS_Y=12, VS_H=20, VS_W=40;
  tft.fillRect(0, VS_Y, 320, VS_H, C_BG);

  // EASTER EGG: Acid Walks pattern strip — shown when active, unless the
  // user has entered FUNC mode (FUNC's own value strip takes priority so
  // KEY/SOUND/etc selection remains visible and usable as normal)
  if (walksMode && !funcMode) {
    tft.setTextSize(1);
    for (uint8_t t = 0; t < NUM_WALKS; t++) {
      bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
      int tx = t * VS_W;
      bool isCur = (t == curWalk);
      tft.fillRect(tx, VS_Y, VS_W, VS_H, isCur ? C_AMB : C_AMBBG);
      tft.drawRect(tx, VS_Y, VS_W, VS_H, isCur ? C_WHT : C_AMBBR);
      tft.setTextColor(isCur ? C_BG : C_AMB);
      int fw = strlen(VSTRIP_WALKS[t]) * 6;
      tft.setCursor(tx + (VS_W - fw) / 2, VS_Y + (VS_H-7) / 2);
      tft.print(VSTRIP_WALKS[t]);
    }
    return;
  }

  // ── CH2 FUNC value strips ─────────────────────────────────────────
  // Sits before the funcSel guard below: funcSel stays FUNC_NONE for the
  // whole ch2 FUNC session (see CH2 FUNC PAGE comment), so without this
  // branch the strip would draw blank.
  if (ch2EditMode && funcMode) {
    if (ch2FuncSel > 7) return;   // no function selected yet — blank, ch1 parity
    tft.setTextSize(1);
    // Every ch2FuncSel case falls through to the shared label strip below —
    // activeIdx lights whichever tile applies for that page.
    const char** labels = nullptr;
    int activeIdx = -1;
    switch (ch2FuncSel) {
      case 0: labels = CH2_SND_NAMES;    // SND1 — engines 0-7
              activeIdx = (ch2Sound < 8) ? ch2Sound : -1;
              break;
      case 1: labels = &CH2_SND_NAMES[8];  // SND2 — engines 8-15, same array
              // sliced 8 entries in (contiguous, so this just works as a
              // const char** — no duplicate name table to keep in sync).
              activeIdx = (ch2Sound >= 8) ? (ch2Sound - 8) : -1;
              break;
      case 2: labels = CH2_VS_PITCH;  activeIdx = ch2PitchMode; break;  // moved from slot 1
      case 3: labels = CH2_VS_ECHO;   activeIdx = ch2EchoSel;   break;
      case 4: labels = CH2_VS_VERB;   activeIdx = ch2VerbSel;   break;
      case 5: labels = CH2_VS_EUC;    activeIdx = (ch2EucSel == 255) ? -1 : ch2EucSel; break;
      case 6: labels = CH2_VS_EVOL;   activeIdx = ch2EvolSel;   break;
      case 7: {  // REC — pot-motion recorder status banner
        bool rec = ch2Recording;
        bool clr = gCh2RecClrFlashMs && (millis() - gCh2RecClrFlashMs) < 700;
        tft.fillRect(0, VS_Y, 320, VS_H, rec ? 0x6000 : 0x0861);
        tft.drawRect(0, VS_Y, 320, VS_H, rec ? C_RED : C_CH2);
        tft.setTextColor(C_WHT); tft.setCursor(4, VS_Y + (VS_H - 7) / 2);
        if (clr) { tft.print("REC CLEARED - lanes wiped"); return; }
        tft.print(rec ? "* RECORDING - move pots (tap=stop)  "
                      : "REC  tap=start  hold=clear   ");
        if ((ch2AutoRec | ch2RecActive) & 1) tft.print((ch2RecActive & 1) ? "*OCT " : "OCT ");
        if ((ch2AutoRec | ch2RecActive) & 2) tft.print((ch2RecActive & 2) ? "*AMT " : "AMT ");
        if ((ch2AutoRec | ch2RecActive) & 4) tft.print((ch2RecActive & 4) ? "*DCY " : "DCY ");
        if (ch2AutoRec | ch2RecActive) { tft.print(ch2AutoBars); tft.print("BAR"); }
        return;
      }
      default: return;  // unreachable — all 8 slots live
    }
    for (uint8_t t = 0; t < 8; t++) {
      bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
      int tx = t * VS_W;
      bool isCur = (t == (uint8_t)activeIdx);
      // Violet accents — matches the ch2 trigger ring.
      uint16_t fill = isCur ? C_CH2 : 0x0861;
      uint16_t edge = isCur ? C_WHT : C_DGR;
      uint16_t txt  = isCur ? C_WHT : C_MGR;
      // EUC saved-custom tiles get a green edge (same "you chose this"
      // green HARM's lock state used to use) so it's visually obvious the
      // slot no longer plays the stock euclidean fill. A brief white pulse
      // marks the instant a save actually lands.
      if (ch2FuncSel == 5 && (ch2EucSavedMask & (1 << t))) {
        edge = isCur ? C_WHT : C_GRN;
      }
      if (t == (uint8_t)ch2EucFlashTile) {
        fill = C_WHT; edge = C_WHT; txt = C_BG;
      }
      tft.fillRect(tx, VS_Y, VS_W, VS_H, fill);
      tft.drawRect(tx, VS_Y, VS_W, VS_H, edge);
      tft.setTextColor(txt);
      int fw = strlen(labels[t]) * 6;
      tft.setCursor(tx + (VS_W - fw) / 2, VS_Y + (VS_H - 7) / 2);
      tft.print(labels[t]);
    }
    return;
  }

  if (!funcMode || funcSel == FUNC_NONE) return;

  tft.setTextSize(1);

  // TEMPO: 8 BPM tiles
  if (funcSel == FUNC_TEMPO) {
    int activeT = -1;
    for (int t = 0; t < 8; t++) {
      if (TEMPO_PRESETS[t] == seq.tempo) { activeT = t; break; }
    }
    for (uint8_t t = 0; t < 8; t++) {
      bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
      int tx = t * VS_W;
      bool isCur = (t == (uint8_t)activeT);
      tft.fillRect(tx, VS_Y, VS_W, VS_H, isCur ? C_CYN  : 0x0861);
      tft.drawRect(tx, VS_Y, VS_W, VS_H, isCur ? C_WHT  : C_DGR);
      tft.setTextColor(isCur ? C_BG : C_MGR);
      int fw = strlen(VSTRIP_BPM[t]) * 6;
      tft.setCursor(tx + (VS_W - fw) / 2, VS_Y + (VS_H-7) / 2);
      tft.print(VSTRIP_BPM[t]);
    }
    return;
  }

  // FX: full-width info banner
  if (funcSel == FUNC_FX) {
    tft.fillRect(0, VS_Y, 320, VS_H, 0x000F);
    tft.drawRect(0, VS_Y, 320, VS_H, C_YEL);
    tft.setTextColor(C_YEL);
    tft.setCursor(4, VS_Y+6);
    bmPrintFed("FX ASSIGN — use pads 1-8 to select effect, then any pad to assign");
    return;
  }

  // PLEN: 16 individual step tiles
  if (funcSel == FUNC_PLEN) {
    const int TW = 320 / 16;
    for (uint8_t t = 0; t < 16; t++) {
      bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
      int tx    = t * TW;
      bool active  = (t < seq.len);
      bool isLast  = (t == seq.len - 1);
      tft.fillRect(tx, VS_Y, TW, VS_H, isLast ? C_CYN  : (active ? 0x0841 : C_BG));
      tft.drawRect(tx, VS_Y, TW, VS_H, isLast ? C_WHT  : (active ? C_CYN  : C_DGR));
      tft.setTextColor(isLast ? C_BG : (active ? C_CYN : C_DGR));
      tft.setCursor(tx + (TW-6)/2, VS_Y + (VS_H-7)/2);
      tft.print(t+1);
    }
    return;
  }

  // All other functions: 8 equal tiles
  const char** labels = nullptr;
  int activeIdx = -1;

  switch (funcSel) {
    case FUNC_KEY: {  // MODE: several tiles can be lit at once, labels show state
      static const char* const ACC_LBL[3] = {"ACC L", "ACC M", "ACC H"};
      const char* lbl[8] = {"S:OFF", "S:HLF", "S:FUL", "CLASC", "CLEAN",
                            gAccSweepOn ? "SWP" : "swp", ACC_LBL[gAccentLvl % 3],
                            gAcidDriveOn ? "DRIVE" : "drive"};
      const bool on[8] = {gSynthSwing == 0, gSynthSwing == 1, gSynthSwing == 2,
                          !gAcidEnvClean, gAcidEnvClean, gAccSweepOn,
                          gAccentLvl != 1, gAcidDriveOn};
      for (uint8_t t = 0; t < 8; t++) {
        bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
        int tx = t * VS_W;
        tft.fillRect(tx, VS_Y, VS_W, VS_H, on[t] ? C_CYN : 0x0861);
        tft.drawRect(tx, VS_Y, VS_W, VS_H, on[t] ? C_WHT : C_DGR);
        tft.setTextColor(on[t] ? C_BG : C_MGR);
        int fw = strlen(lbl[t]) * 6;
        tft.setCursor(tx + (VS_W - fw) / 2, VS_Y + (VS_H - 7) / 2);
        tft.print(lbl[t]);
      }
      return;
    }
    case FUNC_PAT:
      labels = VSTRIP_PAT;
      activeIdx = (int)curPreset;
      break;
    case FUNC_SOUND:
      // ch2 engine labels moved to the CH2 FUNC page (branch above) —
      // SOUND is ch1's again in every mode.
      labels = VSTRIP_SND;
      for (int s=0; s<8; s++) if (SOUND_MAP[s] == seq.sound) { activeIdx=s; break; }
      break;
    case FUNC_WALK:
      labels = VSTRIP_WLK;
      activeIdx = kwMode;
      break;
    case FUNC_PATMODE:
      labels = VSTRIP_PMD;
      activeIdx = (int)rrMode;
      break;
    default: break;
  }

  if (!labels) return;

  for (uint8_t t = 0; t < 8; t++) {
    bmFillDrumBuffer();  // one tile per iteration — keep GP2 fed
    int tx = t * VS_W;
    bool isCur = (t == (uint8_t)activeIdx);
    tft.fillRect(tx, VS_Y, VS_W, VS_H, isCur ? C_CYN  : 0x0861);
    tft.drawRect(tx, VS_Y, VS_W, VS_H, isCur ? C_WHT  : C_DGR);
    tft.setTextColor(isCur ? C_BG : C_MGR);
    int fw = strlen(labels[t]) * 6;
    tft.setCursor(tx + (VS_W - fw) / 2, VS_Y + (VS_H - 7) / 2);
    tft.print(labels[t]);
  }
}

// =====================================================================
// DISPLAY — POT BARS
// =====================================================================
// DCY bar width: gDecaySpeed is deliberately FROZEN while in CH2 EDIT (see
// updateControl()'s ch2EditMode branch) so twisting the knob there doesn't
// also warp ch1's live bassline decay. But the pot IS live in that mode —
// it's driving ch2Amount instead — so the on-screen bar needs to read
// whichever one is actually moving, or it looks broken (pot works, bar
// doesn't) even though the DCY-pot-fed variable behind it is correct.
static inline int dcyBarWidth(int W) {
  if (ch2EditMode) return constrain(((int)ch2Amount * W) / 255, 0, W);
  return constrain((int)((gDecaySpeed - 3) * W) / 1023, 0, W);
}

// The strip right of the DCY bar (x=224..320). Shared by drawBars() and the
// full-redraw path, which previously each printed the KEY WALK label with
// their own copy of the same three lines — and both leaked that acid-only
// label onto the DRIFT screen. One helper now owns the region so the two
// paths can't drift apart again.
//
// Acid keeps the KEY WALK label here. DRIFT shows nothing in this region
// now — HARM used to mirror its auto-walk status here so it stayed visible
// after navigating away from the HARM page, but EVOLVE has no equivalent
// running state worth surfacing outside its own value-strip tile (which
// already shows the active intensity preset whenever that page is open).
// The fillRect is unconditional — switching engines must actively wipe the
// other engine's text, not merely decline to redraw it.
// Set when something else has painted over the x=224 tag region (full
// redraw, ACCENT EDIT), so the next drawDcyRowTag() repaints even though
// its content hasn't changed. A global rather than a defaulted parameter
// because .ino auto-prototyping and default arguments don't mix well.
bool gDcyTagForce = true;

void drawDcyRowTag(int y, int barH, int rowPitch) {
  // Repaint ONLY when the content changes. drawBars() runs on every barDirty
  // pass and pot movement sets that constantly, so an unconditional
  // fillRect+print here flashes on every call. That went unnoticed for the
  // KEY WALK label — dim grey on black barely registers — but the bright
  // green DRIFT walk tag made it obvious. Same fix drawBars() already uses
  // for the bar fills themselves (prevDcyw / prevCh2Edit).
  static bool    lastCh2    = false;
  static uint8_t lastKw     = 0;
  static const char* lastTop = nullptr;
  // Gesture legends show ONLY on pages whose HOLD does something you can't
  // guess from looking — contextual help that disappears when it stops being
  // relevant, rather than permanent text you stop seeing after a week. The
  // rows above the DCY row are free in DRIFT (acid uses them for the Acid
  // Walks name and the tempo readout), but BOTH get cleared whenever their
  // bar repaints, so this helper has to own them or a pot move wipes them.
  //
  // KBRD/NOTE's "transpose" hint lived here — removed along with the page.
  // HARM's "hold=count / tap=select" hint went with HARM — EVOLVE has no
  // hold gesture at all, it's a plain tap-select page like ECHO/VERB/PITCH.
  const char* hintTop = nullptr;
  const char* hintBot = nullptr;
  if (ch2EditMode && funcMode) {
    if (ch2FuncSel == 5) { hintTop = "hold=save";  hintBot = "tap=load";   }
  }
  if (!gDcyTagForce && ch2EditMode == lastCh2 &&
      hintTop == lastTop && kwMode == lastKw) return;
  gDcyTagForce = false;
  lastCh2 = ch2EditMode;
  lastKw = kwMode;               lastTop = hintTop;

  // Top up GP2 before the SPI below. Every other draw path in this file does
  // this — drawStepCellEx, drawValStrip, drawInfoStrip, drawMain, loop1 —
  // because an uninterrupted burst of TFT writes starves the drum/DRIFT ring
  // buffer. This helper was added later and never got it: up to 14 tft calls
  // (three fillRects plus the legend text) with no top-up in between. Cheap
  // no-op when the buffer is already full.
  bmFillDrumBuffer();

  // Clear the two rows above whenever a legend appears OR disappears — on the
  // way out this wipes it, on the way in it clears whatever was there before.
  tft.fillRect(224, y - rowPitch * 2, 96, barH + 1, C_BG);
  tft.fillRect(224, y - rowPitch,     96, barH + 1, C_BG);
  if (hintTop) {
    tft.setTextColor(C_MGR);              // grey — secondary to the green status
    tft.setCursor(224, y - rowPitch * 2); tft.print(hintTop);
    tft.setCursor(224, y - rowPitch);     tft.print(hintBot);
  }

  tft.fillRect(224, y, 96, barH + 1, C_BG);
  if (ch2EditMode) return;   // no DCY-row status text needed — EVOLVE's tile
                              // highlight in the value strip already shows
                              // its state, same as ECHO/VERB/EUC never
                              // needed one either. HARM's SEQ/BARS readout
                              // went with HARM.
  // KEY WALK status. kwMode 0 is the default, so printing "OFF" was just
  // noise on the acid screen — blank it and let the empty space mean off,
  // matching the DRIFT walk tag above. When a walk IS running this is the
  // only on-screen indication of WHICH one (4TH / OCTWAVE / VAMP3 / ...),
  // so the label itself earns its place — don't remove it outright.
  if (kwMode == 0) return;                 // region already cleared above
  tft.setTextColor(C_CYN);
  tft.setCursor(224, y);
  tft.print(KWNAMES[kwMode]);
}

void drawBars() {
  // Top up GP2 before the SPI burst below. drawBars() does ~23 tft writes
  // with no feed points, which was survivable when barDirty only fired on a
  // pot move. V5 sets it far more often — an EVOLVE mutation, ch2 FUNC
  // page switches and FUNC enter/exit all mark it — so the same unfed burst
  // now happens routinely while GP2 may be carrying DRIFT rather than cheap
  // drum samples. drawDcyRowTag() at the end feeds again, splitting the run.
  bmFillDrumBuffer();
  const int bY=180, bP=10, bBarH=6;

  static int      prevCw      = -1;
  static int      prevResW    = -1;
  static int      prevDcyw    = -1;
  static bool     prevTempMode= false;
  static bool     prevMixEdit = false;
  static bool     prevSetEdit = false;   // tracks SETTINGS-mode transitions
  static bool     prevCh2Edit    = false;  // tracks DRIFT-edit transitions so
                                           // the RES/DTUN label repaints once
                                           // on entering/leaving DRIFT
  static uint8_t  prevCh2Snd     = 255;    // engine change -> DTUN/-- label refresh

  // Bar borders are drawn ONCE in drawMain() via drawBarBorders().
  // All fills are inset by 1px (x=37, y+1, w=178, h=bBarH-2) so border pixels
  // are never touched.
  //
  // Each bar is drawn in a single pass to avoid flicker:
  //   1. Draw the coloured fill from the left edge up to the current value.
  //   2. Erase only the remainder to the right (BG fill from cw to FW).
  // This way no full-black flash appears between erase and fill.
  const int FX = 37;        // inset x
  const int FW = 178;       // inset width
  const int FH = bBarH - 2; // inset height

  // Helper lambda — draw bar fill in one clean pass, no flash
  // col=fill colour, val=filled width (0..FW), fy=top-left y of interior
  auto drawBarFill = [&](int fy, int val, uint16_t col) {
    if (val > 0)   tft.fillRect(FX,        fy, val,      FH, col);
    if (val < FW)  tft.fillRect(FX + val,  fy, FW - val, FH, C_BG);
  };

  // CUT (OCT in DRIFT). The DRIFT fill uses C_CH2 so all three DRIFT pot
  // bars share the azure identity — previously this bar stayed C_RED
  // while RES/DCY went azure, leaving the first bar an odd one out.
  // ch2EditMode is in the refresh test so it repaints on entering/leaving
  // DRIFT, not only when the pot moves.
  // The width TESTED for change must be the width actually DRAWN. This used
  // to compute cw from the DRIFT/acid source, test only that, then draw a
  // separate mix bar from mixAcidLevel inside the if. During MIX EDIT the
  // tested value never moved — the DRIFT pot handler is skipped while
  // mixing, so ch2OctDisplay is frozen — so the ACID bar never repainted as
  // you turned the pot. The gain WAS changing; you just couldn't see it.
  // The DRIFT and DRUM mix bars below already tested their own mix level;
  // only this one was inverted.
#if BOARD_V6
  // SETTINGS page, V6 board: the SYNC setting sits right of the DPTH value
  // (x 254-319, that row's spare space). Pads 14/15/16 = OFF/IN/OUT.
  static uint8_t prevSyncShown = 255;
  auto drawSyncTag = [&]() {
    static const char* const SYNC_NAMES[3] = {"OFF", "IN", "OUT"};
    tft.fillRect(254, bY, 66, bBarH+1, C_BG);
    tft.setTextColor(gSyncSel == SYNC_SEL_OFF ? C_DGR : (gSyncSel == SYNC_SEL_OUT ? C_MGN : C_CYN));
    tft.setCursor(254, bY); tft.print("SYNC "); tft.print(SYNC_NAMES[gSyncSel % 3]);
    prevSyncShown = gSyncSel;
  };
#endif
  // 6.3: on the FUNC TEMPO page the CUT pot sets BPM, so the BPM bar
  // lives in the CUT row (it used to sit in the RES row).
  const bool tempoCut = funcMode && funcSel == FUNC_TEMPO && !setEditMode && !mixEditMode && !ch2EditMode;
  static bool     prevTempoCut = false, prevTempoFlash = false, walkTagForce = false;
  static uint16_t prevTempoCutVal = 0;
  if (tempoCut) {
    const bool flash = (tapLastMs > 0 && (millis() - tapLastMs) < 200);
    if (!prevTempoCut || seq.tempo != prevTempoCutVal || flash != prevTempoFlash) {
      const int bw = constrain(((int)(seq.tempo - 40) * FW) / 260, 0, FW);
      drawBarFill(bY + 1, bw, flash ? C_WHT : C_CYN);
      tft.fillRect(224, bY, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY, 36, bBarH+1, C_BG);
      tft.setTextColor(C_CYN); tft.setCursor(4,   bY); tft.print("BPM");
      tft.setTextColor(C_CYN); tft.setCursor(224, bY); tft.print(seq.tempo);
      if (!prevTempoCut) tft.drawRect(36, bY, 180, bBarH, C_CYN);
      prevTempoCutVal = seq.tempo; prevTempoFlash = flash;
    }
    prevTempoCut = true;
  } else if (prevTempoCut) {
    // Leaving TEMPO: put the CUT label, border and fill back, and let the
    // Acid Walks name repaint at x=224.
    prevTempoCut = false;
    tft.fillRect(0, bY, 36, bBarH+1, C_BG);
    tft.fillRect(224, bY, 96, bBarH+1, C_BG);
    tft.setTextColor(C_WHT); tft.setCursor(4, bY); tft.print("CUT");
    tft.drawRect(36, bY, 180, bBarH, C_DGR);
    prevCw = -1; walkTagForce = true;
  }
  int cw = setEditMode ? constrain((gEnvCutNorm * FW) / 255, 0, FW)
         : mixEditMode ? constrain((mixAcidLevel * FW) / 255, 0, FW)
         : ch2EditMode ? constrain((int)((ch2OctDisplay * FW) / 1023), 0, FW)
                       : constrain((gCutoffDisplay * FW) / 255, 0, FW);
  if (!tempoCut && (cw != prevCw || mixEditMode != prevMixEdit || setEditMode != prevSetEdit || ch2EditMode != prevCh2Edit)) {
    if (setEditMode) {
      drawBarFill(bY + 1, cw, C_CYN);
      tft.fillRect(224, bY, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY, 36, bBarH+1, C_BG);
      tft.setTextColor(C_CYN); tft.setCursor(4, bY); tft.print("DPTH");
      tft.setTextColor(C_CYN); tft.setCursor(224, bY); tft.print(gEnvCutNorm);
#if BOARD_V6
      drawSyncTag();
#endif
    } else if (mixEditMode) {
      drawBarFill(bY + 1, cw, C_AMB);
      tft.fillRect(224, bY, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY, 36, bBarH+1, C_BG);
      tft.setTextColor(C_AMB); tft.setCursor(4, bY); tft.print("ACID");
    } else {
      drawBarFill(bY + 1, cw, ch2EditMode ? C_CH2 : C_RED);
    }
    prevCw = cw;
  }
#if BOARD_V6
  if (setEditMode && gSyncSel != prevSyncShown) drawSyncTag();
  if (!setEditMode) prevSyncShown = 255;   // repaint on the next entry
#endif

  // EASTER EGG: show the active Acid Walks track name to the right of the
  // CUT bar (this area is otherwise unused on this row).
  if (!mixEditMode && !setEditMode && !tempoCut) {
    static bool prevWalksMode = false;
    static uint8_t prevWalkShown = 255;
    if (walkTagForce || walksMode != prevWalksMode || (walksMode && curWalk != prevWalkShown)) {
      walkTagForce = false;
      tft.fillRect(224, bY, 96, bBarH+1, C_BG);
      if (walksMode) {
        tft.setTextColor(C_AMB);
        tft.setCursor(224, bY);
        tft.print(WALK_FULLNAMES[curWalk]);
      }
      prevWalksMode = walksMode; prevWalkShown = curWalk;
    }
  }

  // RES / MIX(DRIFT). (6.3: BPM moved to the CUT row — see above.)
  const bool tempoMode = false;
  if (setEditMode) {
    int rsw = constrain(((gHpCutMax - 110) * FW) / 80, 0, FW);   // brighter = fuller bar
    if (rsw != prevResW || setEditMode != prevSetEdit) {
      drawBarFill(bY + bP + 1, rsw, C_CYN);
      tft.fillRect(224, bY+bP, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY+bP, 36, bBarH+1, C_BG);
      tft.setTextColor(C_CYN); tft.setCursor(4, bY+bP); tft.print("TONE");
      tft.setTextColor(C_CYN); tft.setCursor(224, bY+bP); tft.print(gHpCutMax);
      prevResW = rsw;
    }
  } else if (mixEditMode) {
    int dmw = constrain((mixDriftLevel * FW) / 255, 0, FW);
    if (dmw != prevResW || mixEditMode != prevMixEdit) {
      drawBarFill(bY + bP + 1, dmw, C_AMB);
      tft.fillRect(224, bY+bP, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY+bP, 36, bBarH+1, C_BG);
      tft.setTextColor(C_AMB); tft.setCursor(4, bY+bP); tft.print("DRFT");
      prevResW = dmw;
    }
  } else {
    int rw = ch2EditMode ? (constrain((int)ch2AmtDisplay, 0, 1023) * FW) / 1023
                         : (constrain((int)gResonanceDisplay, 0, 1023) * FW) / 1023;
    if (rw != prevResW || tempoMode != prevTempMode || mixEditMode != prevMixEdit
        || ch2EditMode != prevCh2Edit || ch2Sound != prevCh2Snd) {
      drawBarFill(bY + bP + 1, rw, ch2EditMode ? C_CH2 : C_YEL);
      tft.fillRect(224, bY+bP, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY+bP, 36, bBarH+1, C_BG);
      // DRIFT relabels this pot DTUN (detune); azure to match the mode.
      // This live refresh was the culprit: it repainted "RES" on every
      // pot move, stomping the DTUN that drawBarLabels() had written.
      if (ch2EditMode) { tft.setTextColor(C_CH2); tft.setCursor(4, bY+bP);
                         tft.print(CH2_AMT_LABELS[ch2Sound & 15]); }
      else             { tft.setTextColor(C_WHT); tft.setCursor(4, bY+bP); tft.print("RES");  }
      if (tempoMode != prevTempMode) tft.drawRect(36, bY+bP, 180, bBarH, C_DGR);
      prevResW = rw; prevTempMode = tempoMode;
    }
  }

  // DCY / MIX(DRUMS)
  if (setEditMode) {
    int spw = constrain(((gEnvDecayDiv - 2) * FW) / 18, 0, FW);
    if (spw != prevDcyw || setEditMode != prevSetEdit) {
      drawBarFill(bY + bP*2 + 1, spw, C_CYN);
      tft.fillRect(224, bY+bP*2, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY+bP*2, 36, bBarH+1, C_BG);
      tft.setTextColor(C_CYN); tft.setCursor(4, bY+bP*2); tft.print("SPD");
      tft.setTextColor(C_CYN); tft.setCursor(224, bY+bP*2); tft.print(gEnvDecayDiv);
#if BOARD_V6
      tft.setTextColor(C_DGR); tft.setCursor(254, bY+bP*2); tft.print("P14-16");
#endif
      prevDcyw = spw;
    }
    prevSetEdit = true;
    prevMixEdit = mixEditMode;
    gDcyTagForce = true;   // SETTINGS paints over x=224; repaint on exit
    return;   // SETTINGS owns this row — skip the WALK-label row below
  } else if (mixEditMode) {
    int rmw = constrain((mixDrumLevel * FW) / 255, 0, FW);
    if (rmw != prevDcyw || mixEditMode != prevMixEdit) {
      drawBarFill(bY + bP*2 + 1, rmw, C_AMB);
      tft.fillRect(224, bY+bP*2, 96, bBarH+1, C_BG);
      tft.fillRect(0, bY+bP*2, 36, bBarH+1, C_BG);
      tft.setTextColor(C_AMB); tft.setCursor(4, bY+bP*2); tft.print("DRUM");
      prevDcyw = rmw;
    }
    prevMixEdit = true;
    gDcyTagForce = true;  // MIX EDIT paints over x=224; repaint on exit
    return;  // skip the normal WALK-label row below — MIX EDIT owns this row
  } else {
    int dcyw = ch2EditMode ? constrain((int)((ch2DcyDisplay * FW) / 1023), 0, FW)
                           : dcyBarWidth(FW);
    if (dcyw != prevDcyw || mixEditMode != prevMixEdit || ch2EditMode != prevCh2Edit) {
      drawBarFill(bY + bP*2 + 1, dcyw, ch2EditMode ? C_CH2 : C_MGR);
      prevDcyw = dcyw;
    }
  }
  prevMixEdit    = mixEditMode;
  prevSetEdit    = setEditMode;
  prevCh2Edit    = ch2EditMode;
  prevCh2Snd     = ch2Sound;

  // Right of the DCY bar: KEY WALK on acid, PATT's gesture legend on DRIFT
  // (see drawDcyRowTag — HARM's auto-walk status used to live here too).
  drawDcyRowTag(bY + bP*2, bBarH, bP);
}

// =====================================================================
// DISPLAY — INFO STRIP
// =====================================================================
void drawInfoStrip() {
  bmFillDrumBuffer();  // text-heavy strip

  const int IS_Y = 213;
  tft.drawFastHLine(0, IS_Y, SW, C_DGR);
  tft.fillRect(0, IS_Y+1, SW, SH-(IS_Y+1), C_BG);

  const int ty = IS_Y + 10;

  if (mixEditMode) {
    tft.setTextSize(1);
    tft.setTextColor(C_AMB);
    tft.setCursor(4, ty);
    bmPrintFed("MIX EDIT - CUT=ACID RES=DRFT DCY=DRUM (15+16=exit)");
    return;
  }

  // DRIFT edit banner — the channel finally gets its name on screen.
  // Same takeover idiom as ACCENT EDIT above; azure = DRIFT identity.
  if (ch2EditMode) {
    tft.setTextSize(1);
    tft.setTextColor(C_CH2);
    tft.setCursor(4, ty);
    bmPrintFed("DRIFT EDIT - FUNC:NOTE = play top row; 11+12=KEYS, 9+10=drums");
    return;
  }

  // Layout (320px total):
  //  x=4   BPM:nnn      alloc 48px  → x=52
  //  x=52  Key Scl Oct  alloc 66px  → x=118
  //  x=118 Sound        alloc 36px  → x=154
  //  x=154 nSTEP        alloc 42px  → x=196
  //  x=196 Walk mode    alloc 48px  → x=244
  //  x=244 Pat mode     alloc 36px  → x=280
  //  x=280 [PLAY/STOP]  alloc 36px  → x=316
  //  x=316 S (sync)                 → x=322

  tft.setTextSize(1);

  tft.setTextColor(C_CYN);
  tft.setCursor(4, ty); tft.print("BPM:"); tft.print(seq.tempo);

  tft.setTextColor(C_WHT);
  tft.setCursor(52, ty);
  tft.print(NNAMES[seq.key]); tft.print(" ");
  const char* scShort[] = {"CHR","MAJ","MIN","PNT","BLU"};
  tft.print(scShort[constrain((int)seq.scale, 0, 4)]);
  tft.print(" O"); tft.print(seq.octave);

  bmFillDrumBuffer();  // mid-strip top-up — text above ≈ 15 chars, more below
  tft.setTextColor(C_MGR);
  tft.setCursor(118, ty);
  { int sslot = 0;
    for (int s=0; s<8; s++) if (SOUND_MAP[s] == seq.sound) { sslot=s; break; }
    tft.print(VSTRIP_SND[sslot]);
  }

  tft.setTextColor(C_GRN);
  tft.setCursor(154, ty);
  tft.print(seq.len); tft.print("ST");

  bmFillDrumBuffer();  // mid-strip top-up
  tft.setTextColor(kwMode > 0 ? C_CYN : C_DGR);
  tft.setCursor(196, ty);
  tft.print(kwMode > 0 ? KWNAMES[kwMode] : "WALK");

  tft.setTextColor(rrMode > 0 ? C_CYN : C_DGR);
  tft.setCursor(244, ty);
  tft.print(VSTRIP_PMD[rrMode]);

  tft.setTextColor(acidPlaying ? C_GRN : C_YEL);
  tft.setCursor(280, ty);
  tft.print(acidPlaying ? "[PLAY]" : "[STOP]");

  if (syncOk) {
    // Only one character of width is allocated here (see the x=316/x=322
    // layout comment above), so direction is shown by colour rather than
    // by a second letter: cyan for SYNC IN (unchanged), magenta for SYNC
    // OUT.
    tft.setTextColor(syncOutMode ? C_MGN : C_CYN);
    tft.setCursor(316, ty);
    tft.print("S");
  }
}

// =====================================================================
// DISPLAY — MAIN SCREEN (full redraw)
// =====================================================================
// Shared bar drawing constants
#define BAR_Y    180
#define BAR_P     10
#define BAR_BARH   6

void drawBarLabels() {
  tft.setTextSize(1);
  // Clear the label column (x 0..35) for all three rows BEFORE printing.
  // Without this, calling drawBarLabels() on an engine change painted the
  // new pot-2 amount label directly over the old one — and since the
  // labels differ in width (SHMR/IDX/MIX/FOLD/DUTY/DTUN), the tail of a
  // longer previous label survived under a shorter new one, giving two
  // overlapping unreadable texts. This is the pot-2 double-text bug.
  tft.fillRect(0, BAR_Y,          36, 8, C_BG);
  tft.fillRect(0, BAR_Y+BAR_P,    36, 8, C_BG);
  tft.fillRect(0, BAR_Y+BAR_P*2,  36, 8, C_BG);
  if (ch2EditMode) {
    // DRIFT: pots mean octave / per-engine amount (or detune) / decay.
    tft.setTextColor(C_CH2); tft.setCursor(4, BAR_Y);         tft.print("OCT");
    tft.setTextColor(C_CH2); tft.setCursor(4, BAR_Y+BAR_P);   tft.print(CH2_AMT_LABELS[ch2Sound & 15]);
    tft.setTextColor(C_CH2); tft.setCursor(4, BAR_Y+BAR_P*2); tft.print("DCY");
    return;
  }
  tft.setTextColor(C_WHT); tft.setCursor(4, BAR_Y);         tft.print("CUT");
  tft.setTextColor(C_WHT); tft.setCursor(4, BAR_Y+BAR_P);   tft.print("RES");
  tft.setTextColor(C_WHT); tft.setCursor(4, BAR_Y+BAR_P*2); tft.print("DCY");
}

// Draw static bar outlines — called once on full redraw only.
// drawBars() never redraws these to avoid the flickering white-border effect.
void drawBarBorders() {
  tft.drawRect(36, BAR_Y,         180, BAR_BARH, C_DGR);  // CUT
  tft.drawRect(36, BAR_Y+BAR_P,   180, BAR_BARH, C_DGR);  // RES (C_DGR default; CYN in BPM mode)
  tft.drawRect(36, BAR_Y+BAR_P*2, 180, BAR_BARH, C_DGR);  // DCY
}

// Slot occupancy dots — drawn inside the value strip, centred above pads 3-6.
// Called once on full redraw and after any slot state change.
// Empty = hollow grey, saved = filled yellow, lastLoaded = filled black outline cyan.
void drawSlotDots() {
  const int bW=36, bSp=3, sX=4;
  const int DOT_R = 4, DOT_Y = 5;

  for (uint8_t s = 0; s < 4; s++) {
    uint8_t col = (s + 2) % 8;
    int cx      = sX + col * (bW + bSp) + bW / 2;

    tft.fillRect(cx-DOT_R-1, 0, (DOT_R+1)*2+2, 12, C_BG);

    if (!slotHasData[s]) {
      tft.drawCircle(cx, DOT_Y, DOT_R, C_DGR);          // hollow grey = empty
    } else if (gSlotPendingMask & (1 << s)) {
      tft.fillCircle(cx, DOT_Y, DOT_R, C_ORG);          // orange = saved, flash write pending (stop to commit)
      tft.drawCircle(cx, DOT_Y, DOT_R, C_RED);
    } else if ((int8_t)s == lastLoadedSlot) {
      tft.fillCircle(cx, DOT_Y, DOT_R, C_CYN);          // cyan = currently loaded
      tft.drawCircle(cx, DOT_Y, DOT_R, C_WHT);
    } else {
      tft.fillCircle(cx, DOT_Y, DOT_R, C_YEL);          // yellow = saved, not loaded
      tft.drawCircle(cx, DOT_Y, DOT_R, C_ORG);
    }
  }

  // Chain-active indicator — sits right after the pad-6/slot-4 dot (the
  // last of the four above). Only meaningful during playback; the
  // chain-build screen is a full takeover so it never needs this.
  {
    uint8_t lastCol = (3 + 2) % 8;
    int afterDotX = sX + lastCol * (bW + bSp) + bW + 2;
    tft.fillRect(afterDotX, 0, 26, 12, C_BG);
    if (chainActive) {
      tft.setTextColor(C_ORG); tft.setTextSize(1);
      tft.setCursor(afterDotX, 3); tft.print("CH");
    }
  }
}

// Save progress — only redraws the value strip when pct changes.
// Smooth orange fill, no flicker.
void drawSaveProgress(uint8_t pct) {
  static int8_t prevPct = -1;
  if (pct == prevPct) return;   // nothing changed — skip the SPI write
  prevPct = pct;

  const int VS_Y=12, VS_H=20;
  const int FX=1, FW=SW-2, FH=VS_H-2;

  // Draw border once (same colour, so cheap to repeat)
  tft.drawRect(0, VS_Y, SW, VS_H, C_ORG);

  // Fill interior: orange portion then black remainder — two rects, no full clear
  int filled = FW * pct / 100;
  if (filled > 0)        tft.fillRect(FX,          VS_Y+1, filled,      FH, 0x6200);
  if (filled < FW)       tft.fillRect(FX + filled,  VS_Y+1, FW - filled, FH, C_BG);

  // "SAVING" centred — single draw, colour flips at halfway
  const char* label = "SAVING";
  tft.setTextSize(2);
  int lw = strlen(label) * 12;
  uint16_t tcol = (filled > (SW/2 - lw/2)) ? C_WHT : C_DGR;
  tft.setTextColor(tcol);
  tft.setCursor((SW - lw) / 2, VS_Y + (VS_H - 14) / 2);
  tft.print(label);

  // Slot number — left side
  tft.setTextSize(1); tft.setTextColor(C_ORG);
  tft.setCursor(4, VS_Y + 7);
  tft.print("SLT "); tft.print(ui.slotOverlaySlot + 1);
}

// Confirmation banner in value strip after save/load completes
void drawSlotOverlay() {
  if (!ui.slotOverlay) return;

  bool expired = (millis() - ui.slotOverlayMs) > 1400;
  if (expired) {
    ui.slotOverlay        = false;
    ui.slotOverlayCleared = false;
    ui.slotProgressShow   = false;
    ui.valDirty           = true;
    drawSlotDots();   // refresh dots in case a save just populated a slot
    return;
  }

  const int VS_Y=12, VS_H=20;

  if (ui.slotOverlayCleared) {
    tft.fillRect(0, VS_Y, SW, VS_H, C_BG);
    tft.drawRect(0, VS_Y, SW, VS_H, C_DGR);
    tft.setTextSize(1); tft.setTextColor(C_DGR);
    tft.setCursor(4, VS_Y+7); tft.print("ACID SLOTS CLEARED");
  } else if (ui.slotOverlayEmpty) {
    tft.fillRect(0, VS_Y, SW, VS_H, C_BG);
    tft.drawRect(0, VS_Y, SW, VS_H, C_DGR);
    tft.setTextSize(1); tft.setTextColor(C_DGR);
    tft.setCursor(4, VS_Y+7);
    tft.print("SLOT "); tft.print(ui.slotOverlaySlot+1);
    tft.print("  —  EMPTY");
  } else if (ui.slotOverlaySave) {
    tft.fillRect(0, VS_Y, SW, VS_H, 0x0300);
    tft.drawRect(0, VS_Y, SW, VS_H, C_GRN);
    tft.setTextSize(2); tft.setTextColor(C_GRN);
    const char* label = "SAVED";
    int lw = strlen(label) * 12;
    tft.setCursor((SW-lw)/2, VS_Y + (VS_H-14)/2);
    tft.print(label);
    tft.setTextSize(1); tft.setTextColor(C_GRN);
    tft.setCursor(4, VS_Y+7); tft.print("SLT "); tft.print(ui.slotOverlaySlot+1);
  } else if (ui.slotOverlaySlot == SLOT_OVL_NOUNDO) {
    tft.fillRect(0, VS_Y, SW, VS_H, C_BG);
    tft.drawRect(0, VS_Y, SW, VS_H, C_DGR);
    tft.setTextSize(1); tft.setTextColor(C_DGR);
    tft.setCursor(4, VS_Y+7); tft.print("NOTHING TO UNDO");
  } else if (ui.slotOverlaySlot == SLOT_OVL_UNDO) {
    tft.fillRect(0, VS_Y, SW, VS_H, 0x0008);
    tft.drawRect(0, VS_Y, SW, VS_H, C_CYN);
    tft.setTextSize(2); tft.setTextColor(C_CYN);
    const char* label = "UNDO";
    int lw = strlen(label) * 12;
    tft.setCursor((SW-lw)/2, VS_Y + (VS_H-14)/2);
    tft.print(label);
  } else {
    tft.fillRect(0, VS_Y, SW, VS_H, 0x0008);
    tft.drawRect(0, VS_Y, SW, VS_H, C_CYN);
    tft.setTextSize(2); tft.setTextColor(C_CYN);
    const char* label = "LOADED";
    int lw = strlen(label) * 12;
    tft.setCursor((SW-lw)/2, VS_Y + (VS_H-14)/2);
    tft.print(label);
    tft.setTextSize(1); tft.setTextColor(C_CYN);
    tft.setCursor(4, VS_Y+7); tft.print("SLT "); tft.print(ui.slotOverlaySlot+1);
  }
}

// Skipping the fillScreen() below when already on the main screen (no other
// screen's remnants to wipe, e.g. an automatic chain-pattern switch) cuts
// real TFT time — bmFillDrumBuffer() has to synthesize enough samples to
// cover however much real time drawMain() takes, so less TFT time means
// less audio catch-up work too. Confirmed with timing instrumentation
// during development: this alone cut a ~303ms redraw (with drums playing)
// down to ~183ms by eliminating a ~103ms full-screen clear that was pure
// waste in the in-place-refresh case.
void drawMain() {
  tft.startWrite();
  if (!gSkipMainScreenClear) {
    // Full screen clear — ensures FX assign remnants (bars, info, footer) are wiped.
    // Banded (see bmFillScreenFed): the old atomic fillScreen here was the
    // "sometimes" crackle on FUNC/FX transitions — anything setting fullDirty
    // (FX-assign exit, chain abort, patch load) paid ~103ms in one call.
    bmFillScreenFed(C_BG);
    tft.fillRect(0, 96, SW, 2, C_BG);
  }
  gSkipMainScreenClear = false;  // one-shot — always clear again unless explicitly requested
  bmFillDrumBuffer();  // top up GP2 DMA buffer — drawMain() is the longest blocking call

  drawValStrip();
  drawSlotDots();
  bmFillDrumBuffer();
  // Freeze seq.cur for this loop — it takes real time to run and seq.cur
  // keeps advancing on core0 throughout, so without freezing, whichever
  // cell happens to coincide with the live value at ITS OWN draw moment
  // ends up highlighted (see comment at gDisplayCurOverride's declaration).
  gDisplayCurOverride = seq.cur;
  for (uint8_t i = 0; i < 16; i++) {
    drawStepCell(i);
    if ((i & 3) == 3) bmFillDrumBuffer();  // every 4 cells — keep buffer fed during this loop
  }
  gHighlightedStep = (uint8_t)gDisplayCurOverride;  // record what this pass actually drew
  gDisplayCurOverride = -1;                          // release — chase logic uses live seq.cur again

  // Bar labels and static borders (drawn once here; drawBars() only repaints fills)
  drawBarLabels();
  drawBarBorders();
  bmFillDrumBuffer();

  // Bar fills — inset by 1px so drawBarBorders() outlines are never touched.
  // Single-pass: colour fill then erase remainder (no full-black flash).
  const int BFX = 37, BFW = 178, BFH = BAR_BARH - 2;

  auto drawBarFillM = [&](int fy, int val, uint16_t col) {
    if (val > 0)  tft.fillRect(BFX,       fy, val,       BFH, col);
    if (val < BFW) tft.fillRect(BFX + val, fy, BFW - val, BFH, C_BG);
  };

  {
    int rw = (constrain((int)gResonanceDisplay, 0, 1023) * BFW) / 1023;
    drawBarFillM(BAR_Y + BAR_P + 1, rw, C_YEL);
  }

  // 6.3: on the TEMPO page the CUT row shows BPM (CUT pot sets tempo).
  if (funcMode && funcSel == FUNC_TEMPO && !setEditMode && !mixEditMode && !ch2EditMode) {
    tft.fillRect(0, BAR_Y, 36, 8, C_BG);
    tft.setTextColor(C_CYN); tft.setCursor(4, BAR_Y); tft.print("BPM");
    int bw = constrain(((int)(seq.tempo - 40) * BFW) / 260, 0, BFW);
    drawBarFillM(BAR_Y + 1, bw, C_CYN);
    tft.drawRect(36, BAR_Y, 180, BAR_BARH, C_CYN);
    tft.fillRect(224, BAR_Y, 96, BAR_BARH+1, C_BG);
    tft.setTextColor(C_CYN); tft.setCursor(224, BAR_Y); tft.print(seq.tempo);
  } else {
    int cw = constrain((gCutoffDisplay * BFW) / 255, 0, BFW);
    drawBarFillM(BAR_Y + 1, cw, C_RED);
  }

  int dcyw = dcyBarWidth(BFW);
  drawBarFillM(BAR_Y + BAR_P*2 + 1, dcyw, C_MGR);

  gDcyTagForce = true;   // full redraw wiped the region — repaint regardless
  drawDcyRowTag(BAR_Y + BAR_P*2, BAR_BARH, BAR_P);
  bmFillDrumBuffer();

  drawInfoStrip();
  bmFillDrumBuffer();
  tft.endWrite();
}

// Moving-playhead redraw (un-light the old step cell, light the current one).
// Pulled out of updateMain() so doDraw() can also call it BEFORE its barDirty
// early-return: turning a DRIFT pot sets barDirty every control tick, which
// otherwise returns at drawBars() on every pass and freezes the on-screen
// step. Cheap — redraws at most two cells. Grid-screen only (caller guards on
// !funcMode) so it never paints over the FUNC value tiles.
void chasePlayhead() {
  // Called every doDraw pass (see doDraw / updateMain), so it MUST be a no-op
  // unless the playhead actually moved or play/stop toggled — otherwise it
  // erase+redraws the same cell forever (the "flashing when stopped" flicker).
  // seq.cur is snapshotted ONCE and pinned via gDisplayCurOverride so the
  // highlight can't land on the wrong step if core 0 advances seq.cur partway
  // through the redraw — that divergence was leaving cells lit-but-never-
  // cleared (the orange trail). lastPlaying forces one redraw on stop so the
  // final cell drops its cursor tint (the stop handler doesn't repaint cells).
  static bool lastPlaying = false;
  uint8_t cur    = seq.cur;
  bool    playing = seqIsRunningForDisplay();
  if (gHighlightedStep == cur && playing == lastPlaying) return;
  // With nothing running there is no cursor on screen at all —
  // drawStepCellEx only tints a cell when seqIsRunningForDisplay() is
  // true. But seq.cur keeps advancing regardless (it's what clocks
  // drums on GP15, and either voice on GP2), so without this guard every
  // step repainted two cells that render identically to their unlit
  // state: no highlight moves, you just see the repaint flashing along
  // the row. Track cur so a later start doesn't erase a stale cell, and
  // bail before drawing. The playing->stopped transition still falls
  // through (lastPlaying differs) so the final lit cell drops its tint
  // exactly once.
  if (!playing && !lastPlaying) { gHighlightedStep = cur; return; }
  gDisplayCurOverride = cur;
  if (gHighlightedStep != 255 && gHighlightedStep != cur) drawStepCellEx(gHighlightedStep, false);
  drawStepCellEx(cur, false);
  gDisplayCurOverride = -1;
  gHighlightedStep = cur;
  lastPlaying = playing;
}

void updateMain() {
  chasePlayhead();
  drawBars();
  bmFillDrumBuffer();  // drawInfoStrip below is text-heavy — top up first
  drawInfoStrip();
}

// =====================================================================
// DISPLAY — CHAIN BUILD SCREEN
// =====================================================================
void drawChainMode() {
  bmFillScreenFed(C_BG);   // banded full clear — same idiom as drawFXAssign

  tft.setTextColor(C_WHT); tft.setTextSize(2);
  tft.setCursor(4, 4); tft.print("CHAIN BUILD");

  tft.fillRect(200, 0, SW-200, 22, C_BLU);
  tft.setTextColor(C_CYN); tft.setTextSize(1);
  tft.setCursor(202, 7);
  tft.print(chainLen); tft.print("/16");

  // 4 slot buttons — same visual language as the FX-assign buttons, but
  // mapped to pads 3-6 / slots 1-4. Empty slots are dimmed since tapping
  // an empty slot still appends it to the chain (it'll just load nothing
  // useful) — this is a visual warning, not a block.
  const int eW=74, eH=40, eSp=4, eX=4, eY=28;
  for (uint8_t s = 0; s < 4; s++) {
    int bx = eX + s * (eW+eSp);
    bool has = slotHasData[s];
    tft.drawRoundRect(bx-1, eY-1, eW+2, eH+2, 4, C_BG);
    tft.fillRoundRect(bx, eY, eW, eH, 3, has ? C_DGR : C_BG);
    tft.drawRoundRect(bx, eY, eW, eH, 3, has ? C_YEL : C_DGR);
    tft.setTextColor(has ? C_YEL : C_DGR); tft.setTextSize(2);
    tft.setCursor(bx+eW/2-6, eY+eH/2-8); tft.print(s+1);
  }

  // Growing sequence — 16-cell grid, 8 per row, same layout math as the
  // FX-assign step grid. The most recently appended entry is highlighted
  // so a tap has visible confirmation even though the physical pad LED
  // can't be controlled from here (it's wired to the switch itself).
  const int sY = 84;
  tft.setTextSize(1);
  tft.setTextColor(C_CYN);
  tft.setCursor(4, sY);
  tft.print(chainLen == 0 ? "tap slots above to build the chain:" : "sequence:");

  for (uint8_t i = 0; i < 16; i++) {
    int bx = 4  + (i%8) * 39;
    int by = sY + 14 + (i/8) * 28;
    bool filled  = (i < chainLen);
    bool newest  = (filled && i == chainLen-1);
    uint16_t fc = filled ? (newest ? C_ORG : C_YEL) : C_DGR;
    if (newest) tft.fillRoundRect(bx, by, 36, 24, 2, C_ORG);
    else        tft.drawRoundRect(bx, by, 36, 24, 2, fc);
    tft.setTextColor(newest ? C_BG : fc); tft.setTextSize(1);
    tft.setCursor(bx+3, by+4); tft.print(i+1);
    tft.setCursor(bx+3, by+14);
    if (filled) tft.print(chain[i]+1);
    else        tft.print("-");
  }

  // Footer — two lines, same layout as the FX-assign footer fix
  const int footY = 210, footH = SH - footY;
  tft.fillRect(0, footY, SW, footH, C_DGR);
  tft.setTextColor(C_WHT); tft.setTextSize(1); tft.setTextWrap(false);
  tft.setCursor(4, footY+4);
  bmPrintFed("tap pads 3-6 to add to the chain");
  tft.setCursor(4, footY+16);
  bmPrintFed("13+14 = play chain   FUNC = cancel");
}

// =====================================================================
// DISPLAY — FX ASSIGN SCREEN
// =====================================================================
void drawFXInfo() {
  // Info strip only — called when infoDirty without full redraw
  const char* scShort[] = {"CHR","MAJ","MIN","PNT","BLU"};
  const int iY = 196;
  tft.fillRect(0, iY, SW, 14, C_BG);
  tft.drawFastHLine(0, iY, SW, C_DGR);
  tft.setTextSize(1);
  tft.setTextColor(C_CYN);  tft.setCursor(4,   iY+4); tft.print("BPM:"); tft.print(seq.tempo);
  tft.setTextColor(C_WHT);  tft.setCursor(52,  iY+4);
  tft.print(NNAMES[seq.key]); tft.print(" "); tft.print(scShort[constrain((int)seq.scale,0,4)]);
  tft.print(" O"); tft.print(seq.octave);
  tft.setTextColor(C_MGR);  tft.setCursor(118, iY+4);
  { int sslot=0; for(int s=0;s<8;s++) if(SOUND_MAP[s]==seq.sound){sslot=s;break;}
    tft.print(VSTRIP_SND[sslot]); }
  tft.setTextColor(C_GRN);  tft.setCursor(154, iY+4); tft.print(seq.len); tft.print("ST");
  tft.setTextColor(acidPlaying ? C_GRN : C_YEL);
  tft.setCursor(280, iY+4); tft.print(acidPlaying ? "[PLAY]" : "[STOP]");
}

void drawFXBars() {
  // Pot bars only — called when barDirty without full redraw
  const int bY=163, bP=9, bBarH=5;
  const int FX2=37, FW2=178, FH2=bBarH-2;
  int cw   = constrain((gCutoffDisplay * FW2) / 255, 0, FW2);
  int rw   = (constrain((int)gResonanceDisplay, 0, 1023) * FW2) / 1023;
  int dcyw = dcyBarWidth(FW2);
  if (cw > 0)   tft.fillRect(FX2, bY+1,      cw,   FH2, C_RED);
  if (cw < FW2) tft.fillRect(FX2+cw, bY+1,   FW2-cw, FH2, C_BG);
  if (rw > 0)   tft.fillRect(FX2, bY+bP+1,   rw,   FH2, C_YEL);
  if (rw < FW2) tft.fillRect(FX2+rw, bY+bP+1, FW2-rw, FH2, C_BG);
  if (dcyw > 0)   tft.fillRect(FX2, bY+bP*2+1, dcyw, FH2, C_MGR);
  if (dcyw < FW2) tft.fillRect(FX2+dcyw, bY+bP*2+1, FW2-dcyw, FH2, C_BG);
}

void drawFXAssign() {
  if (fxAssignFresh) {
    bmFillScreenFed(C_BG);   // banded full clear — wipes all remnants from previous screen
    // Don't draw slot dots in FX mode — full screen is used for FX assignment UI
    fxAssignFresh = false;
  }

  tft.setTextColor(C_WHT); tft.setTextSize(2);
  tft.setCursor(4, 4); tft.print("FX ASSIGN");

  tft.fillRect(168, 0, SW-168, 22, C_BLU);
  tft.setTextColor(C_CYN); tft.setTextSize(1);
  tft.setCursor(170, 7);
  if (fxAssignHasFx) {
    tft.print("assigning: ");
    char nm[12]; strncpy(nm, FXNAMES[fxAssignFx], 11); nm[11]=0;
    tft.setTextColor(C_YEL); tft.print(nm);
  } else {
    tft.print("pick an FX to assign");
  }
  bmFillDrumBuffer();   // GP2 top-up: drawFXAssign is a long, otherwise-unfed
                        // SPI burst — without these the ring buffer underruns
                        // mid-redraw and clicks the speaker (the FX "bump").

  // 8 FX buttons in 2 rows of 4
  const int eW=76, eH=32, eSp=2, eX=2, eY=26;
  for (uint8_t i = 0; i < 8; i++) {
    bmFillDrumBuffer();   // feed per button (mirrors drawStepCellEx's per-cell feed)
    int bx = eX + (i%4) * (eW+eSp);
    int by = eY + (i/4) * (eH+eSp);
    uint8_t fx  = FX_PAD_MAP[i];
    bool sel = (fxAssignHasFx && fxAssignFx == fx);
    tft.drawRoundRect(bx-1, by-1, eW+2, eH+2, 4, C_BG);
    tft.fillRoundRect(bx, by, eW, eH, 3, sel ? C_YEL : C_DGR);
    if (sel) tft.drawRoundRect(bx-1, by-1, eW+2, eH+2, 4, C_ORG);
    tft.setTextColor(sel ? C_BG : C_WHT); tft.setTextSize(1);
    tft.setCursor(bx+3, by+4); tft.print(i+1);
    char nm[12]; strncpy(nm, FXNAMES[fx], 11); nm[11]=0;
    tft.setCursor(bx+3, by+16); tft.print(nm);
  }

  // Step grid
  bmFillDrumBuffer();
  const int sY = 100;
  tft.fillRect(0, sY, SW, 60, C_BG);   // clear step grid area only (not bar area below)
  tft.setTextSize(1);
  tft.setTextColor(fxAssignHasFx ? C_CYN : C_DGR);
  tft.setCursor(4, sY);
  tft.print(fxAssignHasFx ? "TAP ANY STEP TO ASSIGN:" : "STEP EFFECTS (select FX above to assign):");

  for (uint8_t i = 0; i < NUM_STEPS; i++) {
    bmFillDrumBuffer();   // feed per step cell
    int bx = 4  + (i%8) * 39;
    int by = sY + 10 + (i/8) * 28;
    uint8_t fx  = seq.steps[i].effect;
    bool match  = (fxAssignHasFx && fx == fxAssignFx);
    uint16_t fc = match ? C_ORG : (fx > 0 ? C_YEL : C_DGR);
    if (match) tft.fillRoundRect(bx, by, 36, 24, 2, C_ORG);
    else       tft.drawRoundRect(bx, by, 36, 24, 2, fc);
    tft.setTextColor(match ? C_BG : fc); tft.setTextSize(1);
    tft.setCursor(bx+3, by+4); tft.print(i+1);
    if (fx > 0 && fx < 8) {
      tft.setCursor(bx+3, by+14); tft.print(FXSHORT[fx]);
    }
  }

  // Pot bars — same geometry as main screen, shifted to y=163
  {
    bmFillDrumBuffer();
    const int bY=163, bP=9, bBarH=5;
    const int FX2=37, FW2=178, FH2=bBarH-2;
    tft.setTextSize(1);
    tft.setTextColor(C_WHT); tft.setCursor(4, bY);       tft.print("CUT");
    tft.setTextColor(C_WHT); tft.setCursor(4, bY+bP);    tft.print("RES");
    tft.setTextColor(C_WHT); tft.setCursor(4, bY+bP*2);  tft.print("DCY");
    tft.drawRect(36, bY,       178, bBarH, C_DGR);
    tft.drawRect(36, bY+bP,    178, bBarH, C_DGR);
    tft.drawRect(36, bY+bP*2,  178, bBarH, C_DGR);
    int cw   = constrain((gCutoffDisplay * FW2) / 255, 0, FW2);
    int rw   = (constrain((int)gResonanceDisplay, 0, 1023) * FW2) / 1023;
    int dcyw = dcyBarWidth(FW2);
    if (cw > 0)   tft.fillRect(FX2, bY+1,      cw,   FH2, C_RED);
    if (cw < FW2) tft.fillRect(FX2+cw, bY+1,   FW2-cw, FH2, C_BG);
    if (rw > 0)   tft.fillRect(FX2, bY+bP+1,   rw,   FH2, C_YEL);
    if (rw < FW2) tft.fillRect(FX2+rw, bY+bP+1, FW2-rw, FH2, C_BG);
    if (dcyw > 0)   tft.fillRect(FX2, bY+bP*2+1, dcyw, FH2, C_MGR);
    if (dcyw < FW2) tft.fillRect(FX2+dcyw, bY+bP*2+1, FW2-dcyw, FH2, C_BG);
  }

  // Info strip — BPM, key, sound, steps, play state
  {
    bmFillDrumBuffer();
    const int iY = 196;
    tft.fillRect(0, iY, SW, 14, C_BG);
    tft.drawFastHLine(0, iY, SW, C_DGR);
    tft.setTextSize(1);
    tft.setTextColor(C_CYN);  tft.setCursor(4,   iY+4); tft.print("BPM:"); tft.print(seq.tempo);
    tft.setTextColor(C_WHT);  tft.setCursor(52,  iY+4);
    const char* scShort[] = {"CHR","MAJ","MIN","PNT","BLU"};
    tft.print(NNAMES[seq.key]); tft.print(" "); tft.print(scShort[constrain((int)seq.scale,0,4)]);
    tft.print(" O"); tft.print(seq.octave);
    tft.setTextColor(C_MGR);  tft.setCursor(118, iY+4);
    { int sslot=0; for(int s=0;s<8;s++) if(SOUND_MAP[s]==seq.sound){sslot=s;break;}
      tft.print(VSTRIP_SND[sslot]); }
    tft.setTextColor(C_GRN);  tft.setCursor(154, iY+4); tft.print(seq.len); tft.print("ST");
    tft.setTextColor(acidPlaying ? C_GRN : C_YEL);
    tft.setCursor(280, iY+4); tft.print(acidPlaying ? "[PLAY]" : "[STOP]");
  }

  // Footer — two explicit lines (manual split, no reliance on GFX auto-wrap;
  // the old single-line strings were 65/55 chars, wider than the 320px panel
  // can hold at ~52 chars/line, so the wrapped remainder used to render
  // partially off the bottom of the screen)
  const int footY = 210, footH = SH - footY;   // reclaims the dead gap below the info strip
  bmFillDrumBuffer();
  tft.fillRect(0, footY, SW, footH, C_DGR);
  tft.setTextColor(C_WHT); tft.setTextSize(1); tft.setTextWrap(false);
  tft.setCursor(4, footY+4);
  tft.print(fxAssignHasFx
    ? "tap pads to assign   tap FX again to deselect"
    : "tap an FX above to select it");
  tft.setCursor(4, footY+16);
  tft.print(fxAssignHasFx
    ? "hold pad1 = clear all"
    : "hold pad1 = clear all   p7+p8 = exit");
}

// =====================================================================
// DISPLAY — DISPATCH
// =====================================================================
// =====================================================================
// DISPLAY — SAVE / LOAD OVERLAY
// =====================================================================

// ── 6.4 MIX PAGE ─────────────────────────────────────────────────────────
// Five vertical bars: DRUMS ACID DRIFT KEYS SFX (pads 1-5 pick, 9-13 mute).
// A white tick marks each engine's normal level (unity): 2/3 up for most,
// the top for ACID (acid can only be turned down).
#define MIXP_BX0   10
#define MIXP_COLW  50
#define MIXP_BW    26
#define MIXP_BTOP  56
#define MIXP_BH    124
static void drawMixColumn(uint8_t e, bool full) {
  static int16_t  prevH[MIXP_COLS] = {-1,-1,-1,-1,-1,-1};
  static uint8_t  prevState[MIXP_COLS] = {255,255,255,255,255,255};
  static const char* const NM[MIXP_COLS] = {"DRUMS","ACID","DRIFT","KEYS","SFX","A.DRV"};
  const int x = MIXP_BX0 + e * MIXP_COLW;
  const int bx = x + (MIXP_COLW - MIXP_BW) / 2;
  const bool sel = (mixSel == e);
  const bool drv = (e == MIXE_DRV);
  const bool mute = !drv && ((mixMuteMask >> e) & 1);
  const uint8_t lvl = drv ? (uint8_t)(255 - mixAcidLevel) : *mixLevelPtr(e);   // A.DRV shown as amount
  const int16_t h = (int16_t)((int)lvl * (MIXP_BH - 2) / 255);
  const uint8_t state = (uint8_t)((sel ? 1 : 0) | (mute ? 2 : 0) | ((sel && mixPotLive[0]) ? 4 : 0));
  if (!full && h == prevH[e] && state == prevState[e]) return;
  bmFillDrumBuffer();
  if (full || state != prevState[e]) {
    tft.fillRect(x, MIXP_BTOP - 30, MIXP_COLW, 28, C_BG);
    tft.setTextSize(1);
    tft.setTextColor(sel ? C_AMB : C_WHT);
    tft.setCursor(x + (MIXP_COLW - (int)strlen(NM[e]) * 6) / 2, MIXP_BTOP - 26);
    tft.print(NM[e]);
    tft.setTextColor(C_DGR);
    tft.setCursor(x + MIXP_COLW / 2 - 3, MIXP_BTOP - 14);
    tft.print(e + 1);                                   // its pad
    tft.drawRect(bx - 2, MIXP_BTOP - 2, MIXP_BW + 4, MIXP_BH + 4, sel ? C_AMB : C_BG);
    tft.drawRect(bx, MIXP_BTOP, MIXP_BW, MIXP_BH, C_DGR);
    tft.fillRect(x, MIXP_BTOP + MIXP_BH + 4, MIXP_COLW, 24, C_BG);
    tft.setTextColor(mute ? C_RED : C_DGR);
    tft.setCursor(x + MIXP_COLW / 2 - 12, MIXP_BTOP + MIXP_BH + 8);
    tft.print(mute ? "MUTE" : "    ");
    tft.setTextColor(C_DGR);
    tft.setCursor(x + MIXP_COLW / 2 - 6, MIXP_BTOP + MIXP_BH + 18);
    if (!drv) tft.print(e + 9);                         // its mute pad (A.DRV has none)
    prevH[e] = -1;
  }
  const uint16_t col = mute ? C_DGR : (sel ? (mixPotLive[0] ? C_AMB : C_AMBBR) : C_GRN);
  const int inTop = MIXP_BTOP + 1, inH = MIXP_BH - 2;
  if (inH - h > 0) tft.fillRect(bx + 1, inTop, MIXP_BW - 2, inH - h, C_BG);
  if (h > 0)       tft.fillRect(bx + 1, inTop + inH - h, MIXP_BW - 2, h, col);
  const uint8_t uni = (e == MIXE_ACID) ? MIX_UNITY_ACID : (drv ? 0 : MIX_UNITY);   // A.DRV: 0 = clean
  const int uy = inTop + inH - (int)uni * inH / 255;
  tft.drawFastHLine(bx - 8, uy, 5, C_WHT);              // unity tick, outside the bar
  prevH[e] = h; prevState[e] = state;
}
void drawMixPage(bool full) {
  if (full) {
    bmFillScreenFed(C_BG);
    tft.setTextSize(2); tft.setTextColor(C_AMB);
    tft.setCursor(4, 4); tft.print("MIX");
    tft.setTextSize(1); tft.setTextColor(C_WHT);
    tft.setCursor(60, 4);  tft.print("PADS 1-6 PICK, CUT = LEVEL");
    tft.setCursor(60, 14); tft.print("PADS 9-13 MUTE   15+16 EXIT");
    bmFillDrumBuffer();
  }
  for (uint8_t e = 0; e < MIXP_COLS; e++) drawMixColumn(e, full);
}

void doDraw() {
  if (fxAssignMode) {
    if (ui.fullDirty) { ui.fullDirty=false; drawFXAssign(); return; }
    // Only redraw pot bars when pots move — not the whole screen
    if (ui.barDirty) { ui.barDirty=false; drawFXBars(); return; }
    if (ui.infoDirty) { ui.infoDirty=false; drawFXInfo(); return; }
    return;
  }
  if (chainMode) {
    if (ui.fullDirty) { ui.fullDirty=false; drawChainMode(); return; }
    return;
  }
  if (mixEditMode) {   // 6.4 MIX page owns the screen
    if (ui.fullDirty) { ui.fullDirty=false; ui.barDirty=false; drawMixPage(true); return; }
    if (ui.barDirty)  { ui.barDirty=false;  drawMixPage(false); return; }
    return;
  }
  if (ui.fullDirty) { ui.fullDirty=false; drawMain(); return; }
  // Chase the playhead BEFORE any partial-redraw early-return can starve it.
  // A DRIFT pot turn sets a redraw flag every control tick — whichever flag
  // it is (bar/cells/func/edit), servicing it must not freeze the moving
  // step. chasePlayhead() is a no-op unless the step actually moved, so this
  // is cheap. Grid-screen only (!funcMode) so it never paints over FUNC tiles.
  if (!funcMode) chasePlayhead();
  if (ui.cellsDirty) {
    if (ui.valDirty) { ui.valDirty=false; drawValStrip(); return; }
    uint32_t now = millis();
    if (now - ui.lastMs > 20) {
      ui.lastMs = now;
      drawStepCell(ui.cellIdx);
      if (ui.cellIdx+1 < NUM_STEPS) drawStepCell(ui.cellIdx+1);
      ui.cellIdx += 2;
      if (ui.cellIdx >= NUM_STEPS) { ui.cellsDirty=false; ui.cellIdx=0; }
    }
    return;
  }
  if (ui.editDirty) { ui.editDirty=false; drawStepCell(ui.editStep); return; }
  if (ui.funcDirty) {
    if (ui.valDirty)  { ui.valDirty=false;  drawValStrip();  return; }
    if (ui.infoDirty) { ui.infoDirty=false; drawInfoStrip(); return; }
    uint32_t now = millis();
    if (now - ui.lastMs > 30) {
      ui.lastMs = now;
      uint8_t base = 8 + ui.cellIdx;
      drawFuncCell(base);
      if (base+1 < 16) drawFuncCell(base+1);
      ui.cellIdx += 2;
      if (ui.cellIdx >= 8) { ui.funcDirty=false; ui.cellIdx=0; }
    }
    return;
  }
  if (ui.barDirty)  { ui.barDirty=false;  drawBars();      return; }
  if (ui.valDirty)  { ui.valDirty=false;  drawValStrip();  return; }
  if (ui.infoDirty) { ui.infoDirty=false; drawInfoStrip(); return; }
  updateMain();
}

void doModeSwitch() {
  // Entering/leaving drum mode never touches GP15 (acid) at all, and
  // doesn't displace DRIFT either — drums and DRIFT are additively summed
  // together on GP2 (see bmFillDrumBufferTo() in BeatMachine2.ino), not
  // mutually exclusive. There is nothing to displace and nothing to
  // refuse: this always succeeds.
  bmMode = !bmMode;
  if (bmMode) {
    // Entering drum mode — acid (GP15) and DRIFT (GP2, alongside drums)
    // KEEP PLAYING, unmuted, exactly as they were; bmMode only affects the
    // UI/pad focus, not what's audible. advanceStep() ticks regardless of
    // bmMode -> bmTriggerStep() drives drums perfectly in parallel. If
    // nothing was playing anywhere, seq.running stays false -> drums
    // silent until started (pads 1+2, handled entirely in
    // BeatMachine2.ino's bmMode-gated block).
    bmAcidWasRunning = acidPlaying;  // keep legacy flag in sync
    if (!(SYNC_SHARES_GP2 && syncMode) && !bmAlarmStarted) bmStartAudio();  // no-op safety net; setup() already started it
    bmFullDirty = true;
    bmStoredTempo = (float)seq.tempo;   // display tracks the shared clock
    bmPotLocked = true;
    // Land on Basic ONLY when drums aren't already playing. If a pattern is
    // actively running (bmPlaying), preserve it on entry so hopping synth->
    // drums->synth doesn't wipe a live pattern and its function tweaks.
    // When drums are silent we still reset to a clean Basic slate. Saved
    // slots only take effect when explicitly selected while in drum mode.
    // (Used to bmResetToBasic() here whenever drums were stopped, which
    // threw away whatever beat you'd picked/edited every time you came back
    // to the drum screen. Slots are only ever loaded explicitly now, so the
    // old reason for it — a saved slot silently becoming live — is gone.)
    bmPotPickup = (uint8_t)(analogRead(POT_CUT) >> 2);
    // BM_SW_A/B (pads 9+10) are very likely still physically held during
    // this transition. Leave bmPState/bmPLast untouched (still true,
    // matching the held GPIO) and force bmPChord true so the eventual
    // release is absorbed by the harmless "bmPChord[i]=false" path below
    // instead of the "released without chord -> select beat pattern"
    // branch, which would otherwise change bmStoredBeat unexpectedly.
    bmPChord[BM_SW_A]=true; bmPChord[BM_SW_B]=true;
  } else {
    // Leaving drum mode — acid was never stopped so nothing to restart.
    // Just restore pad state and redraw.
    bmClearPadState();
    ui.fullDirty = true; ui.dirty = true;
    // Skip BM_SW_A/B (pads 9+10) — they are very likely still physically
    // held during this transition. Resetting pState/pLast to false here
    // would desync them from the GPIO, causing a spurious doPadPress()
    // on the next tick and a doPadRelease() step-toggle when the user
    // eventually lifts the pads.
    // 6.3: any pad still physically held (9+10 or 11+12, whichever chord
    // left drums) is marked held AND chorded, so the acid scan sees no
    // press edge and its release is absorbed. Without this, 11/12 held
    // on exit would read as fresh acid presses (step toggles / re-arming
    // the synth chord). Pads not held are cleared as before.
    for (byte _i=0; _i<16; _i++) {
      if (digitalRead(PAD_PINS[_i]) == LOW) {
        pState[_i]=true; pLast[_i]=true; pChord[_i]=true; pDeb[_i]=millis();
      } else {
        pState[_i]=false; pLast[_i]=false;
      }
    }
  }
  // BM_SW_A/B (pads 9+10): keep pChord TRUE so the eventual release is
  // absorbed by the harmless "pChord[i]=false" no-op instead of
  // doPadRelease(), which would toggle seq.steps[8/9].active and force an
  // unwanted ui.editDirty redraw — the release flash.
  //
  // pChord alone is NOT enough. The acid scan's PRESS branch clears
  // pChord[i] on any press EDGE, and an edge fires whenever pLast[i] no
  // longer matches the live GPIO. The pads ARE physically held here (the
  // 500ms hold just fired), but the acid-side pLast/pState for 9/10 can be
  // stale-FALSE depending on how drum mode was entered — the acid scan is
  // gated off while bmMode is true, so it never observed the press. On the
  // first post-switch pass that stale FALSE reads as a spurious press,
  // which wipes pChord and re-arms; a QUICK release landing before pChord
  // is re-set then falls through to a step toggle (the flash). Holding a
  // beat longer lets the spurious press settle, which is why the flash only
  // appears on a fast release. So don't leave the state "untouched" hoping
  // it's already true — FORCE it to match the held pads: no edge fires,
  // pChord survives, and the release is absorbed regardless of timing.
  // pDeb is stamped so a stale debounce timer can't manufacture an edge
  // either. (No effect on audio: this is core-0 pad bookkeeping only.)
  // 6.3: entering only. On leaving, the held-pad loop above already does
  // this for whichever pads are really held (9+10 or 11+12).
  if (bmMode) {
    pChord[BM_SW_A] = true;    pChord[BM_SW_B] = true;
    pState[BM_SW_A] = true;    pState[BM_SW_B] = true;
    pLast[BM_SW_A]  = true;    pLast[BM_SW_B]  = true;
    pDeb[BM_SW_A]   = millis(); pDeb[BM_SW_B]  = millis();
  }
  // Note: seq.lastUs is deliberately left untouched here. The original
  // self-correcting catch-up logic in the sequencer-advance loop
  // (seq.lastUs += seq.interval, with a snap-forward only if more than
  // one full interval behind) handles brief blocking windows without
  // drift. An earlier attempt to resync seq.lastUs = micros() here
  // discarded that phase reference and could itself delay or skip the
  // next step — now that the mode-switch redraw is deferred to the next
  // loop1() pass and the FIFO branch only does a single fillScreen(),
  // the blocking window is short enough that no special-casing is needed.
  rp2040.fifo.push_nb(bmMode ? 2u : 3u);
}

// SYNC OUT — DIRECT digital gate, one clean pulse per sequencer step, matching
// the rest of the ecosystem (Freaq's outputSyncPulse()/updateSyncTrigger()).
// syncOutPulse() is called right after advanceStep() drives GP2 HIGH; syncOutPoll()
// (every updateControl tick) pulls it LOW once SYNC_OUT_PULSE_MS has elapsed.
// This replaces the old analogWrite() PWM pulse-*train*, which smeared into a
// steady voltage on GP2 at low pulse rates (the "constant, not a pulse" bug).
// Pulses simply stop when the transport stops (advanceStep no longer fires), and
// syncOutPoll() drops any in-flight gate low — the line idles low, which is what
// per-step-clocked gear expects. No-ops whenever syncOutMode is false.
void syncOutPulse() {   // called once per step (right after advanceStep)
  if (!syncOutMode) return;
  if (syncOutStepCtr == 0) {            // emit on every SYNC_STEPS_PER_PULSE-th step
    digitalWrite(SYNC_PIN, HIGH);        // GP8 (V6 board) / GP2 (V5 board)
    syncOutPulseOffMs = millis() + SYNC_OUT_PULSE_MS;  // schedule the pull-low
    if (syncOutPulseOffMs == 0) syncOutPulseOffMs = 1; // 0 is the idle sentinel
  }
  if (++syncOutStepCtr >= SYNC_STEPS_PER_PULSE) syncOutStepCtr = 0;
}
// V6 board: (re)configure the sync pin for setting m (OFF / IN / OUT). Safe to
// call at any time, also while playing: the ISR is detached first, then the
// pin is set up for the new direction. OFF leaves the pin as an input with
// a pull-down (the jack has 1K + clamp diodes, so nothing floats or fights).
void syncOutPoll();
void applySync(uint8_t m) {
#if BOARD_V6
  if (m > SYNC_SEL_OUT) m = SYNC_SEL_OFF;
  detachInterrupt(digitalPinToInterrupt(SYNC_PIN));
  gSyncPulseFlag    = false;
  syncOutPulseOffMs = 0;
  syncOutStepCtr    = 0;
  if (m == SYNC_SEL_IN) {
    pinMode(SYNC_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(SYNC_PIN), syncPulseISR, RISING);
  } else if (m == SYNC_SEL_OUT) {
    pinMode(SYNC_PIN, OUTPUT);
    digitalWrite(SYNC_PIN, LOW);
  } else {
    pinMode(SYNC_PIN, INPUT_PULLDOWN);
  }
  gSyncSel    = m;
  syncOutMode = (m == SYNC_SEL_OUT);
  syncMode    = (m != SYNC_SEL_OFF);
  syncOk      = syncMode;
#else
  (void)m;   // V5 board: sync is chosen at power-on only (shares GP2)
#endif
}
void syncOutPoll() {
  if (!syncOutMode) return;
  if (!seq.running) syncOutStepCtr = 0;  // re-arm so the next start pulses on step 0
  if (syncOutPulseOffMs && (int32_t)(millis() - syncOutPulseOffMs) >= 0) {
    digitalWrite(SYNC_PIN, LOW);
    syncOutPulseOffMs = 0;
  }
}

// =====================================================================
// ACID VOICE CONTROL — runs EVERY control tick, on EVERY screen
// =====================================================================
// This used to live inside updateControl()'s acid-screen pot branch, i.e.
// after the bmMode early-return and skipped in DRIFT edit / MIX EDIT /
// SETTINGS. But it isn't UI — it's part of the sound: the cutoff tracks the
// amp envelope (volSub4), PULSE LFO advances, SUB SQUARE's sub follows the
// note. Skipping it froze all of that at whatever instant you left the acid
// screen, so acid sounded different (and randomly so) on every other screen,
// and SUB SQUARE went out of tune. Now it always runs, fed by acid's HELD
// pot values (gAcidHeld*), which only the acid pot context ever writes.
int  gAcidHeldCut     = 512;   // raw 0-1023, acid's own CUT (held while elsewhere)
int  gAcidHeldResOrig = 512;   // raw 0-1023, un-reversed physical RES position
int  gAcidHeldDcy     = 512;   // raw 0-1023, acid's own DCY
bool gPotLive[3]      = {false,false,false};  // per-pot soft-takeover state for the
                                              // CURRENT pot context (acid/DRIFT/mix)

void updateAcidVoice() {
  const int rawCut     = gAcidHeldCut;
  const int rawResOrig = gAcidHeldResOrig;
  const int rawRes     = 1023 - rawResOrig;   // reversed copy, as before

  gDecaySpeed    = gAcidHeldDcy + 3;
  lastDecaySpeed = gDecaySpeed;

  uint8_t si    = constrain(gSound, 0, 10);
  int mappedRes = restrictValue(rawRes, soundRange[si][0], soundRange[si][1]);
  int mappedCut = restrictValue(rawCut, soundRange[si][2], soundRange[si][3]);

  // HP filter resonance — FULL-TRAVEL tap of the front RES pot, bypassing the
  // soundRange/-512 dead-zone (which wasted ~60% of this pot's rotation).
  {
    int16_t rk = (int16_t)((1023 - rawResOrig) >> 2);  // 0..255 full travel (reversed: CCW = more)
    gAcidResCoeffQ8 = (int16_t)(20 + (rk * 250) / 255); // coeff 0.08..1.05 (Q8) — into scream
    gResTrim        = (int16_t)(110 - (rk * 50) / 255);  // full body -> trimmed (floor 60) for peak headroom
    if (gSound == 6) gAcidResCoeffQ8 = (int16_t)((gAcidResCoeffQ8 * 3) / 5);   // CZ: softer RES (it resonates already)
  }

  // Envelope volume decay contribution (pre-calc)
  int16_t volSub4  = (gVolSub > 400) ? 100 : (gVolSub >> 2);

  switch (gSound) {
    case 0: case 1: case 2: case 5: case 6: {
      if (gSound == 6) {   // CZ: CUT sets the resonance (it also opens the filter)
        gCzRQ8 = 256 + (int32_t)(rawCut >> 2) * 5;                        // 1x .. ~6x (was ~11x: too high, harsh)
        const uint32_t step = ((uint32_t)aFreqQ8 >> 8) + 1;                // carrier phase step / sample
        uint32_t cap = (12000UL << 8) / step;                              // resonance <= ~3 kHz (12000/65536*16384)
        if (cap > 256UL * 12) cap = 256UL * 12; if (cap < 256) cap = 256;
        gCzCapQ8 = (int32_t)cap;
      }
      // SAW / SYNC / SUPERSAW / FM / FOLD: the pot used to reach 255 but the filter stops at
      // gHpCutMax (TONE, default 170), so the top ~30% of CUT barely did
      // anything (only kept the tail open as volSub4 closes it). Rescaled to
      // end 40 above the ceiling: the sweep now keeps moving to the end of
      // the pot, and full CUT still holds the decaying tail open.
      int c = mappedCut / 4;
      c = 17 + ((c - 17) * (gHpCutMax + 40 - 17)) / (255 - 17);
      gCutoff   = max(0, c - volSub4);
      gResonance= mappedRes - 512;
    } break;
    case 3:
      gCutoff   = max(0, mappedCut/4 - volSub4);
      gResonance= mappedRes - 512;
      break;
    case 4:
      // CSAW (Dec 2026): CUT sets the comb delay over 1..255 samples (a
      // flanger-like sweep, ~8 kHz down to ~64 Hz). It was 1..15 samples, so
      // the comb only did anything audible when it rang hard (RES fully one
      // way). The decay still shortens it a little as the note dies.
      gCutoff   = constrain((int)(mappedCut >> 2) - (volSub4 >> 1), 1, 255);
      gResonance= mappedRes - 512;
      {
        int fb = (rawRes >> 2) + (gEnvRes >> 3);       // same RES direction as the filter sounds (unchanged)
        gCombFbQ8 = (int16_t)min(fb * 243 / 255, 243);
      }
      break;
    case 7:
      gCutoff   = max(0, mappedCut - volSub4) >> 4;
      gResonance= mappedRes - 512;
    combFb: {
      // COMB feedback, full RES travel, same direction as the LPF sounds'
      // resonance (CW = more), plus the accent swell. Capped at 0.95: below 1
      // so the comb rings instead of running away (it used to reach ~1.4 and
      // pin the output to the floor most of the time).
      int fb = (rawRes >> 2) + (gEnvRes >> 3);
      gCombFbQ8 = (int16_t)min(fb * 243 / 255, 243);
    } break;
    case 8:
      if (mappedRes < 10) {
        if (lfoOffset > 0 && lfoOffset > (128 - (mappedCut>>3))) {
          phaseSw = lfoOffset; lfoOffset--;
        } else {
          phaseSw = 128 - (mappedCut>>3); lfoPos = 0x10000; lfoOffset = 0;
        }
      } else {
        lfoPos += mappedRes - 10;
        int lfoVal = restrictValue((sinetable[(lfoPos>>10)&255]<<2)+8, 128, 128-(mappedCut>>3));
        phaseSw = (uint8_t)lfoVal; lfoOffset = phaseSw;
      }
      gCutoff   = max(0, (((rawCut>>2) * (gHpCutMax + 40)) / 255) - volSub4);   // full CUT travel = up to the TONE ceiling
      gResonance= rawResOrig - 512;
      break;
    case 9:
      // Sub Square — main square layered with a sub-octave square wave.
      subFreq = (uint16_t)max(1, gFreq >> 1);  // one octave below carrier — must track EVERY note
      subMix  = (uint16_t)constrain(mappedCut, 0, 1023);
      gCutoff   = max(0, (((rawCut>>2) * (gHpCutMax + 40)) / 255) - volSub4);
      gResonance= rawResOrig - 512;
      break;
    case 10:
      gCutoff   = max(0, mappedCut - volSub4) >> 1;
      gResonance= mappedRes;
      break;
  }

  // Resonance smoothing — power curve on the positive (peak) side only.
  if (gResonance > 0 && gResonance < 512) {
    gResonance = (int16_t)resCurve[gResonance];
  }
}

// ── ACID SWING: deferred, sample-exact trigger ─────────────────────────
// A swung acid step can't simply call triggerNote() later: the moment it is
// due falls between control ticks, and triggerNote() uses float maths and
// flash-resident calls that must not run inside the flash-free audio routine.
// So the step's whole tail is PREPARED at the step (all maths done here) and
// APPLIED by acidApplyTrig() — plain stores, RAM-resident — from updateAudio()
// after an exact number of samples. The note, a rest's cut-off, and the slide
// hold all move together, so the previous note keeps sounding (or sliding)
// right up to the swung note.
// (AcidTrig / gAcidTrig / gAcidTrigCnt are declared with the SYNTH SWING globals)

static void acidPrepTrig(uint8_t freqIdx, bool accent, bool slideIn, uint8_t slideLen, bool slideOut) {
  AcidTrig& t = gAcidTrig;
  t.kind = 1; t.slideIn = slideIn; t.accent = accent; t.slideOut = slideOut;
  gLastCh1Note = freqIdx;
  t.f   = noteFreq[constrain((int)freqIdx, 0, 59)] / 2;
  t.fQ8 = (int32_t)t.f << 8;
  t.blepInv = (1u << 24) / (t.f ? t.f : 1);
  // full-length slide fits the swung step's SHORTER length (gAcidStepLenUs)
  float tauMs = (slideLen >= 3) ? (float)gAcidStepLenUs / 4000.0f : (float)SLIDE_TAU_MS[slideLen];
  if (tauMs < 4.0f) tauMs = 4.0f;
  t.slideK      = 1.0f - expf(-(1000.0f / MOZZI_CONTROL_RATE) / tauMs);
  t.slideLog    = log2f((float)max((int32_t)256, aFreqQ8));
  t.slideTgtLog = log2f((float)t.fQ8);
  t.envCut = accent ? accEnvCut() : gEnvCutNorm;
  t.envRes = accent ? accRes() : ENV_RES_NORMAL;
  t.accVol = accVolSub();
  gLastStepMs = millis();
}
// Same writes, same order as triggerNote() + the end of advanceStep().
void __not_in_flash_func(acidApplyTrig)() {
  AcidTrig& t = gAcidTrig;
  if (!t.kind) return;
  const uint8_t kind = t.kind; t.kind = 0;
  if (!acidPlaying || !seq.running) return;       // stopped during the swing delay
  if (kind == 2) { gVolSub = 500; gSlideHold = false; return; }
  const bool legato = t.slideIn && gVolSub < 300;
  if (legato && t.fQ8 != aFreqQ8) {
    gSlideK = t.slideK; gSlideLog = t.slideLog; gSlideTgtLog = t.slideTgtLog;
    gTarget = t.f; gGlide = true;
  } else if (!legato) {
    gFreq = t.f; gFreqFP = t.fQ8; gTarget = t.f; gGlide = false;
    aFreqQ8 = t.fQ8; gFreqQ8End = t.fQ8; gFreqQ8Ramp = 0;
    cnt = 0; cntFrac = 0; subFlip = 0; gBlepInv = t.blepInv;
    cnt2 = 0x5555; cnt3 = 0xAAAA; cnt2Frac = cnt3Frac = 0;
    syncCnt = 0; syncFrac = 0;
  }
  if (!legato) {
    if (gAcidFiltReset) { filtA = filtB = 0; filtA2 = filtB2 = 0; HA1 = HB1 = HA2 = HB2 = 0; gAcidFiltReset = false; }
    gVolSub = t.accent ? t.accVol : 30;
    gEnvCutoff = t.envCut; gEnvRes = t.envRes; gAccentActive = t.accent;
    if (t.accent) accSweepCharge();
  } else if (t.accent) {
    if (gEnvRes < t.envRes) gEnvRes = t.envRes;   // (t.envRes is the accent res here)
    gAccentActive = true;
    accSweepCharge();
  }
  gSlideHold = t.slideOut;
}

// Retrigger / Stutter step FX. Was after updateControl()'s bmMode return, so
// both FX silently stopped firing on the drum screen. Now runs on every
// screen. Gated on acidPlaying: gEffect keeps its last value after acid
// stops, and these used to keep calling triggerNote() with acid silent —
// which also re-set gLastCh1Note, re-pinning DRIFT's FOLLOW modes to a
// stale pitch right after the stop handler had deliberately cleared it.
void acidTimedFx() {
  static uint8_t lastMicron = 0;
  uint8_t micron = 0;
  if (seq.running && seq.interval > 0) {
    // From acid's own (possibly swung) step start, over its real length.
    const int32_t el = (int32_t)(micros() - gAcidStepUs);
    const uint32_t len = gAcidStepLenUs ? gAcidStepLenUs : seq.interval;
    micron = (el <= 0) ? 0 : (uint8_t)constrain((int32_t)(((uint32_t)el * 64) / len), 0, 63);
  }
  if (acidPlaying && seq.running && gAcidStepOn && !gAcidTrigCnt) {
    if (gEffect == 2) {             // RATCHET x2: again at the half step (a 32nd pair)
      if (micron >= 32 && lastMicron < 32) {
        triggerNote(gStepNote, gStepAcc, false, 0);
      }
    } else if (gEffect == 3) {      // RATCHET x3: again at 1/3 and 2/3 (a triplet burst)
      if ((micron >= 21 && lastMicron < 21) || (micron >= 42 && lastMicron < 42)) {
        triggerNote(gStepNote, gStepAcc, false, 0);
      }
    } else if (gEffect == 4) {      // FLIP: the octave above at the half step (the 303 octave flick)
      if (micron >= 32 && lastMicron < 32) {
        triggerNote((uint8_t)min((int)gStepNote + 12, 59), true, false, 0);
      }
    } else if (gEffect == 5) {      // DIVE: after a short moment, glide down an octave onto the note
      if (micron >= 8 && lastMicron < 8) {
        triggerNote(gDiveNote, false, true, 0);   // legato: the 303 slide, fast
      }
    }
  }
  lastMicron = micron;
}

// Sync in/out servicing. Was after the bmMode return too, so on the drum
// screen SYNC IN stopped tracking tempo and SYNC OUT's gate was never pulled
// low again (stuck HIGH = no clock edges for downstream gear).
void syncTick() {
  syncOk = syncMode;  // V5 board: boot-selected. V6 board: the SETTINGS SYNC setting

  // SYNC IN — TEMPO SUBDIVISION. Measure the interval between pulses and set
  // seq.interval to interval / SYNC_STEPS_PER_PULSE; the sequencer timer then
  // plays that many evenly-spaced steps across each pulse. Timestamp comes from
  // the ISR (gSyncPulseMicros), so it isn't quantized to the 256Hz loop.
  static uint32_t lastSyncMicros = 0;
  if (syncOk && !syncOutMode && gSyncPulseFlag) {
    gSyncPulseFlag = false;   // consume — ISR may set it again immediately after
    uint32_t pMicros = gSyncPulseMicros;   // snapshot the ISR timestamp
    if (lastSyncMicros != 0) {
      uint32_t dUs = pMicros - lastSyncMicros;
      if (dUs > 5000 && dUs < 6000000) {   // ~10 BPM .. very fast sanity window
        seq.interval = dUs / SYNC_STEPS_PER_PULSE;   // per-16th-step duration (us)
        uint32_t quarterUs = (uint32_t)(((uint64_t)dUs * 4UL) / SYNC_STEPS_PER_PULSE);
        if (quarterUs > 0) {
          uint16_t newTempo = (uint16_t)constrain(60000000UL / quarterUs, 20, 300);
          if (newTempo != seq.tempo) {
            seq.tempo    = newTempo;
            ui.barDirty  = true;
            ui.infoDirty = true;
          }
        }
      }
    }
    lastSyncMicros = pMicros;
  }

  // SYNC OUT: pull the per-step gate low once its width elapses.
  syncOutPoll();
}

// =====================================================================
// MOZZI updateControl() — 256Hz
// =====================================================================
// Acid back to its power-on pattern/settings (part of RESET ALL).
void acidFactoryReset() {
  riffForget();
  // (was the pads 1+2 long-hold acid reset)
  const uint8_t defNote[16] = {24,24,24,27,24,36,31,29,24,31,29,31,36,24,36,39};
  for (uint8_t s=0; s<NUM_STEPS; s++) {
    seq.steps[s].note   = defNote[s];
    seq.rootNote[s]     = defNote[s];
    seq.origNote[s]     = defNote[s];
    seq.steps[s].active = true;
    seq.steps[s].accent = false;
    seq.steps[s].glide  = false;
    seq.steps[s].slideLen = 0;
    seq.steps[s].cond   = 0;
    seq.steps[s].effect = 0;
  }
  seq.len      = 16;   seq.tempo    = 120;
  seq.interval = bpm2us(120);
  seq.key      = 0;    seq.scale    = 0;
  seq.sound    = 0;    seq.octave   = 1;
  seq.trans    = 0;    seq.algo     = 0;
  gSound       = 0;
  kwMode=0; kwResync();
  noInterrupts();
  filtA=0; filtB=0; filtA2=filtB2=0; HA1=HB1=HA2=HB2=0; gEnvCutoff=0;
  interrupts();
  gPorta=false; gPortaSpeed=4;
  rrMode=0; rrPingFwd=true;
  funcMode=false; funcSel=FUNC_NONE;
  fxAssignMode=false; fxAssignHasFx=false;
  ui.dirty=true; ui.fullDirty=true; ui.infoDirty=true;
}

// ─── RESET ALL ──────────────────────────────────────────────────────────
// Hold pads 1+2 on ACID / DRIFT / DRUMS: under 1 s = PLAY/STOP (on release, as
// always); 1-4 s = the screen says RELEASE = RESET ALL and letting go resets
// the patterns (acid, DRIFT, drums, KEYS, the drum REC layer) — the acid
// SETTINGS and MODE pages, MIX EDIT and the roll sounds stay as set; past
// 4 s it says CANCELLED and letting go does nothing. (KEYS
// has no reset gesture: pads 1-8 are chords there, and holding two is music.)
// Replaces the old per-screen resets (acid at 0.5 s, DRIFT 0.5 s, drums 1 s).
// The 4 save slots, the DRIFT EUC slots and the KEYS slots are kept.
volatile uint8_t gResetPrompt = 0;   // 0 none, 1 RELEASE = RESET ALL, 2 CANCELLED (drawn by loop1)
// CLEAR SLOTS (pads 3+4+5+6, without 7+8). Dec 2026: was a silent 1 s hold
// with no undo — too easy to hit. Now a 4 s hold, timed from the LAST of the
// four pads to land. From 1 s a warning box counts down (gClearPrompt = whole
// seconds left, drawn by loop1); let go before 4 s = nothing happens. The
// clear itself still lives in the two pad scans (acid/DRIFT here, drums in
// BeatMachine2.ino) and still wipes only that screen's slot data.
#define SLOT_CLEAR_HOLD_MS  4000
#define SLOT_CLEAR_WARN_MS  1000
volatile uint8_t gClearPrompt = 0;   // 0 none, 1-3 = seconds left before the clear
uint8_t resetHoldClass(uint32_t holdMs) {
  return holdMs >= 4000 ? 2 : holdMs >= 1000 ? 1 : 0;
}
extern void bmDoReset(); extern void kyResetAll();
extern bool bmPatternEditMode;
void fullSessionReset() {
  undoCapture();   // 7+8+1 brings the session back
  // everything stops
  acidPlaying = false; driftPlaying = false;
  if (bmPlaying) bmStopDrums();
  seq.running = false;
  kyResetAll();
  sfxResetAll();
  acidFactoryReset();
  ch2DoReset();
  bmDoReset();
  // KEPT (Dec 2026): the acid SETTINGS page (DPTH/TONE/SPD), the MODE page
  // (swing, CLASSIC/CLEAN, accent sweep/strength, DRIVE) and the MIX EDIT
  // levels. Those are how the box is set up, not the music: a reset clears
  // the patterns only.
  gAccSweep = 0;
  setEditMode = false; mixEditMode = false; funcMode = false; funcSel = FUNC_NONE;
  // and straight into the EEPROM RAM copy (flash once everything's stopped)
  saveCh2Settings();
  liveForceSave = true;
  ui.dirty = true; ui.fullDirty = true; ui.infoDirty = true; ui.barDirty = true;
  if (bmMode) bmFullDirty = true;
  undoMark();
}

void updateControl() {
  {  // RESET ALL prompt: pads 1+2 held (read raw — every screen except KEYS)
    static bool both = false; static uint32_t bothSince = 0;
    const bool b = !kyMode && !sfxMode && !(bmMode && bmPatternEditMode)
                 && digitalRead(PAD_PINS[0]) == LOW && digitalRead(PAD_PINS[1]) == LOW;
    uint8_t pr = 0;
    if (b) { if (!both) { both = true; bothSince = millis(); } pr = resetHoldClass(millis() - bothSince); }
    else both = false;
    if (pr != gResetPrompt) gResetPrompt = pr;
  }
  {  // CLEAR SLOTS warning: pads 3+4+5+6 held, 7+8 not held (read raw). Same
     // screens as the clear itself: ACID/DRIFT and DRUMS (not KEYS, not drum
     // pattern edit). Only DRAWS the countdown — the clear fires in the pad scans.
    static bool four = false; static uint32_t fourSince = 0;
    const bool b = !kyMode && !sfxMode && !(bmMode && bmPatternEditMode)
                 && digitalRead(PAD_PINS[2]) == LOW && digitalRead(PAD_PINS[3]) == LOW
                 && digitalRead(PAD_PINS[4]) == LOW && digitalRead(PAD_PINS[5]) == LOW
                 && !(digitalRead(PAD_PINS[6]) == LOW && digitalRead(PAD_PINS[7]) == LOW);
    uint8_t cp = 0;
    if (b) {
      if (!four) { four = true; fourSince = millis(); }   // all four down now
      const uint32_t h = millis() - fourSince;
      if (h >= SLOT_CLEAR_WARN_MS && h < SLOT_CLEAR_HOLD_MS)
        cp = (uint8_t)((SLOT_CLEAR_HOLD_MS - h + 999) / 1000);   // 3, 2, 1
    } else four = false;
    if (cp != gClearPrompt) gClearPrompt = cp;
  }
  {  // SAVE NOW: pads 8+16 held 1 s (read raw — every screen except KEYS)
    static bool both = false, fired = false; static uint32_t bothSince = 0;
    const bool b = !kyMode && !sfxMode && !(bmMode && bmPatternEditMode)
                 && digitalRead(PAD_PINS[7]) == LOW && digitalRead(PAD_PINS[15]) == LOW;
    if (b) {
      if (!both) { both = true; fired = false; bothSince = millis(); }
      if (!fired && millis() - bothSince >= 1000) {
        fired = true;
        saveCh2Settings();          // DRIFT's current state → EEPROM RAM copy now
        liveForceSave = true;       // the session block too (loop1, sessionService)
        gSaveNowReq = true; gSaveMsg = 1;
      }
    } else both = false;
  }
  {  // DRIFT's current state → EEPROM RAM copy once a second (was only on leaving
     // the DRIFT screen). saveCh2Settings() skips the put when nothing changed.
    static uint32_t lastCh2Save = 0;
    const uint32_t nowS = millis();
    if (nowS - lastCh2Save >= 1000) { lastCh2Save = nowS; saveCh2Settings(); }
  }
  // ── Beat Machine: drum clock always runs, mode switch on pads 1+2+3 ─
  // Sync acid play state when drum play toggled from drum mode
  if (bmPlayChanged) {
    bmPlayChanged = false;
    if (bmPlaying) {
      // Drums started — ensure the shared clock is ticking.
      // Only reset the clock phase if it wasn't already running
      // (i.e. acid was also stopped). If acid is running the clock
      // is already ticking at the right phase — leave it alone.
      if (!seq.running) {
        seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync(); gStepIdx = 0;
        seq.cur = seq.len - 1; gPatPos = 0;
        seq.lastUs = micros();
        syncPulse = 0;
        bmStepNum = 0; bmPulseNum = 0;
        if (chainActive) chainTickCount = 0;  // resync chain to the restarted loop
      }
    } else {
      // Drums stopped — only stop the shared clock if acid is also not playing.
      // If acid is still playing, the clock must keep ticking for acid steps.
      if (!acidPlaying && !kyLoopWantsClock()) {
        seq.running = false;
      }
    }
    ui.dirty = true; ui.barDirty = true; ui.infoDirty = true;
  }
  // Drums driven directly from acid advanceStep() — no tempo sync needed
  // LAYER chord fire — pads 9+10 held >= LAYER_HOLD_MS -> DRUMS (and back).
  // pChord/pState for BM_SW_A/B are deliberately left as set (see
  // doModeSwitch comments — resetting them here caused spurious
  // step-toggles on release).
  if (layerArmed && (millis()-layerArmMs) >= LAYER_HOLD_MS) {
    layerArmed = false;
    fireLayerChord();
  }
  // Disarm if either anchor pad released before the hold completes
  if (layerArmed && (digitalRead(PAD_PINS[BM_SW_A])!=LOW || digitalRead(PAD_PINS[BM_SW_B])!=LOW)) {
    layerArmed=false;
  }
  // SYNTH chord fire — pads 11+12 held >= LAYER_HOLD_MS -> next synth screen.
  // Armed only by the acid/DRIFT pad scan (drums and KEYS have their own).
  if (synthArmed && !bmMode && (millis()-synthArmMs) >= LAYER_HOLD_MS) {
    synthArmed = false;
    fireSynthChord();
  }
  if (synthArmed && (bmMode || digitalRead(PAD_PINS[SYNTH_PAD_A])!=LOW || digitalRead(PAD_PINS[SYNTH_PAD_B])!=LOW)) {
    synthArmed=false;
  }
  // DRUMS -> synth: pads 11+12 held on the drum screen. Leaves drums the
  // same way 9+10 does (doModeSwitch); the synth you were on comes back.
  if (drumSynthArmed && bmMode && (millis()-drumSynthArmMs) >= LAYER_HOLD_MS) {
    drumSynthArmed = false;
    fireLayerChord();
  }
  if (drumSynthArmed && (!bmMode || digitalRead(PAD_PINS[SYNTH_PAD_A])!=LOW || digitalRead(PAD_PINS[SYNTH_PAD_B])!=LOW)) {
    drumSynthArmed=false;
  }

  // PATTERN CHAINING chord fire — pads 13+14, CHAIN_HOLD_MS after the
  // double-tap. Blocked while FUNC or FX-assign mode is
  // active so modes can't stack; tapping the gesture again at any other
  // time (building OR a chain already playing back) drops the current
  // chain and starts a fresh build, same as before this was made a hold.
  if (chainArmed && (millis()-chainArmMs) >= CHAIN_HOLD_MS) {
    chainArmed = false;
    if (!funcMode && !fxAssignMode) {
      if (chainMode) {
        // Exit build → commit and play, if anything was actually built
        chainMode = false;
        if (chainLen > 0) {
          chainActive = true; chainPos = 0; chainTickCount = 0;
          loadPatch(chain[0]);
          loadCh2Patch(chain[0]);  // see the mid-playback swap's identical
                                    // call for why — DRIFT needs to reload
                                    // here too, not just on later advances,
                                    // or the very first chain segment
                                    // starts out already stuck on whatever
                                    // DRIFT happened to be playing before
          // Always start the chain from the first slot's own step 0 —
          // previously this only happened when acid wasn't already
          // running (see the seq.cur line that used to live inside the
          // block below); the far more common case of "already playing
          // when you exit chain-build" left seq.cur wherever it was
          // before you ever opened the chain menu, so the chain's first
          // segment picked up mid-pattern instead of announcing itself
          // from the top. Set to len-1, not 0 directly: this runs outside
          // advanceStep(), so the NEXT tick's own nextPatStep() call is
          // what actually lands on step 0 — same convention the
          // !acidPlaying branch below already used for a fresh start.
          seq.cur = seq.len - 1; gPatPos = 0;
          if (!acidPlaying) {
            acidPlaying = true;
            if (!seq.running) {
              seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync(); gStepIdx = 0;
              seq.lastUs = micros();
              syncPulse = 0;
            }
          }
        }
      } else {
        // Enter build mode fresh — discards any chain currently playing
        chainMode = true; chainActive = false;
        chainLen = 0; chainPos = 0; chainTickCount = 0;
      }
      ui.dirty=true; ui.fullDirty=true;
    }
  }
  // EASTER EGG: fire Acid Walks toggle when pads 9+11+13+15 held >= 1s
  if (walksArmed && (millis()-walksArmMs) >= WALK_HOLD_MS) {
    walksArmed = false;
    walksMode  = !walksMode;
    // Safety net: if chainMode is somehow still open (stale state), force
    // it closed here too. doDraw() checks chainMode BEFORE it ever looks at
    // ui.fullDirty for drawMain(), so leaving chainMode true would mean
    // walksMode toggles on successfully but the screen keeps showing the
    // chain-build UI regardless — the exact "only get the chaining
    // feature coming up" symptom this whole fix is for.
    chainMode = false; chainArmed = false;
    ui.dirty=true; ui.fullDirty=true; ui.cellsDirty=true; ui.cellIdx=0; ui.infoDirty=true; ui.barDirty=true;
  }
  // Disarm if any of the four pads released before the hold completes
  if (walksArmed && (digitalRead(PAD_PINS[WALK_PAD_A])!=LOW || digitalRead(PAD_PINS[WALK_PAD_B])!=LOW ||
                     digitalRead(PAD_PINS[WALK_PAD_C])!=LOW || digitalRead(PAD_PINS[WALK_PAD_D])!=LOW)) {
    walksArmed=false;
  }

  // MIX EDIT: fire toggle when pads 15+16 held >= MIX_HOLD_MS.
  // On exit (mixEditMode was true), save the tuned levels to EEPROM
  // so they're "locked in" until the next edit session.
  if (mixEditArmed && (millis()-mixEditArmMs) >= MIX_HOLD_MS) {
    mixEditArmed = false;
    if (mixEditMode) saveMixSettings();  // leaving edit mode — persist
    mixEditMode = !mixEditMode;
    if (mixEditMode) {
      // Entering: snapshot the pots so none of them takes control until
      // it is actually moved. Keeps the saved mix intact on entry.
      mixPotSnap[0] = analogRead(POT_CUT);
      mixPotLive[0] = false;
    }
    ui.dirty=true; ui.fullDirty=true; ui.barDirty=true; ui.infoDirty=true;
  }
  // Disarm if either pad released before the hold completes
  if (mixEditArmed && (digitalRead(PAD_PINS[MIX_PAD_A])!=LOW || digitalRead(PAD_PINS[MIX_PAD_B])!=LOW)) {
    mixEditArmed=false;
  }

  // SETTINGS: fire toggle when pads 1+2+3 held >= SET_HOLD_MS. On exit
  // (setEditMode was true), persist the tuned filter params to EEPROM.
  if (setEditArmed && (millis()-setEditArmMs) >= SET_HOLD_MS) {
    setEditArmed = false;
    if (setEditMode) saveFilterSettings();  // leaving — persist
    setEditMode = !setEditMode;
    if (setEditMode) {
      // Entering: snapshot the pots (soft takeover) so opening the page
      // doesn't jump any param until you actually move that pot.
      setPotSnap[0] = analogRead(POT_CUT);
      setPotSnap[1] = analogRead(POT_RES);
      setPotSnap[2] = analogRead(POT_DECAY);
      setPotLive[0] = setPotLive[1] = setPotLive[2] = false;
    }
    ui.dirty=true; ui.fullDirty=true; ui.barDirty=true; ui.infoDirty=true;
  }
  // Disarm if either pad released before the hold completes
  if (setEditArmed && (digitalRead(PAD_PINS[SET_PAD_A])!=LOW || digitalRead(PAD_PINS[SET_PAD_B])!=LOW)) {
    setEditArmed=false;
  }
  bmUpdateControl();   // always tick drum clock regardless of mode
  kyService();         // KEYS ARP gates / stop handling — every screen (Keys.ino)
  sfxService();        // SFX tempo -> sync lengths / echo time — every screen (SFX.ino)
  kyEchoService();     // KEYS echo time / amount — every screen (Keys.ino)

  // Glide and envelope always run regardless of mode — keeps acid sounding right
  // when playing simultaneously with drums
  {
    uint32_t now_ae = millis();
    if (gGlide) {
      // RC approach in log-pitch, then hand the audio path a per-sample
      // ramp to this tick's end point (64 samples per control tick).
      gSlideLog += (gSlideTgtLog - gSlideLog) * gSlideK;
      int32_t endQ8;
      if (fabsf(gSlideTgtLog - gSlideLog) < 0.0015f) {   // < ~2 cents: land exactly
        endQ8  = (int32_t)gTarget << 8;
        gGlide = false;
      } else {
        endQ8  = (int32_t)exp2f(gSlideLog);
      }
      int32_t ramp = (endQ8 - aFreqQ8) / (AUDIO_RATE / MOZZI_CONTROL_RATE);
      if (ramp == 0 && endQ8 != aFreqQ8) ramp = (endQ8 > aFreqQ8) ? 1 : -1;
      gFreqQ8End  = endQ8;
      gFreqQ8Ramp = ramp;
      gFreqFP     = endQ8;
      acidBlepInvFor((uint32_t)endQ8 >> 8);   // slide: keep the PolyBLEP width tracking the pitch
      gFreq       = (uint16_t)constrain(endQ8 >> 8, 1, 65535);
    }
    static uint32_t lastFallMs = 0;
    static int32_t  fallFrac   = 0;
    static int32_t  envFrac    = 0;
    if (now_ae - lastFallMs >= 5) {
      uint32_t elapsed = now_ae - lastFallMs;
      lastFallMs = now_ae;
      int fallSpeed = gDecaySpeed;
      // DCY at the very top (>=1024) = no amp decay (drone). The FILTER
      // envelope used to sit inside this test too, so up there it froze at
      // its peak — filter stuck open, no wah. It now always decays, at the
      // slowest rate the pot otherwise allows.
      if (fallSpeed < 1024) {
        fallFrac += (int32_t)elapsed * 1024;
        int32_t steps = fallFrac / fallSpeed;
        fallFrac -= steps * fallSpeed;
        // Slide-out step: the 303 holds the gate open, so the amp doesn't
        // decay until the slide lands. The filter envelope below still
        // decays as normal — that's what makes a slide phrase "talk".
        if (!gSlideHold) gVolSub += (int16_t)steps;
      }
      {
        if (fallSpeed > 1023) fallSpeed = 1023;
        // Accented notes get a slower filter-envelope decay — the cutoff
        // sweeps down over a longer "wah" rather than snapping back at the
        // same rate as a normal hit, matching the 303's accent behaviour
        // (accent raises both the envelope peak and its decay time).
        int envDiv  = gAccentActive ? ACC_DCY[gAccentLvl % 3] : gEnvDecayDiv;   // MODE pad 7
        int envSpeed = max(fallSpeed / envDiv, 1);
        envFrac += (int32_t)elapsed * 1024;
        int32_t envSteps = envFrac / envSpeed;
        envFrac -= envSteps * envSpeed;
        gEnvCutoff -= (int16_t)envSteps;
        gEnvRes    -= (int16_t)envSteps;
        if (gEnvCutoff <= 0) { gEnvCutoff = 0; gAccentActive = false; }
        if (gEnvRes    <= 0)   gEnvRes    = 0;
      }
      {  // ACCENT SWEEP drain: exponential, tau ACC_SWEEP_TAU_MS (Q8 remainder kept)
        static int32_t accQ8 = 0;
        int32_t a = ((int32_t)gAccSweep << 8) + accQ8;
        a -= (a * (int32_t)elapsed) / ACC_SWEEP_TAU_MS;
        if (a < 0) a = 0;
        gAccSweep = (int16_t)(a >> 8); accQ8 = a & 0xFF;
        if (!seq.running) { gAccSweep = 0; accQ8 = 0; }
      }
      gVolSub    = constrain((int16_t)gVolSub,    (int16_t)-128, (int16_t)500);
      gEnvCutoff = constrain((int16_t)gEnvCutoff, (int16_t)0,    (int16_t)255);
      gEnvRes    = constrain((int16_t)gEnvRes,    (int16_t)0,    (int16_t)400);
    }
  }

  // Sequencer advance — self-correcting timing (no drift accumulation). Runs in
  // ALL modes. SYNC IN doesn't clock steps directly (its pulses are coarser than
  // the 16th grid); instead the sync-in block sets seq.interval from the measured
  // pulse tempo and this timer subdivides each pulse into SYNC_STEPS_PER_PULSE
  // evenly-spaced steps. Internal and SYNC OUT modes free-run on seq.interval.
  if (seq.running) {
    uint32_t us = micros();
    // GLOBAL SWING: seq.lastUs stays on the straight grid; an odd 16th fires
    // gSwingPct % of a step after its grid time — for acid, DRIFT, drums and
    // KEYS alike (swing used to live in the drum engine only, so acid and
    // drums disagreed whenever SWNG was up).
    const uint32_t off = (gStepIdx & 1) ? (uint32_t)(((uint64_t)seq.interval * gSwingPct) / 100) : 0;
    if (us - seq.lastUs >= seq.interval + off) {
      seq.lastUs += seq.interval;  // advance by exact interval, not captured time
      // Catch-up: if we fell more than one interval behind, snap forward
      // (prevents cascade of rapid fires after a long delay)
      if (us - seq.lastUs >= seq.interval + off) seq.lastUs = us - off;
      gStepTimeUs = seq.lastUs + off;     // this step's IDEAL time (the tick noticed it up to ~4 ms later)
      {  // SYNTH SWING: parity from the drum pattern when drums play (so acid,
         // DRIFT and KEYS swing the very same 16ths), else steps since PLAY.
        const bool odd = bmPlaying ? (bmDrumPos & 1) : (gStepIdx & 1);
        const uint32_t pct = ((uint32_t)bmStoredSwing * 60) / 255;          // drum knob, 0..60 %
        gSynthSwingAmtUs = gSynthSwing ? (uint32_t)(((uint64_t)seq.interval * pct) / (gSynthSwing == 2 ? 100 : 200)) : 0;
        gSynthSwingOffUs = odd ? gSynthSwingAmtUs : 0;
      }
      gStepIdx++;
      gEvT = gStepTimeUs; gEvTValid = true;
      advanceStep();
      gEvTValid = false;
      syncOutPulse();   // SYNC OUT: gate every SYNC_STEPS_PER_PULSE steps (no-op otherwise)
    }
  }

  // MIX EDIT owns the pots in EVERY mode — hoisted ABOVE the bmMode return
  // below. It used to sit further down, after that return, so on the DRUM
  // screen you could open MIX EDIT and see its banner but none of the three
  // pots did anything: the function had already bailed. Mixing is exactly
  // the task you want available while listening to whichever engine is
  // playing, so it must not depend on which screen you happen to be on.
  // bmUpdateControl() suspends its own pad/pot handling while this is
  // active (see its guard) so the drum params don't move at the same time.
  if (mixEditMode) {
    // 6.4 MIX page: CUT sets the level of the engine picked with pads 1-5.
    // Soft takeover per engine: picking an engine re-snaps CUT (mixPotSnap[0]),
    // so its level only moves once CUT is turned.
    const int mRaw = analogRead(POT_CUT);
    if (!mixPotLive[0]) {
      if (mixPotSnap[0] < 0 || abs(mRaw - mixPotSnap[0]) > MIX_PICKUP_DELTA) mixPotLive[0] = true;
    }
    if (mixPotLive[0]) {
      uint8_t* const lvl = mixLevelPtr(mixSel);
      uint8_t v = (uint8_t)(mRaw >> 2);           // 0-1023 -> 0-255, CW = louder
      if (mixSel == MIXE_DRV) v = 255 - v;        // A.DRV: CW = MORE drive (= the old bar lower)
      if (*lvl != v) { *lvl = v; recomputeMixGains(); ui.barDirty = true; }
    }
  }

  // SETTINGS owns the pots (same hoist-above-bmMode reasoning as MIX EDIT).
  // Three pots -> three filter params, soft-takeover on each. It does NOT
  // return here — execution must still reach the pad scan below so the exit
  // chord (pads 1+9) can be detected. Instead the synth-pot APPLICATION block
  // further down is guarded with !setEditMode so your CUT/RES/DECAY patch
  // values don't move while you're tweaking settings.
  //   CUT   -> gEnvCutNorm  (sweep DEPTH, 0-255)
  //   RES   -> gResDiv      (resonance; higher pot = lower divisor = more squelch)
  //   DECAY -> gEnvDecayDiv (sweep SPEED; higher pot = higher divisor = slower)
  if (setEditMode) {
    const int sRaw[3] = { analogRead(POT_CUT), analogRead(POT_RES), analogRead(POT_DECAY) };
    bool changed = false;
    for (uint8_t L = 0; L < 3; L++) {
      if (!setPotLive[L]) {
        if (setPotSnap[L] < 0 || abs(sRaw[L] - setPotSnap[L]) > POT_PICKUP_DELTA) setPotLive[L] = true;
        else continue;
      }
      if (L == 0) {                                   // CUT -> depth 0..255
        int16_t v = (int16_t)(sRaw[0] >> 2);
        if (gEnvCutNorm != v) { gEnvCutNorm = v; changed = true; }
      } else if (L == 1) {                            // RES -> TONE (HP brightness / cutoff ceiling) 110..190
        int16_t v = (int16_t)(110 + (sRaw[1] * 80) / 1023);
        v = constrain(v, (int16_t)110, (int16_t)190);
        if (gHpCutMax != v) { gHpCutMax = v; changed = true; }
      } else {                                        // DECAY -> speed 2..20
        int16_t v = (int16_t)(2 + (sRaw[2] * 18) / 1023);
        if (gEnvDecayDiv != v) { gEnvDecayDiv = v; changed = true; }
      }
    }
    if (changed) ui.barDirty = true;
    // NB: no return — fall through so the pad scan can catch the exit chord.
  }

  // If in BM mode hand off all further control to drum machine.
  // Arm the pot re-arm so returning to acid/DRIFT re-seeds pickup — the
  // ownership block below never runs in drum mode, so without this a
  // synth->drums->synth trip would let the drum knob positions bleed in.
  // ...but acid's voice control, its timed FX and sync servicing are SOUND,
  // not UI, so they run on the drum screen too (see updateAcidVoice()).
  if (bmMode) {
    gPotCtxReArm = true;
    updateAcidVoice();
    acidTimedFx();
    ch2AutoSmooth();
    syncTick();
    return;
  }
  // KEYS screen owns pads + pots (Keys.ino). Same deal as drums: the other
  // engines' SOUND keeps running, only the surface changes hands.
  if (kyMode) {
    gPotCtxReArm = true;
    updateAcidVoice();
    acidTimedFx();
    ch2AutoSmooth();
    syncTick();
    kyUpdateControl();
    return;
  }
  // SFX screen owns pads + pots (SFX.ino), same as KEYS.
  if (sfxMode) {
    gPotCtxReArm = true;
    updateAcidVoice();
    acidTimedFx();
    ch2AutoSmooth();
    syncTick();
    sfxUpdateControl();
    return;
  }

  uint32_t now = millis();

  // --- POTS ---
  int rawCut    = analogRead(POT_CUT);
  int rawRes    = analogRead(POT_RES);
  int rawResOrig= rawRes;         // un-reversed for sounds 8+9
  rawRes        = 1023 - rawRes;  // reverse pot direction
  int rawDecay  = analogRead(POT_DECAY);
  // Share with BeatMachine2 — prevents double ADC reads on same pins
  // Physical positions, before per-engine ownership substitutes held values.
  // Step editing (hold + CUT/RES/DCY) reads THESE — it must follow your hand
  // even while the voice's own values are locked or waiting for pickup.
  const int liveCut = rawCut;
  const int liveRes = rawRes;     // already reversed: CW = more
  const int liveDcy = rawDecay;

  // ── PER-ENGINE POT OWNERSHIP ────────────────────────────────────────
  // Skipped entirely in SETTINGS mode: the three pots belong to the filter
  // settings page then, so freezing this block keeps your live synth
  // cutoff/res/decay exactly where they were. rawCut is still read above and
  // stays valid for the note-edit quantisation in the pad scan below.
  if (!setEditMode) {
  // Three physical pots are shared by acid, DRIFT and MIX EDIT, and each
  // engine used to read them LIVE every pass. So the moment you switched
  // engines, the new one adopted whatever positions the pots were left in
  // by the old one — set up a DRIFT sound, jump to acid, and acid's
  // cutoff/res/decay snapped to the DRIFT knob positions, and vice versa.
  // Nothing was remembered because nothing was ever stored: the pot WAS
  // the value.
  //
  // Each engine now keeps its own held values, and on entering an engine
  // all three pots go inert until physically MOVED past a threshold — at
  // which point that one pot (only) takes over and stays live for as long
  // as you remain in that engine. Leave and the value freezes exactly
  // where you left it. Same soft-takeover MIX EDIT and the drum machine's
  // fill editor already use; this just makes it the rule everywhere.
  //
  // Substituting into rawCut/rawRes/rawDecay here rather than at each use
  // site means every downstream consumer — acid's filter maths, DRIFT's
  // ch2ApplyPotRaw lanes, the bar displays, the change-detect below —
  // sees the held value with no further changes needed.
  {
    const uint8_t ctx = mixEditMode ? 2 : (ch2EditMode ? 1 : 0);   // 0 acid, 1 DRIFT, 2 mix
    static uint8_t potCtx = 255;
    static int     potSnap[3] = {-1,-1,-1};
    static bool    potLive[3] = {false,false,false};
    // Held values per context. Seeded from the physical pots the first
    // time each engine is entered, so a fresh boot behaves as before
    // rather than starting from an arbitrary midpoint.
    static int     ctxHeld[3][3];
    static bool    ctxSeeded[3] = {false,false,false};
    const int liveRaw[3] = { rawCut, rawResOrig, rawDecay };

    if (ctx != potCtx || gPotCtxReArm) {
      gPotCtxReArm = false;
      potCtx = ctx;
      for (uint8_t L = 0; L < 3; L++) { potSnap[L] = liveRaw[L]; potLive[L] = false; }
      if (!ctxSeeded[ctx]) {
        for (uint8_t L = 0; L < 3; L++) ctxHeld[ctx][L] = liveRaw[L];
        ctxSeeded[ctx] = true;
      }
    }
    // Step-hold lock (acid only): while a step pad is held the pots edit
    // that STEP (note / slide / condition), so acid's own CUT/RES/DCY freeze.
    // On release, any pot that moved during the hold has to be picked up
    // again (no jump to the new position); untouched pots stay live.
    static bool    lockWas = false;
    static int     lockSnap[3];
    const bool     lockNow = gStepHoldLock && ctx == 0;
    if (lockNow && !lockWas) {
      for (uint8_t L = 0; L < 3; L++) lockSnap[L] = liveRaw[L];
    } else if (!lockNow && lockWas) {
      for (uint8_t L = 0; L < 3; L++) {
        if (abs(liveRaw[L] - lockSnap[L]) > POT_PICKUP_DELTA) { potLive[L] = false; potSnap[L] = liveRaw[L]; }
      }
    }
    lockWas = lockNow;
    // 6.3: on the FUNC TEMPO / PLEN pages the CUT pot sets BPM / length, so acid's cutoff
    // holds still. Keep re-snapping it: on leaving the page CUT must be
    // MOVED again before it takes the cutoff back (no jump).
    if (ctx == 0 && funcMode && (funcSel == FUNC_TEMPO || funcSel == FUNC_PLEN) && !mixEditMode) {
      potLive[0] = false; potSnap[0] = liveRaw[0];
    }
    for (uint8_t L = 0; L < 3; L++) {
      if (!lockNow) {
        if (!potLive[L] && abs(liveRaw[L] - potSnap[L]) > POT_PICKUP_DELTA) potLive[L] = true;
        if (potLive[L]) ctxHeld[ctx][L] = liveRaw[L];
      }
      gPotLive[L] = potLive[L];
    }
    // Acid's held values feed updateAcidVoice() on EVERY screen. Only the
    // acid context writes them, so DRIFT / MIX pot moves never leak in.
    if (ctx == 0) {
      gAcidHeldCut     = ctxHeld[0][0];
      gAcidHeldResOrig = ctxHeld[0][1];
      gAcidHeldDcy     = ctxHeld[0][2];
    }
    rawCut     = ctxHeld[ctx][0];
    rawResOrig = ctxHeld[ctx][1];
    rawRes     = 1023 - rawResOrig;   // re-derive the reversed copy from the held value
    rawDecay   = ctxHeld[ctx][2];
  }

  static int lastRawCut=0, lastRawRes=0, lastRawDecay=0;
  if (abs(rawCut-lastRawCut)>4 || abs(rawRes-lastRawRes)>4 || abs(rawDecay-lastRawDecay)>4) {
    lastRawCut=rawCut; lastRawRes=rawRes; lastRawDecay=rawDecay;
    ui.barDirty = true;
  }

  // gDecaySpeed is set in updateAcidVoice() from acid's held DCY.

  // Display bars: in ACID they track the raw physical pots. In DRIFT they
  // must track the VALUE driving the sound (ch2*Display, set by
  // ch2ApplyPotRaw for live pots AND recorded-automation playback) — so a
  // recorded lane's bar animates with playback and a turned-but-recorded
  // pot does NOT move it. Every bar-draw path reads these two globals, so
  // fixing them here fixes drawMain() and drawBars() together.
  if (ch2EditMode) {
    gCutoffDisplay    = (int16_t)(ch2OctDisplay >> 2);   // 0-1023 -> 0-255
    gResonanceDisplay = (int16_t)ch2AmtDisplay;          // 0-1023
    // Physical pots don't move during playback, so nudge the bars to
    // repaint whenever the automation changes a display value.
    static uint16_t lastO=9999,lastA=9999,lastD=9999;
    if (ch2OctDisplay!=lastO || ch2AmtDisplay!=lastA || ch2DcyDisplay!=lastD) {
      lastO=ch2OctDisplay; lastA=ch2AmtDisplay; lastD=ch2DcyDisplay; ui.barDirty=true;
    }
  } else {
    gCutoffDisplay   = rawCut >> 2;          // 0-1023 → 0-255
    gResonanceDisplay= rawResOrig;           // 0-1023, un-reversed physical pot position
  }

  if (mixEditMode) {
    // Levels are handled in the hoisted block above (so they also work on
    // the drum screen). Acid keeps sounding normally: updateAcidVoice()
    // runs from its own held pot values, which MIX pot moves never touch.
  } else if (ch2EditMode) {
    // CH2 EDIT: CUT/RES/DCY pots live-control the pulse layer's octave,
    // detune, and per-engine "amount" while its screen/pads are active
    // (both the STEP and SOUND pages — engine choice is pad-driven, these
    // three stay live throughout so you can dial in tone while auditioning
    // engines on the SOUND page). Normal gDecaySpeed is frozen at its last
    // value, same reasoning as Accent Edit — editing channel 2 shouldn't
    // change channel 1's live tone. (Now automatic: updateAcidVoice() reads
    // only acid's held pot values.)

    // POT MAP (revised): CUT=octave, RES=per-engine AMOUNT (was on DCY
    // pot), DCY=live decay time. Detune removed as a control.
    // DRIFT pots routed through the pot-motion recorder. Lane 0=OCT(cut),
    // 1=AMT(res), 2=DCY. While REC (pad 16) is held, a lane arms when its
    // pot moves and captures to the current step; recorded lanes otherwise
    // play back (advanceStep) and are skipped here; un-recorded pots are
    // live. Lane 2's expf is guarded to pot movement to save control-rate
    // cost, same as before.
    int rawv[3] = { (int)rawCut, (int)rawResOrig, (int)rawDecay };
    bool armed = ch2Recording;
    if (armed && !ch2PrevRecArmed)
      for (uint8_t L=0;L<3;L++) { ch2RecSnap[L]=rawv[L]; ch2RecPrevRaw[L]=rawv[L]; }
    if (!armed && ch2PrevRecArmed) ch2TakeFinishAll();   // REC off: keep what was captured
    if (ch2RecActive && !driftPlaying) ch2TakeFinishAll(); // DRIFT stopped mid-take
    ch2PrevRecArmed = armed;
    // HYSTERESIS: the pots' normal 1-3 count noise used to be applied every
    // control tick. On engines where AMT works in stages (FOLDR drive, CRUSH
    // bits, FM index...) a knob resting near a stage boundary flipped between
    // two stages 256x a second = constant ticking (worst while recording, as
    // a take re-applies the knob every tick). A lane now follows the knob only
    // when it moves 4+ counts (or reaches an end stop), and that steadied
    // value is also what gets recorded.
    static int ch2Filt[3] = {-1, -1, -1}, ch2Applied[3] = {-1, -1, -1};
    for (uint8_t L = 0; L < 3; L++) {
      const int r = rawv[L], f0 = ch2Filt[L];
      if (f0 < 0 || abs(r - f0) >= 4 || (r <= 2 && f0 != r) || (r >= 1021 && f0 != r)) ch2Filt[L] = r;
    }
    for (uint8_t L = 0; L < 3; L++) {
      const int fv = ch2Filt[L];
      ch2RecRaw[L] = fv;                                // ch2TakeStep() samples this each step
      if (abs(rawv[L] - ch2RecPrevRaw[L]) > 6) { ch2RecPrevRaw[L] = rawv[L]; ch2RecMoveMs[L] = millis(); }
      bool active = ch2RecActive & (1 << L);
      // A take begins the first time this knob moves past threshold while
      // REC is on — and only while DRIFT is playing, since a take is
      // measured in steps. See the REC v2 notes at ch2TakeStep().
      if (armed && !active && driftPlaying && seq.running &&
          ch2RecSnap[L] >= 0 && abs(rawv[L]-ch2RecSnap[L]) > 16) {
        ch2TakeBegin(L, rawv[L]); active = true;
      }
      if (active) {                                     // in a take: hear the knob live
        if (fv != ch2Applied[L]) { ch2Applied[L] = fv; ch2ApplyPotRaw(L, fv); }
        ch2SubCollect(L, fv);                           // full-detail capture (AMT/DCY)
      } else if (ch2AutoRec & (1 << L)) {
        // recorded lane, not recording now → playback owns it
        ch2Applied[L] = -1;                             // re-apply the knob the moment it's live again
      } else if (gPotLive[L]) {
        // Normal live — but ONLY once this pot has actually been moved since
        // entering DRIFT (soft takeover). Previously this applied the held
        // value every tick regardless, so merely OPENING the DRIFT screen
        // overwrote the octave/amount/decay you'd just loaded from a slot
        // (or restored at boot) with old knob positions.
        if (fv != ch2Applied[L]) { ch2Applied[L] = fv; ch2ApplyPotRaw(L, fv); }
      } else ch2Applied[L] = -1;
    }
  }
  // (The acid pot -> filter mapping that used to sit in an else-branch here
  // moved to updateAcidVoice(), called below on every pass.)
  }  // end !setEditMode (synth pot ownership skipped while tweaking settings)

  // 6.3: FUNC TEMPO page — CUT pot sets BPM (TEMPO_POT_MIN..MAX).
  // Soft takeover: the pot does nothing until it moves past the pickup
  // threshold, so opening the page never jumps the tempo. Presets and tap
  // tempo still work; the last one you touch wins. 4-count hysteresis
  // stops a resting knob flicking between two BPM values.
  {
    static bool tpWas = false, tpLive = false;
    static int  tpSnap = 0, tpLastRaw = -100;
    const bool tpNow = funcMode && funcSel == FUNC_TEMPO && !ch2EditMode
                       && !mixEditMode && !setEditMode;
    if (tpNow && (!tpWas || gTempoPotReArm)) { tpSnap = liveCut; tpLive = false; tpLastRaw = -100; }
    gTempoPotReArm = false;
    if (tpNow) {
      if (!tpLive && abs(liveCut - tpSnap) > POT_PICKUP_DELTA) tpLive = true;
      if (tpLive && abs(liveCut - tpLastRaw) >= 4) {
        tpLastRaw = liveCut;
        const uint16_t b = (uint16_t)(TEMPO_POT_MIN +
            ((uint32_t)liveCut * (TEMPO_POT_MAX - TEMPO_POT_MIN) + 511) / 1023);
        if (b != seq.tempo) {
          seq.tempo    = b;
          seq.interval = bpm2us(b);
          tapCount = 0; tapLastMs = 0; tapSumMs = 0;
          ui.dirty = true; ui.barDirty = true; ui.valDirty = true; ui.infoDirty = true;
        }
      }
    }
    tpWas = tpNow;
  }
  // 6.3: FUNC PLEN page — CUT pot sets pattern length 1-16 (soft
  // takeover, same as TEMPO). The top-row pads are quick presets.
  {
    static bool plWas = false, plLive = false;
    static int  plSnap = 0, plLastRaw = -100;
    const bool plNow = funcMode && funcSel == FUNC_PLEN && !ch2EditMode
                       && !mixEditMode && !setEditMode;
    if (plNow && (!plWas || gPlenPotReArm)) { plSnap = liveCut; plLive = false; plLastRaw = -100; }
    gPlenPotReArm = false;
    if (plNow) {
      if (!plLive && abs(liveCut - plSnap) > POT_PICKUP_DELTA) plLive = true;
      if (plLive && abs(liveCut - plLastRaw) >= 4) {
        plLastRaw = liveCut;
        const uint8_t L = (uint8_t)(1 + ((uint32_t)liveCut * 15 + 511) / 1023);   // 1..16
        if (L != seq.len) {
          seq.len = L;
          if (seq.cur >= seq.len) seq.cur = 0;
          ui.dirty = true; ui.valDirty = true; ui.infoDirty = true;
        }
      }
    }
    plWas = plNow;
  }

  // Acid voice control — every pass, every screen (see updateAcidVoice()).
  updateAcidVoice();

  // ── PAD READS ──────────────────────────────────────────────────────
  // Re-use rawCut (already read) for note-edit pot quantisation
  uint8_t scaleTotal = scalePosCount();
  uint8_t potPos     = (uint8_t)((liveCut * (long)scaleTotal) / 1024);
  if (potPos >= scaleTotal) potPos = scaleTotal - 1;
  uint8_t noteEditPotStep = scalePosToAbs(potPos);

  for (uint8_t i = 0; i < 16; i++) {
    bool r = (digitalRead(PAD_PINS[i]) == LOW);
    if (r != pLast[i] && (now - pDeb[i]) > DB) {
      pDeb[i]=now; pLast[i]=r; pState[i]=r;

      if (r) {
        // ── PAD PRESSED ────────────────────────────────────────────
        pDown[i]=now; pLong[i]=false; pNoteEdit[i]=false; pChord[i]=false;
        pStepEdit[i]=0; pHoldArmed[i]=false;
        pResSnap[i]=(int16_t)liveRes; pDcySnap[i]=(int16_t)liveDcy;
        pLastPotStep[i]=noteEditPotStep;

        // 6.4 MIX page: pads 1-5 pick the engine CUT sets, pads 9-13 mute /
        // unmute it (DRUMS ACID DRIFT KEYS SFX). Every pad is eaten here, so
        // no step, chord or FUNC page reacts — except the 2nd pad of the
        // 15+16 exit chord, which goes on to the chord check below.
        if (mixEditMode && !((i==MIX_PAD_A && pState[MIX_PAD_B]) || (i==MIX_PAD_B && pState[MIX_PAD_A]))) {
          pChord[i] = true; pMixEat[i] = true;
          if (i < MIXP_COLS) {
            if (mixSel != i) {
              mixSel = i;
              mixPotSnap[0] = analogRead(POT_CUT); mixPotLive[0] = false;   // pickup again
            }
            ui.barDirty = true;
          } else if (i >= 8 && i < 8 + MIXE_N) {
            mixMuteMask ^= (uint8_t)(1 << (i - 8));
            recomputeMixGains();
            ui.barDirty = true;
          }
          continue;
        }

        // UNDO: pad 1 while 7+8 are held (ACID and DRIFT screens; the drum
        // screen has the same in BeatMachine2.ino). pChord eats pad 1's release,
        // so it does not also toggle step 1 or apply value 1 of a FUNC page.
        // SAVE NOW chord (pads 8+16, see updateControl): neither pad does its
        // own job — pChord eats both releases.
        if ((i == 7 && pState[15]) || (i == 15 && pState[7])) {
          pChord[7] = pChord[15] = true;
          continue;
        }
        if (i == PAD_PLAY_A && pState[PAD_FUNC_A] && pState[PAD_FUNC_B] && !pState[PAD_PLAY_B]) {
          pChord[i] = true;
          const bool did = undoSwapDo();
          ui.slotOverlay = true; ui.slotOverlaySave = false; ui.slotOverlayEmpty = false;
          ui.slotOverlaySlot = did ? SLOT_OVL_UNDO : SLOT_OVL_NOUNDO;
          ui.slotOverlayMs = now; ui.infoDirty = true;
          continue;  // skip all other pad actions
        }

        // PLAY chord (pads 1+2)
        if ((i==PAD_PLAY_A && pState[PAD_PLAY_B]) ||
            (i==PAD_PLAY_B && pState[PAD_PLAY_A])) {
          pChord[PAD_PLAY_A]=true; pChord[PAD_PLAY_B]=true;
        }
        // LAYER chord (pads 9+10 = DRUMS) — arm on press, fire after
        // LAYER_HOLD_MS (see updateControl()).
        else if ((i==BM_SW_A && pState[BM_SW_B]) ||
                 (i==BM_SW_B && pState[BM_SW_A])) {
          pChord[BM_SW_A]=true; pChord[BM_SW_B]=true;
          layerArmed=true; layerArmMs=now;
          continue;  // skip all other pad actions
        }
        // SYNTH chord (pads 11+12 = ACID -> DRIFT -> KEYS) — arm on press,
        // fire after LAYER_HOLD_MS (see updateControl()).
        else if ((i==SYNTH_PAD_A && pState[SYNTH_PAD_B]) ||
                 (i==SYNTH_PAD_B && pState[SYNTH_PAD_A])) {
          pChord[SYNTH_PAD_A]=true; pChord[SYNTH_PAD_B]=true;
          synthArmed=true; synthArmMs=now;
          continue;  // skip all other pad actions
        }
        // EASTER EGG: ACID WALKS chord (pads 9+11+13+15) — arm on the 4th
        // pad press if the other three are already held, fire after 1s hold
        else if ((i==WALK_PAD_A || i==WALK_PAD_B || i==WALK_PAD_C || i==WALK_PAD_D) &&
                 pState[WALK_PAD_A] && pState[WALK_PAD_B] &&
                 pState[WALK_PAD_C] && pState[WALK_PAD_D]) {
          pChord[WALK_PAD_A]=true; pChord[WALK_PAD_B]=true;
          pChord[WALK_PAD_C]=true; pChord[WALK_PAD_D]=true;
          // A slow 4-finger press can let the first pads reach the long-press
          // (accent hold) or note-edit state before the chord forms: clear it.
          { const uint8_t wp[4] = {WALK_PAD_A, WALK_PAD_B, WALK_PAD_C, WALK_PAD_D};
            for (uint8_t k = 0; k < 4; k++) {
              pHoldArmed[wp[k]] = false; pNoteEdit[wp[k]] = false; pStepEdit[wp[k]] = 0;
            }
            ui.dirty = true; ui.editDirty = true; }
          walksArmed=true; walksArmMs=now;
          continue;  // skip all other pad actions
        }
        // PATTERN CHAINING chord (pads 13+14) — quick double-tap within
        // 200ms, same detection style as the FUNC chord, but arms rather
        // than firing immediately. The toggle happens in updateControl()
        // once CHAIN_HOLD_MS elapses.
        else if ((i==CHAIN_PAD_A && pState[CHAIN_PAD_B] && (now-pDown[CHAIN_PAD_B])<200) ||
                 (i==CHAIN_PAD_B && pState[CHAIN_PAD_A] && (now-pDown[CHAIN_PAD_A])<200)) {
          pChord[CHAIN_PAD_A]=true; pChord[CHAIN_PAD_B]=true;
          chainArmed=true; chainArmMs=now;
          continue;  // skip all other pad actions
        }
        // SETTINGS chord (pads 1+9) — arm on the 2nd pad press, fire after
        // SET_HOLD_MS to open filter SETTINGS. 1+9 is free (1+2=PLAY, 9+10=LAYER).
        // Blocked while MIX EDIT is open so the two modes can't both own the pots.
        else if (!mixEditMode &&
                 ((i==SET_PAD_A && pState[SET_PAD_B]) ||
                  (i==SET_PAD_B && pState[SET_PAD_A]))) {
          pChord[SET_PAD_A]=true; pChord[SET_PAD_B]=true;
          setEditArmed=true; setEditArmMs=now;
          continue;  // skip all other pad actions
        }
        // MIX EDIT chord (pads 15+16) — arm on 2nd pad press, fire after
        // MIX_HOLD_MS to toggle the CUT/RES/DECAY pots into per-engine mix-trim mode
        else if (!setEditMode &&
                 ((i==MIX_PAD_A && pState[MIX_PAD_B]) ||
                  (i==MIX_PAD_B && pState[MIX_PAD_A]))) {
          pChord[MIX_PAD_A]=true; pChord[MIX_PAD_B]=true;
          mixEditArmed=true; mixEditArmMs=now;
          continue;  // skip all other pad actions
        }
#if BOARD_V6
        // SETTINGS page (1+9), V6 board: pads 14 / 15 / 16 set SYNC
        // OFF / IN / OUT, at once (also while playing). pChord eats the
        // release so the step under the pad is not toggled. (MIX EDIT's
        // 15+16 chord is blocked on this page — see !setEditMode above.)
        else if (setEditMode && i >= 13) {
          pChord[i] = true;
          applySync((uint8_t)(i - 13));   // 13 -> OFF, 14 -> IN, 15 -> OUT
          saveFilterSettings();            // EEPROM RAM copy; flash when stopped
          ui.dirty=true; ui.barDirty=true; ui.infoDirty=true;
        }
#endif
        // (SYNTH SWING and CLASSIC/CLEAN used to be pads 15/16 here — they
        //  live on the MODE page now, FUNC page 1.)
        // FUNC chord (pads 7+8)
        else if ((i==PAD_FUNC_A && pState[PAD_FUNC_B] && (now-pDown[PAD_FUNC_B])<200) ||
                 (i==PAD_FUNC_B && pState[PAD_FUNC_A] && (now-pDown[PAD_FUNC_A])<200)) {
          pChord[PAD_FUNC_A]=true; pChord[PAD_FUNC_B]=true;
          // 6.3: PLEN now keeps the bottom row for page select (like TEMPO),
          // so only FX still needs the back step below.
          // Dec 2026: PLEN and FX use every pad, so you could not reach another
          // FUNC page from them. From those two, 7+8 now goes BACK TO FUNC PAGE
          // SELECT (FUNC stays on, no page picked); 7+8 again leaves FUNC.
          // Every other page: 7+8 leaves FUNC as before.
          if (fxAssignMode) {
            fxAssignMode=false; fxAssignHasFx=false; funcSel=FUNC_NONE;
            funcMode=true;   // back to page select (doFuncSelect turned it off for FX)
            ui.dirty=true; ui.fullDirty=true;
          } else if (chainMode) {
            // Abort an in-progress chain build — discard whatever was tapped
            // in so far rather than leaving a half-built chain lying around.
            // Also clears chainArmed: if the user had just re-tapped 13+14
            // (to exit/restart the build) and then hit this FUNC-abort
            // chord before that hold elapsed, leaving chainArmed ticking
            // would silently re-enter chain mode CHAIN_HOLD_MS later, right
            // out from under the abort they just did.
            chainMode=false; chainArmed=false; chainLen=0; chainPos=0; chainTickCount=0;
            ui.dirty=true; ui.fullDirty=true;
          } else if (funcMode) {
            funcMode=false; funcSel=FUNC_NONE;
            gSound = seq.sound;
            // barDirty: leaving FUNC must wipe PATT's gesture legend at x=224.
            ui.dirty=true; ui.funcDirty=true; ui.cellIdx=0; ui.valDirty=true; ui.infoDirty=true; ui.barDirty=true;
          } else {
            funcMode=true; funcSel=FUNC_NONE;
            ui.dirty=true; ui.funcDirty=true; ui.cellIdx=0; ui.valDirty=true; ui.barDirty=true;
          }
        }
        // FX assign sub-mode
        else if (fxAssignMode) {
          if (i != PAD_FUNC_A && i != PAD_FUNC_B) doFXAssign(i);
        }
        // CHANNEL 2 EDIT sub-mode — exclusive takeover of all pads while
        // editing the pulse layer's pattern, same idiom as FX-assign and
        // chain-build above. BM_SW_A/B (9/10) are excluded — that's the
        // entry/exit gesture, handled by its own chord check, not here.
        // Yields to funcMode (same idiom as walksMode below) so the CH2
        // FUNC page (ch2FuncSel via doFuncSelect/ch2FuncApply) gets first
        // claim on every pad; pads only toggle ch2Steps[] once FUNC mode
        // is off again. ALSO yields to chainMode: without this, opening
        // chain-build from the DRIFT screen was unusable — this branch
        // sits earlier than the chainMode branch below, so pads 3-6 were
        // always toggling DRIFT steps instead of ever reaching the
        // chain's own append logic. The chain-build screen is a full
        // takeover (see the chainMode branch's own comment), so DRIFT
        // step-editing has no business running underneath it either way.
        else if (ch2EditMode && !funcMode && !chainMode) {
          // BM_SW_A/B (pads 9/10) are the CH2 EDIT entry/exit chord, so
          // they can't toggle on PRESS — the chord only reveals itself on
          // the second pad. But excluding them entirely (the old behavior)
          // meant STEPS 9 AND 10 COULD NEVER CARRY A CH2 TRIGGER. They now
          // toggle on RELEASE instead (see the release-chain ch2 branch):
          // if a chord formed, pChord[] eats the release before it gets
          // there; a genuine single tap toggles. Same defer-to-release
          // idiom as the PLAY/FUNC chord pads in ch1's FUNC mode.
          // PAD_FUNC_A/B (pads 7/8) are the FUNC chord and need the same
          // treatment: toggling on press meant a solo landing of pad 7
          // (before pad 8 caught up) turned its step on immediately, and
          // only got undone if the partner arrived within the chord's
          // 200ms window — miss that window and the stray toggle stuck.
          // Deferring to release matches how ch1/acid's own step pads
          // work (toggle on doPadRelease, never on press), so holding a
          // FUNC pad alone never lights a step here either.
          // MIX_PAD_A/B (pads 15/16) are the same story for the MIX EDIT
          // chord: the first of the two to land has no partner down yet,
          // so it fell through to this same toggle-on-press branch and
          // stuck ON until mixEditArmed fired and swallowed the *release*
          // — the press-time toggle itself was never undone.
          // PAD_PLAY_A/B (pads 1/2) are the PLAY/start-stop chord — same
          // story: the first pad lands alone before the chord is recognised,
          // so toggling on press turned its DRIFT step on every time you hit
          // 1+2 to start/stop. Deferred to release too (acid was already
          // immune because ch1 defers ALL step toggles to release).
          // 6.3: pads 11-14 (SYNTH 11+12, CHAIN 13+14) are chord pads now
          // too, so they also toggle on release.
          if (i != BM_SW_A && i != BM_SW_B && i != PAD_FUNC_A && i != PAD_FUNC_B &&
              i != MIX_PAD_A && i != MIX_PAD_B && i != PAD_PLAY_A && i != PAD_PLAY_B &&
              !(i >= SYNTH_PAD_A && i <= CHAIN_PAD_B)) {
            ch2Steps[i] = !ch2Steps[i];
            if (!ch2Steps[i]) ch2StepNote[i] = CH2_STEP_NONE;  // clear recorded pitch on OFF
            if (ch2EvolSel) ch2EvoResetCadence();   // hand-editing the grid resets EVOLVE
            // Single-cell redraw — only this step's ring changed. The old
            // ui.fullDirty here forced a full ~183ms screen rebuild per
            // pad press, which made toggling feel laggy and paid a whole
            // banded wipe for a one-cell change.
            ui.dirty=true; ui.editDirty=true; ui.editStep=i;
          }
        }
        // PATTERN CHAINING build sub-mode — exclusive takeover of all pads
        // while building, same idiom as FX-assign above. Pads 3-6 (slots
        // 1-4) append to the chain; every other pad is ignored so nothing
        // falls through to normal step-editing while a chain is mid-build.
        // CHAIN_PAD_A/B (12/13) are excluded — that gesture is handled by
        // its own chord check above, not here.
        else if (chainMode) {
          if (i != CHAIN_PAD_A && i != CHAIN_PAD_B) {
            if (i >= 2 && i <= 5 && chainLen < 16) {
              chain[chainLen++] = i - 2;
              ui.dirty=true; ui.fullDirty=true;
            }
          }
        }
        // EASTER EGG: Acid Walks pattern select — pads 1-8 (indices 0-7)
        // load one of the 8 patterns while the value strip is shown.
        // Only applies when FUNC mode isn't active, so FUNC menu
        // selection (KEY/PAT/SOUND/etc via pads 1-16) still works normally.
        // Pads 7+8 (indices 6,7 = PAD_FUNC_A/B) are excluded here so the
        // FUNC chord can still form on the second press — otherwise the
        // first press (pad 7) would fire loadWalk(6)=SPASTK before pad 8
        // is pressed and the chord is recognised.
        else if (walksMode && !funcMode) {
          if (i < 8 && i != PAD_FUNC_A && i != PAD_FUNC_B) { undoCapture(); loadWalk(i); undoMark(); }
        }
        // FUNC mode input
        else if (funcMode) {
          if (i == PAD_FUNC_A || i == PAD_FUNC_B) {
            // deferred to release — chord handler above
          } else if (i == PAD_PLAY_A || i == PAD_PLAY_B) {
            // deferred to release — chord handler handles both pads together
          } else if (i >= 8) {
            if (ch2EditMode && i == 15) {
              // Pad 16 (REC) in DRIFT — deferred to release, which selects
              // the REC page / toggles recording / clears (see release
              // path). Nothing to do on press.
            } else {
              doFuncSelect(i);
            }
          } else if (funcSel == FUNC_PLEN) {
            // 6.3: top-row pads 1-8 = length presets (PLEN_MAP); the CUT
            // pot gives any length 1-16. Bottom row = page select, so
            // PLEN works like TEMPO (one 7+8 leaves FUNC).
            if (!((i==PAD_PLAY_A && pState[PAD_PLAY_B]) || (i==PAD_PLAY_B && pState[PAD_PLAY_A]))) {
              seq.len = PLEN_MAP[i]; gPlenPotReArm = true;
              if (seq.cur >= seq.len) seq.cur = 0;
              ui.dirty=true; ui.valDirty=true; ui.infoDirty=true;
            }
          } else {
            // Only apply if the other PLAY pad isn't also held (would be a PLAY chord)
            if (!((i==PAD_PLAY_A && pState[PAD_PLAY_B]) || (i==PAD_PLAY_B && pState[PAD_PLAY_A]))) {
              doFuncApply(i);
            }
          }
        }
        // Normal step input
        else {
          doPadPress(i);
        }

      } else {
        // ── PAD RELEASED ───────────────────────────────────────────
        // A pad pressed on the MIX page did its job on press: its release
        // must not reach the chord handlers below (1+2 = PLAY / RESET ALL).
        if (pMixEat[i]) { pMixEat[i] = false; pChord[i] = false; continue; }
        if (pChord[i]) {
          if ((i==PAD_PLAY_A || i==PAD_PLAY_B) && pChord[PAD_PLAY_A] && pChord[PAD_PLAY_B]) {
            uint32_t holdMs = now - max(pDown[PAD_PLAY_A], pDown[PAD_PLAY_B]);
            const uint8_t rc = resetHoldClass(holdMs);
            if (rc == 1) {
              fullSessionReset();          // held 1-4 s: RESET ALL (every engine + settings)
            } else if (rc == 2) {
              // held 4 s+: cancelled — nothing happens (not even PLAY/STOP)
            } else if (ch2SynthMode) {
              // Short press, DRIFT is the CURRENT EDIT FOCUS — toggle
              // DRIFT's OWN play/stop, not acid's. Acid (GP15) and DRIFT
              // (GP2) can play SIMULTANEOUSLY, blended by the PCB's
              // physical mix pot — ch2SynthMode only decides which one
              // pads 1+2 (and the rest of the pad/pot surface) currently
              // controls, not which one is audible. To layer both: start
              // one, swap focus (11+12), press 1+2 again to start the
              // other — it joins the mix (pot permitting) without touching
              // the first one's play state.
              if (!driftPlaying) {
                driftPlaying = true; ch2AutoResync();
                if (!seq.running) {
                  seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync(); gStepIdx = 0;
                  seq.cur = seq.len - 1; gPatPos = 0;
                  seq.lastUs = micros();
                  syncPulse = 0;
                  if (chainActive) chainTickCount = 0;  // resync chain to the restarted loop
                }
              } else {
                driftPlaying = false;
                // Stopping DRIFT only — ACID's own play state (acidPlaying)
                // is untouched, and if it's playing it stays audible; the
                // shared clock keeps ticking if acid or drums still want it.
                if (!acidPlaying && !bmPlaying && !kyLoopWantsClock()) {
                  seq.running = false;
                }
              }
              ui.dirty=true; ui.barDirty=true; ui.infoDirty=true;
            } else {
              // Short press — toggle acid PLAY/STOP. Only reached when
              // ch2SynthMode is false (acid is the current edit focus) —
              // see the branch above for DRIFT's equivalent. Acid and
              // DRIFT can be simultaneously playing and audible; this only
              // ever touches acid's own flag.
              // Fully independent of drums: starting or stopping acid never
              // starts or stops drums (mirrored logic in BeatMachine2.ino),
              // and leaves DRIFT's own play state untouched too.
              if (!acidPlaying) {
                acidPlaying = true;
                // Ensure the shared clock is ticking.
                if (!seq.running) {
                  seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync(); gStepIdx = 0;
                  seq.cur = seq.len - 1; gPatPos = 0;
                  seq.lastUs = micros();
                  syncPulse = 0;
                  if (chainActive) chainTickCount = 0;  // resync chain to the restarted loop
                }
              } else {
                acidPlaying = false;
                // Stopping acid only — drums and DRIFT's own play state
                // are untouched and keep driving the shared clock (and, for
                // DRIFT, keep sounding) if either still wants it.
                if (!bmPlaying && !driftPlaying && !kyLoopWantsClock()) {
                  seq.running = false;
                }
                // DRIFT's FOLLOW-family pitch modes (INV/RNDH/FOLW, see
                // triggerCh2Pulse) mirror gLastCh1Note — the last note ch1
                // actually fired. That's set exclusively in triggerNote(),
                // which stops getting called the instant acid is stopped
                // (advanceStep() gates the whole note-firing block on
                // acidPlaying). Left alone, gLastCh1Note stays pinned at
                // whatever ch1's last note was, so every DRIFT trigger from
                // here on reuses that one frozen pitch — monotone, no note
                // movement, exactly the reported symptom, and only when
                // ch1 had been playing and got stopped (DRIFT alone, never
                // having had a source note, correctly falls back to its
                // own per-step computed pitch — see the >=0 check in
                // triggerCh2Pulse). Resetting it to -1 here restores that
                // same per-step fallback the moment acid goes silent.
                gLastCh1Note = -1;
              }
              bmAcidWasRunning = acidPlaying;
              ui.dirty=true; ui.barDirty=true; ui.infoDirty=true;
            }
          }
          pChord[i] = false;
        }
        else if (fxAssignMode) {
          if (i == PAD_FUNC_A || i == PAD_FUNC_B) doFXAssign(i);
          pCycle[i]=0; pNoteEdit[i]=false; pLastPotStep[i]=255; pStepEdit[i]=0; pHoldArmed[i]=false;
        }
        else if (ch2EditMode && !funcMode) {
          // Release during CH2 edit: pads 1-6 and 11-14 toggled on press
          // already — just clear tracking state for those. Pads 7/8
          // (PAD_FUNC_A/B), 9/10 (BM_SW_A/B), and 15/16 (MIX_PAD_A/B) are
          // the exception: they're all chord pads, deferred from press,
          // so a release that reaches THIS branch (i.e. pChord[] didn't
          // consume it — no chord formed) is a genuine single tap and
          // toggles the step here. This is what makes steps 7, 8, 9, 10,
          // 15, and 16 programmable at all despite also doubling as
          // chord pads.
          if (i == BM_SW_A || i == BM_SW_B || i == PAD_FUNC_A || i == PAD_FUNC_B ||
              i == MIX_PAD_A || i == MIX_PAD_B || i == PAD_PLAY_A || i == PAD_PLAY_B ||
              (i >= SYNTH_PAD_A && i <= CHAIN_PAD_B)) {
            // Chord pads: normal defer-to-release toggle.
            ch2Steps[i] = !ch2Steps[i];
            if (!ch2Steps[i]) ch2StepNote[i] = CH2_STEP_NONE;  // clear recorded pitch on OFF
            if (ch2EvolSel) ch2EvoResetCadence();   // hand-editing the grid resets EVOLVE
            ui.dirty=true; ui.editDirty=true; ui.editStep=i;
          }
          pCycle[i]=0; pNoteEdit[i]=false; pLastPotStep[i]=255; pStepEdit[i]=0; pHoldArmed[i]=false;
        }
        else if (chainMode) {
          // Release during chain-build: the append itself already happened
          // on press (see the CHAIN_PAD-adjacent press-chain branch above).
          // Just clear press-tracking state so a later exit from chainMode
          // doesn't leave stale long-press/note-edit state behind for pads
          // 3-6 (or any other pad) that were tapped while building.
          pCycle[i]=0; pNoteEdit[i]=false; pLastPotStep[i]=255; pStepEdit[i]=0; pHoldArmed[i]=false;
        }
        else if (funcMode) {
          if (ch2EditMode && i == 15) {
            // Pad 16 (REC) release, deferred from press. TOGGLE model:
            //   not on REC page  → short tap selects it
            //   on REC page      → short tap = start/stop recording
            //                      long press = clear all lanes
            bool longPress = (millis() - pDown[i]) >= LG;
            if (ch2FuncSel != 7) {
              if (!longPress) doFuncSelect(i);          // select REC page
            } else if (longPress) {
              bool had = ch2AutoRec != 0;               // clear
              ch2AutoClear(); ch2Recording = false;
              gCh2RecClrFlashMs = had ? millis() : 0;
              ui.dirty = true; ui.valDirty = true;
            } else {
              ch2Recording = !ch2Recording;             // start/stop
              if (!ch2Recording) ch2TakeFinishAll();    // keep what was captured
              ui.dirty = true; ui.valDirty = true;
            }
          }
          else if (i == PAD_FUNC_A || i == PAD_FUNC_B ||
              i == PAD_PLAY_A || i == PAD_PLAY_B) {
            if (funcSel == FUNC_PLEN) {
              seq.len = PLEN_MAP[i]; gPlenPotReArm = true;
              if (seq.cur >= seq.len) seq.cur = 0;
              ui.dirty=true; ui.valDirty=true; ui.infoDirty=true;
            } else if (funcSel != FUNC_NONE || (ch2EditMode && ch2FuncSel <= 7)) {
              // The ch2 clause is required: funcSel deliberately stays
              // FUNC_NONE for the whole ch2 FUNC session (so ch1's PLEN/
              // TEMPO special cases can't misfire), but that also silently
              // gated THIS release-path apply — pads 1/2/7/8 are the PLAY/
              // FUNC chord pads, deferred from press to release, so they
              // were dead for ch2 values while pads 3-6 worked from the
              // press path. doFuncApply() routes to ch2FuncApply() itself.
              doFuncApply(i);
            }
          }
          pCycle[i]=0; pNoteEdit[i]=false; pLastPotStep[i]=255; pStepEdit[i]=0; pHoldArmed[i]=false;
        }
        else if (walksMode && !funcMode && (i == PAD_FUNC_A || i == PAD_FUNC_B)) {
          // Pads 7/8 release without a FUNC chord having formed — treat as
          // a normal walks pattern-select tap (pad 7=SPASTK, pad 8=PACIFC)
          undoCapture(); loadWalk(i); undoMark();
        }
        else {
          doPadRelease(i);
        }
      }
    }

    // ── LONG-PRESS POLLS ─────────────────────────────────────────────

    // Save/load: pads 3-6 (indices 2-5) while BOTH FUNC pads (7+8) are physically held.
    // Save = hold pad 3-6 for SAVE_HOLD_MS. Load = short tap.
    // saveSlotPending is latched on first press so releasing a FUNC pad mid-hold
    // doesn't abort a save already in progress.
    if (!mixEditMode && (i==2||i==3||i==4||i==5) && pState[i] &&
        pState[PAD_FUNC_A] && pState[PAD_FUNC_B]) {
      uint8_t slot = i - 2;
      pChord[i] = true;
      if (!pLong[i]) {
        if (saveSlotPending != slot) {
          saveSlotPending           = slot;
          saveSlotDownMs            = pDown[i];
          ui.slotOverlaySlot        = slot;
          ui.slotProgressShow       = true;
          ui.slotOverlay            = false;
          ui.slotProgress           = 254;  // force prevPct mismatch so first draw fires
        }
        // Update progress bar
        uint32_t held = now - saveSlotDownMs;
        ui.slotProgress = (uint8_t)min((long)100, (long)held * 100 / SAVE_HOLD_MS);

        if (held >= (uint32_t)SAVE_HOLD_MS) {
          pLong[i]                  = true;
          saveSlotPending           = 255;
          ui.slotProgressShow       = false;
          saveAllToSlot(slot);
          ui.slotOverlay            = true;
          ui.slotOverlaySave        = true;
          ui.slotOverlayEmpty       = false;
          ui.slotOverlaySlot        = slot;
          ui.slotOverlayMs          = now;
          ui.infoDirty              = true;
        }
      }
    }
    if ((i==2||i==3||i==4||i==5) && !pState[i] &&
        saveSlotPending == (uint8_t)(i-2)) {
      ui.slotProgressShow = false;
      if (!pLong[i]) {
        uint8_t slot = i - 2;
        if (comboSlotHasData(slot)) {
          loadAllFromSlot(slot);
          ui.slotOverlay      = true;
          ui.slotOverlaySave  = false;
          ui.slotOverlayEmpty = false;
          ui.slotOverlaySlot  = slot;
          ui.slotOverlayMs    = now;
        } else {
          ui.slotOverlay      = true;
          ui.slotOverlaySave  = false;
          ui.slotOverlayEmpty = true;
          ui.slotOverlaySlot  = slot;
          ui.slotOverlayMs    = now;
        }
        ui.infoDirty = true;
      }
      saveSlotPending = 255;
    }

    // Clear all saved ACID slots: hold pads 3+4+5+6 (indices 2-5) simultaneously
    // for 1 second, while in acid mode. Only wipes acid patches — drum patches
    // saved in the same slot numbers are untouched. (Drum mode has its own
    // equivalent clear-all in BeatMachine2.ino that only wipes drum slots.)
    // Dec 2026: 4 s hold from the LAST of the four pads (was 1 s from pad 3),
    // never while 7+8 are held (that is the save/load chord). Warning +
    // countdown from 1 s: see gClearPrompt.
    if (!mixEditMode && i==2 && pState[2] && pState[3] && pState[4] && pState[5] &&
        !(pState[PAD_FUNC_A] && pState[PAD_FUNC_B]) && !pLong[2] &&
        (now - max(max(pDown[2], pDown[3]), max(pDown[4], pDown[5]))) >= SLOT_CLEAR_HOLD_MS) {
      pLong[2] = true;
      uint8_t invalid = 0x00;
      for (uint8_t s = 0; s < NUM_SLOTS; s++) {
        EEPROM.put(SLOT_ADDR(s), invalid);   // RAM-backed buffer only — cheap on core0
        slotHasData[s] = false;
      }
      saveCommit = true; gSaveReqMs = millis();   // actual flash write deferred to core1 (loop1)
      lastLoadedSlot= -1;
      // Flash "ACID SLOTS CLEARED" via the same overlay path save/load use —
      // drawSlotDots()/tft.* must never run on core0 (Mozzi's control path);
      // loop1() on core1 renders this the next time it services slotOverlay.
      ui.slotOverlay        = true;
      ui.slotOverlayCleared = true;
      ui.slotOverlayMs      = now;
      ui.valDirty = true;
    }

    // FX mode: long-press pad 1 = clear all step effects
    if (fxAssignMode && i==0 && pState[i] && !pLong[i] && (now-pDown[i])>LG) {
      pLong[i] = true;
      for (uint8_t s=0; s<NUM_STEPS; s++) seq.steps[s].effect = 0;
      fxAssignHasFx = false;
      ui.dirty=true; ui.fullDirty=true;
    }

    // Normal long-press → accent/glide cycle
    // Skip if the CUT pot has moved at all since the press began — any pot
    // movement signals intent to edit the note, not toggle accent/glide,
    // even if it hasn't reached the 2-step threshold that formally engages
    // pNoteEdit yet.
    // Also skip while pads 3+4+5+6 are all simultaneously held — that's the
    // clear-all-slots combo, which needs pLong[2] to stay false until its own
    // 1-second threshold fires below. Without this exclusion, this 500ms
    // handler claims pad 3 first and permanently blocks clear-all from ever
    // triggering.
    bool clearAllChordHeld = pState[2] && pState[3] && pState[4] && pState[5];
    if (!pChord[i] &&
        !funcMode && !fxAssignMode && !chainMode && !ch2EditMode && !clearAllChordHeld &&
        pState[i] && !pLong[i] && !pNoteEdit[i] && !pStepEdit[i] && (now-pDown[i])>LG &&
        noteEditPotStep == pLastPotStep[i]) {
      // Arm only — accent toggles on RELEASE if no pot gets turned (see
      // doPadRelease). pLong stops the release from toggling the step off.
      pLong[i] = true;
      if (i < NUM_STEPS) { pHoldArmed[i] = true; ui.editStep = i; ui.dirty = true; ui.editDirty = true; }
    }

    // Note-edit via CUT pot (normal mode only)
    if (!pChord[i] &&
        !funcMode && !fxAssignMode && !chainMode && !ch2EditMode &&
        pState[i] && (now-pDown[i])>200 && i<NUM_STEPS) {
      if (!pNoteEdit[i] && abs((int)noteEditPotStep - (int)pLastPotStep[i]) >= 2)
        pNoteEdit[i] = true;
      if (pNoteEdit[i] && noteEditPotStep != pLastPotStep[i]) {
        seq.steps[i].note  = noteEditPotStep;
        seq.origNote[i]    = noteEditPotStep;
        // Store key=C equivalent in rootNote so key changes work correctly after editing
        int keyDelta = (int)seq.key; if (keyDelta > 6) keyDelta -= 12;
        seq.rootNote[i]    = (uint8_t)constrain((int)noteEditPotStep - keyDelta, 0, 59);
        pLastPotStep[i]    = noteEditPotStep;
        ui.editStep = i;
        ui.dirty=true; ui.editDirty=true;
      }

      // Hold + RES = slide OUT of this step.  Lowest ~15% of travel = OFF,
      // the rest splits into 303 / MED / LNG / STP.
      // Hold + DCY = bar condition. CW (top quarter) = ALL, then NOT4 / 1:2 / 4:4
      // — turning down = the step plays less often.
      // Each engages only after real travel from where the pot was when the
      // pad went down, so holding a step for accent can't nudge either.
      // -2000 = "this lane is engaged for the rest of this hold".
      if (pResSnap[i] != -2000 && abs(liveRes - pResSnap[i]) > STEP_EDIT_DELTA) { pResSnap[i] = -2000; pStepEdit[i] = 1; }
      if (pDcySnap[i] != -2000 && abs(liveDcy - pDcySnap[i]) > STEP_EDIT_DELTA) { pDcySnap[i] = -2000; pStepEdit[i] = 2; }
      Step& es = seq.steps[i];
      bool changed = false;
      if (pResSnap[i] == -2000) {          // slide lane engaged (stays engaged for this hold)
        bool    gl  = liveRes >= 160;
        uint8_t len = gl ? (uint8_t)min(3, (int)((liveRes - 160) * 4 / 864)) : es.slideLen;
        if (gl != es.glide || len != es.slideLen) { es.glide = gl; es.slideLen = len; changed = true; pStepEdit[i] = 1; }
      }
      if (pDcySnap[i] == -2000) {          // condition lane engaged
        uint8_t ch = (liveDcy >= 768) ? 0 : (liveDcy >= 512) ? 1 : (liveDcy >= 256) ? 2 : 3;
        if (ch != es.cond) { es.cond = ch; changed = true; pStepEdit[i] = 2; }
      }
      if (pStepEdit[i] && (changed || !pLong[i])) {
        pLong[i] = true;                   // an edit is never also a step on/off toggle
        ui.editStep = i; ui.dirty = true; ui.editDirty = true;
      }
    }
  }

  // Step-hold lock for the acid pots (applied next pass in the ownership
  // block): any single step pad held past the note-edit delay in plain acid
  // mode. Short taps never lock, so tapping steps while riding a knob with
  // the other hand is unaffected.
  {
    bool lk = false;
    if (!funcMode && !fxAssignMode && !chainMode && !ch2EditMode && !mixEditMode) {
      for (uint8_t k = 0; k < NUM_STEPS; k++)
        if (pState[k] && !pChord[k] && (now - pDown[k]) > 200) { lk = true; break; }
    }
    gStepHoldLock = lk;
  }

  // CH2 live gestures — must run after the pad scan so pState[] is current
  // this pass, and unconditionally (not inside the pad loop) so releasing
  // the last held key still drops the transpose.
  ch2PollLiveGestures();

  // Retrigger/Stutter FX and sync servicing — shared with the drum-screen
  // path above so they behave identically on every screen.
  acidTimedFx();
  ch2AutoSmooth();
  syncTick();
}

// =====================================================================
// MOZZI updateAudio() — 16384Hz
// =====================================================================
// Placed in RAM (not flash) — on RP2040, core 1's heavy SPI/XIP traffic during
// drawMain() can otherwise contend with core 0's flash (XIP) fetches for this
// audio-critical function, causing core 0 to occasionally miss its sample
// deadline -> an audible click/pop in the GP15 output during long redraws.
// This affects the combined mix (both GP2 drums+DRIFT and GP15 acid share
// one output jack via the PCB's mix pot), so it can sound like a "drum
// jump" even though the drum trigger timing itself (measured via Serial)
// is perfect.

// Runs the acid synth engine for one sample and returns rawOut (uint8_t,
// 0-255, 128-centered) — exactly what the original single-voice acid path
// computed before handing it to MonoOutput::from8Bit(). Factored out on
// general principle (updateAudio() reads more clearly as "gate, then
// render"); there's currently only the one call site since DRIFT no
// longer shares this output.
// RAM-resident explicitly: it's only in RAM if GCC chooses to inline it
// into updateAudio(); a non-inlined copy would sit in flash and stall on XIP
// while core 1 is busy with SPI. (Its tables are already __not_in_flash.)
static inline uint8_t __not_in_flash_func(computeAcidSample)() {
  // Fractional phase with per-sample slide ramp (see SLIDE ENGINE). Outside
  // a slide the ramp is 0 and aFreqQ8 == gFreq<<8, i.e. exactly cnt += gFreq.
  if (gFreqQ8Ramp) {
    int32_t fq = aFreqQ8 + gFreqQ8Ramp;
    if ((gFreqQ8Ramp > 0) ? (fq >= gFreqQ8End) : (fq <= gFreqQ8End)) { fq = gFreqQ8End; gFreqQ8Ramp = 0; }
    aFreqQ8 = fq;
  }
  const uint32_t inc = (uint32_t)aFreqQ8 >> 8;   // phase step this sample (PolyBLEP width)
  const uint32_t inv = gBlepInv;
  {
    const uint16_t prev = cnt;
    uint32_t acc = (uint32_t)cntFrac + (uint32_t)aFreqQ8;
    cnt     += (uint16_t)(acc >> 8);
    cntFrac  = (uint8_t)acc;
    if (cnt < prev) { subFlip ^= 1; syncCnt = 0; syncFrac = 0; }   // carrier wrapped (SYNC: slave restarts)
  }
  int16_t o = 0;
  uint8_t rawOut = 128;

  int16_t effCut = constrain((int16_t)gCutoff + gEnvCutoff + gAccSweep, 0, 255);
  int16_t effRes = constrain((int16_t)gResonance + gEnvRes, -512, 511);

  switch (gSound) {
    case 0:  // SAW + LPF
      o = acidSaw(cnt, inc, inv);
      goto lpf;
    case 1: {  // SYNC + LPF (Dec 2026, replaces SQR) — hard-sync: a slave saw
      // runs 1.5x..~4.5x faster and restarts every carrier cycle. The 303
      // envelope sweeps the ratio, so each note starts bright and "talking"
      // and falls back as it decays. Accents sweep further.
      const uint32_t rQ8 = 384u + (uint32_t)gEnvCutoff * 3u;            // 1.5x .. 4.5x
      const uint32_t si  = ((aFreqQ8 >> 4) * rQ8) >> 4;                 // slave step, Q8 (no overflow)
      uint32_t as = (uint32_t)syncFrac + si; syncCnt += (uint16_t)(as >> 8); syncFrac = (uint8_t)as;
      o = (int16_t)((((int32_t)(syncCnt >> 8) - 128) * 7) >> 3);
      goto lpf;
    }
    case 2: {  // SUPERSAW + LPF — three saws, centre one exact, the others +/-9 cents
      const int32_t dq = (aFreqQ8 * 85) >> 14;          // 2^(9/1200)-1 = 0.0052 ~ 85/16384
      uint32_t a2 = (uint32_t)cnt2Frac + (uint32_t)(aFreqQ8 + dq); cnt2 += (uint16_t)(a2 >> 8); cnt2Frac = (uint8_t)a2;
      uint32_t a3 = (uint32_t)cnt3Frac + (uint32_t)(aFreqQ8 - dq); cnt3 += (uint16_t)(a3 >> 8); cnt3Frac = (uint8_t)a3;
      const int32_t s1 = acidSaw(cnt, inc, inv);
      const int32_t s2 = acidSaw(cnt2, (uint32_t)(aFreqQ8 + dq) >> 8, inv);   // +/-0.5% width error: inaudible
      const int32_t s3 = acidSaw(cnt3, (uint32_t)(aFreqQ8 - dq) >> 8, inv);
      o = (int16_t)(((2 * s1 + s2 + s3) * 3) >> 3);   // x1.5: the detuned saws partly cancel, this matches SAW's level
      if (o > 127) o = 127; else if (o < -128) o = -128;
      goto lpf;
    }
    case 3:  // NOISE + LPF
      o = (int16_t)noisetable[(cnt >> 10) & 63] - 128;
      lpf: {
#if ACID_LPF_HP
        // HIGHER-PRECISION dual-2-pole: Q8 int32 states + musical soft-clip out.
        // RES is the FRONT-PANEL pot (gAcidResCoeffQ8, full travel) plus the accent
        // resonance envelope, as a direct Q8 coefficient — no gResDiv/effRes divide.
        // Both the coefficient (RES_MAX) and cutoff (CUT_MAX) are capped so neither a
        // hard resonance setting nor the deep envelope can push the peak up to where
        // the soft-clip aliases into a squeak. Overflow-safe: worst product ~70M < int32.
        int16_t ceilH = gHpCutMax + gAccSweep
                      + (gAccentActive ? (int16_t)((gEnvCutoff * ACC_LIFT_Q8[gAccentLvl % 3]) >> 8) : (int16_t)0);
        if (ceilH > ACID_HP_ACC_CEIL) ceilH = ACID_HP_ACC_CEIL;    // accents open past TONE (see ACC_LIFT_Q8)
        int16_t ecH = effCut > ceilH ? ceilH : effCut;
        int32_t coeffH = gAcidResCoeffQ8 + (gEnvRes >> 2);    // pot + accent envelope
        if (coeffH > ACID_HP_RES_MAX) coeffH = ACID_HP_RES_MAX;
        int32_t inH = (((int32_t)o * gResTrim) / 127) << 8;   // Q8, body-trimmed
        if (gAcidDriveOn) inH = (inH * ACID_DRIVE_IN) >> 8;    // MODE pad 8: overdrive the filter
        int32_t hd1 = inH - HA1;
        HB1 += (hd1 * ecH) >> 8;
        HA1 += HB1 + ((hd1 * coeffH) >> 8);
        if (HA1 >  ACID_LPF_QLIM) HA1 =  ACID_LPF_QLIM; else if (HA1 < -ACID_LPF_QLIM) HA1 = -ACID_LPF_QLIM;
        if (HB1 >  ACID_LPF_QLIM) HB1 =  ACID_LPF_QLIM; else if (HB1 < -ACID_LPF_QLIM) HB1 = -ACID_LPF_QLIM;
        int32_t hd2 = HA1 - HA2;
        HB2 += (hd2 * ecH) >> 8;
        HA2 += HB2 + ((hd2 * coeffH) >> 8);
        if (HA2 >  ACID_LPF_QLIM) HA2 =  ACID_LPF_QLIM; else if (HA2 < -ACID_LPF_QLIM) HA2 = -ACID_LPF_QLIM;
        if (HB2 >  ACID_LPF_QLIM) HB2 =  ACID_LPF_QLIM; else if (HB2 < -ACID_LPF_QLIM) HB2 = -ACID_LPF_QLIM;
        int32_t mixedH = (HA1 * (255 - gSlopeBlend) + HA2 * gSlopeBlend) >> 8;  // slope blend
        // HARD clip (scream flavour C): the loud resonant peak clips abruptly at
        // +/-127, and that harsh clipping IS the 303 scream. Below the peak it's
        // linear, so low/mid resonance is unchanged; only a cranked peak bites.
        int32_t sH = mixedH >> 8;
        if (sH > 127) sH = 127; else if (sH < -127) sH = -127;
        rawOut = acidOutEnv(sH);
#elif ACID_LPF_4POLE
        // 303-style 24 dB/oct filter = TWO of the original 2-pole SVF stages
        // cascaded (stage 1 -> stage 2). Same effCut (0-255) / effRes
        // (-512..511) interface as the old filter, so envelope, accent and
        // displays are unchanged. This replaced an int32 4-pole ladder that
        // simply would not resonate in this 8-bit fixed-point env: force-maxed,
        // the ladder only reached ~1/4 the amplitude the 2-pole rails to, so
        // it stayed flat on hardware no matter how the feedback was tuned. The
        // 2-pole topology DOES rail/resonate here (it's the filter that already
        // squelched), so cascading two gives the steeper slope + a bigger
        // resonant peak while still translating to the box. Sim-verified stable
        // to RESDIV 96 even at the effRes=511 extreme (output stays in range,
        // no runaway).
        //   Resonance is now runtime-tunable via SETTINGS mode: gResDiv is the
        //   per-stage resonance divisor (LOWER = more squelch), and gResCap is
        //   the ceiling that stops the cascade self-oscillating into a harsh
        //   ~8kHz squeal (a fixed-point SVF instability at high Q + high
        //   cutoff). gResCap auto-tracks gResDiv at x1.4 (recomputeResCap), so
        //   the coefficient ceiling stays ~1.4 for ANY resonance setting and
        //   the squeal band is never reachable — the wide-range sounds (8 PWM /
        //   9 SUBSQ) that used to squeal past 3/4 RES are held musical, and
        //   sounds 0-3 (which top out ~effRes 120) are unaffected.
        int16_t fRes = effRes;
        if (fRes > gResCap) fRes = gResCap;   // stop 8/9 squealing (ceiling tracks gResDiv)
        // stage 1
        int16_t d1 = o - filtA;
        filtB += d1 * effCut / 256;
        filtA += filtB + d1 * fRes / gResDiv;
        filtA = constrain(filtA, -128, 127);
        filtB = constrain(filtB, -128, 127);
        // stage 2 (fed by stage 1) — this is what makes it 24 dB/oct
        int16_t d2 = filtA - filtA2;
        filtB2 += d2 * effCut / 256;
        filtA2 += filtB2 + d2 * fRes / gResDiv;
        filtA2 = constrain(filtA2, -128, 127);
        filtB2 = constrain(filtB2, -128, 127);
        int16_t _o = filtA2 - gVolSub + 128;
        rawOut = (uint8_t)constrain(_o, 0, 255);
#else
        int16_t dist = o - filtA;
        filtB += dist * effCut / 256;
        filtA += filtB + dist * effRes / 256;
        filtA = constrain(filtA, -128, 127);
        filtB = constrain(filtB, -128, 127);
        int16_t _o = filtA - gVolSub + 128;
        rawOut = (uint8_t)constrain(_o, 0, 255);
#endif
      } break;

    case 4:  // CSAW + COMB
      o = acidSaw(cnt, inc, inv);
      goto comb;
    case 7:  // NOISE + COMB
      o = (int16_t)noisetable[(cnt >> 10) & 63] - 128;
      goto comb;
    case 5: {  // FM + LPF (Dec 2026, replaces CSQR) — 2-operator FM, modulator
      // an octave up (ratio 2:1). The 303 envelope sets the FM depth: each
      // note starts as a bright, growling metallic tone and settles to a round
      // one as it decays.
      const int32_t mod = (int32_t)sinetable[(uint8_t)(cnt >> 7)] - 128;     // 2x the carrier phase
      const int32_t idx = 40 + (int32_t)gEnvCutoff;                         // FM depth
      const uint8_t ph  = (uint8_t)((cnt >> 8) + ((mod * idx) >> 6));
      o = (int16_t)sinetable[ph] - 128;
      goto lpf;
    }
    case 6: {  // CZ + LPF (Dec 2026, replaces CSIN) — Casio CZ-style phase
      // distortion "resonance" wave: a cosine at R x the note's frequency,
      // restarted every cycle and faded out by a falling saw window. R moves
      // like a resonant filter sweep, so it "talks" without the filter: CUT
      // sets R, the 303 envelope pushes it up at each note. Capped per note so
      // the resonance stays below ~3 kHz (no whistle on high notes). The filter's
      // RES is softer on CZ (x0.6): CZ is resonant already, and full RES on
      // top of it was harsh.
      int32_t r = gCzRQ8 + (int32_t)gEnvCutoff * 6;
      if (r > gCzCapQ8) r = gCzCapQ8;
      const uint32_t rp  = ((uint32_t)cnt * (uint32_t)r) >> 8;            // resonance phase (cnt units)
      const int32_t  cs  = (int32_t)sinetable[(uint8_t)((rp >> 8) + 64)] - 128;   // cosine: starts at its peak
      const int32_t  win = 255 - (int32_t)(cnt >> 8);                     // saw window 255 -> 0
      o = (int16_t)((cs * win) >> 8);
      goto lpf;
    }
      comb: {
        // Feedback comb, v2. The delay line now holds the SIGNED, pre-envelope
        // signal: it used to store the final 0-255 output, so every pass fed
        // back a DC offset (and the amp envelope) and, with a coefficient that
        // reached ~1.4, the output sat pinned at the floor 56-76% of the time
        // and half the RES pot did nothing. Delay = CUT (as before; the decay
        // still shortens it, so the ring rises as the note dies), feedback =
        // RES over its full travel, saturated in the loop so a hard-ringing
        // comb grits up rather than blowing up.
        uint8_t D = (uint8_t)gCutoff; if (D == 0) D = 1;
        const int32_t fb = gCombFbQ8;
        int32_t y = (((int32_t)o * (256 - (fb >> 1))) >> 8) + (((int32_t)combBuf[(uint8_t)(combPtr - D)] * fb) >> 8);
        y = acidSoftClip(y);
        combBuf[combPtr++] = (int8_t)y;
        rawOut = acidOutEnv(y);
      } break;

    case 8: {  // PWM + LPF — pulse wave (variable duty cycle via phaseSw), filtered like SQR
      // High once (cnt>>8) > phaseSw: rising edge at d, falling edge at the wrap.
      const uint16_t d = (uint16_t)(((uint16_t)phaseSw + 1) << 8);
      o = ((cnt >> 8) > phaseSw) ? 100 : -100;
      if (phaseSw < 255)
        o += (int16_t)(((100 * acidBlep((uint16_t)(cnt - d), inc, inv)) >> 15) - ((100 * acidBlep(cnt, inc, inv)) >> 15));
      goto lpf;
    }
    case 9: {  // Sub Square + LPF — main square layered with sub-octave square
      // The sub is the carrier's own phase with one more bit (subFlip), so it
      // is EXACTLY an octave down and starts in phase on every note. It used to
      // be a separate counter stepped by aFreqQ8>>9 — truncated, so it ran up
      // to 13 cents flat on half the notes and drifted against the carrier.
      int16_t carrier = acidSqr(cnt, inc, inv);
      int16_t sub     = acidSqr((uint16_t)((cnt >> 1) | (subFlip ? 0x8000 : 0)), inc >> 1, inv << 1);
      // Crossfade: mix=0 -> all carrier, mix=1023 -> all sub
      o = (int16_t)(((int32_t)carrier * (1023 - (int32_t)subMix) + (int32_t)sub * subMix) >> 10);
      goto lpf;
    }
    case 10: {  // Waveshape
      uint8_t sineIdx = (uint8_t)(((uint32_t)(cnt>>9) * (uint16_t)constrain(gResonance, 0, 1023)) >> 8);
      int16_t s = (int16_t)sinetable[sineIdx] - 128;
      filtA = (gCutoff < 256)
              ? ((s >= 0) ? s + gCutoff : s - gCutoff)
              : ((s >= 0) ? 127 - s + (511 - gCutoff) : -s - (511 - gCutoff));
      filtA = constrain(filtA, -128, 127);
      rawOut = acidOutEnv(filtA);
      break;
    }
    default: rawOut = 128; break;
  }

  // Post-processing effects (slots 6/7 are now pitch-modifier steps, handled at note trigger)
  switch (gEffect) {
    case 8:   // Legacy compressor (unreachable from UI)
      rawOut = compressortable[rawOut];
      break;
    case 9:   // Legacy overdrive (unreachable from UI)
      // overdrivetable removed — fall through to no-op
      break;
    case 10:  // Legacy sine modulate (unreachable from UI)
      rawOut = sinetable[rawOut];
      break;
    case 11:  // Legacy bit crush (unreachable from UI)
      rawOut &= 0xC0;
      break;
  }

  return rawOut;
}

AudioOutput __not_in_flash_func(updateAudio)() {
  // GP15 is ACID ONLY in normal operation. DRIFT lives on GP2
  // (bmFillDrumBufferTo() in BeatMachine2.ino, summed with drums there) — see the DRIFT OUTPUT
  // comment near ch2SynthMode's declaration for why: there's a physical
  // mix pot on the PCB that blends GP15 and GP2 at the shared audio node
  // in hardware, and that's the actual intended acid/DRIFT balance
  // control — continuously variable, not a fixed software ratio. Digitally
  // summing DRIFT into this function (an earlier attempt) put both engines
  // on the same output and left the pot with nothing left to blend.
#if BENCH_AUDIO_HEADROOM
  uint32_t __benchT0;
  benchAudioEnter(__benchT0);
#endif
  if (gAcidTrigCnt && --gAcidTrigCnt == 0) acidApplyTrig();   // swung acid note, on its exact sample

  if (!seq.running) {
#if BENCH_AUDIO_HEADROOM
    benchAudioExit(__benchT0);
#endif
    return MonoOutput::from8Bit(128);
  }

  // ACID (GP15). Deviation from silence in the 8-bit domain (±127).
  // 6.4 acid DRIVE + VOLUME. Mozzi 2 on the RP2040 runs PWM at 16 bits
  // (PWMAudio) and from8Bit() expects a ZERO-CENTRED value, but this path
  // has always sent 128 + d (0-255). So 128..255 wrap: the pin plays the
  // byte as SIGNED. With the old ACID level turned down, d shrank toward 0,
  // 128 + d hovered on the wrap point and the pin swung full scale on every
  // zero crossing: a loud, square, driven acid. That sound is kept, on
  // purpose, as DRIVE (A.DRV, pad 6 on the MIX page = mixAcidLevel, the same
  // maths and the same saved value as the old bar). Then the REAL volume
  // (pad 2 = mixAcidVol) scales what the pin plays around its true centre,
  // so it really gets quieter. Volume full = byte-identical to 6.3 / the
  // first 6.4 test at the same old bar setting.
  int32_t dev = 0, devSync = 0;
  if (acidPlaying) {
    int32_t d = (int32_t)computeAcidSample() - 128;             // deviation from 128
    if (gAcidDriveQ8 < 256) d = (d * (int32_t)gAcidDriveQ8) >> 8;   // DRIVE (old bar maths)
    int32_t e = (int8_t)(uint8_t)constrain(128 + d, (int32_t)0, (int32_t)255);   // what the pin plays
    if (mixAcidGainQ8 < 256) {                                  // VOLUME / mute
      e = (e * (int32_t)mixAcidGainQ8) >> 8;
      d = (d * (int32_t)mixAcidGainQ8) >> 8;
    }
    dev = e; devSync = d;
  }

  // NORMAL MODE: acid only, on the exact proven 8-bit path (byte-identical
  // to before DRIFT-in-sync existed). DRIFT plays on GP2, blended by the PCB
  // mix pot; nothing to do here.
  // V6 board: sync has its own pin (GP8), so GP2 always carries
  // DRIFT/KEYS/drums on core 1 and this is the ONLY path — the fold below
  // must never run there (it would render those engines on two cores).
  if (!(SYNC_SHARES_GP2 && syncMode)) {
#if BENCH_AUDIO_HEADROOM
    benchAudioExit(__benchT0);
#endif
    if (!acidPlaying) return MonoOutput::from8Bit(128);         // idle: as 6.3
    return MonoOutput::from8Bit((int16_t)dev);
  }

  // SYNC MODE, V5 BOARD ONLY: GP2 is the clock line, so DRIFT *and* drums
  // have no output pin.
  // Fold both onto GP15 with acid so all three are audible. SAFE cross-core: in
  // sync mode bmStartAudio() is skipped, so bmFillDrumBufferTo() early-returns
  // on !bmAlarmStarted and calls NEITHER ch2RenderSample() NOR
  // bmRenderDrumSample() — core 0 (this function) is their sole caller here, so
  // DRIFT's echo/verb statics and the drum voice/filter/envelope state can't be
  // driven from two cores. Drum triggers also run on core 0 (advanceStep from
  // updateControl), so trigger and render share a core in sync mode.
  //
  // Sum at 16-BIT (see the acid-path note above: from16Bit(s<<8)==from8Bit(s),
  // from16Bit centred at 0). DRIFT is ~int16 (±32600); drums come back already
  // peak-limited and MIX-EDIT-trimmed from bmRenderDrumSample(); acid is dev<<8.
  // Both engines run at AUDIO_RATE (16384Hz) so pitch/echo/decay match the GP2
  // path exactly. All rendered unconditionally (matching GP2) so tails decay
  // naturally after stop; new notes are gated upstream (driftPlaying / bmPlaying
  // in advanceStep). Normal mode blends these three in ANALOG across two pins
  // via the PCB mix pot; sync collapses them onto one pin, so balance with MIX
  // EDIT (per-engine trim already applied) — the bus limiter below catches
  // coincident peaks cleanly (same limiter as the GP2 bus) rather than
  // hard-wrapping.
  aqServiceSync();   // timing engine: apply events due now (sync mode renders on core 0)
  int32_t drift = ch2RenderSample();
  if (mixDriftGainQ8 != 256) drift = (drift * (int32_t)mixDriftGainQ8) >> 8;
  int32_t drums = bmRenderDrumSample();
  static uint32_t syncDrumLimG = 65536;                        // core-0-only: drums limited on their own
  drums = bmBusLimit(drums, syncDrumLimG);                     //   (so a kick can't duck acid/DRIFT/KEYS)
  int32_t keys  = kyRenderSample();                            // KEYS (Keys.ino)
  if (mixKeysGainQ8 != 256) keys = (keys * (int32_t)mixKeysGainQ8) >> 8;   // MIX page
  int32_t sfx   = sfxRenderSample();                           // SFX (SFX.ino)
  if (mixSfxGainQ8 != 256) sfx = (sfx * (int32_t)mixSfxGainQ8) >> 8;
  keys += sfx;
  int32_t sum = (devSync << 8) + drift + drums + keys;         // 16-bit domain, centred 0
  sum = busSoftClip(sum);                                      // memoryless — no pumping
#if BENCH_AUDIO_HEADROOM
  benchAudioExit(__benchT0);
#endif
  return MonoOutput::from16Bit((int16_t)sum);
}

// =====================================================================
// SETUP
// =====================================================================
void setup() {
  // QUIETER POWER (Dec 2026). On a standard Pico, GP23 is the onboard
  // switching regulator's PS pin. Low (the default) lets it drop into
  // power-save mode at light load, where it switches in irregular bursts —
  // a known source of constant hiss/whine on Pico audio builds, whatever PSU
  // feeds it. High forces fixed-frequency PWM mode: lower ripple, a few mA
  // more current. Skipped on a Pico W / Pico 2 W, where GP23 is the wireless
  // chip's power line instead.
#if !defined(ARDUINO_RASPBERRY_PI_PICO_W) && !defined(ARDUINO_RASPBERRY_PI_PICO_2W)
  pinMode(23, OUTPUT);
  digitalWrite(23, HIGH);
#endif
  Serial.begin(115200);  // kept for field debugging — USB CDC init is free
                         // and a serial port is invaluable when a build
                         // misbehaves; no runtime prints remain in normal
                         // operation
  for (uint8_t i = 0; i < 16; i++) {
    pinMode(PAD_PINS[i], INPUT_PULLUP);
    pLast[i] = LOW;
  }

  SPI.setTX(TFT_MOSI);
  SPI.setSCK(TFT_SCK);
  SPI.begin();
  tft.begin(24000000);
  tft.setRotation(3);
#ifdef PANEL_NEEDS_Y_MIRROR
  tft.sendCommand(ILI9341_MADCTL, (uint8_t[]){0x80}, 1);
#endif
  tft.fillScreen(C_BG);
  // TFT init moved up here (was originally after the boot mode detect
  // block below) so the SYNC MODE menu, when pad 14 is held, has a
  // screen to draw to. Nothing between here and where it used to sit
  // depended on TFT being uninitialized, so this is a pure reorder.

#if !BOARD_V6
  // ── BOOT MODE DETECT (V5 board only) ───────────────────────────────
  // Hold pad 14 (GP9) at power-on to bring up a SYNC MODE menu: press
  // pad 1 for SYNC IN, pad 2 for SYNC OUT. Direction is a firmware-only
  // choice, same jack, same physical SPDT switch position — hold pad 14
  // to match the switch being in SYNC position (either direction), leave
  // it alone for normal drum mode with the switch in DRUMS position.
  // In sync mode (either direction): GP2 is taken away from drum/DRIFT
  // audio for the whole session — a GPIO can't be a PWM audio output and
  // a clock line at the same time. In drum mode: GP2 is claimed by
  // PWMAudio DMA for drum (and DRIFT) audio output.
  delay(50);  // allow pullup to settle
  bool bootP14Held = (digitalRead(PAD_PINS[13]) == LOW);

  if (bootP14Held) {
    // SYNC MODE menu — block here until pad 1 (IN) or pad 2 (OUT) is
    // pressed. Runs before Mozzi's audio is started and before the main
    // loop, so a plain polling wait is safe; nothing else needs the CPU
    // yet, and this is the same "block in setup() for a boot-time pad
    // choice" idiom the old (now-removed) DRIFT routing menu used.
    tft.fillScreen(C_BG);
    tft.setTextSize(2);
    tft.setTextColor(C_CYN);
    tft.setCursor(52, 70);
    tft.print("SYNC MODE");
    tft.setTextSize(1);
    tft.setTextColor(C_WHT);
    tft.setCursor(40, 110);
    tft.print("PAD 1 = SYNC IN");
    tft.setCursor(40, 130);
    tft.print("PAD 2 = SYNC OUT");

    while (true) {
      if (digitalRead(PAD_PINS[PAD_PLAY_A]) == LOW) { syncMode = true; syncOutMode = false; break; }
      if (digitalRead(PAD_PINS[PAD_PLAY_B]) == LOW) { syncMode = true; syncOutMode = true;  break; }
      delay(10);
    }
    // Debounce: wait for whichever pad was pressed to release, so the same
    // press doesn't also register as a step-1/step-2 toggle once the main
    // pad scan starts up.
    while (digitalRead(PAD_PINS[PAD_PLAY_A]) == LOW || digitalRead(PAD_PINS[PAD_PLAY_B]) == LOW) delay(10);

    // Confirm the choice before moving on
    tft.fillScreen(C_BG);
    tft.setTextSize(2);
    tft.setTextColor(C_CYN);
    tft.setCursor(40, 100);
    tft.print(syncOutMode ? "SYNC OUT ACTIVE" : "SYNC IN ACTIVE");
    tft.setTextSize(1);
    tft.setTextColor(C_DGR);
    tft.setCursor(60, 130);
    tft.print(syncOutMode ? "clock output on GP2" : "external clock on GP2");
    delay(1200);
    tft.fillScreen(C_BG);
  } else {
    syncMode    = false;
    syncOutMode = false;
  }

  // NOTE: the pad-11-at-boot selection of channel 2 is GONE. DRIFT is
  // enabled at runtime by the SYNTH chord (hold 11+12; see
  // fireSynthChord()). ch2SynthMode always boots false, and DRIFT
  // lives on GP2 (see the DRIFT OUTPUT comment near ch2SynthMode's
  // declaration) — same output drums use, additively summed there.
  // GP2/PWMAudio is started EAGERLY here (non-sync) rather than lazily on
  // first entry to drum mode: DRIFT can now be reached first, via the
  // layer chord, without ever touching drums, and needs GP2 live from the
  // first sample just as much as drums do. doModeSwitch()'s own
  // `if (!syncMode && !bmAlarmStarted) bmStartAudio();` stays as a
  // no-op safety net for whichever path the code takes.
  if (!syncMode) bmStartAudio();

  if (syncMode && !syncOutMode) {
    // SYNC IN: configure GP2 as digital input for external sync clock.
    // INPUT_PULLDOWN assumes an active-high pulse source (idle low, pulses
    // high) — the common case for DIN-sync/trigger clock outputs. If your
    // sync source is open-drain or active-low instead, this needs to be
    // INPUT_PULLUP with the interrupt mode changed to FALLING below.
    pinMode(SYNC_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(SYNC_PIN), syncPulseISR, RISING);
    // Do NOT call bmStartAudio() — GP2 stays as input for the whole
    // session. This now makes BOTH drums AND DRIFT unavailable on this
    // boot, not just drums — DRIFT lives on GP2 too, and a GPIO pin can't
    // be a PWM audio output and a digital clock input at once. Acid alone
    // is what sync mode gets; that's a hardware constraint, not a software
    // choice.
  } else if (syncOutMode) {
    // SYNC OUT: GP2 is a plain digital output. The sequencer drives it HIGH
    // once per step (syncOutPulse(), from the sequencer-advance block) and
    // syncOutPoll() pulls it LOW after SYNC_OUT_PULSE_MS — a real digital gate,
    // matching every other synth in the ecosystem. Nothing is emitted until the
    // transport runs (no advanceStep = no gate; the line idles low). Same
    // GP2-is-exclusively-sync constraint as SYNC IN: drums and DRIFT are
    // unavailable this session, and bmStartAudio() is never called.
    pinMode(SYNC_PIN, OUTPUT);
    digitalWrite(SYNC_PIN, LOW);
  }
#else
  // V6 board: no boot menu. GP2 is always audio; the sync pin (GP8) is
  // set up from the saved SYNC setting by applySync(), after the settings
  // are loaded (see sessionLoad() below).
  syncMode = false; syncOutMode = false;
  bmStartAudio();
#endif

  // ── ANIMATED SPLASH ─────────────────────────────────────────────────
  {
    tft.fillScreen(C_BG);

    const uint16_t acidPal[6] = {
      0x07E0,   // acid green
      0xFFE0,   // yellow
      0xFC60,   // orange
      0x07FF,   // cyan
      0xF81F,   // magenta
      0xAFE5    // lime
    };
    const uint16_t letterCol[9] = {
      acidPal[0],  // A — green
      acidPal[1],  // C — yellow
      acidPal[2],  // I — orange
      acidPal[3],  // D — cyan
      0xFFFF,      // . — white
      acidPal[4],  // D — magenta
      acidPal[5],  // R — lime
      acidPal[2],  // I — orange
      acidPal[1],  // P — yellow
    };

    const int SW2 = 7;    // stroke width
    const int LH  = 52;   // letter height
    const int BL  = 148;  // baseline Y

    auto drawA = [&](int x, uint16_t col) {
      int ax = x + 17, ay = BL - LH;
      tft.fillTriangle(ax, ay, x,       BL, x+SW2,    BL, col);
      tft.fillTriangle(ax, ay, ax+SW2,  ay, x+SW2,    BL, col);
      tft.fillTriangle(ax, ay, x+34,    BL, x+34-SW2, BL, col);
      tft.fillTriangle(ax, ay, ax+SW2,  ay, x+34-SW2, BL, col);
    };
    auto drawC = [&](int x, uint16_t col) {
      tft.fillRect(x, BL-LH,  26, SW2, col);
      tft.fillRect(x, BL-SW2, 26, SW2, col);
      tft.fillRect(x, BL-LH, SW2, LH,  col);
    };
    auto drawI = [&](int x, uint16_t col) {
      tft.fillRect(x, BL-LH, SW2+1, LH, col);
    };
    auto drawD = [&](int x, uint16_t col) {
      tft.fillRect(x,        BL-LH,     SW2, LH,      col);
      tft.fillRect(x,        BL-LH,      26, SW2,     col);
      tft.fillRect(x,        BL-SW2,     26, SW2,     col);
      tft.fillRect(x+22,     BL-LH+7,  SW2,  LH-14,  col);
      tft.fillRect(x+22+SW2, BL-LH+15, SW2-2,LH-30,  col);
    };
    auto drawDot = [&](int x, int y, uint16_t col) {
      tft.fillCircle(x, y, SW2, col);
    };
    auto drawR = [&](int x, uint16_t col) {
      tft.fillRect(x,    BL-LH,          SW2, LH,        col);
      tft.fillRect(x,    BL-LH,           24, SW2,       col);
      tft.fillRect(x,    BL-LH/2-SW2/2,   24, SW2,       col);
      tft.fillRect(x+22, BL-LH+SW2,      SW2, LH/2-SW2, col);
      tft.fillTriangle(x+SW2,    BL-LH/2+SW2, x+30,     BL, x+30+SW2, BL,       col);
      tft.fillTriangle(x+SW2,    BL-LH/2+SW2, x+SW2*2,  BL-LH/2+SW2, x+30+SW2, BL, col);
    };
    auto drawP = [&](int x, int tail_ext, uint16_t lcol, uint16_t dcol) {
      tft.fillRect(x,    BL-LH,          SW2, LH,        lcol);
      tft.fillRect(x,    BL-LH,           24, SW2,       lcol);
      tft.fillRect(x,    BL-LH/2-SW2/2,   24, SW2,       lcol);
      tft.fillRect(x+22, BL-LH+SW2,      SW2, LH/2-SW2, lcol);
      if (tail_ext > 0) {
        int ptDripX = x + SW2/2;
        tft.fillRect(ptDripX-1, BL, 3, tail_ext, dcol);
        if (tail_ext > 8) {
          int br = min((tail_ext-8)/3+2, 6);
          tft.fillCircle(ptDripX, BL+tail_ext, br, dcol);
        }
      }
    };

    // Layout (total fits 320px)
    const int GAP=9, DGAP=18;
    int xA  = 0,           xC  = xA +36+GAP,  xI1 = xC +28+GAP,
        xD1 = xI1+10+GAP,  xDt = xD1+32+DGAP, xD2 = xDt+8 +DGAP,
        xR  = xD2+32+GAP,  xI2 = xR +38+GAP,  xP  = xI2+10+GAP;
    int dtx = xP + SW2/2;

    // Phase 1: reveal letters
    uint32_t t0 = millis();
    const int LD = 100;
    auto waitUntil = [](uint32_t target) { while (millis() < target) {} };

    drawA(xA,  letterCol[0]); waitUntil(t0 + LD*1);
    drawC(xC,  letterCol[1]); waitUntil(t0 + LD*2);
    drawI(xI1, letterCol[2]); waitUntil(t0 + LD*3);
    drawD(xD1, letterCol[3]); waitUntil(t0 + LD*4);
    drawDot(xDt, BL-LH/2, letterCol[4]); waitUntil(t0 + LD*5);
    drawD(xD2, letterCol[5]); waitUntil(t0 + LD*6);
    drawR(xR,  letterCol[6]); waitUntil(t0 + LD*7);
    drawI(xI2, letterCol[7]); waitUntil(t0 + LD*8);

    // Phase 2: P appears, drip grows
    waitUntil(t0 + LD*9);
    drawP(xP, 0, letterCol[8], letterCol[8]);
    delay(250);

    // Stage A: tail grows
    for (int ext = 1; ext <= 32; ext++) {
      tft.fillRect(dtx-8, BL-1, 18, 52, C_BG);
      drawP(xP, ext, letterCol[8], letterCol[8]);
      delay(ext < 12 ? 35 : 22);
    }

    // Stage B: bulb stretches and detaches
    {
      int bulbY = BL+32, bulbR = 6, prevBulbY = bulbY;
      for (int s = 0; s < 12; s++) {
        tft.fillRect(dtx-8, BL-1, 18, prevBulbY-BL+bulbR+4, C_BG);
        tft.fillRect(xP, BL-SW2, SW2, SW2, letterCol[8]);
        int stemW = (s < 4) ? 3 : (s < 8) ? 2 : 1;
        tft.fillRect(dtx-stemW/2, BL, stemW, bulbY-BL, letterCol[8]);
        tft.fillCircle(dtx, bulbY, bulbR, letterCol[8]);
        prevBulbY = bulbY;
        bulbY += 1 + s/4;
        delay(28);
      }
      // Snap — erase stem
      tft.fillRect(dtx-2, BL, 4, prevBulbY-BL-bulbR, C_BG);
      tft.fillRect(xP, BL-SW2, SW2, SW2, letterCol[8]);
      delay(30);

      // Stage C: free fall
      float dripY = (float)prevBulbY;
      float vel   = (float)(1 + 12/4);
      const float grav = 1.18f;
      const int dripR  = bulbR;
      int prevDY = (int)dripY;

      while ((int)dripY < SH - dripR - 1) {
        int dy = (int)dripY;
        tft.fillRect(dtx-dripR-1, prevDY-15, dripR*2+3, dripR*2+20, C_BG);
        int tailLen = constrain((int)(vel*2.2f), 6, 20);
        tft.fillCircle(dtx, dy, dripR, letterCol[8]);
        tft.fillTriangle(dtx-dripR+2, dy-2, dtx+dripR-2, dy-2, dtx, dy-tailLen, letterCol[8]);
        prevDY = dy;
        vel   *= grav;
        dripY += vel;
        delay(13);
      }

      // Phase 4: impact splat
      tft.fillRect(dtx-dripR-2, prevDY-18, dripR*2+5, dripR*2+24, C_BG);
      int impY = SH - 3;

      for (int r2 = 4; r2 <= 18; r2 += 3) { tft.drawCircle(dtx, impY, r2, letterCol[8]); delay(20); }
      delay(30);
      tft.fillRect(dtx-22, impY-5, 44, 10, C_BG);

      for (int i = 0; i < 5; i++)
        tft.drawFastHLine(dtx-8-i*3, impY-1+i, (8+i*3)*2+1, acidPal[i]);

      // Particles
      const int NUM_P = 32;
      struct Particle { int16_t x,y,vx,vy; uint16_t col; uint8_t life,size; };
      Particle parts[NUM_P];

      const int8_t DX[32] = { 8, 7, 6, 5, 4, 2, 0,-2,-4,-5,-6,-7,-8,-7,-6,-5,
                               4, 3, 2, 1, 0,-1,-2,-3, 8, 6, 3,-3,-6,-8, 5,-5};
      const int8_t DY[32] = { 0,-3,-5,-6,-7,-7,-8,-7,-7,-6,-5,-3, 0, 3, 5, 6,
                              -7,-8,-7,-6,-8,-6,-7,-8,-4,-6,-8,-8,-6,-4,-5,-5};

      for (int i = 0; i < NUM_P; i++) {
        int spd = 5 + (i%5)*4;
        parts[i] = {(int16_t)(dtx*8),(int16_t)(impY*8),
                    (int16_t)(DX[i]*spd),(int16_t)(DY[i]*spd),
                    acidPal[i%6], (uint8_t)(22+(i%8)*3), (uint8_t)((i%3==0)?4:3)};
      }

      const int SAFE_Y = BL + 12;
      for (int frame = 0; frame < 45; frame++) {
        for (int i = 0; i < NUM_P; i++) {
          if (!parts[i].life) continue;
          int px=parts[i].x/8, py=parts[i].y/8;
          if (py>=SAFE_Y && px>=0 && px<SW) tft.fillCircle(px, py, parts[i].size+1, C_BG);
          parts[i].x  += parts[i].vx;
          parts[i].y  += parts[i].vy;
          parts[i].vy += 10;
          parts[i].life--;
          if (parts[i].y/8 >= SH-2 && parts[i].vy>0) parts[i].vy = -(parts[i].vy*3)/8;
          int nx=parts[i].x/8, ny=parts[i].y/8;
          if (nx>=0 && nx<SW && ny>=SAFE_Y && ny<SH && parts[i].life>0) {
            uint8_t sz = (parts[i].life>10) ? parts[i].size : parts[i].size-1;
            if (sz > 0) tft.fillCircle(nx, ny, sz, parts[i].col);
          }
        }
        delay(28);
      }
      for (int i = 0; i < NUM_P; i++) {
        int px=parts[i].x/8, py=parts[i].y/8;
        if (py>=SAFE_Y && px>=0 && px<SW) tft.fillCircle(px, py, parts[i].size+1, C_BG);
      }

      // Redraw all letters
      drawA(xA,  letterCol[0]); drawC(xC,  letterCol[1]);
      drawI(xI1, letterCol[2]); drawD(xD1, letterCol[3]);
      drawDot(xDt, BL-LH/2, letterCol[4]);
      drawD(xD2, letterCol[5]); drawR(xR, letterCol[6]);
      drawI(xI2, letterCol[7]); drawP(xP, 0, letterCol[8], 0);
    }

    // Phase 5: hold then wipe
    delay(700);
    for (int y = 0; y < SH; y += 6) { tft.fillRect(0, y, SW, 6, C_BG); delay(3); }
  }
  // ── END SPLASH ────────────────────────────────────────────────────────

  // ── DRIFT ROUTING MENU — REMOVED ────────────────────────────────────
  // Used to block here for a pad-1/pad-9 choice between "DRUMS + ACID/DRIFT"
  // (DRIFT and acid mutually exclusive on GP15, drums always on GP2) and
  // "ACID + DRIFT" (DRIFT stacks with acid by displacing drums onto GP2 —
  // no drums that session). Both were solving the same underlying want
  // (acid+DRIFT together) by making it an either/or choice. It isn't one:
  // acid stays on GP15 alone, DRIFT lives on GP2 additively summed with
  // drums, and GP15/GP2 blend together at a shared analog audio node via
  // the PCB's physical mix pot — every combination (acid alone, DRIFT
  // alone, both together, either or both alongside drums) is simultaneously
  // available, with the pot doing real-time balance work no boot-time
  // choice ever could. Nothing to choose at power-on.
  //
  // SYNC MODE's pad-1/pad-2 menu (see the BOOT MODE DETECT block, up near
  // the top of setup()) is a different situation from either of the above:
  // GP2 really can only be one thing per boot — drum/DRIFT audio, a sync
  // input, or a sync output — so unlike DRIFT routing, that one genuinely
  // needs a choice, and its confirmation screen already ran up there,
  // right after the choice was made, rather than down here.

  memset(combBuf, 0, sizeof(combBuf));
  for (uint8_t i = 0; i < 8; i++) { vFreq[i]=287; vCnt[i]=0; }
  for (uint8_t i = 0; i < NUM_STEPS; i++) seq.steps[i].active = true;

  seq.interval = bpm2us(seq.tempo);
  seq.lastUs   = micros();
  gSound       = seq.sound;

  EEPROM.begin(EEPROM_SIZE);
  checkSlots();
  loadMixSettings();
  loadFilterSettings();
  recomputeResCap();   // ensure gResCap/gResTrim match gResDiv even with no saved settings
  loadCh2Settings();
  loadCh2EucSlots();

  // Seed acid's held pot values so updateAcidVoice() has sane input before
  // the first acid-screen control pass (which re-seeds them anyway).
  gAcidHeldCut     = analogRead(POT_CUT);
  gAcidHeldResOrig = analogRead(POT_RES);
  gAcidHeldDcy     = analogRead(POT_DECAY);

  drawMain();
  ui.dirty     = true;
  ui.fullDirty = false;
  ui.lastMs    = millis();

  bmInit();
  kyInit();   // KEYS sine table + parameters (Keys.ino)
  sfxInit();  // SFX pitch table + parameters (SFX.ino) — uses KEYS' sine table at render time
  sessionLoad();   // drum + KEYS settings as they were at power-off (after both inits)
#if BOARD_V6
  applySync(gSyncSel);   // V6 board: sync pin from the saved SYNC setting (OFF/IN/OUT)
#endif
  startMozzi(MOZZI_CONTROL_RATE);
  rp2040.fifo.push(1);  // signal core 1 that setup is complete

  // SAFETY NET: core 1 does ALL display drawing AND all DRIFT/drum
  // synthesis (bmFillDrumBuffer, called from inside the draw loop) — see
  // "CORE 1 — Display handler" below. If anything on core 1 ever hangs
  // (loop1() stops returning), channel-1 acid audio on core 0 keeps
  // playing completely independently via audioHook() below, while the
  // screen freezes/blanks — sound with no picture. Both loop() and
  // loop1() feed this every pass, so either core stalling for >2s
  // triggers a full reset instead of needing a power cycle. 2s is well
  // clear of every known legitimate stall here (EEPROM.commit(),
  // mode-switch fillScreen()), all of which finish in tens of ms.
  rp2040.wdt_begin(2000);
}

// =====================================================================
// LOOP — core 0
// =====================================================================
#if BENCH_AUDIO_HEADROOM
// Raw, UNCONDITIONAL core0 loop() rate — every iteration, including ones
// where canBufferAudioOutput() said "no room" and skipped updateAudio()
// entirely. Compared against bench0_callHz: if this is ALSO ~3.5kHz,
// loop() itself is being throttled (real problem, likely bus/XIP
// contention with core1). If this is enormous (tens/hundreds of kHz),
// the buffer-fill gate is just mostly saying "no room needed" — meaning
// bench0_callHz was never a starvation signal, just a healthy gate.
static uint32_t bench2_windowStartMs = 0;
static uint32_t bench2_iters         = 0;
volatile uint32_t bench2_loopHz = 0;
#endif

void loop() {
  rp2040.wdt_reset();
  audioHook();
#if BENCH_AUDIO_HEADROOM
  bench2_iters++;
  uint32_t nowMs = millis();
  uint32_t elapsedMs = nowMs - bench2_windowStartMs;
  if (elapsedMs >= 1000) {
    bench2_loopHz = (bench2_iters * 1000UL) / elapsedMs;
    bench2_windowStartMs = nowMs;
    bench2_iters = 0;
  }
#endif
}

// =====================================================================
// CORE 1 — Display handler
// All SPI/TFT calls happen here, never in core 0.
// =====================================================================
void setup1() {
  rp2040.fifo.pop();  // wait for core 0 setup to complete
}

#if BENCH_AUDIO_HEADROOM
// bench1_* are defined in BeatMachine2.ino (core 1's own file) — declared
// extern here rather than relying on tab-concatenation order, same
// discipline the rest of this file already uses for cross-tab state.
extern volatile uint32_t bench1_avgUsPerSample;
extern volatile uint32_t bench1_maxBurstUsOut;
extern volatile uint32_t bench1_samplesPerSec;

// Runs ONLY on core 1, ONLY ~1x/sec, and ONLY after this pass's drum-buffer
// top-up — Serial I/O is comparatively slow and unpredictable (USB CDC),
// so it must never get a chance to delay refilling GP2. bench0_*/bench1_*
// are read here, not written, so this is safe even though bench0_* is
// core-0-owned: worst case is one stale field for one report, same as any
// other cross-core debug read in this file.
static void benchReport() {
  static uint32_t lastReportMs = 0;
  uint32_t nowMs = millis();
  if (nowMs - lastReportMs < 1000) return;
  lastReportMs = nowMs;

  const float SAMPLE_BUDGET_US = 1000000.0f / (float)MOZZI_AUDIO_RATE;  // 61.0us @ 16384Hz

  Serial.print(F("[BENCH] core0 acid  avg="));
  Serial.print(bench0_avgUs);
  Serial.print(F("us max="));
  Serial.print(bench0_maxUs);
  Serial.print(F("us rate="));
  Serial.print(bench0_callHz);
  Serial.print(F("Hz  ("));
  Serial.print((bench0_avgUs * 100.0f) / SAMPLE_BUDGET_US, 0);
  Serial.print(F("% of budget)  rawLoopHz="));
  Serial.println(bench2_loopHz);

  Serial.print(F("[BENCH] core1 GP2   avg="));
  Serial.print(bench1_avgUsPerSample);
  Serial.print(F("us/sample burstMax="));
  Serial.print(bench1_maxBurstUsOut);
  Serial.print(F("us rate="));
  Serial.print(bench1_samplesPerSec);
  Serial.print(F("Hz  ("));
  Serial.print((bench1_avgUsPerSample * 100.0f) / SAMPLE_BUDGET_US, 0);
  Serial.println(F("% of budget)"));
}
#endif

void loop1() {
  rp2040.wdt_reset();
  // Fill drum buffer first — always top priority, must not starve
  bmFillDrumBuffer();

  // Handle mode switch signal from core 0. Drain the FIFO so any queued
  // duplicate/stale messages don't cause repeated fillScreen() calls that
  // leave the display blank for multiple loop1() passes — keep only the
  // most recent message.
  uint32_t fifoMsg;
  bool gotSwitch = false;
  uint32_t lastMsg = 0;
  while (rp2040.fifo.pop_nb(&fifoMsg)) {
    if (fifoMsg == 2 || fifoMsg == 3 || fifoMsg == 4 || fifoMsg == 5) { gotSwitch = true; lastMsg = fifoMsg; }
  }
  if (gotSwitch) {
    // Both draw targets below OWN their screen clear: bmDoDraw()->bmDrawMain()
    // and drawMain() each begin with a fed banded bmFillScreenFed(C_BG). A
    // separate bmFillScreenFed(0x0000) here wiped the whole screen to black a
    // SECOND time — the visible double-refresh on every drums<->acid/drift
    // switch. Dropped; the draw path is the single clear.
    //
    // Still no deep prefill: the old bmFillDrumBufferMax() here queued ~500ms
    // of audio ahead, so drum/ch2 hits during the switch played up to half a
    // second late while the backlog drained (the post-switch stumble). The
    // draw path's own band-by-band bmFillDrumBuffer() top-ups keep GP2 from
    // underrunning across the clear+draw without that latency.
    bmFillDrumBuffer();
    if (lastMsg == 2) {
      bmFullDirty = true;
      bmDoDraw();            // bmDrawMain() clears the screen itself
    } else if (lastMsg == 4) {
      kyFullDirty = true;
      kyDoDraw();            // KEYS screen (Keys.ino) clears the screen itself
    } else if (lastMsg == 5) {
      sfxFullDirty = true;
      sfxDoDraw();           // SFX screen (SFX.ino) clears the screen itself
    } else {
      ui.fullDirty = false;  // consume the flag; drawMain() below does the work
      // A mode switch is always a screen change, so drawMain() MUST clear.
      // Force the skip-flag off in case a chain-advance (the only setter) left
      // it true between setting it and its own drawMain — otherwise, with the
      // explicit wipe above now gone, drum remnants would show for one frame.
      gSkipMainScreenClear = false;
      drawMain();
    }
    bmFillDrumBuffer();  // refill after draw
    return;
  }

  if (bmMode) {
    bmDoDraw();
    bmFillDrumBuffer();
  }
  if (kyMode) {
    kyDoDraw();
    bmFillDrumBuffer();
  }
  if (sfxMode) {
    sfxDoDraw();
    bmFillDrumBuffer();
  }
  sessionService();   // drum/KEYS settings → EEPROM RAM copy when they've settled
  // DEFERRED FLASH COMMIT — see COMMIT_IDLE_MS. EEPROM.commit() erases and
  // programs a flash sector, which freezes BOTH cores for tens of ms: Mozzi's
  // ISR on core 0 can't run, so GP15 drops out, and GP2 can't be refilled.
  // No amount of buffering hides that while music is playing, so we simply
  // don't do it while music is playing. Saves live in the EEPROM RAM copy
  // (fully loadable) until every transport has been stopped COMMIT_IDLE_MS —
  // the short grace lets a stop/start "restart from the top" not trigger it,
  // and lets echo/verb tails ring out first.
  //
  // The old bmFillDrumBufferMax() prefill is gone: it queued ~500ms of GP2
  // audio ahead of the commit, so every drum/DRIFT hit in the following
  // half-second played late against acid. With nothing playing there is
  // nothing to protect; worst case a still-decaying DRIFT tail clicks.
  {
    static uint32_t stoppedSinceMs = 0;
    static bool     wasRunning     = true;
    uint32_t nowC = millis();
    if (seq.running) {
      wasRunning = true;
      // SAVE NOW while playing (Dec 2026). A flash write freezes both cores for
      // ~50 ms. GP2 (drums/DRIFT/KEYS) rides that out on its 125 ms DMA buffer
      // (pre-filled first); GP15 (acid) just holds its last level — inaudible
      // only if acid is silent then. So the commit waits for acid to be stopped
      // or in a rest/decayed gap with >= 70 ms to its next step — or gives up
      // waiting after 1.5 s (you asked for it). There is no AUTOMATIC save
      // while playing any more: the periodic one was the likely squeak. Changes
      // reach flash when everything stops (below), or with pads 8+16.
      static uint32_t nowReqMs = 0;
      if (gSaveNowReq && !gLivePending && !liveForceSave) {
        if (!nowReqMs) nowReqMs = nowC ? nowC : 1;
        auto acidQuiet = []() -> bool {
          if (!acidPlaying) return true;
          return gVolSub >= 400 && !gAcidTrigCnt
              && (int32_t)(seq.lastUs + seq.interval - micros()) >= 70000;
        };
        const bool late = (nowC - nowReqMs) >= 1500;
        if (late || acidQuiet()) {
          bmFillDrumBufferMax();            // GP2: full buffer before the freeze
          if (late || acidQuiet()) {        // (the pre-fill took a few ms — re-check)
            if (saveCommit) { saveCommit = false; EEPROM.commit(); }
            gSlotPendingMask = 0;
            gCommitDone = true;
            gSaveNowReq = false; nowReqMs = 0;
            if (gSaveMsg == 1) gSaveMsg = 2;
          }
          bmFillDrumBuffer();
        }
      }
    }
    else {
      if (wasRunning) { wasRunning = false; stoppedSinceMs = nowC; }
      // Dec 2026: "stopped" is not "silent" any more — KEYS and SFX play with
      // the transport stopped (a latched SFX drone, say). An automatic commit
      // now also waits for the GP2 mix to be near-silent for ~250 ms. SAVE NOW
      // (8+16) still goes at once, riding the freeze on a full GP2 buffer.
      const bool gp2Quiet = bmGp2Quiet();
      if (saveCommit && (((nowC - stoppedSinceMs) >= COMMIT_IDLE_MS && gp2Quiet) || gSaveNowReq)
          && !gLivePending && !liveForceSave) {
        saveCommit = false;
        if (!gp2Quiet) bmFillDrumBufferMax();   // SAVE NOW over a live sound: full buffer first
        EEPROM.commit();
        gSlotPendingMask = 0;
        gCommitDone = true;      // repaint dots: orange -> yellow
        bmFillDrumBuffer();
      }
      if (gSaveNowReq && !saveCommit && !gLivePending && !liveForceSave) {
        gSaveNowReq = false;
        if (gSaveMsg == 1) gSaveMsg = 2;
      }
    }
  }
  if (gCommitDone) {
    gCommitDone = false;
    if (bmMode) bmDotsDirty = true;   // drum screen redraws via bmDoDraw()
    else if (kyMode || sfxMode) { /* KEYS / SFX screens have no slot dots */ }
    else if (!fxAssignMode && !chainMode && !ui.slotOverlay && !ui.slotProgressShow) {
      drawSlotDots();   // core 1 = the TFT core, safe here (same call drawSlotOverlay makes)
    }
  }
  {  // RESET ALL prompt (gResetPrompt, set on core 0) — drawn over any screen
    static uint8_t shown = 0; static uint32_t drawnMs = 0;
    const uint8_t pr = gResetPrompt;
    if (pr) {
      if (pr != shown || millis() - drawnMs >= 150) {   // repaint: the screen underneath may nibble it
        shown = pr; drawnMs = millis();
        bmFillDrumBuffer();
        tft.fillRect(40, 96, 240, 48, pr == 1 ? C_RED : C_DGR);
        tft.drawRect(40, 96, 240, 48, C_WHT);
        tft.setTextSize(2); tft.setTextColor(C_WHT);
        if (pr == 1) { tft.setCursor(70, 104); tft.print("RESET ALL?"); }
        else         { tft.setCursor(82, 104); tft.print("CANCELLED"); }
        tft.setTextSize(1);
        tft.setCursor(pr == 1 ? 52 : 70, 128);
        tft.print(pr == 1 ? "let go = reset, hold 4s = cancel" : "let go - nothing changes");
        bmFillDrumBuffer();
      }
    } else if (shown) {
      shown = 0;
      if (bmMode) bmFullDirty = true; else if (kyMode) kyFullDirty = true; else if (sfxMode) sfxFullDirty = true; else ui.fullDirty = true;
    }
  }
  {  // CLEAR SLOTS warning (gClearPrompt, set on core 0) — countdown box
    static uint8_t shown = 0; static uint32_t drawnMs = 0;
    const uint8_t cp = gResetPrompt ? 0 : gClearPrompt;
    if (cp) {
      if (cp != shown || millis() - drawnMs >= 150) {   // repaint: the screen underneath may nibble it
        shown = cp; drawnMs = millis();
        bmFillDrumBuffer();
        tft.fillRect(30, 96, 260, 48, C_RED);
        tft.drawRect(30, 96, 260, 48, C_WHT);
        tft.setTextSize(2); tft.setTextColor(C_WHT);
        tft.setCursor(44, 104);
        tft.print(bmMode ? "CLEAR DRUM SLOTS " : "CLEAR ACID SLOTS ");
        tft.print(cp);
        tft.setTextSize(1);
        tft.setCursor(64, 128);
        tft.print("keep holding = clear, let go = cancel");
        bmFillDrumBuffer();
      }
    } else if (shown) {
      shown = 0;
      if (bmMode) bmFullDirty = true; else if (kyMode) kyFullDirty = true; else if (sfxMode) sfxFullDirty = true; else ui.fullDirty = true;
    }
  }
  {  // SAVE NOW message (gSaveMsg): SAVING... then SAVED for 0.8 s
    static uint8_t shown = 0; static uint32_t savedMs = 0;
    const uint8_t m = gSaveMsg;
    if (m && !gResetPrompt) {
      if (m != shown) {
        shown = m; if (m == 2) savedMs = millis();
        bmFillDrumBuffer();
        tft.fillRect(80, 100, 160, 40, m == 2 ? 0x0320 : C_DGR);
        tft.drawRect(80, 100, 160, 40, C_WHT);
        tft.setTextSize(2); tft.setTextColor(C_WHT);
        tft.setCursor(m == 2 ? 124 : 106, 112); tft.print(m == 2 ? "SAVED" : "SAVING");
        tft.setTextSize(1);
        bmFillDrumBuffer();
      }
      if (m == 2 && millis() - savedMs >= 800) gSaveMsg = 0;
    } else if (shown && !m) {
      shown = 0;
      if (bmMode) bmFullDirty = true; else if (kyMode) kyFullDirty = true; else if (sfxMode) sfxFullDirty = true; else ui.fullDirty = true;
    }
  }
  {  // SAVED dot, top-right on every screen. GREEN = everything is in flash, safe
     // to switch off. ORANGE = changes not in flash yet: they get there when
     // everything has been stopped for a moment, or now with pads 8+16.
    static int8_t shownSaved = -1; static uint32_t dotMs = 0;
    const int8_t saved = (!saveCommit && !gLivePending) ? 1 : 0;
    if (!gResetPrompt && (saved != shownSaved || millis() - dotMs >= 500)) {  // repaint: screens may clear the corner
      shownSaved = saved; dotMs = millis();
      tft.fillCircle(312, 5, 3, saved ? C_GRN : C_ORG);
    }
  }
  if (bmMode || kyMode || sfxMode) return;

  // Save progress bar — only redraws when pct changes (drawSaveProgress is self-throttled)
  if (ui.slotProgressShow) {
    drawSaveProgress(ui.slotProgress);
  }
  // Save/load confirmation banner
  else if (ui.slotOverlay) {
    drawSlotOverlay();
  }
  else if (ui.fullDirty || ui.editDirty || ui.funcDirty ||
      ui.cellsDirty || ui.barDirty || ui.valDirty || ui.infoDirty) {
    ui.dirty = false;
    doDraw();
  } else {
    // Cursor tracking during playback.
    //
    // This used to be a SECOND, bespoke copy of the playhead chase, gated by
    // `msSinceStep > 40 && msSinceStep < 80 && (now1 - ui.lastMs) > 60`.
    // Three independent ways to silently drop a step:
    //   1. The 40..80ms WINDOW. If the loop didn't happen to come back inside
    //      it — busy topping up drums, or mid-SPI-burst — that step was never
    //      drawn at all. Heavier drum load = more misses = skipped pads.
    //   2. ui.lastMs is SHARED with the cellsDirty (20ms) and funcDirty (30ms)
    //      batchers. Any grid repaint or pot turn stole the timestamp and
    //      blocked the cursor for a further 60ms.
    //   3. It lacked chasePlayhead's gDisplayCurOverride pin, so if core 0
    //      advanced seq.cur between the erase and the redraw it cleared one
    //      cell and lit a different one, leaving the old cell stuck lit.
    //
    // The jitter came from the ASYMMETRY: whenever a redraw flag was pending
    // the other path (doDraw -> chasePlayhead) ran with none of these gates,
    // so cursor timing visibly changed depending on whether something else
    // happened to be dirty. Both paths now run the same chase, which is a
    // no-op unless the step actually moved, so it's cheap to call every pass.
    //
    // NOT guarded on !funcMode: drawStepCellEx() IS func-aware — its row==1
    // branch draws the FUNC tile labels and selection state, which is how
    // the funcDirty batcher paints them in the first place. Guarding here
    // just froze the playhead whenever FUNC was open.
    if (seq.running && !fxAssignMode) chasePlayhead();
  }

#if BENCH_AUDIO_HEADROOM
  benchReport();   // ~1x/sec, after this pass's audio work — see rationale above
#endif

  delay(4);
}
