/* SPDX-License-Identifier: GPL-3.0-only */
#include "club_theory.h"

const char *const CLUB_NOTE_NAMES[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

const char *const CLUB_QUAL_NAMES[CLUB_NCHORD_QUAL] = {
    "m7", "m9", "m11", "maj7",
    "maj9", "7", "9", "13",
    "sus2", "9sus", "m6", "6/9",
    "add9", "dim7", "m7b5", "5oct"
};

const char *const CLUB_VOICING_NAMES[CLUB_NVOICING] = {
    "STAB", "DROP2", "SPREAD", "HOUSE", "QUARTL"
};

const char *const CLUB_SCALE_NAMES[CLUB_NSCALE] = {
    "DORIAN", "NAT MIN", "MIN PNT", "HARM MN",
    "BLUES", "PHRYGN", "MAJOR", "MIXOLYD"
};

static const int8_t CHORD_INT[CLUB_NCHORD_QUAL][5] = {
    {0, 3, 7, 10, -1},   /* m7 */
    {0, 3, 7, 10, 14},   /* m9 */
    {0, 3, 10, 14, 17},  /* m11 */
    {0, 4, 7, 11, -1},   /* maj7 */
    {0, 4, 7, 11, 14},   /* maj9 */
    {0, 4, 7, 10, -1},   /* 7 */
    {0, 4, 10, 14, -1},  /* 9 */
    {0, 4, 10, 14, 21},  /* 13 */
    {0, 2, 7, 12, -1},   /* sus2 */
    {0, 5, 7, 10, 14},   /* 9sus4 */
    {0, 3, 7, 9, -1},    /* m6 */
    {0, 4, 7, 9, 14},    /* 6/9 */
    {0, 4, 7, 14, -1},   /* add9 */
    {0, 3, 6, 9, -1},    /* dim7 */
    {0, 3, 6, 10, -1},   /* m7b5 */
    {0, 7, 12, 19, -1},  /* 5oct (power stab) */
};

static const uint8_t SCALE_INT[CLUB_NSCALE][7] = {
    {0, 2, 3, 5, 7, 9, 10},  /* Dorian (classic Deep House!) */
    {0, 2, 3, 5, 7, 8, 10},  /* Natural Minor */
    {0, 3, 5, 7, 10, 12, 15},/* Minor Pentatonic */
    {0, 2, 3, 5, 7, 8, 11},  /* Harmonic Minor */
    {0, 3, 5, 6, 7, 10, 12}, /* Blues */
    {0, 1, 3, 5, 7, 8, 10},  /* Phrygian (dark UKG) */
    {0, 2, 4, 5, 7, 9, 11},  /* Major */
    {0, 2, 4, 5, 7, 9, 10},  /* Mixolydian */
};

static const uint8_t SCALE_LEN[CLUB_NSCALE] = {7, 7, 5, 7, 6, 7, 7, 7};

/* 16 Deep House & UK 2-Step Chord Progressions */
const club_prog_t CLUB_PROGS[CLUB_NPROG] = {
    /* 0: VA-11 Night (132 BPM, F Dorian UKG) */
    {"VA-11 NIGHT", 132, 5, 0, 4, {{0, CH_MIN9, 0, 4}, {3, CH_MAJ9, 4, 4}, {5, CH_MIN7, 8, 4}, {10, CH_9SUS4, 12, 4}}},
    /* 1: 2-Step London (134 BPM, C Minor classic UKG) */
    {"2-STEP LDN",  134, 0, 1, 4, {{0, CH_MIN9, 0, 4}, {8, CH_MAJ7, 4, 4}, {5, CH_MIN11, 8, 4}, {7, CH_MIN7, 12, 4}}},
    /* 2: Chicago 94 (122 BPM, D Dorian classic deep house) */
    {"CHICAGO 94",  122, 2, 0, 4, {{0, CH_MIN7, 0, 4}, {5, CH_MIN7, 4, 4}, {7, CH_MIN7, 8, 4}, {3, CH_MAJ7, 12, 4}}},
    /* 3: Shibuya 2AM (124 BPM, Eb Dorian soulful house) */
    {"SHIBUYA 2AM", 124, 3, 0, 4, {{0, CH_MIN9, 0, 4}, {5, CH_DOM13, 4, 4}, {10, CH_MIN7, 8, 4}, {8, CH_MAJ9, 12, 4}}},
    /* 4: Burial Rain (136 BPM, G# Minor dark 2-step) */
    {"BURIAL RAIN", 136, 8, 1, 4, {{0, CH_MIN7, 0, 4}, {10, CH_SUS2, 4, 4}, {8, CH_MAJ7, 8, 4}, {7, CH_M7B5, 12, 4}}},
    /* 5: Soho Garage (131 BPM, G Dorian bouncy organ stabs) */
    {"SOHO GARAGE", 131, 7, 0, 4, {{0, CH_MIN7, 0, 4}, {10, CH_MAJ7, 4, 4}, {5, CH_MIN9, 8, 4}, {3, CH_69, 12, 4}}},
    /* 6: Berlin Dub (120 BPM, A Phrygian hypnotic dub) */
    {"BERLIN DUB",  120, 9, 5, 4, {{0, CH_MIN7, 0, 4}, {0, CH_MIN11, 4, 4}, {1, CH_MAJ7, 8, 4}, {10, CH_MIN7, 12, 4}}},
    /* 7: Velvet Bar (121 BPM, Bb Minor late lounge) */
    {"VELVET BAR",  121, 10, 0, 4, {{0, CH_MIN9, 0, 4}, {3, CH_MAJ7, 4, 4}, {8, CH_MAJ9, 8, 4}, {5, CH_9SUS4, 12, 4}}},
    /* 8: Speed 99 (138 BPM, D Minor speed garage) */
    {"SPEED 99",    138, 2, 1, 4, {{0, CH_MIN7, 0, 4}, {8, CH_MAJ7, 4, 4}, {10, CH_DOM7, 8, 4}, {0, CH_5OCT, 12, 4}}},
    /* 9: Sub Tunnel (126 BPM, E Minor sub-heavy) */
    {"SUB TUNNEL",  126, 4, 1, 4, {{0, CH_MIN7, 0, 4}, {3, CH_MAJ7, 4, 4}, {7, CH_MIN7, 8, 4}, {5, CH_MIN9, 12, 4}}},
    /* 10: Neon Lounge (123 BPM, F# Dorian cyber bar) */
    {"NEON LOUNGE", 123, 6, 0, 4, {{0, CH_MIN9, 0, 4}, {5, CH_DOM9, 4, 4}, {10, CH_MAJ7, 8, 4}, {7, CH_MIN11, 12, 4}}},
    /* 11: Soul Deep (122 BPM, C Major / A Minor classic house) */
    {"SOUL DEEP",   122, 9, 0, 4, {{5, CH_MAJ9, 0, 4}, {4, CH_MIN7, 4, 4}, {2, CH_MIN9, 8, 4}, {0, CH_MIN11, 12, 4}}},
    /* 12: Bruk Beat (129 BPM, C# Minor broken beat) */
    {"BRUK BEAT",   129, 1, 0, 4, {{0, CH_MIN11, 0, 4}, {5, CH_DOM13, 4, 4}, {8, CH_MAJ9, 8, 4}, {10, CH_9SUS4, 12, 4}}},
    /* 13: Afterhours (118 BPM, D Minor moody) */
    {"AFTERHOURS",  118, 2, 1, 4, {{0, CH_MIN9, 0, 4}, {8, CH_MAJ9, 4, 4}, {5, CH_MIN6, 8, 4}, {7, CH_9SUS4, 12, 4}}},
    /* 14: Acid Alley (128 BPM, F Phrygian) */
    {"ACID ALLEY",  128, 5, 5, 4, {{0, CH_5OCT, 0, 4}, {1, CH_MAJ7, 4, 4}, {10, CH_MIN7, 8, 4}, {3, CH_SUS2, 12, 4}}},
    /* 15: Club Finale (130 BPM, G Minor uplifting) */
    {"CLUB FINALE", 130, 7, 0, 4, {{0, CH_MIN9, 0, 4}, {5, CH_MIN7, 4, 4}, {3, CH_MAJ9, 8, 4}, {10, CH_69, 12, 4}}},
};

static void sort_u8(uint8_t *a, int n)
{
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            if (a[j] < a[i]) {
                uint8_t t = a[i];
                a[i] = a[j];
                a[j] = t;
            }
        }
    }
}

int club_voice_chord(uint8_t root_pc, uint8_t qual, uint8_t voicing,
                     int prev_center_midi, uint8_t *notes_out)
{
    uint8_t pcs[CLUB_MAX_CNOTES];
    int n = 0, i, best_inv = 0, best_dist = 9999;
    if (qual >= CLUB_NCHORD_QUAL) qual = 0;
    if (voicing >= CLUB_NVOICING) voicing = 0;
    root_pc %= 12u;

    for (i = 0; i < CLUB_MAX_CNOTES; i++) {
        int8_t iv = CHORD_INT[qual][i];
        if (iv < 0) break;
        if (voicing == VO_HOUSE && i == 0 && qual < CH_SUS2) {
            /* House parallel minor/major stab includes root + upper extensions tightly */
            pcs[n++] = (uint8_t)((root_pc + iv) % 12u);
        } else {
            pcs[n++] = (uint8_t)((root_pc + iv) % 12u);
        }
    }
    if (n < 3) return 0;

    if (voicing == VO_HOUSE) {
        /* Classic Korg M1 parallel house-stab voicing centered near C4..G4 */
        int base = 60 + (int)root_pc;
        if (base > 68) base -= 12;
        for (i = 0; i < n; i++) {
            int m = base + CHORD_INT[qual][i];
            while (m > 80) m -= 12;
            notes_out[i] = (uint8_t)m;
        }
        sort_u8(notes_out, n);
        return n;
    }

    for (int inv = 0; inv < n; inv++) {
        uint8_t cand[CLUB_MAX_CNOTES];
        int base_oct = 4;
        int sum = 0, avg, dist;
        for (i = 0; i < n; i++) {
            int idx = (i + inv) % n;
            int m = (base_oct + 1) * 12 + (int)pcs[idx];
            if (i > 0 && m <= (int)cand[i - 1])
                m += 12;
            while (m < 48) m += 12;
            while (m > 82) m -= 12;
            cand[i] = (uint8_t)m;
        }
        sort_u8(cand, n);
        if (voicing == VO_DROP2 && n >= 4) {
            cand[n - 2] = (uint8_t)(cand[n - 2] >= 12 ? cand[n - 2] - 12 : cand[n - 2]);
            sort_u8(cand, n);
        } else if (voicing == VO_SPREAD && n >= 3) {
            cand[0] = (uint8_t)(cand[0] >= 12 ? cand[0] - 12 : cand[0]);
            if (n >= 4) cand[n - 1] = (uint8_t)(cand[n - 1] + 12 <= 84 ? cand[n - 1] + 12 : cand[n - 1]);
            sort_u8(cand, n);
        } else if (voicing == VO_QUARTAL) {
            for (i = 1; i < n; i++) {
                while ((int)cand[i] - (int)cand[i - 1] < 4 && cand[i] + 12 <= 84)
                    cand[i] += 12;
            }
            sort_u8(cand, n);
        }
        for (i = 0; i < n; i++) sum += cand[i];
        avg = sum / n;
        dist = avg > prev_center_midi ? avg - prev_center_midi : prev_center_midi - avg;
        if (dist < best_dist) {
            best_dist = dist;
            best_inv = inv;
            for (i = 0; i < n; i++) notes_out[i] = cand[i];
        }
    }
    (void)best_inv;
    return n;
}

uint8_t club_scale_degree_midi(uint8_t key, uint8_t scale, int deg, int base_oct)
{
    int len;
    int oct, idx, m;
    if (scale >= CLUB_NSCALE) scale = 0;
    len = (int)SCALE_LEN[scale];
    oct = deg >= 0 ? (deg / len) : ((deg - len + 1) / len);
    idx = ((deg % len) + len) % len;
    m = (base_oct + 1 + oct) * 12 + (int)(key % 12u) + (int)SCALE_INT[scale][idx];
    if (m < 24) m = 24;
    if (m > 108) m = 108;
    return (uint8_t)m;
}

uint8_t club_quantize_midi(uint8_t key, uint8_t scale, int midi_note)
{
    int len, best_m = midi_note, best_d = 999, i;
    int pc_in;
    if (scale >= CLUB_NSCALE) scale = 0;
    len = (int)SCALE_LEN[scale];
    key %= 12u;
    pc_in = ((midi_note - (int)key) % 12 + 12) % 12;
    for (i = 0; i < len; i++) {
        int spc = (int)(SCALE_INT[scale][i] % 12u);
        int d = spc - pc_in;
        if (d > 6) d -= 12;
        if (d < -6) d += 12;
        int ad = d < 0 ? -d : d;
        if (ad < best_d) {
            best_d = ad;
            best_m = midi_note + d;
        }
    }
    if (best_m < 24) best_m = 24;
    if (best_m > 108) best_m = 108;
    return (uint8_t)best_m;
}

void club_diatonic_chord(uint8_t key, uint8_t scale, int deg,
                         uint8_t *out_root_pc, uint8_t *out_qual)
{
    int len, d, r_off;
    static const uint8_t DORIAN_Q[7] = {CH_MIN9, CH_MIN7, CH_MAJ7, CH_DOM13, CH_MIN7, CH_M7B5, CH_MAJ9};
    static const uint8_t NATMIN_Q[7] = {CH_MIN9, CH_M7B5, CH_MAJ7, CH_MIN7, CH_MIN7, CH_MAJ9, CH_DOM7};
    static const uint8_t MAJOR_Q[7]  = {CH_MAJ9, CH_MIN7, CH_MIN7, CH_MAJ7, CH_DOM9, CH_MIN9, CH_M7B5};
    if (scale >= CLUB_NSCALE) scale = 0;
    len = (int)SCALE_LEN[scale];
    d = ((deg % len) + len) % len;
    r_off = (int)SCALE_INT[scale][d];
    *out_root_pc = (uint8_t)((key + r_off) % 12u);
    if (scale == 0) *out_qual = DORIAN_Q[d % 7];
    else if (scale == 6) *out_qual = MAJOR_Q[d % 7];
    else *out_qual = NATMIN_Q[d % 7];
}

void club_chord_name(uint8_t root_pc, uint8_t qual, char *buf)
{
    const char *rn = CLUB_NOTE_NAMES[root_pc % 12u];
    const char *qn = CLUB_QUAL_NAMES[qual < CLUB_NCHORD_QUAL ? qual : 0u];
    int i = 0;
    while (*rn) buf[i++] = *rn++;
    while (*qn) buf[i++] = *qn++;
    buf[i] = 0;
}
