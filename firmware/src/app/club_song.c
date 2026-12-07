/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club Song Mode: 16 Club Scene Arranger Songs + 4 Presets + 8-Level Undo/Redo. */
#include "club_song.h"

_Static_assert(sizeof(club_scene_t) == 16u, "club_scene_t must be 16 bytes");
_Static_assert(sizeof(club_song_t) == 2048u, "club_song_t must be exactly 2048 bytes");

const char *const CLUB_TRANS_NAMES[CLUB_NTRANS] = {
    "NONE", "HPF^", "LPFv", "DUB!", "CUT "
};

static club_song_t g_songs[CLUB_NSONGS];
static int g_song_idx = 0;

static club_song_t g_undo_ring[CLUB_UNDO_DEPTH];
static int g_undo_head = 0;
static int g_undo_back = 0;
static int g_undo_fwd  = 0;

static uint32_t song_crc32_raw(const uint8_t *b, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, i, j;
    for (i = 0; i < n; i++) {
        c ^= b[i];
        for (j = 0; j < 8u; j++)
            c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1);
    }
    return ~c;
}

uint32_t club_song_crc32(const club_song_t *s)
{
    const uint8_t *p = (const uint8_t *)s;
    return song_crc32_raw(p + 8u, (uint32_t)sizeof(*s) - 8u);
}

int club_song_validate(const club_song_t *s)
{
    if (s->magic != CLUB_SONG_MAGIC || s->version != CLUB_SONG_VERSION)
        return 0;
    if (s->n_scenes == 0u || s->n_scenes > CLUB_MAX_SCENES)
        return 0;
    return s->crc == club_song_crc32(s);
}

static void song_zero(club_song_t *s)
{
    uint8_t *p = (uint8_t *)s;
    uint32_t i;
    for (i = 0; i < sizeof(*s); i++) p[i] = 0;
}

static void song_set_name(club_song_t *s, const char *name)
{
    int i = 0;
    while (name[i] && i < 11) { s->name[i] = name[i]; i++; }
    while (i < 12) s->name[i++] = 0;
}

static void init_scene(club_scene_t *sc, uint8_t pat, uint8_t bars, uint8_t mute,
                       uint8_t toy_mode, uint8_t toy_on, uint8_t fill_exit,
                       uint8_t trans_fx, int8_t fbias)
{
    uint32_t i;
    uint8_t *p = (uint8_t *)sc;
    for (i = 0; i < sizeof(*sc); i++) p[i] = 0;
    sc->pat_idx = pat & 3u;
    sc->bars = bars < 1u ? 1u : (bars > 16u ? 16u : bars);
    sc->mute_mask = mute & 0x0Fu;
    sc->toy_mode = toy_mode < CLUB_NTOY ? toy_mode : 0u;
    sc->toy_on = toy_on ? 1u : 0u;
    sc->fill_exit = fill_exit ? 1u : 0u;
    sc->trans_fx = trans_fx < CLUB_NTRANS ? trans_fx : 0u;
    sc->filter_bias = fbias;
    sc->active = 1u;
}

void club_song_clear(club_song_t *s, const club_proj_t *ref)
{
    int i;
    song_zero(s);
    s->magic = CLUB_SONG_MAGIC;
    s->version = CLUB_SONG_VERSION;
    s->bpm = ref ? ref->bpm : 132u;
    s->swing = ref ? ref->swing : 62u;
    s->loop_song = 1u;
    s->n_scenes = 4u;
    song_set_name(s, "EMPTY SET");
    for (i = 0; i < 4; i++) {
        init_scene(&s->sc[i], (uint8_t)i, 4u, 0u,
                   ref ? ref->toy_mode : TOY_TOMBOLA, 1u, (i == 3) ? 1u : 0u,
                   TRANS_NONE, 0);
    }
    s->crc = club_song_crc32(s);
}

static void reset_undo_for_current(void)
{
    g_undo_head = 0;
    g_undo_back = 0;
    g_undo_fwd  = 0;
    g_undo_ring[0] = g_songs[g_song_idx];
}

void club_song_auto_arrange(club_song_t *s, const club_proj_t *ref, uint32_t *rng)
{
    uint32_t r = rng ? *rng : 0x20261207u;
    uint8_t base_toy = ref ? ref->toy_mode : TOY_TOMBOLA;
    uint8_t alt_toy = (uint8_t)((base_toy + 1u + (r % 4u)) % CLUB_NTOY);
    if (rng) {
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        *rng = r;
    }
    song_zero(s);
    s->magic = CLUB_SONG_MAGIC;
    s->version = CLUB_SONG_VERSION;
    s->bpm = ref ? ref->bpm : 132u;
    s->swing = ref ? ref->swing : 62u;
    s->loop_song = 1u;
    s->n_scenes = 8u;
    song_set_name(s, "CLUB JAM");

    /* 0: INTRO - Stab + Toy, no Kick/Bass */
    init_scene(&s->sc[0], 0, 4, (1u << TRK_BASS) | (1u << TRK_DRUM), TOY_ORBIT, 1, 0, TRANS_HPF_UP, -12);
    /* 1: GROOVE - Drums + Bass enter */
    init_scene(&s->sc[1], 0, 4, (1u << TRK_TOY), base_toy, 0, 0, TRANS_NONE, 0);
    /* 2: BUILD - Pattern B + HPF sweep + Fill */
    init_scene(&s->sc[2], 1, 4, 0, base_toy, 1, 1, TRANS_HPF_UP, 6);
    /* 3: DROP 1 - Full Club Energy + Tombola */
    init_scene(&s->sc[3], 1, 8, 0, TOY_TOMBOLA, 1, 1, TRANS_DUB_THROW, 0);
    /* 4: BREAK - Strip Bass & Drums, Cells + Dub */
    init_scene(&s->sc[4], 2, 4, (1u << TRK_BASS) | (1u << TRK_DRUM), TOY_CELLS, 1, 1, TRANS_HPF_UP, -8);
    /* 5: DROP 2 - Pattern C + Pinball/Alt Toy */
    init_scene(&s->sc[5], 2, 8, 0, alt_toy, 1, 1, TRANS_NONE, 4);
    /* 6: PEAK - Pattern D full throttle */
    init_scene(&s->sc[6], 3, 4, 0, TOY_PINBALL, 1, 1, TRANS_LPF_DOWN, 6);
    /* 7: OUTRO - Cool down */
    init_scene(&s->sc[7], 0, 4, (1u << TRK_BASS), TOY_TURING, 1, 0, TRANS_DUB_THROW, -15);
    s->crc = club_song_crc32(s);
}

void club_song_init_presets(const club_proj_t *ref)
{
    int i;
    for (i = 0; i < CLUB_NSONGS; i++)
        club_song_clear(&g_songs[i], ref);

    /* Preset S1: VA-11 2-Step Set */
    {
        club_song_t *s = &g_songs[0];
        s->bpm = 132; s->swing = 62; s->n_scenes = 6;
        song_set_name(s, "VA-11 2STP");
        init_scene(&s->sc[0], 0, 4, (1u << TRK_BASS), TOY_ORBIT, 1, 0, TRANS_HPF_UP, -10);
        init_scene(&s->sc[1], 0, 4, 0, TOY_TOMBOLA, 1, 1, TRANS_NONE, 0);
        init_scene(&s->sc[2], 1, 8, 0, TOY_TOMBOLA, 1, 1, TRANS_DUB_THROW, 0);
        init_scene(&s->sc[3], 2, 4, (1u << TRK_BASS) | (1u << TRK_DRUM), TOY_CELLS, 1, 1, TRANS_HPF_UP, -6);
        init_scene(&s->sc[4], 3, 8, 0, TOY_PINBALL, 1, 1, TRANS_NONE, 4);
        init_scene(&s->sc[5], 0, 4, (1u << TRK_TOY), TOY_ORBIT, 0, 0, TRANS_LPF_DOWN, -14);
        s->crc = club_song_crc32(s);
    }

    /* Preset S2: Deep House 4x4 Journey */
    {
        club_song_t *s = &g_songs[1];
        s->bpm = 122; s->swing = 55; s->n_scenes = 6;
        song_set_name(s, "DEEP 4X4");
        init_scene(&s->sc[0], 1, 4, (1u << TRK_STAB) | (1u << TRK_BASS), TOY_TURING, 1, 0, TRANS_NONE, -12);
        init_scene(&s->sc[1], 1, 8, 0, TOY_TURING, 1, 1, TRANS_HPF_UP, 0);
        init_scene(&s->sc[2], 2, 8, 0, TOY_ORBIT, 1, 1, TRANS_DUB_THROW, 0);
        init_scene(&s->sc[3], 3, 4, (1u << TRK_DRUM), TOY_CELLS, 1, 1, TRANS_HPF_UP, -8);
        init_scene(&s->sc[4], 2, 8, 0, TOY_TOMBOLA, 1, 1, TRANS_NONE, 2);
        init_scene(&s->sc[5], 1, 4, (1u << TRK_BASS), TOY_TURING, 1, 0, TRANS_LPF_DOWN, -16);
        s->crc = club_song_crc32(s);
    }

    /* Preset S3: London Underground UKG */
    {
        club_song_t *s = &g_songs[2];
        s->bpm = 134; s->swing = 64; s->n_scenes = 5;
        song_set_name(s, "LDN GARAGE");
        init_scene(&s->sc[0], 0, 2, (1u << TRK_BASS), TOY_PINBALL, 1, 1, TRANS_STOP_CUT, 0);
        init_scene(&s->sc[1], 0, 8, 0, TOY_PINBALL, 1, 1, TRANS_DUB_THROW, 0);
        init_scene(&s->sc[2], 2, 4, (1u << TRK_STAB), TOY_TURING, 1, 1, TRANS_HPF_UP, -4);
        init_scene(&s->sc[3], 3, 8, 0, TOY_TOMBOLA, 1, 1, TRANS_NONE, 4);
        init_scene(&s->sc[4], 1, 4, (1u << TRK_BASS) | (1u << TRK_DRUM), TOY_CELLS, 1, 0, TRANS_DUB_THROW, -10);
        s->crc = club_song_crc32(s);
    }

    /* Preset S4: Generative Toybox Showcase */
    {
        club_song_t *s = &g_songs[3];
        s->bpm = 128; s->swing = 58; s->n_scenes = 5;
        song_set_name(s, "TOY SUITE");
        init_scene(&s->sc[0], 0, 4, 0, TOY_TOMBOLA, 1, 0, TRANS_NONE, 0);
        init_scene(&s->sc[1], 1, 4, 0, TOY_ORBIT,   1, 1, TRANS_DUB_THROW, 0);
        init_scene(&s->sc[2], 2, 4, 0, TOY_TURING,  1, 0, TRANS_HPF_UP, 0);
        init_scene(&s->sc[3], 3, 4, 0, TOY_PINBALL, 1, 1, TRANS_NONE, 0);
        init_scene(&s->sc[4], 0, 4, 0, TOY_CELLS,   1, 1, TRANS_DUB_THROW, 0);
        s->crc = club_song_crc32(s);
    }
}

void club_song_bank_init(void)
{
    club_song_init_presets(0);
    g_song_idx = 0;
    reset_undo_for_current();
}

club_song_t *club_song_cur(void) { return &g_songs[g_song_idx]; }

club_song_t *club_song_get(int idx)
{
    if (idx < 0) idx = 0;
    if (idx >= CLUB_NSONGS) idx = CLUB_NSONGS - 1;
    return &g_songs[idx];
}

int club_song_cur_idx(void) { return g_song_idx; }

void club_song_select(int idx)
{
    if (idx < 0) idx = 0;
    if (idx >= CLUB_NSONGS) idx = CLUB_NSONGS - 1;
    if (idx != g_song_idx) {
        g_song_idx = idx;
        reset_undo_for_current();
    }
}

void club_song_push_undo(void)
{
    g_undo_head = (g_undo_head + 1) % (int)CLUB_UNDO_DEPTH;
    g_undo_ring[g_undo_head] = g_songs[g_song_idx];
    if (g_undo_back < (int)CLUB_UNDO_DEPTH - 1) g_undo_back++;
    g_undo_fwd = 0;
}

int club_song_undo(void)
{
    if (g_undo_back <= 0) return 0;
    g_undo_ring[g_undo_head] = g_songs[g_song_idx];
    g_undo_head = (g_undo_head + (int)CLUB_UNDO_DEPTH - 1) % (int)CLUB_UNDO_DEPTH;
    g_songs[g_song_idx] = g_undo_ring[g_undo_head];
    g_undo_back--;
    g_undo_fwd++;
    return 1;
}

int club_song_redo(void)
{
    if (g_undo_fwd <= 0) return 0;
    g_undo_head = (g_undo_head + 1) % (int)CLUB_UNDO_DEPTH;
    g_songs[g_song_idx] = g_undo_ring[g_undo_head];
    g_undo_fwd--;
    g_undo_back++;
    return 1;
}

int club_song_undo_avail(void) { return g_undo_back; }
int club_song_redo_avail(void) { return g_undo_fwd; }
