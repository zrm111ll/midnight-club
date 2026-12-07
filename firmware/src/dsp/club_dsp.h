/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "../app/club_seq.h"
#include "../app/club_song.h"

#define CLUB_NVOICES     10
#define CLUB_NDRUM_VOI   6
#define CLUB_NKEY_PATCH  16
#define CLUB_NBASS_PATCH 8
#define CLUB_NAMB        4

const char *club_key_patch_name(int i);
const char *club_bass_patch_name(int i);
const char *club_amb_name(int i);

enum {
    CP_BPM = 0, CP_SWING, CP_HUMANIZE, CP_PAT,
    CP_KIT, CP_KEY_PATCH, CP_TOY_PATCH, CP_BASS_PATCH,
    CP_VOL_STAB, CP_VOL_TOY, CP_VOL_BASS, CP_VOL_DRUM,
    CP_TONE_STAB, CP_TONE_TOY, CP_TONE_BASS, CP_TONE_DRUM,
    CP_MUTE_MASK, CP_STRUM_MS, CP_AUTO_FILL,
    CP_TOY_ON, CP_TOY_MODE, CP_TOY_TGT, CP_TOY_QUANT,
    CP_TOMB_SIDES, CP_TOMB_SPIN, CP_TOMB_GRAV, CP_TOMB_BOUNCE, CP_TOMB_GATE,
    CP_ORB_SPEED, CP_ORB_SPOKES, CP_ORB_SPREAD, CP_ORB_DRIFT,
    CP_TUR_LEN, CP_TUR_LOCK, CP_TUR_DENS, CP_TUR_RANGE,
    CP_PIN_DROP, CP_PIN_BIAS, CP_PIN_BUMP, CP_PIN_GRAV,
    CP_CEL_RULE, CP_CEL_DIV, CP_CEL_DENS, CP_CEL_GATE,
    CP_AMB_TYPE, CP_AMB_LEVEL, CP_CHORUS_MIX, CP_WARM,
    CP_GRIT, CP_DUCK, CP_ECHO_MIX, CP_ECHO_TIME,
    CP_REVERB_MIX, CP_DJ_FILTER,
    CP_THEME, CP_KEY_MODE, CP_OCTAVE,
    CP_KEY, CP_SCALE, CP_VOICING, CP_BASS_STY, CP_STAB_STY, CP_FILL_MACRO,
    CP_NPARAM
};

typedef struct {
    volatile uint8_t  playing;
    volatile uint8_t  recording;
    volatile uint8_t  fill_active;
    volatile uint8_t  step;          /* 0..15 current 16th step within bar */
    volatile uint8_t  bar;           /* 0..3 current bar */
    volatile uint8_t  beat_phase;    /* 0..255 quarter-note phase */
    volatile uint8_t  active_cslot;  /* 0..15 */
    volatile uint8_t  chord_root;    /* 0..11 */
    volatile uint8_t  chord_qual;    /* 0..15 */
    volatile uint8_t  chord_n;       /* 0..5 */
    volatile uint8_t  chord_notes[CLUB_MAX_CNOTES];
    volatile uint8_t  lane_step[CLUB_NLANE]; /* current polymetric step per drum lane */
    volatile uint8_t  kick_env;      /* 0..255 */
    volatile uint8_t  snare_env;     /* 0..255 */
    volatile uint8_t  chord_env;     /* 0..255 */
    volatile uint8_t  peak;          /* 0..255 */
    volatile uint8_t  nvoices;
    volatile uint8_t  punch_mask;    /* bits 0..7 */
    volatile int8_t   scope[32];
    volatile uint32_t active_pc_mask;
    volatile uint8_t  song_mode;
    volatile uint8_t  song_idx;
    volatile uint8_t  scene_idx;
    volatile uint8_t  scene_bar;
    volatile uint8_t  scene_bars;
    volatile uint8_t  song_play_mode;
    volatile uint8_t  song_trans_active;
    volatile uint8_t  song_queued_scene;
    club_toy_vis_t    toy;
} club_vis_t;

extern club_proj_t g_proj;
extern club_vis_t  g_vis;

void club_dsp_init(void);
void club_dsp_load_proj(const club_proj_t *src);
void club_dsp_render(int32_t *out_lr, uint32_t n_frames, uint32_t master_q12);

/* Thread-safe commands from UI / USB MIDI -> Audio ISR */
void club_cmd_play(int on);
void club_cmd_rec(int on);
void club_cmd_set(uint16_t param, int32_t val);
void club_cmd_load_prog(uint8_t prog_id);
void club_cmd_load_groove(uint8_t groove_id);
void club_cmd_euclid(uint8_t lane, uint8_t pulses, uint8_t len, uint8_t rot, uint8_t acc);
void club_cmd_set_drum_step(uint8_t lane, uint8_t step, uint16_t packed);
void club_cmd_set_chord_slot(uint8_t slot, uint8_t dur, uint8_t root_pc, uint8_t qual);
void club_cmd_inspire(int track);
void club_cmd_fill(int hold_on);
void club_cmd_toy_key(uint8_t key_idx, int is_black);
void club_cmd_live_chord(int on, uint8_t root_pc, uint8_t qual, uint8_t vel);
void club_cmd_live_note(uint8_t id, int on, uint8_t midi, uint8_t vel);
void club_cmd_live_drum(uint8_t lane, uint8_t vel);
void club_cmd_punch_fx(uint8_t mask, int latch_mode);
void club_cmd_midi_pkt(uint32_t pkt);
void club_cmd_panic(void);

/* Song Arranger Commands */
enum {
    SC_EDIT_PAT = 0, SC_EDIT_BARS, SC_EDIT_MUTE, SC_EDIT_TOY,
    SC_EDIT_TOYON, SC_EDIT_FILL, SC_EDIT_TRANS, SC_EDIT_BIAS,
    SC_EDIT_NSCENES, SC_EDIT_DUP, SC_EDIT_DEL
};
void club_cmd_song_mode(int on);
void club_cmd_song_select(uint8_t idx);
void club_cmd_song_jump(uint8_t scene_idx, int immediate);
void club_cmd_song_playmode(uint8_t mode);
void club_cmd_song_auto_arrange(void);
void club_cmd_song_clear(void);
void club_cmd_song_undo(void);
void club_cmd_song_redo(void);
void club_cmd_song_scene_edit(uint8_t scene_idx, uint8_t field, int32_t val);
