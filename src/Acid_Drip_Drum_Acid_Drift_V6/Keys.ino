// =====================================================================
// Keys.ino — KEYS: the third synth screen. A live-played chord engine.
// =====================================================================
// Play chords or notes by hand over acid / DRIFT / drums, loop them, or
// arpeggiate them. Saved with the 4 slots and with the session.
//
// LOOPER v2 — a tap-in / tap-out looper. Records what KEYS actually
// sounded (chords / notes, LATCH included), quantised to 16ths, and plays it
// back in time on EVERY screen.
//   pad 15 REC  tap when empty  -> READY (flashing). Recording starts ON
//                                  your FIRST key (quantised to the nearest
//                                  16th): that key is step 1 of the loop.
//                                  6.4: it used to snap to the nearest BAR,
//                                  so a first key mid-bar left silent steps
//                                  at the loop's top (the REC bar ran on with
//                                  no sound). The loop still keeps its place
//                                  in the bar (kyLoopPhase, saved), so it
//                                  stays in time after a transport restart.
//                                  If nothing is playing, REC starts the
//                                  clock itself.
//               tap while REC   -> close the loop at the end of this bar:
//                                  its length = the bars you played (1-4;
//                                  it closes itself at 4).
//               tap while PLAY  -> overdub on top, right now; tap = stop it.
//               HOLD (0.7 s)    -> clear.
//   pad 9  LOOP PLAY / STOP (keeps the loop). STOP also lets go of the clock
//               if REC had to start it and nothing else is playing.
//   pad 10 BAR  which passes play: ALL / NOT4 / 1:2 / 4:4 (the screen says
//               "muted this pass" when it's skipping one).
//   Only a key you're physically HOLDING overrides the loop; LATCH doesn't.
//   The loop restarts from its top whenever the transport starts, and keeps
//   the clock running like any playing engine.
//   Stopping the transport mid-take keeps the take (rounded up to the bar).
// ARP (MODE): the held/latched chord (triad + octave) plays as a rising
//   16th-note arpeggio locked to the sequencer (free-runs at the current
//   tempo while stopped). Each note is gated for half a step.
//
// GET THERE: hold pads 11+12 to cycle the synth screens ACID -> DRIFT ->
// KEYS -> SFX -> ACID. Pads 9+10 from KEYS go to DRUMS (as from everywhere else).
//
// PADS
//   1-8   KEYS — scale degrees I II III IV V VI VII I' of the current key.
//         It uses the SAME tonal centre DRIFT uses (ch2Tonic/ch2EffScale:
//         key + walk offset + the acid pattern's centre, scale explicit or
//         inferred major/minor), so every chord is in key with acid and
//         follows KEY changes and WALK moves.
//         TRIAD / 7TH: one pad = one chord (one chord at a time; holding
//         several, the newest sounds; release falls back to the one still
//         held). NOTE: one pad = one note, 4-voice polyphonic.
//   9,10   LOOP play/stop / BAR (looper) — act on RELEASE, and only when
//          not part of the 9+10 (DRUMS) chord
//   11 VOICE  CLOSE / SMTH / WIDE — fires on RELEASE, and only if 12
//             wasn't part of it, so the 11+12 switch chord never triggers it.
//             SMTH = voice leading: each new chord picks the inversion
//             nearest the last one, so changes glide instead of jumping.
//   12 SOUND  PAD / STAB / ORGN / EPNO / MOOG — also on RELEASE (11+12 = SFX)
//             MOOG = PAD's saws through a resonant filter that sweeps up and
//             down on its own (one sweep every 2 bars, follows the tempo).
//   13 MODE   TRIAD / 7TH / NOTE / ARP
//   14 OCT    one button: steps down to -2, then back up to +2, and so on
//   15 REC    looper (see above)
//   16 LATCH  chords/notes keep sounding after release; tap the same
//             key again to stop it. Latched sound carries on if you leave
//             the screen.
// POTS (soft takeover — inert until moved, like everywhere else)
//   CUT = ATTACK  1 ms .. ~2 s (exponential). Changing SOUND resets it to
//                 that sound's own attack; the knob picks up again when moved.
//   RES = RELEASE x0.25 .. x4 of the sound's own release (and decay, which
//                 is the note length on STAB / EPNO).
//   DCY = ECHO    0 = off, then more echo: a dotted-8th (3/16) echo in time
//                 with the tempo. More = louder repeats AND a longer tail.
//                 (The KEYS volume is on the MIX page now: pads 15+16, pad 4.)
//   The low-pass is fixed fully open (TONE used to be a knob: it sounded
//   best fully up, and OCT covers the "darker/brighter" job).
//   Pins are read directly (KY_PIN_*), NOT via POT_RES/POT_DECAY: this file
//   is compiled after BeatMachine2.ino, which redefines those two swapped.
//
// AUDIO: renders on GP2 / core 1 inside bmFillDrumBufferTo(), summed with
// drums + DRIFT ahead of the bus limiter (and into the GP15 sum in sync
// mode). 4 voices x 2 oscillators, one shared 24 dB low-pass. Idle = one
// branch per voice and no filter work, so it costs nothing until played.
// Cross-core: core 0 only WRITES voice inc/gate/trigSeq and the published
// parameters; core 1 owns phases/envelopes/filter. 32-bit aligned stores
// are atomic on the M0+, and a voice picks up a new trigger by comparing
// trigSeq with the last one it saw, so no locks are needed.
// =====================================================================

#define KY_VOICES   4
#define KY_PIN_CUT  26          // same physical pins as acid's POT_CUT/RES/DECAY
#define KY_PIN_RES  27
#define KY_PIN_DCY  28
#define KY_POT_HYST 6           // ADC counts a pot must move before it's a change
#define KY_ENV_MAX  0x7FFF0000UL
#define KY_KNEE     20000       // soft knee: linear below this ...
#define KY_CEIL     29000       // ... and never above this (bus limiter ceiling is 30000)

struct KyVoice {
  volatile uint32_t inc;        // core0 -> core1: phase increment
  volatile bool     gate;       // core0 -> core1
  volatile uint8_t  trigSeq;    // core0 bumps to (re)trigger
  uint8_t  seen;                // core1: last trigSeq acted on
  uint8_t  stage;               // core1: 0 idle 1 attack 2 decay/sustain 3 release
  uint32_t ph1, ph2;            // core1
  uint32_t env;                 // core1: 0..KY_ENV_MAX
  uint32_t bright;              // core1: EPNO FM-index envelope
};
static KyVoice kyV[KY_VOICES];
static int16_t kySin[256];      // RAM sine (core 1 reads it at audio rate)

// Published synthesis parameters (core 0 computes in kyRecalc()).
volatile uint32_t kyAtkInc  = KY_ENV_MAX / 100;
volatile uint32_t kyDecK    = 64;
volatile uint32_t kySusLvl  = KY_ENV_MAX;
volatile uint32_t kyRelK    = 64;
volatile uint32_t kyBrtK    = 64;
volatile int32_t  kyFiltA   = 16000;   // Q15 one-pole coefficient (base cutoff)
volatile int32_t  kyFiltTop = 30000;   // Q15 coefficient the filter env opens to
volatile uint8_t  kyFEnvAmt = 0;
volatile uint32_t kyFEnvK   = 64;
volatile uint8_t  kyFTrig   = 0;       // bumped on every chord/note trigger
volatile uint16_t kyGainQ8  = 0;
volatile uint16_t kyTrimQ8  = 256;     // per-sound loudness match
volatile uint8_t  kySoundV  = 0;
// MOOG (sound 4): resonant sweep. Core 0 publishes the sweep range (Q15
// one-pole coefficients, tracking the chord) and the LFO step (2 bars per
// up-and-down sweep, from the tempo). Core 1 runs the LFO.
#define KY_NSND      5
#define KY_MOOG_RES  560                 // ladder feedback, Q8 (~2.2 of 4)
volatile int32_t  kyMoogLo  = 3000;
volatile int32_t  kyMoogHi  = 20000;
volatile uint32_t kyMoogLfoInc = 0;

// UI / control state (core 0 owns; core 1 only reads for drawing)
volatile bool kyMode     = false;
uint8_t  kySound     = 0;      // 0 PAD 1 STAB 2 ORGN 3 EPNO 4 MOOG
uint8_t  kyChordMode = 0;      // 0 TRIAD 1 7TH 2 NOTE 3 ARP
int8_t   kyOct       = 0;      // -2..+2
bool     kyLatch     = false;
int8_t   kyOctDir    = -1;     // OCT button walks down first, then up
uint8_t  kyVoicing   = 1;      // 0 CLOSE 1 SMTH 2 WIDE
uint8_t  kyAtk = 188, kyEnvLen = 128, kyEcho = 0;      // 0-255, pot-owned (ATTACK, RELEASE, ECHO)
#define  KY_LEVEL_FIXED 220   // the old LEVEL default; the KEYS volume itself is on the MIX page
// KEYS ECHO (6.4): own delay line, 1 s at 16384 Hz (32 KB). Core 0 publishes
// the delay (tempo), feedback and wet level; core 1 runs the line.
#define  KY_ECHO_LEN 16384    // power of two
static int16_t kyEchoBuf[KY_ECHO_LEN] __attribute__((aligned(4)));
volatile uint16_t kyEchoDelay = 0;     // samples, 0 = off
volatile uint16_t kyEchoFb    = 0;     // Q8
volatile uint16_t kyEchoWet   = 0;     // Q8
volatile uint8_t  kyEchoFlushSeq = 0;  // bumped when the echo turns on: start from a clean line
const uint8_t kyTone = 255;    // filter brightness — fixed fully open (was the CUT knob)
float    kyTrackHz = 196.0f;   // highest note of the last chord/note — the filter follows it

static const char* const KY_SND_NAMES[KY_NSND] = {"PAD","STAB","ORGN","EPNO","MOOG"};
static const char* const KY_MODE_NAMES[4] = {"TRIAD","7TH","NOTE","ARP"};
static const char* const KY_COND_NAMES[4] = {"ALL","NOT4","1:2","4:4"};

// ── LOOPER state (core 0; core 1 only reads state/pos for drawing) ─────
enum { KYL_EMPTY = 0, KYL_READY, KYL_REC, KYL_PLAY, KYL_STOP, KYL_OD };
#define KY_LOOP_MAX 64                     // 4 bars x 16 steps
#define KY_PICKUP   4                      // last 4 steps of a bar count as a pickup
volatile uint8_t kyLoopState = KYL_EMPTY;
volatile uint8_t kyLoopBars  = 0;          // 1..4 once closed
uint8_t  kyLoopCond  = 0;                  // ALL / NOT4 / 1:2 / 4:4
static bool    kyOriginSet = false, kyCloseAtBar = false;
static uint8_t kyPickOn[KY_PICKUP], kyPickOff[KY_PICKUP];   // events before bar 1 (rel -4..-1)
volatile bool  kyPosDirty = false;         // position strip under the keys
volatile uint8_t  kyLoopPos   = 0;         // step within the loop (last advanced)
volatile uint16_t kyLoopCycle = 0;         // loop passes since the loop's origin
volatile bool     kyLoopDirty = false;     // REC tile + header loop status
static uint8_t  kyLoopOnM[KY_LOOP_MAX], kyLoopOffM[KY_LOOP_MAX], kyRecMark[KY_LOOP_MAX];
static uint8_t  kyRecLastOnPos[8];
static uint16_t kyClock = 0; static bool kyClkArmed = false;
static uint16_t kyLoopOrigin = 0;
static uint8_t  kyLoopPhase  = 0;          // 6.4: 16th within the bar where the loop's step 1 sits (0-15)
static uint32_t kyStepUs = 0;
static uint32_t kyStepT  = 0;      // 6.4: IDEAL time of the last step (gStepTimeUs), for key quantising
extern volatile uint32_t gStepTimeUs;
#ifndef AUD_LAT_US
#define AUD_LAT_US 50000UL         // same as BeatMachine2.ino (GP2 output latency)
#endif
// 6.4 KEY QUANTISE FIX. Every GP2 sound (drums, DRIFT, KEYS) leaves the
// jack AUD_LAT_US (50 ms) after its step's ideal time. You play along with
// what you HEAR, so a key "on the beat" arrives ~50 ms after that step's
// time. The old rounding compared the press with the step time directly:
// 50 ms is most of half a 16th (62 ms at 120 BPM, 54 ms at 140), so keys
// played on the beat were often recorded one 16th LATE — the loop then
// sounded out against drums and DRIFT. Now the latency comes off first.
// Returns how many steps from the current one (kyClock / kyLoopPos) the
// key belongs to: -1, 0 or +1 (rarely more at very fast tempos).
static int8_t kyKeyStepOffset() {
  if (!seq.interval) return 0;
  const int32_t d  = (int32_t)(micros() - AUD_LAT_US - kyStepT);       // vs the HEARD step
  const int32_t iv = (int32_t)seq.interval;
  int32_t k = (d >= 0) ? (d + iv / 2) / iv : -((-d + iv / 2 - 1) / iv);   // round to nearest
  if (k < -2) k = -2; if (k > 2) k = 2;
  return (int8_t)k;
}
static bool     kyFromLoop = false;        // actions below come from loop playback
static int8_t   kyLoopHeldPad = -1;        // chord modes: chord the LOOP is sounding
static uint8_t  kyLoopNoteMask = 0;        // NOTE mode: notes the LOOP is sounding
static bool     kyP9Pending = false, kyP10Pending = false;
static uint32_t kyRecDownMs = 0; static bool kyRecHoldFired = false;
// ── ARP state ──
static int16_t  kyArpNotes[4]; static uint8_t kyArpN = 0, kyArpIdx = 0;
static bool     kyArpGateOn = false, kyArpJustStarted = false;
static uint32_t kyArpOffUs = 0, kyArpLastUs = 0;
static const char* const KY_VOICE_NAMES[3] = {"CLOSE","SMTH","WIDE"};
static const char* const KY_DEG_NAMES[8]  = {"I","II","III","IV","V","VI","VII","I'"};
static const char* const KY_PC_NAMES[12]  = {"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};

// Drawing handshake (core 0 sets, core 1 clears)
volatile bool     kyFullDirty = false;
volatile uint8_t  kyKeysDirty = 0;     // bit per key tile
volatile bool     kyFuncDirty = false;
volatile bool     kyBarsDirty = false;
volatile uint8_t  kyLitMask   = 0;     // keys currently sounding/held (bit per pad 1-8)
char              kyLabel[8][8];       // chord/note name per key (core 0 writes)

// Pad bookkeeping (core 0)
static bool     kyPLast[16], kyPAbsorb[16];
static uint32_t kyPDeb[16];
static int8_t   kyVoicePad[KY_VOICES] = {-1,-1,-1,-1};
static uint32_t kyVoiceAge[KY_VOICES];
static uint32_t kyAgeCtr = 0;
static uint8_t  kyHeld[8]; static uint8_t kyHeldN = 0;   // chord mode: held key stack
static int8_t   kyChordPad = -1;                          // chord mode: sounding chord's pad
static bool     kyLayerArmed = false;
static uint32_t kyLayerArmMs = 0;
static int      kyPotSnap[3];
static bool     kyPotLive[3];
static int      kyPotLast[3];
static bool     kyP11Pending = false;     // pad 11 pressed alone — act on release
static bool     kyP12Pending = false;     // pad 12 pressed alone — act on release
static bool     kySynthArmed = false;     // pads 11+12 held: back to ACID after LAYER_HOLD_MS
static uint32_t kySynthArmMs = 0;
static int16_t  kyPrev[4]; static uint8_t kyPrevN = 0;   // last voiced chord (SMTH)

// ─────────────────────────────────────────────────────────────────────
// AUDIO (core 1, RAM-resident)
// ─────────────────────────────────────────────────────────────────────
// PolyBLEP anti-aliasing. A naive saw/square jumps by the full range in one
// sample; at 16 kHz its upper harmonics fold back as inharmonic buzz
// (measured -18..-25 dB below the note on PAD, worse up the keyboard).
// PolyBLEP replaces the sample either side of each jump with a short
// polynomial ramp. Integer: t/dt is computed in Q8 with one hardware divide,
// and only on the ~2 samples per cycle that sit next to a jump.
// Returns the correction to SUBTRACT from a naive rising saw (Q15 units)
// whose discontinuity is at phase 0.
static inline int32_t __not_in_flash_func(kyBlep)(uint32_t ph, uint32_t inc) {
  const uint32_t d = inc >> 16;
  if (d == 0) return 0;
  if (ph < inc) {                              // just after the jump: 2x - x^2 - 1
    int32_t x = (int32_t)((ph >> 8) / d);      // Q8, 0..255
    return ((2 * 256 * x - x * x - 65536) >> 1);
  }
  const uint32_t back = (uint32_t)(0u - ph);   // distance to the next jump
  if (back < inc) {                            // just before it: (1 - x)^2
    int32_t x = (int32_t)((back >> 8) / d);
    int32_t u = 256 - x;
    return ((u * u) >> 1);
  }
  return 0;
}

static int32_t kyEchoTail(int32_t out);   // below: ECHO + soft knee
int32_t __not_in_flash_func(kyRenderSample)() {
  static uint8_t  fSeen = 0;
  static uint32_t fenv  = 0;
  static int32_t  lp1 = 0, lp2 = 0, lp3 = 0, lp4 = 0;
  const uint8_t snd = kySoundV;
  int32_t sum = 0;
  bool any = false;

  for (uint8_t v = 0; v < KY_VOICES; v++) {
    KyVoice& V = kyV[v];
    const uint8_t ts = V.trigSeq;
    if (ts != V.seen) {
      V.seen = ts;
      // Re-attack FROM THE CURRENT LEVEL (no reset to zero = no click when
      // a sounding voice is reassigned). Restart phase only from silence.
      if (V.stage == 0) { V.ph1 = 0; V.ph2 = 0x40000000u; V.env = 0; }
      V.stage  = 1;
      V.bright = KY_ENV_MAX;
    }
    if (V.stage == 0) continue;
    if (!V.gate && V.stage != 3) V.stage = 3;

    if (V.stage == 1) {
      uint32_t e = V.env + kyAtkInc;
      if (e >= KY_ENV_MAX || e < V.env) { e = KY_ENV_MAX; V.stage = 2; }
      V.env = e;
    } else if (V.stage == 2) {
      const uint32_t sus = kySusLvl;
      if (V.env > sus) V.env -= (((V.env - sus) >> 8) * kyDecK) >> 8;
    } else {
      V.env -= ((V.env >> 8) * kyRelK) >> 8;
      if (V.env < 0x10000u) { V.env = 0; V.stage = 0; continue; }
    }
    any = true;

    const uint32_t inc = V.inc;
    V.ph1 += inc;
    int32_t s;
    switch (snd) {
      default: { // PAD — two band-limited saws ~7 cents apart
        const uint32_t inc2 = inc + (inc >> 8);
        V.ph2 += inc2;
        int32_t a = ((int32_t)(V.ph1 >> 16) - 32768) - kyBlep(V.ph1, inc);
        int32_t b = ((int32_t)(V.ph2 >> 16) - 32768) - kyBlep(V.ph2, inc2);
        s = (a + b) >> 1;
      } break;
      case 1: {  // STAB — band-limited saw + slightly flat square, opened by the filter env
        const uint32_t inc2 = inc - (inc >> 9);
        V.ph2 += inc2;
        int32_t a = ((int32_t)(V.ph1 >> 16) - 32768) - kyBlep(V.ph1, inc);
        // square = saw(ph) - saw(ph + 1/2), each band-limited; ±32767-ish
        const uint32_t q = V.ph2 + 0x80000000u;
        int32_t sq = (((int32_t)(V.ph2 >> 16) - 32768) - kyBlep(V.ph2, inc2))
                   - (((int32_t)(q >> 16) - 32768) - kyBlep(q, inc2));
        s = (a + ((sq * 22) >> 5)) >> 1;
      } break;
      case 2: {  // ORGN — drawbars 8' + 4' + 2 2/3'
        int32_t a = kySin[V.ph1 >> 24];
        int32_t b = kySin[(V.ph1 << 1) >> 24];
        int32_t c = kySin[(V.ph1 * 3u) >> 24];
        s = ((a * 2 + b + (c >> 1)) * 9) >> 5;
      } break;
      case 3: {  // EPNO — 1:1 phase modulation, index decays (tine bark -> mellow)
        V.bright -= ((V.bright >> 8) * kyBrtK) >> 8;
        int32_t m  = kySin[V.ph1 >> 24];
        int32_t pm = m * (int32_t)(V.bright >> 17);            // up to ±5.4e8
        s = kySin[(V.ph1 + (uint32_t)(pm << 1)) >> 24];
      } break;
    }
    sum += (s * (int32_t)(V.env >> 16)) >> 15;
  }

  if (!any) {
    lp1 = lp2 = lp3 = lp4 = 0;
    if (!kyEchoDelay) return 0;                 // echo on: keep the tail running
    return kyEchoTail(0);
  }

  // Shared 24 dB low-pass (four one-poles), Q15 coefficient, plus a shared
  // filter envelope retriggered by every chord/note (STAB uses it).
  const uint8_t ft = kyFTrig;
  if (ft != fSeen) { fSeen = ft; fenv = KY_ENV_MAX; }
  int32_t a = kyFiltA;
  const uint8_t famt = kyFEnvAmt;
  if (famt) {
    fenv -= ((fenv >> 8) * kyFEnvK) >> 8;
    int32_t span = kyFiltTop - a;
    if (span > 0) a += ((span * (int32_t)(fenv >> 17)) >> 14) * famt >> 8;
  }
  if (a > 32767) a = 32767;
  sum >>= 2;                                   // 4 voices -> ±32767
  if (snd == 4) {
    // MOOG: the cutoff sweeps up and down (triangle, squared so it spends
    // longer down low), and lp4 is fed back = the ladder's resonance.
    static uint32_t mlfo = 0;
    mlfo += kyMoogLfoInc;
    const int32_t ph = (int32_t)(mlfo >> 16);
    const int32_t tri = (ph < 32768) ? ph : (65535 - ph);
    const int32_t t2 = (tri * tri) >> 15;
    const int32_t lo = kyMoogLo, hi = kyMoogHi;
    a = lo + (((hi - lo) * t2) >> 15);
    sum = sum + (sum >> 1) - ((lp4 * KY_MOOG_RES) >> 8);   // +3.5 dB makeup, minus feedback
    if (sum > 32767) sum = 32767; else if (sum < -32767) sum = -32767;
  }
  lp1 += ((sum - lp1) * a) >> 15;
  lp2 += ((lp1 - lp2) * a) >> 15;
  lp3 += ((lp2 - lp3) * a) >> 15;
  lp4 += ((lp3 - lp4) * a) >> 15;
  int32_t out = (((lp4 * (int32_t)kyGainQ8) >> 7) * (int32_t)kyTrimQ8) >> 8;
  return kyEchoTail(out);
}

// ECHO + soft knee. The echo runs before the knee, so dry + repeats can't
// pass int16 either (same order as SFX).
static int32_t __not_in_flash_func(kyEchoTail)(int32_t out) {
  static uint16_t ePos = 0;
  static uint8_t  flushSeen = 0;
  const uint8_t fsq = kyEchoFlushSeq;
  if (fsq != flushSeen) {                      // echo turned on: wipe the line (~0.1 ms once)
    flushSeen = fsq;
    uint32_t* w = (uint32_t*)kyEchoBuf;
    for (uint16_t k = 0; k < KY_ECHO_LEN / 2; k++) w[k] = 0;
  }
  const uint16_t d = kyEchoDelay;
  if (d) {
    const uint16_t rd = (uint16_t)(ePos - d) & (KY_ECHO_LEN - 1);
    const int32_t wet = kyEchoBuf[rd];
    int32_t fbv = (wet * (int32_t)kyEchoFb) >> 8;
    if (fbv < 0) fbv++;                        // round toward 0: a dead tail ends at 0
    const int32_t wr = out + fbv;
    kyEchoBuf[ePos] = (int16_t)constrain(wr, (int32_t)-32767, (int32_t)32767);
    ePos = (ePos + 1) & (KY_ECHO_LEN - 1);
    out += (wet * (int32_t)kyEchoWet) >> 8;
  }
  // SOFT KNEE (KEYS only): exactly linear below KY_KNEE, then a smooth
  // t/(1+t) curve that approaches KY_CEIL (just under the bus limiter).
  // A FIXED curve — it can't pump like a limiter. Lets ordinary chords sit
  // loud while the rare worst case (7th chord, OCT +1, TONE full) rounds off.
  const int32_t m = (out < 0) ? -out : out;
  if (m > KY_KNEE) {
    const int32_t span = KY_CEIL - KY_KNEE;
    const int32_t t = m - KY_KNEE;
    int32_t y = KY_KNEE + (int32_t)(((int64_t)span * t) / (span + t));
    out = (out < 0) ? -y : y;
  }
  return out;
}

// ─────────────────────────────────────────────────────────────────────
// CONTROL (core 0)
// ─────────────────────────────────────────────────────────────────────
struct KySoundDef { float atkMs, decTauMs, sus, relTauMs; uint8_t fenvAmt; float fenvTauMs, brtTauMs; };
static const KySoundDef KY_SND[KY_NSND] = {
  //  atk   decay  sus   rel   fenv  fenvTau brtTau
  { 280.f,   0.f, 1.0f, 600.f,   0,    0.f,   0.f },   // PAD
  {   2.f, 140.f, 0.0f,  60.f, 220,  110.f,   0.f },   // STAB
  {   6.f,   0.f, 1.0f,  45.f,   0,    0.f,   0.f },   // ORGN
  {   2.f,1100.f, 0.0f, 250.f,   0,    0.f, 260.f },   // EPNO
  {   8.f,   0.f, 1.0f, 300.f,   0,    0.f,   0.f },   // MOOG (two saws, resonant sweep)
};

static uint32_t kyKFromTau(float ms) {      // per-sample exponential factor (tau = 65536/k samples)
  if (ms <= 0.f) return 255;
  float k = 65536.f / (ms * (AUDIO_RATE / 1000.f));
  if (k < 1.f)   k = 1.f;
  if (k > 255.f) k = 255.f;
  return (uint32_t)k;
}
static int32_t kyCoefFor(float hz) {        // one-pole coefficient, Q15
  float c = 1.f - expf(-6.2831853f * hz / (float)AUDIO_RATE);
  return (int32_t)(c * 32767.f);
}

// (TONE is now fixed at 255 = fully open; the tracking below still sets the
//  cutoff relative to the chord, which keeps STAB's filter envelope musical.)
// TONE is brightness RELATIVE TO THE CHORD: cutoff = 1.5x .. ~40x the HIGHEST
// note's frequency (exponential over the whole travel), capped at 8 kHz.
// A fixed-Hz cutoff (v1: 80 Hz at the bottom) sat below the chords' own
// fundamentals, so turning TONE down just turned KEYS down. Tracking keeps
// the bottom of the knob dark-but-present in any key and octave. STAB's
// filter envelope opens to 6x wherever TONE sits.
static void kyUpdateFilter() {
  float fc = kyTrackHz * 1.5f * powf(2.f, (float)kyTone / 255.f * 4.8f);
  if (fc > 8000.f) fc = 8000.f;
  kyFiltA   = kyCoefFor(fc);
  kyFiltTop = kyCoefFor(fminf(fc * 6.f, 8000.f));
  // MOOG sweep: from the chord's top note up ~4 octaves, capped at 2.8 kHz
  // (above that the resonant ladder would need more headroom than we have).
  kyMoogLo = kyCoefFor(fminf(kyTrackHz * 0.9f, 2000.f));
  int32_t hi = kyCoefFor(fminf(kyTrackHz * 16.f, 2800.f));
  kyMoogHi = (hi > 21000) ? 21000 : hi;
}

void kyRecalc() {
  const KySoundDef& d = KY_SND[kySound % KY_NSND];
  const float s = powf(2.f, ((float)kyEnvLen - 128.f) / 64.f);   // RELEASE: x0.25 .. x4
  // ATTACK knob: 1 ms .. 2048 ms, exponential over the whole travel
  float atkSamples = powf(2.f, (float)kyAtk / 255.f * 11.f) * (AUDIO_RATE / 1000.f);
  if (atkSamples < 8.f) atkSamples = 8.f;
  kyAtkInc  = (uint32_t)((float)KY_ENV_MAX / atkSamples);
  kyDecK    = kyKFromTau(d.decTauMs * s);
  kySusLvl  = (uint32_t)(d.sus * (float)KY_ENV_MAX);
  kyRelK    = kyKFromTau(d.relTauMs * s);
  kyBrtK    = kyKFromTau(d.brtTauMs * s);
  kyFEnvAmt = d.fenvAmt;
  kyFEnvK   = kyKFromTau(d.fenvTauMs * s);
  kyUpdateFilter();
  // LEVEL (square law) x TONE makeup: +4 dB at TONE fully down, fading to
  // 0 dB by half travel, so darkening sounds darker rather than quieter.
  {
    uint32_t g = ((uint32_t)KY_LEVEL_FIXED * KY_LEVEL_FIXED) >> 8;         // fixed (volume = MIX page)
    // (not for STAB: its filter envelope already opens the sound up, so the
    //  makeup overshot — measured 40.9k peak at TONE 0 vs 28k at TONE full)
    uint32_t mk = (kyTone < 128 && d.fenvAmt == 0) ? (256u + ((128u - kyTone) * 154u) / 128u) : 256u;   // 256..410
    kyGainQ8 = (uint16_t)((g * mk) >> 8);
  }
  // Worst case (7th chord, OCT +1, TONE and LEVEL full) peaks ~28000 — just
  // under the GP2 bus limiter's 30000 ceiling. v2 trims let a PAD chord hit
  // ~82000: the limiter then clamped every waveform cycle and its gain
  // rippled at the note's own frequency — the "slight buzz" (measured -21 dB
  // distortion at default LEVEL). v3 (+4 dB, EPNO +7 dB): ordinary chords
  // now sit above the KY_KNEE soft knee's linear range only on their peaks —
  // measured colouring on a triad at full LEVEL ~ -30 dB (PAD/ORGN), EPNO
  // clean. Louder than this costs audible saturation: the 8-bit shared GP2
  // output fixes the ceiling, so extra loudness can only come from peaks.
  static const uint16_t TRIM[KY_NSND] = { 224, 253, 227, 271, 340 };   // PAD STAB ORGN EPNO MOOG
  kyTrimQ8  = TRIM[kySound % KY_NSND];
  kySoundV  = kySound % KY_NSND;
}

// The ATTACK knob value that gives this sound's own attack (log scale, as above)
static uint8_t kyAtkDefault(uint8_t snd) {
  float v = log2f(fmaxf(KY_SND[snd % KY_NSND].atkMs, 1.f)) / 11.f * 255.f;
  return (uint8_t)constrain((int)(v + 0.5f), 0, 255);
}

void kyInit() {
  for (int i = 0; i < 256; i++) kySin[i] = (int16_t)(32767.f * sinf(6.2831853f * i / 256.f));
  for (uint8_t v = 0; v < KY_VOICES; v++) { kyV[v].gate = false; kyV[v].stage = 0; kyV[v].env = 0; }
  kyAtk = kyAtkDefault(kySound);
  kyRecalc();
}

// Phase increment for a note index (same index space as acid: 24 = C3).
// noteFreq holds Hz*8 for 0..59; fold by octaves outside that.
static uint32_t kyIncFor(int16_t idx) {
  int8_t o = 0;
  while (idx > 59) { idx -= 12; o++; }
  while (idx < 0)  { idx += 12; o--; }
  uint32_t inc = (uint32_t)noteFreq[idx] * 32768u;   // Hz*2^32/AUDIO_RATE
  return (o >= 0) ? (inc << o) : (inc >> (-o));
}

static float kyHzFor(int16_t idx) {
  return (float)kyIncFor(idx) * ((float)AUDIO_RATE / 4294967296.f);
}
static void kyTrack(const int16_t* n, uint8_t c) {
  int16_t hi = n[0];                       // HIGHEST note: every chord tone passes,
  for (uint8_t i = 1; i < c; i++) if (n[i] > hi) hi = n[i];   // low TONE only removes overtones
  kyTrackHz = kyHzFor(hi);
  kyUpdateFilter();
}

// Notes for key p (0..7) in the current mode. Returns how many.
static uint8_t kyNotesFor(uint8_t p, int16_t* out) {
  uint8_t sc[12]; uint8_t L = ch2EffScale(sc);
  if (L == 0) { sc[0] = 0; L = 1; }
  int16_t t = ch2Tonic() % 12; if (t < 0) t += 12;
  const int16_t base = t + 24 + kyOct * 12;
  const uint8_t n = (kyChordMode == 1) ? 4 : (kyChordMode == 2) ? 1 : 3;   // TRIAD/ARP 3, 7TH 4, NOTE 1
  for (uint8_t k = 0; k < n; k++) {
    uint8_t deg = p + 2 * k;
    out[k] = base + (deg / L) * 12 + sc[deg % L];
  }
  return n;
}

// Chord name from the actual intervals: C Cm Cdim C+ / CM7 C7 Cm7 Cm7b5 CmM7.
static void kyMakeLabel(uint8_t p, char* dst) {
  int16_t n[4]; uint8_t c = kyNotesFor(p, n);
  const char* root = KY_PC_NAMES[((n[0] % 12) + 12) % 12];
  const char* q = "";
  if (c >= 3) {
    const int8_t i3 = n[1] - n[0], i5 = n[2] - n[0];
    const int8_t i7 = (c == 4) ? (int8_t)(n[3] - n[0]) : 0;
    const bool maj = (i3 == 4 && i5 == 7), min = (i3 == 3 && i5 == 7);
    const bool dim = (i3 == 3 && i5 == 6), aug = (i3 == 4 && i5 == 8);
    if (c == 3) q = maj ? "" : min ? "m" : dim ? "dim" : aug ? "+" : "?";
    else if (i7 == 11) q = maj ? "M7" : min ? "mM7" : aug ? "+M7" : "?7";
    else if (i7 == 10) q = maj ? "7" : min ? "m7" : dim ? "m7b5" : "?7";
    else if (i7 == 9)  q = dim ? "dim7" : "6";
    else               q = "?7";
  }
  snprintf(dst, 8, "%s%s", root, q);
}

static void kyRefreshLabels(bool force) {
  char tmp[8]; uint8_t mask = 0;
  for (uint8_t p = 0; p < 8; p++) {
    kyMakeLabel(p, tmp);
    if (force || strcmp(tmp, kyLabel[p]) != 0) { memcpy(kyLabel[p], tmp, 8); mask |= (1 << p); }
  }
  if (mask) kyKeysDirty |= mask;
}

static void kyRecEvent(bool on, uint8_t p);   // looper, below

// ── TIMING ENGINE (see AUDIO EVENT QUEUE in BeatMachine2.ino) ──────────
// KEYS voices are changed by EVENTS applied on the rendering core at their
// sample, never by writing kyV[] from core 0. Core 0 keeps its own view of
// which voices are gated (kyShGate) for voice allocation. Event payload:
//   c: bits0-1 voice, bit2 gate, bit3 retrigger, bit4 filter-env trigger,
//      bit5 new pitch (a = phase inc), bit6 ARP gate-off (b = ARP note gen)
#define KYE_GATE  0x04
#define KYE_TRIG  0x08
#define KYE_FTRIG 0x10
#define KYE_INC   0x20
#define KYE_ARPOFF 0x40
static bool     kyShGate[KY_VOICES];
static uint16_t kyArpGen = 0;          // core 0: generation of the latest ARP note
static uint16_t kyArpGenLive = 0;      // rendering core: generation of the ARP note that's sounding
extern uint32_t gEvT; extern bool gEvTValid;
extern uint32_t gSynthSwingOffUs;
// Inside a step (gEvTValid: ARP, loop playback) events take the synth swing;
// live pad presses (outside a step) play when you press them.
static inline uint32_t kyNowT() { return gEvTValid ? gEvT + gSynthSwingOffUs : micros(); }
static void kyVoiceEv(uint8_t v, bool gate, bool trig, bool ftrig, uint32_t inc, uint16_t gen, uint32_t T) {
  uint8_t c = (uint8_t)(v & 3) | (gate ? KYE_GATE : 0) | (trig ? KYE_TRIG : 0) | (ftrig ? KYE_FTRIG : 0) | (inc ? KYE_INC : 0);
  kyShGate[v & 3] = gate;
  aqPush(3 /*AEV_KY*/, T, c, gen, inc);
}
// Rendering core.
void __not_in_flash_func(kyApplyEv)(uint8_t c, uint16_t b, uint32_t a) {
  const uint8_t v = c & 3;
  if (c & KYE_ARPOFF) {                    // only if that ARP note is still the one sounding
    if (b == kyArpGenLive) kyV[v].gate = false;
    return;
  }
  if (c & KYE_INC) kyV[v].inc = a;
  kyV[v].gate = (c & KYE_GATE) != 0;
  if (c & KYE_TRIG) { kyV[v].trigSeq++; if (v == 0) kyArpGenLive = b; }
  if (c & KYE_FTRIG) kyFTrig++;
}

static void kyReleaseAll() {
  if (kyChordMode != 2 && kyChordPad >= 0) kyRecEvent(false, (uint8_t)kyChordPad);
  if (kyChordMode == 2) for (uint8_t q = 0; q < 8; q++) if ((kyLitMask >> q) & 1) kyRecEvent(false, q);
  const uint32_t T = kyNowT();
  for (uint8_t v = 0; v < KY_VOICES; v++) { kyVoiceEv(v, false, false, false, 0, 0, T); kyVoicePad[v] = -1; }
  kyChordPad = -1;
  kyArpN = 0; kyArpGateOn = false;
  kyLoopHeldPad = -1; kyLoopNoteMask = 0;
  kyLitMask = 0; kyKeysDirty = 0xFF;
}

static void kySort(int16_t* a, uint8_t c) {
  for (uint8_t i = 1; i < c; i++) { int16_t v = a[i]; int8_t j = i - 1; while (j >= 0 && a[j] > v) { a[j+1] = a[j]; j--; } a[j+1] = v; }
}
// CLOSE: root position. WIDE: root down an octave, 3rd up an octave (open).
// SMTH: of every inversion of the chord (and each an octave lower), pick
// the one whose sorted notes move least from the previous chord's. The
// candidates are always built from the root-position register, so it can't
// wander off up or down the keyboard over a long progression.
static void kyApplyVoicing(int16_t* n, uint8_t c) {
  if (c < 3) return;
  if (kyVoicing == 2) { n[0] -= 12; n[1] += 12; return; }
  if (kyVoicing != 1 || kyPrevN != c) return;
  int16_t prev[4]; memcpy(prev, kyPrev, sizeof prev); kySort(prev, c);
  int16_t best[4]; int32_t bestCost = 0x7FFFFFFF;
  for (uint8_t k = 0; k < c; k++) {
    for (int8_t sh = -12; sh <= 0; sh += 12) {
      int16_t cand[4];
      for (uint8_t i = 0; i < c; i++) cand[i] = n[i] + ((i < k) ? 12 : 0) + sh;
      kySort(cand, c);
      int32_t cost = 0;
      for (uint8_t i = 0; i < c; i++) cost += abs(cand[i] - prev[i]);
      if (cost < bestCost) { bestCost = cost; memcpy(best, cand, sizeof best); }
    }
  }
  memcpy(n, best, c * sizeof(int16_t));
}

static void kyArpFire() {
  if (!kyArpN) return;
  const int16_t note = kyArpNotes[kyArpIdx % kyArpN]; kyArpIdx++;
  const uint32_t T = kyNowT();
  if (++kyArpGen == 0) kyArpGen = 1;   // 0 = "not an ARP note" (chords) — never reuse it
  kyVoiceEv(0, true, true, true, kyIncFor(note), kyArpGen, T);
  kyVoicePad[0] = kyChordPad;
  for (uint8_t v = 1; v < KY_VOICES; v++) { kyVoiceEv(v, false, false, false, 0, 0, T); kyVoicePad[v] = -1; }
  // Gate-off half a step later, scheduled to the sample. It carries this
  // note's generation and is ignored if a newer note took the voice first.
  aqPush(3 /*AEV_KY*/, T + seq.interval / 2, (uint8_t)(0 | KYE_ARPOFF), kyArpGen, 0);
  kyShGate[0] = false;
  kyArpLastUs = micros();
  kyArpGateOn = false;
}

static void kyPlayChord(uint8_t p) {
  int16_t n[4]; uint8_t c = kyNotesFor(p, n);
  kyRecEvent(true, p);                        // (a re-press of the same chord is a new hit too)
  if (kyChordMode == 3) {                     // ARP: triad + octave, rising
    kyArpNotes[0] = n[0]; kyArpNotes[1] = n[1]; kyArpNotes[2] = n[2]; kyArpNotes[3] = n[0] + 12;
    kyArpN = 4; kyArpIdx = 0;
    kyTrack(kyArpNotes, 4);
    kyChordPad = p;
    kyArpFire();                              // first note now, the rest on the clock
    // Started by loop playback inside kyStepHook(): that same hook's ARP tick
    // must not fire a 2nd note on this step. A live press needs no skip.
    kyArpJustStarted = kyFromLoop;
    kyLoopHeldPad = kyFromLoop ? (int8_t)p : -1;
    kyLitMask = (1 << p); kyKeysDirty = 0xFF;
    return;
  }
  kyApplyVoicing(n, c);
  memcpy(kyPrev, n, sizeof kyPrev); kyPrevN = c;
  kyTrack(n, c);
  const uint32_t T = kyNowT();
  for (uint8_t v = 0; v < KY_VOICES; v++) {
    if (v < c) {
      kyVoiceEv(v, true, true, v == 0, kyIncFor(n[v]), 0, T);   // filter-env trigger once per chord
      kyVoicePad[v] = p;
    } else { kyVoiceEv(v, false, false, false, 0, 0, T); kyVoicePad[v] = -1; }
  }
  kyChordPad = p;
  kyLoopHeldPad = kyFromLoop ? (int8_t)p : -1;
  kyLitMask = (1 << p); kyKeysDirty = 0xFF;
}

static void kyNoteOn(uint8_t p) {           // NOTE mode
  int16_t n[1]; kyNotesFor(p, n);
  kyRecEvent(true, p);
  if (kyFromLoop) kyLoopNoteMask |= (1 << p); else kyLoopNoteMask &= ~(1 << p);
  kyTrack(n, 1);
  int8_t pick = -1;
  for (uint8_t v = 0; v < KY_VOICES && pick < 0; v++) if (!kyShGate[v]) pick = v;  // free (or releasing)
  if (pick < 0) {                                                                   // steal oldest
    uint32_t best = 0xFFFFFFFFu;
    for (uint8_t v = 0; v < KY_VOICES; v++) if (kyVoiceAge[v] < best) { best = kyVoiceAge[v]; pick = v; }
    if (kyVoicePad[pick] >= 0) kyLitMask &= ~(1 << kyVoicePad[pick]);
  }
  kyVoiceEv(pick, true, true, true, kyIncFor(n[0]), 0, kyNowT());
  kyVoicePad[pick] = p;
  kyVoiceAge[pick] = ++kyAgeCtr;
  kyLitMask |= (1 << p); kyKeysDirty = 0xFF;
}

static void kyNoteOff(uint8_t p) {
  if ((kyLitMask >> p) & 1) kyRecEvent(false, p);
  kyLoopNoteMask &= ~(1 << p);
  for (uint8_t v = 0; v < KY_VOICES; v++)
    if (kyVoicePad[v] == p && kyShGate[v]) { kyVoiceEv(v, false, false, false, 0, 0, kyNowT()); kyVoicePad[v] = -1; }
  kyLitMask &= ~(1 << p); kyKeysDirty |= (1 << p);
}

static bool kyPadSounding(uint8_t p) {
  for (uint8_t v = 0; v < KY_VOICES; v++) if (kyVoicePad[v] == p && kyShGate[v]) return true;
  return false;
}

static void kyKeyDown(uint8_t p) {
  if (kyChordMode == 2) {
    if (kyLatch && kyPadSounding(p)) { kyNoteOff(p); return; }
    kyNoteOn(p);
    return;
  }
  if (kyLatch && kyChordPad == p) { kyReleaseAll(); kyHeldN = 0; return; }   // tap again = stop
  for (uint8_t k = 0; k < kyHeldN; k++) if (kyHeld[k] == p) { memmove(&kyHeld[k], &kyHeld[k+1], kyHeldN - k - 1); kyHeldN--; break; }
  if (kyHeldN < 8) kyHeld[kyHeldN++] = p;
  kyPlayChord(p);
}

static void kyKeyUp(uint8_t p) {
  if (kyChordMode == 2) { if (!kyLatch) kyNoteOff(p); return; }
  for (uint8_t k = 0; k < kyHeldN; k++) if (kyHeld[k] == p) { memmove(&kyHeld[k], &kyHeld[k+1], kyHeldN - k - 1); kyHeldN--; break; }
  if (kyLatch) return;
  if (p != kyChordPad) return;
  if (kyHeldN) kyPlayChord(kyHeld[kyHeldN - 1]);     // fall back to a chord still held
  else         kyReleaseAll();
}

// ─────────────────────────────────────────────────────────────────────
// LOOPER + ARP CLOCK (core 0)
// ─────────────────────────────────────────────────────────────────────
static inline uint8_t kyLoopSteps() { return kyLoopBars ? kyLoopBars * 16 : KY_LOOP_MAX; }
static inline bool kyLoopHasData()  { return kyLoopState >= KYL_PLAY; }
static inline bool kyLoopAudible()  { return kyLoopState == KYL_PLAY || kyLoopState == KYL_OD; }
// The loop keeps the shared clock alive like any playing engine (main sketch
// checks this before stopping the clock).
bool kyLoopWantsClock() {
  return kyLoopState == KYL_READY || kyLoopState == KYL_REC || kyLoopAudible();
}

static void kyLoopClearData() {
  memset(kyLoopOnM, 0, sizeof kyLoopOnM); memset(kyLoopOffM, 0, sizeof kyLoopOffM);
  memset(kyRecMark, 0, sizeof kyRecMark);
  memset(kyPickOn, 0, sizeof kyPickOn);   memset(kyPickOff, 0, sizeof kyPickOff);
  kyOriginSet = false; kyCloseAtBar = false; kyLoopBars = 0; kyLoopPhase = 0;
}

void kyLoopResync();   // below

// Same start sequence the PLAY handlers use (main sketch), for when REC or
// LOOP PLAY needs bars and nothing else is running.
static void kyStartClock() {
  if (seq.running) return;
  seq.running = true; ch2AutoResync(); kwResync(); gPassArmed = false; gPassPartial = false; kyLoopResync();
  { extern uint32_t gStepIdx; gStepIdx = 0; }   // 6th transport-start site (was missed)
  seq.cur = seq.len - 1; gPatPos = 0;
  seq.lastUs = micros();
  syncPulse = 0;
  if (chainActive) chainTickCount = 0;
}
static void kyMaybeStopClock() {
  if (seq.running && !acidPlaying && !bmPlaying && !driftPlaying && !kyLoopWantsClock()) seq.running = false;
}

// Absolute step (in kyClock units) a sound made right now belongs to.
static int32_t kyNowAbs() {
  if (!kyClkArmed) return 0;                                   // clock just (re)started
  int32_t abs_ = (int32_t)kyClock + kyKeyStepOffset();       // nearest HEARD 16th (6.4)
  return abs_ < 0 ? 0 : abs_;
}

static void kyCloseLoop(uint8_t bars) {
  if (bars < 1) bars = 1; if (bars > 4) bars = 4;
  kyLoopBars = bars;
  const uint8_t L = bars * 16;
  for (uint8_t k = 0; k < KY_PICKUP; k++) {                    // pickups go at the loop's end
    const uint8_t pos = L - KY_PICKUP + k;
    kyLoopOnM[pos]  |= kyPickOn[k];
    kyLoopOffM[pos] |= kyPickOff[k];
  }
  for (uint8_t p = L; p < KY_LOOP_MAX; p++) { kyLoopOnM[p] = 0; kyLoopOffM[p] = 0; }
  kyCloseAtBar = false;
  kyLoopState = KYL_PLAY;
  kyLoopDirty = true; kyFuncDirty = true; kyPosDirty = true;
}

// Sound started/stopped by YOU (not by the loop) while recording.
static void kyRecEvent(bool on, uint8_t p) {
  if (kyFromLoop || p > 7) return;
  const uint8_t bit = 1 << p;
  if (kyLoopState == KYL_READY) {
    if (!on) return;
    if (!seq.running) kyStartClock();                          // stopped since REC was tapped
    // First key = step 1 of the loop (6.4). Its place in the bar is kept
    // as kyLoopPhase so the loop restarts in the same place in the bar.
    const int32_t a = kyNowAbs();
    kyLoopOrigin = (uint16_t)a;
    kyLoopPhase  = (uint8_t)(a & 15);
    kyOriginSet = true;
    kyLoopState = KYL_REC; kyLoopDirty = true; kyFuncDirty = true;
  }
  if (kyLoopState == KYL_REC) {
    const int32_t rel = kyNowAbs() - (int32_t)kyLoopOrigin;
    // rel < 0 only when the first key rounded UP to the next 16th and a
    // second key in the same instant rounded down: same step.
    if (rel >= KY_LOOP_MAX) return;
    const uint8_t pos = (uint8_t)(rel < 0 ? 0 : rel);
    if (on) { kyLoopOnM[pos] |= bit; kyLoopOffM[pos] &= ~bit; kyRecLastOnPos[p] = pos; }
    else {
      uint8_t q = pos;
      if (q == kyRecLastOnPos[p] && (kyLoopOnM[q] & bit) && q + 1 < KY_LOOP_MAX) q++;
      kyLoopOffM[q] |= bit;
    }
    return;
  }
  if (kyLoopState == KYL_OD) {
    const uint8_t L = kyLoopSteps();
    uint8_t pos = kyLoopPos; bool fwd = false;
    const int8_t k = kyKeyStepOffset();                          // nearest HEARD 16th (6.4)
    pos = (uint8_t)(((int16_t)pos + k + 4 * L) % L); fwd = (k > 0);
    if (on) { kyLoopOnM[pos] |= bit; kyLoopOffM[pos] &= ~bit; if (fwd) kyRecMark[pos] |= bit; kyRecLastOnPos[p] = pos; }
    else {
      if (pos == kyRecLastOnPos[p] && (kyLoopOnM[pos] & bit)) pos = (pos + 1) % L;
      kyLoopOffM[pos] |= bit;
    }
  }
}

// Loop playback actions. Only keys you're physically HOLDING win.
static void kyLoopOn(uint8_t p) {
  if (kyChordMode != 2 && kyHeldN > 0) return;
  kyFromLoop = true;
  if (kyChordMode == 2) kyNoteOn(p); else kyPlayChord(p);
  kyFromLoop = false;
}
static void kyLoopOff(uint8_t p) {
  kyFromLoop = true;
  if (kyChordMode == 2) { if ((kyLoopNoteMask >> p) & 1) kyNoteOff(p); }
  else if (kyLoopHeldPad == (int8_t)p && kyChordPad == (int8_t)p) kyReleaseAll();
  kyFromLoop = false;
}
static void kyLoopReleaseOwned() {
  kyFromLoop = true;
  if (kyChordMode == 2) { for (uint8_t q = 0; q < 8; q++) if ((kyLoopNoteMask >> q) & 1) kyNoteOff(q); }
  else if (kyLoopHeldPad >= 0 && kyChordPad == kyLoopHeldPad) kyReleaseAll();
  kyLoopHeldPad = -1; kyLoopNoteMask = 0;
  kyFromLoop = false;
}

static bool kyCondPass(uint16_t cyc) {
  switch (kyLoopCond & 3) {
    case 1:  return (cyc & 3) != 3;      // NOT4
    case 2:  return (cyc & 1) == 1;      // 1:2 — the 2nd of every pair
    case 3:  return (cyc & 3) == 3;      // 4:4 — every 4th pass only
    default: return true;                // ALL
  }
}

// Transport (re)start: bars count again from the first pattern start; a
// closed loop restarts from its top. A take in progress keeps going from a
// fresh bar 1 only if it hadn't started yet (READY).
void kyLoopResync() {
  kyClkArmed = false; kyClock = 0;
  kyLoopReleaseOwned();
  if (kyLoopState == KYL_OD) kyLoopState = KYL_PLAY;
  if (kyLoopHasData()) kyLoopOrigin = kyLoopPhase;   // top of the loop at its own place in bar 1
  memset(kyRecMark, 0, sizeof kyRecMark);
  kyLoopDirty = true; kyPosDirty = true;
}

static void kyLoopClear() {
  kyLoopReleaseOwned();
  kyLoopClearData();
  kyLoopState = KYL_EMPTY; kyLoopDirty = true; kyFuncDirty = true; kyPosDirty = true;
  kyMaybeStopClock();
}

static void kyRecTap() {
  switch (kyLoopState) {
    case KYL_EMPTY: kyLoopClearData(); kyLoopState = KYL_READY; kyStartClock(); break;
    case KYL_READY: kyLoopState = KYL_EMPTY; kyMaybeStopClock(); break;
    case KYL_REC:
      if (kyOriginSet && (int32_t)kyNowAbs() >= (int32_t)kyLoopOrigin) kyCloseAtBar = true;   // close at bar end
      else { kyLoopClearData(); kyLoopState = KYL_EMPTY; kyMaybeStopClock(); }               // nothing yet: cancel
      break;
    case KYL_PLAY: kyLoopState = KYL_OD; memset(kyRecMark, 0, sizeof kyRecMark); break;
    case KYL_OD:   kyLoopState = KYL_PLAY; memset(kyRecMark, 0, sizeof kyRecMark); break;
    case KYL_STOP: kyLoopState = KYL_OD; kyStartClock(); memset(kyRecMark, 0, sizeof kyRecMark); break;
  }
  kyLoopDirty = true; kyFuncDirty = true;
}

static void kyLoopPlayStop() {               // pad 9
  if (kyLoopAudible())            { kyLoopState = KYL_STOP; kyLoopReleaseOwned(); kyMaybeStopClock(); }
  else if (kyLoopState == KYL_STOP) {
    // Restart from the TOP of the loop: if the clock is already running
    // (acid/drums playing) bar 1 lands on the next bar line, so it comes
    // back in time; if not, starting the clock begins at bar 1 straight away.
    if (seq.running && kyClkArmed) {
      kyLoopOrigin = (uint16_t)(((kyClock / 16) + 1) * 16 + kyLoopPhase);
      kyLoopState = KYL_PLAY;
    } else { kyLoopState = KYL_PLAY; kyStartClock(); }
  }
  else return;
  kyLoopDirty = true; kyFuncDirty = true; kyPosDirty = true;
}

// The global 16th-step clock (from the first pattern start after PLAY) is
// the bar reference KEYS, step conditions and the drum start all share.
// Returns the index the NEXT step will have, if the clock is running+armed.
extern bool     gPatLoopStart;   // main sketch: first step of a PAT> cycle
extern uint32_t gPatPos;
bool kyClockNext(uint16_t* next) {
  if (!seq.running || !kyClkArmed) return false;
  *next = (uint16_t)(kyClock + 1);
  return true;
}

// Every sequencer step (called from advanceStep(), any screen).
void kyStepHook() {
  kyStepUs = micros(); kyStepT = gStepTimeUs;
  if (!kyClkArmed) {
    if (!gPatLoopStart) goto arp;        // wait for the riff's own beat 1 (first step of a PAT> cycle)
    kyClkArmed = true; kyClock = 0;
  } else kyClock++;

  if (kyLoopState == KYL_REC && kyOriginSet && kyClock >= kyLoopOrigin) {
    const uint16_t rel = kyClock - kyLoopOrigin;
    kyLoopPos = rel % KY_LOOP_MAX;
    kyPosDirty = true;
    if ((rel % 16) == 0 && rel > 0) {
      kyLoopDirty = true;
      if (kyCloseAtBar || rel >= KY_LOOP_MAX) kyCloseLoop((uint8_t)(rel / 16));   // plays from bar 1 right now
    }
  }
  if (kyLoopHasData() && kyClock >= kyLoopOrigin) {    // (before origin: waiting for bar 1 — silent)
    const uint8_t  L   = kyLoopSteps();
    const uint16_t rel = (uint16_t)(kyClock - kyLoopOrigin);
    const uint8_t  pos = rel % L;
    kyLoopPos = pos; kyPosDirty = true;
    if (pos == 0) {
      kyLoopCycle = rel / L;
      kyLoopDirty = true;
      if (kyLoopAudible() && !kyCondPass(kyLoopCycle)) kyLoopReleaseOwned();   // a muted pass starts silent
    } else if ((pos & 15) == 0) kyLoopDirty = true;
    if (kyLoopAudible() && kyCondPass(kyLoopCycle)) {
      const uint8_t offs = kyLoopOffM[pos];
      const uint8_t ons  = kyLoopOnM[pos] & ~kyRecMark[pos];
      for (uint8_t q = 0; q < 8; q++) if ((offs >> q) & 1) kyLoopOff(q);
      if (ons) {
        if (kyChordMode == 2) { for (uint8_t q = 0; q < 8; q++) if ((ons >> q) & 1) kyLoopOn(q); }
        else { int8_t q = 7; while (q >= 0 && !((ons >> q) & 1)) q--; kyLoopOn((uint8_t)q); }  // one chord: highest pad
      }
    }
    kyRecMark[pos] = 0;
  }
arp:
  if (kyArpN && !kyArpJustStarted) kyArpFire();
  kyArpJustStarted = false;
}

// Every control tick, any screen: ARP gate-offs, ARP while stopped, READY
// blink, and tidying up when the transport stops.
void kyService() {
  const uint32_t now = micros();
  // MOOG sweep LFO: one up-and-down sweep per 2 bars at the current tempo
  // (2^32 / (32 sixteenths x 245760/tempo samples) = tempo x 546).
  kyMoogLfoInc = (uint32_t)seq.tempo * 546u;
  // (ARP gate-offs are scheduled events now — see kyArpFire)
  if (kyArpN && !seq.running && seq.interval && (now - kyArpLastUs) >= seq.interval) kyArpFire();
  static uint32_t blinkMs = 0;
  if (kyLoopState == KYL_READY && (millis() - blinkMs) > 300) { blinkMs = millis(); kyLoopDirty = true; }
  static bool wasRunning = false;
  if (wasRunning && !seq.running) {
    kyLoopReleaseOwned();
    if (kyLoopState == KYL_REC) {                    // keep the take, rounded up to the bar
      if (kyOriginSet && kyClock > kyLoopOrigin) kyCloseLoop((uint8_t)((kyClock - kyLoopOrigin + 15) / 16));
      else { kyLoopClearData(); kyLoopState = KYL_READY; }
    }
    if (kyLoopState == KYL_OD) kyLoopState = KYL_PLAY;
    kyLoopDirty = true; kyFuncDirty = true;
  }
  wasRunning = seq.running;
}

// ─────────────────────────────────────────────────────────────────────
// SLOT SAVE / LOAD — KEYS rides along with acid / DRIFT / drums in the 4
// numbered slots (saveAllToSlot / loadAllFromSlot in the main sketch).
// Own region after everything else (KY_SLOT_BASE); old saves simply have no
// KEYS block there (invalid marker), so loading them leaves KEYS as it is.
// ─────────────────────────────────────────────────────────────────────
#define KY_SLOT_VALID 0x4B
#define KY_SLOT_BASE  2112
struct KySlot {
  uint8_t valid;
  uint8_t sound, mode; int8_t oct; uint8_t voicing, latch;
  uint8_t atk, rel, lvl, cond;
  uint8_t bars;          // 0 = no loop
  uint8_t playing;       // loop was playing when saved
  uint8_t onM[KY_LOOP_MAX], offM[KY_LOOP_MAX];
};
#define KY_SLOT_ADDR(s) (KY_SLOT_BASE + (s) * (int)sizeof(KySlot))
static_assert(sizeof(KySlot) == 140, "KySlot size changed - recheck EEPROM_SIZE");
static_assert(KY_SLOT_BASE >= CH2AUTOX_ADDR(5), "KEYS slots overlap the DRIFT REC blocks");
static_assert(KY_SLOT_ADDR(4) <= EEPROM_SIZE, "KEYS slots overrun EEPROM_SIZE");
bool kySlotHasData[4] = {false, false, false, false};

void kyCheckSlots() {
  for (uint8_t s = 0; s < 4; s++) { uint8_t v; EEPROM.get(KY_SLOT_ADDR(s), v); kySlotHasData[s] = (v == KY_SLOT_VALID); }
}

// Fill / apply split out for the LIVE session block (main sketch).
void kySlotFill(KySlot& b) {
  memset(&b, 0, sizeof b);
  b.valid = KY_SLOT_VALID;
  b.sound = kySound; b.mode = kyChordMode; b.oct = kyOct; b.voicing = kyVoicing; b.latch = kyLatch;
  b.atk = kyAtk; b.rel = kyEnvLen; b.lvl = kyEcho; b.cond = (uint8_t)(kyLoopCond | 0x80);
  if (kyLoopHasData()) {
    b.bars = (uint8_t)(kyLoopBars | (kyLoopPhase << 4));   // 6.4: bits 4-7 = phase (old saves: 0)
    b.playing = kyLoopAudible() ? 1 : 0;
    memcpy(b.onM, kyLoopOnM, sizeof b.onM); memcpy(b.offM, kyLoopOffM, sizeof b.offM);
  }
}
void kySavePatch(uint8_t slot) {
  if (slot >= 4) return;
  KySlot b;
  kySlotFill(b);
  EEPROM.put(KY_SLOT_ADDR(slot), b);
  kySlotHasData[slot] = true;
}

// SESSION (main sketch): KEYS sound settings remembered across power cycles
// (not the loop — that stays in the slots).
void kySessionGet(uint8_t* b) {
  b[0] = kySound; b[1] = kyChordMode; b[2] = (uint8_t)kyOct; b[3] = kyVoicing; b[4] = kyLatch ? 1 : 0;
  b[5] = kyAtk; b[6] = kyEnvLen; b[7] = kyEcho; b[8] = (uint8_t)(kyLoopCond | 0x80);
}
void kySessionSet(const uint8_t* b) {
  kySound = b[0] % KY_NSND; kyChordMode = b[1] & 3; kyOct = constrain((int8_t)b[2], -2, 2);
  kyVoicing = b[3] % 3; kyLatch = b[4] != 0;
  kyAtk = b[5]; kyEnvLen = b[6]; kyEcho = (b[8] & 0x80) ? b[7] : 0; kyLoopCond = b[8] & 3;
  kyRecalc(); kyRefreshLabels(true);
}

// Call BEFORE the main sketch decides whether the shared clock should run
// (loadAllFromSlot does): a loop saved playing comes back playing.
void kySlotApply(const KySlot& b);
void kyLoadPatch(uint8_t slot) {
  if (slot >= 4 || !kySlotHasData[slot]) return;
  KySlot b;
  EEPROM.get(KY_SLOT_ADDR(slot), b);
  if (b.valid != KY_SLOT_VALID) return;
  kySlotApply(b);
}
void kySlotApply(const KySlot& b) {
  kyLoopReleaseOwned();
  kyReleaseAll(); kyHeldN = 0;
  kySound = b.sound % KY_NSND; kyChordMode = b.mode & 3; kyOct = constrain(b.oct, -2, 2);
  kyVoicing = b.voicing % 3; kyLatch = b.latch != 0;
  kyAtk = b.atk; kyEnvLen = b.rel; kyEcho = (b.cond & 0x80) ? b.lvl : 0; kyLoopCond = b.cond & 3;   // bit 7: lvl = ECHO (6.4+)
  kyLoopClearData();
  if ((b.bars & 15) >= 1 && (b.bars & 15) <= 4) {
    memcpy(kyLoopOnM, b.onM, sizeof kyLoopOnM); memcpy(kyLoopOffM, b.offM, sizeof kyLoopOffM);
    kyLoopBars  = b.bars & 15;
    kyLoopPhase = b.bars >> 4;
    kyLoopState = b.playing ? KYL_PLAY : KYL_STOP;
    // In time with what's already running: bar 1 on the next bar line.
    // (If the clock is about to START, kyLoopResync() puts bar 1 at its top.)
    kyLoopOrigin = (seq.running && kyClkArmed) ? (uint16_t)(((kyClock / 16) + 1) * 16 + kyLoopPhase) : kyLoopPhase;
  } else kyLoopState = KYL_EMPTY;
  kyPrevN = 0;
  kyRecalc(); kyRefreshLabels(true);
  for (uint8_t L = 0; L < 3; L++) { kyPotLive[L] = false; kyPotSnap[L] = (L == 0) ? analogRead(KY_PIN_CUT) : (L == 1) ? analogRead(KY_PIN_RES) : analogRead(KY_PIN_DCY); }
  kyLoopDirty = true; kyPosDirty = true; kyFuncDirty = true; kyBarsDirty = true;
  if (kyMode) kyFullDirty = true;
}

// UNDO (main sketch, pads 7+8+1): like kyLiveGet, but the loop keeps its play state.
void kyUndoGet(uint8_t* p) {
  KySlot b; kySlotFill(b);
  memcpy(p, &b, sizeof b);
}

// LIVE session (main sketch): KEYS sound + settings + loop, stored stopped.
void kyLiveGet(uint8_t* p) {
  KySlot b; kySlotFill(b); b.playing = 0;
  memcpy(p, &b, sizeof b);
}
void kyLiveSet(const uint8_t* p) {
  KySlot b; memcpy(&b, p, sizeof b);
  if (b.valid != KY_SLOT_VALID) return;
  kySlotApply(b);
}

// RESET ALL (main sketch fullSessionReset): KEYS back to its power-on defaults,
// loop cleared. The 4 save slots are not touched.
void kyResetAll() {
  kyLoopReleaseOwned();
  kyReleaseAll(); kyHeldN = 0;
  kyLoopClearData(); kyLoopState = KYL_EMPTY;
  kySound = 0; kyChordMode = 0; kyOct = 0; kyOctDir = -1; kyVoicing = 1; kyLatch = false;
  kyAtk = kyAtkDefault(0); kyEnvLen = 128; kyEcho = 0; kyLoopCond = 0;
  kyPrevN = 0;
  kyRecalc(); kyRefreshLabels(true);
  kyLoopDirty = true; kyPosDirty = true; kyFuncDirty = true; kyBarsDirty = true;
  if (kyMode) kyFullDirty = true;
}

// Line up acid's pad state with the physical pads so the screen we hand
// back to doesn't see a phantom press/release (same trick doModeSwitch uses).
static void kyHandPadsToAcid() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 16; i++) {
    bool r = (digitalRead(PAD_PINS[i]) == LOW);
    pState[i] = r; pLast[i] = r; pDeb[i] = now;
    pChord[i] = r;            // a held pad's release is absorbed
    pLong[i] = false; pNoteEdit[i] = false;
  }
}

void kyEnter() {
  kyMode = true;
  uint32_t now = millis();
  for (uint8_t i = 0; i < 16; i++) {
    bool r = (digitalRead(PAD_PINS[i]) == LOW);
    kyPLast[i] = r; kyPAbsorb[i] = r; kyPDeb[i] = now;     // the entry chord's pads are absorbed
  }
  kyHeldN = 0; kyLayerArmed = false; kySynthArmed = false;
  kyPotSnap[0] = analogRead(KY_PIN_CUT);
  kyPotSnap[1] = analogRead(KY_PIN_RES);          // NOT reversed (tested: CW = longer)
  kyPotSnap[2] = analogRead(KY_PIN_DCY);
  for (uint8_t L = 0; L < 3; L++) { kyPotLive[L] = false; kyPotLast[L] = kyPotSnap[L]; }
  kyP11Pending = false; kyP12Pending = false; kyP9Pending = false; kyP10Pending = false; kyRecHoldFired = true;
  kyRefreshLabels(true);
  kyFullDirty = true;
  rp2040.fifo.push_nb(4u);
}

// to: 0 = ACID, 1 = DRUMS, 2 = SFX (6.3: 11+12 from KEYS goes on to SFX)
static void kyExitTo(uint8_t to) {
  // Live-held sound stops with the screen; latched or LOOP-owned sound
  // carries on (the loop keeps playing on every screen).
  if (!kyLatch && kyLoopHeldPad < 0 && !kyLoopNoteMask) kyReleaseAll();
  kyHeldN = 0; kyLayerArmed = false; kySynthArmed = false;
  kyMode = false;
  if (to == 2) { sfxEnter(); return; }       // SFX absorbs the held pads itself; pushes redraw (5)
  const bool toDrums = (to == 1);
  kyHandPadsToAcid();
  if (toDrums) doModeSwitch();               // pushes its own redraw (2)
  else {
    ui.dirty = true; ui.fullDirty = true; ui.barDirty = true; ui.infoDirty = true;
    rp2040.fifo.push_nb(3u);                 // back to the acid screen
  }
}
static void kyExit(bool toDrums) { kyExitTo(toDrums ? 1 : 0); }

// KEYS ECHO: tempo + the ECHO pot -> delay, feedback and wet level.
// Every control tick, every screen (main sketch, next to sfxService()).
// ECHO 0..7 = off. Above that, more = louder repeats AND more feedback.
void kyEchoService() {
  static uint32_t last = 0;
  const uint32_t now = millis();
  if (now - last < 10) return;
  last = now;
  const uint8_t e = kyEcho;
  if (e < 8) { kyEchoDelay = 0; return; }
  uint16_t tp = seq.tempo; if (tp < 20) tp = 20;
  uint32_t d = (245760UL / tp) * 3;            // 3/16 (dotted 8th) at 16384 Hz
  while (d >= KY_ECHO_LEN) d >>= 1;            // very slow tempo: halve rather than clip
  kyEchoFb  = (uint16_t)(40 + (((uint32_t)e * 150) >> 8));   // 40..186 (0.16..0.73)
  kyEchoWet = (uint16_t)(64 + (((uint32_t)e * 128) >> 8));   // 64..191 (0.25..0.75)
  if (!kyEchoDelay) kyEchoFlushSeq++;          // off -> on: start from a clean line
  kyEchoDelay = (uint16_t)d;
}

void kyUpdateControl() {
  const uint32_t now = millis();

  // POTS — soft takeover against the positions on entry
  {
    const int raw[3] = { analogRead(KY_PIN_CUT), analogRead(KY_PIN_RES), analogRead(KY_PIN_DCY) };
    uint8_t* const dst[3] = { &kyAtk, &kyEnvLen, &kyEcho };
    bool changed = false;
    for (uint8_t L = 0; L < 3; L++) {
      if (!kyPotLive[L]) {
        if (abs(raw[L] - kyPotSnap[L]) > 24) { kyPotLive[L] = true; kyPotLast[L] = -999; }
        else continue;
      }
      // Hysteresis: ADC wobble of a count or two used to flip the >>2 value
      // every few ms, re-running kyRecalc and redrawing the bars constantly.
      if (abs(raw[L] - kyPotLast[L]) <= KY_POT_HYST) continue;
      kyPotLast[L] = raw[L];
      uint8_t v = (uint8_t)(constrain(raw[L], 0, 1023) >> 2);
      if (v != *dst[L]) { *dst[L] = v; changed = true; }
    }
    if (changed) { kyRecalc(); kyBarsDirty = true; }
  }

  // PADS
  for (uint8_t i = 0; i < 16; i++) {
    bool r = (digitalRead(PAD_PINS[i]) == LOW);
    if (r == kyPLast[i] || (now - kyPDeb[i]) <= DB) continue;
    kyPDeb[i] = now; kyPLast[i] = r;
    if (r) {                                   // ── press
      kyPAbsorb[i] = false;
      if (i < 8) { kyKeyDown(i); continue; }
      switch (i) {
        case 8: case 9:                        // pads 9/10: LOOP/BAR on release, or 9+10 = DRUMS
          if (i == 8) { kyP10Pending = false; kyP9Pending  = !kyPLast[9]; }
          else        { kyP9Pending  = false; kyP10Pending = !kyPLast[8]; }
          if (kyPLast[8] && kyPLast[9] && !kyLayerArmed) { kyLayerArmed = true; kyLayerArmMs = now; }
          break;
        case 10: case 11:                      // pads 11/12: VOICE/SOUND on release, or 11+12 = ACID
          if (i == 10) { kyP12Pending = false; kyP11Pending = !kyPLast[11]; }
          else         { kyP11Pending = false; kyP12Pending = !kyPLast[10]; }
          if (kyPLast[10] && kyPLast[11] && !kySynthArmed) { kySynthArmed = true; kySynthArmMs = now; }
          break;
        case 12: kyChordMode = (kyChordMode + 1) % 4; kyReleaseAll(); kyHeldN = 0;
                 kyRefreshLabels(true); kyFuncDirty = true; break;
        case 13:                               // pad 14: OCT, down to -2 then up to +2
          if (kyOct + kyOctDir > 2 || kyOct + kyOctDir < -2) kyOctDir = -kyOctDir;
          kyOct += kyOctDir;
          kyRefreshLabels(true); kyFuncDirty = true; break;
        case 14: kyRecTap(); kyRecDownMs = now; kyRecHoldFired = false; break;   // pad 15: REC (hold = clear)
        case 15: kyLatch = !kyLatch; if (!kyLatch) { kyReleaseAll(); kyHeldN = 0; } kyFuncDirty = true; break;
        default: break;
      }
    } else {                                   // ── release
      if (i == 10) {
        if (kyP11Pending && !kySynthArmed) { kyVoicing = (kyVoicing + 1) % 3; kyPrevN = 0; kyFuncDirty = true; }
        kyP11Pending = false;
      }
      if (i == 11) {                           // pad 12: SOUND
        if (kyP12Pending && !kySynthArmed) {
          kySound = (kySound + 1) % KY_NSND;
          kyAtk = kyAtkDefault(kySound);                                   // each sound's own attack...
          kyPotLive[0] = false; kyPotSnap[0] = analogRead(KY_PIN_CUT);     // ...until CUT is moved
          kyRecalc(); kyFuncDirty = true; kyBarsDirty = true;
        }
        kyP12Pending = false;
      }
      if (i == 8) {                            // pad 9: LOOP play/stop
        if (kyP9Pending && !kyLayerArmed) kyLoopPlayStop();
        kyP9Pending = false;
      }
      if (i == 9) {                            // pad 10: BAR condition
        if (kyP10Pending && !kyLayerArmed) { kyLoopCond = (kyLoopCond + 1) & 3; kyFuncDirty = true; }
        kyP10Pending = false;
      }
      if (kyPAbsorb[i]) { kyPAbsorb[i] = false; continue; }
      if (i < 8) kyKeyUp(i);
    }
  }

  // REC held -> clear the loop
  if (kyPLast[14] && !kyRecHoldFired && (now - kyRecDownMs) >= 700) { kyRecHoldFired = true; kyLoopClear(); }

  // Engine switch: 9+10 held LAYER_HOLD_MS -> DRUMS; 11+12 -> SFX
  if (kyLayerArmed) {
    if (!(kyPLast[8] && kyPLast[9])) kyLayerArmed = false;
    else if ((now - kyLayerArmMs) >= LAYER_HOLD_MS) {
      kyLayerArmed = false; kySynthArmed = false;
      kyExit(true);
      return;
    }
  }
  if (kySynthArmed) {
    if (!(kyPLast[10] && kyPLast[11])) kySynthArmed = false;
    else if ((now - kySynthArmMs) >= LAYER_HOLD_MS) {
      kySynthArmed = false; kyLayerArmed = false;
      kyExitTo(2);                           // KEYS -> SFX
      return;
    }
  }

  // Chord names follow KEY / WALK / the acid pattern's centre live
  static uint32_t lastLbl = 0;
  if (now - lastLbl > 200) { lastLbl = now; kyRefreshLabels(false); }
}

// ─────────────────────────────────────────────────────────────────────
// DRAW (core 1). Every block tops up GP2 after itself.
// ─────────────────────────────────────────────────────────────────────
#define KY_KEY_Y   44
#define KY_KEY_H   78
#define KY_FN_Y    134
#define KY_FN_H    40
#define KY_BAR_Y   186
static inline int kyTileX(uint8_t c) { return 5 + c * 39; }

static void kyDrawKey(uint8_t p) {
  const int x = kyTileX(p);
  const bool lit = (kyLitMask >> p) & 1;
  tft.fillRoundRect(x, KY_KEY_Y, 36, KY_KEY_H, 4, lit ? C_MGN : C_BG);
  tft.drawRoundRect(x, KY_KEY_Y, 36, KY_KEY_H, 4, lit ? C_WHT : C_DGR);
  tft.setTextSize(1);
  tft.setTextColor(lit ? C_BG : C_DGR);
  const char* dn = KY_DEG_NAMES[p];
  tft.setCursor(x + (36 - (int)strlen(dn) * 6) / 2, KY_KEY_Y + 6); tft.print(dn);
  char lbl[8]; memcpy(lbl, kyLabel[p], 8); lbl[7] = 0;   // up to 6 chars ("Bbm7b5") = 36 px at size 1
  const int len = strlen(lbl);
  const int sz  = (len <= 3) ? 2 : 1;
  tft.setTextSize(sz);
  tft.setTextColor(lit ? C_BG : C_WHT);
  tft.setCursor(x + (36 - len * 6 * sz) / 2, KY_KEY_Y + KY_KEY_H / 2 - 4 * sz + 4);
  tft.print(lbl);
  tft.setTextSize(1);
  bmFillDrumBuffer();
}

static void kyDrawFnC(uint8_t c, const char* top, const char* bot, bool on, uint16_t col) {
  const int x = kyTileX(c);
  tft.fillRoundRect(x, KY_FN_Y, 36, KY_FN_H, 3, on ? col : C_BG);
  tft.drawRoundRect(x, KY_FN_Y, 36, KY_FN_H, 3, on ? col : C_DGR);
  tft.setTextSize(1);
  tft.setTextColor(on ? C_BG : C_DGR);
  tft.setCursor(x + (36 - (int)strlen(top) * 6) / 2, KY_FN_Y + 8);  tft.print(top);
  tft.setTextColor(on ? C_BG : C_WHT);
  tft.setCursor(x + (36 - (int)strlen(bot) * 6) / 2, KY_FN_Y + 24); tft.print(bot);
  bmFillDrumBuffer();
}
static void kyDrawFn(uint8_t c, const char* top, const char* bot, bool on) { kyDrawFnC(c, top, bot, on, C_CYN); }

static void kyDrawRecTile() {
  const uint8_t st = kyLoopState;
  char bot[8] = "--"; uint16_t col = C_DGR; bool on = false;
  switch (st) {
    case KYL_READY: strcpy(bot, "READY"); col = C_RED; on = ((millis() / 300) & 1); break;
    case KYL_REC:   snprintf(bot, sizeof bot, "REC %d", (int)(kyLoopPos / 16 + 1)); col = C_RED; on = true; break;
    case KYL_PLAY:  strcpy(bot, "PLAY"); col = C_GRN; on = true; break;
    case KYL_STOP:  strcpy(bot, "STOP"); break;
    case KYL_OD:    strcpy(bot, "ODUB"); col = C_AMB; on = true; break;
    default: break;
  }
  kyDrawFnC(6, "REC", bot, on, col);
}

static void kyDrawLoopTile() {
  const uint8_t st = kyLoopState;
  const char* bot = kyLoopAudible() ? "PLAY" : (st == KYL_STOP) ? "STOP" : "--";
  kyDrawFnC(0, "LOOP", bot, kyLoopAudible(), C_GRN);
}

static void kyDrawLoopStatus() {               // header, right side
  tft.fillRect(190, 4, SW - 190, 30, C_BG);
  tft.setTextSize(1);
  const uint8_t st = kyLoopState;
  tft.setTextColor(st == KYL_EMPTY ? C_DGR : C_WHT);
  tft.setCursor(190, 8);
  if (st == KYL_EMPTY)      tft.print("LOOP empty - tap REC");
  else if (st == KYL_READY) tft.print("play a key to record");
  else if (st == KYL_REC)   { tft.print("REC bar "); tft.print(kyLoopPos / 16 + 1); tft.print(kyCloseAtBar ? " closing" : " (tap REC=end)"); }
  else { tft.print("LOOP "); tft.print((int)kyLoopBars); tft.print(kyLoopBars == 1 ? " bar  " : " bars "); tft.print(KY_COND_NAMES[kyLoopCond & 3]); }
  if (st >= KYL_PLAY) {
    tft.setCursor(190, 20);
    if (st == KYL_STOP) tft.print("stopped");
    else { tft.print("bar "); tft.print(kyLoopPos / 16 + 1); tft.print("/"); tft.print((int)kyLoopBars);
           if (!kyCondPass(kyLoopCycle)) { tft.setTextColor(C_YEL); tft.print(" muted this pass"); } }
  }
  bmFillDrumBuffer();
}

// Thin position strip under the keys: bar ticks + progress.
#define KY_POS_Y  (KY_KEY_Y + KY_KEY_H + 3)
static void kyDrawPos(bool full) {
  static int lastX = -1;
  const int x0 = 5, W = 309;
  const uint8_t st = kyLoopState;
  const bool show = (st == KYL_REC && kyOriginSet) || kyLoopHasData();
  if (!show) { if (full || lastX >= 0) tft.fillRect(x0, KY_POS_Y, W, 4, C_BG); lastX = -1; return; }
  const uint8_t L = (st == KYL_REC) ? KY_LOOP_MAX : kyLoopSteps();
  const int x = x0 + (int)((uint32_t)(kyLoopPos + 1) * W / L);
  const uint16_t col = (st == KYL_REC || st == KYL_OD) ? C_RED : (st == KYL_STOP) ? C_DGR : C_GRN;
  if (full || lastX < 0 || x < lastX) {          // wrap or first draw: repaint the track
    tft.fillRect(x0, KY_POS_Y, W, 4, C_BG);
    tft.drawFastHLine(x0, KY_POS_Y + 3, W, C_DGR);
    for (uint8_t b = 1; b < L / 16; b++) tft.drawFastVLine(x0 + b * 16 * W / L, KY_POS_Y, 4, C_WHT);
    lastX = x0;
  }
  if (x > lastX) tft.fillRect(lastX, KY_POS_Y, x - lastX, 3, col);
  lastX = x;
  bmFillDrumBuffer();
}

static void kyDrawFuncRow() {
  kyDrawLoopTile();
  kyDrawFn(1, "BAR", KY_COND_NAMES[kyLoopCond & 3], false);
  kyDrawFn(2, "VOIC", KY_VOICE_NAMES[kyVoicing % 3], false);
  kyDrawFn(3, "SND", KY_SND_NAMES[kySound % KY_NSND], false);
  kyDrawFn(4, "MODE", KY_MODE_NAMES[kyChordMode & 3], false);
  char o[6]; snprintf(o, sizeof o, "%+d%c", (int)kyOct, (kyOctDir < 0) ? 'v' : '^');
  kyDrawFn(5, "OCT", o, false);
  kyDrawRecTile();
  kyDrawFn(7, "LTCH", kyLatch ? "ON" : "OFF", kyLatch);
}

// Labels + frames only on a full redraw; after that just the bar fill, and
// only when its width or live-colour changed — painted over in place (filled
// part, then empty part), never cleared first, so there's nothing to flash.
static int16_t kyBarW[3] = {-1,-1,-1};
static bool    kyBarLive[3];
static void kyDrawBars(bool full) {
  static const char* const N[3] = {"ATTACK","RELEASE","ECHO"};
  const uint8_t val[3] = { kyAtk, kyEnvLen, kyEcho };
  for (uint8_t L = 0; L < 3; L++) {
    const int x = 6 + L * 106;
    if (full) {
      tft.fillRect(x, KY_BAR_Y, 100, 22, C_BG);
      tft.setTextSize(1); tft.setTextColor(C_WHT);
      tft.setCursor(x, KY_BAR_Y); tft.print(N[L]);
      tft.drawRect(x, KY_BAR_Y + 11, 100, 9, C_DGR);
      kyBarW[L] = -1;
    }
    const int16_t w = (int16_t)((int)val[L] * 98 / 255);
    const bool live = kyPotLive[L];
    if (w == kyBarW[L] && live == kyBarLive[L]) continue;
    if (w > 0)  tft.fillRect(x + 1,     KY_BAR_Y + 12, w,      7, live ? C_MGN : C_DGR);
    if (w < 98) tft.fillRect(x + 1 + w, KY_BAR_Y + 12, 98 - w, 7, C_BG);
    kyBarW[L] = w; kyBarLive[L] = live;
    bmFillDrumBuffer();
  }
}

static void kyDrawHeader() {
  tft.fillRect(0, 0, SW, 40, C_BG);
  tft.setTextSize(2); tft.setTextColor(C_MGN);
  tft.setCursor(6, 8); tft.print("KEYS");
  tft.setTextSize(1); tft.setTextColor(C_WHT);
  tft.fillRect(70, 8, 48, 20, C_BG);
  tft.setCursor(70, 8);  tft.print(KY_SND_NAMES[kySound % KY_NSND]);
  tft.setCursor(70, 20); tft.print(KY_MODE_NAMES[kyChordMode & 3]);
  tft.fillRect(120, 8, 64, 20, C_BG);
  tft.setCursor(120, 8); tft.print("OCT "); tft.print((int)kyOct);
  tft.setCursor(120, 20); tft.print(KY_VOICE_NAMES[kyVoicing % 3]);
  if (kyLatch) { tft.setCursor(156, 20); tft.print("LTCH"); }
  bmFillDrumBuffer();
  kyDrawLoopStatus();
}

void kyDoDraw() {
  if (kyFullDirty) {
    kyFullDirty = false;
    bmFillScreenFed(C_BG);
    kyDrawHeader();
    for (uint8_t p = 0; p < 8; p++) kyDrawKey(p);
    kyDrawFuncRow();
    kyDrawBars(true);
    tft.setTextSize(1); tft.setTextColor(C_DGR);
    tft.setCursor(6, 226); tft.print("hold 11+12: SFX   hold 9+10: DRUMS");
    kyDrawPos(true);
    kyKeysDirty = 0; kyFuncDirty = false; kyBarsDirty = false; kyLoopDirty = false; kyPosDirty = false;
    bmFillDrumBuffer();
    return;
  }
  uint8_t km = kyKeysDirty;
  if (km) {
    kyKeysDirty = 0;
    for (uint8_t p = 0; p < 8; p++) if ((km >> p) & 1) kyDrawKey(p);
  }
  if (kyFuncDirty) { kyFuncDirty = false; kyLoopDirty = false; kyDrawHeader(); kyDrawFuncRow(); }
  else if (kyLoopDirty) { kyLoopDirty = false; kyDrawLoopStatus(); kyDrawRecTile(); kyDrawLoopTile(); }
  if (kyPosDirty) { kyPosDirty = false; kyDrawPos(false); }
  static uint32_t lastBars = 0;
  if (kyBarsDirty && (millis() - lastBars) > 30) { kyBarsDirty = false; lastBars = millis(); kyDrawBars(false); }
}
