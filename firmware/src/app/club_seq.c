/* SPDX-License-Identifier: GPL-3.0-only */
#include "club_seq.h"
#include "../dsp/fastmath.h"

const char *const CLUB_LANE_NAMES[CLUB_NLANE] = {
    "KICK", "SNAR", "RIM ", "CHAT", "OHAT", "CLAP", "PERC", "CHOP"
};

const char *const CLUB_KIT_NAMES[CLUB_NKIT] = {
    "909 DEEP", "UKG 2STP", "LDN SUB ", "SPEED GR", "JAZZ HSE", "DUB CLUB"
};

const char *const CLUB_GROOVE_NAMES[CLUB_NGROOVE] = {
    "2-STEP CL", "DEEP 4X4", "SHUFFLE G", "MINIMAL H",
    "SPEED GRG", "SOULFUL H", "DARK 2STP", "BROKEN BT",
    "DUB HOUSE", "SKIPPY UK", "DISCO DP", "LO-FI HSE",
    "AFRO DEEP", "4X4 GRG", "MIDNIGHT", "EUCLID CL"
};

const char *const CLUB_BASS_STY_NAMES[CLUB_NBASS_STY] = {
    "2-STEP", "DEEP SUB", "M1 BNCE", "OFFBEAT",
    "UKG SKIP", "REESE DR", "GARAGE R", "EUCLID"
};

const char *const CLUB_STAB_NAMES[CLUB_NSTAB] = {
    "OFFBEAT", "2-STEP", "DEEP STB", "DUB ECHO",
    "GARAGE", "SYNCOP", "PUMP 1/8", "PAD HOLD"
};

const char *const CLUB_FILL_NAMES[CLUB_NFILL] = {
    "SNR ROLL", "2STP SKP", "TOM RUN", "HAT BLD", "BRKDOWN", "CHAOS"
};

const char *const CLUB_TOY_NAMES[CLUB_NTOY] = {
    "TOMBOLA", "ORBIT", "TURING", "PINBALL", "CELLS"
};

const char *const CLUB_TOY_TGT_NAMES[CLUB_NTOY_TGT] = {
    "SYNTH", "STAB", "PERC", "MIX"
};

const char *const CLUB_TOY_QUANT_NAMES[CLUB_NTOY_QUANT] = {
    "FREE", "16TH", "SWING"
};

const char *const CLUB_PUNCH_NAMES[CLUB_NPUNCH_FX] = {
    "SPIN", "ROLL", "RP8 ", "DUB ", "HPF ", "LPF ", "NO-K", "CRSH"
};

const char *const CLUB_PROB_NAMES[CLUB_NPROB] = {
    "100%", "85%", "70%", "50%", "35%", "20%"
};
const uint8_t CLUB_PROB_PCT[CLUB_NPROB] = {100, 85, 70, 50, 35, 20};

const char *const CLUB_COND_NAMES[CLUB_NCOND] = {
    "---", "FILL", "!FIL", "1:2", "2:2", "1:4", "4:4", "PRE"
};

const char *const CLUB_MICRO_NAMES[CLUB_NMICRO] = {
    "0", "+1", "+2", "-1", "-2"
};

const char *const CLUB_CEL_RULE_NAMES[4] = {
    "LIFE", "SEEDS", "DAYNGT", "RULE30"
};

const char *const CLUB_CEL_DIV_NAMES[5] = {
    "HOLD", "1/4B", "1/2B", "1BAR", "2BAR"
};

/* Sample indices into CLUB_DRUM_SMP[28]:
 * 0-4 Kicks (909 Deep, UKG Tight, Sub London, Jazz House, Speed Grg)
 * 5-8 Snares (909 Snare, UKG Crack, Rim Snare, Dusty Snr)
 * 9-11 Rims (909 Rim, Wood Ghost, Click Rim)
 * 12-14 CHats (909 CHat, UKG ShufH, Dusty CHt)
 * 15-17 OHats/Ride (909 OHat, UKG Sizzl, Dark Ride)
 * 18-20 Claps/Snaps (909 Clap, UKG Snap, Rave Clap)
 * 21-23 Percs (Deep Cong, UKG Bongo, Club Tom)
 * 24-27 Chops/Shakers (Club Shak, Vox ChopA, Vox ChopB, Dub Zap)
 */
const club_kit_t CLUB_KITS[CLUB_NKIT] = {
    {"909 DEEP", {0, 5, 9,  12, 15, 18, 21, 25}, { 0,  0,  0,  0,  0,  0,  0,  0}, 10, 86},
    {"UKG 2STP", {1, 6, 10, 13, 16, 19, 22, 25}, { 0,  1,  0,  1,  0,  1,  0,  0}, 16, 90},
    {"LDN SUB ", {2, 7, 10, 13, 17, 19, 23, 26}, { 0,  0, -1,  0,  0,  0, -1,  0}, 20, 80},
    {"SPEED GR", {4, 6, 11, 12, 16, 20, 22, 26}, { 0,  2,  1,  1,  1,  0,  1,  2}, 28, 92},
    {"JAZZ HSE", {3, 8, 9,  14, 17, 18, 21, 24}, { 0,  0,  0,  0,  0,  0,  0,  0}, 14, 78},
    {"DUB CLUB", {2, 8, 11, 14, 15, 20, 23, 27}, {-1, -1, -2, -1, -1, -1, -2,  0}, 32, 74},
};

static uint32_t rng_next(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

void club_load_prog(club_pat_t *pat, uint8_t prog_id, uint8_t *out_bpm)
{
    const club_prog_t *pr;
    int i;
    if (prog_id >= CLUB_NPROG) prog_id = 0;
    pr = &CLUB_PROGS[prog_id];
    pat->prog_id = prog_id;
    pat->key = pr->key;
    pat->scale = pr->scale;
    for (i = 0; i < CLUB_NSTEPS; i++)
        pat->chords[i].dur_beats = 0;
    for (i = 0; i < pr->count && i < 8; i++) {
        uint8_t b = pr->ev[i].beat_idx & 15u;
        pat->chords[b].dur_beats = pr->ev[i].dur_beats;
        pat->chords[b].root_pc = (uint8_t)((pr->key + (uint8_t)(pr->ev[i].semi + 24)) % 12u);
        pat->chords[b].qual = pr->ev[i].qual;
        pat->chords[b].vel = 104;
    }
    if (out_bpm)
        *out_bpm = pr->bpm;
}

/* Bjorklund Euclidean rhythm generator */
void club_euclid_pattern(uint8_t pulses, uint8_t steps, uint8_t rot, uint8_t out[CLUB_NSTEPS])
{
    int i;
    if (steps < 1) steps = 1;
    if (steps > CLUB_NSTEPS) steps = CLUB_NSTEPS;
    if (pulses > steps) pulses = steps;
    rot %= steps;
    for (i = 0; i < CLUB_NSTEPS; i++) out[i] = 0;
    if (pulses == 0) return;

    /* Bresenham / Bjorklund balanced distribution starting with pulse on step 0 */
    int bucket = steps - pulses;
    uint8_t raw[CLUB_NSTEPS];
    for (i = 0; i < steps; i++) {
        bucket += pulses;
        if (bucket >= steps) {
            bucket -= steps;
            raw[i] = 1;
        } else {
            raw[i] = 0;
        }
    }
    for (i = 0; i < steps; i++) {
        uint8_t dst = (uint8_t)((i + rot) % steps);
        out[dst] = raw[i];
    }
}

void club_euclid_apply(club_pat_t *pat, uint8_t lane)
{
    uint8_t hits[CLUB_NSTEPS];
    uint8_t len, pul, rot, acc;
    int i, pulse_num = 0;
    if (lane >= CLUB_NLANE) return;
    len = pat->euclid_len[lane];
    if (len < 1u) len = 1u;
    if (len > CLUB_NSTEPS) len = CLUB_NSTEPS;
    pul = pat->euclid_pulses[lane];
    if (pul > len) pul = len;
    rot = pat->euclid_rot[lane] % len;
    acc = pat->euclid_acc[lane];

    club_euclid_pattern(pul, len, rot, hits);
    for (i = 0; i < CLUB_NSTEPS; i++) {
        uint16_t cur = pat->drums[lane][i];
        uint8_t prob = DSTEP2_PROB(cur);
        uint8_t cond = DSTEP2_COND(cur);
        uint8_t rat  = DSTEP2_RAT(cur);
        uint8_t mic  = DSTEP2_MICRO(cur);
        uint8_t pch  = DSTEP2_PITCH(cur);
        if (i < len && hits[i]) {
            uint8_t vel = 2u;
            if (pulse_num == 0 && acc >= 35u) vel = 3u;
            else if (acc >= 70u && (pulse_num & 1)) vel = 1u;
            pat->drums[lane][i] = DSTEP2_PACK(vel, prob, cond, rat, mic, pch);
            pulse_num++;
        } else {
            pat->drums[lane][i] = DSTEP2_PACK(0u, 0u, 0u, 0u, 0u, DSTEP_PITCH_NEUTRAL);
        }
    }
}

/* Helper to set a 16-step drum lane from compact string:
 * '.'=off, 'g'=ghost, 'x'=norm, 'X'=accent, 'd'=UKG lazy(+2),
 * 'p'=50% ghost, 'q'=70% norm, 'f'=FILL accent, 'F'=FILL 2x-ratchet,
 * 'n'=!FIL norm, 'r'=2x ratchet, 'R'=3x ratchet */
static void set_lane(uint16_t dst[CLUB_NSTEPS], const char *pat)
{
    int i;
    for (i = 0; i < CLUB_NSTEPS; i++) {
        char c = pat[i];
        uint16_t s = DSTEP2_PACK(0, 0, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
        if (c == 'g')      s = DSTEP2_PACK(1, 0, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'x') s = DSTEP2_PACK(2, 0, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'X') s = DSTEP2_PACK(3, 0, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'd') s = DSTEP2_PACK(1, 1, 0, 0, 2, DSTEP_PITCH_NEUTRAL);
        else if (c == 'p') s = DSTEP2_PACK(1, 3, 0, 0, 1, DSTEP_PITCH_NEUTRAL);
        else if (c == 'q') s = DSTEP2_PACK(2, 2, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'f') s = DSTEP2_PACK(3, 0, COND_FILL, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'F') s = DSTEP2_PACK(2, 0, COND_FILL, 1, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'n') s = DSTEP2_PACK(2, 0, COND_NOT_FILL, 0, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'r') s = DSTEP2_PACK(2, 1, 0, 1, 0, DSTEP_PITCH_NEUTRAL);
        else if (c == 'R') s = DSTEP2_PACK(2, 1, COND_2_2, 2, 0, DSTEP_PITCH_NEUTRAL);
        dst[i] = s;
    }
}

void club_load_groove(club_pat_t *pat, uint8_t g)
{
    int l, s;
    if (g >= CLUB_NGROOVE) g = 0;
    pat->groove_id = g;
    for (l = 0; l < CLUB_NLANE; l++) {
        pat->euclid_len[l] = 16;
        pat->euclid_rot[l] = 0;
        pat->euclid_acc[l] = 45;
        for (s = 0; s < CLUB_NSTEPS; s++)
            pat->drums[l][s] = DSTEP2_PACK(0, 0, 0, 0, 0, DSTEP_PITCH_NEUTRAL);
    }

    switch (g) {
    default:
    case 0: /* 2-STEP CL (Classic UKG: Beat 1 + syncopated kicks, beat 3 empty!) */
        set_lane(pat->drums[0], "X......g..x..g..");
        set_lane(pat->drums[1], "....X.....p.X.FF");
        set_lane(pat->drums[2], "..d....d.g....d.");
        set_lane(pat->drums[3], "x.gxx.gx.xgxx.gx");
        set_lane(pat->drums[4], "..n...X...n...X.");
        set_lane(pat->drums[5], "....x.......x..f");
        set_lane(pat->drums[6], "..p...q....p..q.");
        set_lane(pat->drums[7], "...p.......p..F.");
        break;
    case 1: /* DEEP 4X4 (Chicago/Berlin Deep House four-on-the-floor) */
        set_lane(pat->drums[0], "X...X...n...X...");
        set_lane(pat->drums[1], "....x.......x.FF");
        set_lane(pat->drums[2], "..g..d....g..d..");
        set_lane(pat->drums[3], "g.x.g.x.g.x.g.xr");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....X.......X..f");
        set_lane(pat->drums[6], "...g..p....g..q.");
        set_lane(pat->drums[7], "......p.......q.");
        break;
    case 2: /* SHUFFLE G (Swung UK Garage shuffle) */
        set_lane(pat->drums[0], "X.....g...x.....");
        set_lane(pat->drums[1], "....X.......X.fF");
        set_lane(pat->drums[2], "..d..d..d..d..d.");
        set_lane(pat->drums[3], "X.gXX.gXX.gXX.gX");
        set_lane(pat->drums[4], "..x.......x...q.");
        set_lane(pat->drums[5], "....x.......x...");
        set_lane(pat->drums[6], ".p..g..p..g..p..");
        set_lane(pat->drums[7], "..q.......p....F");
        break;
    case 3: /* MINIMAL H (Hypnotic Berlin/Romanian minimal house) */
        set_lane(pat->drums[0], "X...X...X...n...");
        set_lane(pat->drums[1], "....g.......x..f");
        set_lane(pat->drums[2], ".g....p..d....g.");
        set_lane(pat->drums[3], "x.g.x.g.x.r.x.g.");
        set_lane(pat->drums[4], "..x...q...x...q.");
        set_lane(pat->drums[5], "....q.......x...");
        set_lane(pat->drums[6], "...p...q...p...R");
        set_lane(pat->drums[7], "......p.......p.");
        break;
    case 4: /* SPEED GRG (Driving 4x4 Speed Garage with rolling hats & vocal chops) */
        set_lane(pat->drums[0], "X...X...X...X.g.");
        set_lane(pat->drums[1], "....X.......X.FF");
        set_lane(pat->drums[2], "..g...d...g...d.");
        set_lane(pat->drums[3], "XxgXXxgXXxgXXxgX");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....X.......X..f");
        set_lane(pat->drums[6], "..p..q..p..q..p.");
        set_lane(pat->drums[7], "x.....p..x....q.");
        break;
    case 5: /* SOULFUL H (Warm New York / soulful house) */
        set_lane(pat->drums[0], "X...X...X..gX...");
        set_lane(pat->drums[1], "....x..g....x.f.");
        set_lane(pat->drums[2], ".p....d..g...d..");
        set_lane(pat->drums[3], "x.gxx.gxx.gxx.gx");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....X.......X...");
        set_lane(pat->drums[6], "..x...g..x..p...");
        set_lane(pat->drums[7], "......q.......p.");
        break;
    case 6: /* DARK 2STP (Burial / South London moody 2-step) */
        set_lane(pat->drums[0], "X......g..n....g");
        set_lane(pat->drums[1], "....X.......X.RF");
        set_lane(pat->drums[2], "..d....d...d..d.");
        set_lane(pat->drums[3], "g.g.x.g.g.g.x.g.");
        set_lane(pat->drums[4], "..q.......q.....");
        set_lane(pat->drums[5], "....x.......x...");
        set_lane(pat->drums[6], "........p.....q.");
        set_lane(pat->drums[7], "..q.......p....f");
        break;
    case 7: /* BROKEN BT (West London broken beat / bruk) */
        set_lane(pat->drums[0], "X..g...X....g...");
        set_lane(pat->drums[1], "....X.....x...FF");
        set_lane(pat->drums[2], "..d..x...d..d...");
        set_lane(pat->drums[3], "x.g.x.g.x.g.x.r.");
        set_lane(pat->drums[4], "..x...p...x.....");
        set_lane(pat->drums[5], "....q.......X...");
        set_lane(pat->drums[6], ".x..p...q..x..p.");
        set_lane(pat->drums[7], "...q.......p..q.");
        break;
    case 8: /* DUB HOUSE */
        set_lane(pat->drums[0], "X...X...X...n...");
        set_lane(pat->drums[1], "....x.......x.f.");
        set_lane(pat->drums[2], "..p...g..p....d.");
        set_lane(pat->drums[3], "g.x.g.x.g.x.g.x.");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....x.......x...");
        set_lane(pat->drums[6], "...q......q.....");
        set_lane(pat->drums[7], "..p.....p.....R.");
        break;
    case 9: /* SKIPPY UK */
        set_lane(pat->drums[0], "X.....x...g..x..");
        set_lane(pat->drums[1], "....X...g...X.FF");
        set_lane(pat->drums[2], "..d..d..d..d..d.");
        set_lane(pat->drums[3], "x.gxx.r.x.gxx.gx");
        set_lane(pat->drums[4], "..X.......X...q.");
        set_lane(pat->drums[5], "....x.......x...");
        set_lane(pat->drums[6], ".q....p..q....p.");
        set_lane(pat->drums[7], "..q.......p...q.");
        break;
    case 10: /* DISCO DP */
        set_lane(pat->drums[0], "X...X...X...X...");
        set_lane(pat->drums[1], "....X.......X.fF");
        set_lane(pat->drums[2], "..g...g...g...g.");
        set_lane(pat->drums[3], "x.x.x.x.x.x.x.xr");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....X.......X...");
        set_lane(pat->drums[6], "..x..g..x..g..x.");
        set_lane(pat->drums[7], "................");
        break;
    case 11: /* LO-FI HSE */
        set_lane(pat->drums[0], "X...X...n...X..g");
        set_lane(pat->drums[1], "....d.......d.FF");
        set_lane(pat->drums[2], "..p...d...p...d.");
        set_lane(pat->drums[3], "g.x.g.x.g.x.g.x.");
        set_lane(pat->drums[4], "..x...q...x...q.");
        set_lane(pat->drums[5], "....X.......X...");
        set_lane(pat->drums[6], "........p.....q.");
        set_lane(pat->drums[7], "...p........q...");
        break;
    case 12: /* AFRO DEEP */
        set_lane(pat->drums[0], "X...X...X...X...");
        set_lane(pat->drums[1], "....x.......x.f.");
        set_lane(pat->drums[2], "x..x..x..x..x..x");
        set_lane(pat->drums[3], "..g...g...g...g.");
        set_lane(pat->drums[4], "..x...q...x...q.");
        set_lane(pat->drums[5], "....X.......X...");
        set_lane(pat->drums[6], ".x.g.x.g.x.g.x.g");
        set_lane(pat->drums[7], "......p.......q.");
        break;
    case 13: /* 4X4 GRG */
        set_lane(pat->drums[0], "X...X...X...X...");
        set_lane(pat->drums[1], "....X.......X.FF");
        set_lane(pat->drums[2], "..d...d...d...d.");
        set_lane(pat->drums[3], "x.gxx.gxx.gxx.gx");
        set_lane(pat->drums[4], "..X...X...X...X.");
        set_lane(pat->drums[5], "....X.......X..f");
        set_lane(pat->drums[6], "...p......p.....");
        set_lane(pat->drums[7], "..q.......q.....");
        break;
    case 14: /* MIDNIGHT */
        set_lane(pat->drums[0], "X......g..X...g.");
        set_lane(pat->drums[1], "....X.......X.FF");
        set_lane(pat->drums[2], "..d...p...d...p.");
        set_lane(pat->drums[3], "x.gxx.g.x.gxx.r.");
        set_lane(pat->drums[4], "..x...q...x...q.");
        set_lane(pat->drums[5], "....x.......x...");
        set_lane(pat->drums[6], ".p....q....p....");
        set_lane(pat->drums[7], "..q.....p.......");
        break;
    case 15: /* EUCLID CL (Polymetric Euclidean Club Groove!) */
        pat->euclid_len[0] = 16; pat->euclid_pulses[0] = 4;  pat->euclid_rot[0] = 0;
        pat->euclid_len[1] = 16; pat->euclid_pulses[1] = 2;  pat->euclid_rot[1] = 4;
        pat->euclid_len[2] = 12; pat->euclid_pulses[2] = 5;  pat->euclid_rot[2] = 1;
        pat->euclid_len[3] = 16; pat->euclid_pulses[3] = 11; pat->euclid_rot[3] = 0;
        pat->euclid_len[4] = 8;  pat->euclid_pulses[4] = 2;  pat->euclid_rot[4] = 2;
        pat->euclid_len[5] = 16; pat->euclid_pulses[5] = 2;  pat->euclid_rot[5] = 4;
        pat->euclid_len[6] = 13; pat->euclid_pulses[6] = 5;  pat->euclid_rot[6] = 2;
        pat->euclid_len[7] = 11; pat->euclid_pulses[7] = 3;  pat->euclid_rot[7] = 3;
        for (l = 0; l < CLUB_NLANE; l++) club_euclid_apply(pat, (uint8_t)l);
        return;
    }

    /* Count pulses per lane to sync Euclid view state with loaded groove */
    for (l = 0; l < CLUB_NLANE; l++) {
        uint8_t cnt = 0;
        for (s = 0; s < CLUB_NSTEPS; s++)
            if (DSTEP2_VEL(pat->drums[l][s]) > 0u) cnt++;
        pat->euclid_pulses[l] = cnt;
    }
}

void club_proj_defaults(club_proj_t *p)
{
    uint8_t *b = (uint8_t *)p;
    uint32_t i;
    for (i = 0; i < sizeof *p; i++) b[i] = 0;

    p->magic = 0x4D434C31u; /* "MCL1" */
    p->version = 1u;
    p->bpm = 132;
    p->swing = 62;
    p->humanize = 25;
    p->pat_idx = 0;
    p->drum_kit = 1;      /* UKG 2STP */
    p->key_patch = 1;     /* Deep Stab */
    p->toy_patch = 8;     /* Glass Bell */
    p->bass_patch = 0;    /* M1 OrgBs */

    p->track_vol[TRK_STAB] = 82;
    p->track_vol[TRK_TOY]  = 78;
    p->track_vol[TRK_BASS] = 88;
    p->track_vol[TRK_DRUM] = 92;

    p->track_pan[TRK_STAB] = 58;
    p->track_pan[TRK_TOY]  = 72;
    p->track_pan[TRK_BASS] = 64;
    p->track_pan[TRK_DRUM] = 64;

    p->track_tone[TRK_STAB] = 74;
    p->track_tone[TRK_TOY]  = 82;
    p->track_tone[TRK_BASS] = 58;
    p->track_tone[TRK_DRUM] = 85;

    p->track_mute = 0;
    p->strum_ms = 8;
    p->auto_fill = 1;

    /* Toybox: Tombola active right out of the box! */
    p->toy_on = 1;
    p->toy_mode = TOY_TOMBOLA;
    p->toy_target = TOY_TGT_SYNTH;
    p->toy_quant = TOY_Q_SWING;

    p->tomb_sides = 6;
    p->tomb_spin = 28;
    p->tomb_grav = 48;
    p->tomb_bounce = 86;
    p->tomb_gate = 0;

    p->orb_speed = 46;
    p->orb_spokes = 2;
    p->orb_spread = 55;
    p->orb_drift = 18;

    p->tur_len = 8;
    p->tur_lock = 72;
    p->tur_dens = 70;
    p->tur_range = 2;

    p->pin_drop = 52;
    p->pin_bias = 50;
    p->pin_bump = 45;
    p->pin_grav = 55;

    p->cel_rule = 0;
    p->cel_div = 2;
    p->cel_dens = 42;
    p->cel_gate = 65;

    /* Club Master Bus */
    p->amb_type = 3;      /* NEON HUM */
    p->amb_level = 18;
    p->chorus_mix = 45;
    p->tape_warm = 28;
    p->grit = 12;
    p->duck = 58;
    p->echo_mix = 30;
    p->echo_time = 2;     /* dotted 8th */
    p->reverb_mix = 34;
    p->dj_filter = 50;

    p->theme = 0;         /* VA-11 NEON */
    p->key_mode = KEYMODE_CHORD;
    p->octave_off = 2;
    p->playing_boot = 1;

    for (i = 0; i < CLUB_NPAT; i++) {
        club_pat_t *pt = &p->pat[i];
        uint8_t dummy_bpm = 132;
        club_load_prog(pt, (uint8_t)(i % CLUB_NPROG), i == 0 ? &p->bpm : &dummy_bpm);
        club_load_groove(pt, (uint8_t)((i == 0) ? 0 : (i == 1 ? 1 : (i + 2) % CLUB_NGROOVE)));
        pt->voicing = (i == 0) ? VO_HOUSE : VO_STAB;
        pt->stab_style = (i == 0) ? 1 : (uint8_t)(i % CLUB_NSTAB);
        pt->bass_style = (i == 0) ? 0 : (uint8_t)(i % CLUB_NBASS_STY);
        pt->fill_macro = (uint8_t)(i % CLUB_NFILL);
    }
}

void club_inspire_track(club_proj_t *p, int track, uint32_t *rng)
{
    club_pat_t *pt = &p->pat[p->pat_idx & 3u];
    uint32_t r = rng_next(rng);
    if (track == TRK_STAB) {
        uint8_t np = (uint8_t)(r % CLUB_NPROG);
        club_load_prog(pt, np, 0);
        pt->voicing = (uint8_t)((r >> 4) % CLUB_NVOICING);
        pt->stab_style = (uint8_t)((r >> 8) % CLUB_NSTAB);
        p->key_patch = (uint8_t)((r >> 12) % 10u);
    } else if (track == TRK_TOY) {
        p->toy_on = 1;
        p->toy_mode = (uint8_t)(r % CLUB_NTOY);
        p->toy_patch = (uint8_t)((r >> 4) % 16u);
        p->tomb_sides = (uint8_t)(3u + ((r >> 8) % 6u));
        p->tomb_spin = (int8_t)(-60 + (int)((r >> 12) % 121u));
        p->tur_lock = (uint8_t)(40u + ((r >> 16) % 55u));
    } else if (track == TRK_BASS) {
        p->bass_patch = (uint8_t)(r % 8u);
        pt->bass_style = (uint8_t)((r >> 4) % 7u);
    } else {
        uint8_t ng = (uint8_t)(r % CLUB_NGROOVE);
        club_load_groove(pt, ng);
        p->drum_kit = (uint8_t)((r >> 5) % CLUB_NKIT);
        pt->fill_macro = (uint8_t)((r >> 9) % CLUB_NFILL);
    }
}

void club_inspire_vibe(club_proj_t *p, uint32_t *rng)
{
    club_pat_t *pt = &p->pat[p->pat_idx & 3u];
    uint32_t r = rng_next(rng);
    uint8_t np = (uint8_t)(r % CLUB_NPROG);
    club_load_prog(pt, np, &p->bpm);
    club_load_groove(pt, (uint8_t)((r >> 5) % CLUB_NGROOVE));
    p->drum_kit = (uint8_t)((r >> 9) % CLUB_NKIT);
    p->key_patch = (uint8_t)((r >> 12) % 10u);
    p->toy_patch = (uint8_t)((r >> 16) % 16u);
    p->bass_patch = (uint8_t)((r >> 20) % 8u);
    pt->voicing = (uint8_t)((r >> 23) % CLUB_NVOICING);
    pt->stab_style = (uint8_t)((r >> 26) % CLUB_NSTAB);
    pt->bass_style = (uint8_t)((r >> 28) % 7u);
    p->swing = (p->bpm >= 128u) ? (uint8_t)(58u + (r % 9u)) : (uint8_t)(52u + (r % 6u));
    p->toy_mode = (uint8_t)((r >> 3) % CLUB_NTOY);
    p->toy_on = 1;
}

/* =========================================================================
 * 5 PLAYABLE CREATIVE SEQUENCER ENGINES
 * ========================================================================= */
static void push_toy_ev(club_toy_ev_t *evs, int *n_evs, uint8_t is_perc, uint8_t target,
                        uint8_t midi, uint8_t vel, uint8_t pan, uint8_t gate_pct)
{
    if (*n_evs >= CLUB_TOY_MAX_EV) return;
    evs[*n_evs] = (club_toy_ev_t){1, is_perc, target, midi, vel, pan, gate_pct};
    (*n_evs)++;
}

static uint8_t toy_pick_note(const club_proj_t *p, const uint8_t *cn, int cn_n, uint8_t root_pc,
                             int deg, int oct_span)
{
    const club_pat_t *pt = &p->pat[p->pat_idx & 3u];
    if (cn_n > 0 && (deg & 1) == 0) {
        int idx = ((deg / 2) % cn_n + cn_n) % cn_n;
        int oct = (deg / (cn_n * 2)) % (oct_span < 1 ? 1 : oct_span);
        int m = (int)cn[idx] + oct * 12;
        while (m > 96) m -= 12;
        while (m < 48) m += 12;
        return (uint8_t)m;
    }
    return club_scale_degree_midi(root_pc, pt->scale, deg, 3 + (deg % (oct_span < 1 ? 1 : oct_span)));
}

static void emit_for_target(const club_proj_t *p, uint8_t midi, uint8_t vel, uint8_t pan,
                            uint8_t gate_pct, uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    if (p->toy_target == TOY_TGT_SYNTH) {
        push_toy_ev(evs, n_evs, 0, TRK_TOY, midi, vel, pan, gate_pct);
    } else if (p->toy_target == TOY_TGT_STAB) {
        push_toy_ev(evs, n_evs, 0, TRK_STAB, midi, vel, pan, gate_pct);
    } else if (p->toy_target == TOY_TGT_PERC) {
        static const uint8_t PERC_LANES[5] = {2, 6, 7, 3, 4};
        uint8_t lane = PERC_LANES[(midi + rng_next(rng)) % 5u];
        push_toy_ev(evs, n_evs, 1, lane, midi, vel, pan, 50);
    } else { /* MIX */
        if ((rng_next(rng) & 3u) == 0u) {
            static const uint8_t MIX_LANES[3] = {2, 6, 7};
            uint8_t lane = MIX_LANES[midi % 3u];
            push_toy_ev(evs, n_evs, 1, lane, midi, (uint8_t)(vel * 3u / 4u), pan, 50);
        } else {
            push_toy_ev(evs, n_evs, 0, TRK_TOY, midi, vel, pan, gate_pct);
        }
    }
}

void club_toy_init(club_toy_state_t *ts, uint32_t seed)
{
    uint8_t *p = (uint8_t *)ts;
    uint32_t i;
    for (i = 0; i < sizeof *ts; i++) p[i] = 0;

    /* Seed 3 Tombola balls */
    for (i = 0; i < 3; i++) {
        ts->tomb[i].alive = 1;
        ts->tomb[i].x = -0.35f + (float)i * 0.35f;
        ts->tomb[i].y = -0.35f + (float)(i & 1u) * 0.2f;
        ts->tomb[i].vx = 0.45f * ((i & 1u) ? -1.0f : 1.0f);
        ts->tomb[i].vy = 0.25f + (float)i * 0.12f;
        ts->tomb[i].midi = (uint8_t)(60u + i * 7u);
    }

    /* Seed 6 Orbits */
    for (i = 0; i < CLUB_ORBIT_RINGS; i++) {
        ts->orb_ang[i] = (float)i * 0.16f;
        ts->orb_active[i] = (i < 4) ? 1u : 0u;
        ts->orb_dir[i] = (i & 1u) ? -1 : 1;
        ts->orb_deg[i] = (uint8_t)(i * 2u);
    }

    /* Seed Turing 16-bit register */
    ts->tur_reg = (uint16_t)(seed ^ 0xA55Au);
    if (ts->tur_reg == 0u) ts->tur_reg = 0x5A3Cu;

    /* Seed 2 Pinball balls */
    for (i = 0; i < 2; i++) {
        ts->pin[i].alive = 1;
        ts->pin[i].x = (i == 0) ? -0.25f : 0.25f;
        ts->pin[i].y = -0.9f;
        ts->pin[i].vx = (i == 0) ? 0.18f : -0.18f;
        ts->pin[i].vy = 0.2f;
        ts->pin[i].midi = (uint8_t)(60u + i * 5u);
    }

    /* Seed 8x8 Cells (Glider + Blinker!) */
    ts->cel_grid[1] = 0x04u;
    ts->cel_grid[2] = 0x08u;
    ts->cel_grid[3] = 0x0Eu;
    ts->cel_grid[5] = 0x70u;
}

static void step_tombola(const club_proj_t *p, club_toy_state_t *ts,
                         const uint8_t *cn, int cn_n, uint8_t root_pc,
                         float dt, uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    int i, sides = p->tomb_sides < 3 ? 3 : (p->tomb_sides > 8 ? 8 : p->tomb_sides);
    float spin_rad_s = ((float)p->tomb_spin * 0.025f); /* -2.5 .. +2.5 rad/s */
    float grav = ((float)p->tomb_grav * 0.028f);
    float bounce = ((float)p->tomb_bounce * 0.01f);
    float r_poly = 0.86f;
    float apothem = r_poly * fm_cosf(FM_PI / (float)sides);
    int alive_cnt = 0;

    ts->tomb_angle += spin_rad_s * dt;
    if (ts->tomb_angle >= FM_TWO_PI) ts->tomb_angle -= FM_TWO_PI;
    if (ts->tomb_angle < 0.0f) ts->tomb_angle += FM_TWO_PI;
    if (ts->tomb_wall_flash > 0u) ts->tomb_wall_flash--;
    ts->tomb_tick++;

    for (i = 0; i < CLUB_TOMB_BALLS; i++) {
        club_ball_t *b = &ts->tomb[i];
        int s;
        float best_d = -999.0f;
        int best_s = 0;
        if (!b->alive) continue;
        alive_cnt++;
        if (b->flash > 0u) b->flash--;

        b->vy += grav * dt;
        b->x += b->vx * dt;
        b->y += b->vy * dt;

        /* Check against all polygon half-planes */
        for (s = 0; s < sides; s++) {
            float ang = ts->tomb_angle + (FM_TWO_PI * ((float)s + 0.5f) / (float)sides);
            float nx = fm_cosf(ang);
            float ny = fm_sinf(ang);
            float proj = b->x * nx + b->y * ny;
            if (proj > best_d) {
                best_d = proj;
                best_s = s;
            }
        }
        if (best_d > apothem) {
            float ang = ts->tomb_angle + (FM_TWO_PI * ((float)best_s + 0.5f) / (float)sides);
            float nx = fm_cosf(ang);
            float ny = fm_sinf(ang);
            /* Escape through bottom gate if gate > 0 and wall points mostly downward */
            if (p->tomb_gate > 0u && ny > 0.65f && (rng_next(rng) % 100u) < p->tomb_gate) {
                b->alive = 0;
                continue;
            }
            /* Push back inside */
            b->x -= (best_d - apothem) * nx;
            b->y -= (best_d - apothem) * ny;
            {
                float vn = b->vx * nx + b->vy * ny;
                if (vn > 0.0f) {
                    float spd;
                    b->vx -= (1.0f + bounce) * vn * nx;
                    b->vy -= (1.0f + bounce) * vn * ny;
                    /* Add tangential spin kick from rotating wall */
                    b->vx += -ny * spin_rad_s * 0.18f;
                    b->vy += nx * spin_rad_s * 0.18f;
                    spd = fm_sqrtf(b->vx * b->vx + b->vy * b->vy);
                    if (spd > 2.2f) {
                        float sc = 2.2f / spd;
                        b->vx *= sc;
                        b->vy *= sc;
                    } else if (spd < 0.35f) {
                        b->vx += -nx * 0.25f;
                        b->vy += -ny * 0.25f;
                    }
                    if (vn > 0.08f) {
                        uint8_t m = club_quantize_midi(p->pat[p->pat_idx & 3u].key, p->pat[p->pat_idx & 3u].scale,
                                                       b->midi ? b->midi : toy_pick_note(p, cn, cn_n, root_pc, best_s * 2, 2));
                        uint8_t vel = (uint8_t)fm_clampf(52.0f + vn * 48.0f, 45.0f, 124.0f);
                        uint8_t pan = (uint8_t)fm_clampf(64.0f + b->x * 48.0f, 12.0f, 116.0f);
                        emit_for_target(p, m, vel, pan, 65, rng, evs, n_evs);
                        b->flash = 6;
                        ts->tomb_wall_flash = 4;
                        ts->hit_flash = 6;
                        ts->last_midi = m;
                    }
                }
            }
        }
        /* Safety clamp if ball ever escapes */
        if (b->x * b->x + b->y * b->y > 2.2f) {
            b->x = 0.0f; b->y = -0.3f; b->vx = 0.4f; b->vy = 0.2f;
        }
    }

    /* Auto-respawn if all balls escaped */
    if (alive_cnt == 0 && (ts->tomb_tick % 18u) == 0u) {
        ts->tomb[0].alive = 1;
        ts->tomb[0].x = ((float)(rng_next(rng) % 40u) - 20.0f) * 0.01f;
        ts->tomb[0].y = -0.45f;
        ts->tomb[0].vx = ((float)(rng_next(rng) % 60u) - 30.0f) * 0.015f;
        ts->tomb[0].vy = 0.25f;
        ts->tomb[0].midi = toy_pick_note(p, cn, cn_n, root_pc, (int)(rng_next(rng) % 8u), 2);
    }
}

static void step_orbit(const club_proj_t *p, club_toy_state_t *ts,
                       const uint8_t *cn, int cn_n, uint8_t root_pc,
                       float dt, uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    static const float RATIO[CLUB_ORBIT_RINGS] = {1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 4.0f};
    int i, spk;
    int spokes = p->orb_spokes < 1 ? 1 : (p->orb_spokes > 4 ? 4 : p->orb_spokes);
    float base_spd = (0.14f + (float)p->orb_speed * 0.008f) * dt;
    float spread = (float)p->orb_spread * 0.01f;

    for (i = 0; i < CLUB_ORBIT_RINGS; i++) {
        float prev, next;
        if (ts->orb_flash[i] > 0u) ts->orb_flash[i]--;
        if (!ts->orb_active[i]) continue;
        prev = ts->orb_ang[i];
        {
            float spd = base_spd * (1.0f + (RATIO[i] - 1.0f) * spread);
            next = prev + (float)ts->orb_dir[i] * spd;
        }
        if (next >= 1.0f) next -= 1.0f;
        if (next < 0.0f) next += 1.0f;

        for (spk = 0; spk < spokes; spk++) {
            float trg = (float)spk / (float)spokes;
            int hit = 0;
            if (ts->orb_dir[i] > 0) {
                if (prev <= next) hit = (prev < trg && next >= trg) || (trg == 0.0f && next < prev);
                else hit = (prev < trg || next >= trg);
            } else {
                if (prev >= next) hit = (prev > trg && next <= trg) || (trg == 0.0f && next > prev);
                else hit = (prev > trg || next <= trg);
            }
            if (hit) {
                int deg = (int)ts->orb_deg[i];
                if (p->orb_drift > 0u && (rng_next(rng) % 100u) < p->orb_drift)
                    deg += (int)(rng_next(rng) % 3u) - 1;
                {
                    uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, deg, 2);
                    uint8_t vel = (uint8_t)(82u + ((5 - i) * 7u));
                    uint8_t pan = (uint8_t)(30u + i * 14u);
                    emit_for_target(p, m, vel, pan, 75, rng, evs, n_evs);
                    ts->orb_flash[i] = 6;
                    ts->hit_flash = 6;
                    ts->last_midi = m;
                }
            }
        }
        ts->orb_ang[i] = next;
    }
}

static void step_turing(const club_proj_t *p, club_toy_state_t *ts,
                        const uint8_t *cn, int cn_n, uint8_t root_pc,
                        uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    uint8_t len = p->tur_len < 3u ? 3u : (p->tur_len > 16u ? 16u : p->tur_len);
    uint16_t mask = (uint16_t)((1u << len) - 1u);
    uint16_t msb = (uint16_t)((ts->tur_reg >> (len - 1u)) & 1u);
    uint8_t flip = ((rng_next(rng) % 100u) >= p->tur_lock) ? 1u : 0u;
    uint16_t new_bit = msb ^ flip;
    ts->tur_reg = (uint16_t)(((ts->tur_reg << 1) | new_bit) & mask);
    if (ts->tur_reg == 0u) ts->tur_reg = 1u;
    ts->tur_last_flip = flip;

    if ((ts->tur_reg & 3u) == 0u && (rng_next(rng) % 100u) >= p->tur_dens)
        return;
    if ((rng_next(rng) % 100u) < p->tur_dens) {
        int deg = (int)(ts->tur_reg & 15u);
        uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, deg, p->tur_range);
        uint8_t vel = (uint8_t)(72u + ((ts->tur_reg >> 4) & 3u) * 14u);
        uint8_t pan = (uint8_t)(42u + ((ts->tur_reg >> 6) & 7u) * 6u);
        emit_for_target(p, m, vel, pan, 68, rng, evs, n_evs);
        ts->tur_last_midi = m;
        ts->hit_flash = 5;
        ts->last_midi = m;
    }
}

static void step_pinball(const club_proj_t *p, club_toy_state_t *ts,
                         const uint8_t *cn, int cn_n, uint8_t root_pc,
                         float dt, uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    int i, alive_cnt = 0;
    float grav = 0.6f + (float)p->pin_grav * 0.022f;
    float bias_f = ((float)p->pin_bias - 50.0f) * 0.014f;

    ts->pin_tick++;
    if (ts->pin_pocket_flash > 0u) ts->pin_pocket_flash >>= 1;
    if (ts->pin_peg_flash > 0u) ts->pin_peg_flash = 0u;

    for (i = 0; i < CLUB_PIN_BALLS; i++) {
        club_ball_t *b = &ts->pin[i];
        float old_y;
        int row, old_row, new_row;
        if (!b->alive) continue;
        alive_cnt++;
        old_y = b->y;
        b->vx += bias_f * dt;
        b->vy += grav * dt;
        b->x += b->vx * dt;
        b->y += b->vy * dt;

        /* Side wall bounce */
        if (b->x < -0.92f) { b->x = -0.92f; b->vx = fm_fabsf(b->vx) * 0.85f; }
        if (b->x >  0.92f) { b->x =  0.92f; b->vx = -fm_fabsf(b->vx) * 0.85f; }

        /* 5 rows of staggered pegs between y = -0.65 .. +0.55 */
        old_row = (int)((old_y + 0.75f) * 3.8f);
        new_row = (int)((b->y + 0.75f) * 3.8f);
        if (new_row != old_row && new_row >= 0 && new_row < 5) {
            row = new_row;
            float peg_x = (float)((int)((b->x + 1.0f) * 2.5f)) * 0.4f - 0.8f + ((row & 1) ? 0.2f : 0.0f);
            float dir = (b->x >= peg_x) ? 1.0f : -1.0f;
            if ((rng_next(rng) % 100u) < p->pin_bump) {
                b->vy = -fm_fabsf(b->vy) * 0.55f;
                b->vx += dir * 0.45f;
            } else {
                b->vy *= 0.65f;
                b->vx = dir * (0.28f + (float)(rng_next(rng) % 25u) * 0.01f);
            }
            {
                int col_i = (int)((b->x + 1.0f) * 2.5f);
                if (col_i < 0) col_i = 0;
                if (col_i > 5) col_i = 5;
                ts->pin_peg_flash |= 1u << (row * 6 + col_i);
            }
            {
                uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, row * 2 + (b->x > 0.0f ? 1 : 0), 2);
                uint8_t pan = (uint8_t)fm_clampf(64.0f + b->x * 52.0f, 12.0f, 116.0f);
                emit_for_target(p, m, 76, pan, 45, rng, evs, n_evs);
                ts->hit_flash = 4;
                ts->last_midi = m;
            }
        }

        /* Reached bottom pockets! */
        if (b->y >= 0.90f) {
            int pock = (int)((b->x + 1.0f) * 4.0f);
            if (pock < 0) pock = 0;
            if (pock > 7) pock = 7;
            ts->pin_pocket_flash |= (uint8_t)(1u << pock);
            {
                uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, pock, 2);
                emit_for_target(p, m, 112, (uint8_t)(18 + pock * 13), 85, rng, evs, n_evs);
                ts->hit_flash = 7;
                ts->last_midi = m;
            }
            /* Respawn at top according to drop_rate */
            if ((rng_next(rng) % 100u) < p->pin_drop) {
                b->x = ((float)(rng_next(rng) % 120u) - 60.0f) * 0.01f;
                b->y = -0.92f;
                b->vx = ((float)(rng_next(rng) % 40u) - 20.0f) * 0.01f;
                b->vy = 0.15f;
            } else {
                b->alive = 0;
            }
        }
    }

    if (alive_cnt == 0 && (ts->pin_tick % 12u) == 0u) {
        ts->pin[0].alive = 1;
        ts->pin[0].x = ((float)(rng_next(rng) % 100u) - 50.0f) * 0.01f;
        ts->pin[0].y = -0.92f;
        ts->pin[0].vx = ((float)(rng_next(rng) % 40u) - 20.0f) * 0.01f;
        ts->pin[0].vy = 0.2f;
    }
}

static void evolve_cells(const club_proj_t *p, club_toy_state_t *ts, uint32_t *rng)
{
    uint8_t next[8];
    int r, c, alive = 0;
    for (r = 0; r < 8; r++) {
        next[r] = 0;
        for (c = 0; c < 8; c++) {
            int cur = (ts->cel_grid[r] >> c) & 1;
            int n = 0, dr, dc;
            if (p->cel_rule == 3) {
                /* Rule 30 1D cellular automaton scrolling downward */
                if (r == 0) {
                    int l = (ts->cel_grid[0] >> ((c + 7) & 7)) & 1;
                    int m = (ts->cel_grid[0] >> c) & 1;
                    int rt = (ts->cel_grid[0] >> ((c + 1) & 7)) & 1;
                    int pat = (l << 2) | (m << 1) | rt;
                    if ((0x1Eu >> pat) & 1) { next[0] |= (uint8_t)(1u << c); alive++; }
                } else {
                    if ((ts->cel_grid[r - 1] >> c) & 1) { next[r] |= (uint8_t)(1u << c); alive++; }
                }
                continue;
            }
            for (dr = -1; dr <= 1; dr++) {
                for (dc = -1; dc <= 1; dc++) {
                    if (dr == 0 && dc == 0) continue;
                    int rr = (r + dr) & 7;
                    int cc = (c + dc) & 7;
                    n += (ts->cel_grid[rr] >> cc) & 1;
                }
            }
            int born = 0;
            if (p->cel_rule == 0) { /* Conway's Life B3/S23 */
                born = cur ? (n == 2 || n == 3) : (n == 3);
            } else if (p->cel_rule == 1) { /* Seeds B2/S */
                born = !cur && (n == 2);
            } else { /* Day & Night B3678/S34678 */
                born = cur ? (n == 3 || n == 4 || n >= 6) : (n == 3 || n >= 6);
            }
            if (born) {
                next[r] |= (uint8_t)(1u << c);
                alive++;
            }
        }
    }
    for (r = 0; r < 8; r++) ts->cel_grid[r] = next[r];
    ts->cel_gen++;
    /* Auto-reseed if grid dies out */
    if (alive < 3) {
        for (r = 0; r < 8; r++) {
            uint8_t row = 0;
            for (c = 0; c < 8; c++)
                if ((rng_next(rng) % 100u) < p->cel_dens) row |= (uint8_t)(1u << c);
            ts->cel_grid[r] = row;
        }
    }
}

static void step_cells(const club_proj_t *p, club_toy_state_t *ts,
                       const uint8_t *cn, int cn_n, uint8_t root_pc,
                       uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    int r, trig = 0;
    uint8_t col = ts->cel_col & 7u;
    for (r = 0; r < 8; r++) {
        if ((ts->cel_grid[r] >> col) & 1u) {
            uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, (7 - r) * 2, 2);
            uint8_t vel = (uint8_t)(78u + ((r & 3) * 11u));
            uint8_t pan = (uint8_t)(28u + col * 10u);
            emit_for_target(p, m, vel, pan, p->cel_gate, rng, evs, n_evs);
            ts->hit_flash = 5;
            ts->last_midi = m;
            if (++trig >= 3) break; /* cap 3 voices per column */
        }
    }
    ts->cel_col = (uint8_t)((col + 1u) & 7u);
    if (ts->cel_col == 0u && p->cel_div > 0u) {
        static const uint8_t DIV_PASSES[5] = {255, 1, 1, 2, 4};
        if (p->cel_div == 1u) {
            evolve_cells(p, ts, rng);
        } else {
            ts->cel_beat_cnt++;
            if (ts->cel_beat_cnt >= DIV_PASSES[p->cel_div < 5u ? p->cel_div : 2u]) {
                ts->cel_beat_cnt = 0;
                evolve_cells(p, ts, rng);
            }
        }
    }
    if (p->cel_div == 1u && (ts->cel_col & 3u) == 0u)
        evolve_cells(p, ts, rng);
}

void club_toy_physics_tick(const club_proj_t *p, club_toy_state_t *ts,
                           const uint8_t *cn, int cn_n, uint8_t root_pc,
                           float dt_sec, uint32_t *rng,
                           club_toy_ev_t *evs, int *n_evs)
{
    *n_evs = 0;
    if (ts->hit_flash > 0u) ts->hit_flash--;
    if (!p->toy_on) return;
    if (p->toy_mode == TOY_TOMBOLA)
        step_tombola(p, ts, cn, cn_n, root_pc, dt_sec, rng, evs, n_evs);
    else if (p->toy_mode == TOY_ORBIT)
        step_orbit(p, ts, cn, cn_n, root_pc, dt_sec, rng, evs, n_evs);
    else if (p->toy_mode == TOY_PINBALL)
        step_pinball(p, ts, cn, cn_n, root_pc, dt_sec, rng, evs, n_evs);
}

void club_toy_clock_tick(const club_proj_t *p, club_toy_state_t *ts,
                         const uint8_t *cn, int cn_n, uint8_t root_pc,
                         uint8_t step16, uint32_t *rng,
                         club_toy_ev_t *evs, int *n_evs)
{
    (void)step16;
    *n_evs = 0;
    if (!p->toy_on) return;
    if (p->toy_mode == TOY_TURING)
        step_turing(p, ts, cn, cn_n, root_pc, rng, evs, n_evs);
    else if (p->toy_mode == TOY_CELLS)
        step_cells(p, ts, cn, cn_n, root_pc, rng, evs, n_evs);
}

void club_toy_key_action(const club_proj_t *p, club_toy_state_t *ts,
                         uint8_t key_idx, int is_black,
                         const uint8_t *cn, int cn_n, uint8_t root_pc,
                         uint32_t *rng, club_toy_ev_t *evs, int *n_evs)
{
    *n_evs = 0;
    if (p->toy_mode == TOY_TOMBOLA) {
        if (!is_black) {
            /* Drop a new glowing ball pitched to the played key! */
            int slot = (int)(ts->tomb_tick % CLUB_TOMB_BALLS), i;
            for (i = 0; i < CLUB_TOMB_BALLS; i++) {
                if (!ts->tomb[i].alive) { slot = i; break; }
            }
            ts->tomb[slot].alive = 1;
            ts->tomb[slot].x = -0.55f + ((float)(key_idx & 15u) / 15.0f) * 1.1f;
            ts->tomb[slot].y = -0.55f;
            ts->tomb[slot].vx = ((float)(key_idx & 7u) - 3.5f) * 0.16f;
            ts->tomb[slot].vy = 0.15f;
            ts->tomb[slot].midi = toy_pick_note(p, cn, cn_n, root_pc, key_idx, 2);
            ts->tomb[slot].flash = 6;
            emit_for_target(p, ts->tomb[slot].midi, 96, 64, 65, rng, evs, n_evs);
        } else {
            /* Black key gives all balls an upward/spin kick! */
            int i;
            for (i = 0; i < CLUB_TOMB_BALLS; i++) {
                if (ts->tomb[i].alive) {
                    ts->tomb[i].vy -= 0.7f;
                    ts->tomb[i].vx += (key_idx & 1u) ? 0.5f : -0.5f;
                }
            }
        }
    } else if (p->toy_mode == TOY_ORBIT) {
        if (!is_black) {
            int ring = key_idx % CLUB_ORBIT_RINGS;
            ts->orb_active[ring] ^= 1u;
            ts->orb_deg[ring] = (uint8_t)(key_idx % 12u);
            ts->orb_flash[ring] = 6;
            if (ts->orb_active[ring]) {
                uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, ts->orb_deg[ring], 2);
                emit_for_target(p, m, 100, 64, 75, rng, evs, n_evs);
            }
        } else {
            int ring = key_idx % CLUB_ORBIT_RINGS;
            ts->orb_dir[ring] = (int8_t)(-ts->orb_dir[ring]);
        }
    } else if (p->toy_mode == TOY_TURING) {
        if (!is_black) {
            /* Inject note degree into Turing shift register head */
            ts->tur_reg = (uint16_t)((ts->tur_reg & 0xFFF0u) | (key_idx & 15u));
            uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, key_idx, p->tur_range);
            emit_for_target(p, m, 102, 64, 70, rng, evs, n_evs);
            ts->tur_last_midi = m;
        } else {
            /* Black key flips bits & mutates register */
            ts->tur_reg ^= (uint16_t)(1u << (key_idx % 16u));
        }
    } else if (p->toy_mode == TOY_PINBALL) {
        if (!is_black) {
            int slot = (int)(ts->pin_tick % CLUB_PIN_BALLS), i;
            for (i = 0; i < CLUB_PIN_BALLS; i++) {
                if (!ts->pin[i].alive) { slot = i; break; }
            }
            ts->pin[slot].alive = 1;
            ts->pin[slot].x = -0.8f + ((float)(key_idx & 15u) / 15.0f) * 1.6f;
            ts->pin[slot].y = -0.92f;
            ts->pin[slot].vx = ((float)(key_idx & 3u) - 1.5f) * 0.14f;
            ts->pin[slot].vy = 0.22f;
            ts->pin[slot].midi = toy_pick_note(p, cn, cn_n, root_pc, key_idx, 2);
        } else {
            /* Flippers! Launch balls back upward */
            int i;
            for (i = 0; i < CLUB_PIN_BALLS; i++) {
                if (ts->pin[i].alive) {
                    ts->pin[i].vy = -1.35f;
                    ts->pin[i].vx += (key_idx & 1u) ? 0.55f : -0.55f;
                }
            }
        }
    } else { /* TOY_CELLS */
        if (!is_black) {
            /* Stamp a glider or cell cluster at column (key_idx % 8) */
            int c = key_idx & 7u;
            int r = (key_idx >> 3) ? 4 : 1;
            ts->cel_grid[r]     ^= (uint8_t)(1u << c);
            ts->cel_grid[(r+1)&7] ^= (uint8_t)(1u << ((c+1)&7));
            ts->cel_grid[(r+2)&7] ^= (uint8_t)((1u << c) | (1u << ((c+1)&7)) | (1u << ((c+7)&7)));
            uint8_t m = toy_pick_note(p, cn, cn_n, root_pc, key_idx, 2);
            emit_for_target(p, m, 96, 64, 65, rng, evs, n_evs);
        } else {
            evolve_cells(p, ts, rng);
        }
    }
}

void club_toy_snapshot(const club_proj_t *p, const club_toy_state_t *ts, club_toy_vis_t *vis)
{
    int i;
    vis->mode = p->toy_mode;
    vis->on = p->toy_on;
    vis->tomb_sides = p->tomb_sides;
    {
        int a = (int)(ts->tomb_angle * (128.0f / FM_TWO_PI));
        vis->tomb_ang_q7 = (int8_t)(a & 127);
    }
    vis->tomb_wall_flash = ts->tomb_wall_flash;
    vis->tomb_alive = 0;
    for (i = 0; i < CLUB_TOMB_BALLS; i++) {
        vis->tomb_bx[i] = (int8_t)fm_clampf(ts->tomb[i].x * 100.0f, -100.0f, 100.0f);
        vis->tomb_by[i] = (int8_t)fm_clampf(ts->tomb[i].y * 100.0f, -100.0f, 100.0f);
        if (ts->tomb[i].alive) vis->tomb_alive |= (uint8_t)(1u << i);
    }
    vis->orb_spokes = p->orb_spokes;
    vis->orb_active = 0;
    vis->orb_flash = 0;
    for (i = 0; i < CLUB_ORBIT_RINGS; i++) {
        if (ts->orb_active[i]) vis->orb_active |= (uint8_t)(1u << i);
        if (ts->orb_flash[i])  vis->orb_flash  |= (uint8_t)(1u << i);
        vis->orb_ang_u8[i] = (uint8_t)fm_clampf(ts->orb_ang[i] * 255.0f, 0.0f, 255.0f);
    }
    vis->tur_reg = ts->tur_reg;
    vis->tur_len = p->tur_len;
    vis->tur_last_midi = ts->tur_last_midi;
    vis->tur_flip = ts->tur_last_flip;

    vis->pin_alive = 0;
    for (i = 0; i < CLUB_PIN_BALLS; i++) {
        vis->pin_bx[i] = (int8_t)fm_clampf(ts->pin[i].x * 100.0f, -100.0f, 100.0f);
        vis->pin_by[i] = (int8_t)fm_clampf(ts->pin[i].y * 100.0f, -100.0f, 100.0f);
        if (ts->pin[i].alive) vis->pin_alive |= (uint8_t)(1u << i);
    }
    vis->pin_pocket_flash = ts->pin_pocket_flash;
    vis->pin_peg_flash = ts->pin_peg_flash;

    for (i = 0; i < 8; i++) vis->cel_grid[i] = ts->cel_grid[i];
    vis->cel_col = ts->cel_col;
    vis->cel_gen = ts->cel_gen;
    vis->hit_flash = ts->hit_flash;
    vis->last_midi = ts->last_midi;
}
