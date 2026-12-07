/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club Song Mode: 16 Club Scene Arranger Songs (32 Scenes each) + 8-Level Undo/Redo. */
#pragma once
#include <stdint.h>
#include "club_seq.h"

#define CLUB_NSONGS       16
#define CLUB_SONG_MAGIC   0x4D435347u /* "MCSG" */
#define CLUB_SONG_VERSION 1u
#define CLUB_MAX_SCENES   32u
#define CLUB_UNDO_DEPTH   8u

enum {
    TRANS_NONE = 0,
    TRANS_HPF_UP,
    TRANS_LPF_DOWN,
    TRANS_DUB_THROW,
    TRANS_STOP_CUT,
    CLUB_NTRANS
};

enum {
    SONG_PLAY_CHAIN = 0,
    SONG_PLAY_LOOP_SCENE,
    CLUB_NSONG_PLAYMODE
};

/* 16-byte Scene Slot (32 scenes = 512 bytes) */
typedef struct {
    uint8_t pat_idx;      /* 0..3 (A..D) */
    uint8_t bars;         /* 1..16 */
    uint8_t mute_mask;    /* bits 0..3: STAB, TOY, BASS, DRUM */
    uint8_t toy_mode;     /* 0..CLUB_NTOY-1, or 255 = keep proj */
    uint8_t toy_on;       /* 0/1 */
    uint8_t fill_exit;    /* 0/1: auto fill on last bar */
    uint8_t trans_fx;     /* TRANS_* on last 2 beats */
    int8_t  filter_bias;  /* -40..+40 DJ filter offset */
    uint8_t active;       /* 0 = end/empty, 1 = active */
    uint8_t rsv[7];
} club_scene_t;

/* Exact 2048-byte Song Slot (16 songs = 32 KB = 8 Flash Journal sectors) */
typedef struct {
    uint32_t magic;
    uint32_t crc;
    uint16_t version;
    uint8_t  n_scenes;    /* 1..CLUB_MAX_SCENES */
    uint8_t  bpm;         /* 90..148 */
    uint8_t  swing;       /* 50..75 */
    uint8_t  loop_song;   /* 1 = wrap from last scene to 0 */
    uint8_t  flags;
    uint8_t  pad0;
    char     name[12];
    uint8_t  rsv[1508];
    club_scene_t sc[CLUB_MAX_SCENES]; /* 32 * 16 = 512 bytes */
} club_song_t;

extern const char *const CLUB_TRANS_NAMES[CLUB_NTRANS];

void club_song_bank_init(void);
void club_song_clear(club_song_t *s, const club_proj_t *ref);
uint32_t club_song_crc32(const club_song_t *s);
int club_song_validate(const club_song_t *s);

club_song_t *club_song_cur(void);
club_song_t *club_song_get(int idx);
int club_song_cur_idx(void);
void club_song_select(int idx);

void club_song_push_undo(void);
int club_song_undo(void);
int club_song_redo(void);
int club_song_undo_avail(void);
int club_song_redo_avail(void);

void club_song_auto_arrange(club_song_t *s, const club_proj_t *ref, uint32_t *rng);
void club_song_init_presets(const club_proj_t *ref);
