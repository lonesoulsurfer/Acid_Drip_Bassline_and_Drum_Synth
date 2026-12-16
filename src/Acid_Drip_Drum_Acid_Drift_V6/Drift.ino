// =====================================================================
// Drift.ino — the DRIFT (channel 2) synth voice.
// =====================================================================
// The 16 engines (SND1 + SND2), each with a per-engine AMOUNT, a level
// match across engines (CH2_LVL_Q8), echo and reverb. Renders on GP2 /
// core 1 inside BeatMachine2.ino's bmFillDrumBufferTo(), summed with the
// drums and KEYS. That GP2 group meets acid (GP15) at the PCB's mix node;
// the level pot sets the GP2 group's level, MIX EDIT sets each engine's.
//
// CORE OWNERSHIP — the one rule that matters here.
// The echo and reverb state inside ch2RenderSample() is function-local
// statics. They are safe only because exactly ONE core ever calls this
// function in a session:
//  - normally (and always on the V6 board): bmFillDrumBufferTo(), core 1;
//  - V5 board in SYNC mode only: updateAudio(), core 0 — GP2 is the sync
//    line then, so GP2 audio is never started and core 1 never calls it.
// The choice is made once per boot, so there is no handoff and nothing to
// synchronise.
// Note the indices are all masked (& (CH2_ECHO_LEN - 1) and friends), so
// even if that ever changed again, the worst case would be a click from
// stale/mixed state, not an out-of-range write.
//
// Externs are declared explicitly below rather than leaning on Arduino's
// tab concatenation order for the VARIABLES. One ordering dependency does
// remain and can't be removed with an extern: the Ch2VerbBufs TYPE is
// defined in the main sketch. That is safe — Arduino always concatenates
// the main .ino first — but if the verb buffers ever move, the struct
// definition has to stay ahead of this tab.
// =====================================================================

extern uint8_t  ch2Sound;                     // 0-15, selected engine — see CH2_SND_NAMES
extern uint8_t  ch2Amount;                    // 0-255, live per-engine character knob (DCY pot)
extern volatile uint32_t ch2Phase;
extern volatile uint32_t ch2PhaseInc;
extern volatile uint16_t ch2Env;
extern volatile uint16_t ch2EnvM;
extern volatile uint32_t ch2DetuneRatioQ16;   // Q16 second-voice ratio — DTSQR + UNISN + SAW
extern volatile uint16_t ch2ClickCount;       // CLICK: noise-burst samples remaining
extern volatile uint8_t  ch2NoiseIdx;         // CLICK + NOIZ: running index into noisetable[]
extern int16_t  ch2EchoBuf[];                 // ECHO delay line (CH2_ECHO_LEN samples, power of 2)
extern volatile uint16_t ch2EchoDelay;        // ECHO delay in samples, 0 = off
extern volatile uint8_t  ch2EchoFb;           // ECHO feedback, Q8
extern Ch2VerbBufs ch2VerbBufs;               // VERB comb/allpass delay lines (~4.9KB)
extern volatile uint8_t  ch2VerbFbQ8;         // VERB comb feedback (room size), Q8
extern volatile uint8_t  ch2VerbWetQ8;        // VERB wet mix, Q8; 0 = off
extern const uint8_t sinetable[256];
extern const uint8_t noisetable[64];
// ── New small persistent state for SND2's engines (8-15). Each is reset
// on trigger in triggerCh2Pulse() — see the reset block there. Same cost
// class as CLICK's ch2ClickCount/ch2NoiseIdx pair above; ARPG is the
// priciest (needs its own phase accumulator, since the shared ch2Phase
// always advances at the trigger-time rate for every engine uniformly).
extern volatile uint8_t  ch2SubDivFlip;       // SUBDIV: divide-by-2 flip-flop (1 bit, stored as a byte)
extern volatile int16_t  ch2CrushHold;        // CRUSH: currently-held sample value
extern volatile uint8_t  ch2CrushCtr;         // CRUSH: samples remaining before the next hold
extern volatile uint32_t ch2ArpgPhase;        // ARPG: its own phase accumulator (see case 12)
extern volatile uint8_t  ch2ArpgStep;         // ARPG: which of the 3 ratios is current (0-2)
extern volatile uint16_t ch2ArpgCtr;         // ARPG: samples remaining at the current step
extern volatile uint16_t ch2GongIdx;          // GONG: independent FM-index decay (own multiplier, not ch2EnvM)
extern volatile uint32_t ch2NoiseLfsr;        // xorshift32 noise state (PLUK excitation seed)
extern volatile uint16_t ch2KsDelayQ8;        // PLUK: string period in samples, Q8 (core 0 writes)
extern volatile bool     ch2KsPluck;          // PLUK: core 0 raises on trigger, core 1 builds the excitation
extern volatile int16_t  ch2NoiseLp;          // NOIZ: one-pole lowpass state
extern volatile uint32_t ch2NoisePhase;       // NOIZ: pitched LFSR clock accumulator
extern volatile uint32_t ch2VowP1;            // VOWEL: formant-1 phase (absolute Hz)
extern volatile uint32_t ch2VowP2;            // VOWEL: formant-2 phase
extern volatile uint32_t ch2GatePhase;        // GATE: free-running chop phase
extern volatile uint16_t ch2ClickLen;         // CLICK: burst length this note
extern volatile uint32_t ch2Phase2;           // DTSQR / UNISN: voice 2 accumulator
extern volatile uint32_t ch2Phase3;           // UNISN: voice 3 accumulator

// Ring buffer sizing: capacity stays deep (bmPWM.setBuffers below) so it
// can absorb one specific atomic, un-interspersable stall — the mode-switch
// screen wipes and long redraws. Screen wipes are now BANDED via
// bmFillScreenFed() (fills threaded between 24px strips), so no draw path
// needs a deep prefill any more. Normal calls keep only a SMALL backlog
// topped up: filling to capacity (the original behavior) meant every
// trigger — ch2 or drum — sat behind ~500ms of already-queued audio,
// which was ch2's step-timing bug AND the post-mode-switch drum stumble.
// bmFillDrumBufferMax() survives for exactly ONE case: EEPROM.commit(),
// whose flash-sector erase stalls BOTH cores and genuinely cannot have
// fills threaded through it. Everything else tops up to BM_BUF_TARGET.
// UNITS FIX: PWMAudio::availableForWrite() does NOT return samples. It
// returns _arb->available() * 4 — free 32-bit ring-buffer WORDS times 4
// (see arduino-pico PWMAudio.cpp). In mono mode each write(int16_t)
// duplicates the sample into both halves of ONE 32-bit word, so:
//     1 sample written  =  1 word consumed  =  availableForWrite() -4
// An empty 64x128 ring therefore reports 8192*4 = 32768, not 8192.
// The old constants treated availableForWrite() as sample counts, so
// "top up to 512" actually kept 8192-(7680/4) = 6272 samples (~383ms)
// queued — ~3 sixteenth-steps at 120 BPM, which was the entire cause of
// ch2 pulses sounding 3 steps after the pad they were programmed on.
// DRIFT (ch2) output trim. DRIFT is back on GP2, additively summed with
// drums in bmFillDrumBufferTo() (BeatMachine2.ino) — same output path
// drums use, so the relevant reference for THIS trim is drums, not acid.
// (It briefly fed updateAudio()/GP15 alongside acid instead, digitally
// mixed in software; moved back to GP2 so the PCB's physical mix pot has
// a real, separate DRIFT signal to blend against acid on GP15 — see the
// DRIFT OUTPUT comment in the main sketch, near ch2SynthMode's
// declaration.) DRIFT renders to ~full int16 (softclip ±32600); this
// scales it before summing with the drum bus. The value below (240/256,
// tuned against acid under the brief GP15-mixing arrangement) hasn't been
// re-validated against drums specifically since moving back — worth
// ear-checking DRIFT-vs-drums balance on the GP2 bus itself, independent
// of the mix pot, next time you're on hardware. Applied AFTER the
// softclip so echo/verb ratios and saturation stay put — only the jack
// level moves. TUNING KNOB vs drums: louder 200 ≈ -2.2dB, 224, 256 = full;
// quieter 128 ≈ -6dB, 96 ≈ -8.5dB.
#define CH2_OUT_LEVEL_Q8  240

// PER-ENGINE LEVEL MATCH (Dec 2026). Measured on the host (A-weighted RMS of
// an 8-note line, decay mid, echo/verb off) the 16 engines spread over ~12 dB
// — PLUK and VOWEL ~9 dB down, PWM 3 dB up, CRUSH/SAW/VOWEL falling as AMT
// rises — so swapping sounds live jumped in level. Each engine gets a Q8 gain
// at AMT 0 / 64 / 128 / 192 / 255 (blended in between) that lands it on the common
// level (-17 dB here). Boosts are capped at +9.5 dB (PLUK's attack then leans
// on the soft clip a little — by design, it's a pluck). Applied before echo/
// verb/soft-clip, so those behave the same for every engine.
static const int16_t __not_in_flash("audiotables") CH2_LVL_Q8[16][5] = {
  { 257,  289,  319,  330,  322},   //  0 SUBSIN
  { 173,  189,  221,  264,  292},   //  1 DTSQR  (6.4 real detune, re-matched by sim)
  { 257,  257,  257,  253,  228},   //  2 FMBEL
  { 257,  325,  338,  260,  197},   //  3 RINGM
  { 257,  257,  257,  256,  256},   //  4 CLICK
  { 257,  245,  231,  229,  254},   //  5 FOLDR
  { 177,  169,  169,  174,  191},   //  6 PWM
  { 256,  263,  307,  384,  459},   //  7 UNISN  (6.4 3 voices, re-matched by sim)
  { 282,  325,  371,  410,  440},   //  8 SAW
  { 325,  324,  322,  315,  306},   //  9 SUBDIV
  { 764,  764,  764,  764,  764},   // 10 PLUK
  { 604,  688,  751,  764,  764},   // 11 VOWEL
  { 257,  256,  256,  250,  228},   // 12 ARPG
  { 254,  251,  250,  253,  252},   // 13 GONG
  { 254,  273,  528,  764,  764},   // 14 CRUSH
  { 257,  272,  296,  315,  332},   // 15 GATE
};

// ── CH2 (DRIFT) sample render ──────────────────────────────────────
// Extracted from bmFillDrumBufferTo() as a standalone function. Returns
// one sample (post echo/verb/softclip/DRIFT output-trim). Reads the ch2*
// globals; the echo/verb position statics inside belong to whichever
// SINGLE core calls this function — see the CORE OWNERSHIP note at the
// top of this file. Today, and for the whole session every session,
// that's core 1 (bmFillDrumBufferTo(), the only call site). If DRIFT is
// ever routed back to GP15/core 0 as it briefly was in the past, this
// comment and the one at the top of the file both need updating BEFORE
// any second call site is added — the statics are not safe to touch
// from two cores at once.
// __not_in_flash_func: this is audio-critical, and on its current GP2
// route it runs on core 1 — the same core that owns all TFT/SPI. A
// flash-resident render competes with drawing traffic for XIP, misses the
// GP2 deadline and the ring buffer underruns. updateAudio() carries this
// same attribute for exactly this reason; see the note there.
int32_t __not_in_flash_func(ch2RenderSample)(){
  // AMT, smoothed per sample (~4 ms). It changes at control rate (256 Hz) from
  // the pot, REC playback and SWEL; used raw, every change was a small step in
  // the waveform = zipper/crackle while turning (SAW detune, RING mix, PLUK
  // tone, VOWEL formants...). Stage-based uses (FOLDR drive, CRUSH bits)
  // still step, by design, but no longer chatter thanks to pot hysteresis.
  static uint16_t ch2AmtQ8 = 128u << 8;
  // (Dec 2026: ~4 ms -> ~16 ms, >>6 -> >>8. A REC take starting, or recorded
  //  motion looping back to its start, jumps AMT in one go — at 4 ms that
  //  still clicked; 16 ms rounds it off and is still instant to the hand.)
  ch2AmtQ8 = (uint16_t)(ch2AmtQ8 + ((((int32_t)ch2Amount << 8) - (int32_t)ch2AmtQ8) >> 8));
  const uint8_t ch2AmtS = (uint8_t)(ch2AmtQ8 >> 8);

  int32_t mix = 0;
      // Second synth voice — 8 selectable engines (ch2Sound), all built on
      // the same single phase-accumulator + decay-envelope skeleton so
      // adding an engine never costs more than a table lookup or two.
      // Summed with drums and KEYS on GP2 by the caller (they share the
      // output; nothing here displaces the drums).
      if(ch2Env){
        int16_t s16 = 0;
        switch(ch2Sound){
          case 0: {  // SUBSIN — sub sine + ch2AmtS-blended octave-up sine.
                     // Blend caps at 50/50 (>>9, not >>8) on purpose: the
                     // engine is called SUB — the octave adds shimmer on
                     // top of the foundation, it never replaces it.
            int16_t v1 = (int16_t)sinetable[ch2Phase >> 24] - 128;
            int16_t v2 = (int16_t)sinetable[(uint32_t)(ch2Phase << 1) >> 24] - 128;
            s16 = (int16_t)(v1 + (((int32_t)(v2 - v1) * ch2AmtS) >> 9));
            break;
          }
          case 1: {  // DTSQR — TWO detuned squares, summed and halved.
                     // 6.4: RES (AMT) sets the detune, 0 to ~60 cents
                     // (square law: fine chorus low, wide at the top),
                     // and voice 2's start phase (0 .. 1/4 cycle).
                     // AMT 0 = one plain square.
                     //
                     // Voice 2 used to be ch2Phase * ratio. ch2Phase wraps
                     // every cycle, so voice 2 was HARD-SYNCED to voice 1:
                     // it never drifted, never beat, and the knob only
                     // moved a small glitch. That is why RES did nothing.
                     // Voice 2 now has its own accumulator (ch2Phase2,
                     // start phase set in ch2ApplyStaged).
            const uint32_t det = ((uint32_t)ch2AmtS * ch2AmtS * 2313UL) / 65025UL;   // Q16, ~60 cents
            ch2Phase2 += (uint32_t)(((uint64_t)ch2PhaseInc * (65536UL + det)) >> 16);
            int16_t v1 = (ch2Phase  < 0x80000000UL) ? 127 : -128;
            int16_t v2 = (ch2Phase2 < 0x80000000UL) ? 127 : -128;
            s16 = (int16_t)((v1 + v2) >> 1);
            break;
          }
          case 2: {  // FMBEL — 2-op FM bell: sine carrier, sine modulator at a
                     // fixed 3.5:1 ratio, index scaled by ch2AmtS and by
                     // the envelope itself so it brightens on attack and
                     // mellows into the tail — classic FM-bell behaviour.
            uint32_t modPhase = (uint32_t)(((uint64_t)ch2Phase * 7ULL) >> 1);  // x3.5
            int16_t  modS     = (int16_t)sinetable[modPhase >> 24] - 128;
            // Index CONTINUOUS in AMT (Dec 2026). It was 8 + (AMT >> 5): the FM
            // depth DOUBLED at each of 8 steps, so sweeping AMT — or playing a
            // recorded sweep — lurched through 8 distinct timbres. Same range
            // (x2^8 .. ~x2^15), now interpolated between the doublings.
            const uint32_t xI   = (uint32_t)ch2AmtS * 7u;                // 0..1785
            const uint32_t base = 1u << (8 + (xI >> 8));                 // 2^8 .. 2^14
            const int32_t  mult = (int32_t)(base + ((base * (xI & 255u)) >> 8));   // .. ~2^15
            uint32_t carrierPhase = ch2Phase + (uint32_t)(((int32_t)modS * (ch2Env >> 8)) * mult);
            s16 = (int16_t)sinetable[carrierPhase >> 24] - 128;
            break;
          }
          case 3: {  // RINGM — ring mod: sine carrier x square at an
                     // inharmonic ~2.8:1 ratio for a clangy/cowbell-ish
                     // metallic tone. ch2AmtS is wet/dry, plain sine (0)
                     // up to full clang (255).
            uint32_t ringPhase = (uint32_t)(((uint64_t)ch2Phase * 179ULL) >> 6);  // x~2.797
            int16_t  carrier   = (int16_t)sinetable[ch2Phase >> 24] - 128;
            int16_t  ring      = (ringPhase < 0x80000000UL) ? carrier : (int16_t)(-carrier);
            s16 = (int16_t)(carrier + (((int32_t)(ring - carrier) * ch2AmtS) >> 8));
            break;
          }
          case 4: {  // CLICK — sub sine plus a noise-burst attack.
                     // 6.4: RES sets the burst length, 2 samples (a tick)
                     // to ~24 ms (a chiff), square law, set at trigger.
                     // The burst is full level and fades out over its
                     // length. It was 1-24 samples (max 1.5 ms) at half
                     // level, so RES did almost nothing. White noise from
                     // the xorshift (PLUK's, reseeded every note) instead
                     // of the 64-entry table, which repeats as a 256 Hz
                     // tone on a long burst.
            s16 = (int16_t)sinetable[ch2Phase >> 24] - 128;
            if(ch2ClickCount){
              uint32_t r = ch2NoiseLfsr; r ^= r << 13; r ^= r >> 17; r ^= r << 5; ch2NoiseLfsr = r;
              int32_t n = (int32_t)(int8_t)(r >> 24);
              n = (n * (int32_t)ch2ClickCount) / (int32_t)ch2ClickLen;       // fade out
              s16 = (int16_t)constrain((int32_t)s16 + n, (int32_t)-128, (int32_t)127);
              ch2ClickCount--;
            }
            break;
          }
          case 5: {  // FOLDR — wavefolded sine: drive it past full-scale,
                     // then fold back in, adding odd harmonics/growl.
                     // ch2AmtS sets the drive amount (1x..8x).
            int32_t base  = (int16_t)sinetable[ch2Phase >> 24] - 128;
            // Drive CONTINUOUS (Dec 2026): it was 1 + (AMT >> 5), whole steps 1..8,
            // so a sweep (or a recorded one) jumped between 8 fold patterns.
            int32_t driveQ8 = 256 + (int32_t)ch2AmtS * 7;    // 1x .. ~8x
            int32_t d     = (base * driveQ8) >> 8;
            while(d >  127) d =  254 - d;
            // Reflection around -128 is -256 - d. The previous -258 - d
            // had a FIXED POINT at d = -129 (maps to itself, still below
            // the exit threshold) — an infinite loop that hard-locked
            // core 1 (audio + display dead, no watchdog) whenever
            // base*drive hit exactly -129, e.g. sine value -43 at
            // drive 3 (ch2AmtS 64-95). Reachable every cycle at that
            // pot position.
            while(d < -128) d = -256 - d;
            s16 = (int16_t)d;
            break;
          }
          case 6: {  // PWM — envelope-swept duty. ch2AmtS sets the base
                     // width (~12%..~62%); the envelope adds up to ~25%
                     // on top, so every pulse opens wide at the attack
                     // and narrows as it decays — the movement that makes
                     // PWM PWM, per hit, no LFO state needed. Sum can
                     // reach ~87% duty at max pot + full attack; duty
                     // above 50% mirrors below, so extremes just thin
                     // out symmetrically. No uint32 overflow: max thresh
                     // 0x9F800000 + 0x3FFF0000 < 2^32.
            uint32_t thresh = 0x20000000UL + ((uint32_t)ch2AmtS << 23)
                            + ((uint32_t)(ch2Env >> 2) << 16);
            s16 = (ch2Phase < thresh) ? 127 : -128;
            break;
          }
          case 7: {  // UNISN — three sines: root, one detuned up, one
                     // down (6.4, was two). RES (AMT) sets the spread,
                     // 0 to +-60 cents, square law. AMT 0 = one pure sine.
                     // Own accumulators for voices 2/3 — see DTSQR for
                     // why ch2Phase * ratio never detuned anything.
            const uint32_t det = ((uint32_t)ch2AmtS * ch2AmtS * 2313UL) / 65025UL;
            ch2Phase2 += (uint32_t)(((uint64_t)ch2PhaseInc * (65536UL + det)) >> 16);
            ch2Phase3 += (uint32_t)(((uint64_t)ch2PhaseInc * (65536UL - det)) >> 16);
            int16_t v1 = (int16_t)sinetable[ch2Phase  >> 24] - 128;
            int16_t v2 = (int16_t)sinetable[ch2Phase2 >> 24] - 128;
            int16_t v3 = (int16_t)sinetable[ch2Phase3 >> 24] - 128;
            s16 = (int16_t)((2 * v1 + v2 + v3) >> 2);
            break;
          }
          // ── SND2 (engines 8-15) — see CH2_SND_NAMES for the full index
          // reference. Same skeleton as 0-7 above: phase accumulator +
          // shared decay envelope, ch2AmtS as the one live character
          // knob. New persistent state, where an engine needed it, is
          // declared at the top of this file and reset in
          // triggerCh2Pulse() — see that reset block for the full list.
          case 8: {  // SAW — two ramps summed. ch2AmtS now sets the DETUNE
                     // SPREAD directly (0 to ~50 cents) at a fixed 50/50
                     // blend, which is what the WDTH label always promised.
                     //
                     // It previously crossfaded between two saws whose
                     // spread came from ch2DetuneRatioQ16 — derived from
                     // ch2DetuneCents, which the RES pot only writes while
                     // engines 1 or 7 (DTSQR/UNISN) are selected. On SAW the
                     // RES pot drives ch2AmtS instead, so the detune was
                     // frozen at whatever was last dialled on a DIFFERENT
                     // engine (18 cents from boot). Invisible hidden state
                     // deciding how the engine sounds.
                     //
                     // The phase offset scales with amount too: at 0 both
                     // ramps are phase-identical so you get a genuinely pure
                     // single saw, and at max they sit a quarter cycle apart
                     // for instant thickness. DTSQR needs its fixed 90-degree
                     // offset because a short note ends before slow beating
                     // develops; here the offset arrives WITH the detune, so
                     // both effects grow together off one knob.
            uint32_t detR   = 65536UL + (((uint32_t)ch2AmtS * 1893UL) >> 8);
            uint32_t offset = (uint32_t)ch2AmtS << 22;      // 0 .. ~1/4 cycle
            uint32_t phase2 = (uint32_t)(((uint64_t)ch2Phase * detR) >> 16) + offset;
            int16_t v1 = (int16_t)(ch2Phase >> 24) - 128;
            int16_t v2 = (int16_t)(phase2   >> 24) - 128;
            s16 = (int16_t)((v1 + v2) >> 1);
            break;
          }
          case 9: {  // SUBDIV — TRUE sub-octave square, one octave below
                     // the root: a divide-by-2 flip-flop (ch2SubDivFlip)
                     // toggled each time ch2Phase wraps. NOT the same as
                     // reading a lower phase bit — a bit off a free-running
                     // counter is always a MULTIPLE of the fundamental,
                     // never a sub-multiple, so a true divide-by-2 needs
                     // this one bit of persistent state.
                     //
                     // The sub is the FOUNDATION and is always present;
                     // ch2AmtS adds the root square on top (octaver-pedal
                     // stack), it does NOT crossfade to it. The previous
                     // version blended a sine against the sub, which meant
                     // amount=0 was a bare sine — measurably IDENTICAL to
                     // SUBSIN at its own zero (spectral correlation 1.00),
                     // and still 0.98 at half travel. Two engines sharing
                     // most of a knob's travel is why this didn't feel
                     // distinct. Now amount=0 is a pure sub square, which
                     // nothing else here produces.
                     //
                     // Levels: sub 92 + root max (72*255)>>9 = 35 → peak
                     // 127, so the stack fills the sample range without
                     // clipping into bmSoftClip on its own.
            if (ch2Phase < ch2PhaseInc) ch2SubDivFlip ^= 1;
            int16_t sub  = ch2SubDivFlip ? 92 : -92;
            int16_t root = (ch2Phase < 0x80000000UL) ? 72 : -72;
            s16 = (int16_t)(sub + (((int32_t)root * ch2AmtS) >> 9));
            break;
          }
          case 10: {  // PLUK — Karplus-Strong plucked string (replaced NOIZ).
                      // A burst of filtered noise circulates in a delay line
                      // one period long; a 2-tap average in the loop damps
                      // the highs each pass, so it decays like a real string
                      // (bright attack, mellow tail, higher notes die faster).
                      // ch2AmtS (RES pot, "TONE") = how bright the pluck is,
                      // soft thumb -> hard pick; it shapes the excitation
                      // only, so it can never detune the string.
                      //
                      // Tuning: fractional delay (Q8, linear interpolation)
                      // minus the averager's half sample. Simulated within
                      // 4 cents of target across the whole range; notes above
                      // 1.6kHz are plucked an octave (or two) lower, because
                      // a 6-8 sample loop can't hold pitch (they went up to
                      // 170 cents flat). See triggerCh2Pulse().
                      //
                      // All state is static here: single-core ownership,
                      // same rule as echo/verb (see top of file). Core 0 only
                      // writes ch2KsDelayQ8 then raises ch2KsPluck; the
                      // excitation itself is built HERE, so core 0 never
                      // touches the buffer this loop is reading.
            static int16_t ksBuf[256];      // 256 = uint8_t index wrap, never change
            static uint8_t ksW = 0;
            static int32_t ksPrev = 0, ksDc = 0;
            uint16_t dq = ch2KsDelayQ8;
            uint8_t  di = (uint8_t)(dq >> 8), fr = (uint8_t)dq;
            if (ch2KsPluck) {
              ch2KsPluck = false;
              uint32_t r  = ch2NoiseLfsr | 1;
              int32_t  lp = 0;
              int32_t  k  = 24 + (((int32_t)ch2AmtS * 232) >> 8);   // excitation brightness
              int32_t  rt = 0; while ((rt + 1) * (rt + 1) <= k) rt++;  // isqrt(k), <=16 iterations
              int32_t  g  = 3029 / rt;                                   // make-up: dark plucks as loud as bright
              for (uint16_t i = 0; i < 256; i++) {
                r ^= r << 13; r ^= r >> 17; r ^= r << 5;
                int32_t raw = (int32_t)(int8_t)(r >> 24) << 6;            // Q6, +-8128
                lp += ((raw - lp) * k) >> 8;
                ksBuf[i] = (int16_t)constrain((lp * g) >> 8, (int32_t)-8128, (int32_t)8128);
              }
              ch2NoiseLfsr = r;
              ksW = 0; ksPrev = 0;
              // Remove DC from the part that actually circulates (the di+2
              // samples behind the write index) — a KS loop preserves DC.
              int32_t sum = 0;
              for (uint16_t j = 0; j < (uint16_t)di + 2; j++) sum += ksBuf[(uint8_t)(255 - j)];
              int32_t m = sum / ((int32_t)di + 2);
              for (uint16_t i = 0; i < 256; i++) ksBuf[i] = (int16_t)(ksBuf[i] - m);
            }
            uint8_t r0 = (uint8_t)(ksW - di), r1 = (uint8_t)(r0 - 1);
            int32_t a = ksBuf[r0], b = ksBuf[r1];
            int32_t v = a + (((b - a) * (int32_t)fr + 128) >> 8);   // fractional delay
            int32_t y = (v + ksPrev + 1) >> 1;                     // loop damping (+0.5 sample)
            ksPrev = v;
            y = (y * 65405 + 32768) >> 16;                         // loop gain ~0.998
            ksBuf[ksW++] = (int16_t)y;
            ksDc += (y - ksDc) >> 8;                               // ~10Hz DC blocker on the output only
            s16 = (int16_t)((y - ksDc + 32) >> 6);
            break;
          }
          case 11: {  // VOWEL — true formant synthesis. ch2AmtS crossfades
                      // "ah" (F1 700Hz, F2 1150Hz) to "ee" (F1 300, F2 2300).
                      //
                      // The formants are FIXED IN HERTZ, which is the whole
                      // point and what the previous version got wrong: it
                      // placed the partials at fixed RATIOS of the note, so
                      // they tracked pitch exactly — measured 231/363 Hz at
                      // a 110Hz note but 925/1452 Hz at 440Hz. Formants that
                      // move with the note aren't formants; the vowel
                      // identity never changed and it read as an organ.
                      // Now the vowel stays put as you play up the keyboard,
                      // which is exactly what makes speech sound like speech.
                      //
                      // Fixed-frequency oscillators would normally beat
                      // inharmonically against the note. They don't here
                      // because both formant phases RESET every fundamental
                      // period — so the output is strictly periodic at the
                      // note pitch (all energy on its harmonics) with the
                      // spectral peak parked at the formant frequency. That
                      // is classic FOF/VOSIM synthesis. The per-period ramp
                      // is the resonance decay; without it each reset would
                      // be a hard discontinuity.
                      //
                      // Cheaper than before: two 32-bit adds replace two
                      // 64-bit multiplies. 262144 = 2^32 / AUDIO_RATE, so
                      // "Hz * 262144" is the phase increment for that Hz.
            if (ch2Phase < ch2PhaseInc) { ch2VowP1 = 0; ch2VowP2 = 0; }
            uint16_t f1 = (uint16_t)(700  - (((uint32_t)400  * ch2AmtS) >> 8));
            uint16_t f2 = (uint16_t)(1150 + (((uint32_t)1150 * ch2AmtS) >> 8));
            ch2VowP1 += (uint32_t)f1 * 262144UL;
            ch2VowP2 += (uint32_t)f2 * 262144UL;
            uint8_t ramp = (uint8_t)(255 - (ch2Phase >> 24));   // resonance decay per period
            int16_t v1   = (int16_t)sinetable[ch2VowP1 >> 24] - 128;
            int16_t v2   = (int16_t)sinetable[ch2VowP2 >> 24] - 128;
            int16_t root = (int16_t)sinetable[ch2Phase >> 24] - 128;
            s16 = (int16_t)((root >> 3)
                          + (((int32_t)v1 * ramp) >> 9)
                          + (((int32_t)v2 * ramp) >> 10));
            break;
          }
          case 12: {  // ARPG — internal chiptune arpeggio: cycles the
                      // EFFECTIVE pitch through {root, +~7 semi, +12 semi}
                      // (Q8 ratios 256/384/512) every N samples, ch2AmtS
                      // sets N (arpeggio speed). Uses its OWN phase
                      // accumulator (ch2ArpgPhase) rather than the shared
                      // ch2Phase — the shared one always advances at the
                      // trigger-time rate for every engine uniformly (see
                      // the ch2Phase += ch2PhaseInc line below this
                      // switch), so an engine that wants a DIFFERENT
                      // effective rate mid-note has to keep its own. One
                      // voice reads as a chord/riff instead of a static
                      // pitch per hit — nothing else here has internal
                      // rhythmic/melodic motion. Priciest of the 8 new
                      // engines: ~9 bytes of new state (ch2ArpgPhase +
                      // ch2ArpgStep + ch2ArpgCtr) vs 0-3 for the others.
            static const uint16_t ARPG_RATIO_Q8[3] = {256, 384, 512};
            // Step length 128..2040 samples = 7.8..125 ms. The old
            // "1 + (ch2AmtS >> 3)" gave 1..32 samples — 0.06 to 1.95 ms
            // per step, so a full 3-note cycle repeated at 170-5461 Hz.
            // That is AUDIO RATE: the ear heard a buzzy timbre, not an
            // arpeggio, at every knob position. A chiptune arp steps at
            // roughly 1/60 s (16.7 ms), which now sits near the fast end.
            // Higher amount = faster, so the SPD label still reads right.
            // The counter is uint16_t because 2040 does not fit in a byte.
            if (ch2ArpgCtr == 0) {
              ch2ArpgStep = (uint8_t)((ch2ArpgStep + 1) % 3);
              ch2ArpgCtr  = (uint16_t)(128 + ((((uint32_t)(255 - ch2AmtS)) * 1920UL) >> 8));
            } else {
              ch2ArpgCtr--;
            }
            uint32_t effInc = (uint32_t)(((uint64_t)ch2PhaseInc * ARPG_RATIO_Q8[ch2ArpgStep]) >> 8);
            ch2ArpgPhase += effInc;
            s16 = (int16_t)sinetable[ch2ArpgPhase >> 24] - 128;
            break;
          }
          case 13: {  // GONG — FM at an inharmonic ~5.4:1 ratio (vs
                      // FMBEL's consonant 3.5:1) for a metal-plate/gong
                      // character. Index decays on its OWN slower
                      // multiplier (ch2GongIdx) instead of riding the
                      // shared ch2Env, so the metallic partial audibly
                      // outlasts the amplitude decay — genuine "shimmer
                      // after the hit," which FMBEL doesn't have (its
                      // index decays together with amplitude, same
                      // envelope for both). The slow multiplier is fixed,
                      // not user-tunable, to avoid piling another knob
                      // onto a single engine.
            // GONG — FM at an inharmonic ratio for a metal-plate character.
            // Two changes from the first version, both measured:
            //
            // 1. The index decayed on a FIXED multiplier (65450), which
            //    reaches zero in ~320ms no matter what DCY is set to. So
            //    the "shimmer outlasts the hit" claim only held for short
            //    decays; on anything longer the note collapsed to a bare
            //    sine — 4 partials above 5% of peak, late in the note.
            //    The multiplier is now derived FROM ch2EnvM, so the index
            //    always decays a quarter as fast as the amplitude and the
            //    claim holds at every decay setting. Measured: 9 partials
            //    still present late in the note.
            // 2. A floor stops the index reaching zero at all, so a long
            //    tail keeps a metallic edge instead of turning into a sine
            //    — the specific thing that made this feel like SUBSIN.
            //
            // ch2AmtS now sets the RATIO (3.6:1 clangy bell -> 7.1:1
            // sheet metal) rather than the index, because the index is
            // envelope-driven above and no longer needs a knob. That also
            // gives GONG a character axis FMBEL doesn't have — FMBEL is a
            // fixed consonant 3.5:1 with a brightness knob.
            uint16_t ratioQ5  = (uint16_t)(115 + (((uint32_t)112 * ch2AmtS) >> 8));
            uint32_t modPhase = (uint32_t)(((uint64_t)ch2Phase * ratioQ5) >> 5);
            int16_t  modS     = (int16_t)sinetable[modPhase >> 24] - 128;
            uint32_t carrierPhase = ch2Phase + (((int32_t)modS * (ch2GongIdx >> 8)) << 13);
            s16 = (int16_t)sinetable[carrierPhase >> 24] - 128;
            uint16_t gm = (uint16_t)(65536 - ((65536 - ch2EnvM) >> 2));  // 4x slower than amplitude
            ch2GongIdx = (uint16_t)(((uint32_t)ch2GongIdx * gm) >> 16);
            if (ch2GongIdx < 0x8000) ch2GongIdx = 0x8000;                // never a pure sine
            break;
          }
          case 14: {  // CRUSH — lo-fi on BOTH axes at once: sample-rate
                      // decimation (hold) and bit-depth reduction (mask).
                      // ch2AmtS drives them together, 8192Hz/7-bit up to
                      // ~500Hz/4-bit.
                      //
                      // The old version held "1 + (ch2AmtS >> 5)" samples,
                      // so at amount 0 it held exactly 1 — no decimation at
                      // all, i.e. a clean sine, measured at correlation 1.00
                      // with SUBSIN. Same dead-bottom-of-the-knob problem
                      // SUBDIV had. The minimum is now 2, so every position
                      // is audibly crushed and the knob controls how much,
                      // not whether. Adding bit-depth alongside rate is what
                      // separates this from a plain downsample: the two
                      // artefacts sound different and stacking them is the
                      // recognisable "crushed" character.
            if (ch2CrushCtr == 0) {
              int16_t v  = (int16_t)sinetable[ch2Phase >> 24] - 128;
              uint8_t sh = (uint8_t)(1 + (ch2AmtS >> 6));   // discard 1-4 low bits
              ch2CrushHold = (int16_t)((v >> sh) << sh);
              ch2CrushCtr  = (uint8_t)(2 + (ch2AmtS >> 3)); // hold 2-33 samples
            } else {
              ch2CrushCtr--;
            }
            s16 = ch2CrushHold;
            break;
          }
          case 15: {  // GATE — rhythmic amplitude chop at 4-40 Hz, on its
                      // OWN free-running phase so the chop rate is fixed in
                      // Hz and does not follow the note.
                      //
                      // The old version gated on "ch2Phase * gateMult" with
                      // gateMult an INTEGER 3-10. Its comment claimed the
                      // gate was "not harmonic with the fundamental on
                      // purpose" — but an integer multiple of the phase is
                      // by definition strictly harmonic, so the comment
                      // stated the opposite of what the code did. Worse, at
                      // a 110Hz note that put the gate at 330-1100 Hz: audio
                      // rate, so it waveshaped the tone into a hard-sync-ish
                      // timbre instead of chopping it, and the chop "rate"
                      // changed every time you played a different note.
                      // A stutter has to live at 4-40 Hz and stay put, which
                      // needs its own accumulator — the shared ch2Phase
                      // always runs at the note frequency.
                      //
                      // 262144 = 2^32 / AUDIO_RATE, so "Hz * 262144" is the
                      // phase increment for that many Hz.
            uint16_t rateHz = (uint16_t)(4 + (((uint32_t)36 * ch2AmtS) >> 8));
            ch2GatePhase += (uint32_t)rateHz * 262144UL;
            int16_t base = (int16_t)sinetable[ch2Phase >> 24] - 128;
            // Open for the FIRST half of each chop cycle. It was the other way
            // round, so every note began with the gate shut — at slow rates
            // (low AMT) a note had decayed before it ever opened (measured
            // ~-55 dB, i.e. silent) despite "GATE opens un-chopped" above.
            s16 = (ch2GatePhase & 0x80000000UL) ? 0 : base;
            break;
          }
          default: s16 = (int16_t)sinetable[ch2Phase >> 24] - 128; break;
        }
        int8_t s = (int8_t)constrain((int32_t)s16, -128, 127);
        mix = (int32_t)(ch2Env >> 8) * s;
        {  // per-engine level match (CH2_LVL_Q8), blended by AMT — shifts only, no divide
          const int16_t* g = CH2_LVL_Q8[ch2Sound & 15];
          const int32_t a = ch2AmtS;
          const uint8_t seg = (uint8_t)(a >> 6);            // 0..3 (AMT 0-63, 64-127, 128-191, 192-255)
          const int32_t gq = g[seg] + (((int32_t)(g[seg + 1] - g[seg]) * (a & 63)) >> 6);
          mix = (mix * gq) >> 8;
        }
        ch2Env = (uint16_t)(((uint32_t)ch2Env * ch2EnvM) >> 16);
        ch2Phase += ch2PhaseInc;
      }
      // ── CH2 ECHO ─ tempo-synced delay, 50% wet ────────────────────
      // OUTSIDE the ch2Env gate on purpose: the tail must keep ringing
      // after the envelope dies (mix is simply 0 then, so the delay line
      // plays out pure repeats). Sits BEFORE bmSoftClip so repeats
      // saturate together with the dry signal — combined with the int16
      // clamp on the feedback write below, high-feedback presets self-
      // limit instead of overflowing. Length is a power of two → wrap is
      // a mask, and the whole block is one read + one MAC + one write
      // per sample. ch2EchoDelay/ch2EchoFb are core-0-published volatiles
      // (16/8-bit aligned loads — atomic on ARM); pos belongs to the calling core.
      {
        uint16_t d = ch2EchoDelay;             // one volatile snapshot per sample
        if (d) {
          static uint16_t echoPos = 0;
          uint16_t rd  = (uint16_t)(echoPos - d) & (CH2_ECHO_LEN - 1);
          int32_t  wet = ch2EchoBuf[rd];
          int32_t  wr  = mix + ((wet * (int32_t)ch2EchoFb) >> 8);
          ch2EchoBuf[echoPos] = (int16_t)constrain(wr, (int32_t)-32768, (int32_t)32767);
          echoPos = (echoPos + 1) & (CH2_ECHO_LEN - 1);
          mix += wet >> 1;                     // 50% wet
        }
      }
      // ── CH2 VERB ─ lo-fi Schroeder: 4 damped combs -> 2 allpasses ──
      // After the echo (repeats get reverberated), before bmSoftClip
      // (tail saturates with everything else). Outside the ch2Env gate
      // for the same reason as echo: the tail must ring after the pulse
      // dies. Input is attenuated >>2 and every delay-line write is
      // int16-saturated, so even HALL/WASH feedback settles into soft
      // grit instead of wrapping. Allpasses use the proper lattice form
      // (v = x + g*d; y = d - g*v, g = 1/2) — the naive "y = d - x/2,
      // store x + d/2" variant is NOT unit-magnitude and colors the tail.
      // Positions/damping states are statics owned by the calling core; buffers are
      // core-0-cleared only on the explicit OFF->ON gesture (benign race,
      // same as echo). Cost: ~4 combs + 2 APs ≈ 30 integer ops/sample.
      {
        uint8_t vWet = ch2VerbWetQ8;           // one volatile snapshot
        if (vWet) {
          static uint16_t cp0=0, cp1=0, cp2=0, cp3=0, vap0=0, vap1=0;
          static int16_t  lp0=0, lp1=0, lp2=0, lp3=0;
          uint8_t vFb = ch2VerbFbQ8;
          int32_t inr = mix >> 2;
          int32_t sum = 0;
          #define CH2_COMB(N, LEN) { \
            int16_t y = ch2VerbBufs.c##N[cp##N]; \
            lp##N = (int16_t)(((int32_t)lp##N * CH2_VERB_DAMP \
                             + (int32_t)y * (256 - CH2_VERB_DAMP)) >> 8); \
            int32_t w = inr + (((int32_t)lp##N * vFb) >> 8); \
            ch2VerbBufs.c##N[cp##N] = (int16_t)constrain(w, (int32_t)-32768, (int32_t)32767); \
            if (++cp##N >= LEN) cp##N = 0; \
            sum += y; }
          CH2_COMB(0, CH2_VERB_C0)  CH2_COMB(1, CH2_VERB_C1)
          CH2_COMB(2, CH2_VERB_C2)  CH2_COMB(3, CH2_VERB_C3)
          #undef CH2_COMB
          // >>1, NOT >>2: the four combs' first reflections arrive at
          // DIFFERENT times (30-41ms apart), so the instantaneous sum is
          // ~one comb's worth, not four — halving is real headroom, but
          // quartering was 6dB of wet level thrown away for stacking that
          // never happens. Combined with the >>2 input attenuation, the
          // old scaling put the wet path ~30dB under the dry: technically
          // present, perceptually absent. Rare coherent peaks now clip
          // into the int16 allpass writes / softclip — grit, not wrap.
          int32_t x = sum >> 1;
          { int16_t d = ch2VerbBufs.a0[vap0];
            int32_t v = x + (d >> 1);
            int32_t y = (int32_t)d - (v >> 1);
            ch2VerbBufs.a0[vap0] = (int16_t)constrain(v, (int32_t)-32768, (int32_t)32767);
            if (++vap0 >= CH2_VERB_A0) vap0 = 0;
            x = y; }
          { int16_t d = ch2VerbBufs.a1[vap1];
            int32_t v = x + (d >> 1);
            int32_t y = (int32_t)d - (v >> 1);
            ch2VerbBufs.a1[vap1] = (int16_t)constrain(v, (int32_t)-32768, (int32_t)32767);
            if (++vap1 >= CH2_VERB_A1) vap1 = 0;
            x = y; }
          mix += ((int32_t)x * vWet) >> 8;
        }
      }
      mix = bmSoftClip(mix);
      // DRIFT output trim — see CH2_OUT_LEVEL_Q8. Must stay AFTER the
      // softclip: trimming before it would also change how hard the
      // clipper is driven, altering the sound instead of just the level.
      mix = (mix * (int32_t)CH2_OUT_LEVEL_Q8) >> 8;
  return mix;
}
