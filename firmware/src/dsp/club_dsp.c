/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club Audio DSP + Polymetric Euclidean / P-Lock Sequencer + 5 Creative Toy Engines.
 * Compiled at -O2 (-ffp-contract=off, float-only, no double, no libm). */
#include <stdint.h>
#include "fastmath.h"

#ifdef FM_HOST
#define FM_POOL
#else
#define FM_POOL __attribute__((section(".pool")))
#endif

#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif

#define FM_SR 44100.0f
static inline float fm_flush_z(float x) { return fm_flush(x); }

#include "fm6_core.c"
#include "fm6_patch.c"
#include "club_patches.h"
#include "club_samples.h"
#include "reverb.c"
#include "../app/club_theory.c"
#include "../app/club_seq.c"
#include "../app/club_song.c"
#include "club_dsp.h"

#ifdef CLUB_NO_MIDI_OUT
static inline void club_midi_out_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)st; (void)d1; (void)d2;
}
#else
void fm_midi_out(uint32_t st, uint32_t d1, uint32_t d2);
static inline void club_midi_out_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    fm_midi_out(st, d1, d2);
}
#endif

club_proj_t g_proj;
club_vis_t  g_vis;

const char *club_key_patch_name(int i)
{
    return CLUB_KEY_PATCH_NAME[(i >= 0 && i < CLUB_NKEY_PATCH) ? i : 0];
}
const char *club_bass_patch_name(int i)
{
    return CLUB_BASS_PATCH_NAME[(i >= 0 && i < CLUB_NBASS_PATCH) ? i : 0];
}
const char *club_amb_name(int i)
{
    return CLUB_AMB_NAME[(i >= 0 && i < CLUB_NAMB) ? i : 0];
}

/* ------------------------------------------------------ command queue --- */
enum {
    CMD_PLAY = 1, CMD_REC, CMD_SET, CMD_PROG, CMD_GROOVE, CMD_EUCLID,
    CMD_DSTEP, CMD_CSLOT, CMD_INSPIRE, CMD_FILL, CMD_TOY_KEY,
    CMD_LIVE_CHORD, CMD_LIVE_NOTE, CMD_LIVE_DRUM,
    CMD_PUNCH, CMD_PANIC,
    CMD_SONG_MODE, CMD_SONG_SELECT, CMD_SONG_JUMP, CMD_SONG_PLAYMODE,
    CMD_SONG_AUTO, CMD_SONG_CLEAR, CMD_SONG_UNDO, CMD_SONG_REDO, CMD_SONG_EDIT
};
typedef struct {
    uint8_t  op;
    uint8_t  a, b, c;
    int32_t  v;
} club_cmd_t;

#define CMD_Q 64u
static club_cmd_t cmd_q[CMD_Q];
static volatile uint32_t cmd_w, cmd_r;

static void push_cmd(uint8_t op, uint8_t a, uint8_t b, uint8_t c, int32_t v)
{
    uint32_t w = cmd_w;
    if ((uint32_t)(w - cmd_r) >= CMD_Q)
        return;
    cmd_q[w & (CMD_Q - 1u)] = (club_cmd_t){op, a, b, c, v};
    RING_PUBLISH();
    cmd_w = w + 1u;
}

void club_cmd_play(int on) { push_cmd(CMD_PLAY, (uint8_t)(on != 0), 0, 0, 0); }
void club_cmd_rec(int on)  { push_cmd(CMD_REC, (uint8_t)(on != 0), 0, 0, 0); }
void club_cmd_set(uint16_t param, int32_t val)
{
    push_cmd(CMD_SET, (uint8_t)(param & 0xFFu), (uint8_t)(param >> 8), 0, val);
}
void club_cmd_load_prog(uint8_t id) { push_cmd(CMD_PROG, id, 0, 0, 0); }
void club_cmd_load_groove(uint8_t id) { push_cmd(CMD_GROOVE, id, 0, 0, 0); }
void club_cmd_euclid(uint8_t lane, uint8_t pulses, uint8_t len, uint8_t rot, uint8_t acc)
{
    int32_t packed = (int32_t)(((uint32_t)rot & 0xFFu) | (((uint32_t)acc & 0xFFu) << 8));
    push_cmd(CMD_EUCLID, lane, pulses, len, packed);
}
void club_cmd_set_drum_step(uint8_t l, uint8_t s, uint16_t pk)
{
    push_cmd(CMD_DSTEP, l, s, 0, (int32_t)pk);
}
void club_cmd_set_chord_slot(uint8_t sl, uint8_t dur, uint8_t r, uint8_t q)
{
    push_cmd(CMD_CSLOT, sl, dur, r, (int32_t)q);
}
void club_cmd_inspire(int trk) { push_cmd(CMD_INSPIRE, 0, 0, 0, (int32_t)trk); }
void club_cmd_fill(int hold_on) { push_cmd(CMD_FILL, (uint8_t)(hold_on != 0), 0, 0, 0); }
void club_cmd_toy_key(uint8_t key_idx, int is_black)
{
    push_cmd(CMD_TOY_KEY, key_idx, (uint8_t)(is_black != 0), 0, 0);
}
void club_cmd_live_chord(int on, uint8_t r, uint8_t q, uint8_t vel)
{
    push_cmd(CMD_LIVE_CHORD, (uint8_t)(on != 0), r, q, (int32_t)vel);
}
void club_cmd_live_note(uint8_t id, int on, uint8_t midi, uint8_t vel)
{
    push_cmd(CMD_LIVE_NOTE, id, (uint8_t)(on != 0), midi, (int32_t)vel);
}
void club_cmd_live_drum(uint8_t lane, uint8_t vel) { push_cmd(CMD_LIVE_DRUM, lane, vel, 0, 0); }
void club_cmd_punch_fx(uint8_t mask, int latch) { push_cmd(CMD_PUNCH, mask, (uint8_t)(latch != 0), 0, 0); }
void club_cmd_panic(void) { push_cmd(CMD_PANIC, 0, 0, 0, 0); }

void club_cmd_song_mode(int on) { push_cmd(CMD_SONG_MODE, (uint8_t)(on != 0), 0, 0, 0); }
void club_cmd_song_select(uint8_t idx) { push_cmd(CMD_SONG_SELECT, idx, 0, 0, 0); }
void club_cmd_song_jump(uint8_t sc, int imm) { push_cmd(CMD_SONG_JUMP, sc, (uint8_t)(imm != 0), 0, 0); }
void club_cmd_song_playmode(uint8_t m) { push_cmd(CMD_SONG_PLAYMODE, m, 0, 0, 0); }
void club_cmd_song_auto_arrange(void) { push_cmd(CMD_SONG_AUTO, 0, 0, 0, 0); }
void club_cmd_song_clear(void) { push_cmd(CMD_SONG_CLEAR, 0, 0, 0, 0); }
void club_cmd_song_undo(void) { push_cmd(CMD_SONG_UNDO, 0, 0, 0, 0); }
void club_cmd_song_redo(void) { push_cmd(CMD_SONG_REDO, 0, 0, 0, 0); }
void club_cmd_song_scene_edit(uint8_t sc, uint8_t field, int32_t val)
{
    push_cmd(CMD_SONG_EDIT, sc, field, 0, val);
}

void club_cmd_midi_pkt(uint32_t pkt)
{
    uint8_t st = (uint8_t)((pkt >> 8) & 0xF0u);
    uint8_t ch = (uint8_t)((pkt >> 8) & 0x0Fu);
    uint8_t d1 = (uint8_t)((pkt >> 16) & 0x7Fu);
    uint8_t d2 = (uint8_t)((pkt >> 24) & 0x7Fu);
    if (st == 0x90u && d2 > 0u) {
        if (ch == 9u)
            push_cmd(CMD_LIVE_DRUM, (uint8_t)(d1 % CLUB_NLANE), d2, 0, 0);
        else
            push_cmd(CMD_LIVE_NOTE, (uint8_t)(0x80u | d1), 1, d1, (int32_t)d2);
    } else if (st == 0x80u || (st == 0x90u && d2 == 0u)) {
        if (ch != 9u)
            push_cmd(CMD_LIVE_NOTE, (uint8_t)(0x80u | d1), 0, d1, 0);
    }
}

/* ---------------------------------------------------- IMA ADPCM helper --- */
static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
    22385, 24623, 27086, 29794, 32767
};
static const int8_t IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static inline int32_t ima_step_decode(uint8_t nib, int32_t *pred, int32_t *idx)
{
    int32_t st = IMA_STEP[*idx];
    int32_t diff = st >> 3;
    if (nib & 4u) diff += st;
    if (nib & 2u) diff += st >> 1;
    if (nib & 1u) diff += st >> 2;
    if (nib & 8u) diff = -diff;
    *pred += diff;
    if (*pred > 32767) *pred = 32767;
    if (*pred < -32768) *pred = -32768;
    *idx += IMA_IDX[nib & 7u];
    if (*idx < 0) *idx = 0;
    if (*idx > 88) *idx = 88;
    return *pred;
}

/* ----------------------------------------------------- FM6 poly engine --- */
#define CTL 32
typedef struct {
    fm6_note_t fm;
    uint8_t active;
    uint8_t part;       /* TRK_STAB (0), TRK_TOY (1), TRK_BASS (2) */
    uint8_t note_id;
    uint8_t midi;
    uint8_t held;
    uint32_t age;
    uint32_t dur_left;
    float cents;
    float pan_l, pan_r;
} club_fm_voice_t;

static club_fm_voice_t fm_v[CLUB_NVOICES];
static uint8_t part_patch_u[3][FP_SIZE + 1];
static uint8_t part_patch_id[3];
static int32_t fm_lfo_ph[3];
static float fm_lp_state[3][2];
static uint32_t voice_age_ctr;

/* ------------------------------------------------------ Drum sampler --- */
typedef struct {
    const uint8_t *data;
    uint32_t total_smp, pos;
    int32_t pred, idx;
    float frac, step;
    float s0, s1;
    float gain_l, gain_r;
    float lp_state, lp_k;
    float grit_hold;
    uint8_t grit_cnt, grit_div;
    uint8_t active, lane;
} club_drum_v_t;

static club_drum_v_t drum_v[CLUB_NDRUM_VOI];

/* ---------------------------------------------------- Ambience dual-head --- */
typedef struct {
    const uint8_t *data;
    uint32_t total_smp, pos;
    int32_t pred, idx;
    float frac, s0, s1;
} amb_head_t;

static amb_head_t amb_l, amb_r;
static uint8_t amb_cur_type;
static float amb_gain_sm;

/* ---------------------------------------------------- Master FX & Pool --- */
#define ECHO_LEN   11025u
#define RPT_LEN    8192u
#define CHORUS_LEN 1024u
static int16_t echo_l[ECHO_LEN]     FM_POOL;
static int16_t echo_r[ECHO_LEN]     FM_POOL;
static int16_t rpt_l[RPT_LEN]       FM_POOL;
static int16_t rpt_r[RPT_LEN]       FM_POOL;
static int16_t chorus_l[CHORUS_LEN] FM_POOL;
static int16_t chorus_r[CHORUS_LEN] FM_POOL;

static uint32_t echo_wi, rpt_wi, rpt_ri, rpt_span, chorus_wi;
static uint8_t  echo_half, rpt_frozen;
static float echo_lp_l, echo_lp_r;
static float echo_s0_l, echo_s0_r, echo_s1_l, echo_s1_r;
static float rpt_s0_l, rpt_s0_r, rpt_s1_l, rpt_s1_r;

static float chorus_ph;
static float duck_env;
static float dj_lp_l, dj_lp_r, dj_bp_l, dj_bp_r;
static float pfx_hpf_l, pfx_hpf_r, pfx_lpf_l, pfx_lpf_r;
static float tape_stop_spd, half_spd_phase;
static float half_last_l, half_last_r;
static uint32_t master_grit_cnt;
static float master_hold_l, master_hold_r;
static float dc_x_l, dc_y_l, dc_x_r, dc_y_r;

static uint8_t punch_held, punch_latched;
static inline uint8_t active_punch(void) { return (uint8_t)(punch_held | punch_latched); }

/* Song Arranger runtime state */
static uint8_t song_scene_idx;
static uint8_t song_scene_bar;
static int8_t  song_queued_scene = -1;
static uint8_t song_play_mode;
static uint8_t song_saved_pat;
static uint8_t song_saved_mute;
static uint8_t song_saved_toy_mode;
static uint8_t song_saved_toy_on;
static int16_t trans_dj_override = -1;
static uint8_t trans_dub_throw;
static uint8_t trans_stop_cut;
static uint8_t trans_active_kind;

/* ------------------------------------------------ Sequencer & Toy state --- */
#define SUB_FRAMES 64u
#define MAX_PEND   32u
#define MAX_QTOY   12u

typedef struct {
    uint8_t  active;
    uint8_t  is_perc;
    uint8_t  delay_sub;  /* 64-sample sub-blocks until fire */
    uint8_t  part;       /* TRK_* or drum lane */
    uint8_t  id;
    uint8_t  midi;
    int8_t   pitch_semi; /* for perc pitch offset */
    uint8_t  vel;
    uint8_t  pan;
    uint16_t dur_smp;
} pending_ev_t;

static pending_ev_t pend_q[MAX_PEND];
static club_toy_ev_t qtoy_buf[MAX_QTOY];
static uint8_t qtoy_n;

static uint32_t seq_rng = 0x9E3779B9u;
static float seq_phase;
static uint8_t seq_step;
static uint8_t seq_bar;
static uint16_t seq_loop_cnt;
static uint8_t lane_step[CLUB_NLANE];
static uint8_t lane_prev_fired[CLUB_NLANE];
static uint8_t live_fill_held;

static uint8_t seq_chord_notes[CLUB_MAX_CNOTES];
static uint8_t seq_chord_n;
static uint8_t seq_chord_root;
static uint8_t seq_chord_qual;
static int     seq_last_center = 62;

static club_toy_state_t toy_st;
static float toy_phys_acc;

static uint8_t live_chord_held;
static uint8_t live_chord_notes[CLUB_MAX_CNOTES];
static uint8_t live_chord_n;
static uint8_t live_chord_root;
static uint8_t live_chord_qual;
static float   vis_kick_f, vis_snare_f, vis_chord_f, vis_peak_f;
static uint8_t scope_decim;

static uint32_t dsp_rand(void)
{
    seq_rng ^= seq_rng << 13;
    seq_rng ^= seq_rng >> 17;
    seq_rng ^= seq_rng << 5;
    return seq_rng;
}

static void sync_part_patches(void)
{
    uint8_t kp = g_proj.key_patch < CLUB_NKEY_PATCH ? g_proj.key_patch : 0u;
    uint8_t tp = g_proj.toy_patch < CLUB_NKEY_PATCH ? g_proj.toy_patch : 0u;
    uint8_t bp = g_proj.bass_patch < CLUB_NBASS_PATCH ? g_proj.bass_patch : 0u;
    if (part_patch_id[TRK_STAB] != kp) {
        part_patch_id[TRK_STAB] = kp;
        fm6_unpack(CLUB_KEY_PATCH[kp], part_patch_u[TRK_STAB]);
    }
    if (part_patch_id[TRK_TOY] != tp) {
        part_patch_id[TRK_TOY] = tp;
        fm6_unpack(CLUB_KEY_PATCH[tp], part_patch_u[TRK_TOY]);
    }
    if (part_patch_id[TRK_BASS] != bp) {
        part_patch_id[TRK_BASS] = bp;
        fm6_unpack(CLUB_BASS_PATCH[bp], part_patch_u[TRK_BASS]);
    }
}

static void trigger_fm_note(uint8_t part, uint8_t id, uint8_t midi, uint8_t vel, uint8_t pan, uint32_t dur_smp)
{
    int i, slot = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    const uint8_t *p = part_patch_u[part < 3u ? part : 0u];
    int trnsp;

    if (vel == 0u) return;
    if (part < 3u && (g_proj.track_mute & (1u << part))) return;
    if (part == TRK_BASS && (active_punch() & (1u << 6))) return; /* NO-K punch kills bass too! */

    if (part == TRK_BASS) {
        for (i = 0; i < CLUB_NVOICES; i++) {
            if (fm_v[i].active && fm_v[i].part == TRK_BASS) { slot = i; break; }
        }
    }
    if (slot < 0) {
        for (i = 0; i < CLUB_NVOICES; i++) {
            if (fm_v[i].active && fm_v[i].part == part && fm_v[i].note_id == id) { slot = i; break; }
        }
    }
    if (slot < 0) {
        for (i = 0; i < CLUB_NVOICES; i++) {
            if (!fm_v[i].active) { slot = i; break; }
        }
    }
    if (slot < 0) {
        for (i = 0; i < CLUB_NVOICES; i++) {
            if (!fm_v[i].held && fm_v[i].age < oldest) { oldest = fm_v[i].age; slot = i; }
        }
        if (slot < 0) {
            for (i = 0; i < CLUB_NVOICES; i++) {
                if (fm_v[i].age < oldest) { oldest = fm_v[i].age; slot = i; }
            }
        }
    }
    if (slot < 0) slot = 0;

    {
        int fresh = !fm_v[slot].active;
        float pf = ((float)pan - 64.0f) * (1.0f / 64.0f);
        if (pf < -1.0f) pf = -1.0f;
        if (pf >  1.0f) pf =  1.0f;
        trnsp = (int)p[FP_TRNSP] - 24;
        fm_v[slot].active = 1;
        fm_v[slot].part = part;
        fm_v[slot].note_id = id;
        fm_v[slot].midi = midi;
        fm_v[slot].held = 1;
        fm_v[slot].age = ++voice_age_ctr;
        fm_v[slot].dur_left = dur_smp;
        fm_v[slot].cents = (float)midi * 100.0f;
        fm_v[slot].pan_l = 0.707f * (1.0f - pf * 0.45f);
        fm_v[slot].pan_r = 0.707f * (1.0f + pf * 0.45f);
        fm6_note_init(&fm_v[slot].fm, p, (int32_t)midi + trnsp, (int32_t)vel, fresh);
        if (part == TRK_STAB)
            vis_chord_f = 1.0f;
    }
}

static void release_fm_part(uint8_t part)
{
    int i;
    for (i = 0; i < CLUB_NVOICES; i++) {
        if (fm_v[i].active && fm_v[i].part == part && fm_v[i].held) {
            fm6_note_key(&fm_v[i].fm, part_patch_u[part < 3u ? part : 0u], 0);
            fm_v[i].held = 0;
        }
    }
}

static void release_fm_id(uint8_t part, uint8_t id)
{
    int i;
    for (i = 0; i < CLUB_NVOICES; i++) {
        if (fm_v[i].active && fm_v[i].part == part && fm_v[i].note_id == id && fm_v[i].held) {
            fm6_note_key(&fm_v[i].fm, part_patch_u[part < 3u ? part : 0u], 0);
            fm_v[i].held = 0;
        }
    }
}

static void trigger_drum(uint8_t lane, uint8_t vel, int8_t step_pitch)
{
    const club_kit_t *kit = &CLUB_KITS[g_proj.drum_kit < CLUB_NKIT ? g_proj.drum_kit : 0u];
    uint8_t smp_idx;
    const club_smp_t *smp;
    int slot = -1, i;
    float g, pan_f, rate_semi, tone_hz;

    if (lane >= CLUB_NLANE || vel == 0u) return;
    if (g_proj.track_mute & (1u << TRK_DRUM)) return;
    if ((active_punch() & (1u << 6)) && lane == 0u) return; /* NO-K punch kills kick! */

    smp_idx = kit->smp[lane];
    if (smp_idx >= CLUB_NDRUM_SMP) smp_idx = 0;
    smp = &CLUB_DRUM_SMP[smp_idx];

    for (i = 0; i < CLUB_NDRUM_VOI; i++) {
        if (drum_v[i].active && drum_v[i].lane == lane) { slot = i; break; }
    }
    if (slot < 0) {
        for (i = 0; i < CLUB_NDRUM_VOI; i++) {
            if (!drum_v[i].active) { slot = i; break; }
        }
    }
    if (slot < 0) slot = (int)(lane % CLUB_NDRUM_VOI);

    rate_semi = (float)kit->pitch[lane] + (float)step_pitch;
    {
        uint32_t total_g = (uint32_t)kit->grit + (uint32_t)g_proj.grit / 2u;
        drum_v[slot].grit_div = (uint8_t)(1u + total_g / 30u);
    }
    drum_v[slot].grit_cnt = 0;
    drum_v[slot].grit_hold = 0.0f;

    drum_v[slot].data = smp->data;
    drum_v[slot].total_smp = smp->samples;
    drum_v[slot].pos = 0;
    drum_v[slot].pred = 0;
    drum_v[slot].idx = 0;
    drum_v[slot].frac = 1.0f;
    drum_v[slot].s0 = 0.0f;
    drum_v[slot].s1 = 0.0f;
    drum_v[slot].step = ((float)CLUB_SMP_RATE / FM_SR) * fm_exp2f(rate_semi * (1.0f / 12.0f));
    drum_v[slot].active = 1;
    drum_v[slot].lane = lane;

    g = ((float)vel * (1.0f / 127.0f)) * ((float)g_proj.track_vol[TRK_DRUM] * 0.01f) * 0.96f;
    {
        static const int8_t LANE_PAN[CLUB_NLANE] = {0, -4, 18, -22, 26, 8, -28, 16};
        pan_f = (float)LANE_PAN[lane] * 0.015f;
    }
    drum_v[slot].gain_l = g * (1.0f - pan_f);
    drum_v[slot].gain_r = g * (1.0f + pan_f);

    tone_hz = 1600.0f + ((float)kit->tone * 0.01f) * ((float)g_proj.track_tone[TRK_DRUM] * 0.01f) * 14000.0f;
    drum_v[slot].lp_k = 1.0f - fm_expf(-FM_TWO_PI * tone_hz / FM_SR);
    drum_v[slot].lp_state = 0.0f;

    if (lane == 0u) {
        duck_env = 1.0f;
        vis_kick_f = 1.0f;
    } else if (lane == 1u || lane == 5u) {
        vis_snare_f = 1.0f;
    }
}

static void queue_ev(uint8_t delay_sub, uint8_t is_perc, uint8_t part, uint8_t id,
                     uint8_t midi, int8_t pitch_semi, uint8_t vel, uint8_t pan, uint32_t dur_smp)
{
    int i;
    if (delay_sub == 0u) {
        if (is_perc) trigger_drum(part, vel, pitch_semi);
        else trigger_fm_note(part, id, midi, vel, pan, dur_smp);
        return;
    }
    for (i = 0; i < (int)MAX_PEND; i++) {
        if (!pend_q[i].active) {
            pend_q[i].active = 1;
            pend_q[i].is_perc = is_perc;
            pend_q[i].delay_sub = delay_sub;
            pend_q[i].part = part;
            pend_q[i].id = id;
            pend_q[i].midi = midi;
            pend_q[i].pitch_semi = pitch_semi;
            pend_q[i].vel = vel;
            pend_q[i].pan = pan;
            pend_q[i].dur_smp = (uint16_t)(dur_smp > 65535u ? 65535u : dur_smp);
            return;
        }
    }
}

static void amb_reset_head(amb_head_t *h, uint8_t type, uint32_t block_offset)
{
    const club_smp_t *s = &CLUB_AMB[type < CLUB_NAMB ? type : 0u];
    uint32_t nblk = s->samples / CLUB_ADPCM_BLOCK;
    uint32_t blk = nblk ? (block_offset % nblk) : 0u;
    h->data = s->data;
    h->total_smp = s->samples;
    h->pos = blk * CLUB_ADPCM_BLOCK;
    h->pred = 0;
    h->idx = 0;
    h->frac = 1.0f;
    h->s0 = h->s1 = 0.0f;
}

static inline float amb_head_sample(amb_head_t *h, float step)
{
    h->frac += step;
    while (h->frac >= 1.0f) {
        uint32_t blk, boff, hdr_off;
        h->frac -= 1.0f;
        h->s0 = h->s1;
        if (h->pos >= h->total_smp) h->pos = 0;
        blk = h->pos / CLUB_ADPCM_BLOCK;
        boff = h->pos % CLUB_ADPCM_BLOCK;
        hdr_off = blk * (4u + CLUB_ADPCM_BLOCK / 2u);
        if (boff == 0u) {
            int16_t p = (int16_t)((uint16_t)h->data[hdr_off] | ((uint16_t)h->data[hdr_off + 1u] << 8));
            h->pred = p;
            h->idx = h->data[hdr_off + 2u];
            if (h->idx > 88) h->idx = 88;
            h->s1 = (float)h->pred * (1.0f / 32768.0f);
        } else {
            uint8_t byte = h->data[hdr_off + 4u + (boff >> 1)];
            uint8_t nib = (boff & 1u) ? (byte >> 4) : (byte & 0xFu);
            h->s1 = (float)ima_step_decode(nib, &h->pred, &h->idx) * (1.0f / 32768.0f);
        }
        h->pos++;
    }
    return h->s0 + (h->s1 - h->s0) * h->frac;
}

/* ----------------------------------------------------- Sequencer steps --- */
static void update_chord_context(uint8_t slot_idx)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    const club_chord_slot_t *cs = &pt->chords[slot_idx & 15u];
    if (cs->dur_beats > 0u) {
        uint8_t notes[CLUB_MAX_CNOTES];
        int n = club_voice_chord(cs->root_pc, cs->qual, pt->voicing, seq_last_center, notes), i;
        int sum = 0;
        seq_chord_root = cs->root_pc % 12u;
        seq_chord_qual = cs->qual;
        seq_chord_n = (uint8_t)n;
        for (i = 0; i < n; i++) {
            seq_chord_notes[i] = notes[i];
            sum += notes[i];
        }
        if (n > 0) seq_last_center = sum / n;
    }
}

static void fire_chord_stab(uint8_t step, uint8_t bar, uint8_t fill_on)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    float s16 = (60.0f / (float)g_proj.bpm / 4.0f) * FM_SR;
    uint32_t dur_smp = 0;
    uint8_t vel = 0;
    int i, trig = 0;

    if (live_chord_held || seq_chord_n == 0u) return;

    switch (pt->stab_style) {
    case 0: /* OFFBEAT: classic Deep House "&" hits */
        if (step == 2 || step == 10) { trig = 1; vel = 94; dur_smp = (uint32_t)(s16 * 1.4f); }
        break;
    case 1: /* 2-STEP: syncopated UKG stabs */
        if (step == 0 || step == 6 || (step == 14 && (bar & 1))) {
            trig = 1; vel = (step == 0) ? 100 : 84; dur_smp = (uint32_t)(s16 * 1.2f);
        }
        break;
    case 2: /* DEEP STB: warm beat-1 chord + ghost push */
        if (step == 0) { trig = 1; vel = 96; dur_smp = (uint32_t)(s16 * 5.0f); }
        else if (step == 11) { trig = 1; vel = 76; dur_smp = (uint32_t)(s16 * 1.3f); }
        break;
    case 3: /* DUB ECHO: sparse beat-1 shot feeding delay */
        if (step == 0 && (bar & 1) == 0) { trig = 1; vel = 104; dur_smp = (uint32_t)(s16 * 1.3f); }
        break;
    case 4: /* GARAGE: bouncy M1 stabs */
        if (step == 0 || step == 3 || step == 10 || step == 14) {
            trig = 1; vel = (step == 0) ? 98 : 82; dur_smp = (uint32_t)(s16 * 1.1f);
        }
        break;
    case 5: /* SYNCOP */
        if (step == 2 || step == 7 || step == 12) { trig = 1; vel = 88; dur_smp = (uint32_t)(s16 * 1.4f); }
        break;
    case 6: /* PUMP 1/8 */
        if ((step & 1u) == 0u) { trig = 1; vel = (step & 3u) == 0u ? 88 : 68; dur_smp = (uint32_t)(s16 * 1.2f); }
        break;
    case 7: /* PAD HOLD */
        if ((step & 3u) == 0u && pt->chords[(bar * 4u + (step >> 2)) & 15u].dur_beats > 0u) {
            trig = 1; vel = 90; dur_smp = (uint32_t)(s16 * 15.0f);
        }
        break;
    default: break;
    }

    if (fill_on && step >= 12) {
        /* Snappy fill accent stab on bar turnaround */
        if (step == 14) { trig = 1; vel = 96; dur_smp = (uint32_t)(s16 * 1.0f); }
    }

    if (trig) {
        uint32_t strum_ticks = (uint32_t)g_proj.strum_ms * 44u / SUB_FRAMES;
        release_fm_part(TRK_STAB);
        for (i = 0; i < (int)seq_chord_n; i++) {
            uint8_t pan = (uint8_t)(44 + i * 9);
            queue_ev((uint8_t)(i * (int)strum_ticks), 0, TRK_STAB, (uint8_t)(10 + i),
                     seq_chord_notes[i], 0, vel, pan, dur_smp);
        }
    }
}

static void fire_bass_step(uint8_t step, uint8_t bar)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    uint8_t root = (uint8_t)(36u + (seq_chord_root % 12u));
    uint8_t midi = 0, vel = 0;
    uint32_t dur = 0;
    float s16 = (60.0f / (float)g_proj.bpm / 4.0f) * FM_SR;

    if (root < 36u) root += 12u;
    if (root > 48u) root -= 12u;

    if (pt->bass_custom[step] > 0) {
        midi = (uint8_t)pt->bass_custom[step];
        vel = 104;
        dur = (uint32_t)(s16 * 1.8f);
    } else if (pt->bass_custom[step] == 0) {
        switch (pt->bass_style) {
        case 0: /* 2-STEP: classic bouncing UKG bassline */
            if (step == 0 || step == 6 || step == 10) { midi = root; vel = 110; dur = (uint32_t)(s16 * 1.7f); }
            else if (step == 3 || step == 14) { midi = (uint8_t)(root + 12); vel = 88; dur = (uint32_t)(s16 * 1.2f); }
            break;
        case 1: /* DEEP SUB */
            if (step == 0 || step == 10) { midi = root; vel = 108; dur = (uint32_t)(s16 * 3.8f); }
            else if (step == 7 && (bar & 1)) { midi = (uint8_t)(root + 7); vel = 84; dur = (uint32_t)(s16 * 1.4f); }
            break;
        case 2: /* M1 BNCE (organ bass bounce!) */
            if (step == 0 || step == 3 || step == 6 || step == 10 || step == 12) {
                midi = (step == 12) ? club_quantize_midi(pt->key, pt->scale, (int)root + 7) : root;
                vel = (step == 0) ? 108 : 92;
                dur = (uint32_t)(s16 * 1.3f);
            }
            break;
        case 3: /* OFFBEAT */
            if ((step & 3u) == 2u) { midi = root; vel = 104; dur = (uint32_t)(s16 * 1.5f); }
            break;
        case 4: /* UKG SKIP */
            if (step == 0 || step == 5 || step == 10 || step == 13) {
                midi = (step == 13) ? (uint8_t)(root + 12) : root;
                vel = 104;
                dur = (uint32_t)(s16 * 1.4f);
            }
            break;
        case 5: /* REESE DR */
            if (step == 0) { midi = root; vel = 104; dur = (uint32_t)(s16 * 14.5f); }
            break;
        case 6: /* GARAGE R */
            if (step == 0 || step == 4 || step == 7 || step == 10 || step == 14) {
                static const int8_t OFF[5] = {0, 0, 7, 10, 12};
                int idx = (step == 0) ? 0 : (step == 4) ? 1 : (step == 7) ? 2 : (step == 10) ? 3 : 4;
                midi = club_quantize_midi(pt->key, pt->scale, (int)root + OFF[idx]);
                vel = 98;
                dur = (uint32_t)(s16 * 1.4f);
            }
            break;
        case 7: /* EUCLID: follows kick lane E(5,16) style */
            if (step == 0 || step == 3 || step == 6 || step == 10 || step == 13) {
                midi = (step == 6 || step == 13) ? club_quantize_midi(pt->key, pt->scale, (int)root + 7) : root;
                vel = 102;
                dur = (uint32_t)(s16 * 1.5f);
            }
            break;
        }
    }
    if (midi > 0u)
        trigger_fm_note(TRK_BASS, 1, midi, vel, g_proj.track_pan[TRK_BASS], dur);
}

static void dispatch_drum_step(uint8_t lane, uint16_t pk, float s16_smp)
{
    uint8_t v = DSTEP2_VEL(pk);
    uint8_t pr_idx = DSTEP2_PROB(pk);
    uint8_t cond = DSTEP2_COND(pk);
    uint8_t rat = DSTEP2_RAT(pk);
    uint8_t mic = DSTEP2_MICRO(pk);
    uint8_t pch_raw = DSTEP2_PITCH(pk);
    int8_t pitch_semi = (int8_t)((int)pch_raw - (int)DSTEP_PITCH_NEUTRAL);
    uint8_t fill_on = g_vis.fill_active;
    uint8_t pr_pct = CLUB_PROB_PCT[pr_idx < CLUB_NPROB ? pr_idx : 0u];
    static const uint8_t VEL_T[4] = {0, 58, 96, 124};
    int hum, v_out;
    uint8_t base_sub = 0;

    if (v == 0u) {
        lane_prev_fired[lane] = 0;
        return;
    }

    /* Evaluate Elektron-style Trig Condition */
    switch (cond) {
    case COND_FILL:     if (!fill_on) { lane_prev_fired[lane] = 0; return; } break;
    case COND_NOT_FILL: if (fill_on)  { lane_prev_fired[lane] = 0; return; } break;
    case COND_1_2:      if ((seq_loop_cnt & 1u) != 0u) { lane_prev_fired[lane] = 0; return; } break;
    case COND_2_2:      if ((seq_loop_cnt & 1u) != 1u) { lane_prev_fired[lane] = 0; return; } break;
    case COND_1_4:      if ((seq_loop_cnt & 3u) != 0u) { lane_prev_fired[lane] = 0; return; } break;
    case COND_4_4:      if ((seq_loop_cnt & 3u) != 3u) { lane_prev_fired[lane] = 0; return; } break;
    case COND_PRE:      if (!lane_prev_fired[lane]) { lane_prev_fired[lane] = 0; return; } break;
    default: break;
    }

    /* Evaluate Probability */
    if (pr_pct < 100u && (dsp_rand() % 100u) >= pr_pct) {
        lane_prev_fired[lane] = 0;
        return;
    }

    lane_prev_fired[lane] = 1;
    hum = (int)(dsp_rand() % 13u) - 6;
    v_out = (int)VEL_T[v] + (hum * (int)g_proj.humanize) / 100;
    if (v_out < 24) v_out = 24;
    if (v_out > 127) v_out = 127;

    /* Micro-timing delay in 64-sample ticks */
    if (mic == 1u) base_sub = 4u;
    else if (mic == 2u) base_sub = 9u;
    else if (mic == 3u) base_sub = 0u; /* immediate push */
    else if (mic == 4u) base_sub = 0u;

    /* Schedule 1x..4x sample-accurate ratchet! */
    {
        uint8_t n_rat = (uint8_t)(rat + 1u);
        uint8_t sub_span = (uint8_t)(s16_smp / (float)SUB_FRAMES);
        uint8_t r;
        if (sub_span < 4u) sub_span = 4u;
        for (r = 0; r < n_rat; r++) {
            uint8_t dsub = (uint8_t)(base_sub + (r * sub_span) / n_rat);
            uint8_t rv = (r == 0u) ? (uint8_t)v_out : (uint8_t)(v_out * (4u - r) / 5u + 20u);
            queue_ev(dsub, 1, lane, 0, 0, pitch_semi, rv, 64, 0);
        }
    }
}

static void fire_fill_macro(uint8_t step, float s16_smp)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    uint8_t sub_span = (uint8_t)(s16_smp / (float)SUB_FRAMES);
    if (sub_span < 4u) sub_span = 4u;

    switch (pt->fill_macro) {
    case 0: /* SNR ROLL: rising 16th/32nd snare roll */
        if (step >= 8) {
            uint8_t v = (uint8_t)(58 + (step - 8) * 9);
            trigger_drum(1, v, (int8_t)((step - 12) / 2));
            if (step >= 12) queue_ev((uint8_t)(sub_span / 2u), 1, 1, 0, 0, 1, (uint8_t)(v - 12), 64, 0);
        }
        break;
    case 1: /* 2STP SKP: skippy rim + clap + vocal chop turnaround */
        if (step == 10 || step == 13 || step == 15) trigger_drum(2, 108, 1);
        if (step == 12 || step == 14) trigger_drum(7, 110, 0);
        break;
    case 2: /* TOM RUN: descending conga/tom run */
        if (step >= 10) {
            static const int8_t TOM_P[6] = {3, 2, 1, 0, -1, -2};
            trigger_drum(6, 112, TOM_P[step - 10]);
        }
        break;
    case 3: /* HAT BLD: blazing 32nd open/closed hat lift */
        if (step >= 8) {
            trigger_drum((step & 1u) ? 4 : 3, 104, 0);
            queue_ev((uint8_t)(sub_span / 2u), 1, 3, 0, 0, 1, 82, 64, 0);
        }
        break;
    case 4: /* BRKDOWN: clap + dub chop wash */
        if ((step & 3u) == 0u) trigger_drum(5, 116, 0);
        if (step == 14) trigger_drum(7, 118, 2);
        break;
    case 5: /* CHAOS */
        if (step >= 8) {
            uint8_t lane = (uint8_t)((dsp_rand() % 6u) + 1u);
            trigger_drum(lane, 104, (int8_t)((int)(dsp_rand() % 5u) - 2));
        }
        break;
    }
}

static void dispatch_toy_events(const club_toy_ev_t *evs, int n_evs, float s16_smp)
{
    int i;
    for (i = 0; i < n_evs; i++) {
        const club_toy_ev_t *e = &evs[i];
        if (!e->active) continue;
        if (g_proj.toy_quant == TOY_Q_FREE) {
            if (e->is_perc) {
                trigger_drum(e->target, e->vel, 0);
            } else {
                uint32_t dur = (uint32_t)(s16_smp * ((float)e->gate_pct * 0.025f));
                if (dur < 1200u) dur = 1200u;
                trigger_fm_note(e->target, (uint8_t)(70u + (e->midi & 7u)), e->midi, e->vel, e->pan, dur);
            }
        } else {
            if (qtoy_n < MAX_QTOY)
                qtoy_buf[qtoy_n++] = *e;
        }
    }
}

static void flush_quantized_toy(float s16_smp)
{
    int i;
    for (i = 0; i < (int)qtoy_n; i++) {
        const club_toy_ev_t *e = &qtoy_buf[i];
        if (e->is_perc) {
            trigger_drum(e->target, e->vel, 0);
        } else {
            uint32_t dur = (uint32_t)(s16_smp * ((float)e->gate_pct * 0.025f));
            if (dur < 1200u) dur = 1200u;
            trigger_fm_note(e->target, (uint8_t)(70u + (e->midi & 7u)), e->midi, e->vel, e->pan, dur);
        }
    }
    qtoy_n = 0;
}

static void sync_song_vis(void)
{
    const club_song_t *s = club_song_cur();
    uint8_t si = (song_scene_idx < s->n_scenes) ? song_scene_idx : 0u;
    g_vis.song_idx = (uint8_t)club_song_cur_idx();
    g_vis.scene_idx = si;
    g_vis.scene_bar = song_scene_bar;
    g_vis.scene_bars = s->sc[si].bars;
    g_vis.song_play_mode = song_play_mode;
    g_vis.song_trans_active = trans_active_kind;
    g_vis.song_queued_scene = (song_queued_scene >= 0) ? (uint8_t)song_queued_scene : 255u;
}

static void apply_song_scene(void)
{
    const club_song_t *s = club_song_cur();
    if (song_scene_idx >= s->n_scenes) song_scene_idx = 0u;
    {
        const club_scene_t *sc = &s->sc[song_scene_idx];
        g_proj.pat_idx = sc->pat_idx & 3u;
        g_proj.track_mute = sc->mute_mask & 0x0Fu;
        if (sc->toy_mode < CLUB_NTOY)
            g_proj.toy_mode = sc->toy_mode;
        g_proj.toy_on = sc->toy_on ? 1u : 0u;
    }
    trans_dj_override = -1;
    trans_dub_throw = 0;
    trans_stop_cut = 0;
    trans_active_kind = TRANS_NONE;
    sync_song_vis();
}

static void fire_step_16th(uint8_t step, uint8_t bar, int advance_lanes)
{
    const club_pat_t *pt;
    float s16_smp = (60.0f / (float)g_proj.bpm / 4.0f) * FM_SR;
    uint8_t slot_idx = (uint8_t)(bar * 4u + (step >> 2));
    uint8_t fill_on = (uint8_t)(live_fill_held || (g_proj.auto_fill && bar == 3u && step >= 8u));
    int l;

    if (g_vis.song_mode) {
        const club_song_t *s = club_song_cur();
        if (step == 0u && advance_lanes) {
            if (song_queued_scene >= 0 && (uint8_t)song_queued_scene < s->n_scenes) {
                song_scene_idx = (uint8_t)song_queued_scene;
                song_queued_scene = -1;
                song_scene_bar = 0u;
                apply_song_scene();
            } else {
                song_scene_bar++;
                if (song_scene_bar >= s->sc[song_scene_idx].bars) {
                    song_scene_bar = 0u;
                    if (song_play_mode == SONG_PLAY_CHAIN) {
                        uint8_t next = (uint8_t)(song_scene_idx + 1u);
                        if (next >= s->n_scenes) next = s->loop_song ? 0u : (uint8_t)(s->n_scenes - 1u);
                        song_scene_idx = next;
                        apply_song_scene();
                    }
                }
            }
        }
        {
            const club_scene_t *sc = &s->sc[song_scene_idx < s->n_scenes ? song_scene_idx : 0u];
            int is_last_bar = ((uint8_t)(song_scene_bar + 1u) >= sc->bars);
            if (is_last_bar && sc->fill_exit && step >= 8u)
                fill_on = 1u;
            trans_dj_override = -1;
            trans_dub_throw = 0;
            trans_stop_cut = 0;
            trans_active_kind = TRANS_NONE;
            if (is_last_bar && sc->trans_fx != TRANS_NONE && step >= 8u) {
                trans_active_kind = sc->trans_fx;
                if (sc->trans_fx == TRANS_HPF_UP)
                    trans_dj_override = (int16_t)(55 + (int)(step - 8u) * 5);
                else if (sc->trans_fx == TRANS_LPF_DOWN)
                    trans_dj_override = (int16_t)(45 - (int)(step - 8u) * 5);
                else if (sc->trans_fx == TRANS_DUB_THROW)
                    trans_dub_throw = 1u;
                else if (sc->trans_fx == TRANS_STOP_CUT && step >= 14u)
                    trans_stop_cut = 1u;
            } else if (sc->filter_bias != 0) {
                int fb = (int)g_proj.dj_filter + (int)sc->filter_bias;
                if (fb < 0) fb = 0;
                if (fb > 100) fb = 100;
                trans_dj_override = (int16_t)fb;
            }
        }
        sync_song_vis();
    } else {
        trans_dj_override = -1;
        trans_dub_throw = 0;
        trans_stop_cut = 0;
        trans_active_kind = TRANS_NONE;
    }

    pt = &g_proj.pat[g_proj.pat_idx & 3u];
    g_vis.fill_active = fill_on;

    /* 1. Update harmonic chord slot on quarter beats */
    if ((step & 3u) == 0u) {
        update_chord_context(slot_idx);
        g_vis.active_cslot = slot_idx;
    }

    /* 2. Rhythmic Club Chord Stabs */
    fire_chord_stab(step, bar, fill_on);

    /* 3. Club Bassline */
    fire_bass_step(step, bar);

    /* 4. Polymetric Euclidean / P-Lock Drums */
    for (l = 0; l < CLUB_NLANE; l++) {
        uint8_t len = pt->euclid_len[l];
        uint8_t ls;
        if (len < 1u) len = 1u;
        if (len > CLUB_NSTEPS) len = CLUB_NSTEPS;
        if (advance_lanes)
            lane_step[l] = (uint8_t)((lane_step[l] + 1u) % len);
        ls = lane_step[l] % len;
        g_vis.lane_step[l] = ls;
        dispatch_drum_step((uint8_t)l, pt->drums[l][ls], s16_smp);
    }

    /* 5. Active Fill Macro injection */
    if (fill_on)
        fire_fill_macro(step, s16_smp);

    /* 6. Flush quantized Toy events & step clock-driven Toys (Turing / Cells) */
    if (g_proj.toy_quant != TOY_Q_FREE && qtoy_n > 0u)
        flush_quantized_toy(s16_smp);

    if (g_proj.toy_on && (g_proj.toy_mode == TOY_TURING || g_proj.toy_mode == TOY_CELLS)) {
        club_toy_ev_t evs[CLUB_TOY_MAX_EV];
        int ne = 0;
        const uint8_t *cn = live_chord_held ? live_chord_notes : seq_chord_notes;
        int cn_n = live_chord_held ? (int)live_chord_n : (int)seq_chord_n;
        uint8_t root = live_chord_held ? live_chord_root : seq_chord_root;
        club_toy_clock_tick(&g_proj, &toy_st, cn, cn_n, root, step, &seq_rng, evs, &ne);
        if (ne > 0) {
            /* Clock toys fire immediately on this 16th grid */
            int k;
            for (k = 0; k < ne; k++) {
                if (evs[k].is_perc) trigger_drum(evs[k].target, evs[k].vel, 0);
                else {
                    uint32_t dur = (uint32_t)(s16_smp * ((float)evs[k].gate_pct * 0.025f));
                    trigger_fm_note(evs[k].target, (uint8_t)(70u + (evs[k].midi & 7u)),
                                    evs[k].midi, evs[k].vel, evs[k].pan, dur);
                }
            }
        }
    }

    g_vis.step = step;
    g_vis.bar = bar;
}

static void drain_commands(void)
{
    while (cmd_r != cmd_w) {
        club_cmd_t c = cmd_q[cmd_r & (CMD_Q - 1u)];
        cmd_r++;
        switch (c.op) {
        case CMD_PLAY:
            g_vis.playing = c.a;
            if (!c.a) {
                release_fm_part(TRK_STAB);
                release_fm_part(TRK_TOY);
                release_fm_part(TRK_BASS);
            } else {
                int l;
                seq_phase = 0.0f;
                seq_step = 0;
                seq_bar = 0;
                seq_loop_cnt = 0;
                qtoy_n = 0;
                for (l = 0; l < CLUB_NLANE; l++) {
                    lane_step[l] = 0;
                    lane_prev_fired[l] = 0;
                }
                if (g_vis.song_mode) {
                    song_scene_idx = 0;
                    song_scene_bar = 0;
                    song_queued_scene = -1;
                    apply_song_scene();
                }
                fire_step_16th(0, 0, 0);
            }
            break;
        case CMD_REC:
            g_vis.recording = c.a;
            break;
        case CMD_SET: {
            uint16_t p = (uint16_t)(c.a | ((uint16_t)c.b << 8));
            int32_t v = c.v;
            club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            switch (p) {
            case CP_BPM:         g_proj.bpm = (uint8_t)(v < 90 ? 90 : v > 148 ? 148 : v); break;
            case CP_SWING:       g_proj.swing = (uint8_t)(v < 50 ? 50 : v > 75 ? 75 : v); break;
            case CP_HUMANIZE:    g_proj.humanize = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_PAT:         g_proj.pat_idx = (uint8_t)(v & 3); break;
            case CP_KIT:         g_proj.drum_kit = (uint8_t)(v < 0 ? 0 : v >= CLUB_NKIT ? CLUB_NKIT - 1 : v); break;
            case CP_KEY_PATCH:   g_proj.key_patch = (uint8_t)(v < 0 ? 0 : v >= CLUB_NKEY_PATCH ? CLUB_NKEY_PATCH - 1 : v); break;
            case CP_TOY_PATCH:   g_proj.toy_patch = (uint8_t)(v < 0 ? 0 : v >= CLUB_NKEY_PATCH ? CLUB_NKEY_PATCH - 1 : v); break;
            case CP_BASS_PATCH:  g_proj.bass_patch = (uint8_t)(v < 0 ? 0 : v >= CLUB_NBASS_PATCH ? CLUB_NBASS_PATCH - 1 : v); break;
            case CP_VOL_STAB:    g_proj.track_vol[0] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_VOL_TOY:     g_proj.track_vol[1] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_VOL_BASS:    g_proj.track_vol[2] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_VOL_DRUM:    g_proj.track_vol[3] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TONE_STAB:   g_proj.track_tone[0] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TONE_TOY:    g_proj.track_tone[1] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TONE_BASS:   g_proj.track_tone[2] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TONE_DRUM:   g_proj.track_tone[3] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_MUTE_MASK:   g_proj.track_mute = (uint8_t)(v & 0x0F); break;
            case CP_STRUM_MS:    g_proj.strum_ms = (uint8_t)(v < 0 ? 0 : v > 40 ? 40 : v); break;
            case CP_AUTO_FILL:   g_proj.auto_fill = (uint8_t)(v != 0); break;
            case CP_TOY_ON:      g_proj.toy_on = (uint8_t)(v != 0); break;
            case CP_TOY_MODE:    g_proj.toy_mode = (uint8_t)((v % CLUB_NTOY + CLUB_NTOY) % CLUB_NTOY); break;
            case CP_TOY_TGT:     g_proj.toy_target = (uint8_t)((v % CLUB_NTOY_TGT + CLUB_NTOY_TGT) % CLUB_NTOY_TGT); break;
            case CP_TOY_QUANT:   g_proj.toy_quant = (uint8_t)((v % CLUB_NTOY_QUANT + CLUB_NTOY_QUANT) % CLUB_NTOY_QUANT); break;
            case CP_TOMB_SIDES:  g_proj.tomb_sides = (uint8_t)(v < 3 ? 3 : v > 8 ? 8 : v); break;
            case CP_TOMB_SPIN:   g_proj.tomb_spin = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v); break;
            case CP_TOMB_GRAV:   g_proj.tomb_grav = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TOMB_BOUNCE: g_proj.tomb_bounce = (uint8_t)(v < 30 ? 30 : v > 105 ? 105 : v); break;
            case CP_TOMB_GATE:   g_proj.tomb_gate = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_ORB_SPEED:   g_proj.orb_speed = (uint8_t)(v < 10 ? 10 : v > 100 ? 100 : v); break;
            case CP_ORB_SPOKES:  g_proj.orb_spokes = (uint8_t)(v < 1 ? 1 : v > 4 ? 4 : v); break;
            case CP_ORB_SPREAD:  g_proj.orb_spread = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_ORB_DRIFT:   g_proj.orb_drift = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TUR_LEN:     g_proj.tur_len = (uint8_t)(v < 3 ? 3 : v > 16 ? 16 : v); break;
            case CP_TUR_LOCK:    g_proj.tur_lock = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_TUR_DENS:    g_proj.tur_dens = (uint8_t)(v < 10 ? 10 : v > 100 ? 100 : v); break;
            case CP_TUR_RANGE:   g_proj.tur_range = (uint8_t)(v < 1 ? 1 : v > 3 ? 3 : v); break;
            case CP_PIN_DROP:    g_proj.pin_drop = (uint8_t)(v < 10 ? 10 : v > 100 ? 100 : v); break;
            case CP_PIN_BIAS:    g_proj.pin_bias = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_PIN_BUMP:    g_proj.pin_bump = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_PIN_GRAV:    g_proj.pin_grav = (uint8_t)(v < 20 ? 20 : v > 100 ? 100 : v); break;
            case CP_CEL_RULE:    g_proj.cel_rule = (uint8_t)((v % 4 + 4) % 4); break;
            case CP_CEL_DIV:     g_proj.cel_div = (uint8_t)((v % 5 + 5) % 5); break;
            case CP_CEL_DENS:    g_proj.cel_dens = (uint8_t)(v < 10 ? 10 : v > 90 ? 90 : v); break;
            case CP_CEL_GATE:    g_proj.cel_gate = (uint8_t)(v < 20 ? 20 : v > 110 ? 110 : v); break;
            case CP_AMB_TYPE:    g_proj.amb_type = (uint8_t)(v < 0 ? 0 : v >= CLUB_NAMB ? CLUB_NAMB - 1 : v); break;
            case CP_AMB_LEVEL:   g_proj.amb_level = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_CHORUS_MIX:  g_proj.chorus_mix = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_WARM:        g_proj.tape_warm = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_GRIT:        g_proj.grit = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_DUCK:        g_proj.duck = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_ECHO_MIX:    g_proj.echo_mix = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_ECHO_TIME:   g_proj.echo_time = (uint8_t)(v < 0 ? 0 : v > 5 ? 5 : v); break;
            case CP_REVERB_MIX:  g_proj.reverb_mix = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_DJ_FILTER:   g_proj.dj_filter = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
            case CP_THEME:       g_proj.theme = (uint8_t)(v & 3); break;
            case CP_KEY_MODE:    g_proj.key_mode = (uint8_t)(v % CLUB_NKEYMODE); break;
            case CP_OCTAVE:      g_proj.octave_off = (uint8_t)(v < 0 ? 0 : v > 4 ? 4 : v); break;
            case CP_KEY:         pt->key = (uint8_t)((v % 12 + 12) % 12); break;
            case CP_SCALE:       pt->scale = (uint8_t)(v < 0 ? 0 : v >= CLUB_NSCALE ? CLUB_NSCALE - 1 : v); break;
            case CP_VOICING:     pt->voicing = (uint8_t)(v < 0 ? 0 : v >= CLUB_NVOICING ? CLUB_NVOICING - 1 : v); break;
            case CP_BASS_STY:    pt->bass_style = (uint8_t)(v < 0 ? 0 : v >= CLUB_NBASS_STY ? CLUB_NBASS_STY - 1 : v); break;
            case CP_STAB_STY:    pt->stab_style = (uint8_t)(v < 0 ? 0 : v >= CLUB_NSTAB ? CLUB_NSTAB - 1 : v); break;
            case CP_FILL_MACRO:  pt->fill_macro = (uint8_t)(v < 0 ? 0 : v >= CLUB_NFILL ? CLUB_NFILL - 1 : v); break;
            default: break;
            }
            sync_part_patches();
            break;
        }
        case CMD_PROG:
            club_load_prog(&g_proj.pat[g_proj.pat_idx & 3u], c.a, &g_proj.bpm);
            update_chord_context((uint8_t)(seq_bar * 4u + (seq_step >> 2)));
            break;
        case CMD_GROOVE:
            club_load_groove(&g_proj.pat[g_proj.pat_idx & 3u], c.a);
            break;
        case CMD_EUCLID:
            if (c.a < CLUB_NLANE) {
                club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
                uint8_t len = c.c < 1u ? 1u : (c.c > CLUB_NSTEPS ? CLUB_NSTEPS : c.c);
                uint8_t pul = c.b > len ? len : c.b;
                uint8_t rot = (uint8_t)(c.v & 0xFFu) % len;
                uint8_t acc = (uint8_t)((c.v >> 8) & 0xFFu);
                pt->euclid_len[c.a] = len;
                pt->euclid_pulses[c.a] = pul;
                pt->euclid_rot[c.a] = rot;
                pt->euclid_acc[c.a] = acc > 100u ? 100u : acc;
                club_euclid_apply(pt, c.a);
            }
            break;
        case CMD_DSTEP:
            if (c.a < CLUB_NLANE && c.b < CLUB_NSTEPS)
                g_proj.pat[g_proj.pat_idx & 3u].drums[c.a][c.b] = (uint16_t)c.v;
            break;
        case CMD_CSLOT:
            if (c.a < CLUB_NSTEPS) {
                club_chord_slot_t *cs = &g_proj.pat[g_proj.pat_idx & 3u].chords[c.a];
                cs->dur_beats = c.b;
                cs->root_pc = c.c % 12u;
                cs->qual = (uint8_t)(c.v % CLUB_NCHORD_QUAL);
                cs->vel = 104;
            }
            break;
        case CMD_INSPIRE:
            if (c.v < 0) club_inspire_vibe(&g_proj, &seq_rng);
            else club_inspire_track(&g_proj, c.v, &seq_rng);
            sync_part_patches();
            break;
        case CMD_FILL:
            live_fill_held = c.a;
            g_vis.fill_active = (uint8_t)(live_fill_held || (g_proj.auto_fill && seq_bar == 3u && seq_step >= 8u));
            break;
        case CMD_TOY_KEY: {
            club_toy_ev_t evs[CLUB_TOY_MAX_EV];
            int ne = 0;
            float s16 = (60.0f / (float)g_proj.bpm / 4.0f) * FM_SR;
            const uint8_t *cn = live_chord_held ? live_chord_notes : seq_chord_notes;
            int cn_n = live_chord_held ? (int)live_chord_n : (int)seq_chord_n;
            uint8_t root = live_chord_held ? live_chord_root : seq_chord_root;
            club_toy_key_action(&g_proj, &toy_st, c.a, c.b, cn, cn_n, root, &seq_rng, evs, &ne);
            dispatch_toy_events(evs, ne, s16);
            break;
        }
        case CMD_LIVE_CHORD:
            if (c.a) {
                const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
                uint8_t notes[CLUB_MAX_CNOTES];
                int n = club_voice_chord(c.b, c.c, pt->voicing, seq_last_center, notes), i;
                uint32_t strum_ticks = (uint32_t)g_proj.strum_ms * 44u / SUB_FRAMES;
                live_chord_held = 1;
                live_chord_root = c.b % 12u;
                live_chord_qual = c.c;
                live_chord_n = (uint8_t)n;
                release_fm_part(TRK_STAB);
                for (i = 0; i < n; i++) {
                    live_chord_notes[i] = notes[i];
                    queue_ev((uint8_t)(i * (int)strum_ticks), 0, TRK_STAB, (uint8_t)(40 + i),
                             notes[i], 0, (uint8_t)c.v, (uint8_t)(48 + i * 7), 0);
                }
                if (g_vis.recording && g_vis.playing) {
                    club_chord_slot_t *cs = &g_proj.pat[g_proj.pat_idx & 3u].chords[g_vis.active_cslot & 15u];
                    cs->dur_beats = 4;
                    cs->root_pc = live_chord_root;
                    cs->qual = live_chord_qual;
                    cs->vel = (uint8_t)c.v;
                }
            } else {
                live_chord_held = 0;
                release_fm_part(TRK_STAB);
            }
            break;
        case CMD_LIVE_NOTE:
            if (c.b)
                trigger_fm_note(TRK_TOY, c.a, c.c, (uint8_t)c.v, g_proj.track_pan[TRK_TOY], 0);
            else
                release_fm_id(TRK_TOY, c.a);
            break;
        case CMD_LIVE_DRUM:
            trigger_drum(c.a, c.b, 0);
            break;
        case CMD_PUNCH:
            if (c.b) punch_latched ^= c.a;
            else punch_held = c.a;
            break;
        case CMD_PANIC:
            for (int i = 0; i < CLUB_NVOICES; i++) fm_v[i].active = 0;
            for (int i = 0; i < CLUB_NDRUM_VOI; i++) drum_v[i].active = 0;
            punch_held = punch_latched = live_fill_held = 0;
            break;
        case CMD_SONG_MODE:
            if (c.a && !g_vis.song_mode) {
                song_saved_pat = g_proj.pat_idx;
                song_saved_mute = g_proj.track_mute;
                song_saved_toy_mode = g_proj.toy_mode;
                song_saved_toy_on = g_proj.toy_on;
                g_vis.song_mode = 1;
                song_scene_idx = 0;
                song_scene_bar = 0;
                song_queued_scene = -1;
                apply_song_scene();
            } else if (!c.a && g_vis.song_mode) {
                g_vis.song_mode = 0;
                g_proj.pat_idx = song_saved_pat;
                g_proj.track_mute = song_saved_mute;
                g_proj.toy_mode = song_saved_toy_mode;
                g_proj.toy_on = song_saved_toy_on;
                trans_dj_override = -1;
                trans_dub_throw = 0;
                trans_stop_cut = 0;
                trans_active_kind = TRANS_NONE;
                sync_song_vis();
            }
            break;
        case CMD_SONG_SELECT:
            club_song_select((int)c.a);
            song_scene_idx = 0;
            song_scene_bar = 0;
            song_queued_scene = -1;
            if (g_vis.song_mode)
                apply_song_scene();
            else
                sync_song_vis();
            break;
        case CMD_SONG_JUMP: {
            const club_song_t *s = club_song_cur();
            uint8_t tgt = c.a < s->n_scenes ? c.a : (uint8_t)(s->n_scenes - 1u);
            if (c.b || !g_vis.playing) {
                song_scene_idx = tgt;
                song_scene_bar = 0;
                song_queued_scene = -1;
                if (g_vis.song_mode) apply_song_scene();
                else sync_song_vis();
            } else {
                song_queued_scene = (int8_t)tgt;
                sync_song_vis();
            }
            break;
        }
        case CMD_SONG_PLAYMODE:
            song_play_mode = c.a % CLUB_NSONG_PLAYMODE;
            sync_song_vis();
            break;
        case CMD_SONG_AUTO:
            club_song_push_undo();
            club_song_auto_arrange(club_song_cur(), &g_proj, &seq_rng);
            song_scene_idx = 0;
            song_scene_bar = 0;
            song_queued_scene = -1;
            if (g_vis.song_mode) apply_song_scene();
            else sync_song_vis();
            break;
        case CMD_SONG_CLEAR:
            club_song_push_undo();
            club_song_clear(club_song_cur(), &g_proj);
            song_scene_idx = 0;
            song_scene_bar = 0;
            song_queued_scene = -1;
            if (g_vis.song_mode) apply_song_scene();
            else sync_song_vis();
            break;
        case CMD_SONG_UNDO:
            if (club_song_undo() && g_vis.song_mode) apply_song_scene();
            else sync_song_vis();
            break;
        case CMD_SONG_REDO:
            if (club_song_redo() && g_vis.song_mode) apply_song_scene();
            else sync_song_vis();
            break;
        case CMD_SONG_EDIT: {
            club_song_t *s = club_song_cur();
            uint8_t si = c.a < CLUB_MAX_SCENES ? c.a : 0u;
            club_scene_t *sc = &s->sc[si];
            club_song_push_undo();
            switch (c.b) {
            case SC_EDIT_PAT:     sc->pat_idx = (uint8_t)((c.v % 4 + 4) % 4); break;
            case SC_EDIT_BARS:    sc->bars = (uint8_t)(c.v < 1 ? 1 : c.v > 16 ? 16 : c.v); break;
            case SC_EDIT_MUTE:    sc->mute_mask = (uint8_t)(c.v & 0x0Fu); break;
            case SC_EDIT_TOY:     sc->toy_mode = (uint8_t)((c.v % CLUB_NTOY + CLUB_NTOY) % CLUB_NTOY); break;
            case SC_EDIT_TOYON:   sc->toy_on = (uint8_t)(c.v != 0); break;
            case SC_EDIT_FILL:    sc->fill_exit = (uint8_t)(c.v != 0); break;
            case SC_EDIT_TRANS:   sc->trans_fx = (uint8_t)((c.v % CLUB_NTRANS + CLUB_NTRANS) % CLUB_NTRANS); break;
            case SC_EDIT_BIAS:    sc->filter_bias = (int8_t)(c.v < -40 ? -40 : c.v > 40 ? 40 : c.v); break;
            case SC_EDIT_NSCENES: {
                uint8_t nn = (uint8_t)(c.v < 1 ? 1 : c.v > (int32_t)CLUB_MAX_SCENES ? (int32_t)CLUB_MAX_SCENES : c.v);
                while (s->n_scenes < nn) {
                    s->sc[s->n_scenes] = s->sc[s->n_scenes - 1u];
                    s->sc[s->n_scenes].active = 1u;
                    s->n_scenes++;
                }
                s->n_scenes = nn;
                break;
            }
            case SC_EDIT_DUP:
                if (s->n_scenes < CLUB_MAX_SCENES) {
                    uint8_t dst = s->n_scenes;
                    s->sc[dst] = *sc;
                    s->sc[dst].active = 1u;
                    s->n_scenes++;
                }
                break;
            case SC_EDIT_DEL:
                if (s->n_scenes > 1u && si < s->n_scenes) {
                    uint8_t k;
                    for (k = si; k + 1u < s->n_scenes; k++) s->sc[k] = s->sc[k + 1u];
                    s->n_scenes--;
                    if (song_scene_idx >= s->n_scenes) song_scene_idx = (uint8_t)(s->n_scenes - 1u);
                }
                break;
            default: break;
            }
            s->crc = club_song_crc32(s);
            if (g_vis.song_mode && si == song_scene_idx)
                apply_song_scene();
            else
                sync_song_vis();
            break;
        }
        default: break;
        }
    }
}

/* ----------------------------------------------------- Init & Render --- */
void club_dsp_init(void)
{
    int i;
    plate_init();
    plate_size(0.62f);
    club_proj_defaults(&g_proj);
    for (i = 0; i < 3; i++) part_patch_id[i] = 255;
    sync_part_patches();
    for (i = 0; i < CLUB_NVOICES; i++) fm_v[i].active = 0;
    for (i = 0; i < CLUB_NDRUM_VOI; i++) drum_v[i].active = 0;
    for (i = 0; i < (int)MAX_PEND; i++) pend_q[i].active = 0;
    for (i = 0; i < (int)ECHO_LEN; i++) echo_l[i] = echo_r[i] = 0;
    for (i = 0; i < (int)RPT_LEN; i++)  rpt_l[i] = rpt_r[i] = 0;
    for (i = 0; i < (int)CHORUS_LEN; i++) chorus_l[i] = chorus_r[i] = 0;

    amb_cur_type = g_proj.amb_type;
    amb_reset_head(&amb_l, amb_cur_type, 0);
    amb_reset_head(&amb_r, amb_cur_type, (CLUB_AMB[amb_cur_type].samples / CLUB_ADPCM_BLOCK) / 2u);
    amb_gain_sm = 0.0f;

    club_toy_init(&toy_st, 0x20261201u);
    club_song_bank_init();
    club_song_init_presets(&g_proj);
    song_scene_idx = 0;
    song_scene_bar = 0;
    song_queued_scene = -1;
    song_play_mode = SONG_PLAY_CHAIN;
    g_vis.song_mode = 0;
    trans_dj_override = -1;
    trans_dub_throw = 0;
    trans_stop_cut = 0;
    trans_active_kind = TRANS_NONE;
    sync_song_vis();
    seq_phase = 0.0f;
    seq_step = 0;
    seq_bar = 0;
    seq_loop_cnt = 0;
    tape_stop_spd = 1.0f;
    rpt_frozen = 0;
    live_fill_held = 0;
    qtoy_n = 0;
    g_vis.playing = g_proj.playing_boot;
    g_vis.recording = 0;
    for (i = 0; i < CLUB_NLANE; i++) {
        lane_step[i] = 0;
        lane_prev_fired[i] = 0;
    }
    update_chord_context(0);
    if (g_vis.playing)
        fire_step_16th(0, 0, 0);
    club_toy_snapshot(&g_proj, &toy_st, &g_vis.toy);
}

void club_dsp_load_proj(const club_proj_t *src)
{
    g_proj = *src;
    sync_part_patches();
    amb_cur_type = g_proj.amb_type;
    amb_reset_head(&amb_l, amb_cur_type, 0);
    amb_reset_head(&amb_r, amb_cur_type, (CLUB_AMB[amb_cur_type].samples / CLUB_ADPCM_BLOCK) / 2u);
    update_chord_context(g_vis.active_cslot);
}

void club_dsp_render(int32_t *out_lr, uint32_t n_frames, uint32_t master_q12)
{
    uint32_t base = 0;
    float master_g = (float)master_q12 * (1.0f / 4096.0f);
    uint8_t pfx;

    drain_commands();
    sync_part_patches();
    pfx = active_punch();

    if (g_proj.amb_type != amb_cur_type) {
        amb_cur_type = g_proj.amb_type < CLUB_NAMB ? g_proj.amb_type : 0u;
        amb_reset_head(&amb_l, amb_cur_type, 0);
        amb_reset_head(&amb_r, amb_cur_type, (CLUB_AMB[amb_cur_type].samples / CLUB_ADPCM_BLOCK) / 2u);
    }

    /* SPIN Punch-FX or Song TRANS_STOP_CUT vinyl spinback target */
    {
        float spd_tgt = ((pfx & (1u << 0)) || trans_stop_cut) ? 0.0f : 1.0f;
        if (spd_tgt < tape_stop_spd) tape_stop_spd -= 0.055f;
        else tape_stop_spd += 0.075f;
        tape_stop_spd = fm_clampf(tape_stop_spd, 0.0f, 1.0f);
    }

    while (base < n_frames) {
        uint32_t sub_n = n_frames - base;
        float buf_part[3][64 * 2];
        float buf_drum[64 * 2];
        int i, k;
        uint32_t active_cnt = 0;
        uint32_t pc_mask = 0;

        if (sub_n > SUB_FRAMES) sub_n = SUB_FRAMES;

        /* 1. Advance sample-accurate pending events (ratchets, micro-timing, strum) */
        for (i = 0; i < (int)MAX_PEND; i++) {
            if (pend_q[i].active) {
                if (pend_q[i].delay_sub <= 1u) {
                    if (pend_q[i].is_perc)
                        trigger_drum(pend_q[i].part, pend_q[i].vel, pend_q[i].pitch_semi);
                    else
                        trigger_fm_note(pend_q[i].part, pend_q[i].id, pend_q[i].midi,
                                        pend_q[i].vel, pend_q[i].pan, pend_q[i].dur_smp);
                    pend_q[i].active = 0;
                } else {
                    pend_q[i].delay_sub--;
                }
            }
        }

        /* 2. Advance sequencer clock + Creative Toy physics (~100 Hz tick) */
        {
            float s16_smp = (60.0f / (float)g_proj.bpm / 4.0f) * FM_SR;
            float inc = (float)sub_n / (s16_smp > 100.0f ? s16_smp : 100.0f);
            float swing_off = ((float)g_proj.swing - 50.0f) * 0.02f;
            if (g_vis.playing) {
                float thr = (seq_step & 1u) ? (1.0f - swing_off * 0.65f) : (1.0f + swing_off * 0.65f);
                seq_phase += inc;
                if (seq_phase >= thr) {
                    seq_phase -= thr;
                    seq_step = (uint8_t)((seq_step + 1u) & 15u);
                    if (seq_step == 0u) {
                        seq_bar = (uint8_t)((seq_bar + 1u) & 3u);
                        if (seq_bar == 0u) seq_loop_cnt++;
                    }
                    fire_step_16th(seq_step, seq_bar, 1);
                }
                g_vis.beat_phase = (uint8_t)((((float)(seq_step & 3u) + seq_phase) * 0.25f) * 255.0f);
            }

            /* Creative Toy Physics Tick (~115 Hz / every ~384 samples) */
            toy_phys_acc += (float)sub_n * (1.0f / FM_SR);
            if (toy_phys_acc >= 0.0087f) {
                float dt = toy_phys_acc;
                toy_phys_acc = 0.0f;
                if (g_proj.toy_on && (g_vis.playing || live_chord_held)) {
                    club_toy_ev_t evs[CLUB_TOY_MAX_EV];
                    int ne = 0;
                    const uint8_t *cn = live_chord_held ? live_chord_notes : seq_chord_notes;
                    int cn_n = live_chord_held ? (int)live_chord_n : (int)seq_chord_n;
                    uint8_t root = live_chord_held ? live_chord_root : seq_chord_root;
                    club_toy_physics_tick(&g_proj, &toy_st, cn, cn_n, root, dt, &seq_rng, evs, &ne);
                    dispatch_toy_events(evs, ne, s16_smp);
                }
            }
        }

        /* 3. Clear mixing buffers */
        for (i = 0; i < 3; i++)
            for (k = 0; k < (int)(sub_n * 2u); k++)
                buf_part[i][k] = 0.0f;
        for (k = 0; k < (int)(sub_n * 2u); k++)
            buf_drum[k] = 0.0f;

        /* 4. Render FM6 Voices */
        for (i = 0; i < CLUB_NVOICES; i++) {
            club_fm_voice_t *v = &fm_v[i];
            const uint8_t *p;
            int blk;
            if (!v->active) continue;
            active_cnt++;
            pc_mask |= 1u << (v->midi % 12u);

            if (v->dur_left > 0u) {
                if (v->dur_left <= sub_n) {
                    v->dur_left = 0u;
                    if (v->held) {
                        fm6_note_key(&v->fm, part_patch_u[v->part], 0);
                        v->held = 0;
                    }
                } else {
                    v->dur_left -= sub_n;
                }
            }
            p = part_patch_u[v->part];
            if (fm6_note_done(&v->fm, p, p[FP_ALG])) {
                v->active = 0;
                continue;
            }
            for (blk = 0; blk < (int)(sub_n / CTL); blk++) {
                int32_t fm_out[CTL];
                int32_t dt[6] = {0, 0, 0, 0, 0, 0};
                int32_t lv, ld = 255;
                int32_t logf = fm6_logfreq_cents(v->cents);
                int nz;
                for (k = 0; k < CTL; k++) fm_out[k] = 0;
                fm_lfo_ph[v->part] = (fm_lfo_ph[v->part] + 1) & 1023;
                lv = (1 << 23) + (int32_t)(fm_sin_turns((float)fm_lfo_ph[v->part] * (1.0f / 1024.0f)) * 4000000.0f);
                nz = fm6_note_compute(&v->fm, p, fm_out, lv, ld, logf, p[FP_ALG], p[FP_FB], dt, 0);
                if (nz) {
                    uint32_t off = (uint32_t)(blk * CTL);
                    for (k = 0; k < CTL; k++) {
                        float s = (float)fm_out[k] * (1.0f / (float)(1 << 25));
                        buf_part[v->part][(off + (uint32_t)k) * 2u]      += s * v->pan_l;
                        buf_part[v->part][(off + (uint32_t)k) * 2u + 1u] += s * v->pan_r;
                    }
                }
            }
        }

        /* 5. Part volume, tone filter, Sidechain Pump, Stereo Juno Chorus */
        {
            float duck_g = 1.0f - duck_env * ((float)g_proj.duck * 0.0080f);
            float part_g[3];
            float lp_k[3];
            float ch_mix = (float)g_proj.chorus_mix * 0.0055f;

            for (i = 0; i < 3; i++) {
                float p_trim = (i < 2) ? ((float)CLUB_KEY_GAIN[part_patch_id[i]] * 0.01f) :
                                         ((float)CLUB_BASS_GAIN[part_patch_id[i]] * 0.01f);
                float tone_hz = 650.0f + ((float)g_proj.track_tone[i] * 0.01f) * 14000.0f;
                lp_k[i] = 1.0f - fm_expf(-FM_TWO_PI * tone_hz / FM_SR);
                part_g[i] = ((float)g_proj.track_vol[i] * 0.01f) * p_trim * 0.58f;
                if (i == TRK_STAB) part_g[i] *= duck_g;
                if (i == TRK_TOY)  part_g[i] *= (0.35f + 0.65f * duck_g);
                if (i == TRK_BASS) part_g[i] *= (0.30f + 0.70f * duck_g);
            }
            for (k = 0; k < (int)sub_n; k++) {
                for (i = 0; i < 3; i++) {
                    float sl = buf_part[i][k * 2] * part_g[i];
                    float sr = buf_part[i][k * 2 + 1] * part_g[i];
                    fm_lp_state[i][0] += lp_k[i] * (sl - fm_lp_state[i][0]);
                    fm_lp_state[i][1] += lp_k[i] * (sr - fm_lp_state[i][1]);
                    buf_part[i][k * 2]     = fm_flush_z(fm_lp_state[i][0]);
                    buf_part[i][k * 2 + 1] = fm_flush_z(fm_lp_state[i][1]);
                }
                if (ch_mix > 0.01f) {
                    float in_l = buf_part[TRK_STAB][k * 2] + buf_part[TRK_TOY][k * 2];
                    float in_r = buf_part[TRK_STAB][k * 2 + 1] + buf_part[TRK_TOY][k * 2 + 1];
                    float lfo = fm_sin_turns(chorus_ph);
                    uint32_t d1 = (uint32_t)(240.0f + lfo * 110.0f);
                    uint32_t d2 = (uint32_t)(240.0f - lfo * 110.0f);
                    float wet_l = (float)chorus_l[(chorus_wi + CHORUS_LEN - d1) & (CHORUS_LEN - 1u)] * (1.0f / 16384.0f);
                    float wet_r = (float)chorus_r[(chorus_wi + CHORUS_LEN - d2) & (CHORUS_LEN - 1u)] * (1.0f / 16384.0f);
                    chorus_l[chorus_wi] = (int16_t)fm_clampf(in_l * 16384.0f, -32000.0f, 32000.0f);
                    chorus_r[chorus_wi] = (int16_t)fm_clampf(in_r * 16384.0f, -32000.0f, 32000.0f);
                    chorus_wi = (chorus_wi + 1u) & (CHORUS_LEN - 1u);
                    chorus_ph += 0.42f / FM_SR;
                    if (chorus_ph >= 1.0f) chorus_ph -= 1.0f;
                    buf_part[TRK_STAB][k * 2]     += wet_l * ch_mix;
                    buf_part[TRK_STAB][k * 2 + 1] += wet_r * ch_mix;
                }
            }
        }

        /* 6. Render ADPCM Drum Voices */
        for (i = 0; i < CLUB_NDRUM_VOI; i++) {
            club_drum_v_t *d = &drum_v[i];
            if (!d->active) continue;
            active_cnt++;
            for (k = 0; k < (int)sub_n; k++) {
                float s;
                d->frac += d->step;
                while (d->frac >= 1.0f) {
                    d->frac -= 1.0f;
                    d->s0 = d->s1;
                    if (d->pos >= d->total_smp) {
                        d->s1 = 0.0f;
                        d->active = 0;
                        break;
                    } else {
                        uint8_t byte = d->data[d->pos >> 1];
                        uint8_t nib = (d->pos & 1u) ? (byte >> 4) : (byte & 0xFu);
                        d->s1 = (float)ima_step_decode(nib, &d->pred, &d->idx) * (1.0f / 32768.0f);
                        d->pos++;
                    }
                }
                if (!d->active && d->s0 == 0.0f) break;
                s = d->s0 + (d->s1 - d->s0) * d->frac;
                if (d->grit_div > 1u) {
                    if (d->grit_cnt++ >= d->grit_div) {
                        d->grit_cnt = 0;
                        d->grit_hold = s;
                    }
                    s = d->grit_hold;
                }
                d->lp_state += d->lp_k * (s - d->lp_state);
                buf_drum[k * 2]     += d->lp_state * d->gain_l;
                buf_drum[k * 2 + 1] += d->lp_state * d->gain_r;
            }
        }

        /* 7. Master Sum + Ambience + Dub Echo + Plate Reverb + Club Bus + Punch FX */
        {
            float amb_tgt = ((float)g_proj.amb_level * 0.0020f) * (1.0f - duck_env * 0.45f);
            float amb_step = (float)CLUB_SMP_RATE / FM_SR;
            float warm_drive = 1.0f + ((float)g_proj.tape_warm * 0.015f);
            float echo_mix_f = (float)g_proj.echo_mix * 0.0068f;
            float echo_fb = 0.36f + ((float)g_proj.echo_mix * 0.0030f);
            float rev_mix_f = (float)g_proj.reverb_mix * 0.0052f;
            static const float ECHO_DIV[6] = {0.25f, 0.3333f, 0.375f, 0.5f, 0.75f, 1.0f};
            uint32_t echo_dly = (uint32_t)((60.0f / (float)g_proj.bpm) * ECHO_DIV[g_proj.echo_time < 6u ? g_proj.echo_time : 2u] * (FM_SR * 0.5f));
            uint32_t master_grit_div = 1u + (uint32_t)g_proj.grit / 26u;
            float dj = (trans_dj_override >= 0) ? ((float)trans_dj_override * 0.01f) : ((float)g_proj.dj_filter * 0.01f);
            float dj_k = 0.99f;
            int dj_mode = 0;

            if (echo_dly < 256u) echo_dly = 256u;
            if (echo_dly >= ECHO_LEN - 2u) echo_dly = ECHO_LEN - 2u;

            if ((pfx & (1u << 3)) || trans_dub_throw) { /* DUB throw */
                echo_mix_f = 0.82f;
                echo_fb = 0.80f;
            }
            if (pfx & (1u << 7)) /* CRSH */
                master_grit_div = 6u;

            if (dj < 0.47f) {
                float u = dj / 0.47f;
                float hz = 160.0f * fm_exp2f(u * 6.5f);
                dj_k = 1.0f - fm_expf(-FM_TWO_PI * hz / FM_SR);
                dj_mode = -1;
            } else if (dj > 0.53f) {
                float u = (dj - 0.53f) / 0.47f;
                float hz = 45.0f * fm_exp2f(u * 6.8f);
                dj_k = 1.0f - fm_expf(-FM_TWO_PI * hz / FM_SR);
                dj_mode = 1;
            }

            /* Beat Repeat (ROLL = 1/16, RP8 = 1/8) */
            if (pfx & ((1u << 1) | (1u << 2))) {
                float div_b = (pfx & (1u << 1)) ? 0.25f : 0.5f;
                rpt_span = (uint32_t)((60.0f / (float)g_proj.bpm) * div_b * (FM_SR * 0.5f));
                if (rpt_span < 512u) rpt_span = 512u;
                if (rpt_span >= RPT_LEN) rpt_span = RPT_LEN - 1u;
                if (!rpt_frozen) {
                    rpt_frozen = 1;
                    rpt_ri = (rpt_wi + RPT_LEN - rpt_span) % RPT_LEN;
                }
            } else {
                rpt_frozen = 0;
            }

            for (k = 0; k < (int)sub_n; k++) {
                float cl = buf_part[TRK_STAB][k * 2];
                float cr = buf_part[TRK_STAB][k * 2 + 1];
                float al = buf_part[TRK_TOY][k * 2];
                float ar = buf_part[TRK_TOY][k * 2 + 1];
                float bl = buf_part[TRK_BASS][k * 2];
                float br = buf_part[TRK_BASS][k * 2 + 1];
                float dl = buf_drum[k * 2];
                float dr = buf_drum[k * 2 + 1];
                float dry_l, dry_r, rev_l, rev_r, el = 0.0f, er = 0.0f;

                amb_gain_sm += 0.002f * (amb_tgt - amb_gain_sm);
                if (amb_gain_sm > 0.0001f) {
                    dry_l = cl + al + bl + dl + amb_head_sample(&amb_l, amb_step) * amb_gain_sm;
                    dry_r = cr + ar + br + dr + amb_head_sample(&amb_r, amb_step) * amb_gain_sm;
                } else {
                    dry_l = cl + al + bl + dl;
                    dry_r = cr + ar + br + dr;
                }

                echo_half ^= 1u;
                if (echo_half == 0u) {
                    uint32_t rpos = (echo_wi + ECHO_LEN - echo_dly) % ECHO_LEN;
                    float tap_l = (float)echo_l[rpos] * (1.0f / 16384.0f);
                    float tap_r = (float)echo_r[rpos] * (1.0f / 16384.0f);
                    float send_l = (cl * 1.1f + al * 1.15f + dl * 0.20f) * 0.55f;
                    float send_r = (cr * 1.1f + ar * 1.15f + dr * 0.20f) * 0.55f;
                    echo_lp_l += 0.36f * (tap_l - echo_lp_l);
                    echo_lp_r += 0.36f * (tap_r - echo_lp_r);
                    echo_l[echo_wi] = (int16_t)fm_clampf((send_l + echo_lp_r * echo_fb) * 16384.0f, -32000.0f, 32000.0f);
                    echo_r[echo_wi] = (int16_t)fm_clampf((send_r + echo_lp_l * echo_fb) * 16384.0f, -32000.0f, 32000.0f);
                    echo_wi++;
                    if (echo_wi >= ECHO_LEN) echo_wi = 0;

                    echo_s0_l = echo_s1_l; echo_s1_l = echo_lp_l;
                    echo_s0_r = echo_s1_r; echo_s1_r = echo_lp_r;

                    if (!rpt_frozen) {
                        rpt_l[rpt_wi] = (int16_t)fm_clampf(dry_l * 16384.0f, -32000.0f, 32000.0f);
                        rpt_r[rpt_wi] = (int16_t)fm_clampf(dry_r * 16384.0f, -32000.0f, 32000.0f);
                        rpt_wi++;
                        if (rpt_wi >= RPT_LEN) rpt_wi = 0;
                    } else {
                        rpt_s0_l = rpt_s1_l; rpt_s1_l = (float)rpt_l[rpt_ri] * (1.0f / 16384.0f);
                        rpt_s0_r = rpt_s1_r; rpt_s1_r = (float)rpt_r[rpt_ri] * (1.0f / 16384.0f);
                        rpt_ri++;
                        {
                            uint32_t dist = (rpt_wi + RPT_LEN - rpt_ri) % RPT_LEN;
                            if (dist == 0u || dist > rpt_span)
                                rpt_ri = (rpt_wi + RPT_LEN - rpt_span) % RPT_LEN;
                        }
                    }
                }
                el = echo_half ? 0.5f * (echo_s0_l + echo_s1_l) : echo_s1_l;
                er = echo_half ? 0.5f * (echo_s0_r + echo_s1_r) : echo_s1_r;

                if (rpt_frozen) {
                    dry_l = echo_half ? 0.5f * (rpt_s0_l + rpt_s1_l) : rpt_s1_l;
                    dry_r = echo_half ? 0.5f * (rpt_s0_r + rpt_s1_r) : rpt_s1_r;
                }

                reverb((cl + cr + al + ar + dl * 0.30f + dr * 0.30f) * 0.30f, &rev_l, &rev_r);

                {
                    float ml = dry_l + el * echo_mix_f + rev_l * rev_mix_f;
                    float mr = dry_r + er * echo_mix_f + rev_r * rev_mix_f;

                    /* SPIN Punch FX */
                    if (tape_stop_spd < 0.99f) {
                        half_spd_phase += tape_stop_spd;
                        if (half_spd_phase >= 1.0f) {
                            half_spd_phase -= 1.0f;
                            half_last_l = ml;
                            half_last_r = mr;
                        }
                        ml = half_last_l * (tape_stop_spd < 0.05f ? tape_stop_spd * 20.0f : 1.0f);
                        mr = half_last_r * (tape_stop_spd < 0.05f ? tape_stop_spd * 20.0f : 1.0f);
                    }

                    /* Master Grit / CRSH */
                    if (master_grit_div > 1u) {
                        if (++master_grit_cnt >= master_grit_div) {
                            master_grit_cnt = 0;
                            master_hold_l = ml;
                            master_hold_r = mr;
                        }
                        ml = master_hold_l;
                        mr = master_hold_r;
                        if (pfx & (1u << 7)) {
                            ml = fm_floorf(ml * 32.0f + 0.5f) * (1.0f / 32.0f);
                            mr = fm_floorf(mr * 32.0f + 0.5f) * (1.0f / 32.0f);
                        }
                    }

                    /* Punch HPF breakdown (bit 4) / Club-door LPF (bit 5) */
                    if (pfx & (1u << 4)) {
                        pfx_hpf_l += 0.14f * (ml - pfx_hpf_l);
                        pfx_hpf_r += 0.14f * (mr - pfx_hpf_r);
                        ml = ml - fm_flush_z(pfx_hpf_l);
                        mr = mr - fm_flush_z(pfx_hpf_r);
                    }
                    if (pfx & (1u << 5)) {
                        pfx_lpf_l += 0.055f * (ml - pfx_lpf_l);
                        pfx_lpf_r += 0.055f * (mr - pfx_lpf_r);
                        ml = fm_flush_z(pfx_lpf_l);
                        mr = fm_flush_z(pfx_lpf_r);
                    }

                    /* Bipolar DJ Filter */
                    if (dj_mode < 0) {
                        dj_lp_l += dj_k * (ml - dj_lp_l);
                        dj_lp_r += dj_k * (mr - dj_lp_r);
                        ml = fm_flush_z(dj_lp_l);
                        mr = fm_flush_z(dj_lp_r);
                    } else if (dj_mode > 0) {
                        dj_bp_l += dj_k * (ml - dj_bp_l);
                        dj_bp_r += dj_k * (mr - dj_bp_r);
                        ml = ml - fm_flush_z(dj_bp_l);
                        mr = mr - fm_flush_z(dj_bp_r);
                    }

                    /* Club Console Warmth Drive + DC Block + Master Gain */
                    ml = fm_tanhf(ml * warm_drive) * 0.45f;
                    mr = fm_tanhf(mr * warm_drive) * 0.45f;
                    {
                        float yl = ml - dc_x_l + 0.996f * dc_y_l;
                        float yr = mr - dc_x_r + 0.996f * dc_y_r;
                        dc_x_l = ml; dc_y_l = fm_flush_z(yl);
                        dc_x_r = mr; dc_y_r = fm_flush_z(yr);
                        ml = yl * master_g;
                        mr = yr * master_g;
                    }

                    ml = fm_clampf(ml, -0.999f, 0.999f);
                    mr = fm_clampf(mr, -0.999f, 0.999f);
                    out_lr[(base + (uint32_t)k) * 2u]      = (int32_t)(ml * 8388607.0f);
                    out_lr[(base + (uint32_t)k) * 2u + 1u] = (int32_t)(mr * 8388607.0f);

                    {
                        float pk = fm_maxf(fm_fabsf(ml), fm_fabsf(mr));
                        if (pk > vis_peak_f) vis_peak_f = pk;
                    }
                    if ((scope_decim++ & 7u) == 0u) {
                        static uint8_t sw;
                        g_vis.scope[sw & 31u] = (int8_t)fm_clampf((ml + mr) * 60.0f, -127.0f, 127.0f);
                        sw++;
                    }
                }
            }
        }

        duck_env *= 0.985f;
        vis_kick_f *= 0.955f;
        vis_snare_f *= 0.955f;
        vis_chord_f *= 0.975f;
        vis_peak_f *= 0.95f;
        g_vis.kick_env = (uint8_t)fm_clampf(vis_kick_f * 255.0f, 0.0f, 255.0f);
        g_vis.snare_env = (uint8_t)fm_clampf(vis_snare_f * 255.0f, 0.0f, 255.0f);
        g_vis.chord_env = (uint8_t)fm_clampf(vis_chord_f * 255.0f, 0.0f, 255.0f);
        g_vis.peak = (uint8_t)fm_clampf(vis_peak_f * 255.0f, 0.0f, 255.0f);
        g_vis.nvoices = (uint8_t)active_cnt;
        g_vis.punch_mask = pfx;
        g_vis.active_pc_mask = pc_mask;
        {
            const uint8_t *cn = live_chord_held ? live_chord_notes : seq_chord_notes;
            int cn_n = live_chord_held ? (int)live_chord_n : (int)seq_chord_n;
            g_vis.chord_root = live_chord_held ? live_chord_root : seq_chord_root;
            g_vis.chord_qual = live_chord_held ? live_chord_qual : seq_chord_qual;
            g_vis.chord_n = (uint8_t)cn_n;
            for (i = 0; i < CLUB_MAX_CNOTES; i++)
                g_vis.chord_notes[i] = (i < cn_n) ? cn[i] : 0u;
        }
        club_toy_snapshot(&g_proj, &toy_st, &g_vis.toy);

        base += sub_n;
    }
}
