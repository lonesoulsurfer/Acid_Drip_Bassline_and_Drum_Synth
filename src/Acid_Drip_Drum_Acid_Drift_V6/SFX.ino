// =====================================================================
// SFX.ino — SFX: the fourth synth screen. Live-played sound effects.
// =====================================================================
// GET THERE: hold pads 11+12 to cycle the synth screens
//   ACID -> DRIFT -> KEYS -> SFX -> ACID.   Pads 9+10 from SFX = DRUMS.
//
// PADS (same layout idea as KEYS: pads 1-8 play, 9-16 are functions)
//   1 SIREN  2 LASER  3 PWM  4 MOOG  5 TALK  6 ZAP  7 BOMB  8 WAH
//        PLAY = HOLD: SIREN, LASER, PWM, MOOG, TALK, ZAP keep going
//        while held; WAH strums 16ths while held.
//        PLAY = ONE: every pad plays once and finishes by itself (SIREN /
//        MOOG one sweep, PWM / TALK one beat). BOMB is always
//        one-shot (WAH: one strum). PWM, MOOG, TALK, ZAP, WAH always follow the acid key + scale (CUT
//        steps through the scale); the others pitch freely.
//   9  ECHO   OFF / 1/8 / 3/16 / 1/4 (tempo synced) — on RELEASE (9+10 = DRUMS)
//   10 FDBK   echo feedback LOW / MID / HIGH       — on RELEASE
//   11 SYNC   ON / OFF: rates and lengths in beats/16ths of the tempo — on RELEASE (11+12 = ACID)
//             Played by hand, a cycle starts when you press (key sync).
//             LATCHED (and the transport running), it locks to the drum bar.
//   12 PLAY   HOLD / ONE (see above) — on RELEASE
//   13 OCT    -1 / 0 / +1
//   14 MODE   POLY (up to 4 at once) / MONO (a new sound cuts the old one)
//   15 GLIDE  OFF / SHORT (~60 ms) / LONG (~250 ms): pitch changes slide
//             instead of jump — keyboard keys and CUT on PWM/MOOG/TALK/ZAP/WAH.
//             A fresh press always starts on its note.
//   16 LATCH  a sound keeps going after release; tap its pad again to stop it
//             LATCH ON = KEYBOARD: pads 9-15 play the latched sounds on the
//             7 notes of the acid scale, starting from the CUT note. The
//             note stays after you let go. ECHO..GLIDE can't be changed and
//             the 9+10 / 11+12 screen chords are off: turn LATCH off first.
//
// POTS (soft takeover — inert until moved, like everywhere else)
//   CUT = PITCH (+-2 octaves; PWM/MOOG/TALK/ZAP/WAH step through the scale)
//   RES and DCY change job per sound (the bar labels show the last sound):
//     SIREN  RES = LFO rate      DCY = release
//     LASER  RES = dive depth    DCY = dive time (fire rate). Steady level, held = continuous
//     PWM    RES = PWM speed      DCY = brightness (pulse pad + sub, follows the key)
//     MOOG   RES = sweep rate    DCY = resonance (I Feel Love style sweep)
//     TALK   RES = vowel (OO OH AH EH EE)   DCY = morph (left = off; SYNC 4 beats .. 1/16)
//     ZAP    RES = fire rate      DCY = release (resonance fixed high). Steady level
//     BOMB   RES = fall depth    DCY = fall time (SYNC: 1/2 .. 4 bars) — whistle only, from 1 kHz
//     WAH    RES = wah speed     DCY = strum length (funk guitar + wah pedal)
//   RATE pots: turn RIGHT = FASTER, in SYNC and FREE alike.
//
// AUDIO: renders on GP2 / core 1 inside bmFillDrumBufferTo(), summed with
// drums + DRIFT + KEYS ahead of the bus limiter (and into the GP15 sum in
// sync mode). 4 voices, all integer. Pitch / filter / envelope maths runs
// at a 1024 Hz control rate (every 16 samples); per sample is only the
// oscillator, noise, filter and one multiply. SFX has its OWN echo line
// (16384 samples = 1 s, 32 KB) so its echo never depends on DRIFT's.
//
// SPEED: the render path is __not_in_flash_func and its tables are in RAM
// (non-const), like DRIFT and KEYS, so it never waits on flash-cache
// misses. Divides run at the control rate; per sample only the PolyBLEP
// edge correction (2 samples per cycle) and the rare soft-knee case divide.
//
// Uses kySin[] (sine table), kyBlep() and kyIncFor() from Keys.ino (one
// translation unit; Keys.ino is compiled before this file).
//
// Not saved yet: SFX settings return to defaults at power-on.
// =====================================================================

#define SFX_VOICES   4
#define SFX_CTL      16                         // samples per control tick (1024 Hz)
#define SFX_ECHO_LEN 16384                      // power of two (1 s at 16384 Hz)
#define SFX_INC(hz)  ((uint32_t)((hz) * 262144.0f))   // Hz -> phase inc (2^32 / 16384)
#define SFX_LVL      24000                      // per-voice peak, Q15
#define SFX_GAIN_Q8  190
#define SFX_KNEE     20000
#define SFX_CEIL     29000
#define SFX_INC_MAX  0x60000000u                // pitch cap ~6.1 kHz

enum { SX_SIREN = 0, SX_LASER, SX_PWM, SX_MOOG, SX_TALK, SX_ZAP, SX_BOMB, SX_WAH };

static const char* const SFX_NAMES[8]   = {"SIREN","LASER","PWM","MOOG","TALK","ZAP","BOMB","WAH"};
static const char* const SFX_RES_LBL[8] = {"RATE","DEPTH","PWM SPD","RATE","VOWEL","SPEED","DEPTH","WAH SPD"};
static const char* const SFX_DCY_LBL[8] = {"RELEASE","SPEED","BRIGHT","RESO","MORPH","RELEASE","FALL","STRUM"};
static const char* const SFX_ECHO_NAMES[4] = {"OFF","1/8","3/16","1/4"};
static const char* const SFX_FB_NAMES[3]   = {"LOW","MID","HIGH"};

// RAM tables (read by core 1 at audio rate)
static int8_t   SFX_NOTE[8]    = {45, 60, 36, 24, 24, 24, -1, 33};   // note idx (24 = C3); -1 = unpitched
static uint8_t  SFX_HOLD[8]    = {1, 1, 1, 1, 1, 1, 0, 1};           // 1 = HOLD mode keeps it going (BOMB never)
static uint8_t  SFX_KEYED[8]   = {0, 0, 1, 1, 1, 1, 0, 1};           // 1 = always in the acid key/scale (PWM MOOG TALK ZAP WAH)
// TALK vowel formants (octaves above 100 Hz, Q8), morph order OO OH AH EH EE
static int16_t  SFX_F1[5]      = {406, 643, 734, 616, 367};
static int16_t  SFX_F2[5]      = {799, 786, 882, 1076, 1156};
static uint8_t  SFX_DIV6[6]    = {16, 12, 8, 4, 2, 1};              // SYNC cycle: 4 beats, 3, 2, 1, 1/8, 1/16
static uint8_t  SFX_FIRE3[3]   = {4, 2, 1};                         // SYNC fire rate: 1 beat, 1/8, 1/16
static uint8_t  SFX_FALL16[4]  = {8, 16, 32, 64};                    // SYNC bomb: 1/2 bar .. 4 bars
static uint16_t SFX_TRIM[8]    = {143, 138, 360, 275, 380, 156, 330, 700};   // per-sound level match, Q8
static uint32_t sfxExp2[256];                                        // 2^(i/256) - 1, Q16 fraction

struct SfxVoice {
  volatile uint8_t  trigSeq;   // core 0 bumps to (re)trigger
  volatile uint8_t  cutSeq;    // core 0 bumps to fade out fast (MONO / KILL)
  volatile uint8_t  snd;       // core 0 sets BEFORE bumping trigSeq
  volatile bool     gate;      // core 0: pad held / latched
  volatile uint32_t baseInc;   // core 0: pitch base (note, OCT, KEY applied)
  volatile bool     busy;      // core 1 -> core 0: voice is sounding
  volatile bool     lock;      // core 0: latched -> SYNC locks to the drum grid
  // core 1 only below
  uint8_t  seen, cutSeen, cur, stage;
  bool     on, rel;
  uint32_t t, len;             // control ticks since trigger / current length
  uint32_t ph1, ph2, ph3, lfo;
  uint32_t cyc, cyc2;              // grid cycle numbers last seen (SYNC lock)
  uint32_t inc1, inc2, inc3;
  uint32_t baseCur;                // GLIDE: the pitch base actually playing (slides to baseInc)
  int32_t  kpoQ;                   // GLIDE: keyboard offset actually playing (octQ8 << 8)
  int32_t  amp, ampStep, ampTgt;   // Q15 << 8
  int32_t  relK;                   // Q12 per tick
  int32_t  lp, bp, lp1;            // SVF states, one-pole state
  int32_t  lp2, bp2, f2, q2;       // second SVF (TALK's second formant)
  int32_t  f, q, a1;               // SVF f/q (Q12), one-pole coef (Q15)
  int32_t  gA, gB;                 // thump / noise gains (Q15)
};
static SfxVoice sfxV[SFX_VOICES];
static int16_t  sfxEchoBuf[SFX_ECHO_LEN] __attribute__((aligned(4)));

// Published by core 0, read by core 1
volatile uint8_t  sfxResV = 128, sfxDcyV = 128;
volatile int16_t  sfxPoP = 0;          // pitch offset (octQ8) for free PITCHED sounds (SIREN, LASER)
volatile bool     sfxHoldV = true;     // PLAY mode: true = HOLD (keeps going while held), false = ONE shot
volatile int16_t  sfxPoU = 0;          // pitch offset (octQ8) for UNPITCHED sounds (CUT + OCT)
volatile bool     sfxSyncV = true;
volatile uint32_t sfxStepTicks = 24;   // one 16th, in control ticks
volatile uint32_t sfxLenFree   = 256;  // DCY as a free time, ticks (30 ms .. 4 s)
volatile uint32_t sfxRateFree  = 256;  // RES as a free LFO period, ticks (2 s .. 25 ms)
volatile uint16_t sfxEchoDelay = 0;    // samples, 0 = off
volatile uint8_t  sfxEchoFb    = 150;
volatile uint8_t  sfxFlushSeq  = 0;
volatile uint8_t  sfxGlideV    = 0;     // GLIDE: 0 off, 1 short, 2 long
volatile int16_t  sfxKeyPo     = 0;     // keyboard: pitch offset (octQ8) for latched FREE-pitch sounds
volatile uint8_t  sfxLitMask   = 0;    // core 1: sounds currently sounding (bit per pad)
// DRUM GRID (core 1). Every sequencer 16th, core 0 queues a timed event
// (same timing engine as the drums) carrying the absolute step number,
// lined up with the drum pattern's bar. sfxApplyEv() lands it on the exact
// sample the drum hit would. While the transport runs, SYNC'd cycles are
// computed FROM this grid, so a latched sound stays locked to the beat.
static uint32_t sfxGridStep = 0;       // absolute 16th number of the last step
static uint32_t sfxGridS    = 0;       // samples since that step
static bool     sfxGridOk   = false;   // false = transport stopped -> free-run
static bool     sfxLockNow  = false;   // the voice being ticked is latched (set in sfxCtl)

// UI / control state (core 0)
volatile bool sfxMode = false;
uint8_t  sfxEcho = 0, sfxFdbk = 1;
bool     sfxSync = true, sfxHold = true, sfxMono = false, sfxLatch = false;
uint8_t  sfxGlide = 0;                  // pad 15: GLIDE OFF / SHORT / LONG
uint8_t  sfxKeyDeg = 0;                  // keyboard: scale degree 0..6 (pads 9-15 with LATCH on)
int8_t   sfxOct = 0;
uint8_t  sfxCut = 128, sfxRes = 128, sfxDcy = 128;
volatile uint8_t sfxLastSnd = 0;
volatile uint8_t sfxLatchMask = 0;

// Drawing handshake (core 0 sets, core 1 clears)
volatile bool sfxFullDirty = false;
volatile bool sfxFuncDirty = false;
volatile bool sfxBarsDirty = false;
volatile bool sfxLabelDirty = false;   // last sound changed -> bar labels

// Pad bookkeeping (core 0)
static bool     sfxPLast[16], sfxPAbsorb[16];
static uint32_t sfxPDeb[16];
static int8_t   sfxVoicePad[SFX_VOICES] = {-1, -1, -1, -1};
static uint32_t sfxVoiceMs[SFX_VOICES];
static int      sfxPotSnap[3], sfxPotLast[3];
static bool     sfxPotLive[3];
static bool     sfxP9Pending = false, sfxP10Pending = false, sfxP11Pending = false, sfxP12Pending = false;
static bool     sfxLayerArmed = false, sfxSynthArmed = false;
static uint32_t sfxLayerArmMs = 0, sfxSynthArmMs = 0;

// ─────────────────────────────────────────────────────────────────────
// AUDIO (core 1, RAM-resident)
// ─────────────────────────────────────────────────────────────────────
// base * 2^(oq/256). oq = octaves in Q8 (256 = 1 octave). No 64-bit maths.
static uint32_t __not_in_flash_func(sfxIncOct)(uint32_t base, int32_t oq) {
  int32_t o = oq >> 8;                                   // floor
  const uint32_t fr = sfxExp2[oq & 255];                 // 0..65535
  uint32_t v = base + (base >> 16) * fr + (((base & 0xFFFFu) * fr) >> 16);
  if (o > 0) {
    if (o >= 8 || v > (SFX_INC_MAX >> o)) return SFX_INC_MAX;
    v <<= o;
  } else if (o < 0) {
    o = -o; v = (o >= 31) ? 0 : (v >> o);
  }
  return (v > SFX_INC_MAX) ? SFX_INC_MAX : v;
}

static inline int32_t __not_in_flash_func(sfxSaw)(uint32_t ph, uint32_t inc) {
  return ((int32_t)(ph >> 16) - 32768) - kyBlep(ph, inc);
}
static inline int32_t __not_in_flash_func(sfxSq)(uint32_t ph, uint32_t inc) {
  return sfxSaw(ph, inc) - sfxSaw(ph + 0x80000000u, inc);     // ±32768
}
// Sine with linear interpolation between kySin[] points. The bare
// 256-point lookup adds a faint hiss that you hear on a pure slow whistle.
static inline int32_t __not_in_flash_func(sfxSin)(uint32_t ph) {
  const uint32_t i = ph >> 24;
  const int32_t a = kySin[i], b = kySin[(i + 1) & 255];
  return a + (((b - a) * (int32_t)((ph >> 8) & 0xFFFF)) >> 16);
}
static uint32_t sfxRng = 0x2545F491u;
static inline int32_t __not_in_flash_func(sfxNoise)() {
  uint32_t x = sfxRng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; sfxRng = x;
  return (int32_t)x >> 16;                               // ±32768
}
// SVF coefficient (Q12) for a cutoff given as a phase inc, 2x oversampled
static inline int32_t __not_in_flash_func(sfxFCoef)(uint32_t inc) {
  int32_t f = (int32_t)(((inc >> 12) * 804u) >> 16);
  return (f < 16) ? 16 : (f > 3900) ? 3900 : f;
}
// One-pole low-pass coefficient (Q15) for a cutoff given as a phase inc
static inline int32_t __not_in_flash_func(sfxACoef)(uint32_t inc) {
  int32_t a = (int32_t)(((inc >> 14) * 201u) >> 8);
  return (a < 40) ? 40 : (a > 32000) ? 32000 : a;
}
#define SFX_CLAMP18(x) ((x) > 262143 ? 262143 : (x) < -262144 ? -262144 : (x))
// Chamberlin state-variable filter, run twice per sample (stable to ~5 kHz)
static inline void __not_in_flash_func(sfxSvf)(SfxVoice& V, int32_t in) {
  for (uint8_t k = 0; k < 2; k++) {
    V.lp += (V.f * V.bp) >> 12;                 V.lp = SFX_CLAMP18(V.lp);
    int32_t hp = in - V.lp - ((V.q * V.bp) >> 12); hp = SFX_CLAMP18(hp);
    V.bp += (V.f * hp) >> 12;                   V.bp = SFX_CLAMP18(V.bp);
  }
}

void __not_in_flash_func(sfxApplyEv)(uint8_t c, uint16_t b, uint32_t a) {
  (void)c; (void)b;
  sfxGridStep = a; sfxGridS = 0; sfxGridOk = true;
}

// Phase (Q32) of a cycle `per16` sixteenths long. Locked to the drum grid
// when SYNC is on, the sound is LATCHED and the transport runs (a cycle
// starts on a bar/beat boundary, like the drums). Otherwise it runs from
// `*lfo`, which restarts at 0 on every press ("key sync"): played by hand,
// the cycle starts when you press, still at the tempo's rate if SYNC is on.
// *edge = true on the control tick a new cycle starts.
static uint32_t __not_in_flash_func(sfxCycle)(uint32_t per16, uint32_t freeTicks, bool sync,
                                              uint32_t* lfo, uint32_t* cyc, bool* edge) {
  if (sync && sfxLockNow && sfxGridOk) {
    const uint32_t st = sfxStepTicks;
    const uint32_t P = per16 * st;
    uint32_t sub = sfxGridS >> 4; if (sub >= st) sub = st - 1;
    const uint32_t gp = sfxGridStep * st + sub;
    const uint32_t c = gp / P;
    *edge = (c != *cyc); *cyc = c;
    return (gp - c * P) * (0xFFFFFFFFu / P);
  }
  const uint32_t per = sync ? per16 * sfxStepTicks : freeTicks;
  const uint32_t old = *lfo;
  *lfo += 0xFFFFFFFFu / (per ? per : 1);
  *edge = (*lfo < old);
  return *lfo;
}
static inline int32_t sfxTri(uint32_t ph) {            // Q32 phase -> 0..32767..0
  const int32_t p = (int32_t)(ph >> 16);
  return (p < 32768) ? p : (65535 - p);
}

// Second SVF on the same voice (TALK's F2), band-pass only.
static inline void __not_in_flash_func(sfxSvf2)(SfxVoice& V, int32_t in) {
  for (uint8_t k = 0; k < 2; k++) {
    V.lp2 += (V.f2 * V.bp2) >> 12;                  V.lp2 = SFX_CLAMP18(V.lp2);
    int32_t hp = in - V.lp2 - ((V.q2 * V.bp2) >> 12); hp = SFX_CLAMP18(hp);
    V.bp2 += (V.f2 * hp) >> 12;                     V.bp2 = SFX_CLAMP18(V.bp2);
  }
}

static inline void __not_in_flash_func(sfxFinish)(SfxVoice& V, int32_t relK) {
  if (!V.rel) { V.rel = true; V.relK = relK; }
}

// Control tick for one voice: pitch, filter, envelope. 1024 Hz.
static void __not_in_flash_func(sfxCtl)(SfxVoice& V) {
  const uint8_t  s    = V.cur;
  const uint32_t step = sfxStepTicks;
  const bool     sync = sfxSyncV;
  const int32_t  R = sfxResV, D = sfxDcyV;
  // GLIDE: pitch changes (keyboard keys, CUT on keyed sounds) slide
  // instead of jump. ~60 ms (SHORT) or ~250 ms (LONG) time constant.
  {
    const uint8_t g = sfxGlideV;
    const int32_t tau = (g == 1) ? 60 : 250;
    const uint32_t tgt = V.baseInc;
    if (g == 0 || V.baseCur == 0 || tgt == 0) V.baseCur = tgt;
    else { const int32_t st = (int32_t)(tgt - V.baseCur) / tau; V.baseCur = st ? V.baseCur + (uint32_t)st : tgt; }
    const int32_t kt = (int32_t)sfxKeyPo << 8;
    if (g == 0) V.kpoQ = kt;
    else { const int32_t st = (kt - V.kpoQ) / tau; V.kpoQ = st ? V.kpoQ + st : kt; }
  }
  const int32_t  po = SFX_KEYED[s] ? 0 : (((SFX_NOTE[s] >= 0) ? sfxPoP : sfxPoU)   // KEYED: CUT + keys are in baseInc
                      + (V.lock ? (V.kpoQ >> 8) : 0));                             // keyboard, free-pitch latched sounds
  const bool     hold = sfxHoldV && SFX_HOLD[s];      // HOLD mode and this sound can hold
  const bool     held = hold && V.gate && !V.rel;     // ...and the pad is still down (or latched)
  const uint32_t base = V.baseCur;
  const uint32_t t = V.t;
  const bool     lock = sync && V.lock && sfxGridOk;  // latched + SYNC + transport: on the drum grid
  sfxLockNow = V.lock;
  int32_t lvl = -1;                                   // -1 = no new target (releasing)

  // HOLD mode: continuous sounds fade when the pad is let go. WAH just
  // stops strumming: the current hit
  // finishes by itself. ONE mode ignores the release entirely.
  if (hold && !V.gate && !V.rel && (s == SX_SIREN || s == SX_LASER || s == SX_PWM || s == SX_MOOG || s == SX_TALK || s == SX_ZAP)) {
    int32_t tau = 82;                                 // ~80 ms default
    if (s == SX_SIREN || s == SX_ZAP) tau = 10 + (int32_t)(sfxLenFree >> 1);   // DCY = release
    else if (s == SX_LASER) tau = 25;
    else if (s == SX_PWM) tau = 300;                  // pad: slow fade
    sfxFinish(V, 4096 / tau + 1);
  }

  if (s == SX_SIREN) {
    const uint32_t d16 = SFX_DIV6[(R * 6) >> 8];
    const uint32_t per = sync ? step * d16 : sfxRateFree;
    bool edge; const int32_t tri = sfxTri(sfxCycle(d16, sfxRateFree, sync, &V.lfo, &V.cyc, &edge));
    if (!hold && t >= per) sfxFinish(V, 4096 / (10 + (int32_t)(sfxLenFree >> 1)) + 1);   // ONE: one up-down sweep
    V.inc1 = sfxIncOct(base, po + ((tri >> 7) - 128));            // ±0.5 octave sweep
    V.a1 = 15000;
    lvl = (t < 8) ? (SFX_LVL * (int32_t)t) >> 3 : SFX_LVL;
  }
  else if (s == SX_LASER) {
    // Old-school laser gun: a square whose pitch dives again and again,
    // at a STEADY level — held = "pew-pew-pew" as one continuous sound.
    // ONE = a single "pew" that fades. RES = dive depth (1 .. 4 oct),
    // DCY = dive time = how fast it fires (30 .. 285 ms).
    // SYNC: dives every 1/16 .. 1 beat (latched + transport: on the drum grid).
    uint32_t len = 30 + (uint32_t)D;
    const uint32_t d16 = SFX_FIRE3[2 - ((D * 3) >> 8)];
    if (sync) len = d16 * step;                                   // SYNC: 1/16 .. 1 beat
    if (lock) {
      bool edge; (void)sfxCycle(d16, len, true, &V.lfo, &V.cyc, &edge);
      if (edge && t > 0 && (held || (hold && V.rel))) V.t = 0;
      else if (V.t >= len && !hold) sfxFinish(V, 4096 / 5);
    } else if (t >= len) {
      if (held || (hold && V.rel)) { V.t = 0; }                   // next dive (keeps diving through the release fade)
      else if (!hold) sfxFinish(V, 4096 / 5);
    }
    const uint32_t tt = (V.t < len) ? V.t : len;
    const int32_t depth = 256 + ((R * 3) >> 0);                  // 1 .. 4 octaves
    V.inc1 = sfxIncOct(base, po - (int32_t)((depth * (int32_t)tt) / (int32_t)len));
    V.a1 = 22000;
    if (hold) { lvl = (V.stage == 0 && t < 4) ? (SFX_LVL * (int32_t)t) >> 2 : SFX_LVL; if (t >= 3) V.stage = 1; }   // attack once only
    else { const int32_t e = (SFX_LVL * (int32_t)(len - tt)) / (int32_t)len; lvl = (e * e) / SFX_LVL; }
  }
  else if (s == SX_PWM) {
    // PWM PAD (Medusa-style): two pulse waves whose widths sweep in
    // opposite directions, plus a square an octave down, through a soft
    // low-pass. RES = PWM speed (SYNC: 4 beats .. 1/16), DCY = brightness.
    // Follows the acid key. ONE = one beat long.
    if (!hold && t >= (sync ? step * 4 : 500)) sfxFinish(V, 4096 / 300 + 1);
    bool edge;
    const int32_t tri = sfxTri(sfxCycle(SFX_DIV6[(R * 6) >> 8], sfxRateFree, sync, &V.lfo, &V.cyc, &edge));
    const int32_t w = (tri - 16384) * 98304;                      // ±0x60000000: width 12.5% .. 87.5%
    V.gA = (int32_t)(0x80000000u + (uint32_t)w);
    V.gB = (int32_t)(0x80000000u - (uint32_t)w);
    V.inc1 = sfxIncOct(base, po);
    V.inc2 = sfxIncOct(base, po + 3);                             // slight detune
    V.inc3 = sfxIncOct(base, po - 256);                           // sub octave
    V.a1 = sfxACoef(sfxIncOct(SFX_INC(300), po + ((D * 1024) >> 8)));   // 300 Hz .. 4.8 kHz
    lvl = (t < 30) ? (SFX_LVL * (int32_t)t) / 30 : SFX_LVL;      // soft pad attack
  }
  else if (s == SX_MOOG) {
    // Moroder-style filter sweep: two detuned saws through a resonant
    // low-pass whose cutoff rises and falls (triangle). RES = sweep rate,
    // DCY = resonance. HOLD = keeps sweeping; ONE = one up-and-down sweep.
    const uint32_t d16 = SFX_DIV6[(R * 6) >> 8];
    const uint32_t per = sync ? step * d16 : sfxRateFree;
    bool edge; const int32_t tri = sfxTri(sfxCycle(d16, sfxRateFree, sync, &V.lfo, &V.cyc, &edge));   // bottom on the beat
    if (!hold && t >= per) sfxFinish(V, 4096 / 82 + 1);
    V.inc1 = sfxIncOct(base, po);
    V.inc2 = sfxIncOct(base, po + 3);                             // slight detune
    V.f = sfxFCoef(sfxIncOct(base, po + 64 + ((tri * 1280) >> 15)));   // +0.25 .. +5.25 oct
    V.q = 3000 - D * 10;                                          // DCY: mild .. screaming
    if (V.q < 300) V.q = 300;
    lvl = (t < 8) ? (SFX_LVL * (int32_t)t) >> 3 : SFX_LVL;
  }
  else if (s == SX_TALK) {
    // Talk box: a buzzy saw through two band-passes at vowel formants,
    // morphing OO - OH - AH - EH - EE. RES = vowel (by hand). DCY = morph:
    // fully left = off (the vowel stays where RES puts it); turning up adds
    // a wobble of +-1 vowel around it, SYNC: 4 beats, 3, 2, 1, 1/8, 1/16
    // (FREE: slow .. fast). Follows the acid key. ONE = one beat long.
    if (!hold && t >= (sync ? step * 4 : 500)) sfxFinish(V, 4096 / 82 + 1);
    int32_t pos = (R * 1024) >> 8;                                // 0 .. 4 vowels, Q8
    if (D >= 16) {
      const uint32_t zone = ((uint32_t)(D - 16) * 6) / 240;       // 0..5
      bool edge;
      const int32_t tri = sfxTri(sfxCycle(SFX_DIV6[zone], 1024 / (1 + zone * 3), sync, &V.lfo, &V.cyc, &edge));
      pos += ((tri - 16384) * 256) >> 14;                         // +-1 vowel
      if (pos < 0) pos = -pos;                                    // bounce off the ends
      if (pos > 1024) pos = 2048 - pos;
    }
    const int32_t i = (pos >= 1024) ? 3 : (pos >> 8), fr = (pos >= 1024) ? 256 : (pos & 255);
    const int32_t o1 = SFX_F1[i] + (((SFX_F1[i + 1] - SFX_F1[i]) * fr) >> 8);
    const int32_t o2 = SFX_F2[i] + (((SFX_F2[i + 1] - SFX_F2[i]) * fr) >> 8);
    V.inc1 = sfxIncOct(base, po);
    V.f  = sfxFCoef(sfxIncOct(SFX_INC(100), o1));
    V.f2 = sfxFCoef(sfxIncOct(SFX_INC(100), o2));
    V.q = 700; V.q2 = 600;                                        // narrow formants
    lvl = (t < 8) ? (SFX_LVL * (int32_t)t) >> 3 : SFX_LVL;
  }
  else if (s == SX_ZAP) {
    // Old-school zap ray gun: a resonant saw whose pitch shoots UP again and
    // again at a STEADY level (the filter follows the pitch, so the tone
    // doesn't wobble). RES = how fast it fires (300 .. 30 ms per zap),
    // DCY = release. ONE = a single zap.
    // Keeps zapping through the release fade: stopping at the top of the
    // last zap left the resonant filter parked on one note (the ringing).
    // SYNC: zaps every 1 beat .. 1/16 (latched + transport: on the drum grid).
    uint32_t len = 300 - (uint32_t)((R * 270) >> 8);
    const uint32_t d16 = SFX_FIRE3[(R * 3) >> 8];
    if (sync) len = d16 * step;                                   // SYNC: 1 beat .. 1/16
    if (lock) {
      bool edge; (void)sfxCycle(d16, len, true, &V.lfo, &V.cyc, &edge);
      if (edge && t > 0 && (held || (hold && V.rel))) V.t = 0;
      else if (V.t >= len && !hold) sfxFinish(V, 4096 / 5);
    } else if (t >= len) {
      if (held || (hold && V.rel)) { V.t = 0; }
      else if (!hold) sfxFinish(V, 4096 / 5);
    }
    const uint32_t tt = (V.t < len) ? V.t : len;
    const int32_t up = (384 * (int32_t)tt) / (int32_t)len;        // +1.5 oct per zap
    V.inc1 = sfxIncOct(base, po + up);
    V.f = sfxFCoef(sfxIncOct(base, po + up + 384));               // filter rides 1.5 oct above
    V.q = 230;                                                    // high resonance, fixed
    if (hold) { lvl = (V.stage == 0 && t < 4) ? (SFX_LVL * (int32_t)t) >> 2 : SFX_LVL; if (t >= 3) V.stage = 1; }   // attack once only
    else { const int32_t e = (SFX_LVL * (int32_t)(len - tt)) / (int32_t)len; lvl = e; }
  }
  else if (s == SX_BOMB) {
    // Falling whistle only (no explosion). RES = how far it falls, DCY = fall time.
    uint32_t len = sync ? step * SFX_FALL16[D >> 6] : sfxLenFree;
    if (len < 250) len = 250;
    if (t >= len) sfxFinish(V, 4096 / 40 + 1);
    const uint32_t tt = (t < len) ? t : len;
    const int32_t depth = 256 + R * 2;                            // 1 .. 3 octaves
    V.inc1 = sfxIncOct(SFX_INC(1000), po - (int32_t)((depth * (int32_t)tt) / (int32_t)len));   // from 1 kHz (was 2 kHz)
    lvl = (SFX_LVL * 9) >> 4;
    if (t < 8) lvl = (lvl * (int32_t)t) >> 3;
  }
  else {  // SX_WAH — funk guitar through a wah pedal ("wacka-wacka")
    // A muted power chord (root + fifth + octave saws, plus a scratch of
    // noise on each stroke) into a resonant band-pass = the wah.
    // HOLD: 16th-note strokes, the wah rocks at RES speed (SYNC: 1 bar ..
    // 1/16). ONE: a single stroke with one "waow" sweep up.
    // RES = wah speed, DCY = strum length (muted .. ringing).
    const int32_t dec = 40 + D;                                   // stroke decay, ticks
    const bool grid = lock;                                       // latched: strums on the drum 16ths
    uint32_t sp = sync ? step : 120;                              // stroke spacing (HOLD)
    if (sp < 20) sp = 20;
    bool strum = false;
    if (grid) { uint32_t unused = 0; (void)sfxCycle(1, sp, true, &unused, &V.cyc2, &strum); }   // a strum on every drum 16th
    if (t == 0) { V.gA = 0; }
    else {
      V.gA++;
      if (hold && held && (grid ? strum : (uint32_t)V.gA >= sp)) V.gA = 0;   // next strum
      else if (!held && V.gA >= dec) sfxFinish(V, 4096 / 8);        // let go: last strum rings out
      if (V.gA > 4000) V.gA = 4000;
    }
    const int32_t g = V.gA;
    int32_t co;                                                   // wah position, octQ8 above 400 Hz
    if (hold) {
      // Wah rock, SYNC: 4 beats, 3, 2, 1, 1/8, 1/16 per heel-toe-heel,
      // starting heel-down on the beat (locked to the drums when running).
      bool edge;
      co = (sfxTri(sfxCycle(SFX_DIV6[(R * 6) >> 8], sfxRateFree, sync, &V.lfo, &V.cyc, &edge)) * 640) >> 15;
    } else {
      co = (g < dec) ? (640 * g) / dec : 640;                     // one sweep up
    }
    V.inc1 = sfxIncOct(base, po);
    V.inc2 = sfxIncOct(base, po + 149);                           // fifth
    V.inc3 = sfxIncOct(base, po + 256);                           // octave
    V.f = sfxFCoef(sfxIncOct(SFX_INC(400), co));
    V.q = 1100;                                                   // resonant: the wah "voice"
    V.gB = (g < 12) ? (12000 * (12 - g)) / 12 : 0;                // pick scratch
    const int32_t e = (g < dec) ? (4096 * (dec - g)) / dec : 0;
    lvl = (g < 2) ? SFX_LVL : (SFX_LVL * ((e * e) >> 12)) >> 12;
  }

  if (V.rel) {
    V.ampTgt -= ((V.ampTgt >> 8) * V.relK) >> 4;
    if (V.ampTgt < (4 << 8)) V.ampTgt = 0;
  } else if (lvl >= 0) {
    V.ampTgt = ((lvl * (int32_t)SFX_TRIM[s]) >> 8) << 8;
  }
  V.ampStep = (V.ampTgt - V.amp) >> 4;                            // reach it over this tick
  if (V.rel && V.ampTgt == 0 && V.amp < (16 << 8)) { V.on = false; V.amp = 0; V.ampStep = 0; }
  V.t++;
}

int32_t __not_in_flash_func(sfxRenderSample)() {
  static uint8_t ctl = 0;
  bool doCtl = false;
  if (sfxGridOk && ++sfxGridS > (sfxStepTicks << 6)) sfxGridOk = false;   // no step for 4 steps: stopped
  if (++ctl >= SFX_CTL) { ctl = 0; doCtl = true; }
  int32_t sum = 0;
  bool any = false;
  uint8_t lit = 0;

  for (uint8_t v = 0; v < SFX_VOICES; v++) {
    SfxVoice& V = sfxV[v];
    const uint8_t cs = V.cutSeq;
    if (cs != V.cutSeen) { V.cutSeen = cs; if (V.on) { V.rel = true; V.relK = 4096 / 5; } }
    const uint8_t ts = V.trigSeq;
    if (ts != V.seen) {
      V.seen = ts;
      V.cur = V.snd & 7;
      if (!V.on) { V.ph1 = 0; V.ph2 = 0x55555555u; V.ph3 = 0xAAAAAAAAu;
                   V.amp = 0; V.lp = V.bp = V.lp1 = 0; V.lp2 = V.bp2 = 0; }
      V.lfo = 0;                                       // key sync: every press starts its cycle
      V.on = true; V.rel = false; V.t = 0; V.stage = 0;
      V.baseCur = V.baseInc; V.kpoQ = (int32_t)sfxKeyPo << 8;   // a fresh press never glides in
      doCtl = true;                                    // set pitch etc. now, not up to 16 samples late
    }
    if (!V.on) { V.busy = false; continue; }
    if (doCtl) sfxCtl(V);
    V.busy = V.on;
    if (!V.on) continue;
    any = true;
    if (!V.rel) lit |= (uint8_t)(1u << V.cur);

    const uint8_t s = V.cur;
    int32_t x;
    if (s == SX_SIREN || s == SX_LASER) {
      V.ph1 += V.inc1;
      x = sfxSq(V.ph1, V.inc1);
      V.lp1 += (((x - V.lp1) >> 1) * V.a1) >> 14;
      x = V.lp1;
    } else if (s == SX_PWM) {
      V.ph1 += V.inc1; V.ph2 += V.inc2; V.ph3 += V.inc3;
      const int32_t p1 = sfxSaw(V.ph1, V.inc1) - sfxSaw(V.ph1 + (uint32_t)V.gA, V.inc1);
      const int32_t p2 = sfxSaw(V.ph2, V.inc2) - sfxSaw(V.ph2 + (uint32_t)V.gB, V.inc2);
      x = (p1 + p2 + (sfxSq(V.ph3, V.inc3) >> 1)) >> 2;
      V.lp1 += (((x - V.lp1) >> 1) * V.a1) >> 14;
      x = V.lp1;
    } else if (s == SX_MOOG) {
      V.ph1 += V.inc1; V.ph2 += V.inc2;
      sfxSvf(V, (sfxSaw(V.ph1, V.inc1) + sfxSaw(V.ph2, V.inc2)) >> 2);
      x = V.lp * 2;
    } else if (s == SX_TALK) {
      V.ph1 += V.inc1;
      const int32_t src = sfxSaw(V.ph1, V.inc1) >> 1;
      sfxSvf(V, src); sfxSvf2(V, src);
      x = ((V.bp * V.q) >> 10) + ((((V.bp2 * V.q2) >> 10) * 3) >> 2);   // F1 + 0.75 F2
    } else if (s == SX_ZAP) {
      V.ph1 += V.inc1;
      sfxSvf(V, sfxSaw(V.ph1, V.inc1) >> 1);
      x = V.lp * 2;
    } else if (s == SX_BOMB) {
      V.ph1 += V.inc1;
      x = sfxSin(V.ph1);
    } else {                                           // WAH: power chord + scratch -> band-pass
      V.ph1 += V.inc1; V.ph2 += V.inc2; V.ph3 += V.inc3;
      int32_t src = (sfxSaw(V.ph1, V.inc1) + sfxSaw(V.ph2, V.inc2) + sfxSaw(V.ph3, V.inc3)) >> 2;
      src += (sfxNoise() * V.gB) >> 15;
      sfxSvf(V, src >> 1);
      x = (V.bp * V.q) >> 9;                           // band-pass, peak-normalised, x8
    }
    if (x > 32767) x = 32767; else if (x < -32767) x = -32767;
    V.amp += V.ampStep;
    if (V.amp < 0) V.amp = 0;
    sum += (x * (V.amp >> 9)) >> 14;                   // amp can pass 1.0 (trims > 256): keep the product under 2^31
  }
  if (doCtl) sfxLitMask = lit;

  int32_t out = any ? (sum * SFX_GAIN_Q8) >> 8 : 0;

  // ── SFX ECHO ─ own delay line, tempo synced ─────────────────────────
  static uint16_t ePos = 0;
  static uint8_t  flushSeen = 0;
  const uint8_t fsq = sfxFlushSeq;
  if (fsq != flushSeen) {                              // KILL / echo on: wipe the line now
    flushSeen = fsq;                                   // (~16k word writes, ~0.1 ms once;
    uint32_t* w = (uint32_t*)sfxEchoBuf;               //  the GP2 buffer covers it)
    for (uint16_t k = 0; k < SFX_ECHO_LEN / 2; k++) w[k] = 0;
  }
  const uint16_t d = sfxEchoDelay;
  if (d) {
    const uint16_t rd = (uint16_t)(ePos - d) & (SFX_ECHO_LEN - 1);
    const int32_t wet = sfxEchoBuf[rd];
    int32_t fbv = (wet * (int32_t)sfxEchoFb) >> 8;
    if (fbv < 0) fbv++;                                // round toward 0: a dead tail ends at 0, not -1
    const int32_t wr = out + fbv;
    sfxEchoBuf[ePos] = (int16_t)constrain(wr, (int32_t)-32767, (int32_t)32767);
    ePos = (ePos + 1) & (SFX_ECHO_LEN - 1);
    out += (wet * 3) >> 2;
  }
  // Soft knee (same idea as KEYS), AFTER the echo so dry + repeats can't
  // pass int16 either. Exactly linear below SFX_KNEE.
  const int32_t m = (out < 0) ? -out : out;
  if (m > SFX_KNEE) {
    const int32_t span = SFX_CEIL - SFX_KNEE, tk = m - SFX_KNEE;
    const int32_t y = SFX_KNEE + (span * (tk >> 4)) / ((span + tk) >> 4);
    out = (out < 0) ? -y : y;
  }
  return out;
}

// ─────────────────────────────────────────────────────────────────────
// CONTROL (core 0)
// ─────────────────────────────────────────────────────────────────────
static void sfxRecalc() {
  // DCY as a free time: 30 ms .. ~4 s (exponential), in 1024 Hz ticks
  sfxLenFree  = (uint32_t)(30.f * powf(2.f, sfxDcy / 36.f) * 1.024f);
  // RES as a free LFO period: 2 s .. ~25 ms
  sfxRateFree = (uint32_t)(2000.f * powf(2.f, -(float)sfxRes / 40.f) * 1.024f) + 1;
  sfxResV = sfxRes; sfxDcyV = sfxDcy;
  const int16_t cutO = (int16_t)(((int)sfxCut - 128) * 4);         // ±2 octaves
  sfxPoP = cutO;
  sfxHoldV = sfxHold;
  sfxPoU = (int16_t)(cutO + sfxOct * 256);
  sfxSyncV = sfxSync;
  sfxGlideV = sfxGlide;
}

// Pitch base for pad p (pitched sounds). Unpitched sounds return 0: the
// render uses its own fixed frequencies plus sfxPoU.
// `deg` scale notes above note n (in the acid key/scale)
static int16_t sfxScaleUp(int16_t n, uint8_t deg) {
  for (uint8_t k = 0; k < deg; k++) {
    int16_t c = n + 1;
    while (ch2SnapToScale(c) <= n && c < n + 13) c++;
    n = ch2SnapToScale(c);
  }
  return n;
}
// The CUT note for a keyed sound with natural note idx (key root + CUT, in scale)
static int16_t sfxCutNote(int16_t idx) {
  int16_t t = ch2Tonic() % 12; if (t < 0) t += 12;
  const int16_t root = idx - (int16_t)((((idx - t) % 12) + 12) % 12);   // key root at/below
  const int semis = ((int)sfxCut - 128) * 24 / 128;                     // ±2 octaves
  return ch2SnapToScale((int16_t)(root + semis));
}
static inline bool sfxKbd() { return sfxLatch && sfxHold; }   // pads 9-15 are keys

// Pitch base for pad p (pitched sounds). Unpitched sounds return 0: the
// render uses its own fixed frequencies plus sfxPoU. `latched` voices also
// take the keyboard's scale degree.
static uint32_t sfxBaseFor(uint8_t p, bool latched) {
  const int8_t n = SFX_NOTE[p & 7];
  if (n < 0) return 0;
  int16_t idx = (int16_t)n + sfxOct * 12;
  if (SFX_KEYED[p & 7]) {
    idx = sfxCutNote(idx);
    if (latched && sfxKbd()) idx = sfxScaleUp(idx, sfxKeyDeg);
  }
  return kyIncFor(idx);
}

// Keyboard offset for FREE-pitch latched sounds (SIREN, LASER): the same
// scale step, as a pitch offset
static void sfxKeyRecalc() {
  if (!sfxKbd() || sfxKeyDeg == 0) { sfxKeyPo = 0; return; }
  const int16_t n0 = sfxCutNote(36);
  sfxKeyPo = (int16_t)(((sfxScaleUp(n0, sfxKeyDeg) - n0) * 256) / 12);
}

// KEY mode: CUT / KEY / WALK changes re-pitch the sounding voices
static void sfxRebase() {
  for (uint8_t v = 0; v < SFX_VOICES; v++)
    if (sfxVoicePad[v] >= 0 && SFX_KEYED[sfxVoicePad[v]]) sfxV[v].baseInc = sfxBaseFor((uint8_t)sfxVoicePad[v], sfxV[v].lock);
  sfxKeyRecalc();
}

static void sfxReleasePad(uint8_t p) {
  for (uint8_t v = 0; v < SFX_VOICES; v++) if (sfxVoicePad[v] == (int8_t)p) sfxV[v].gate = false;
}
static void sfxReleaseAll() {
  for (uint8_t v = 0; v < SFX_VOICES; v++) sfxV[v].gate = false;
  sfxLatchMask = 0;
}
static void sfxKillAll() {
  for (uint8_t v = 0; v < SFX_VOICES; v++) { sfxV[v].gate = false; sfxV[v].cutSeq++; sfxVoicePad[v] = -1; }
  sfxLatchMask = 0;
}

// ─── BAR LABELS FOLLOW WHAT'S PLAYING ─────────────────────────────────
// RES / DCY labels show the most recently pressed sound that is still
// playing. sfxRecent[] = pads, most recent first. Stop the labelled sound
// (unlatch it, let go of it) and the labels move to the next most recent
// sound that is still going.
static uint8_t sfxRecent[8] = {0, 1, 2, 3, 4, 5, 6, 7};
static void sfxRecentFront(uint8_t p) {
  uint8_t k = 0; while (k < 8 && sfxRecent[k] != p) k++;
  for (; k > 0; k--) sfxRecent[k] = sfxRecent[k - 1];
  sfxRecent[0] = p;
}
static bool sfxPadPlaying(uint8_t p) {            // latched, held down, or a voice still sounding it
  if ((sfxLatchMask >> p) & 1) return true;
  if (sfxPLast[p]) return true;
  for (uint8_t v = 0; v < SFX_VOICES; v++)
    if (sfxVoicePad[v] == (int8_t)p && sfxV[v].busy && sfxV[v].gate) return true;
  return false;
}
static void sfxLabelFollow(int8_t skip) {          // labels -> most recent sound still playing
  if (sfxLastSnd != skip && sfxPadPlaying(sfxLastSnd)) return;
  for (uint8_t k = 0; k < 8; k++) {
    const uint8_t q = sfxRecent[k];
    if ((int8_t)q != skip && sfxPadPlaying(q)) {
      if (sfxLastSnd != q) { sfxLastSnd = q; sfxLabelDirty = true; }
      return;
    }
  }
}

static void sfxPadDown(uint8_t p) {
  const uint32_t now = millis();
  if (sfxLatch && ((sfxLatchMask >> p) & 1)) {          // latched: this tap stops it
    sfxLatchMask &= (uint8_t)~(1u << p);
    sfxReleasePad(p);
    sfxLabelFollow((int8_t)p);                          // labels move to what's still playing
    return;
  }
  sfxRecentFront(p);
  if (sfxLastSnd != p) { sfxLastSnd = p; sfxLabelDirty = true; }
  if (sfxMono) {
    for (uint8_t v = 0; v < SFX_VOICES; v++) { sfxV[v].gate = false; sfxV[v].cutSeq++; }
    sfxLatchMask = 0;
  }
  int8_t pick = -1;
  for (uint8_t v = 0; v < SFX_VOICES; v++)              // same sound already going: reuse
    if (sfxVoicePad[v] == (int8_t)p && sfxV[v].busy) { pick = (int8_t)v; break; }
  if (pick < 0)
    for (uint8_t v = 0; v < SFX_VOICES; v++)            // a free voice (busy lags one tick)
      if (!sfxV[v].busy && (now - sfxVoiceMs[v]) > 30) { pick = (int8_t)v; break; }
  if (pick < 0) {                                       // steal the oldest
    uint32_t oldest = 0; pick = 0;
    for (uint8_t v = 0; v < SFX_VOICES; v++)
      if ((now - sfxVoiceMs[v]) >= oldest) { oldest = now - sfxVoiceMs[v]; pick = (int8_t)v; }
  }
  SfxVoice& V = sfxV[pick];
  V.snd = p;
  V.lock = sfxLatch && sfxHold && SFX_HOLD[p];          // latched -> SYNC locks it to the drums, keys play it
  V.baseInc = sfxBaseFor(p, V.lock);
  V.gate = true;
  V.trigSeq++;
  sfxVoicePad[pick] = (int8_t)p;
  sfxVoiceMs[pick] = now;
  if (sfxLatch && sfxHold && SFX_HOLD[p]) sfxLatchMask |= (uint8_t)(1u << p);
}

static void sfxPadUp(uint8_t p) {
  if (sfxLatch && ((sfxLatchMask >> p) & 1)) return;    // latched: keeps going
  sfxReleasePad(p);
}

void sfxInit() {
  for (int i = 0; i < 256; i++) sfxExp2[i] = (uint32_t)(65536.f * (powf(2.f, i / 256.f) - 1.f));
  for (uint8_t v = 0; v < SFX_VOICES; v++) { sfxV[v].gate = false; sfxV[v].on = false; sfxV[v].busy = false; }
  sfxRecalc();
}

void sfxResetAll() {
  sfxKillAll();
  sfxEcho = 0; sfxFdbk = 1; sfxKeyDeg = 0; sfxGlide = 0; sfxSync = true; sfxHold = true; sfxMono = false; sfxLatch = false;
  sfxOct = 0; sfxCut = 128; sfxRes = 128; sfxDcy = 128; sfxLastSnd = 0;
  sfxRecalc();
  sfxFuncDirty = true; sfxBarsDirty = true; sfxLabelDirty = true;
  if (sfxMode) sfxFullDirty = true;
}

// ─── SAVE ─────────────────────────────────────────────────────────────
// SFX settings survive power-off: 16 bytes at SFX_SAVE_ADDR (main sketch).
// Same rules as the LIVE session: copied into the EEPROM RAM copy once
// unchanged for 2 s, reaching flash only when everything is stopped.
// Not saved: LATCH (it comes back OFF — nothing is latched at power-on),
// the keyboard note.
#define SFX_SAVE_VALID 0x5F
struct SfxSave {
  uint8_t valid, ver, echo, fdbk, flags, oct, cut, res, dcy, last, pad[6];
};
static_assert(sizeof(SfxSave) == 16, "SfxSave must stay 16 bytes");
// (void* on purpose: the Arduino builder writes prototypes for every
//  function near the top of the sketch, before SfxSave exists.)
static void sfxSaveBuild(void* vp) {
  SfxSave& b = *(SfxSave*)vp;
  memset(&b, 0, sizeof b);
  b.valid = SFX_SAVE_VALID; b.ver = 1;
  b.echo = sfxEcho; b.fdbk = sfxFdbk;
  b.flags = (uint8_t)((sfxSync ? 1 : 0) | (sfxHold ? 2 : 0) | (sfxMono ? 4 : 0));
  b.oct = (uint8_t)(sfxOct + 1);
  b.cut = sfxCut; b.res = sfxRes; b.dcy = sfxDcy; b.last = sfxLastSnd & 7;
  b.pad[0] = sfxGlide;                 // GLIDE (old saves have 0 here = OFF)
}
static SfxSave sfxSaved;               // what's in the EEPROM RAM copy now
void sfxLoad() {                       // setup(), via sessionLoad()
  SfxSave b; EEPROM.get(SFX_SAVE_ADDR, b);
  if (b.valid == SFX_SAVE_VALID && b.ver == 1) {
    sfxEcho = b.echo & 3; sfxFdbk = b.fdbk % 3;
    sfxSync = b.flags & 1; sfxHold = (b.flags & 2) != 0; sfxMono = (b.flags & 4) != 0;
    sfxOct = (int8_t)constrain((int)b.oct - 1, -1, 1);
    sfxCut = b.cut; sfxRes = b.res; sfxDcy = b.dcy; sfxLastSnd = b.last & 7;
    sfxGlide = b.pad[0] % 3;
    sfxRecalc();
  }
  sfxSaveBuild(&sfxSaved);
}
// core 1, from sessionService() every 250 ms. true = wrote the RAM copy.
bool sfxSaveService(uint32_t now) {
  static SfxSave cand; static uint32_t changedMs = 0; static bool pending = false;
  SfxSave cur; sfxSaveBuild(&cur);
  if (memcmp(&cur, &sfxSaved, sizeof cur) == 0) { pending = false; return false; }
  if (!pending || memcmp(&cur, &cand, sizeof cur) != 0) { cand = cur; changedMs = now; pending = true; return false; }
  if (now - changedMs < 2000) return false;
  EEPROM.put(SFX_SAVE_ADDR, cur);
  sfxSaved = cur; pending = false;
  return true;
}

// Every sequencer 16th (called from advanceStep(), right after kyStepHook):
// queue a timed grid event for core 1, stamped like the drum hits (with the
// same swing), carrying the absolute 16th number lined up with the drum bar.
void sfxStepHook() {
  static uint32_t abs16 = 0;
  if (gStepIdx == 1) abs16 = 0; else abs16++;          // first step after PLAY = bar start
  if (bmPlaying) abs16 = (abs16 & ~15u) | ((uint32_t)(bmDrumPos + 31) & 15u);   // follow the drum bar
  const uint32_t T = gEvTValid ? gEvT + gSynthSwingOffUs : micros();
  aqPush(4 /*AEV_SFX*/, T, 0, 0, abs16);
}

// Every control tick, every screen: tempo -> sync lengths and echo time
void sfxService() {
  static uint32_t last = 0;
  const uint32_t now = millis();
  if (now - last < 10) return;
  last = now;
  uint16_t tp = seq.tempo; if (tp < 20) tp = 20;
  const uint32_t s16 = 245760UL / tp;                  // samples per 16th at 16384 Hz
  const uint32_t st = s16 / SFX_CTL;
  sfxStepTicks = st ? st : 1;
  static const uint8_t ES[4] = {0, 2, 3, 4};
  static const uint8_t FB[3] = {90, 150, 205};
  uint32_t d = s16 * ES[sfxEcho & 3];
  while (d >= SFX_ECHO_LEN) d >>= 1;                   // very slow tempo: halve rather than clip
  sfxEchoDelay = (uint16_t)d;
  sfxEchoFb = FB[sfxFdbk % 3];
  if (sfxMode) sfxLabelFollow(-1);                     // labelled sound stopped? follow the next one
  {                                                    // keyed sounds follow KEY / WALK live
    static uint32_t lastK = 0;
    if (now - lastK > 100) { lastK = now; sfxRebase(); }
  }
}

void sfxEnter() {
  sfxMode = true;
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 16; i++) {
    const bool r = (digitalRead(PAD_PINS[i]) == LOW);
    sfxPLast[i] = r; sfxPAbsorb[i] = r; sfxPDeb[i] = now;  // the entry chord's pads are absorbed
  }
  sfxLayerArmed = false; sfxSynthArmed = false;
  sfxP9Pending = sfxP10Pending = sfxP11Pending = sfxP12Pending = false;
  sfxPotSnap[0] = analogRead(KY_PIN_CUT);
  sfxPotSnap[1] = analogRead(KY_PIN_RES);
  sfxPotSnap[2] = analogRead(KY_PIN_DCY);
  for (uint8_t L = 0; L < 3; L++) { sfxPotLive[L] = false; sfxPotLast[L] = sfxPotSnap[L]; }
  sfxFullDirty = true;
  rp2040.fifo.push_nb(5u);
}

static void sfxExit(bool toDrums) {
  // Held sounds stop with the screen; latched ones and one-shots carry on.
  for (uint8_t v = 0; v < SFX_VOICES; v++) {
    const int8_t p = sfxVoicePad[v];
    if (p < 0 || !((sfxLatchMask >> p) & 1)) sfxV[v].gate = false;
  }
  sfxLayerArmed = false; sfxSynthArmed = false;
  sfxMode = false;
  // Line up acid's pad state with the physical pads (no phantom press/release)
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 16; i++) {
    const bool r = (digitalRead(PAD_PINS[i]) == LOW);
    pState[i] = r; pLast[i] = r; pDeb[i] = now;
    pChord[i] = r;
    pLong[i] = false; pNoteEdit[i] = false;
  }
  if (toDrums) doModeSwitch();               // pushes its own redraw (2)
  else {
    ui.dirty = true; ui.fullDirty = true; ui.barDirty = true; ui.infoDirty = true;
    rp2040.fifo.push_nb(3u);                 // back to the acid screen
  }
}

void sfxUpdateControl() {
  const uint32_t now = millis();

  // POTS — soft takeover against the positions on entry
  {
    const int raw[3] = { analogRead(KY_PIN_CUT), analogRead(KY_PIN_RES), analogRead(KY_PIN_DCY) };
    uint8_t* const dst[3] = { &sfxCut, &sfxRes, &sfxDcy };
    bool changed = false;
    for (uint8_t L = 0; L < 3; L++) {
      if (!sfxPotLive[L]) {
        if (abs(raw[L] - sfxPotSnap[L]) > 24) { sfxPotLive[L] = true; sfxPotLast[L] = -999; }
        else continue;
      }
      if (abs(raw[L] - sfxPotLast[L]) <= KY_POT_HYST) continue;
      sfxPotLast[L] = raw[L];
      const uint8_t v = (uint8_t)(constrain(raw[L], 0, 1023) >> 2);
      if (v != *dst[L]) { *dst[L] = v; changed = true; }
    }
    if (changed) { sfxRecalc(); sfxRebase(); sfxBarsDirty = true; }   // keyboard note names refresh by themselves
  }

  // PADS
  for (uint8_t i = 0; i < 16; i++) {
    const bool r = (digitalRead(PAD_PINS[i]) == LOW);
    if (r == sfxPLast[i] || (now - sfxPDeb[i]) <= DB) continue;
    sfxPDeb[i] = now; sfxPLast[i] = r;
    if (r) {                                   // ── press
      sfxPAbsorb[i] = false;
      if (i < 8) { sfxPadDown(i); continue; }
      if (sfxKbd() && i >= 8 && i <= 14) {     // LATCH on: pads 9-15 = keyboard (scale degrees 1-7)
        sfxKeyDeg = (uint8_t)(i - 8);           // stays on this note until another key
        sfxRebase();                            // (the lit key tile refreshes by itself)
        continue;
      }
      if (i == 8 || i == 9) {                  // 9 ECHO / 10 FDBK on release, or 9+10 = DRUMS
        if (i == 8) { sfxP10Pending = false; sfxP9Pending  = !sfxPLast[9]; }
        else        { sfxP9Pending  = false; sfxP10Pending = !sfxPLast[8]; }
        if (sfxPLast[8] && sfxPLast[9] && !sfxLayerArmed) { sfxLayerArmed = true; sfxLayerArmMs = now; }
      } else if (i == 10 || i == 11) {         // 11 SYNC / 12 KEY on release, or 11+12 = ACID
        if (i == 10) { sfxP12Pending = false; sfxP11Pending = !sfxPLast[11]; }
        else         { sfxP11Pending = false; sfxP12Pending = !sfxPLast[10]; }
        if (sfxPLast[10] && sfxPLast[11] && !sfxSynthArmed) { sfxSynthArmed = true; sfxSynthArmMs = now; }
      } else if (i == 12) {                    // 13 OCT -1 / 0 / +1
        sfxOct = (sfxOct >= 1) ? -1 : (int8_t)(sfxOct + 1);
        sfxRecalc(); sfxRebase(); sfxFuncDirty = true;
      } else if (i == 13) {                    // 14 POLY / MONO
        sfxMono = !sfxMono; sfxFuncDirty = true;
      } else if (i == 14) {                    // 15 GLIDE: OFF -> SHORT -> LONG
        sfxGlide = (uint8_t)((sfxGlide + 1) % 3); sfxRecalc(); sfxFuncDirty = true;
      } else if (i == 15) {                    // 16 LATCH
        sfxLatch = !sfxLatch;
        if (!sfxLatch) sfxReleaseAll();
        sfxKeyDeg = 0; sfxKeyRecalc();          // keyboard starts / ends on the CUT note
        sfxP9Pending = sfxP10Pending = sfxP11Pending = sfxP12Pending = false;
        sfxLayerArmed = false; sfxSynthArmed = false;
        sfxFuncDirty = true;
      }
    } else {                                   // ── release
      if (sfxKbd() && i >= 8 && i <= 14) {     // keyboard key let go: the note stays
        sfxP9Pending = sfxP10Pending = sfxP11Pending = sfxP12Pending = false;
        if (sfxPAbsorb[i]) sfxPAbsorb[i] = false;
        continue;
      }
      if (i == 8) {
        if (sfxP9Pending && !sfxLayerArmed) {
          sfxEcho = (uint8_t)((sfxEcho + 1) & 3);
          if (sfxEcho == 1) sfxFlushSeq++;     // OFF -> ON: start from a clean line
          sfxFuncDirty = true;
        }
        sfxP9Pending = false;
      }
      if (i == 9) {
        if (sfxP10Pending && !sfxLayerArmed) { sfxFdbk = (uint8_t)((sfxFdbk + 1) % 3); sfxFuncDirty = true; }
        sfxP10Pending = false;
      }
      if (i == 10) {
        if (sfxP11Pending && !sfxSynthArmed) { sfxSync = !sfxSync; sfxRecalc(); sfxFuncDirty = true; }
        sfxP11Pending = false;
      }
      if (i == 11) {
        if (sfxP12Pending && !sfxSynthArmed) {          // PLAY: HOLD <-> ONE
          sfxHold = !sfxHold; sfxRecalc();
          if (!sfxHold) { sfxLatchMask = 0; }           // nothing to latch in ONE mode
          sfxFuncDirty = true;
        }
        sfxP12Pending = false;
      }
      if (sfxPAbsorb[i]) { sfxPAbsorb[i] = false; continue; }
      if (i < 8) sfxPadUp(i);
    }
  }

  // Engine switch: 9+10 held LAYER_HOLD_MS -> DRUMS; 11+12 -> ACID
  // (off while LATCH is on: those pads are keyboard keys then)
  if (sfxKbd()) { sfxLayerArmed = false; sfxSynthArmed = false; }
  if (sfxLayerArmed) {
    if (!(sfxPLast[8] && sfxPLast[9])) sfxLayerArmed = false;
    else if ((now - sfxLayerArmMs) >= LAYER_HOLD_MS) { sfxExit(true); return; }
  }
  if (sfxSynthArmed) {
    if (!(sfxPLast[10] && sfxPLast[11])) sfxSynthArmed = false;
    else if ((now - sfxSynthArmMs) >= LAYER_HOLD_MS) { sfxExit(false); return; }
  }
}

// ─────────────────────────────────────────────────────────────────────
// DRAW (core 1). Every block tops up GP2 after itself.
// ─────────────────────────────────────────────────────────────────────
#define SFX_KEY_Y  44
#define SFX_KEY_H  78
#define SFX_FN_Y   134
#define SFX_FN_H   40
#define SFX_BAR_Y  186
#define C_SFX      C_GRN
#define C_SFXDIM   0x0280                 // dark green: pad will latch
static inline int sfxTileX(uint8_t c) { return 5 + c * 39; }
static uint8_t sfxDrawnLit = 0;

static void sfxDrawKey(uint8_t p, bool lit) {
  const int x = sfxTileX(p);
  const bool latched = (sfxLatchMask >> p) & 1;
  const bool canLatch = sfxLatch && sfxHold && SFX_HOLD[p];  // LATCH on: these pads will latch
  tft.fillRoundRect(x, SFX_KEY_Y, 36, SFX_KEY_H, 4, lit ? C_SFX : (canLatch ? C_SFXDIM : C_BG));
  tft.drawRoundRect(x, SFX_KEY_Y, 36, SFX_KEY_H, 4, lit ? C_WHT : (latched ? C_SFX : C_DGR));
  tft.setTextSize(1);
  tft.setTextColor(lit ? C_BG : C_DGR);
  char n[3]; snprintf(n, sizeof n, "%d", p + 1);
  tft.setCursor(x + (36 - (int)strlen(n) * 6) / 2, SFX_KEY_Y + 6); tft.print(n);
  const char* nm = SFX_NAMES[p];
  tft.setTextColor(lit ? C_BG : C_WHT);
  tft.setCursor(x + (36 - (int)strlen(nm) * 6) / 2, SFX_KEY_Y + SFX_KEY_H / 2); tft.print(nm);
  if (latched) {
    tft.setTextColor(lit ? C_BG : C_SFX);
    tft.setCursor(x + 6, SFX_KEY_Y + SFX_KEY_H - 14); tft.print("LTCH");
  }
  bmFillDrumBuffer();
}

// Function-row tiles are cached: a tile is only redrawn when its text or
// state really changes. (Redrawing the whole row on every pot move or key
// press made the screen flash.) sfxFnForce = redraw all on the next pass.
static char sfxFnTop[8][6], sfxFnBot[8][6];
static int8_t sfxFnOn[8] = {-1,-1,-1,-1,-1,-1,-1,-1};
static bool sfxFnForce = true;
static void sfxDrawFn(uint8_t c, const char* top, const char* bot, bool on) {
  if (!sfxFnForce && sfxFnOn[c] == (int8_t)on && !strcmp(sfxFnTop[c], top) && !strcmp(sfxFnBot[c], bot)) return;
  strncpy(sfxFnTop[c], top, 5); sfxFnTop[c][5] = 0;
  strncpy(sfxFnBot[c], bot, 5); sfxFnBot[c][5] = 0;
  sfxFnOn[c] = (int8_t)on;
  const int x = sfxTileX(c);
  tft.fillRoundRect(x, SFX_FN_Y, 36, SFX_FN_H, 3, on ? C_SFX : C_BG);
  tft.drawRoundRect(x, SFX_FN_Y, 36, SFX_FN_H, 3, on ? C_SFX : C_DGR);
  tft.setTextSize(1);
  tft.setTextColor(on ? C_BG : C_DGR);
  tft.setCursor(x + (36 - (int)strlen(top) * 6) / 2, SFX_FN_Y + 8);  tft.print(top);
  tft.setTextColor(on ? C_BG : C_WHT);
  tft.setCursor(x + (36 - (int)strlen(bot) * 6) / 2, SFX_FN_Y + 24); tft.print(bot);
  bmFillDrumBuffer();
}

static const char* const SFX_PC[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static void sfxDrawFuncRow() {
  static bool wasKbd = false;
  if (sfxKbd() != wasKbd) { wasKbd = sfxKbd(); sfxFnForce = true; }   // whole row changes meaning
  if (sfxKbd()) {                              // keyboard: 7 keys + LATCH
    const int16_t n0 = sfxCutNote(36);
    for (uint8_t k = 0; k < 7; k++) {
      int16_t pc = sfxScaleUp(n0, k) % 12; if (pc < 0) pc += 12;
      sfxDrawFn(k, "KEY", SFX_PC[pc], k == sfxKeyDeg);
    }
    sfxDrawFn(7, "LTCH", "ON", true);
    sfxFnForce = false;
    return;
  }
  sfxDrawFn(0, "ECHO", SFX_ECHO_NAMES[sfxEcho & 3], sfxEcho != 0);
  sfxDrawFn(1, "FDBK", SFX_FB_NAMES[sfxFdbk % 3], false);
  sfxDrawFn(2, "SYNC", sfxSync ? "ON" : "OFF", sfxSync);
  sfxDrawFn(3, "PLAY", sfxHold ? "HOLD" : "ONE", false);
  char o[4]; snprintf(o, sizeof o, "%+d", (int)sfxOct);
  sfxDrawFn(4, "OCT", o, false);
  sfxDrawFn(5, "MODE", sfxMono ? "MONO" : "POLY", false);
  static const char* const GL[3] = {"OFF","SHRT","LONG"};
  sfxDrawFn(6, "GLID", GL[sfxGlide % 3], sfxGlide != 0);
  sfxDrawFn(7, "LTCH", sfxLatch ? "ON" : "OFF", sfxLatch);
  sfxFnForce = false;
}

static int16_t sfxBarW[3] = {-1, -1, -1};
static bool    sfxBarLive[3];
static void sfxDrawBars(bool full) {
  const uint8_t s = sfxLastSnd & 7;
  const char* const N[3] = { "PITCH", SFX_RES_LBL[s], SFX_DCY_LBL[s] };
  const uint8_t val[3] = { sfxCut, sfxRes, sfxDcy };
  for (uint8_t L = 0; L < 3; L++) {
    const int x = 6 + L * 106;
    if (full) {
      tft.fillRect(x, SFX_BAR_Y, 100, 22, C_BG);
      tft.setTextSize(1); tft.setTextColor(C_WHT);
      tft.setCursor(x, SFX_BAR_Y); tft.print(N[L]);
      tft.drawRect(x, SFX_BAR_Y + 11, 100, 9, C_DGR);
      sfxBarW[L] = -1;
    }
    const int16_t w = (int16_t)((int)val[L] * 98 / 255);
    const bool live = sfxPotLive[L];
    if (w == sfxBarW[L] && live == sfxBarLive[L]) continue;
    if (w > 0)  tft.fillRect(x + 1,     SFX_BAR_Y + 12, w,      7, live ? C_SFX : C_DGR);
    if (w < 98) tft.fillRect(x + 1 + w, SFX_BAR_Y + 12, 98 - w, 7, C_BG);
    sfxBarW[L] = w; sfxBarLive[L] = live;
    bmFillDrumBuffer();
  }
}

static uint32_t sfxHdrSig = 0xFFFFFFFFu;    // header drawn for this state (0xFFFFFFFF = force)
static void sfxDrawHeader() {
  const uint32_t sig = (uint32_t)sfxEcho | ((uint32_t)sfxFdbk << 2) | ((uint32_t)sfxSync << 4) |
                       ((uint32_t)sfxHold << 5) | ((uint32_t)(sfxOct + 1) << 6) | ((uint32_t)sfxMono << 8) |
                       ((uint32_t)(sfxLastSnd & 7) << 9);
  if (sig == sfxHdrSig) return;                 // nothing changed: no redraw, no flash
  sfxHdrSig = sig;
  tft.fillRect(0, 0, SW, 40, C_BG);
  tft.setTextSize(2); tft.setTextColor(C_SFX);
  tft.setCursor(6, 8); tft.print("SFX");
  tft.setTextSize(1); tft.setTextColor(C_WHT);
  tft.setCursor(60, 8);  tft.print("ECHO "); tft.print(SFX_ECHO_NAMES[sfxEcho & 3]);
  if (sfxEcho) { tft.print(" "); tft.print(SFX_FB_NAMES[sfxFdbk % 3]); }
  tft.setCursor(60, 20); tft.print(sfxSync ? "SYNC" : "FREE"); tft.print(sfxHold ? "  HOLD" : "  ONE");
  tft.print("  OCT "); tft.print((int)sfxOct); tft.print(sfxMono ? "  MONO" : "");
  tft.setCursor(200, 8); tft.setTextColor(C_SFX); tft.print(SFX_NAMES[sfxLastSnd & 7]);
  bmFillDrumBuffer();
}

static uint8_t sfxShade = 0xFF;                // LATCH / PLAY state the pads were shaded for
void sfxDoDraw() {
  if (sfxFullDirty) {
    sfxFullDirty = false;
    bmFillScreenFed(C_BG);
    sfxHdrSig = 0xFFFFFFFFu; sfxFnForce = true;   // screen cleared: everything must be drawn
    sfxDrawHeader();
    sfxShade = (uint8_t)(sfxLatch | (sfxHold << 1));
    const uint8_t lit = sfxLitMask | sfxLatchMask;
    for (uint8_t p = 0; p < 8; p++) sfxDrawKey(p, (lit >> p) & 1);
    sfxDrawnLit = lit;
    sfxDrawFuncRow();
    sfxDrawBars(true);
    tft.setTextSize(1); tft.setTextColor(C_DGR);
    tft.setCursor(6, 226); tft.print("hold 11+12: ACID   hold 9+10: DRUMS");
    sfxFuncDirty = false; sfxBarsDirty = false; sfxLabelDirty = false;
    bmFillDrumBuffer();
    return;
  }
  static uint32_t lastLit = 0;
  if (millis() - lastLit > 25) {
    lastLit = millis();
    const uint8_t lit = sfxLitMask | sfxLatchMask;
    static uint8_t drawnLatch = 0;
    const uint8_t lm = sfxLatchMask;
    const uint8_t ch = (uint8_t)((lit ^ sfxDrawnLit) | (lm ^ drawnLatch));
    if (ch) {
      for (uint8_t p = 0; p < 8; p++) if ((ch >> p) & 1) sfxDrawKey(p, (lit >> p) & 1);
      sfxDrawnLit = lit; drawnLatch = lm;
    }
  }
  if (sfxFuncDirty) {
    sfxFuncDirty = false; sfxDrawHeader(); sfxDrawFuncRow();
    const uint8_t sh = (uint8_t)(sfxLatch | (sfxHold << 1));
    if (sh != sfxShade) {                                    // pad shading only when it really changes
      sfxShade = sh;
      const uint8_t lit = sfxLitMask | sfxLatchMask;
      for (uint8_t p = 0; p < 8; p++) sfxDrawKey(p, (lit >> p) & 1);
      sfxDrawnLit = lit;
    }
  }
  // Keyboard: note names follow CUT and the lit key follows the pads. The
  // tile cache means only tiles that changed get drawn.
  static uint32_t lastKb = 0;
  if (sfxKbd() && (millis() - lastKb) > 40) { lastKb = millis(); sfxDrawFuncRow(); }
  if (sfxLabelDirty) { sfxLabelDirty = false; sfxBarsDirty = false; sfxDrawHeader(); sfxDrawBars(true); }
  static uint32_t lastBars = 0;
  if (sfxBarsDirty && (millis() - lastBars) > 30) { sfxBarsDirty = false; lastBars = millis(); sfxDrawBars(false); }
}
