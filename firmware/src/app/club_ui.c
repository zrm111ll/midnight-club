/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club UI: VA-11 Neon Bar + Polymetric Euclid / P-Lock Sequencer + 5 Creative Toybox Views. */
#include "club_art.h"
#include "club_gfx.c"

static const uint8_t WHITE_K[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

enum {
    VIEW_HOME = 0,
    VIEW_CHORD,
    VIEW_SEQ,
    VIEW_TOY,
    VIEW_SOUND,
    VIEW_FX,
    VIEW_SONG,
    CLUB_NVIEW
};

static const char *const VIEW_NAME[CLUB_NVIEW] = {
    "HOME", "CHRD", "SEQ", "TOY", "SND", "FX", "SONG"
};
static const char *const TRK_SHORT[CLUB_NTRACK] = {"STAB", "TOY ", "BASS", "DRUM"};
static const char *const KEYMODE_SHORT[CLUB_NKEYMODE] = {"CHRD", "SCAL", "DRUM"};

static struct {
    uint8_t  view;
    uint8_t  pure_pixel;
    uint8_t  help_on;
    uint8_t  cur_trk;
    uint8_t  drum_lane;
    uint8_t  seq_page;         /* 0 = 8x16 Grid + P-Lock, 1 = Euclidean Polymeter */
    uint8_t  toy_page;         /* 0 = Toy Params, 1 = Engine/Target/Quant/On */
    uint8_t  fx_page;
    uint8_t  song_page;        /* 0 = Scene Edit, 1 = Song & Toy/Fill */
    uint8_t  song_cursor;      /* 0..31 selected scene slot */
    uint8_t  seq_hold_done;
    int8_t   latched_qual;
    int8_t   held_step_key;    /* -1 or 0..15 while holding W1..16 in SEQ Grid for P-Locks */
    uint8_t  plock_edited;
    uint32_t frame;
    uint32_t prev_btns;
    uint32_t prev_keys;
    uint32_t home_tap_ms;
    uint32_t home_down_ms;
    uint32_t seq_down_ms;
    uint32_t env_tap_ms;
    uint32_t save_down_ms;
    uint8_t  save_reset_done;
    uint32_t msg_until_ms;
    char     msg_title[20];
    char     msg_sub[24];
    uint8_t  punch_hold_mask;
} ui;

static void club_fmt_int(int v, char *b)
{
    char t[10];
    int n = 0, neg = v < 0;
    if (neg) v = -v;
    do { t[n++] = (char)('0' + (v % 10)); v /= 10; } while (v && n < 8);
    if (neg) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}

static void fmt_copy(const char *s, char *b, int max)
{
    int i = 0;
    while (s[i] && i < max) { b[i] = s[i]; i++; }
    b[i] = 0;
}

static void ui_toast(const char *title, const char *sub, uint32_t dur_ms)
{
    fmt_copy(title, ui.msg_title, 19);
    fmt_copy(sub, ui.msg_sub, 23);
    ui.msg_until_ms = plat_ms() + dur_ms;
}

static void ui_say(const char *title, const char *sub)
{
    ui_toast(title, sub, 1200u);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 96, 240, &FONT_B, title, C_WHITE, 1);
    draw_text_box(0, 124, 240, &FONT_M, sub, theme_col565(10), 1);
}

/* ----------------------------------------------------------- knob mapping --- */
typedef struct {
    char label[8];
    char val[10];
    int  pct;
} knob_disp_t;

static void get_knob_info(int k, knob_disp_t *out)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    out->pct = 0;
    fmt_copy("---", out->label, 7);
    fmt_copy("-", out->val, 9);

    if (plat_buttons() & (1u << B_ENV)) {
        if (k == 0) {
            fmt_copy("FILL", out->label, 7);
            fmt_copy(CLUB_FILL_NAMES[pt->fill_macro], out->val, 8);
            out->pct = ((int)pt->fill_macro + 1) * 100 / CLUB_NFILL;
        } else if (k == 1) {
            fmt_copy("AUTOF", out->label, 7);
            fmt_copy(g_proj.auto_fill ? "ON" : "OFF", out->val, 4);
            out->pct = g_proj.auto_fill ? 100 : 0;
        } else if (k == 2) {
            fmt_copy("ECHO", out->label, 7);
            club_fmt_int((int)g_proj.echo_mix, out->val);
            out->pct = (int)g_proj.echo_mix;
        } else {
            fmt_copy("FILT", out->label, 7);
            club_fmt_int((int)g_proj.dj_filter - 50, out->val);
            out->pct = (int)g_proj.dj_filter;
        }
        return;
    }

    if (ui.view == VIEW_HOME) {
        if (k == 0) {
            fmt_copy("BPM", out->label, 7);
            club_fmt_int((int)g_proj.bpm, out->val);
            out->pct = ((int)g_proj.bpm - 90) * 100 / 58;
        } else if (k == 1) {
            fmt_copy("SWING", out->label, 7);
            club_fmt_int((int)g_proj.swing, out->val);
            out->pct = ((int)g_proj.swing - 50) * 4;
        } else if (k == 2) {
            fmt_copy("DUB", out->label, 7);
            club_fmt_int((int)g_proj.echo_mix, out->val);
            out->pct = (int)g_proj.echo_mix;
        } else {
            fmt_copy("PUMP", out->label, 7);
            club_fmt_int((int)g_proj.duck, out->val);
            out->pct = (int)g_proj.duck;
        }
    } else if (ui.view == VIEW_CHORD) {
        if (k == 0) {
            fmt_copy("PROG", out->label, 7);
            club_fmt_int((int)pt->prog_id + 1, out->val);
            out->pct = ((int)pt->prog_id + 1) * 100 / CLUB_NPROG;
        } else if (k == 1) {
            fmt_copy("STAB", out->label, 7);
            fmt_copy(CLUB_STAB_NAMES[pt->stab_style], out->val, 8);
            out->pct = ((int)pt->stab_style + 1) * 100 / CLUB_NSTAB;
        } else if (k == 2) {
            fmt_copy("BASS", out->label, 7);
            fmt_copy(CLUB_BASS_STY_NAMES[pt->bass_style], out->val, 8);
            out->pct = ((int)pt->bass_style + 1) * 100 / CLUB_NBASS_STY;
        } else {
            fmt_copy("VOICE", out->label, 7);
            fmt_copy(CLUB_VOICING_NAMES[pt->voicing], out->val, 7);
            out->pct = ((int)pt->voicing + 1) * 20;
        }
    } else if (ui.view == VIEW_SEQ) {
        if (ui.seq_page == 0 && ui.held_step_key >= 0) {
            uint16_t pk = pt->drums[ui.drum_lane][ui.held_step_key & 15];
            if (k == 0) {
                uint8_t pr = DSTEP2_PROB(pk);
                fmt_copy("PROB", out->label, 7);
                fmt_copy(CLUB_PROB_NAMES[pr < CLUB_NPROB ? pr : 0], out->val, 5);
                out->pct = CLUB_PROB_PCT[pr < CLUB_NPROB ? pr : 0];
            } else if (k == 1) {
                uint8_t cd = DSTEP2_COND(pk);
                fmt_copy("COND", out->label, 7);
                fmt_copy(CLUB_COND_NAMES[cd < CLUB_NCOND ? cd : 0], out->val, 5);
                out->pct = ((int)cd + 1) * 100 / CLUB_NCOND;
            } else if (k == 2) {
                uint8_t rt = DSTEP2_RAT(pk);
                fmt_copy("RATCH", out->label, 7);
                out->val[0] = (char)('1' + rt);
                out->val[1] = 'X';
                out->val[2] = 0;
                out->pct = ((int)rt + 1) * 25;
            } else {
                uint8_t mc = DSTEP2_MICRO(pk);
                fmt_copy("MICRO", out->label, 7);
                fmt_copy(CLUB_MICRO_NAMES[mc < CLUB_NMICRO ? mc : 0], out->val, 4);
                out->pct = ((int)mc + 1) * 20;
            }
        } else if (ui.seq_page == 0) {
            if (k == 0) {
                fmt_copy("GROOV", out->label, 7);
                club_fmt_int((int)pt->groove_id + 1, out->val);
                out->pct = ((int)pt->groove_id + 1) * 100 / CLUB_NGROOVE;
            } else if (k == 1) {
                fmt_copy("SWING", out->label, 7);
                club_fmt_int((int)g_proj.swing, out->val);
                out->pct = ((int)g_proj.swing - 50) * 4;
            } else if (k == 2) {
                fmt_copy("KIT", out->label, 7);
                fmt_copy(CLUB_KIT_NAMES[g_proj.drum_kit], out->val, 8);
                out->pct = ((int)g_proj.drum_kit + 1) * 100 / CLUB_NKIT;
            } else {
                fmt_copy("HUMAN", out->label, 7);
                club_fmt_int((int)g_proj.humanize, out->val);
                out->pct = (int)g_proj.humanize;
            }
        } else { /* EUCLID page */
            uint8_t l = ui.drum_lane;
            if (k == 0) {
                fmt_copy("PULSE", out->label, 7);
                club_fmt_int((int)pt->euclid_pulses[l], out->val);
                out->pct = (int)pt->euclid_pulses[l] * 100 / (pt->euclid_len[l] ? pt->euclid_len[l] : 1);
            } else if (k == 1) {
                fmt_copy("STEPS", out->label, 7);
                club_fmt_int((int)pt->euclid_len[l], out->val);
                out->pct = (int)pt->euclid_len[l] * 100 / 16;
            } else if (k == 2) {
                fmt_copy("ROTAT", out->label, 7);
                club_fmt_int((int)pt->euclid_rot[l], out->val);
                out->pct = ((int)pt->euclid_rot[l] + 1) * 100 / 16;
            } else {
                fmt_copy("ACCNT", out->label, 7);
                club_fmt_int((int)pt->euclid_acc[l], out->val);
                out->pct = (int)pt->euclid_acc[l];
            }
        }
    } else if (ui.view == VIEW_TOY) {
        if (ui.toy_page == 1) {
            if (k == 0) {
                fmt_copy("TOY", out->label, 7);
                fmt_copy(CLUB_TOY_NAMES[g_proj.toy_mode], out->val, 8);
                out->pct = ((int)g_proj.toy_mode + 1) * 100 / CLUB_NTOY;
            } else if (k == 1) {
                fmt_copy("TGT", out->label, 7);
                fmt_copy(CLUB_TOY_TGT_NAMES[g_proj.toy_target], out->val, 6);
                out->pct = ((int)g_proj.toy_target + 1) * 25;
            } else if (k == 2) {
                fmt_copy("QUANT", out->label, 7);
                fmt_copy(CLUB_TOY_QUANT_NAMES[g_proj.toy_quant], out->val, 6);
                out->pct = ((int)g_proj.toy_quant + 1) * 33;
            } else {
                fmt_copy("STATE", out->label, 7);
                fmt_copy(g_proj.toy_on ? "ON" : "OFF", out->val, 4);
                out->pct = g_proj.toy_on ? 100 : 0;
            }
        } else if (g_proj.toy_mode == TOY_TOMBOLA) {
            if (k == 0) {
                fmt_copy("SPIN", out->label, 7);
                club_fmt_int((int)g_proj.tomb_spin, out->val);
                out->pct = ((int)g_proj.tomb_spin + 100) / 2;
            } else if (k == 1) {
                fmt_copy("GRAV", out->label, 7);
                club_fmt_int((int)g_proj.tomb_grav, out->val);
                out->pct = (int)g_proj.tomb_grav;
            } else if (k == 2) {
                fmt_copy("BOUNC", out->label, 7);
                club_fmt_int((int)g_proj.tomb_bounce, out->val);
                out->pct = ((int)g_proj.tomb_bounce - 30) * 100 / 75;
            } else {
                fmt_copy("SIDES", out->label, 7);
                club_fmt_int((int)g_proj.tomb_sides, out->val);
                out->pct = ((int)g_proj.tomb_sides - 2) * 100 / 6;
            }
        } else if (g_proj.toy_mode == TOY_ORBIT) {
            if (k == 0) {
                fmt_copy("SPEED", out->label, 7);
                club_fmt_int((int)g_proj.orb_speed, out->val);
                out->pct = (int)g_proj.orb_speed;
            } else if (k == 1) {
                fmt_copy("SPOKE", out->label, 7);
                club_fmt_int((int)g_proj.orb_spokes, out->val);
                out->pct = (int)g_proj.orb_spokes * 25;
            } else if (k == 2) {
                fmt_copy("SPRD", out->label, 7);
                club_fmt_int((int)g_proj.orb_spread, out->val);
                out->pct = (int)g_proj.orb_spread;
            } else {
                fmt_copy("DRIFT", out->label, 7);
                club_fmt_int((int)g_proj.orb_drift, out->val);
                out->pct = (int)g_proj.orb_drift;
            }
        } else if (g_proj.toy_mode == TOY_TURING) {
            if (k == 0) {
                fmt_copy("LOCK", out->label, 7);
                club_fmt_int((int)g_proj.tur_lock, out->val);
                out->pct = (int)g_proj.tur_lock;
            } else if (k == 1) {
                fmt_copy("LEN", out->label, 7);
                club_fmt_int((int)g_proj.tur_len, out->val);
                out->pct = (int)g_proj.tur_len * 100 / 16;
            } else if (k == 2) {
                fmt_copy("DENS", out->label, 7);
                club_fmt_int((int)g_proj.tur_dens, out->val);
                out->pct = (int)g_proj.tur_dens;
            } else {
                fmt_copy("OCT", out->label, 7);
                club_fmt_int((int)g_proj.tur_range, out->val);
                out->pct = (int)g_proj.tur_range * 33;
            }
        } else if (g_proj.toy_mode == TOY_PINBALL) {
            if (k == 0) {
                fmt_copy("DROP", out->label, 7);
                club_fmt_int((int)g_proj.pin_drop, out->val);
                out->pct = (int)g_proj.pin_drop;
            } else if (k == 1) {
                fmt_copy("TILT", out->label, 7);
                club_fmt_int((int)g_proj.pin_bias - 50, out->val);
                out->pct = (int)g_proj.pin_bias;
            } else if (k == 2) {
                fmt_copy("BUMP", out->label, 7);
                club_fmt_int((int)g_proj.pin_bump, out->val);
                out->pct = (int)g_proj.pin_bump;
            } else {
                fmt_copy("GRAV", out->label, 7);
                club_fmt_int((int)g_proj.pin_grav, out->val);
                out->pct = (int)g_proj.pin_grav;
            }
        } else { /* TOY_CELLS */
            if (k == 0) {
                fmt_copy("RULE", out->label, 7);
                fmt_copy(CLUB_CEL_RULE_NAMES[g_proj.cel_rule & 3u], out->val, 7);
                out->pct = ((int)(g_proj.cel_rule & 3u) + 1) * 25;
            } else if (k == 1) {
                fmt_copy("EVOLV", out->label, 7);
                fmt_copy(CLUB_CEL_DIV_NAMES[g_proj.cel_div < 5u ? g_proj.cel_div : 2u], out->val, 6);
                out->pct = ((int)g_proj.cel_div + 1) * 20;
            } else if (k == 2) {
                fmt_copy("DENS", out->label, 7);
                club_fmt_int((int)g_proj.cel_dens, out->val);
                out->pct = (int)g_proj.cel_dens;
            } else {
                fmt_copy("GATE", out->label, 7);
                club_fmt_int((int)g_proj.cel_gate, out->val);
                out->pct = (int)g_proj.cel_gate * 100 / 110;
            }
        }
    } else if (ui.view == VIEW_SOUND) {
        if (k == 0) {
            fmt_copy("PATCH", out->label, 7);
            if (ui.cur_trk == TRK_STAB) {
                fmt_copy(club_key_patch_name(g_proj.key_patch), out->val, 9);
                out->pct = ((int)g_proj.key_patch + 1) * 100 / CLUB_NKEY_PATCH;
            } else if (ui.cur_trk == TRK_TOY) {
                fmt_copy(club_key_patch_name(g_proj.toy_patch), out->val, 9);
                out->pct = ((int)g_proj.toy_patch + 1) * 100 / CLUB_NKEY_PATCH;
            } else if (ui.cur_trk == TRK_BASS) {
                fmt_copy(club_bass_patch_name(g_proj.bass_patch), out->val, 9);
                out->pct = ((int)g_proj.bass_patch + 1) * 100 / CLUB_NBASS_PATCH;
            } else {
                fmt_copy(CLUB_KIT_NAMES[g_proj.drum_kit], out->val, 9);
                out->pct = ((int)g_proj.drum_kit + 1) * 100 / CLUB_NKIT;
            }
        } else if (k == 1) {
            fmt_copy("TONE", out->label, 7);
            club_fmt_int((int)g_proj.track_tone[ui.cur_trk], out->val);
            out->pct = (int)g_proj.track_tone[ui.cur_trk];
        } else if (k == 2) {
            if (ui.cur_trk == TRK_STAB) {
                fmt_copy("CHOR", out->label, 7);
                club_fmt_int((int)g_proj.chorus_mix, out->val);
                out->pct = (int)g_proj.chorus_mix;
            } else if (ui.cur_trk == TRK_BASS) {
                fmt_copy("BASS", out->label, 7);
                fmt_copy(CLUB_BASS_STY_NAMES[pt->bass_style], out->val, 8);
                out->pct = ((int)pt->bass_style + 1) * 100 / CLUB_NBASS_STY;
            } else {
                fmt_copy("KEYMD", out->label, 7);
                fmt_copy(KEYMODE_SHORT[g_proj.key_mode], out->val, 6);
                out->pct = ((int)g_proj.key_mode + 1) * 33;
            }
        } else {
            fmt_copy("LEVEL", out->label, 7);
            club_fmt_int((int)g_proj.track_vol[ui.cur_trk], out->val);
            out->pct = (int)g_proj.track_vol[ui.cur_trk];
        }
    } else if (ui.view == VIEW_FX) {
        if (ui.fx_page == 0) {
            if (k == 0) {
                fmt_copy("DUCK", out->label, 7);
                club_fmt_int((int)g_proj.duck, out->val);
                out->pct = (int)g_proj.duck;
            } else if (k == 1) {
                fmt_copy("ECHO", out->label, 7);
                club_fmt_int((int)g_proj.echo_mix, out->val);
                out->pct = (int)g_proj.echo_mix;
            } else if (k == 2) {
                fmt_copy("REV", out->label, 7);
                club_fmt_int((int)g_proj.reverb_mix, out->val);
                out->pct = (int)g_proj.reverb_mix;
            } else {
                fmt_copy("FILT", out->label, 7);
                club_fmt_int((int)g_proj.dj_filter - 50, out->val);
                out->pct = (int)g_proj.dj_filter;
            }
        } else {
            if (k == 0) {
                fmt_copy("AMB", out->label, 7);
                club_fmt_int((int)g_proj.amb_level, out->val);
                out->pct = (int)g_proj.amb_level;
            } else if (k == 1) {
                fmt_copy("TYPE", out->label, 7);
                fmt_copy(club_amb_name(g_proj.amb_type), out->val, 8);
                out->pct = ((int)g_proj.amb_type + 1) * 25;
            } else if (k == 2) {
                fmt_copy("CHOR", out->label, 7);
                club_fmt_int((int)g_proj.chorus_mix, out->val);
                out->pct = (int)g_proj.chorus_mix;
            } else {
                fmt_copy("WARM", out->label, 7);
                club_fmt_int((int)g_proj.tape_warm, out->val);
                out->pct = (int)g_proj.tape_warm;
            }
        }
    } else if (ui.view == VIEW_SONG) {
        const club_song_t *s = club_song_cur();
        uint8_t cur = ui.song_cursor < s->n_scenes ? ui.song_cursor : 0u;
        const club_scene_t *sc = &s->sc[cur];
        if (ui.song_page == 0) {
            if (k == 0) {
                fmt_copy("SLOT", out->label, 7);
                club_fmt_int((int)cur + 1, out->val);
                out->pct = ((int)cur + 1) * 100 / (s->n_scenes ? (int)s->n_scenes : 1);
            } else if (k == 1) {
                fmt_copy("PAT", out->label, 7);
                out->val[0] = (char)('A' + (sc->pat_idx & 3u));
                out->val[1] = 0;
                out->pct = ((int)(sc->pat_idx & 3u) + 1) * 25;
            } else if (k == 2) {
                fmt_copy("BARS", out->label, 7);
                club_fmt_int((int)sc->bars, out->val);
                out->pct = (int)sc->bars * 100 / 16;
            } else {
                fmt_copy("TRANS", out->label, 7);
                fmt_copy(CLUB_TRANS_NAMES[sc->trans_fx < CLUB_NTRANS ? sc->trans_fx : 0u], out->val, 6);
                out->pct = ((int)sc->trans_fx + 1) * 20;
            }
        } else {
            if (k == 0) {
                fmt_copy("SONG", out->label, 7);
                out->val[0] = 'S';
                club_fmt_int(club_song_cur_idx() + 1, out->val + 1);
                out->pct = (club_song_cur_idx() + 1) * 100 / CLUB_NSONGS;
            } else if (k == 1) {
                fmt_copy("TOY", out->label, 7);
                fmt_copy(sc->toy_on ? CLUB_TOY_NAMES[sc->toy_mode < CLUB_NTOY ? sc->toy_mode : 0u] : "OFF", out->val, 8);
                out->pct = sc->toy_on ? ((int)sc->toy_mode + 1) * 20 : 0;
            } else if (k == 2) {
                fmt_copy("FILL", out->label, 7);
                fmt_copy(sc->fill_exit ? "AUTO" : "OFF", out->val, 5);
                out->pct = sc->fill_exit ? 100 : 0;
            } else {
                fmt_copy("MODE", out->label, 7);
                fmt_copy(g_vis.song_play_mode == SONG_PLAY_LOOP_SCENE ? "LOCK" : "CHAIN", out->val, 6);
                out->pct = g_vis.song_play_mode == SONG_PLAY_LOOP_SCENE ? 100 : 40;
            }
        }
    }
    if (out->pct < 0) out->pct = 0;
    if (out->pct > 100) out->pct = 100;
}

static void adjust_knob(int k, int32_t d)
{
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    int step = d > 0 ? 1 : -1;
    if (d == 0) return;

    if (plat_buttons() & (1u << B_ENV)) {
        if (k == 0) club_cmd_set(CP_FILL_MACRO, ((int32_t)pt->fill_macro + step + CLUB_NFILL) % CLUB_NFILL);
        else if (k == 1) club_cmd_set(CP_AUTO_FILL, d > 0 ? 1 : 0);
        else if (k == 2) club_cmd_set(CP_ECHO_MIX, (int32_t)g_proj.echo_mix + d * 4);
        else club_cmd_set(CP_DJ_FILTER, (int32_t)g_proj.dj_filter + d * 3);
        project_mark_dirty();
        return;
    }

    if (ui.view == VIEW_HOME) {
        if (k == 0) club_cmd_set(CP_BPM, (int32_t)g_proj.bpm + d);
        else if (k == 1) club_cmd_set(CP_SWING, (int32_t)g_proj.swing + d);
        else if (k == 2) club_cmd_set(CP_ECHO_MIX, (int32_t)g_proj.echo_mix + d * 4);
        else club_cmd_set(CP_DUCK, (int32_t)g_proj.duck + d * 4);
    } else if (ui.view == VIEW_CHORD) {
        if (k == 0) {
            int np = ((int)pt->prog_id + step + CLUB_NPROG) % CLUB_NPROG;
            club_cmd_load_prog((uint8_t)np);
        } else if (k == 1) {
            int ns = ((int)pt->stab_style + step + CLUB_NSTAB) % CLUB_NSTAB;
            club_cmd_set(CP_STAB_STY, ns);
        } else if (k == 2) {
            int nb = ((int)pt->bass_style + step + CLUB_NBASS_STY) % CLUB_NBASS_STY;
            club_cmd_set(CP_BASS_STY, nb);
        } else {
            int nv = ((int)pt->voicing + step + CLUB_NVOICING) % CLUB_NVOICING;
            club_cmd_set(CP_VOICING, nv);
        }
    } else if (ui.view == VIEW_SEQ) {
        if (ui.seq_page == 0 && ui.held_step_key >= 0) {
            uint8_t s = (uint8_t)(ui.held_step_key & 15);
            uint16_t pk = pt->drums[ui.drum_lane][s];
            uint8_t vel = DSTEP2_VEL(pk);
            uint8_t pr  = DSTEP2_PROB(pk);
            uint8_t cd  = DSTEP2_COND(pk);
            uint8_t rt  = DSTEP2_RAT(pk);
            uint8_t mc  = DSTEP2_MICRO(pk);
            uint8_t pch = DSTEP2_PITCH(pk);
            if (vel == 0u) vel = 2u; /* turning P-lock activates step if empty! */
            if (k == 0) pr = (uint8_t)(((int)pr + step + CLUB_NPROB) % CLUB_NPROB);
            else if (k == 1) cd = (uint8_t)(((int)cd + step + CLUB_NCOND) % CLUB_NCOND);
            else if (k == 2) rt = (uint8_t)(((int)rt + step + CLUB_NRAT) % CLUB_NRAT);
            else mc = (uint8_t)(((int)mc + step + CLUB_NMICRO) % CLUB_NMICRO);
            club_cmd_set_drum_step(ui.drum_lane, s, DSTEP2_PACK(vel, pr, cd, rt, mc, pch));
            ui.plock_edited = 1;
        } else if (ui.seq_page == 0) {
            if (k == 0) {
                int ng = ((int)pt->groove_id + step + CLUB_NGROOVE) % CLUB_NGROOVE;
                club_cmd_load_groove((uint8_t)ng);
            } else if (k == 1) {
                club_cmd_set(CP_SWING, (int32_t)g_proj.swing + d);
            } else if (k == 2) {
                int nk = ((int)g_proj.drum_kit + step + CLUB_NKIT) % CLUB_NKIT;
                club_cmd_set(CP_KIT, nk);
            } else {
                club_cmd_set(CP_HUMANIZE, (int32_t)g_proj.humanize + d * 4);
            }
        } else { /* EUCLID */
            uint8_t l = ui.drum_lane;
            int len = (int)pt->euclid_len[l];
            int pul = (int)pt->euclid_pulses[l];
            int rot = (int)pt->euclid_rot[l];
            int acc = (int)pt->euclid_acc[l];
            if (k == 0) {
                pul += step;
                if (pul < 0) pul = 0;
                if (pul > len) pul = len;
            } else if (k == 1) {
                len += step;
                if (len < 1) len = 1;
                if (len > 16) len = 16;
                if (pul > len) pul = len;
            } else if (k == 2) {
                rot = (rot + step + len) % len;
            } else {
                acc += d * 5;
                if (acc < 0) acc = 0;
                if (acc > 100) acc = 100;
            }
            club_cmd_euclid(l, (uint8_t)pul, (uint8_t)len, (uint8_t)rot, (uint8_t)acc);
        }
    } else if (ui.view == VIEW_TOY) {
        if (ui.toy_page == 1) {
            if (k == 0) club_cmd_set(CP_TOY_MODE, ((int32_t)g_proj.toy_mode + step + CLUB_NTOY) % CLUB_NTOY);
            else if (k == 1) club_cmd_set(CP_TOY_TGT, ((int32_t)g_proj.toy_target + step + CLUB_NTOY_TGT) % CLUB_NTOY_TGT);
            else if (k == 2) club_cmd_set(CP_TOY_QUANT, ((int32_t)g_proj.toy_quant + step + CLUB_NTOY_QUANT) % CLUB_NTOY_QUANT);
            else club_cmd_set(CP_TOY_ON, d > 0 ? 1 : 0);
        } else if (g_proj.toy_mode == TOY_TOMBOLA) {
            if (k == 0) club_cmd_set(CP_TOMB_SPIN, (int32_t)g_proj.tomb_spin + d * 6);
            else if (k == 1) club_cmd_set(CP_TOMB_GRAV, (int32_t)g_proj.tomb_grav + d * 4);
            else if (k == 2) club_cmd_set(CP_TOMB_BOUNCE, (int32_t)g_proj.tomb_bounce + d * 4);
            else club_cmd_set(CP_TOMB_SIDES, (int32_t)g_proj.tomb_sides + step);
        } else if (g_proj.toy_mode == TOY_ORBIT) {
            if (k == 0) club_cmd_set(CP_ORB_SPEED, (int32_t)g_proj.orb_speed + d * 4);
            else if (k == 1) club_cmd_set(CP_ORB_SPOKES, (int32_t)g_proj.orb_spokes + step);
            else if (k == 2) club_cmd_set(CP_ORB_SPREAD, (int32_t)g_proj.orb_spread + d * 5);
            else club_cmd_set(CP_ORB_DRIFT, (int32_t)g_proj.orb_drift + d * 5);
        } else if (g_proj.toy_mode == TOY_TURING) {
            if (k == 0) club_cmd_set(CP_TUR_LOCK, (int32_t)g_proj.tur_lock + d * 4);
            else if (k == 1) club_cmd_set(CP_TUR_LEN, (int32_t)g_proj.tur_len + step);
            else if (k == 2) club_cmd_set(CP_TUR_DENS, (int32_t)g_proj.tur_dens + d * 5);
            else club_cmd_set(CP_TUR_RANGE, (int32_t)g_proj.tur_range + step);
        } else if (g_proj.toy_mode == TOY_PINBALL) {
            if (k == 0) club_cmd_set(CP_PIN_DROP, (int32_t)g_proj.pin_drop + d * 5);
            else if (k == 1) club_cmd_set(CP_PIN_BIAS, (int32_t)g_proj.pin_bias + d * 5);
            else if (k == 2) club_cmd_set(CP_PIN_BUMP, (int32_t)g_proj.pin_bump + d * 5);
            else club_cmd_set(CP_PIN_GRAV, (int32_t)g_proj.pin_grav + d * 5);
        } else {
            if (k == 0) club_cmd_set(CP_CEL_RULE, ((int32_t)g_proj.cel_rule + step + 4) % 4);
            else if (k == 1) club_cmd_set(CP_CEL_DIV, ((int32_t)g_proj.cel_div + step + 5) % 5);
            else if (k == 2) club_cmd_set(CP_CEL_DENS, (int32_t)g_proj.cel_dens + d * 5);
            else club_cmd_set(CP_CEL_GATE, (int32_t)g_proj.cel_gate + d * 5);
        }
    } else if (ui.view == VIEW_SOUND) {
        if (k == 0) {
            if (ui.cur_trk == TRK_STAB) club_cmd_set(CP_KEY_PATCH, ((int32_t)g_proj.key_patch + step + CLUB_NKEY_PATCH) % CLUB_NKEY_PATCH);
            else if (ui.cur_trk == TRK_TOY) club_cmd_set(CP_TOY_PATCH, ((int32_t)g_proj.toy_patch + step + CLUB_NKEY_PATCH) % CLUB_NKEY_PATCH);
            else if (ui.cur_trk == TRK_BASS) club_cmd_set(CP_BASS_PATCH, ((int32_t)g_proj.bass_patch + step + CLUB_NBASS_PATCH) % CLUB_NBASS_PATCH);
            else club_cmd_set(CP_KIT, ((int32_t)g_proj.drum_kit + step + CLUB_NKIT) % CLUB_NKIT);
        } else if (k == 1) {
            club_cmd_set((uint16_t)(CP_TONE_STAB + ui.cur_trk), (int32_t)g_proj.track_tone[ui.cur_trk] + d * 4);
        } else if (k == 2) {
            if (ui.cur_trk == TRK_STAB) club_cmd_set(CP_CHORUS_MIX, (int32_t)g_proj.chorus_mix + d * 5);
            else if (ui.cur_trk == TRK_BASS) club_cmd_set(CP_BASS_STY, ((int32_t)pt->bass_style + step + CLUB_NBASS_STY) % CLUB_NBASS_STY);
            else club_cmd_set(CP_KEY_MODE, ((int32_t)g_proj.key_mode + step + CLUB_NKEYMODE) % CLUB_NKEYMODE);
        } else {
            club_cmd_set((uint16_t)(CP_VOL_STAB + ui.cur_trk), (int32_t)g_proj.track_vol[ui.cur_trk] + d * 4);
        }
    } else if (ui.view == VIEW_FX) {
        if (ui.fx_page == 0) {
            if (k == 0) club_cmd_set(CP_DUCK, (int32_t)g_proj.duck + d * 4);
            else if (k == 1) club_cmd_set(CP_ECHO_MIX, (int32_t)g_proj.echo_mix + d * 4);
            else if (k == 2) club_cmd_set(CP_REVERB_MIX, (int32_t)g_proj.reverb_mix + d * 4);
            else club_cmd_set(CP_DJ_FILTER, (int32_t)g_proj.dj_filter + d * 3);
        } else {
            if (k == 0) club_cmd_set(CP_AMB_LEVEL, (int32_t)g_proj.amb_level + d * 4);
            else if (k == 1) club_cmd_set(CP_AMB_TYPE, ((int32_t)g_proj.amb_type + step + CLUB_NAMB) % CLUB_NAMB);
            else if (k == 2) club_cmd_set(CP_CHORUS_MIX, (int32_t)g_proj.chorus_mix + d * 4);
            else club_cmd_set(CP_WARM, (int32_t)g_proj.tape_warm + d * 4);
        }
    } else if (ui.view == VIEW_SONG) {
        const club_song_t *s = club_song_cur();
        uint8_t cur = ui.song_cursor < s->n_scenes ? ui.song_cursor : 0u;
        const club_scene_t *sc = &s->sc[cur];
        if (ui.song_page == 0) {
            if (k == 0) {
                ui.song_cursor = (uint8_t)(((int)cur + step + (int)s->n_scenes) % (int)s->n_scenes);
            } else if (k == 1) {
                club_cmd_song_scene_edit(cur, SC_EDIT_PAT, (int32_t)sc->pat_idx + step);
            } else if (k == 2) {
                club_cmd_song_scene_edit(cur, SC_EDIT_BARS, (int32_t)sc->bars + step);
            } else {
                club_cmd_song_scene_edit(cur, SC_EDIT_TRANS, (int32_t)sc->trans_fx + step);
            }
        } else {
            if (k == 0) {
                int ns = (club_song_cur_idx() + step + CLUB_NSONGS) % CLUB_NSONGS;
                ui.song_cursor = 0;
                club_cmd_song_select((uint8_t)ns);
            } else if (k == 1) {
                if (!sc->toy_on && step > 0) {
                    club_cmd_song_scene_edit(cur, SC_EDIT_TOYON, 1);
                } else {
                    int nt = (int)sc->toy_mode + step;
                    if (nt < 0 || nt >= CLUB_NTOY)
                        club_cmd_song_scene_edit(cur, SC_EDIT_TOYON, 0);
                    else {
                        club_cmd_song_scene_edit(cur, SC_EDIT_TOYON, 1);
                        club_cmd_song_scene_edit(cur, SC_EDIT_TOY, nt);
                    }
                }
            } else if (k == 2) {
                club_cmd_song_scene_edit(cur, SC_EDIT_FILL, d > 0 ? 1 : 0);
            } else {
                club_cmd_song_playmode(d > 0 ? SONG_PLAY_LOOP_SCENE : SONG_PLAY_CHAIN);
            }
        }
        song_mark_dirty(club_song_cur_idx());
        return;
    }
    project_mark_dirty();
}

/* ----------------------------------------------------- Overlay Drawing --- */
static void draw_bevel_card(int32_t x, int32_t y, int32_t w, int32_t h,
                            uint16_t fill, uint16_t hi, uint16_t lo, uint16_t border)
{
    if (w < 4 || h < 4) return;
    cv_rect(x + 1, y, w - 2, h, border);
    cv_rect(x, y + 1, w, h - 2, border);
    cv_rect(x + 1, y + 1, w - 2, h - 2, fill);
    cv_rect(x + 2, y + 1, w - 4, 1, hi);
    cv_rect(x + 2, y + h - 2, w - 4, 1, lo);
}

static void draw_top_hud(uint16_t c_bg, uint16_t c_line, uint16_t c_txt,
                         uint16_t c_cyan, uint16_t c_pink, uint16_t c_mint)
{
    uint16_t c_card = theme_col565(2);
    uint16_t c_mid  = theme_col565(3);
    uint16_t c_edge = theme_col565(5);
    char b[16];
    int i;
    cv_rect(0, 0, 240, 24, c_bg);
    cv_rect(0, 22, 240, 1, c_card);
    cv_rect(0, 23, 240, 1, c_line);

    if (g_vis.recording) {
        cv_rect(6, 7, 9, 9, c_pink);
        cv_pset(7, 8, c_txt);
    } else if (g_vis.playing) {
        cv_rect(6, 6, 2, 11, c_mint);
        cv_rect(8, 7, 2, 9, c_mint);
        cv_rect(10, 9, 2, 5, c_mint);
        cv_rect(12, 11, 2, 1, c_mint);
    } else {
        cv_rect(6, 7, 3, 9, c_txt);
        cv_rect(11, 7, 3, 9, c_txt);
    }
    club_fmt_int((int)g_proj.bpm, b);
    cv_text(18, 4, &FONT_B, b, c_txt);

    /* Pattern badge A-D or Song badge S1..16 */
    if (g_vis.song_mode) {
        char sb[5];
        sb[0] = 'S';
        club_fmt_int((int)g_vis.song_idx + 1, sb + 1);
        draw_bevel_card(46, 3, 24, 17, c_card, c_edge, c_bg, c_pink);
        cv_text(49, 5, &FONT_XS, sb, c_pink);
    } else {
        char pb[2] = {(char)('A' + (g_proj.pat_idx & 3u)), 0};
        draw_bevel_card(49, 3, 17, 17, c_card, c_edge, c_bg, c_line);
        cv_text(54, 4, &FONT_B, pb, c_cyan);
    }

    /* Active Chord Name centered */
    club_chord_name(g_vis.chord_root, g_vis.chord_qual, b);
    {
        int32_t w = text_w(&FONT_B, b);
        cv_text(112 - w / 2, 4, &FONT_B, b, c_cyan);
    }

    /* View / FILL! pill + 4 beat LEDs */
    {
        const char *vn = g_vis.fill_active ? "FILL!" :
                         (ui.view == VIEW_SEQ && ui.seq_page ? "EUCL" : VIEW_NAME[ui.view]);
        uint16_t pill_bg = g_vis.fill_active ? c_pink : c_card;
        uint16_t pill_tx = g_vis.fill_active ? C_WHITE : c_txt;
        int32_t vw = text_w(&FONT_XS, vn);
        draw_bevel_card(157, 3, 41, 17, pill_bg, c_mid, c_bg, g_vis.fill_active ? c_cyan : c_line);
        cv_text(157 + (41 - vw) / 2, 5, &FONT_XS, vn, pill_tx);
    }
    for (i = 0; i < 4; i++) {
        int cur_beat = (int)(g_vis.step >> 2);
        int active = (g_vis.playing && i == cur_beat);
        int lx = 201 + i * 9;
        cv_rect(lx, 7, 7, 8, c_line);
        cv_rect(lx + 1, 8, 5, 6, active ? (g_vis.fill_active ? c_pink : c_cyan) : c_card);
        if (active) cv_pset(lx + 2, 9, C_WHITE);
    }
}

static void draw_bottom_knobs(uint16_t c_bg, uint16_t c_line, uint16_t c_txt, uint16_t c_cyan, uint16_t c_pink)
{
    uint16_t c_card = theme_col565(2);
    uint16_t c_mid  = theme_col565(3);
    int k;
    cv_rect(0, 192, 240, 48, c_bg);
    cv_rect(0, 192, 240, 1, c_line);
    cv_rect(0, 193, 240, 1, c_card);
    for (k = 0; k < 4; k++) {
        knob_disp_t kd;
        int x0 = k * 60;
        int32_t w;
        get_knob_info(k, &kd);
        draw_bevel_card(x0 + 2, 195, 56, 43, c_card, c_mid, c_bg, c_line);
        w = text_w(&FONT_XS, kd.label);
        cv_text(x0 + 30 - w / 2, 198, &FONT_XS, kd.label, c_txt);
        {
            const felucca_font_t *vf = text_w(&FONT_S, kd.val) > 50 ? &FONT_XS : &FONT_S;
            int32_t vy = (vf == &FONT_XS) ? 213 : 211;
            w = text_w(vf, kd.val);
            cv_text(x0 + 30 - w / 2, vy, vf, kd.val, c_cyan);
        }
        cv_rect(x0 + 7, 230, 46, 5, c_line);
        cv_rect(x0 + 8, 231, 44, 3, c_bg);
        if (kd.pct > 0) {
            int bw = (44 * kd.pct) / 100;
            if (bw < 1) bw = 1;
            cv_rect(x0 + 8, 231, bw, 3, (k & 1) ? c_pink : c_cyan);
        }
    }
}

static void ui_overlay(int32_t sy, int32_t sh)
{
    uint16_t c_bg   = theme_col565(1);
    uint16_t c_card = theme_col565(2);
    uint16_t c_line = theme_col565(4);
    uint16_t c_txt  = theme_col565(40);
    uint16_t c_cyan = theme_col565(10);
    uint16_t c_mint = theme_col565(43);
    uint16_t c_pink = theme_col565(19);
    uint16_t c_teal = theme_col565(9);
    char buf[32];
    int i, j;

    if (ui.pure_pixel && ui.view == VIEW_HOME && !ui.help_on) {
        if (sy == 0) {
            club_chord_name(g_vis.chord_root, g_vis.chord_qual, buf);
            cv_rect(182, 6, 52, 18, c_bg);
            cv_text(188, 7, &FONT_S, buf, c_cyan);
        }
        return;
    }

    if (sy < 24)
        draw_top_hud(c_bg, c_line, c_txt, c_cyan, c_pink, c_mint);
    if (sy + sh > 192)
        draw_bottom_knobs(c_bg, c_line, c_txt, c_cyan, c_pink);

    /* Center Body (y = 24..191) */
    {
        uint16_t c_mid  = theme_col565(3);
        uint16_t c_edge = theme_col565(5);
        uint16_t c_ink  = theme_col565(0);

        if (ui.view == VIEW_HOME) {
            /* Subtle bottom-right bar neon badge if auto-fill is armed */
            if (g_proj.auto_fill && sy < 192 && sy + sh > 170) {
                cv_rect(4, 174, 58, 14, c_bg);
                cv_text(7, 175, &FONT_XS, "A-FILL", g_vis.fill_active ? c_pink : c_mint);
            }
        } else if (ui.view == VIEW_CHORD) {
            const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            draw_bevel_card(6, 26, 228, 22, c_card, c_mid, c_bg, c_line);
            cv_text(12, 29, &FONT_B, CLUB_PROGS[pt->prog_id].name, c_cyan);
            fmt_copy(CLUB_NOTE_NAMES[pt->key % 12u], buf, 4);
            cv_text(142, 31, &FONT_XS, buf, c_txt);
            cv_text(162, 31, &FONT_XS, CLUB_SCALE_NAMES[pt->scale], c_pink);

            for (i = 0; i < 4; i++) {
                int bx = 8 + i * 57;
                int by = 52;
                int active_bar = ((int)g_vis.active_cslot / 4) == i;
                const club_chord_slot_t *cs = &pt->chords[i * 4];
                draw_bevel_card(bx, by, 53, 46,
                                active_bar ? c_mid : c_card,
                                active_bar ? c_cyan : c_edge,
                                c_bg,
                                active_bar ? c_cyan : c_line);
                if (active_bar) cv_rect(bx + 2, by + 2, 49, 2, c_pink);
                if (cs->dur_beats > 0) {
                    club_chord_name(cs->root_pc, cs->qual, buf);
                    cv_text(bx + 5, by + 13, &FONT_B, buf, active_bar ? c_cyan : c_txt);
                } else {
                    cv_text(bx + 18, by + 13, &FONT_S, "--", c_line);
                }
                {
                    char bb[4] = {'B', (char)('1' + i), 0, 0};
                    cv_text(bx + 5, by + 32, &FONT_XS, bb, active_bar ? c_mint : c_txt);
                }
            }

            draw_bevel_card(6, 102, 228, 18, c_bg, c_line, c_ink, c_line);
            cv_text(12, 105, &FONT_XS, "STAB:", c_txt);
            cv_text(48, 105, &FONT_XS, CLUB_STAB_NAMES[pt->stab_style], c_cyan);
            cv_text(118, 105, &FONT_XS, "BASS:", c_txt);
            cv_text(154, 105, &FONT_XS, CLUB_BASS_STY_NAMES[pt->bass_style], c_pink);

            draw_bevel_card(6, 123, 228, 63, c_bg, c_line, c_ink, c_line);
            {
                static const uint8_t IS_BLK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
                static const uint8_t W_POS[12]  = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
                int wx = 12, wy = 127, kw = 13, kh = 54;
                int oct, pc;
                for (oct = 0; oct < 2; oct++) {
                    for (pc = 0; pc < 12; pc++) {
                        if (!IS_BLK[pc]) {
                            int wi = oct * 7 + W_POS[pc];
                            int kx = wx + wi * (kw + 2);
                            int hit = 0;
                            for (j = 0; j < (int)g_vis.chord_n; j++)
                                if ((g_vis.chord_notes[j] % 12u) == (uint8_t)pc) hit = 1;
                            cv_rect(kx, wy, kw, kh, hit ? c_cyan : c_txt);
                            cv_rect(kx, wy, kw, 1, c_edge);
                            cv_rect(kx, wy, 1, kh, c_edge);
                            cv_rect(kx, wy + kh - 3, kw, 3, hit ? c_pink : c_line);
                        }
                    }
                }
                for (oct = 0; oct < 2; oct++) {
                    for (pc = 0; pc < 12; pc++) {
                        if (IS_BLK[pc]) {
                            int wi = oct * 7 + W_POS[pc];
                            int kx = wx + wi * (kw + 2) + kw - 4;
                            int hit = 0;
                            for (j = 0; j < (int)g_vis.chord_n; j++)
                                if ((g_vis.chord_notes[j] % 12u) == (uint8_t)pc) hit = 1;
                            cv_rect(kx, wy, 9, 32, hit ? c_pink : c_ink);
                            cv_rect(kx, wy, 1, 32, c_line);
                            cv_rect(kx + 1, wy + 29, 7, 2, hit ? c_cyan : c_card);
                        }
                    }
                }
            }
        } else if (ui.view == VIEW_SEQ) {
            const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            if (ui.seq_page == 0) {
                draw_bevel_card(6, 26, 228, 19, c_card, c_mid, c_bg, c_line);
                cv_text(12, 28, &FONT_S, CLUB_GROOVE_NAMES[pt->groove_id], c_cyan);
                cv_text(122, 30, &FONT_XS, "LANE:", c_txt);
                cv_text(158, 30, &FONT_XS, CLUB_LANE_NAMES[ui.drum_lane], c_pink);
                cv_text(204, 30, &FONT_XS, "GRID", c_mint);

                for (i = 0; i < CLUB_NLANE; i++) {
                    int ry = 48 + i * 17;
                    int sel = (i == (int)ui.drum_lane);
                    int len = pt->euclid_len[i];
                    uint8_t cur_ls = g_vis.lane_step[i];
                    uint16_t lc = sel ? c_cyan : c_txt;
                    if (sel) cv_rect(4, ry + 1, 36, 13, c_card);
                    cv_text(6, ry + 2, &FONT_XS, CLUB_LANE_NAMES[i], lc);
                    for (j = 0; j < CLUB_NSTEPS; j++) {
                        int sx = 42 + j * 12 + (j / 4);
                        uint16_t pk = pt->drums[i][j];
                        uint8_t vel = DSTEP2_VEL(pk);
                        uint8_t has_plock = (DSTEP2_PROB(pk) || DSTEP2_COND(pk) || DSTEP2_RAT(pk) || DSTEP2_MICRO(pk));
                        int play_col = (j == (int)cur_ls && g_vis.playing);
                        int held_col = (sel && j == ui.held_step_key);
                        uint16_t col = (j >= len) ? c_ink : c_card;
                        if (j < len) {
                            if (vel == 1u) col = c_teal;
                            else if (vel == 2u) col = c_mint;
                            else if (vel == 3u) col = c_cyan;
                        }
                        if (play_col && vel == 0u) col = c_mid;
                        cv_rect(sx, ry + 1, 10, 13, col);
                        cv_rect(sx, ry + 1, 10, 1, (vel > 0u) ? c_edge : c_line);
                        if (has_plock && vel > 0u)
                            cv_rect(sx + 3, ry + 9, 4, 3, c_pink);
                        if (play_col)
                            cv_rect(sx, ry + 1, 10, 2, c_pink);
                        if (held_col)
                            cv_rect(sx, ry + 1, 10, 13, C_WHITE);
                    }
                }
                /* P-Lock Inspector Banner when holding W1..16! */
                if (ui.held_step_key >= 0) {
                    uint16_t pk = pt->drums[ui.drum_lane][ui.held_step_key & 15];
                    int pch = (int)DSTEP2_PITCH(pk) - (int)DSTEP_PITCH_NEUTRAL;
                    draw_bevel_card(24, 152, 192, 34, c_bg, c_pink, c_ink, c_pink);
                    cv_text(32, 156, &FONT_XS, "P-LOCK STEP", c_pink);
                    club_fmt_int(ui.held_step_key + 1, buf);
                    cv_text(118, 156, &FONT_XS, buf, c_cyan);
                    cv_text(146, 156, &FONT_XS, "PCH:", c_txt);
                    club_fmt_int(pch, buf);
                    cv_text(178, 156, &FONT_XS, buf, c_mint);
                    cv_text(32, 171, &FONT_XS, "TURN K1-4:PROB/COND/RAT/MIC", c_txt);
                }
            } else { /* EUCLID page */
                draw_bevel_card(6, 26, 228, 19, c_card, c_mid, c_bg, c_line);
                cv_text(12, 28, &FONT_S, "EUCLID:", c_cyan);
                cv_text(68, 28, &FONT_S, CLUB_LANE_NAMES[ui.drum_lane], c_pink);
                club_fmt_int((int)pt->euclid_pulses[ui.drum_lane], buf);
                cv_text(114, 28, &FONT_S, buf, c_mint);
                cv_text(132, 28, &FONT_S, "/", c_txt);
                club_fmt_int((int)pt->euclid_len[ui.drum_lane], buf);
                cv_text(142, 28, &FONT_S, buf, c_cyan);
                cv_text(176, 30, &FONT_XS, "POLY", c_mint);
                cv_text(112, 174, &FONT_XS, "BLK:LANE  SEQ:GRID", c_txt);
            }
        } else if (ui.view == VIEW_TOY) {
            draw_bevel_card(6, 26, 228, 20, c_card, c_mid, c_bg, c_line);
            cv_text(12, 28, &FONT_B, CLUB_TOY_NAMES[g_proj.toy_mode], c_cyan);
            cv_text(98, 30, &FONT_XS, CLUB_TOY_TGT_NAMES[g_proj.toy_target], c_pink);
            cv_text(146, 30, &FONT_XS, CLUB_TOY_QUANT_NAMES[g_proj.toy_quant], c_mint);
            cv_text(196, 30, &FONT_XS, g_proj.toy_on ? (ui.toy_page ? "P2" : "ON") : "OFF",
                    g_proj.toy_on ? c_mint : c_pink);

            {
                static const char *const TOY_HINT[CLUB_NTOY] = {
                    "W-KEYS:DROP BALL  BLK:KICK  ARP:P2",
                    "W-KEYS:TOGGLE RING BLK:REV  ARP:P2",
                    "W-KEYS:INJECT NOTE BLK:FLIP ARP:P2",
                    "W-KEYS:DROP BALL  BLK:FLIPR ARP:P2",
                    "W-KEYS:STAMP GLIDR BLK:STEP ARP:P2"
                };
                cv_text(10, 174, &FONT_XS, TOY_HINT[g_proj.toy_mode], c_txt);
            }
        } else if (ui.view == VIEW_SOUND) {
            draw_bevel_card(6, 26, 228, 21, c_card, c_mid, c_bg, c_line);
            cv_text(12, 28, &FONT_B, TRK_SHORT[ui.cur_trk], c_mint);
            if (ui.cur_trk == TRK_STAB)
                cv_text(74, 28, &FONT_B, club_key_patch_name(g_proj.key_patch), c_cyan);
            else if (ui.cur_trk == TRK_TOY)
                cv_text(74, 28, &FONT_B, club_key_patch_name(g_proj.toy_patch), c_cyan);
            else if (ui.cur_trk == TRK_BASS)
                cv_text(74, 28, &FONT_B, club_bass_patch_name(g_proj.bass_patch), c_cyan);
            else
                cv_text(74, 28, &FONT_B, CLUB_KIT_NAMES[g_proj.drum_kit], c_cyan);

            for (i = 0; i < CLUB_NTRACK; i++) {
                int mx = 14 + i * 55;
                int sel = (i == (int)ui.cur_trk);
                int muted = (g_proj.track_mute >> i) & 1;
                int vh = (int)g_proj.track_vol[i] * 86 / 100;
                draw_bevel_card(mx, 54, 44, 98, c_card, sel ? c_cyan : c_mid, c_bg, sel ? c_cyan : c_line);
                for (j = 0; j < 4; j++) {
                    int ty = 68 + j * 20;
                    cv_rect(mx + 2, ty, 3, 1, c_line);
                    cv_rect(mx + 39, ty, 3, 1, c_line);
                }
                if (vh > 0) {
                    cv_rect(mx + 7, 146 - vh, 30, vh, muted ? c_line : (sel ? c_pink : c_cyan));
                    cv_rect(mx + 5, 146 - vh, 34, 4, muted ? c_mid : c_txt);
                }
                cv_text(mx + 6, 156, &FONT_XS, TRK_SHORT[i], sel ? c_cyan : c_txt);
                if (muted) cv_text(mx + 10, 96, &FONT_XS, "MUTE", c_pink);
            }
            cv_text(10, 174, &FONT_XS, "ALGO:TRK  EDIT+W1-4:MUTE  W5-7:KEYMD", c_txt);
        } else if (ui.view == VIEW_FX) {
            draw_bevel_card(6, 26, 228, 21, c_card, c_mid, c_bg, c_line);
            cv_text(12, 28, &FONT_B, "MIDNIGHT DJ DECK", c_cyan);
            cv_text(152, 30, &FONT_XS, club_amb_name(g_proj.amb_type), c_mint);
            cv_text(214, 30, &FONT_XS, ui.fx_page ? "P2" : "P1", c_pink);

            for (i = 0; i < CLUB_NPUNCH_FX; i++) {
                int px = 4 + i * 29;
                int on = (g_vis.punch_mask >> i) & 1;
                int32_t tw = text_w(&FONT_XS, CLUB_PUNCH_NAMES[i]);
                draw_bevel_card(px, 166, 27, 19,
                                on ? c_pink : c_card,
                                on ? c_cyan : c_edge,
                                c_bg,
                                on ? c_cyan : c_line);
                cv_text(px + (27 - tw) / 2, 169, &FONT_XS, CLUB_PUNCH_NAMES[i], on ? C_WHITE : c_txt);
            }
        } else { /* VIEW_SONG: Club Scene Arranger Timeline */
            const club_song_t *s = club_song_cur();
            uint8_t cur = ui.song_cursor < s->n_scenes ? ui.song_cursor : 0u;
            int start = (int)cur - 1;
            if (start < 0) start = 0;
            if (start + 4 > (int)s->n_scenes && s->n_scenes >= 4) start = (int)s->n_scenes - 4;

            /* Top Song Header */
            draw_bevel_card(6, 26, 228, 20, c_card, c_mid, c_bg, c_line);
            cv_text(12, 28, &FONT_S, s->name, c_cyan);
            {
                char sb[16];
                sb[0] = 'B';
                club_fmt_int((int)g_vis.scene_bar + 1, sb + 1);
                {
                    int ln = 0; while (sb[ln]) ln++;
                    sb[ln++] = '/';
                    club_fmt_int((int)(g_vis.scene_bars ? g_vis.scene_bars : 1), sb + ln);
                }
                cv_text(114, 30, &FONT_XS, sb, c_mint);
            }
            cv_text(158, 30, &FONT_XS,
                    g_vis.song_play_mode == SONG_PLAY_LOOP_SCENE ? "LOCK" : "CHAIN",
                    g_vis.song_play_mode == SONG_PLAY_LOOP_SCENE ? c_pink : c_txt);
            cv_text(212, 30, &FONT_XS, ui.song_page ? "P2" : "P1", c_pink);

            /* 4 Visible Scene Cards (53px wide each) */
            for (i = 0; i < 4; i++) {
                int si = start + i;
                int bx = 8 + i * 57;
                int by = 52;
                if (si >= (int)s->n_scenes) {
                    draw_bevel_card(bx, by, 53, 108, c_bg, c_line, c_ink, c_line);
                    cv_text(bx + 18, by + 46, &FONT_S, "--", c_line);
                    continue;
                }
                {
                    const club_scene_t *sc = &s->sc[si];
                    int is_play = (g_vis.song_mode && si == (int)g_vis.scene_idx);
                    int is_cur  = (si == (int)cur);
                    int is_q    = (si == (int)g_vis.song_queued_scene);
                    uint16_t bd = is_play ? c_cyan : (is_cur ? c_pink : c_line);
                    char hdr[8];
                    draw_bevel_card(bx, by, 53, 108, is_play ? c_mid : c_card,
                                    is_play ? c_cyan : c_edge, c_bg, bd);
                    if (is_play) {
                        int pw = ((int)g_vis.scene_bar + 1) * 49 / (sc->bars ? (int)sc->bars : 1);
                        if (pw < 2) pw = 2;
                        cv_rect(bx + 2, by + 2, pw, 2, c_cyan);
                    }
                    club_fmt_int(si + 1, hdr);
                    {
                        int ln = 0; while (hdr[ln]) ln++;
                        hdr[ln++] = ' ';
                        hdr[ln++] = (char)('A' + (sc->pat_idx & 3u));
                        hdr[ln] = 0;
                    }
                    cv_text(bx + 5, by + 7, &FONT_S, hdr, is_play ? c_cyan : (is_cur ? c_pink : c_txt));
                    if (is_q) cv_text(bx + 37, by + 9, &FONT_XS, ">>", c_mint);

                    /* 4-Track Mute Matrix Bars: STAB, TOY, BASS, DRUM */
                    for (j = 0; j < 4; j++) {
                        int my = by + 28 + j * 12;
                        int unmuted = !((sc->mute_mask >> j) & 1u);
                        uint16_t mc = unmuted ? (j == 0 ? c_cyan : (j == 1 ? c_mint : (j == 2 ? c_teal : c_pink))) : c_bg;
                        cv_rect(bx + 6, my, 41, 8, mc);
                        if (!unmuted) cv_rect(bx + 6, my + 3, 41, 2, c_line);
                        cv_text(bx + 8, my - 1, &FONT_XS, TRK_SHORT[j], unmuted ? c_ink : c_line);
                    }

                    /* Bars & Toy / Transition footer */
                    club_fmt_int((int)sc->bars, hdr);
                    {
                        int ln = 0; while (hdr[ln]) ln++;
                        hdr[ln++] = 'B'; hdr[ln] = 0;
                    }
                    cv_text(bx + 5, by + 78, &FONT_XS, hdr, c_txt);
                    if (sc->fill_exit) cv_text(bx + 26, by + 78, &FONT_XS, "FIL", c_pink);
                    if (sc->trans_fx != TRANS_NONE)
                        cv_text(bx + 5, by + 92, &FONT_XS, CLUB_TRANS_NAMES[sc->trans_fx], c_mint);
                    else if (sc->toy_on)
                        cv_text(bx + 5, by + 92, &FONT_XS, CLUB_TOY_NAMES[sc->toy_mode], c_cyan);
                }
            }

            cv_text(6, 170, &FONT_XS, "W1-16:JUMP B1-4:MUTE LFO:AUTO SEQ:P2", c_txt);
        }
    }

    if (ui.help_on) {
        cv_rect(10, 26, 220, 162, c_bg);
        cv_rect(10, 26, 220, 2, c_cyan);
        cv_rect(10, 186, 220, 2, c_pink);
        cv_text(20, 32, &FONT_B, "MIDNIGHT CLUB", c_cyan);
        cv_text(18, 52, &FONT_XS, "HOME x2:BAR ART   GLO:THEME", c_txt);
        cv_text(18, 67, &FONT_XS, "SEL:CHRD/BASS     SEQ:GRID/EUCLID", c_txt);
        cv_text(18, 82, &FONT_XS, "ARP:5 CREATIVE TOYS (TOMBOLA..)", c_cyan);
        cv_text(18, 97, &FONT_XS, "ENV:HOLD FILL  x2:AUTO-FILL", c_pink);
        cv_text(18, 112, &FONT_XS, "LFO:MUTATE     LFO+ENV:NEW JAM", c_mint);
        cv_text(18, 127, &FONT_XS, "FX+W1-8:PUNCH  SEQ HOLD W:P-LOCK", c_txt);
        cv_text(18, 142, &FONT_XS, "EDIT+W1-4:MUTE SAVE:SAVE(3S RST)", c_txt);
        cv_text(18, 158, &FONT_XS, "OCT-+OCT+ 5S: FIRMWARE UPDATE", c_pink);
    } else if (plat_ms() < ui.msg_until_ms) {
        cv_rect(36, 86, 168, 44, c_bg);
        cv_rect(36, 86, 168, 2, c_cyan);
        cv_rect(36, 128, 168, 2, c_pink);
        {
            int32_t w = text_w(&FONT_B, ui.msg_title);
            cv_text(120 - w / 2, 92, &FONT_B, ui.msg_title, c_cyan);
            w = text_w(&FONT_S, ui.msg_sub);
            cv_text(120 - w / 2, 110, &FONT_S, ui.msg_sub, c_txt);
        }
    }
}

/* ----------------------------------------------------- Input Handling --- */
static void handle_keys_and_buttons(void)
{
    uint32_t btns = plat_buttons();
    uint32_t keys = plat_keys();
    uint32_t pressed = btns & ~ui.prev_btns;
    uint32_t released = ui.prev_btns & ~btns;
    uint32_t now = plat_ms();
    uint32_t pkt;
    int i;

    while (plat_midi_in(&pkt))
        club_cmd_midi_pkt(pkt);

    if (pressed & (1u << B_PLAY))
        club_cmd_play(!g_vis.playing);
    if (pressed & (1u << B_REC)) {
        club_cmd_rec(!g_vis.recording);
        ui_toast(g_vis.recording ? "REC OFF" : "LIVE REC", "PLAY CHORDS", 900u);
    }
    if (pressed & (1u << B_HOME)) {
        ui.home_down_ms = now;
        if (ui.view != VIEW_HOME) {
            ui.view = VIEW_HOME;
            ui.pure_pixel = 0;
        } else if (now - ui.home_tap_ms < 350u) {
            ui.pure_pixel ^= 1u;
        }
        ui.home_tap_ms = now;
    }
    if ((btns & (1u << B_HOME)) && !ui.help_on && (now - ui.home_down_ms) > 550u)
        ui.help_on = 1;
    if (released & (1u << B_HOME))
        ui.help_on = 0;

    if (pressed & (1u << B_SEL)) ui.view = VIEW_CHORD;
    if (pressed & (1u << B_SEQ)) {
        ui.seq_down_ms = now;
        ui.seq_hold_done = 0;
        if (btns & (1u << B_SEL)) {
            ui.view = VIEW_SONG;
            ui.seq_hold_done = 1;
            club_cmd_song_mode(1);
            ui_toast("SONG MODE", club_song_cur()->name, 850u);
        } else if (ui.view == VIEW_SONG) {
            ui.song_page ^= 1u;
        } else if (ui.view == VIEW_SEQ) {
            ui.seq_page ^= 1u;
        } else {
            ui.view = VIEW_SEQ;
        }
    }
    if ((btns & (1u << B_SEQ)) && !ui.seq_hold_done && (now - ui.seq_down_ms) > 380u) {
        ui.seq_hold_done = 1;
        if (ui.view == VIEW_SONG && g_vis.song_mode) {
            club_cmd_song_mode(0);
            ui.view = VIEW_SEQ;
            ui_toast("PATTERN MODE", "EXITED SONG", 800u);
        } else {
            club_cmd_song_mode(1);
            ui.view = VIEW_SONG;
            ui_toast("SONG MODE", club_song_cur()->name, 850u);
        }
    }
    if (pressed & (1u << B_ARP)) {
        if (ui.view == VIEW_TOY) ui.toy_page ^= 1u;
        else ui.view = VIEW_TOY;
    }
    if (pressed & (1u << B_EDIT)) ui.view = VIEW_SOUND;
    if (pressed & (1u << B_FX)) {
        if (ui.view == VIEW_FX) ui.fx_page ^= 1u;
        else ui.view = VIEW_FX;
    }
    if (pressed & (1u << B_GLO)) {
        uint8_t nt = (uint8_t)((g_proj.theme + 1u) % CLUB_NTHEME);
        club_cmd_set(CP_THEME, nt);
        ui_toast("THEME", CLUB_THEME_NAME[nt], 900u);
        project_mark_dirty();
    }

    /* ENV = Live Fill (hold), double-tap = Auto-Fill toggle (EDIT+ENV in SONG = Undo) */
    if (pressed & (1u << B_ENV)) {
        if (ui.view == VIEW_SONG && (btns & (1u << B_EDIT))) {
            club_cmd_song_undo();
            ui_toast("SONG", "UNDO", 700u);
        } else if (btns & (1u << B_LFO)) {
            club_cmd_inspire(-1);
            ui_toast("NEW JAM", CLUB_TOY_NAMES[g_proj.toy_mode], 1000u);
            project_mark_dirty();
        } else {
            club_cmd_fill(1);
            if (now - ui.env_tap_ms < 350u) {
                club_cmd_set(CP_AUTO_FILL, !g_proj.auto_fill);
                ui_toast("AUTO-FILL", g_proj.auto_fill ? "OFF" : "BAR 4 ON", 850u);
                project_mark_dirty();
            }
            ui.env_tap_ms = now;
        }
    }
    if (released & (1u << B_ENV))
        club_cmd_fill(0);

    /* LFO = Mutate Track (or in SONG: Auto-Arrange full Club Set!) */
    if (pressed & (1u << B_LFO)) {
        if (ui.view == VIEW_SONG) {
            club_cmd_song_auto_arrange();
            ui.song_cursor = 0;
            song_mark_dirty(club_song_cur_idx());
            ui_toast("AUTO-ARRANGE", "8 CLUB SCENES!", 950u);
        } else if (btns & (1u << B_ENV)) {
            club_cmd_inspire(-1);
            ui_toast("NEW JAM", CLUB_TOY_NAMES[g_proj.toy_mode], 1000u);
        } else {
            club_cmd_inspire((int)ui.cur_trk);
            ui_toast("MUTATE", TRK_SHORT[ui.cur_trk], 800u);
        }
        project_mark_dirty();
    }

    if (pressed & (1u << B_SAVE)) {
        ui.save_down_ms = now;
        ui.save_reset_done = 0;
    }
    if ((btns & (1u << B_SAVE)) && !ui.save_reset_done && (now - ui.save_down_ms) > 3000u) {
        club_proj_t def;
        ui.save_reset_done = 1;
        club_proj_defaults(&def);
        club_dsp_load_proj(&def);
        project_save_now();
        ui_toast("FACTORY", "RESET DONE", 1300u);
    }
    if ((released & (1u << B_SAVE)) && !ui.save_reset_done) {
        project_save_now();
        ui_toast("PROJECT", "SAVED!", 900u);
    }

    if ((pressed & (1u << B_OCTDN)) && !(btns & (1u << B_OCTUP))) {
        if (ui.view == VIEW_SEQ) ui.drum_lane = (uint8_t)((ui.drum_lane + CLUB_NLANE - 1u) % CLUB_NLANE);
        else club_cmd_set(CP_OCTAVE, (int32_t)g_proj.octave_off - 1);
    }
    if ((pressed & (1u << B_OCTUP)) && !(btns & (1u << B_OCTDN))) {
        if (ui.view == VIEW_SEQ) ui.drum_lane = (uint8_t)((ui.drum_lane + 1u) % CLUB_NLANE);
        else club_cmd_set(CP_OCTAVE, (int32_t)g_proj.octave_off + 1);
    }

    /* Encoders */
    for (i = 0; i < 4; i++) {
        int32_t d = plat_enc(EN_K1 + i);
        if (d) adjust_knob(i, d);
    }
    {
        int32_t ds = plat_enc(EN_SELECT);
        int32_t da = plat_enc(EN_ALGO);
        int32_t dp = plat_enc(EN_PRESET);
        if (ds) {
            if (ui.view == VIEW_SEQ && ui.seq_page == 0 && ui.held_step_key >= 0) {
                /* SELECT adjusts step pitch offset -3..+4 while holding step key! */
                const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
                uint8_t s = (uint8_t)(ui.held_step_key & 15);
                uint16_t pk = pt->drums[ui.drum_lane][s];
                int pch = (int)DSTEP2_PITCH(pk) + (ds > 0 ? 1 : -1);
                if (pch < 0) pch = 0;
                if (pch > 7) pch = 7;
                club_cmd_set_drum_step(ui.drum_lane, s,
                    DSTEP2_PACK(DSTEP2_VEL(pk) ? DSTEP2_VEL(pk) : 2u, DSTEP2_PROB(pk),
                                DSTEP2_COND(pk), DSTEP2_RAT(pk), DSTEP2_MICRO(pk), (uint8_t)pch));
                ui.plock_edited = 1;
                project_mark_dirty();
            } else if (ui.view == VIEW_SEQ) {
                ui.drum_lane = (uint8_t)(((int)ui.drum_lane + (ds > 0 ? 1 : -1) + CLUB_NLANE) % CLUB_NLANE);
            } else if (ui.view == VIEW_SONG) {
                int nn = (int)club_song_cur()->n_scenes + (ds > 0 ? 1 : -1);
                club_cmd_song_scene_edit(ui.song_cursor, SC_EDIT_NSCENES, nn);
                song_mark_dirty(club_song_cur_idx());
            } else {
                club_cmd_set(CP_BPM, (int32_t)g_proj.bpm + ds);
                project_mark_dirty();
            }
        }
        if (da)
            ui.cur_trk = (uint8_t)(((int)ui.cur_trk + (da > 0 ? 1 : -1) + CLUB_NTRACK) % CLUB_NTRACK);
        if (dp) {
            int step = dp > 0 ? 1 : -1;
            const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            if (btns & (1u << B_ENV)) {
                int nf = ((int)pt->fill_macro + step + CLUB_NFILL) % CLUB_NFILL;
                club_cmd_set(CP_FILL_MACRO, nf);
                ui_toast("FILL MACRO", CLUB_FILL_NAMES[nf], 800u);
            } else if (ui.view == VIEW_CHORD || ui.view == VIEW_HOME) {
                int np = ((int)pt->prog_id + step + CLUB_NPROG) % CLUB_NPROG;
                club_cmd_load_prog((uint8_t)np);
                ui_toast("PROG", CLUB_PROGS[np].name, 800u);
            } else if (ui.view == VIEW_SEQ) {
                int ng = ((int)pt->groove_id + step + CLUB_NGROOVE) % CLUB_NGROOVE;
                club_cmd_load_groove((uint8_t)ng);
                ui_toast("GROOVE", CLUB_GROOVE_NAMES[ng], 800u);
            } else if (ui.view == VIEW_TOY) {
                int nt = ((int)g_proj.toy_mode + step + CLUB_NTOY) % CLUB_NTOY;
                club_cmd_set(CP_TOY_MODE, nt);
                ui_toast("TOYBOX", CLUB_TOY_NAMES[nt], 800u);
            } else if (ui.view == VIEW_SOUND) {
                adjust_knob(0, step);
            } else {
                int na = ((int)g_proj.amb_type + step + CLUB_NAMB) % CLUB_NAMB;
                club_cmd_set(CP_AMB_TYPE, na);
                ui_toast("AMBIENCE", club_amb_name(na), 800u);
            }
            project_mark_dirty();
        }
    }

    /* Hold FX + white keys 0..7 = Punch-In FX */
    if (btns & (1u << B_FX)) {
        uint8_t pm = 0;
        for (i = 0; i < CLUB_NPUNCH_FX; i++)
            if (keys & (1u << WHITE_K[i])) pm |= (uint8_t)(1u << i);
        if (btns & (1u << B_SAVE)) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            uint8_t lm = 0;
            for (i = 0; i < CLUB_NPUNCH_FX; i++)
                if (k_edge & (1u << WHITE_K[i])) lm |= (uint8_t)(1u << i);
            if (lm) club_cmd_punch_fx(lm, 1);
        } else if (pm != ui.punch_hold_mask) {
            ui.punch_hold_mask = pm;
            club_cmd_punch_fx(pm, 0);
        }
    } else {
        if (ui.punch_hold_mask) {
            ui.punch_hold_mask = 0;
            club_cmd_punch_fx(0, 0);
        }

        if (btns & (1u << B_SEL)) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            for (i = 0; i < 16; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    club_cmd_load_prog((uint8_t)i);
                    ui_toast("PROG", CLUB_PROGS[i].name, 900u);
                    project_mark_dirty();
                }
            }
        } else if (btns & (1u << B_SEQ)) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            for (i = 0; i < 4; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    char pb[2] = {(char)('A' + i), 0};
                    club_cmd_set(CP_PAT, i);
                    ui_toast("PATTERN", pb, 700u);
                }
            }
        } else if (btns & (1u << B_EDIT)) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            for (i = 0; i < 4; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    uint8_t nm = (uint8_t)(g_proj.track_mute ^ (1u << i));
                    club_cmd_set(CP_MUTE_MASK, nm);
                    ui_toast(TRK_SHORT[i], (nm & (1u << i)) ? "MUTED" : "UNMUTED", 700u);
                }
            }
            for (i = 0; i < CLUB_NKEYMODE; i++) {
                if (k_edge & (1u << WHITE_K[4 + i])) {
                    club_cmd_set(CP_KEY_MODE, i);
                    ui_toast("KEY MODE", KEYMODE_SHORT[i], 800u);
                }
            }
        } else if (btns & (1u << B_LFO)) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            for (i = 0; i < 4; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    club_cmd_inspire(i);
                    ui_toast("MUTATE", TRK_SHORT[i], 800u);
                    project_mark_dirty();
                }
            }
        } else if (ui.view == VIEW_SEQ) {
            /* Step Sequencer: hold W1..16 + turn K1..4 = P-Lock; tap = cycle vel! */
            uint32_t k_edge = (keys & ~ui.prev_keys);
            uint32_t k_rel  = (ui.prev_keys & ~keys);
            const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            for (i = 0; i < 16; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    ui.held_step_key = (int8_t)i;
                    ui.plock_edited = 0;
                }
                if ((k_rel & (1u << WHITE_K[i])) && ui.held_step_key == i) {
                    if (!ui.plock_edited) {
                        uint16_t cur = pt->drums[ui.drum_lane][i];
                        uint8_t v = DSTEP2_VEL(cur), nv = 0u;
                        if (v == 0u) nv = 2u;
                        else if (v == 2u) nv = 3u;
                        else if (v == 3u) nv = 1u;
                        else nv = 0u;
                        club_cmd_set_drum_step(ui.drum_lane, (uint8_t)i,
                            DSTEP2_PACK(nv, DSTEP2_PROB(cur), DSTEP2_COND(cur),
                                        DSTEP2_RAT(cur), DSTEP2_MICRO(cur), DSTEP2_PITCH(cur)));
                        project_mark_dirty();
                    }
                    ui.held_step_key = -1;
                }
            }
            for (i = 0; i < CLUB_NLANE; i++) {
                if (k_edge & (1u << BLACK_K[i])) {
                    ui.drum_lane = (uint8_t)i;
                    club_cmd_live_drum((uint8_t)i, 112);
                }
            }
        } else if (ui.view == VIEW_TOY) {
            /* Creative Toybox Direct Play on all 27 keys! */
            uint32_t k_edge = (keys & ~ui.prev_keys);
            for (i = 0; i < 16; i++) {
                if (k_edge & (1u << WHITE_K[i]))
                    club_cmd_toy_key((uint8_t)i, 0);
            }
            for (i = 0; i < 11; i++) {
                if (k_edge & (1u << BLACK_K[i]))
                    club_cmd_toy_key((uint8_t)i, 1);
            }
        } else if (ui.view == VIEW_SONG) {
            uint32_t k_edge = (keys & ~ui.prev_keys);
            const club_song_t *s = club_song_cur();
            uint8_t cur = ui.song_cursor < s->n_scenes ? ui.song_cursor : 0u;
            for (i = 0; i < 16; i++) {
                if (k_edge & (1u << WHITE_K[i])) {
                    if (btns & (1u << B_SAVE)) {
                        club_cmd_song_scene_edit(cur, SC_EDIT_DUP, 0);
                        song_mark_dirty(club_song_cur_idx());
                        ui_toast("SCENE", "DUPLICATED", 700u);
                    } else if (i < (int)s->n_scenes) {
                        ui.song_cursor = (uint8_t)i;
                        club_cmd_song_jump((uint8_t)i, 0);
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                if (k_edge & (1u << BLACK_K[i])) {
                    uint8_t nm = (uint8_t)(s->sc[cur].mute_mask ^ (1u << i));
                    club_cmd_song_scene_edit(cur, SC_EDIT_MUTE, nm);
                    song_mark_dirty(club_song_cur_idx());
                }
            }
            if (k_edge & (1u << BLACK_K[4])) {
                club_cmd_song_scene_edit(cur, SC_EDIT_FILL, !s->sc[cur].fill_exit);
                song_mark_dirty(club_song_cur_idx());
            }
            if (k_edge & (1u << BLACK_K[5])) {
                uint8_t pm = g_vis.song_play_mode == SONG_PLAY_LOOP_SCENE ? SONG_PLAY_CHAIN : SONG_PLAY_LOOP_SCENE;
                club_cmd_song_playmode(pm);
                ui_toast("SONG", pm == SONG_PLAY_LOOP_SCENE ? "LOCK SCENE" : "CHAIN MODE", 700u);
            }
        } else {
            /* Musical Performance Keyboard (CHORD / SCALE / DRUMPAD) */
            uint32_t ch = keys ^ ui.prev_keys;
            const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
            if (g_proj.key_mode == KEYMODE_CHORD) {
                for (i = 0; i < 11; i++) {
                    if ((ch & (1u << BLACK_K[i])) && (keys & (1u << BLACK_K[i]))) {
                        if (i == 10) ui.latched_qual = -1;
                        else ui.latched_qual = (int8_t)i;
                    }
                }
            }
            for (i = 0; i < 16; i++) {
                uint32_t bit = 1u << WHITE_K[i];
                if (ch & bit) {
                    int down = (keys & bit) != 0u;
                    if (g_proj.key_mode == KEYMODE_CHORD) {
                        if (down) {
                            uint8_t r_pc, qual;
                            club_diatonic_chord(pt->key, pt->scale, i, &r_pc, &qual);
                            if (ui.latched_qual >= 0) qual = (uint8_t)ui.latched_qual;
                            club_cmd_live_chord(1, r_pc, qual, 100);
                        } else if ((keys & 0x07FFFFFFu) == 0u) {
                            club_cmd_live_chord(0, 0, 0, 0);
                        }
                    } else if (g_proj.key_mode == KEYMODE_DRUM) {
                        if (down) club_cmd_live_drum((uint8_t)(i % CLUB_NLANE), 114);
                    } else {
                        int base_oct = 2 + (int)g_proj.octave_off;
                        uint8_t m = club_scale_degree_midi(pt->key, pt->scale, i, base_oct);
                        club_cmd_live_note((uint8_t)i, down, m, 98);
                    }
                }
            }
            if (g_proj.key_mode == KEYMODE_SCALE) {
                for (i = 0; i < 11; i++) {
                    uint32_t bit = 1u << BLACK_K[i];
                    if (ch & bit) {
                        int down = (keys & bit) != 0u;
                        uint8_t m = (uint8_t)(48 + ((int)g_proj.octave_off * 12) + (int)BLACK_K[i]);
                        club_cmd_live_note((uint8_t)(30 + i), down, m, 90);
                    }
                }
            }
        }
    }

    if (ui.view != VIEW_SEQ) ui.held_step_key = -1;
    ui.prev_btns = btns;
    ui.prev_keys = keys;
}

static void update_leds(void)
{
    uint32_t b = 0, k = 0, db = 0, dk = 0;
    int i;

    if (ui.view == VIEW_HOME) b |= 1u << B_HOME;
    else if (ui.view == VIEW_CHORD) b |= 1u << B_SEL;
    else if (ui.view == VIEW_SEQ) b |= 1u << B_SEQ;
    else if (ui.view == VIEW_TOY) b |= 1u << B_ARP;
    else if (ui.view == VIEW_SOUND) b |= 1u << B_EDIT;
    else if (ui.view == VIEW_FX) b |= 1u << B_FX;
    else if (ui.view == VIEW_SONG) b |= 1u << B_SEQ;
    if (g_vis.song_mode && ui.view != VIEW_SONG) db |= 1u << B_SEQ;

    if (g_vis.playing) b |= 1u << B_PLAY;
    if (g_vis.recording) b |= 1u << B_REC;
    if (g_vis.fill_active) b |= 1u << B_ENV;
    else if (g_proj.auto_fill) db |= 1u << B_ENV;
    if (g_proj.toy_on) db |= 1u << B_ARP;
    db |= (1u << B_GLO) | (1u << B_LFO) | (1u << B_SAVE);

    if (ui.view == VIEW_SEQ) {
        const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
        uint8_t cur_ls = g_vis.lane_step[ui.drum_lane];
        for (i = 0; i < 16; i++) {
            if (DSTEP2_VEL(pt->drums[ui.drum_lane][i]))
                dk |= 1u << WHITE_K[i];
        }
        if (g_vis.playing)
            k |= 1u << WHITE_K[cur_ls & 15u];
        k |= 1u << BLACK_K[ui.drum_lane & 7u];
    } else if (ui.view == VIEW_TOY) {
        const club_toy_vis_t *tv = &g_vis.toy;
        if (tv->mode == TOY_TURING) {
            for (i = 0; i < 16; i++)
                if (tv->tur_reg & (1u << i)) dk |= 1u << WHITE_K[i];
        } else if (tv->mode == TOY_ORBIT) {
            for (i = 0; i < CLUB_ORBIT_RINGS; i++) {
                if (tv->orb_active & (1u << i)) dk |= 1u << WHITE_K[i];
                if (tv->orb_flash & (1u << i)) k |= 1u << WHITE_K[i];
            }
        } else if (tv->mode == TOY_CELLS) {
            for (i = 0; i < 8; i++)
                if (tv->cel_grid[i] & (1u << (tv->cel_col & 7u))) dk |= 1u << WHITE_K[i];
            k |= 1u << WHITE_K[8 + (tv->cel_col & 7u)];
        } else if (tv->mode == TOY_PINBALL) {
            for (i = 0; i < 8; i++)
                if (tv->pin_pocket_flash & (1u << i)) k |= 1u << WHITE_K[i * 2];
        } else {
            if (tv->hit_flash)
                k |= 1u << WHITE_K[tv->last_midi % 16u];
        }
    } else if (ui.view == VIEW_SONG) {
        const club_song_t *s = club_song_cur();
        uint8_t cur = ui.song_cursor < s->n_scenes ? ui.song_cursor : 0u;
        for (i = 0; i < 16 && i < (int)s->n_scenes; i++)
            dk |= 1u << WHITE_K[i];
        if (g_vis.scene_idx < 16u)
            k |= 1u << WHITE_K[g_vis.scene_idx];
        for (i = 0; i < 4; i++)
            if (!((s->sc[cur].mute_mask >> i) & 1u)) k |= 1u << BLACK_K[i];
    } else {
        for (i = 0; i < (int)g_vis.chord_n; i++) {
            uint8_t pc = g_vis.chord_notes[i] % 12u;
            int wi;
            for (wi = 0; wi < 16; wi++)
                if ((WHITE_K[wi] + 5) % 12 == (int)pc) dk |= 1u << WHITE_K[wi];
        }
        if (ui.latched_qual >= 0 && ui.latched_qual < 10)
            k |= 1u << BLACK_K[ui.latched_qual];
    }

    plat_play_red(g_vis.recording);
    plat_glow(1);
    plat_leds_dim(db, dk);
    plat_leds(b, k);
}

/* ----------------------------------------------------- Public Lifecycle --- */
static void ui_init(void)
{
    uint32_t i;
    uint8_t *p = (uint8_t *)&ui;
    for (i = 0; i < sizeof ui; i++) p[i] = 0;
    ui.latched_qual = -1;
    ui.held_step_key = -1;
    px_set_theme(g_proj.theme);
    px_build_bar_bg();
    ui_toast("MIDNIGHT CLUB", "2-STEP + TOYBOX", 900u);
}

static void ui_input_only(void)
{
    handle_keys_and_buttons();
    project_autosave_tick();
}

static void ui_frame(void)
{
    handle_keys_and_buttons();
    project_autosave_tick();

    if (g_proj.theme != px_cur_theme) {
        px_set_theme(g_proj.theme);
        px_build_bar_bg();
    }

    if (ui.view == VIEW_HOME) {
        px_draw_bar_scene(ui.frame, ui.pure_pixel);
    } else if (ui.view == VIEW_SEQ && ui.seq_page == 1) {
        px_draw_euclid_canvas(ui.drum_lane, &g_proj.pat[g_proj.pat_idx & 3u]);
    } else if (ui.view == VIEW_TOY) {
        px_draw_toy_canvas(ui.frame);
    } else if (ui.view == VIEW_FX) {
        px_draw_dj_deck(ui.frame);
    } else {
        px_draw_subview_bg();
    }

    px_blit_screen(ui_overlay);
    update_leds();
    ui.frame++;
}
