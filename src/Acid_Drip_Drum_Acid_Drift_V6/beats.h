// Beat patterns for Beat Machine 2 — tuned for acid/techno/house
// Drum order: kick, hat, snare, rim, tom, bass2, clap, openhat
// Each row = 4 bytes = 32 steps (2 bars of 16th notes)
// Bit 7 of byte 0 = step 1, bit 6 = step 2 ... bit 0 of byte 3 = step 32

#define NUM_BEATS 16

const byte beats[NUM_BEATS][8][4] PROGMEM = {

  { // 1. BASIC — simple 4/4, clean foundation for any acid line
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick: 1 3 5 7 (every beat)
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // hat: offbeats (2 4 6 8)
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // snare: 3 7 (2 and 4)
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // openhat: unused
  },

  { // 2. HOUSE — four-on-floor kick, open hat offbeat, snare 2+4
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick: every beat
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat: every 8th
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // snare: 2+4
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat: offbeats
  },

  { // 3. TECHNO — driving 909 techno. Four-on-the-floor kick; 16th closed hats
    // that drop out under the offbeat open hats (the hat 'breathes'); clap on
    // 2+4 instead of the old snare; a syncopated rim that answers itself in
    // bar 2; a single snare pickup into the loop.
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick
    {0b11011101,0b11011101,0b11011101,0b11011101,},  // hat
    {0b00000000,0b00000000,0b00000000,0b00000001,},  // snare
    {0b00000010,0b01000000,0b00000010,0b01000100,},  // rim
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat
  },

  { // 4. ACIDTRK — acid house. Keeps the syncopated 1 / 2& / 3& kick the acid line
    // sits around, with a bar-2 answer (extra kick on 4); 808-style clap
    // backbeat; 8th hats that run into a 16th roll at the end of bar 2; open
    // hats on the '&' of 1 and 3; a snare pickup back to the top.
    {0b10000010,0b00100000,0b10000010,0b00100100,},  // kick
    {0b10101010,0b10101010,0b10101010,0b10101110,},  // hat
    {0b00000000,0b00000000,0b00000000,0b00000001,},  // snare
    {0b00000010,0b00000010,0b00010010,0b00000010,},  // rim
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap
    {0b00100000,0b00100000,0b00100000,0b00100000,},  // openhat
  },

  { // 5. HSOC — hardcore/acid-house hybrid groove, four-on-the-floor kick
    // with a busier breakbeat-flavored snare cluster and driving 16th hats
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick: every beat (acid house foundation)
    {0b11111111,0b11111111,0b11111111,0b11111111,},  // hat: driving 16ths (hardcore energy)
    {0b00001010,0b00010000,0b00001010,0b00010001,},  // snare: syncopated breakbeat-style cluster
    {0b00000000,0b00000001,0b00000000,0b00000010,},  // rim: ghost pickups before the bar turns over
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00100010,0b00000000,0b00100010,0b00000000,},  // openhat: offbeat lift in bar 1
  },

  { // 6. FUNKY — a real funk pocket (Funky Drummer family). Kick pushes the '&' of
    // 1 and the 'a' of 3, answers differently in bar 2; snare backbeat with
    // ghost notes in between (ACNT plays the off-16ths softer, so they sit
    // back as ghosts); 8th hats with a lifted open hat; no stray clap.
    {0b10100000,0b00100100,0b10100010,0b00100000,},  // kick
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat
    {0b00001001,0b01001000,0b00001001,0b01001001,},  // snare
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // rim: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000010,0b00000010,0b00000010,},  // openhat
  },

  { // 7. SWING — shuffle house. Built to be swung with SWNG: closed hats on the
    // 1 and the 'a', open hat on every offbeat, so swing pulls the 'a' toward
    // a triplet and the groove rolls. Clap 2+4, rim ghosts on the 'a' of 2
    // and 4, kick pickup into bar 1.
    {0b10001000,0b10001000,0b10001000,0b10001001,},  // kick
    {0b10011001,0b10011001,0b10011001,0b10011001,},  // hat
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // snare: unused
    {0b00000001,0b00000001,0b00000001,0b00000001,},  // rim
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat
  },

  { // 8. BREAKBT — Amen-style break. Bar 1 is the classic figure (kick 1 + '&' of
    // 1, double kick on the '&' / 'a' of 3; snare 2, 'a' of 2, '&' of 3, 4,
    // 'a' of 4). Bar 2 is the break's own answer instead of a repeat: kick
    // drops to a single on 3&, the snare skips 4 and rolls in late, and an
    // open hat on 3& stands in for the crash. Ride-style 8th hats; ACNT
    // keeps the off-16th snares down as ghosts.
    {0b10100000,0b00110000,0b10100000,0b00100000,},  // kick
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat
    {0b00001001,0b01001001,0b00001001,0b01000011,},  // snare
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // rim: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000000,0b00000000,0b00100000,},  // openhat
  },

  { // 9. MINML — minimal techno. Steady kick (the old one only hit beats 1 and 4,
    // which left nothing to lock an acid line to); the groove lives in a
    // 3-3-2 rim figure that shifts in bar 2, sparse offbeat open hats and a
    // couple of ticks; one clap on the last 4 of bar 2. Leaves lots of room.
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick
    {0b00010000,0b00010000,0b00010000,0b00010010,},  // hat
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // snare: unused
    {0b10010010,0b00100100,0b00010010,0b00100101,},  // rim
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00001000,},  // clap
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat
  },

  { // 10. LATIN — latin house. Proper 3-2 son clave on the rim (the old figure
    // wasn't a clave); conga tones on the tom, varied in bar 2; shaker-style
    // 16th hats that open on the offbeats; four-on-the-floor kick and a
    // clap backbeat so it still sits under acid.
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick
    {0b11011111,0b11011111,0b11011111,0b11011111,},  // hat
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // snare: unused
    {0b10010010,0b00101000,0b10010010,0b00101000,},  // rim
    {0b00000001,0b01000010,0b00000001,0b01001010,},  // tom
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap
    {0b00100000,0b00100000,0b00100000,0b00100000,},  // openhat
  },

  { // 11. PACIFIC — 808 State "Pacific State"-style: 909 four-on-the-floor
    // kick with 8th-note hats and offbeat opens, but the centerpiece is an
    // "unusual" clap pattern that lands on odd/asymmetric positions
    // (5, 12, 21, 29, 31) rather than the expected straight 2&4 — the
    // production approach was to keep things sophisticated by landing
    // hits on odd-numbered steps and varying the pattern between bars
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick: 909 four-on-the-floor
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat: 8ths
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // snare: unused (clap is the feature)
    {0b00000001,0b00000001,0b00000001,0b00000100,},  // rim: ghost fills for the swing feel
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00010000,0b00001000,0b00001010,},  // clap: "unusual" asymmetric pattern
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat: offbeat lift
  },

  { // 12. BLUMND — Blue Monday inspired, works with synth bass
    {0b10001000,0b11111111,0b10001000,0b10001000,},  // kick: bar 2 fill
    {0b10111011,0b00111011,0b00111011,0b00111011,},  // hat: syncopated
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // snare: 2+4
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // openhat: unused
  },

  { // 13. DNBTEC — drum & bass two-step, half-time at acid tempos. Kick on 1 and the
    // '&' of 3 (bar 2 adds a double); snare 2+4 with ghosts on the 'a's (ACNT
    // keeps them quiet); 8th hats with open-hat lifts; bass2 adds the sub hit
    // under each downbeat. (The old one had a snare on beat 3, which is what
    // made it feel like a broken house beat rather than DnB.)
    {0b10000000,0b00100000,0b10000000,0b00110000,},  // kick
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat
    {0b00001001,0b00001001,0b00001001,0b01001000,},  // snare
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // rim: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // tom: unused
    {0b10000000,0b00000000,0b10000000,0b00000000,},  // bass2
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000010,0b00000010,0b00000010,},  // openhat
  },

  { // 14. VOODOO — A Guy Called Gerald "Voodoo Ray"-style: classic acid
    // house 808 groove — four-on-the-floor kick, shuffling 8th-note hats
    // with offbeat opens, backbeat clap, and toms/rim trading off in a
    // syncopated, melodic-feeling interplay (the toms-and-claves-as-
    // melody approach that defines the original's percussion arrangement)
    {0b10001000,0b10001000,0b10001000,0b10001000,},  // kick: four-on-the-floor 808
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat: shuffling 8ths
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // snare: layered with clap for a thicker backbeat
    {0b00000100,0b00000001,0b00000100,0b00000001,},  // rim/clave: syncopated counter-rhythm
    {0b01000000,0b01000100,0b00000001,0b00000100,},  // tom: melodic, varying placement
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap: on 2+4 (backbeat)
    {0b00100010,0b00100010,0b00100010,0b00100010,},  // openhat: classic acid-house lift
  },

  { // 15. GBLDWN — build-down groove, tom drives, sparse kick
    {0b10000000,0b10000000,0b10000000,0b10000000,},  // kick: beat 1 only
    {0b10101010,0b10101010,0b10101010,0b10101010,},  // hat: every 8th
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // snare: 2+4
    {0b00000000,0b00000000,0b00000000,0b00000000,},
    {0b10001010,0b00101000,0b10001010,0b00101000,},  // tom: driving rhythm
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // clap: unused
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // openhat: unused
  },

  { // 16. ELECTRO — 808 electro-funk (Planet Rock / Cybotron / Drexciya
    // lineage). Broken, syncopated kick that changes in bar 2; clap and
    // snare layered on 2+4 for the fat electro backbeat; 16th hats that
    // drop out where the open hats speak; a clave/rim counter-rhythm; and a
    // tom + snare-roll turnaround at the end of bar 2. Built to sit under
    // an acid line without stepping on its root notes the way a straight
    // four-on-the-floor does. (Replaced the editable CUSTOM slot; the old
    // unused JACK data that lived here went with it.)
    {0b10000010,0b00100100,0b10000010,0b10100000,},  // kick: 1 7 11 14 | 1 7 9 11
    {0b11011111,0b11011111,0b11011111,0b11011111,},  // hat: 16ths, gaps under the open hats
    {0b00001000,0b00001000,0b00001000,0b00001011,},  // snare: 2+4, roll into the turn (15 16 of bar 2)
    {0b00010000,0b01000010,0b00010000,0b01000010,},  // rim/clave: 4 10 15 counter-rhythm
    {0b00000000,0b00000000,0b00000000,0b00010100,},  // tom: 12 14 of bar 2 — turnaround
    {0b00000000,0b00000000,0b00000000,0b00000000,},  // bass2: unused
    {0b00001000,0b00001000,0b00001000,0b00001000,},  // clap: 2+4, layered with the snare
    {0b00100000,0b00100000,0b00100000,0b00100000,},  // openhat: 3 11 (the electro "tss")
  },

};
