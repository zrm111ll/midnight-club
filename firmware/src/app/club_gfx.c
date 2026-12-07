/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club 120x120 indexed pixel-art renderer -> 240x240 RGB565 ping-pong strip blitter.
 * Included by club_ui.c after gfx.c and club_art.h. */

#define PX_W 120
#define PX_H 120
#define PX_STRIP_H 60

static uint8_t px_fb[PX_W * PX_H] OM_POOL;
static uint8_t px_bg[PX_W * PX_H] OM_POOL;
static uint16_t px_pal565[256];
static uint8_t px_cur_theme = 255;

/* Compact integer sin/cos lookup (64 steps/cycle, Q8) for 120x120 pixel geometry */
static const int16_t PX_SIN64[64] = {
       0,   25,   50,   74,   98,  121,  142,  162,  181,  198,  213,  226,  237,  245,  251,  255,
     256,  255,  251,  245,  237,  226,  213,  198,  181,  162,  142,  121,   98,   74,   50,   25,
       0,  -25,  -50,  -74,  -98, -121, -142, -162, -181, -198, -213, -226, -237, -245, -251, -255,
    -256, -255, -251, -245, -237, -226, -213, -198, -181, -162, -142, -121,  -98,  -74,  -50,  -25
};
static inline int px_sin_u8(uint8_t a) { return (int)PX_SIN64[(a >> 2) & 63u]; }
static inline int px_cos_u8(uint8_t a) { return (int)PX_SIN64[((a >> 2) + 16u) & 63u]; }

static inline uint16_t rgb24_to_565_swap(uint32_t c)
{
    uint32_t r = (c >> 16) & 255u;
    uint32_t g = (c >> 8) & 255u;
    uint32_t b = c & 255u;
    uint16_t p = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
    return swap16(p);
}

static inline uint16_t theme_col565(uint8_t idx)
{
    uint32_t c = CLUB_THEME_PAL[px_cur_theme < CLUB_NTHEME ? px_cur_theme : 0u][idx < 48u ? idx : 0u];
    uint32_t r = (c >> 16) & 255u;
    uint32_t g = (c >> 8) & 255u;
    uint32_t b = c & 255u;
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static void px_set_theme(uint8_t theme)
{
    uint32_t i;
    if (theme >= CLUB_NTHEME) theme = 0;
    px_cur_theme = theme;
    for (i = 0; i < 48u; i++)
        px_pal565[i] = rgb24_to_565_swap(CLUB_THEME_PAL[theme][i]);
    for (i = 48u; i < 256u; i++)
        px_pal565[i] = px_pal565[1];
}

static inline void px_pset(uint8_t *buf, int x, int y, uint8_t c)
{
    if ((uint32_t)x < PX_W && (uint32_t)y < PX_H)
        buf[y * PX_W + x] = c;
}

static void px_rect(uint8_t *buf, int x, int y, int w, int h, uint8_t c)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > PX_W ? PX_W : (x + w);
    int y1 = (y + h) > PX_H ? PX_H : (y + h);
    int j, i;
    for (j = y0; j < y1; j++)
        for (i = x0; i < x1; i++)
            buf[j * PX_W + i] = c;
}

static void px_line(uint8_t *buf, int x0, int y0, int x1, int y1, uint8_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        px_pset(buf, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

static void px_circle(uint8_t *buf, int cx, int cy, int r, uint8_t c)
{
    int dy, dx;
    for (dy = -r; dy <= r; dy++)
        for (dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r)
                px_pset(buf, cx + dx, cy + dy, c);
}

static void px_ring(uint8_t *buf, int cx, int cy, int r, uint8_t c)
{
    int dy, dx, r2 = r * r, r0 = (r - 1) * (r - 1);
    for (dy = -r; dy <= r; dy++)
        for (dx = -r; dx <= r; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r2 && d2 >= r0)
                px_pset(buf, cx + dx, cy + dy, c);
        }
}

static void px_sprite(uint8_t *buf, int x, int y, int w, int h, const uint8_t *spr)
{
    int j, i;
    for (j = 0; j < h; j++) {
        int dy = y + j;
        if ((uint32_t)dy >= PX_H) continue;
        for (i = 0; i < w; i++) {
            uint8_t c = spr[j * w + i];
            int dx = x + i;
            if (c && (uint32_t)dx < PX_W)
                buf[dy * PX_W + dx] = c;
        }
    }
}

static void px_bg_copy(void)
{
    uint32_t i;
    for (i = 0; i < PX_W * PX_H; i++)
        px_fb[i] = px_bg[i];
}

/* Draw a glowing bottle silhouette on backlit bar shelves */
static void px_draw_bottle(int x, int y, int w, int h, int neck_h)
{
    px_rect(px_bg, x + 1, y + neck_h, w, h - neck_h, 11);
    px_rect(px_bg, x + 2, y + neck_h + 1, w - 2, h - neck_h - 2, 12);
    px_rect(px_bg, x + w / 2, y, 2, neck_h + 1, 11);
    px_pset(px_bg, x + 2, y + neck_h + 2, 13);
}

/* Build the static VA-11 Hall-A style Midnight Bar background into px_bg */
static void px_build_bar_bg(void)
{
    int x, i;
    static const uint8_t MULLIONS[5] = {0, 22, 46, 70, 94};
    static const uint8_t BOT_X[14] = {4, 11, 17, 25, 32, 39, 49, 56, 63, 73, 81, 88, 98, 108};
    static const uint8_t BOT_H[14] = {14, 11, 13, 12, 15, 11, 13, 14, 11, 15, 12, 14, 13, 15};

    /* 1. Backlit Neon Cyan Glass Cabinets (y=0..56) */
    px_rect(px_bg, 0, 0, PX_W, 57, 6);
    px_rect(px_bg, 0, 12, PX_W, 18, 7);
    px_rect(px_bg, 0, 26, PX_W, 4, 8);
    px_rect(px_bg, 0, 34, PX_W, 18, 7);
    px_rect(px_bg, 0, 48, PX_W, 6, 8);

    /* Top & middle shelf liquor bottles */
    for (i = 0; i < 14; i++) {
        px_draw_bottle(BOT_X[i], 30 - BOT_H[i], 4, BOT_H[i], 3 + (i & 1));
        if (i < 10)
            px_draw_bottle(BOT_X[i], 54 - BOT_H[(i + 3) % 14], 4, BOT_H[(i + 3) % 14], 3);
    }

    /* Ethereal neon patron busts in upper-right backlit glass (reference image nod!) */
    px_circle(px_bg, 81, 20, 6, 9);
    px_circle(px_bg, 81, 20, 4, 10);
    px_rect(px_bg, 76, 25, 10, 6, 9);
    px_circle(px_bg, 104, 21, 5, 13);
    px_circle(px_bg, 104, 21, 3, 10);
    px_rect(px_bg, 100, 26, 8, 5, 9);

    /* Dark cabinet frame mullions & horizontal shelf bar */
    px_rect(px_bg, 0, 30, PX_W, 3, 1);
    px_rect(px_bg, 0, 31, PX_W, 1, 4);
    for (i = 0; i < 5; i++) {
        px_rect(px_bg, MULLIONS[i], 0, 3, 57, 1);
        px_rect(px_bg, MULLIONS[i] + 1, 0, 1, 57, 4);
    }

    /* 2. Hooded patron at left window & chrome bar taps */
    px_sprite(px_bg, 22, 35, SPR_PATRON_W, SPR_PATRON_H, SPR_PATRON[0]);
    px_sprite(px_bg, 49, 43, SPR_TAP_W, SPR_TAP_H, SPR_TAP[0]);
    px_sprite(px_bg, 57, 43, SPR_TAP_W, SPR_TAP_H, SPR_TAP[0]);

    /* 3. Bar Counter Top (y=57..62) */
    px_rect(px_bg, 0, 56, PX_W, 1, 1);
    px_rect(px_bg, 0, 57, PX_W, 1, 9);   /* sharp neon cyan rim highlight */
    px_rect(px_bg, 0, 58, PX_W, 3, 1);   /* glossy obsidian bar counter */
    px_rect(px_bg, 0, 61, PX_W, 1, 5);
    px_rect(px_bg, 0, 62, PX_W, 1, 1);

    /* 4. Hot Neon Magenta/Pink Bar Front Wall (y=63..119) */
    px_rect(px_bg, 0, 63, PX_W, 10, 19);
    px_rect(px_bg, 0, 73, PX_W, 18, 18);
    px_rect(px_bg, 0, 91, PX_W, 16, 17);
    px_rect(px_bg, 0, 107, PX_W, 13, 16);

    /* Subtle bar front shadow & under-counter lip */
    px_rect(px_bg, 0, 63, PX_W, 2, 16);
    for (x = 0; x < PX_W; x += 2)
        px_pset(px_bg, x, 65, 17);

    /* 5. Four Silhouetted Barstools */
    {
        static const uint8_t STOOL_X[4] = {2, 29, 58, 99};
        for (i = 0; i < 4; i++) {
            int sx = STOOL_X[i];
            px_rect(px_bg, sx, 85, 16, 3, 1);
            px_rect(px_bg, sx + 1, 86, 14, 2, 35);
            px_rect(px_bg, sx + 2, 86, 12, 1, 36);
            px_rect(px_bg, sx + 3, 88, 2, 14, 1);
            px_rect(px_bg, sx + 11, 88, 2, 14, 1);
            px_rect(px_bg, sx + 4, 94, 8, 2, 35);
        }
    }
}

/* Draw animated Midnight Bar scene into px_fb (called every UI frame) */
static void px_draw_bar_scene(uint32_t frame_cnt, int pure_mode)
{
    int kick_bob = (g_vis.kick_env > 110u) ? 1 : 0;
    int fill_on = g_vis.fill_active;
    int bt_fr = fill_on ? (int)((frame_cnt / 4u) & 1u) : ((frame_cnt % 95u) > 89u ? 1 : 0);
    int glass_fr = (int)((g_vis.beat_phase >> 7) & 1u);
    int i;

    px_bg_copy();

    /* Beat-synced cyan cabinet glow pulse */
    if (g_vis.kick_env > 125u || fill_on) {
        int gx;
        uint8_t col = fill_on ? 19 : 10;
        for (gx = 4; gx < PX_W - 4; gx += 4) {
            px_pset(px_fb, gx, 13, col);
            px_pset(px_fb, gx + 2, 34, col);
        }
    }

    /* Bartender: wipes glass on idle, shakes cocktail shaker vigorously during FILL! */
    if (fill_on) {
        int shake_y = (frame_cnt & 2u) ? -1 : 1;
        px_sprite(px_fb, 73, 15 + shake_y, SPR_SHAKER_W, SPR_SHAKER_H, SPR_SHAKER[bt_fr]);
    } else {
        px_sprite(px_fb, 73, 16 + kick_bob, SPR_BARTENDER_W, SPR_BARTENDER_H, SPR_BARTENDER[bt_fr]);
    }

    /* Neon cocktail glass on bar edge */
    px_sprite(px_fb, 108, 45, SPR_GLASS_W, SPR_GLASS_H, SPR_GLASS[glass_fr]);

    /* Floating neon fizz sparkles above glass */
    if (g_vis.playing) {
        for (i = 0; i < 3; i++) {
            int fy = 42 - (int)((frame_cnt / 4u + (uint32_t)i * 3u) % 9u);
            int fx = 110 + ((i * 2) % 5);
            px_pset(px_fb, fx, fy, (i & 1) ? 10 : 19);
        }
    }

    /* Subtle bar-rail 4-beat LED dots */
    if (!pure_mode) {
        int b, cur_b = (int)(g_vis.step >> 2);
        for (b = 0; b < 4; b++) {
            uint8_t col = (g_vis.playing && b == cur_b) ? (fill_on ? 19 : 10) : 4;
            px_rect(px_fb, 46 + b * 6, 59, 4, 1, col);
        }
    }
}

/* Draw Euclidean Circle & Polygon Visualizer for SEQ Page 2 (120x120) */
static void px_draw_euclid_canvas(uint8_t lane, const club_pat_t *pt)
{
    int cx = 44, cy = 54, rad = 32;
    uint8_t hits[CLUB_NSTEPS];
    int px[CLUB_NSTEPS], py[CLUB_NSTEPS];
    int len = pt->euclid_len[lane];
    int pul = pt->euclid_pulses[lane];
    int rot = pt->euclid_rot[lane];
    int i, first = -1, prev = -1;
    uint8_t cur_ls = g_vis.lane_step[lane];

    if (len < 1) len = 1;
    if (len > CLUB_NSTEPS) len = CLUB_NSTEPS;
    club_euclid_pattern((uint8_t)pul, (uint8_t)len, (uint8_t)rot, hits);

    px_rect(px_fb, 0, 0, PX_W, PX_H, 1);
    px_rect(px_fb, 0, 12, PX_W, 84, 2);

    /* Outer reference ring */
    px_ring(px_fb, cx, cy, rad, 4);

    for (i = 0; i < len; i++) {
        uint8_t a = (uint8_t)((i * 256 / len + 192) & 255);
        px[i] = cx + (px_cos_u8(a) * rad) / 256;
        py[i] = cy + (px_sin_u8(a) * rad) / 256;
        if (hits[i]) {
            if (first < 0) first = i;
            if (prev >= 0) px_line(px_fb, px[prev], py[prev], px[i], py[i], 9);
            prev = i;
        }
    }
    if (first >= 0 && prev >= 0 && prev != first)
        px_line(px_fb, px[prev], py[prev], px[first], py[first], 9);

    /* Step dots & playhead */
    for (i = 0; i < len; i++) {
        int is_play = (g_vis.playing && i == (int)cur_ls);
        if (is_play) {
            px_line(px_fb, cx, cy, px[i], py[i], 19);
            px_circle(px_fb, px[i], py[i], 3, hits[i] ? 44 : 19);
        } else if (hits[i]) {
            px_circle(px_fb, px[i], py[i], 2, 10);
        } else {
            px_pset(px_fb, px[i], py[i], 5);
        }
    }
    px_circle(px_fb, cx, cy, 2, 19);

    /* Right side: 8-lane polymeter pulse length mini-bars */
    for (i = 0; i < CLUB_NLANE; i++) {
        int by = 24 + i * 8;
        int w = (int)pt->euclid_len[i] * 2;
        uint8_t col = (i == (int)lane) ? 10 : 8;
        px_rect(px_fb, 84, by, 32, 5, 1);
        px_rect(px_fb, 84, by, w, 5, col);
        if (g_vis.playing) {
            int hx = 84 + (int)g_vis.lane_step[i] * 2;
            px_rect(px_fb, hx, by, 2, 5, 19);
        }
    }
}

/* Draw the 5 Creative Toybox Visualizers (120x120) */
static void px_draw_toy_canvas(uint32_t frame_cnt)
{
    const club_toy_vis_t *tv = &g_vis.toy;
    int cx = 60, cy = 54, i;

    px_rect(px_fb, 0, 0, PX_W, PX_H, 1);
    px_rect(px_fb, 0, 12, PX_W, 84, 2);

    if (tv->mode == TOY_TOMBOLA) {
        int sides = tv->tomb_sides < 3 ? 3 : (tv->tomb_sides > 8 ? 8 : tv->tomb_sides);
        int rad = 34;
        int vx[8], vy[8];
        uint8_t wcol = tv->tomb_wall_flash ? 19 : 9;
        uint8_t base_a = (uint8_t)((int)tv->tomb_ang_q7 * 2);

        for (i = 0; i < sides; i++) {
            uint8_t a = (uint8_t)((base_a + i * 256 / sides) & 255);
            vx[i] = cx + (px_cos_u8(a) * rad) / 256;
            vy[i] = cy + (px_sin_u8(a) * rad) / 256;
        }
        for (i = 0; i < sides; i++) {
            int j = (i + 1) % sides;
            /* Draw opening gap if gate > 0 and bottom edge */
            if (g_proj.tomb_gate > 0u && vy[i] > cy + 18 && vy[j] > cy + 18)
                continue;
            px_line(px_fb, vx[i], vy[i], vx[j], vy[j], wcol);
        }
        for (i = 0; i < CLUB_TOMB_BALLS; i++) {
            if (tv->tomb_alive & (1u << i)) {
                int bx = cx + ((int)tv->tomb_bx[i] * 30) / 100;
                int by = cy + ((int)tv->tomb_by[i] * 30) / 100;
                px_circle(px_fb, bx, by, 2, (i & 1) ? 19 : 10);
                px_pset(px_fb, bx, by, 44);
            }
        }
    } else if (tv->mode == TOY_ORBIT) {
        int spokes = tv->orb_spokes < 1 ? 1 : (tv->orb_spokes > 4 ? 4 : tv->orb_spokes);
        for (i = 0; i < spokes; i++) {
            uint8_t a = (uint8_t)(i * 256 / spokes);
            int lx = cx + (px_cos_u8(a) * 35) / 256;
            int ly = cy + (px_sin_u8(a) * 35) / 256;
            px_line(px_fb, cx, cy, lx, ly, 4);
        }
        for (i = 0; i < CLUB_ORBIT_RINGS; i++) {
            int r = 7 + i * 5;
            uint8_t act = (tv->orb_active >> i) & 1u;
            uint8_t fl  = (tv->orb_flash >> i) & 1u;
            px_ring(px_fb, cx, cy, r, fl ? 19 : (act ? 7 : 3));
            if (act) {
                int px = cx + (px_cos_u8(tv->orb_ang_u8[i]) * r) / 256;
                int py = cy + (px_sin_u8(tv->orb_ang_u8[i]) * r) / 256;
                px_circle(px_fb, px, py, 2, fl ? 44 : 10);
            }
        }
        px_circle(px_fb, cx, cy, 3, tv->hit_flash ? 19 : 10);
    } else if (tv->mode == TOY_TURING) {
        int len = tv->tur_len < 3 ? 3 : (tv->tur_len > 16 ? 16 : tv->tur_len);
        int rad = 28;
        px_ring(px_fb, cx, cy, rad, 4);
        for (i = 0; i < len; i++) {
            uint8_t a = (uint8_t)((i * 256 / len + 192) & 255);
            int bx = cx + (px_cos_u8(a) * rad) / 256;
            int by = cy + (px_sin_u8(a) * rad) / 256;
            int bit = (tv->tur_reg >> i) & 1;
            px_circle(px_fb, bx, by, (i == 0) ? 3 : 2, bit ? (i == 0 ? 19 : 10) : 4);
        }
        /* Center pitch bar & lock indicator */
        {
            int h = ((int)(tv->tur_last_midi % 24u)) + 4;
            px_rect(px_fb, cx - 5, cy + 12 - h, 10, h, tv->tur_flip ? 19 : 10);
        }
    } else if (tv->mode == TOY_PINBALL) {
        int r, c;
        /* Board frame */
        px_rect(px_fb, 20, 22, 80, 68, 1);
        px_rect(px_fb, 21, 23, 78, 66, 2);
        /* 5 rows of staggered neon pegs */
        for (r = 0; r < 5; r++) {
            int py = 31 + r * 9;
            for (c = 0; c < 6; c++) {
                int px = 28 + c * 12 + ((r & 1) ? 6 : 0);
                int fl = (tv->pin_peg_flash >> (r * 6 + c)) & 1u;
                px_circle(px_fb, px, py, 1, fl ? 44 : 9);
            }
        }
        /* 8 bottom pockets */
        for (c = 0; c < 8; c++) {
            int px = 22 + c * 9;
            int fl = (tv->pin_pocket_flash >> c) & 1u;
            px_rect(px_fb, px, 83, 8, 5, fl ? 19 : 6);
        }
        /* Falling balls */
        for (i = 0; i < CLUB_PIN_BALLS; i++) {
            if (tv->pin_alive & (1u << i)) {
                int bx = 60 + ((int)tv->pin_bx[i] * 35) / 100;
                int by = 54 + ((int)tv->pin_by[i] * 28) / 100;
                px_circle(px_fb, bx, by, 2, 19);
                px_pset(px_fb, bx, by, 44);
            }
        }
    } else { /* TOY_CELLS */
        int r, c;
        int gx = 32, gy = 23, cs = 7;
        for (r = 0; r < 8; r++) {
            for (c = 0; c < 8; c++) {
                int alive = (tv->cel_grid[r] >> c) & 1;
                int scan  = (c == (int)tv->cel_col);
                uint8_t col = alive ? (scan ? 44 : 10) : (scan ? 4 : 3);
                px_rect(px_fb, gx + c * cs, gy + r * cs, cs - 1, cs - 1, col);
                if (alive && scan)
                    px_rect(px_fb, gx + c * cs + 1, gy + r * cs + 1, cs - 3, cs - 3, 19);
            }
        }
    }
    (void)frame_cnt;
}

/* Draw Dual DJ Turntable Deck for FX View */
static void px_draw_dj_deck(uint32_t frame_cnt)
{
    uint32_t spin = (g_vis.playing && !(g_vis.punch_mask & 1u)) ? (frame_cnt / 3u) : 0u;
    int d;
    px_rect(px_fb, 0, 0, PX_W, PX_H, 1);
    px_rect(px_fb, 0, 12, PX_W, 84, 2);

    /* Mixer deck body */
    px_rect(px_fb, 6, 24, 108, 54, 1);
    px_rect(px_fb, 7, 25, 106, 52, 3);
    px_rect(px_fb, 48, 25, 24, 52, 4);

    /* Center crossfader & VU bars */
    for (d = 0; d < 2; d++) {
        int vx = 53 + d * 10;
        int h = ((int)g_vis.peak * 28) / 255;
        px_rect(px_fb, vx, 30, 4, 30, 1);
        if (h > 0) px_rect(px_fb, vx, 60 - h, 4, h, d ? 19 : 10);
    }
    px_rect(px_fb, 51, 68, 18, 3, 1);
    px_rect(px_fb, 52 + ((int)g_proj.dj_filter * 12) / 100, 66, 4, 7, 10);

    /* Dual Spinning Vinyl Platters */
    for (d = 0; d < 2; d++) {
        int cx = (d == 0) ? 27 : 93;
        int cy = 50;
        uint8_t ang = (uint8_t)((spin * 16u + (uint32_t)(d * 64)) & 255u);
        int tx = cx + (px_cos_u8(ang) * 14) / 256;
        int ty = cy + (px_sin_u8(ang) * 14) / 256;
        px_circle(px_fb, cx, cy, 18, 1);
        px_ring(px_fb, cx, cy, 16, 4);
        px_ring(px_fb, cx, cy, 12, 3);
        px_circle(px_fb, cx, cy, 6, d == 0 ? 19 : 9);
        px_circle(px_fb, cx, cy, 2, 44);
        px_line(px_fb, cx, cy, tx, ty, 44);
    }
}

/* Subtle dark neon grid backdrop for sub-views (CHORD, SEQ Grid, SOUND) */
static void px_draw_subview_bg(void)
{
    int x, y;
    px_rect(px_fb, 0, 0, PX_W, PX_H, 1);
    px_rect(px_fb, 0, 12, PX_W, 84, 2);
    for (y = 14; y < 94; y += 6)
        for (x = (y & 4) ? 3 : 0; x < PX_W; x += 6)
            px_pset(px_fb, x, y, 3);
}

/* Upscale 120x120 px_fb to 240x240 screen in 4 ping-pong 240x60 strips + overlay callback */
typedef void (*px_overlay_fn)(int32_t sy, int32_t sh);

static void px_blit_screen(px_overlay_fn overlay)
{
    int32_t s;
    lcd_sync();
    for (s = 0; s < 4; s++) {
        int32_t sy = s * PX_STRIP_H;
        int32_t hb = (s & 1) * PX_STRIP_H;
        uint16_t *half = cv_px + (uint32_t)hb * 240u;
        int32_t py0 = sy / 2;
        int32_t r, c;
        for (r = 0; r < PX_STRIP_H / 2; r++) {
            const uint8_t *src = px_fb + (uint32_t)(py0 + r) * PX_W;
            uint16_t *d0 = half + (uint32_t)(r * 2) * 240u;
            uint16_t *d1 = d0 + 240u;
            for (c = 0; c < PX_W; c++) {
                uint16_t col = px_pal565[src[c]];
                d0[c * 2] = col;
                d0[c * 2 + 1] = col;
                d1[c * 2] = col;
                d1[c * 2 + 1] = col;
            }
        }
        cv_w = 240;
        cv_h = 2 * PX_STRIP_H;
        cv_oy = hb - sy;
        cv_y0 = hb;
        cv_y1 = hb + PX_STRIP_H;
        if (overlay)
            overlay(sy, PX_STRIP_H);
        lcd_blit(0, (uint32_t)sy, 240, PX_STRIP_H, half);
    }
    lcd_sync();
}
