/* SPDX-License-Identifier: GPL-3.0-only */
/* Persistent project storage for Midnight Club (Felucca A/B CRC flash storage). */
#include "club_dsp.h"

#define CLUB_PROJ_MAGIC   0x4D434C31u /* "MCL1" */
#define CLUB_PROJ_VERSION 1u

_Static_assert(sizeof(club_proj_t) <= PLAT_STORE_MAX, "club_proj_t exceeds PLAT_STORE_MAX");

static uint8_t proj_dirty;
static uint32_t proj_dirty_at;

static void project_mark_dirty(void)
{
    proj_dirty = 1;
    proj_dirty_at = plat_ms();
}

static void project_load(void)
{
    club_proj_t tmp;
    int rc = plat_store_load(OBJ_PROJ, &tmp, sizeof tmp);
    if (rc == (int)sizeof tmp && tmp.magic == CLUB_PROJ_MAGIC && tmp.version == CLUB_PROJ_VERSION)
        club_dsp_load_proj(&tmp);
    proj_dirty = 0;
}

static int project_save_now(void)
{
    int rc = plat_store_save(OBJ_PROJ, &g_proj, sizeof g_proj);
    if (rc == 0)
        proj_dirty = 0;
    return rc;
}

static void project_autosave_tick(void)
{
    if (proj_dirty && !g_vis.playing && (plat_ms() - proj_dirty_at) >= 3000u)
        project_save_now();
}
