/* SPDX-License-Identifier: GPL-3.0-only */
/* Persistent project & 16-song storage for Midnight Club (Felucca A/B CRC + 8-sector Journal). */
#include "club_dsp.h"

#define CLUB_PROJ_MAGIC   0x4D434C31u /* "MCL1" */
#define CLUB_PROJ_VERSION 1u

_Static_assert(sizeof(club_proj_t) <= PLAT_STORE_MAX, "club_proj_t exceeds PLAT_STORE_MAX");
_Static_assert((CLUB_NSONGS * sizeof(club_song_t)) == (PLAT_JR_NSECTOR * PLAT_JR_SECTOR),
               "16 songs must fit exactly in 8 journal flash sectors");

static uint8_t proj_dirty;
static uint32_t proj_dirty_at;
static uint16_t song_dirty_mask;

static void project_mark_dirty(void)
{
    proj_dirty = 1;
    proj_dirty_at = plat_ms();
}

static void song_mark_dirty(int idx)
{
    if (idx >= 0 && idx < CLUB_NSONGS)
        song_dirty_mask |= (uint16_t)(1u << idx);
    project_mark_dirty();
}

static void songs_load_all(void)
{
    int i;
    club_song_t tmp;
    for (i = 0; i < CLUB_NSONGS; i++) {
        if (plat_jr_read((uint32_t)i * (uint32_t)sizeof(tmp), &tmp, (uint32_t)sizeof(tmp)) == 0) {
            if (club_song_validate(&tmp))
                *club_song_get(i) = tmp;
        }
    }
    song_dirty_mask = 0;
}

static int song_save_sector(uint32_t sec)
{
    uint32_t base = sec * PLAT_JR_SECTOR;
    int s0 = (int)(sec * 2u);
    int s1 = s0 + 1;
    uint32_t off;
    const uint8_t *p0, *p1;
    club_song_t *a = club_song_get(s0);
    club_song_t *b = club_song_get(s1);
    a->magic = CLUB_SONG_MAGIC;
    a->version = CLUB_SONG_VERSION;
    a->crc = club_song_crc32(a);
    b->magic = CLUB_SONG_MAGIC;
    b->version = CLUB_SONG_VERSION;
    b->crc = club_song_crc32(b);
    if (plat_jr_erase(sec) != 0)
        return -1;
    p0 = (const uint8_t *)a;
    p1 = (const uint8_t *)b;
    for (off = 0; off < 2048u; off += 256u) {
        if (plat_jr_prog(base + off, p0 + off, 256u) != 0)
            return -2;
    }
    for (off = 0; off < 2048u; off += 256u) {
        if (plat_jr_prog(base + 2048u + off, p1 + off, 256u) != 0)
            return -3;
    }
    song_dirty_mask &= (uint16_t)~((1u << s0) | (1u << s1));
    return 0;
}

static void project_load(void)
{
    club_proj_t tmp;
    int rc = plat_store_load(OBJ_PROJ, &tmp, sizeof tmp);
    if (rc == (int)sizeof tmp && tmp.magic == CLUB_PROJ_MAGIC && tmp.version == CLUB_PROJ_VERSION)
        club_dsp_load_proj(&tmp);
    songs_load_all();
    proj_dirty = 0;
}

static int project_save_now(void)
{
    int rc = plat_store_save(OBJ_PROJ, &g_proj, sizeof g_proj);
    uint32_t sec;
    if (g_vis.song_mode)
        song_dirty_mask |= (uint16_t)(1u << club_song_cur_idx());
    for (sec = 0; sec < PLAT_JR_NSECTOR; sec++) {
        uint16_t pair = (uint16_t)((1u << (sec * 2u)) | (1u << (sec * 2u + 1u)));
        if (song_dirty_mask & pair)
            song_save_sector(sec);
    }
    if (rc == 0)
        proj_dirty = 0;
    return rc;
}

static void project_autosave_tick(void)
{
    if (proj_dirty && !g_vis.playing && (plat_ms() - proj_dirty_at) >= 3000u)
        project_save_now();
}
