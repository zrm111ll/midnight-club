# MIDNIGHT CLUB (v1.0) — Deep House & UK 2-Step Firmware for M-VAVE FM-1

**MIDNIGHT CLUB** is a hands-on, deeply playable **Deep House & UK Garage / 2-Step** groovebox and creative sequencer playground for the **M-VAVE FM-1** pocket synthesizer. Built on Felucca's bare-metal FM-1 platform, it pairs punchy club sound design and a **VA-11 Hall-A style neon midnight cocktail bar** pixel-art UI with **Bjorklund Euclidean polymeter sequencing**, **Elektron-style Parameter Locks (Probability, Trig Conditions, 1x–4x Ratchets, Micro-timing, Pitch)**, **Live Fill macros**, and **5 playable creative sequencers** (`TOMBOLA`, `ORBIT`, `TURING`, `PINBALL`, `CELLS`).

---

## 1. Deep House & 2-Step Sound Engine

- **16 Club Synth / Chord Stab FM6 Patches**: `M1 Organ` (Alg 32 additive organ), `Deep Stab`, `Juno Warm`, `DX Rhodes`, `Garage Plk`, `Dub Chord`, `Velvet Pad`, `Wurli Club`, `Glass Bell`, `UKG VoxSyn`, `Acid 303`, `Rave Piano`, `Kalimba FM`, `Neon Lead`, `Chord Str`, `Sub Pluck`.
- **8 Club Bass FM6 Patches** + **8 Bassline Styles**: `M1 OrgBs`, `UKG Sub`, `Reese Dark`, `Donk FM`, `Deep 101`, `Wobble Bs`, `Lately Bs`, `Warm 808` (`2-STEP`, `DEEP SUB`, `M1 BNCE`, `OFFBEAT`, `UKG SKIP`, `REESE DR`, `GARAGE R`, `EUCLID`).
- **28 IMA-ADPCM Drum, Perc & Vocal-Chop Samples across 6 Club Kits**: `909 DEEP`, `UKG 2STP`, `LDN SUB`, `SPEED GR`, `JAZZ HSE`, `DUB CLUB` (including `Wood Ghost` rimshots and formant-synthesized `Vox ChopA` / `Vox ChopB`).
- **16 Club Drum Grooves** & **8 Rhythmic Chord Stab Patterns** (`OFFBEAT`, `2-STEP`, `DEEP STB`, `DUB ECHO`, `GARAGE`, `SYNCOP`, `PUMP 1/8`, `PAD HOLD`).
- **16 Deep House / 2-Step Progressions** (`VA-11 NIGHT`, `2-STEP LDN`, `CHICAGO 94`, `SHIBUYA 2AM`, `BURIAL RAIN`, `SOHO GARAGE`, etc.) with `HOUSE` parallel chord-stab voicing.
- **4 Seamless Club Ambience Beds**: `CLUB RM`, `RAIN ST`, `VINYL`, `NEON HUM`.

---

## 2. Advanced Sequencer: Euclid, P-Locks & Live Fill

### Drum Grid + Elektron-Style P-Locks (`SEQ` Page 1)
- **White Keys `1–16`**: Tap to cycle step velocity (`OFF → NORM → ACCENT → GHOST → OFF`).
- **Hold any White Key `1–16` + turn `K1–K4` / `SELECT`**: Opens the **Step P-Lock Inspector**:
  - `K1` **PROB**: `100%`, `85%`, `70%`, `50%`, `35%`, `20%`
  - `K2` **COND**: `---`, `FILL`, `!FIL`, `1:2`, `2:2`, `1:4`, `4:4`, `PRE`
  - `K3` **RATCH**: `1X`, `2X`, `3X`, `4X` sample-accurate ratchet rolls
  - `K4` **MICRO**: `0`, `+1`, `+2` (UKG lazy drag), `-1`, `-2` (rush)
  - `SELECT` **PITCH**: `-3..+4` semitones per step
- **Black Keys `1–8`**: Select & audition drum lane (`KICK`, `SNAR`, `RIM`, `CHAT`, `OHAT`, `CLAP`, `PERC`, `CHOP`).

### Polymetric Euclidean Sequencer (`SEQ` Page 2 — tap `SEQ` again)
- Circular Euclidean polygon & 8-lane polymeter visualizer:
  - `K1` **PULSE**: Number of evenly distributed Bjorklund pulses (`0..STEPS`)
  - `K2` **STEPS**: Independent loop length per lane (`1..16` for polyrhythms/polymeters)
  - `K3` **ROTAT**: Phase rotation (`0..STEPS-1`)
  - `K4` **ACCNT**: Accent dynamics (`0..100`)

### Live Fill (`ENV`) & Smart Mutate (`LFO`)
- **Hold `ENV`**: Triggers **LIVE FILL** (`FILL` steps activate, `!FIL` steps mute, active Fill Macro plays, and the bartender shakes her cocktail shaker!).
- **Double-tap `ENV`**: Toggles **Bar-4 Auto-Fill**.
- **Hold `ENV` + `K1` / `PRESETS`**: Cycle 6 Fill Macros (`SNR ROLL`, `2STP SKP`, `TOM RUN`, `HAT BLD`, `BRKDOWN`, `CHAOS`).
- **Tap `LFO`**: Mutate active track (`LFO + W1..4` picks track; `LFO + ENV` generates a fresh Midnight Club jam).

---

## 3. Creative Toybox Sequencers (`ARP` Button)

Tap `ARP` to open **TOYBOX** (tap `ARP` again for Page 2: `TOY` Engine / `TGT` `SYNTH|STAB|PERC|MIX` / `QUANT` `FREE|16TH|SWING` / `ON|OFF`). **All 27 keys interact directly with the active toy:**

1. **TOMBOLA** *(OP-1 inspired rotating polygon physics)*:
   - `K1 SPIN`, `K2 GRAV`, `K3 BOUNC`, `K4 SIDES` (`3..8`).
   - **White Keys**: Drop glowing balls pitched to the key; **Black Keys**: Kick all balls upward!
2. **ORBIT** *(Polyrhythmic planetary rings & trigger beams)*:
   - `K1 SPEED`, `K2 SPOKE` (`1..4`), `K3 SPRD`, `K4 DRIFT`.
   - **White Keys**: Toggle/re-pitch rings `1–6`; **Black Keys**: Reverse orbit direction!
3. **TURING** *(Music Thing Modular 16-bit shift register)*:
   - `K1 LOCK` (`0..100%`), `K2 LEN` (`3..16`), `K3 DENS`, `K4 OCT`.
   - **White Keys**: Inject played notes into register head; **Black Keys**: Flip/mutate register bits!
4. **PINBALL** *(Neon Plinko pegboard & 8 scoring pockets)*:
   - `K1 DROP`, `K2 TILT`, `K3 BUMP`, `K4 GRAV`.
   - **White Keys**: Drop balls across columns; **Black Keys**: Fire bottom flippers!
5. **CELLS** *(8×8 Cellular Automata: Conway's Life, Seeds, Day&Night, Rule 30)*:
   - `K1 RULE`, `K2 EVOLV`, `K3 DENS`, `K4 GATE`.
   - **White Keys**: Stamp live gliders/clusters onto the grid; **Black Keys**: Manual step evolution!

---

## 4. Song Mode — Club Scene Arranger (`Hold SEQ` / `SEL + SEQ`)

Unlike a linear tape recorder, Midnight Club's **Song Mode** is a **Club Scene Arranger** with **16 Songs × 32 Scenes** (stored in the 8-sector Flash Journal with CRC32 + 8-level Undo/Redo), including **4 built-in preset Club sets** (`VA-11 2STP`, `DEEP 4X4`, `LDN GARAGE`, `TOY SUITE`):

- **Enter / Exit**: Hold `SEQ` (> 0.4s) or press `SEL + SEQ` to enter `SONG` view; tap `SEQ` to toggle `P1` (Scene Edit: `SLOT / PAT / BARS / TRANS`) and `P2` (Song & Toy: `SONG / TOY / FILL / MODE`).
- **Per-Scene Controls**: Each scene sets Pattern `A–D`, bar count (`1–16`), 4-track mute mask (`STAB / TOY / BASS / DRUM`), Toybox engine (`TOMBOLA..CELLS`), `fill_exit` (auto-fill on last bar), and DJ transition FX (`NONE`, `HPF^`, `LPFv`, `DUB!`, `CUT`).
- **Live Performance**:
  - **White Keys `W1–16`**: Quantized jump to Scene (switches cleanly on next bar; hold `SAVE + W` to duplicate scene).
  - **Black Keys `B1–4`**: Instant 4-track mute toggles for the selected scene (`B5` = Auto-Fill on exit, `B6` = Lock/Loop current scene).
  - **`LFO`**: One-tap **Auto-Arrange** — generates an 8-scene Club structure (`INTRO → GROOVE → BUILD → DROP 1 → BREAK → DROP 2 → PEAK → OUTRO`).
  - **`EDIT + ENV`**: Undo last Song edit.

---

## 5. Midnight Club FX & Controls Quick Reference

- **Club Bus (`FX`)**: Sidechain `DUCK`, Stereo Juno `CHOR`, Tempo-synced Ping-Pong `ECHO`, Plate `REV`, Bipolar DJ Isolator `FILT`.
- **8 Club Punch-In FX (`Hold FX + White Keys 1–8`, or `FX + SAVE + Key` to latch)**:
  `SPIN` (Vinyl Spinback), `ROLL` (1/16 Stutter), `RP8` (1/8 Repeat), `DUB` (Echo Throw), `HPF` (Breakdown Sweep), `LPF` (Club-Door Muffle), `NO-K` (Kill Kick & Bass), `CRSH` (Bitcrush).
- **4 Neon Themes (`GLO`)**: `VA-11 NEON`, `TOKYO 2AM`, `LONDON UKG`, `AFTERHOURS`.
- **`HOME` Double-Tap**: Pure unobstructed VA-11 midnight bar pixel art (`HOME` Hold 0.6s = Help overlay).
- **`EDIT` + `W1..4`**: Instant Track Mutes (`STAB / TOY / BASS / DRUM`); **`EDIT` + `W5..7`**: Key Mode (`CHRD / SCAL / DRUM`).
- **`OCT−` + `OCT+` (hold 5s)**: Enter FM-1 firmware update mode (also includes `MIDNIGHT SAFE MODE` boot recovery).

---

## 6. Building, Testing & Flashing

```sh
# Run no-double checks, unit tests, host simulator, and PNG/WAV showcase
./tests/run_tests.sh

# Build release FM-1 firmware package (.fwsc)
./build.sh --release 1.1
```

Release package: `build/midnight-club-1.1.fwsc` (identity `FM-1_870`).
Flash with `python3 tools/fm1_install.py build/midnight-club-1.1.fwsc` or a compatible Web MIDI FM-1 installer. Always keep the stock `FM-1.fwsc` backup on hand.
