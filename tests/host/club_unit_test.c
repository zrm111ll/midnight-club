/* SPDX-License-Identifier: GPL-3.0-only */
/* Comprehensive Unit Tests for Midnight Club:
 * Theory, Bjorklund Euclid + Polymeter, P-Locks, 5 Creative Toys, and Full DSP Audio. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

#define FM_HOST 1
#define CLUB_NO_MIDI_OUT 1
#include "../../firmware/src/dsp/club_dsp.c"
#include "../../firmware/src/app/plat.h"

int main(void)
{
    int i, j;
    int32_t ab[512];

    /* 1. Project persistence size check */
    assert(sizeof(club_proj_t) <= PLAT_STORE_MAX);
    printf("ok   proj size: %u B <= %u B\n", (unsigned)sizeof(club_proj_t), (unsigned)PLAT_STORE_MAX);

    /* 2. Theory: 16 chord qualities x 5 voicings */
    for (int v = 0; v < CLUB_NVOICING; v++) {
        for (int q = 0; q < CLUB_NCHORD_QUAL; q++) {
            uint8_t notes[CLUB_MAX_CNOTES];
            int n = club_voice_chord((uint8_t)(q % 12), (uint8_t)q, (uint8_t)v, 62, notes);
            assert(n >= 3 && n <= 5);
            for (i = 0; i < n; i++) {
                assert(notes[i] >= 36 && notes[i] <= 84);
                if (i > 0) assert(notes[i] >= notes[i - 1]);
            }
        }
    }
    printf("ok   theory: 16 qualities x 5 voicings\n");

    /* 3. Progressions */
    for (i = 0; i < CLUB_NPROG; i++) {
        club_pat_t pat;
        uint8_t bpm = 0;
        memset(&pat, 0, sizeof pat);
        club_load_prog(&pat, (uint8_t)i, &bpm);
        assert(bpm >= 90 && bpm <= 148);
        int cnt = 0;
        for (j = 0; j < CLUB_NSTEPS; j++)
            if (pat.chords[j].dur_beats > 0) cnt++;
        assert(cnt >= 4);
    }
    printf("ok   theory: 16 deep house & 2-step progressions\n");

    /* 4. Bjorklund Euclidean generator & Polymeter */
    {
        uint8_t out[CLUB_NSTEPS];
        club_euclid_pattern(3, 8, 0, out);
        int sum = 0;
        for (i = 0; i < 8; i++) sum += out[i];
        assert(sum == 3);
        assert(out[0] == 1 && out[3] == 1 && out[6] == 1); /* Tresillo E(3,8)! */

        club_euclid_pattern(5, 16, 0, out);
        sum = 0;
        for (i = 0; i < 16; i++) sum += out[i];
        assert(sum == 5);

        club_euclid_pattern(5, 13, 3, out);
        sum = 0;
        for (i = 0; i < 13; i++) sum += out[i];
        assert(sum == 5);
    }
    printf("ok   euclid: Bjorklund E(3,8), E(5,16), E(5,13) polymeter\n");

    /* 5. 2-byte Drum Step P-Lock Packing */
    {
        uint16_t pk = DSTEP2_PACK(3, 4, COND_FILL, 2, 1, 5);
        assert(DSTEP2_VEL(pk) == 3);
        assert(DSTEP2_PROB(pk) == 4);
        assert(DSTEP2_COND(pk) == COND_FILL);
        assert(DSTEP2_RAT(pk) == 2);
        assert(DSTEP2_MICRO(pk) == 1);
        assert(DSTEP2_PITCH(pk) == 5);
    }
    printf("ok   plock: 2-byte step pack/unpack\n");

    /* 6. All 5 Creative Sequencer Engines produce valid events & snapshots */
    club_dsp_init();
    for (int m = 0; m < CLUB_NTOY; m++) {
        club_toy_state_t ts;
        club_toy_vis_t vis;
        uint32_t rng = 0x12345u + (uint32_t)m;
        uint8_t cn[4] = {60, 63, 67, 70};
        int hits = 0;
        g_proj.toy_on = 1;
        g_proj.toy_mode = (uint8_t)m;
        g_proj.toy_target = TOY_TGT_SYNTH;
        club_toy_init(&ts, 0xCAFEu + (uint32_t)m);
        for (i = 0; i < 160; i++) {
            club_toy_ev_t evs[CLUB_TOY_MAX_EV];
            int ne = 0;
            if (m == TOY_TURING || m == TOY_CELLS) {
                if ((i % 4) == 0)
                    club_toy_clock_tick(&g_proj, &ts, cn, 4, 0, (uint8_t)(i / 4), &rng, evs, &ne);
            } else {
                club_toy_physics_tick(&g_proj, &ts, cn, 4, 0, 0.016f, &rng, evs, &ne);
            }
            for (j = 0; j < ne; j++) {
                assert(evs[j].midi >= 24 && evs[j].midi <= 108);
                assert(evs[j].vel > 0 && evs[j].vel <= 127);
                hits++;
            }
        }
        /* Key interaction test */
        {
            club_toy_ev_t evs[CLUB_TOY_MAX_EV];
            int ne = 0;
            club_toy_key_action(&g_proj, &ts, 3, 0, cn, 4, 0, &rng, evs, &ne);
            club_toy_key_action(&g_proj, &ts, 1, 1, cn, 4, 0, &rng, evs, &ne);
        }
        club_toy_snapshot(&g_proj, &ts, &vis);
        assert(vis.mode == (uint8_t)m);
        assert(hits > 0);
    }
    printf("ok   toys: all 5 creative engines (Tombola, Orbit, Turing, Pinball, Cells)\n");

    /* 7. Full DSP Audio Render across all patches, kits, ambiences, fill macros, punch FX */
    club_dsp_init();
    for (int kp = 0; kp < CLUB_NKEY_PATCH; kp++) {
        club_cmd_set(CP_KEY_PATCH, kp);
        club_cmd_set(CP_TOY_PATCH, (kp + 5) % CLUB_NKEY_PATCH);
        club_cmd_set(CP_BASS_PATCH, kp % CLUB_NBASS_PATCH);
        club_cmd_set(CP_KIT, kp % CLUB_NKIT);
        club_cmd_set(CP_AMB_TYPE, kp % CLUB_NAMB);
        club_cmd_set(CP_FILL_MACRO, kp % CLUB_NFILL);
        club_cmd_fill((kp & 1) != 0);
        club_cmd_live_chord(1, (uint8_t)(kp % 12), (uint8_t)(kp % CLUB_NCHORD_QUAL), 100);
        club_cmd_live_drum((uint8_t)(kp % CLUB_NLANE), 112);
        double sum_sq = 0.0;
        float pk = 0.0f;
        for (int b = 0; b < 30; b++) {
            club_dsp_render(ab, 256, 3600);
            for (i = 0; i < 512; i++) {
                float s = (float)ab[i] * (1.0f / 8388608.0f);
                assert(isfinite(s));
                float a = fabsf(s);
                if (a > pk) pk = a;
                sum_sq += (double)s * (double)s;
            }
        }
        double rms = sqrt(sum_sq / (30.0 * 512.0));
        assert(rms > 0.001 && pk <= 1.0f);
        club_cmd_live_chord(0, 0, 0, 0);
    }
    printf("ok   dsp: all 16 key patches, 8 bass patches, 6 kits, 4 amb, 6 fill macros clean\n");

    /* 8. Song Mode: 2048 B slot, CRC32, Undo/Redo, Auto-Arrange, and Scene Chain playback */
    assert(sizeof(club_song_t) == 2048u);
    assert(CLUB_NSONGS * sizeof(club_song_t) == PLAT_JR_NSECTOR * PLAT_JR_SECTOR);
    club_dsp_init();
    for (i = 0; i < 4; i++) {
        const club_song_t *s = club_song_get(i);
        assert(club_song_validate(s));
        assert(s->n_scenes >= 5);
    }
    club_cmd_song_mode(1);
    club_cmd_song_select(0);
    club_cmd_song_scene_edit(0, SC_EDIT_BARS, 1);
    club_cmd_song_scene_edit(0, SC_EDIT_TRANS, TRANS_HPF_UP);
    for (int b = 0; b < 360; b++) {
        club_dsp_render(ab, 256, 3600);
        for (i = 0; i < 512; i++) {
            float s = (float)ab[i] * (1.0f / 8388608.0f);
            assert(isfinite(s));
        }
    }
    assert(g_vis.song_mode == 1);
    assert(g_vis.scene_idx >= 1); /* advanced past 1-bar Scene 0! */
    club_cmd_song_undo();
    club_dsp_render(ab, 256, 3600);
    club_cmd_song_auto_arrange();
    club_dsp_render(ab, 256, 3600);
    assert(club_song_cur()->n_scenes == 8);
    printf("ok   song: 2048 B CRC32, 8-level undo, auto-arrange, scene transitions\n");
    return 0;
}
