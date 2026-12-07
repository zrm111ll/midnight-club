/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "club_theory.h"

#define CLUB_NPAT       4
#define CLUB_NTRACK     4
#define CLUB_NLANE      8
#define CLUB_NSTEPS     16
#define CLUB_NKIT       6
#define CLUB_NGROOVE    16
#define CLUB_NBASS_STY  8
#define CLUB_NSTAB      8
#define CLUB_NFILL      6
#define CLUB_NTOY       5
#define CLUB_NPUNCH_FX  8

#define CLUB_NPROB      6
#define CLUB_NCOND      8
#define CLUB_NRAT       4
#define CLUB_NMICRO     5

enum { TRK_STAB = 0, TRK_TOY, TRK_BASS, TRK_DRUM };
enum { KEYMODE_CHORD = 0, KEYMODE_SCALE, KEYMODE_DRUM, CLUB_NKEYMODE };
enum { TOY_TOMBOLA = 0, TOY_ORBIT, TOY_TURING, TOY_PINBALL, TOY_CELLS };
enum { TOY_TGT_SYNTH = 0, TOY_TGT_STAB, TOY_TGT_PERC, TOY_TGT_MIX, CLUB_NTOY_TGT };
enum { TOY_Q_FREE = 0, TOY_Q_16TH, TOY_Q_SWING, CLUB_NTOY_QUANT };
enum {
    COND_NONE = 0, COND_FILL, COND_NOT_FILL,
    COND_1_2, COND_2_2, COND_1_4, COND_4_4, COND_PRE
};

/* 2-byte packed Drum Step:
 * bits  0..1 : vel (0=off, 1=ghost, 2=norm, 3=accent)
 * bits  2..4 : prob (0=100%, 1=85%, 2=70%, 3=50%, 4=35%, 5=20%)
 * bits  5..7 : cond (0=---, 1=FILL, 2=!FIL, 3=1:2, 4=2:2, 5=1:4, 6=4:4, 7=PRE)
 * bits  8..9 : ratchet (0=1x, 1=2x, 2=3x, 3=4x)
 * bits 10..12: micro (0=grid, 1=+1 lazy, 2=+2 UKG drag, 3=-1 push, 4=-2 rush)
 * bits 13..15: pitch (0..7 -> -3..+4 semitones; 3 = 0 neutral)
 */
#define DSTEP_PITCH_NEUTRAL 3u
#define DSTEP2_PACK(vel, prob, cond, rat, mic, pitch) \
    ((uint16_t)(((uint16_t)(vel)   & 3u)         | \
                (((uint16_t)(prob) & 7u) << 2)   | \
                (((uint16_t)(cond) & 7u) << 5)   | \
                (((uint16_t)(rat)  & 3u) << 8)   | \
                (((uint16_t)(mic)  & 7u) << 10)  | \
                (((uint16_t)(pitch)& 7u) << 13)))

#define DSTEP2_VEL(s)   ((uint8_t)((s) & 3u))
#define DSTEP2_PROB(s)  ((uint8_t)(((s) >> 2) & 7u))
#define DSTEP2_COND(s)  ((uint8_t)(((s) >> 5) & 7u))
#define DSTEP2_RAT(s)   ((uint8_t)(((s) >> 8) & 3u))
#define DSTEP2_MICRO(s) ((uint8_t)(((s) >> 10) & 7u))
#define DSTEP2_PITCH(s) ((uint8_t)(((s) >> 13) & 7u))

typedef struct {
    uint8_t dur_beats;
    uint8_t root_pc;
    uint8_t qual;
    uint8_t vel;
} club_chord_slot_t;

typedef struct {
    club_chord_slot_t chords[CLUB_NSTEPS];
    uint16_t drums[CLUB_NLANE][CLUB_NSTEPS];
    uint8_t  euclid_len[CLUB_NLANE];     /* 1..16 (polymetric loop length per lane!) */
    uint8_t  euclid_pulses[CLUB_NLANE];  /* 0..euclid_len */
    uint8_t  euclid_rot[CLUB_NLANE];     /* 0..15 */
    uint8_t  euclid_acc[CLUB_NLANE];     /* 0..100 accent intensity */
    int8_t   bass_custom[CLUB_NSTEPS];   /* 0=auto, >0=MIDI, -1=rest */
    uint8_t  bass_style;                 /* 0..CLUB_NBASS_STY-1 */
    uint8_t  stab_style;                 /* 0..CLUB_NSTAB-1 */
    uint8_t  key;                        /* 0..11 */
    uint8_t  scale;                      /* 0..CLUB_NSCALE-1 */
    uint8_t  prog_id;                    /* 0..CLUB_NPROG-1 */
    uint8_t  groove_id;                  /* 0..CLUB_NGROOVE-1 */
    uint8_t  voicing;                    /* 0..CLUB_NVOICING-1 */
    uint8_t  fill_macro;                 /* 0..CLUB_NFILL-1 */
} club_pat_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t  bpm;                 /* 95..148 (Deep House 120-126, 2-Step 130-138) */
    uint8_t  swing;               /* 50..75 (%) */
    uint8_t  humanize;            /* 0..100 */
    uint8_t  pat_idx;             /* 0..3 */
    uint8_t  drum_kit;            /* 0..CLUB_NKIT-1 */
    uint8_t  key_patch;           /* 0..15 (Chords/Stabs) */
    uint8_t  toy_patch;           /* 0..15 (Toy Synth) */
    uint8_t  bass_patch;          /* 0..7  (Club Bass) */
    uint8_t  track_vol[4];        /* 0..100 */
    uint8_t  track_pan[4];        /* 0..127 */
    uint8_t  track_tone[4];       /* 0..100 */
    uint8_t  track_mute;          /* bitmask bits 0..3 */
    uint8_t  strum_ms;            /* 0..40 ms */
    uint8_t  auto_fill;           /* 0/1: bar-4 automatic fill */
    /* Creative Toybox Sequencer */
    uint8_t  toy_on;              /* 0/1 */
    uint8_t  toy_mode;            /* 0..CLUB_NTOY-1 */
    uint8_t  toy_target;          /* 0..CLUB_NTOY_TGT-1 */
    uint8_t  toy_quant;           /* 0..CLUB_NTOY_QUANT-1 */
    /* Tombola */
    uint8_t  tomb_sides;          /* 3..8 */
    int8_t   tomb_spin;           /* -100..+100 */
    uint8_t  tomb_grav;           /* 0..100 */
    uint8_t  tomb_bounce;         /* 30..105 */
    uint8_t  tomb_gate;           /* 0..100 (bottom escape gate probability) */
    /* Orbit */
    uint8_t  orb_speed;           /* 10..100 */
    uint8_t  orb_spokes;          /* 1..4 */
    uint8_t  orb_spread;          /* 0..100 */
    uint8_t  orb_drift;           /* 0..100 */
    /* Turing Machine */
    uint8_t  tur_len;             /* 3..16 */
    uint8_t  tur_lock;            /* 0..100 */
    uint8_t  tur_dens;            /* 10..100 */
    uint8_t  tur_range;           /* 1..3 octaves */
    /* Pinball */
    uint8_t  pin_drop;            /* 10..100 */
    uint8_t  pin_bias;            /* 0..100 (50=center) */
    uint8_t  pin_bump;            /* 0..100 */
    uint8_t  pin_grav;            /* 20..100 */
    /* Cells (8x8 Cellular Automata) */
    uint8_t  cel_rule;            /* 0..3 */
    uint8_t  cel_div;             /* 0..4 */
    uint8_t  cel_dens;            /* 10..90 */
    uint8_t  cel_gate;            /* 20..110 */
    /* Master Club Bus */
    uint8_t  amb_type;            /* 0..3 */
    uint8_t  amb_level;           /* 0..100 */
    uint8_t  chorus_mix;          /* 0..100 */
    uint8_t  tape_warm;           /* 0..100 */
    uint8_t  grit;                /* 0..100 */
    uint8_t  duck;                /* 0..100 */
    uint8_t  echo_mix;            /* 0..100 */
    uint8_t  echo_time;           /* 0..5 */
    uint8_t  reverb_mix;          /* 0..100 */
    uint8_t  dj_filter;           /* 0..100 (50=neutral) */
    /* UI & Play */
    uint8_t  theme;               /* 0..3 */
    uint8_t  key_mode;            /* KEYMODE_* */
    uint8_t  octave_off;          /* 0..4 */
    uint8_t  playing_boot;        /* 1 */
    uint8_t  reserved[16];
    club_pat_t pat[CLUB_NPAT];
} club_proj_t;

typedef struct {
    const char *name;
    uint8_t smp[CLUB_NLANE];
    int8_t  pitch[CLUB_NLANE];
    uint8_t grit;
    uint8_t tone;
} club_kit_t;

/* Creative Sequencer Event & State */
#define CLUB_TOMB_BALLS  8
#define CLUB_ORBIT_RINGS 6
#define CLUB_PIN_BALLS   6
#define CLUB_TOY_MAX_EV  8

typedef struct {
    uint8_t active;
    uint8_t is_perc;  /* 0=FM note, 1=drum lane */
    uint8_t target;   /* TRK_STAB / TRK_TOY / drum lane */
    uint8_t midi;     /* MIDI note if !is_perc */
    uint8_t vel;      /* 1..127 */
    uint8_t pan;      /* 0..127 */
    uint8_t gate_pct; /* 20..110 */
} club_toy_ev_t;

typedef struct {
    float   x, y, vx, vy;
    uint8_t midi;
    uint8_t alive;
    uint8_t flash;
} club_ball_t;

typedef struct {
    /* Tombola */
    club_ball_t tomb[CLUB_TOMB_BALLS];
    float       tomb_angle;
    uint8_t     tomb_wall_flash;
    uint32_t    tomb_tick;
    /* Orbit */
    float       orb_ang[CLUB_ORBIT_RINGS];
    uint8_t     orb_active[CLUB_ORBIT_RINGS];
    int8_t      orb_dir[CLUB_ORBIT_RINGS];
    uint8_t     orb_deg[CLUB_ORBIT_RINGS];
    uint8_t     orb_flash[CLUB_ORBIT_RINGS];
    /* Turing */
    uint16_t    tur_reg;
    uint8_t     tur_last_flip;
    uint8_t     tur_last_midi;
    /* Pinball */
    club_ball_t pin[CLUB_PIN_BALLS];
    uint32_t    pin_peg_flash;
    uint8_t     pin_pocket_flash;
    uint32_t    pin_tick;
    /* Cells */
    uint8_t     cel_grid[8];
    uint8_t     cel_col;
    uint8_t     cel_beat_cnt;
    uint8_t     cel_gen;
    /* Shared visual feedback */
    uint8_t     hit_flash;
    uint8_t     last_midi;
} club_toy_state_t;

typedef struct {
    uint8_t  mode;
    uint8_t  on;
    uint8_t  tomb_sides;
    int8_t   tomb_ang_q7;      /* -127..127 representing 0..2pi */
    uint8_t  tomb_wall_flash;
    int8_t   tomb_bx[CLUB_TOMB_BALLS]; /* -100..100 */
    int8_t   tomb_by[CLUB_TOMB_BALLS];
    uint8_t  tomb_alive;       /* bitmask */
    uint8_t  orb_spokes;
    uint8_t  orb_active;       /* bitmask */
    uint8_t  orb_flash;        /* bitmask */
    uint8_t  orb_ang_u8[CLUB_ORBIT_RINGS]; /* 0..255 */
    uint16_t tur_reg;
    uint8_t  tur_len;
    uint8_t  tur_last_midi;
    uint8_t  tur_flip;
    int8_t   pin_bx[CLUB_PIN_BALLS]; /* -100..100 */
    int8_t   pin_by[CLUB_PIN_BALLS]; /* -100..100 */
    uint8_t  pin_alive;
    uint8_t  pin_pocket_flash;
    uint32_t pin_peg_flash;
    uint8_t  cel_grid[8];
    uint8_t  cel_col;
    uint8_t  cel_gen;
    uint8_t  hit_flash;
    uint8_t  last_midi;
} club_toy_vis_t;

extern const char *const CLUB_LANE_NAMES[CLUB_NLANE];
extern const char *const CLUB_KIT_NAMES[CLUB_NKIT];
extern const char *const CLUB_GROOVE_NAMES[CLUB_NGROOVE];
extern const char *const CLUB_BASS_STY_NAMES[CLUB_NBASS_STY];
extern const char *const CLUB_STAB_NAMES[CLUB_NSTAB];
extern const char *const CLUB_FILL_NAMES[CLUB_NFILL];
extern const char *const CLUB_TOY_NAMES[CLUB_NTOY];
extern const char *const CLUB_TOY_TGT_NAMES[CLUB_NTOY_TGT];
extern const char *const CLUB_TOY_QUANT_NAMES[CLUB_NTOY_QUANT];
extern const char *const CLUB_PUNCH_NAMES[CLUB_NPUNCH_FX];
extern const char *const CLUB_PROB_NAMES[CLUB_NPROB];
extern const uint8_t     CLUB_PROB_PCT[CLUB_NPROB];
extern const char *const CLUB_COND_NAMES[CLUB_NCOND];
extern const char *const CLUB_MICRO_NAMES[CLUB_NMICRO];
extern const char *const CLUB_CEL_RULE_NAMES[4];
extern const char *const CLUB_CEL_DIV_NAMES[5];
extern const club_kit_t  CLUB_KITS[CLUB_NKIT];

void club_proj_defaults(club_proj_t *p);
void club_load_prog(club_pat_t *pat, uint8_t prog_id, uint8_t *out_bpm);
void club_load_groove(club_pat_t *pat, uint8_t groove_id);
void club_euclid_pattern(uint8_t pulses, uint8_t steps, uint8_t rot, uint8_t out[CLUB_NSTEPS]);
void club_euclid_apply(club_pat_t *pat, uint8_t lane);
void club_inspire_track(club_proj_t *p, int track, uint32_t *rng);
void club_inspire_vibe(club_proj_t *p, uint32_t *rng);

void club_toy_init(club_toy_state_t *ts, uint32_t seed);
void club_toy_physics_tick(const club_proj_t *p, club_toy_state_t *ts,
                           const uint8_t *chord_notes, int n_notes,
                           uint8_t root_pc, float dt_sec, uint32_t *rng,
                           club_toy_ev_t *evs, int *n_evs);
void club_toy_clock_tick(const club_proj_t *p, club_toy_state_t *ts,
                         const uint8_t *chord_notes, int n_notes,
                         uint8_t root_pc, uint8_t step16, uint32_t *rng,
                         club_toy_ev_t *evs, int *n_evs);
void club_toy_key_action(const club_proj_t *p, club_toy_state_t *ts,
                         uint8_t key_idx, int is_black,
                         const uint8_t *chord_notes, int n_notes,
                         uint8_t root_pc, uint32_t *rng,
                         club_toy_ev_t *evs, int *n_evs);
void club_toy_snapshot(const club_proj_t *p, const club_toy_state_t *ts, club_toy_vis_t *vis);
