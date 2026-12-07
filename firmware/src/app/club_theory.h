/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

#define CLUB_NCHORD_QUAL 16
#define CLUB_NVOICING    5
#define CLUB_NSCALE      8
#define CLUB_NPROG       16
#define CLUB_MAX_CNOTES  5

typedef enum {
    CH_MIN7 = 0, CH_MIN9, CH_MIN11, CH_MAJ7,
    CH_MAJ9, CH_DOM7, CH_DOM9, CH_DOM13,
    CH_SUS2, CH_9SUS4, CH_MIN6, CH_69,
    CH_ADD9, CH_DIM7, CH_M7B5, CH_5OCT
} club_chord_qual_t;

typedef enum {
    VO_STAB = 0, VO_DROP2, VO_SPREAD, VO_HOUSE, VO_QUARTAL
} club_voicing_t;

typedef struct {
    int8_t  semi;
    uint8_t qual;
    uint8_t beat_idx;
    uint8_t dur_beats;
} club_prog_ev_t;

typedef struct {
    const char *name;
    uint8_t bpm;
    uint8_t key;
    uint8_t scale;
    uint8_t count;
    club_prog_ev_t ev[8];
} club_prog_t;

extern const char *const CLUB_NOTE_NAMES[12];
extern const char *const CLUB_QUAL_NAMES[CLUB_NCHORD_QUAL];
extern const char *const CLUB_VOICING_NAMES[CLUB_NVOICING];
extern const char *const CLUB_SCALE_NAMES[CLUB_NSCALE];
extern const club_prog_t CLUB_PROGS[CLUB_NPROG];

int club_voice_chord(uint8_t root_pc, uint8_t qual, uint8_t voicing,
                     int prev_center_midi, uint8_t *notes_out);
uint8_t club_scale_degree_midi(uint8_t key, uint8_t scale, int deg, int base_oct);
uint8_t club_quantize_midi(uint8_t key, uint8_t scale, int midi_note);
void club_diatonic_chord(uint8_t key, uint8_t scale, int deg,
                         uint8_t *out_root_pc, uint8_t *out_qual);
void club_chord_name(uint8_t root_pc, uint8_t qual, char *buf);
