/* SPDX-License-Identifier: GPL-3.0-only */
/* Midnight Club Host Simulator: runs the exact firmware C code on the host with PNG/WAV capture and assertions. */
#define OM_HOST 1
#define FM_HOST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define __attribute__(x)

/* ------------------------------------------------------------ screen --- */
static uint16_t fb[240 * 240];
static struct {
    uint32_t x, y, w, h, on;
    const uint16_t *px;
    uint16_t snap[240 * 60];
} lcd_pend;
static uint32_t lcd_races;
static uint32_t blits;

static void lcd_flush_host(void)
{
    uint32_t i, j, n;
    if (!lcd_pend.on)
        return;
    n = lcd_pend.w * lcd_pend.h;
    if (n <= 240u * 60u && memcmp(lcd_pend.snap, lcd_pend.px, n * 2u))
        lcd_races++;
    for (j = 0; j < lcd_pend.h; j++)
        for (i = 0; i < lcd_pend.w; i++)
            if (lcd_pend.x + i < 240u && lcd_pend.y + j < 240u)
                fb[(lcd_pend.y + j) * 240u + lcd_pend.x + i] = lcd_pend.px[j * lcd_pend.w + i];
    lcd_pend.on = 0;
}
static void lcd_sync(void) { lcd_flush_host(); }
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    uint16_t sc = (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8));
    lcd_flush_host();
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = sc;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    blits++;
    lcd_flush_host();
    if (w * h <= 240u * 60u) {
        lcd_pend.x = x;
        lcd_pend.y = y;
        lcd_pend.w = w;
        lcd_pend.h = h;
        lcd_pend.px = px;
        memcpy(lcd_pend.snap, px, w * h * 2u);
        lcd_pend.on = 1;
        return;
    }
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u)
                fb[(y + j) * 240u + x + i] = px[j * w + i];
}
#include "../firmware/src/gfx.c"

/* ---------------------------------------------------------- platform --- */
#include "../firmware/src/app/plat.h"

static uint32_t now_ms, held_btn, held_keys, master = 3200;
static int32_t enc_acc[NE];
static uint32_t lit_btn, lit_keys, dim_btn, dim_keys;
static int glow_on = 1, dim_set;

uint32_t plat_ms(void) { return now_ms; }
uint32_t plat_buttons(void) { return held_btn; }
uint32_t plat_keys(void) { return held_keys; }
int32_t plat_enc(int role)
{
    int32_t v = enc_acc[role];
    enc_acc[role] = 0;
    return v;
}
uint32_t plat_master(void) { return master; }
int32_t plat_battery_raw(void) { return 780; }
void plat_leds(uint32_t b, uint32_t k) { lit_btn = b; lit_keys = k; }
void plat_glow(int on) { glow_on = on; dim_set = 0; }
void plat_leds_dim(uint32_t b, uint32_t k) { dim_btn = b; dim_keys = k; dim_set = 1; }
void plat_play_red(int red) { (void)red; }

#define MQ 256
static uint32_t min_q[MQ], mi_w, mi_r;
static uint32_t midi_out_count;
int plat_midi_in(uint32_t *pkt)
{
    if (mi_r == mi_w) return 0;
    *pkt = min_q[mi_r++ % MQ];
    return 1;
}
void plat_midi_out(uint32_t pkt) { (void)pkt; midi_out_count++; }
void fm_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24);
}

static uint8_t store[OBJ_NOBJ][PLAT_STORE_MAX];
static int store_len[OBJ_NOBJ] = {-1, -1};
static uint32_t store_writes;

int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    int n;
    if (obj >= OBJ_NOBJ || (n = store_len[obj]) < 0)
        return -1;
    if ((uint32_t)n > max) n = (int)max;
    memcpy(dst, store[obj], (size_t)n);
    return n;
}
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    if (obj >= OBJ_NOBJ || len > PLAT_STORE_MAX)
        return -1;
    memcpy(store[obj], src, len);
    store_len[obj] = (int)len;
    store_writes++;
    return 0;
}

static uint8_t jr_mem[PLAT_JR_NSECTOR * PLAT_JR_SECTOR];
int plat_jr_read(uint32_t off, void *dst, uint32_t n)
{
    if (off + n > sizeof jr_mem) return -9;
    memcpy(dst, jr_mem + off, n);
    return 0;
}
int plat_jr_prog(uint32_t off, const void *src, uint32_t n)
{
    if (off + n > sizeof jr_mem) return -9;
    memcpy(jr_mem + off, src, n);
    return 0;
}
int plat_jr_erase(uint32_t s)
{
    if (s >= PLAT_JR_NSECTOR) return -9;
    memset(jr_mem + s * PLAT_JR_SECTOR, 0xFF, PLAT_JR_SECTOR);
    return 0;
}
uint32_t plat_jr_prog_us_max(void) { return 0; }
uint32_t plat_cpu_pct(void) { return 25; }
uint32_t plat_cpu_max(void) { return 35; }
void plat_cpu_max_reset(void) {}
uint32_t plat_xruns(void) { return 0; }
uint32_t plat_us(void) { return now_ms * 1000u; }

/* -------------------------------------------------------------- app --- */
#include "../firmware/src/dsp/club_dsp.h"
#include "../firmware/src/app/club_project.c"
#include "../firmware/src/app/club_ui.c"

/* ---------------------------------------------------------- outputs --- */
static void png_write(const char *path)
{
    static uint8_t raw[240 * (1 + 240 * 3)];
    FILE *f = fopen(path, "wb");
    uint32_t crc_t[256], i, j, k, n = 0, a = 1, b = 0, pos, len = sizeof raw;
    uint8_t hdr[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return; }
    for (i = 0; i < 256; i++) {
        uint32_t c = i;
        for (k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_t[i] = c;
    }
    for (j = 0; j < 240; j++) {
        raw[n++] = 0;
        for (i = 0; i < 240; i++) {
            uint16_t p = fb[j * 240 + i];
            p = (uint16_t)((p >> 8) | (p << 8));
            raw[n++] = (uint8_t)(((p >> 11) & 31) * 255 / 31);
            raw[n++] = (uint8_t)(((p >> 5) & 63) * 255 / 63);
            raw[n++] = (uint8_t)((p & 31) * 255 / 31);
        }
    }
    for (i = 0; i < len; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
#define PUT32(v) do { uint8_t q_[4] = {(uint8_t)((v)>>24),(uint8_t)((v)>>16),(uint8_t)((v)>>8),(uint8_t)(v)}; fwrite(q_,1,4,f); } while(0)
    fwrite(hdr, 1, 8, f);
    {
        uint8_t ih[17] = {'I','H','D','R',0,0,0,240,0,0,0,240,8,2,0,0,0};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(13u); fwrite(ih, 1, 17, f);
        for (i = 0; i < 17; i++) c = crc_t[(c ^ ih[i]) & 255] ^ (c >> 8);
        PUT32(~c);
    }
    {
        uint32_t nblk = (len + 65534) / 65535, zlen = 2 + len + nblk * 5 + 4, c = 0xFFFFFFFFu;
        uint8_t *z = malloc(zlen + 4), *q = z;
        memcpy(q, "IDAT", 4); q += 4;
        *q++ = 0x78; *q++ = 0x01;
        for (pos = 0; pos < len;) {
            uint32_t m = len - pos > 65535 ? 65535 : len - pos;
            *q++ = pos + m >= len ? 1 : 0;
            *q++ = (uint8_t)m; *q++ = (uint8_t)(m >> 8);
            *q++ = (uint8_t)~m; *q++ = (uint8_t)(~m >> 8);
            memcpy(q, raw + pos, m); q += m; pos += m;
        }
        *q++ = (uint8_t)(b >> 8); *q++ = (uint8_t)b;
        *q++ = (uint8_t)(a >> 8); *q++ = (uint8_t)a;
        PUT32(zlen); fwrite(z, 1, zlen + 4, f);
        for (i = 0; i < zlen + 4; i++) c = crc_t[(c ^ z[i]) & 255] ^ (c >> 8);
        PUT32(~c);
        free(z);
    }
    {
        uint8_t ie[4] = {'I','E','N','D'};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(0u); fwrite(ie, 1, 4, f);
        for (i = 0; i < 4; i++) c = crc_t[(c ^ ie[i]) & 255] ^ (c >> 8);
        PUT32(~c);
    }
    fclose(f);
}

static FILE *wav;
static uint32_t wav_frames;
static float peak_out;
static void wav_open(const char *path)
{
    static const uint8_t h[44] = {0};
    wav = fopen(path, "wb");
    if (wav) fwrite(h, 1, 44, wav);
    wav_frames = 0;
}
static void wav_close(void)
{
    uint32_t bytes = wav_frames * 4, v;
    if (!wav) return;
    fseek(wav, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, wav); v = 36 + bytes; fwrite(&v, 4, 1, wav);
    fwrite("WAVEfmt ", 1, 8, wav); v = 16; fwrite(&v, 4, 1, wav);
    {
        uint16_t fmt[2] = {1, 2};
        uint32_t r[2] = {44100, 44100 * 4};
        uint16_t al[2] = {4, 16};
        fwrite(fmt, 2, 2, wav); fwrite(r, 4, 2, wav); fwrite(al, 2, 2, wav);
    }
    fwrite("data", 1, 4, wav); fwrite(&bytes, 4, 1, wav);
    fclose(wav);
    wav = 0;
}

/* --------------------------------------------------------- simulation --- */
static double audio_due_ms;
static uint32_t ui_due;

static void boot(void)
{
    club_dsp_init();
    project_load();
    ui_init();
    now_ms = 0;
    audio_due_ms = 0.0;
    ui_due = 0;
}

static void run_ms(uint32_t ms)
{
    uint32_t end = now_ms + ms;
    static int32_t ab[512];
    static int16_t pcm[512];
    while (now_ms < end) {
        now_ms++;
        while (audio_due_ms <= (double)now_ms) {
            uint32_t i;
            club_dsp_render(ab, 256, master);
            for (i = 0; i < 512; i++) {
                float s = (float)ab[i] * (1.0f / 8388608.0f);
                float a = s < 0 ? -s : s;
                if (a > peak_out) peak_out = a;
                pcm[i] = (int16_t)(ab[i] >> 8);
            }
            if (wav) {
                fwrite(pcm, 2, 512, wav);
                wav_frames += 256;
            }
            audio_due_ms += 256.0 * 1000.0 / 44100.0;
        }
        if (now_ms >= ui_due) {
            ui_frame();
            ui_due = now_ms + 16u;
        } else {
            ui_input_only();
        }
    }
}

/* ---------------------------------------------------------- scripting --- */
static const char *const BTN_N[NB] = {"FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCT-","OCT+"};
static const char *const ENC_N[NE] = {"SELECT","ALGO","PRESET","K1","K2","K3","K4"};

static int find_name(const char *const *t, int n, const char *s)
{
    int i;
    for (i = 0; i < n; i++)
        if (!strcmp(t[i], s)) return i;
    return -1;
}

static int key_of(const char *s)
{
    if (s[0] == 'w') return WHITE_K[atoi(s + 1) & 15];
    if (s[0] == 'b') return BLACK_K[atoi(s + 1) % 11];
    return atoi(s);
}

static int expect(const char *what, const char *val)
{
    int got = 0;
    const club_pat_t *pt = &g_proj.pat[g_proj.pat_idx & 3u];
    if (!strcmp(what, "view")) got = ui.view;
    else if (!strcmp(what, "pure")) got = ui.pure_pixel;
    else if (!strcmp(what, "theme")) got = g_proj.theme;
    else if (!strcmp(what, "playing")) got = g_vis.playing;
    else if (!strcmp(what, "bpm")) got = g_proj.bpm;
    else if (!strcmp(what, "prog")) got = pt->prog_id;
    else if (!strcmp(what, "groove")) got = pt->groove_id;
    else if (!strcmp(what, "toy")) got = g_proj.toy_mode;
    else if (!strcmp(what, "fill")) got = g_vis.fill_active;
    else if (!strcmp(what, "seq_page")) got = ui.seq_page;
    else if (!strcmp(what, "euclid_pulses")) got = pt->euclid_pulses[ui.drum_lane];
    else if (!strcmp(what, "euclid_len")) got = pt->euclid_len[ui.drum_lane];
    else if (!strcmp(what, "prob")) got = DSTEP2_PROB(pt->drums[ui.drum_lane][0]);
    else if (!strcmp(what, "cond")) got = DSTEP2_COND(pt->drums[ui.drum_lane][0]);
    else if (!strcmp(what, "kit")) got = g_proj.drum_kit;
    else if (!strcmp(what, "races")) got = (int)lcd_races;
    else if (!strcmp(what, "store_writes")) got = (int)store_writes;
    else if (!strcmp(what, "peak_pct")) got = (int)(peak_out * 100.0f);
    else if (!strcmp(what, "nvoices")) got = g_vis.nvoices;
    else if (!strcmp(what, "song_mode")) got = g_vis.song_mode;
    else if (!strcmp(what, "song_idx")) got = g_vis.song_idx;
    else if (!strcmp(what, "scene_idx")) got = g_vis.scene_idx;
    else if (!strcmp(what, "n_scenes")) got = club_song_cur()->n_scenes;
    else if (!strcmp(what, "song_play_mode")) got = g_vis.song_play_mode;
    else { fprintf(stderr, "unknown expect: %s\n", what); return 1; }

    if (val[0] == '>') {
        int lim = atoi(val + 1);
        if (!(got > lim)) { fprintf(stderr, "FAIL expect %s > %d (got %d)\n", what, lim, got); return 1; }
    } else if (val[0] == '<') {
        int lim = atoi(val + 1);
        if (!(got < lim)) { fprintf(stderr, "FAIL expect %s < %d (got %d)\n", what, lim, got); return 1; }
    } else {
        int want = atoi(val);
        if (got != want) { fprintf(stderr, "FAIL expect %s == %d (got %d)\n", what, want, got); return 1; }
    }
    return 0;
}

int main(int argc, char **argv)
{
    FILE *fp;
    char line[512], out[512];
    const char *dir = argc > 2 ? argv[2] : ".";
    int lineno = 0, fails = 0;
    if (argc < 2) { fprintf(stderr, "usage: club_host SCRIPT [OUTDIR]\n"); return 2; }
    fp = fopen(argv[1], "r");
    if (!fp) { perror(argv[1]); return 2; }

    boot();
    while (fgets(line, sizeof line, fp)) {
        char cmd[64] = {0}, a[128] = {0}, b[128] = {0}, c[128] = {0};
        lineno++;
        if (sscanf(line, " %63s %127s %127s %127s", cmd, a, b, c) < 1 || cmd[0] == '#')
            continue;
        if (!strcmp(cmd, "wait")) {
            run_ms((uint32_t)atoi(a));
        } else if (!strcmp(cmd, "press")) {
            int i = find_name(BTN_N, NB, a);
            if (i < 0) { fprintf(stderr, "line %d: bad btn %s\n", lineno, a); return 2; }
            held_btn |= 1u << i;
            run_ms(18);
        } else if (!strcmp(cmd, "release")) {
            int i = find_name(BTN_N, NB, a);
            if (i < 0) { fprintf(stderr, "line %d: bad btn %s\n", lineno, a); return 2; }
            held_btn &= ~(1u << i);
            run_ms(18);
        } else if (!strcmp(cmd, "tap")) {
            int i = find_name(BTN_N, NB, a);
            if (i < 0) { fprintf(stderr, "line %d: bad btn %s\n", lineno, a); return 2; }
            held_btn |= 1u << i; run_ms(40);
            held_btn &= ~(1u << i); run_ms(40);
        } else if (!strcmp(cmd, "key")) {
            int k = key_of(a);
            if (!strcmp(b, "down")) held_keys |= 1u << k;
            else held_keys &= ~(1u << k);
            run_ms(18);
        } else if (!strcmp(cmd, "tapkey")) {
            int k = key_of(a);
            held_keys |= 1u << k; run_ms(60);
            held_keys &= ~(1u << k); run_ms(40);
        } else if (!strcmp(cmd, "turn")) {
            int e = find_name(ENC_N, NE, a), n = atoi(b), s = n > 0 ? 1 : -1;
            uint32_t gap = c[0] ? (uint32_t)atoi(c) : 60u;
            if (e < 0) { fprintf(stderr, "line %d: bad enc %s\n", lineno, a); return 2; }
            for (; n; n -= s) { enc_acc[e] += s; run_ms(gap); }
        } else if (!strcmp(cmd, "master")) {
            master = (uint32_t)atoi(a);
        } else if (!strcmp(cmd, "midi")) {
            uint32_t s = (uint32_t)strtoul(a,0,16), d1 = (uint32_t)strtoul(b,0,16), d2 = (uint32_t)strtoul(c,0,16);
            uint32_t cin = s >= 0xF0 ? 0x0F : s >> 4;
            min_q[mi_w++ % MQ] = cin | s << 8 | d1 << 16 | d2 << 24;
        } else if (!strcmp(cmd, "wav")) {
            snprintf(out, sizeof out, "%s/%s", dir, a);
            wav_open(out);
        } else if (!strcmp(cmd, "wavstop")) {
            wav_close();
        } else if (!strcmp(cmd, "peakreset")) {
            peak_out = 0.0f;
        } else if (!strcmp(cmd, "shot")) {
            snprintf(out, sizeof out, "%s/%s", dir, a);
            lcd_flush_host();
            png_write(out);
        } else if (!strcmp(cmd, "expect")) {
            fails += expect(a, b);
        } else if (!strcmp(cmd, "reboot")) {
            memset(&g_proj, 0, sizeof g_proj);
            boot();
        } else {
            fprintf(stderr, "line %d: unknown cmd %s\n", lineno, cmd);
            return 2;
        }
    }
    wav_close();
    fclose(fp);
    printf("host: %u ms simulated, %u blits, lcd_races=%u, peak=%.2f%s\n",
           now_ms, blits, lcd_races, peak_out, fails ? " FAILED" : "");
    return fails ? 1 : 0;
}
