#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthesize 28 Deep House / UK 2-Step Drum & Vocal-Chop one-shots + 4 seamless Club Ambience loops
-> firmware/src/dsp/club_samples.h (16000 Hz, 4-bit IMA-ADPCM).
"""
import sys
from pathlib import Path
import numpy as np
from scipy.signal import butter, sosfilt

SR = 16000
BLOCK = 512

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
        4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
        22385, 24623, 27086, 29794, 32767]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]


def lp(x, hz):
    return sosfilt(butter(2, min(hz, SR * 0.48), "lowpass", fs=SR, output="sos"), x)


def hp(x, hz):
    return sosfilt(butter(2, max(hz, 20.0), "highpass", fs=SR, output="sos"), x)


def bp(x, lo, hi):
    return sosfilt(butter(2, [max(lo, 25.0), min(hi, SR * 0.47)], "bandpass", fs=SR, output="sos"), x)


def norm_peak(x, db=-0.8):
    pk = np.max(np.abs(x))
    if pk < 1e-9:
        return x
    return x * ((10.0 ** (db / 20.0)) / pk)


def norm_rms(x, target=0.12):
    rms = np.sqrt(np.mean(x * x))
    if rms < 1e-9:
        return x
    return np.clip(x * (target / rms), -0.95, 0.95)


def adpcm_encode_stream(pcm_f):
    pcm = np.clip(np.round(pcm_f * 32767.0), -32768, 32767).astype(np.int32)
    if len(pcm) % 2:
        pcm = np.append(pcm, 0)
    pred, idx = 0, 0
    out = bytearray()
    for i in range(0, len(pcm), 2):
        byte = 0
        for j in range(2):
            diff = int(pcm[i + j]) - pred
            st = STEP[idx]
            nib = 8 if diff < 0 else 0
            if diff < 0:
                diff = -diff
            delta = st >> 3
            if diff >= st:
                nib |= 4; diff -= st; delta += st
            if diff >= (st >> 1):
                nib |= 2; diff -= st >> 1; delta += st >> 1
            if diff >= (st >> 2):
                nib |= 1; delta += st >> 2
            pred += -delta if (nib & 8) else delta
            pred = max(-32768, min(32767, pred))
            idx = max(0, min(88, idx + INDEX[nib & 7]))
            byte |= (nib & 0xF) << (4 * j)
        out.append(byte)
    return len(pcm), bytes(out)


def adpcm_encode_blocks(pcm_f):
    pcm = np.clip(np.round(pcm_f * 32767.0), -32768, 32767).astype(np.int32)
    rem = len(pcm) % BLOCK
    if rem:
        pcm = np.pad(pcm, (0, BLOCK - rem))
    out = bytearray()
    for b in range(0, len(pcm), BLOCK):
        seg = pcm[b:b + BLOCK]
        pred, idx = int(seg[0]), 0
        out += int(pred).to_bytes(2, "little", signed=True) + bytes([idx, 0])
        for i in range(0, BLOCK, 2):
            byte = 0
            for j in range(2):
                if i + j == 0:
                    nib = 0
                else:
                    diff = int(seg[i + j]) - pred
                    st = STEP[idx]
                    nib = 8 if diff < 0 else 0
                    if diff < 0:
                        diff = -diff
                    delta = st >> 3
                    if diff >= st:
                        nib |= 4; diff -= st; delta += st
                    if diff >= (st >> 1):
                        nib |= 2; diff -= st >> 1; delta += st >> 1
                    if diff >= (st >> 2):
                        nib |= 1; delta += st >> 2
                    pred += -delta if (nib & 8) else delta
                    pred = max(-32768, min(32767, pred))
                    idx = max(0, min(88, idx + INDEX[nib & 7]))
                byte |= (nib & 0xF) << (4 * j)
            out.append(byte)
    return len(pcm), bytes(out)


def synth_drums(rng):
    def tgrid(sec):
        return np.arange(int(sec * SR), dtype=np.float64) / SR

    def pitch_env_sine(t, f0, f1, tau_p, tau_a):
        freq = f1 + (f0 - f1) * np.exp(-t / tau_p)
        phase = 2.0 * np.pi * np.cumsum(freq) / SR
        return np.sin(phase) * np.exp(-t / tau_a)

    samples = []

    # 0-4: Kicks
    # 0: 909 Deep House Kick
    t = tgrid(0.28)
    k = pitch_env_sine(t, 175.0, 52.0, 0.022, 0.14)
    click = lp(rng.standard_normal(len(t)), 2800.0) * np.exp(-t / 0.005) * 0.36
    samples.append(("909 Deep", norm_peak(np.tanh((k + click) * 1.45), -0.6)))

    # 1: UKG Tight (snappy 2-step kick, fast decay)
    t = tgrid(0.18)
    k = pitch_env_sine(t, 220.0, 58.0, 0.014, 0.075)
    click = bp(rng.standard_normal(len(t)), 1400.0, 4200.0) * np.exp(-t / 0.004) * 0.42
    samples.append(("UKG Tight", norm_peak(np.tanh((k + click) * 1.5), -0.6)))

    # 2: Sub London (deep subby 46 Hz punch)
    t = tgrid(0.32)
    k = pitch_env_sine(t, 145.0, 46.0, 0.024, 0.18)
    click = lp(rng.standard_normal(len(t)), 1800.0) * np.exp(-t / 0.004) * 0.25
    samples.append(("Sub London", norm_peak(np.tanh((k + click) * 1.3), -0.6)))

    # 3: Jazz House Kick (warm rounded acoustic-hybrid thump)
    t = tgrid(0.24)
    k = pitch_env_sine(t, 155.0, 56.0, 0.018, 0.11)
    k += np.sin(2.0 * np.pi * 114.0 * t) * np.exp(-t / 0.03) * 0.28
    samples.append(("Jazz House", norm_peak(lp(np.tanh(k * 1.25), 2400.0), -0.6)))

    # 4: Speed Garage Kick (hard club punch)
    t = tgrid(0.22)
    k = pitch_env_sine(t, 260.0, 55.0, 0.016, 0.11)
    click = hp(rng.standard_normal(len(t)), 1200.0) * np.exp(-t / 0.005) * 0.48
    samples.append(("Speed Grg", norm_peak(np.tanh((k + click) * 1.7), -0.6)))

    # 5-8: Snares
    # 5: 909 Snare
    t = tgrid(0.18)
    body = pitch_env_sine(t, 240.0, 165.0, 0.016, 0.055) * 0.65
    snappy = bp(rng.standard_normal(len(t)), 1100.0, 6200.0) * np.exp(-t / 0.065) * 0.72
    samples.append(("909 Snare", norm_peak(np.tanh((body + snappy) * 1.3), -0.8)))

    # 6: UKG Crack (tight high-tuned 2-step crack)
    t = tgrid(0.14)
    body = pitch_env_sine(t, 340.0, 210.0, 0.012, 0.04) * 0.7
    crack = hp(rng.standard_normal(len(t)), 1800.0) * np.exp(-t / 0.045) * 0.78
    samples.append(("UKG Crack", norm_peak(np.tanh((body + crack) * 1.5), -0.6)))

    # 7: Rim Snare (woody garage hybrid)
    t = tgrid(0.14)
    body = np.sin(2.0 * np.pi * 390.0 * t) * np.exp(-t / 0.025) * 0.7
    body += np.sin(2.0 * np.pi * 680.0 * t) * np.exp(-t / 0.016) * 0.35
    snap = bp(rng.standard_normal(len(t)), 1600.0, 5400.0) * np.exp(-t / 0.04) * 0.55
    samples.append(("Rim Snare", norm_peak(body + snap, -0.8)))

    # 8: Dusty Snare
    t = tgrid(0.17)
    body = pitch_env_sine(t, 215.0, 148.0, 0.018, 0.06) * 0.65
    noise = bp(rng.standard_normal(len(t)), 850.0, 4400.0) * np.exp(-t / 0.07) * 0.6
    samples.append(("Dusty Snr", norm_peak(lp(body + noise, 4800.0), -0.8)))

    # 9-11: Rims
    # 9: 909 Rim
    t = tgrid(0.07)
    r = (np.sin(2.0 * np.pi * 465.0 * t) * np.exp(-t / 0.012) +
         np.sin(2.0 * np.pi * 1650.0 * t) * np.exp(-t / 0.006) * 0.65)
    samples.append(("909 Rim", norm_peak(np.tanh(r * 1.6), -0.8)))

    # 10: Wood Ghost (classic UKG skippy ghost rim!)
    t = tgrid(0.06)
    r = (np.sin(2.0 * np.pi * 590.0 * t) * np.exp(-t / 0.010) +
         np.sin(2.0 * np.pi * 1120.0 * t) * np.exp(-t / 0.006) * 0.5)
    samples.append(("Wood Ghost", norm_peak(r, -1.0)))

    # 11: Click Rim
    t = tgrid(0.045)
    r = bp(rng.standard_normal(len(t)), 1900.0, 5200.0) * np.exp(-t / 0.004)
    r += np.sin(2.0 * np.pi * 880.0 * t) * np.exp(-t / 0.007) * 0.5
    samples.append(("Click Rim", norm_peak(r, -0.8)))

    # 12-14: Closed Hats
    # 12: 909 CHat (metallic 6-oscillator cluster + HP noise)
    t = tgrid(0.075)
    ratios = [205.3, 304.4, 369.6, 522.7, 540.0, 800.0]
    metal = sum(np.sign(np.sin(2.0 * np.pi * f * t)) for f in ratios) / 6.0
    h = hp(metal + rng.standard_normal(len(t)) * 0.65, 4200.0) * np.exp(-t / 0.020)
    samples.append(("909 CHat", norm_peak(h, -1.2)))

    # 13: UKG Shuffle Hat (ultra-tight snappy shuffle hat)
    t = tgrid(0.055)
    h = hp(rng.standard_normal(len(t)), 4600.0) * np.exp(-t / 0.013)
    samples.append(("UKG ShufH", norm_peak(h, -1.2)))

    # 14: Dusty CHat
    t = tgrid(0.065)
    h = bp(rng.standard_normal(len(t)), 3200.0, 6800.0) * np.exp(-t / 0.018)
    samples.append(("Dusty CHt", norm_peak(h, -1.2)))

    # 15-17: Open Hats & Ride
    # 15: 909 OHat
    t = tgrid(0.28)
    metal = sum(np.sign(np.sin(2.0 * np.pi * f * t)) for f in ratios) / 6.0
    oh = hp(metal + rng.standard_normal(len(t)) * 0.65, 3800.0) * np.exp(-t / 0.11)
    samples.append(("909 OHat", norm_peak(oh, -1.2)))

    # 16: UKG Sizzle (tight garage open hat)
    t = tgrid(0.18)
    oh = hp(rng.standard_normal(len(t)), 4200.0) * np.exp(-t / 0.065)
    samples.append(("UKG Sizzl", norm_peak(oh, -1.2)))

    # 17: Dark Ride (deep house offbeat ride cymbal)
    t = tgrid(0.32)
    metal_rd = sum(np.sign(np.sin(2.0 * np.pi * f * t)) for f in ratios) / 6.0
    rd = hp(metal_rd * 0.8 + rng.standard_normal(len(t)) * 0.4, 2800.0) * np.exp(-t / 0.14)
    rd += np.sin(2.0 * np.pi * 640.0 * t) * np.exp(-t / 0.09) * 0.25
    samples.append(("Dark Ride", norm_peak(rd, -1.2)))

    # 18-20: Claps & Snaps
    # 18: 909 Clap (4 staggered bursts + tail)
    t = tgrid(0.20)
    env = np.zeros_like(t)
    for d in (0.0, 0.010, 0.020, 0.030):
        m = t >= d
        env[m] += np.exp(-(t[m] - d) / 0.0045) * 0.8
    env += np.exp(-np.maximum(t - 0.030, 0.0) / 0.062) * (t >= 0.030) * 0.65
    clp = bp(rng.standard_normal(len(t)), 950.0, 4200.0) * env
    samples.append(("909 Clap", norm_peak(np.tanh(clp * 1.4), -0.8)))

    # 19: UKG Snap
    t = tgrid(0.10)
    sn = bp(rng.standard_normal(len(t)), 1500.0, 4800.0) * np.exp(-t / 0.016)
    sn += np.sin(2.0 * np.pi * 1250.0 * t) * np.exp(-t / 0.011) * 0.45
    samples.append(("UKG Snap", norm_peak(sn, -0.8)))

    # 20: Rave Clap (wide stacked clap)
    t = tgrid(0.24)
    env = np.zeros_like(t)
    for d in (0.0, 0.013, 0.025, 0.038):
        m = t >= d
        env[m] += np.exp(-(t[m] - d) / 0.006) * 0.75
    env += np.exp(-np.maximum(t - 0.038, 0.0) / 0.08) * (t >= 0.038) * 0.7
    clp = bp(rng.standard_normal(len(t)), 750.0, 5200.0) * env
    samples.append(("Rave Clap", norm_peak(np.tanh(clp * 1.3), -0.8)))

    # 21-23: Percs
    # 21: Deep Conga
    t = tgrid(0.18)
    cg = pitch_env_sine(t, 330.0, 225.0, 0.018, 0.08)
    cg += np.sin(2.0 * np.pi * 450.0 * t) * np.exp(-t / 0.03) * 0.25
    samples.append(("Deep Cong", norm_peak(cg, -1.0)))

    # 22: UKG Bongo
    t = tgrid(0.13)
    bg = pitch_env_sine(t, 520.0, 345.0, 0.012, 0.05)
    samples.append(("UKG Bongo", norm_peak(bg, -1.0)))

    # 23: Club Tom
    t = tgrid(0.22)
    tm = pitch_env_sine(t, 210.0, 118.0, 0.024, 0.11)
    samples.append(("Club Tom", norm_peak(np.tanh(tm * 1.25), -0.8)))

    # 24-27: Shaker, Vocal Chops, Dub Zap
    # 24: Club Shaker
    t = tgrid(0.085)
    sh = hp(rng.standard_normal(len(t)), 3400.0) * (1.0 - np.exp(-t / 0.012)) * np.exp(-t / 0.032)
    samples.append(("Club Shak", norm_peak(sh, -1.4)))

    # 25: Vox Chop A (UKG pitched "ah/ooh" formant vocal chop!)
    t = tgrid(0.20)
    f0 = 293.66 * (1.0 - 0.06 * (t / 0.20))  # D4 subtle pitch glide
    ph = 2.0 * np.pi * np.cumsum(f0) / SR
    saw = 2.0 * ((ph / (2.0 * np.pi)) % 1.0) - 1.0
    v1 = bp(saw, 620.0, 920.0) * 1.2 + bp(saw, 1100.0, 1450.0) * 0.7 + bp(saw, 2300.0, 2900.0) * 0.35
    env = (1.0 - np.exp(-t / 0.010)) * np.exp(-t / 0.085)
    samples.append(("Vox ChopA", norm_peak(v1 * env, -0.8)))

    # 26: Vox Chop B (UKG high "eh/hey" formant chop!)
    t = tgrid(0.16)
    f0 = 392.0 * (1.0 + 0.08 * np.exp(-t / 0.04))  # G4 scoop
    ph = 2.0 * np.pi * np.cumsum(f0) / SR
    saw = 2.0 * ((ph / (2.0 * np.pi)) % 1.0) - 1.0
    v2 = bp(saw, 500.0, 750.0) * 1.0 + bp(saw, 1650.0, 2150.0) * 0.85 + bp(saw, 2500.0, 3100.0) * 0.4
    env = (1.0 - np.exp(-t / 0.008)) * np.exp(-t / 0.065)
    samples.append(("Vox ChopB", norm_peak(v2 * env, -0.8)))

    # 27: Dub Zap (resonant dub-house laser/perc zap)
    t = tgrid(0.15)
    zp = pitch_env_sine(t, 1400.0, 140.0, 0.020, 0.06)
    samples.append(("Dub Zap", norm_peak(np.tanh(zp * 1.4), -0.8)))

    return samples


def synth_ambience(rng):
    # 4 seamless club ambience loops (2.0 seconds = 32000 samples, ~16 KB ADPCM each)
    n = 32256  # 63 * 512
    t = np.arange(n, dtype=np.float64) / SR
    loops = []

    # 0: CLUB RM — muffled late-night underground club room thump & chatter haze
    chatter = bp(rng.standard_normal(n), 280.0, 1100.0) * 0.14
    sub_pulse = np.sin(2.0 * np.pi * (128.0 / 60.0) * t)
    hum = lp(rng.standard_normal(n), 180.0) * (0.28 + 0.18 * np.maximum(sub_pulse, 0.0))
    loops.append(("CLUB RM", norm_rms(chatter + hum, 0.09)))

    # 1: RAIN ST — midnight neon street rain
    rain = bp(rng.standard_normal(n), 900.0, 6200.0) * 0.25
    for _ in range(90):
        idx = int(rng.integers(0, n - 400))
        drop_t = np.arange(400) / SR
        rain[idx:idx + 400] += bp(rng.standard_normal(400), 1600.0, 4800.0) * np.exp(-drop_t / 0.008) * 0.22
    loops.append(("RAIN ST", norm_rms(rain, 0.10)))

    # 2: VINYL — warm 12-inch dubplate crackle & hiss
    hiss = bp(rng.standard_normal(n), 700.0, 5200.0) * 0.10
    crackle = np.zeros(n)
    for _ in range(110):
        idx = int(rng.integers(0, n - 80))
        ct = np.arange(80) / SR
        crackle[idx:idx + 80] += rng.choice([-1.0, 1.0]) * np.exp(-ct / 0.0012) * float(rng.uniform(0.25, 0.75))
    loops.append(("VINYL", norm_rms(hiss + hp(crackle, 900.0), 0.10)))

    # 3: NEON HUM — VA-11 bar neon transformer hum + gentle ice clinks
    neon = (np.sin(2.0 * np.pi * 120.0 * t) * 0.14 +
            np.sin(2.0 * np.pi * 240.0 * t) * 0.07 +
            bp(rng.standard_normal(n), 400.0, 2200.0) * 0.08)
    for _ in range(6):
        idx = int(rng.integers(0, n - 1200))
        ct = np.arange(1200) / SR
        clink = (np.sin(2.0 * np.pi * 2450.0 * ct) + 0.6 * np.sin(2.0 * np.pi * 3820.0 * ct)) * np.exp(-ct / 0.022)
        neon[idx:idx + 1200] += clink * 0.24
    loops.append(("NEON HUM", norm_rms(neon, 0.09)))

    return loops


def fmt_bytes(b):
    lines = []
    for k in range(0, len(b), 16):
        lines.append("    " + ", ".join(f"0x{x:02X}" for x in b[k:k + 16]))
    return ",\n".join(lines)


def main():
    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("firmware/src/dsp/club_samples.h")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(20261201)
    drums = synth_drums(rng)
    ambs = synth_ambience(rng)

    with out_path.open("w") as f:
        f.write("/* SPDX-License-Identifier: GPL-3.0-only */\n")
        f.write("/* Auto-generated by tools/gen_club_samples.py — DO NOT EDIT. */\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write(f"#define CLUB_SMP_RATE      {SR}\n")
        f.write(f"#define CLUB_ADPCM_BLOCK   {BLOCK}\n")
        f.write(f"#define CLUB_NDRUM_SMP     {len(drums)}\n")
        f.write(f"#define CLUB_NAMB_SMP      {len(ambs)}\n\n")
        f.write("typedef struct {\n    const char *name;\n    uint32_t samples;\n    const uint8_t *data;\n} club_smp_t;\n\n")

        total_bytes = 0
        for i, (name, pcm) in enumerate(drums):
            ns, enc = adpcm_encode_stream(pcm)
            total_bytes += len(enc)
            f.write(f"static const uint8_t club_drum_raw_{i}[{len(enc)}] = {{\n{fmt_bytes(enc)}\n}};\n")
        f.write("\nstatic const club_smp_t CLUB_DRUM_SMP[CLUB_NDRUM_SMP] = {\n")
        for i, (name, pcm) in enumerate(drums):
            ns, _ = adpcm_encode_stream(pcm)
            f.write(f'    {{"{name}", {ns}u, club_drum_raw_{i}}},\n')
        f.write("};\n\n")

        for i, (name, pcm) in enumerate(ambs):
            ns, enc = adpcm_encode_blocks(pcm)
            total_bytes += len(enc)
            f.write(f"static const uint8_t club_amb_raw_{i}[{len(enc)}] = {{\n{fmt_bytes(enc)}\n}};\n")
        f.write("\nstatic const club_smp_t CLUB_AMB[CLUB_NAMB_SMP] = {\n")
        for i, (name, pcm) in enumerate(ambs):
            ns, _ = adpcm_encode_blocks(pcm)
            f.write(f'    {{"{name}", {ns}u, club_amb_raw_{i}}},\n')
        f.write("};\n\n")
        f.write("static const char *const CLUB_AMB_NAME[CLUB_NAMB_SMP] = {\n")
        for name, _ in ambs:
            f.write(f'    "{name}",\n')
        f.write("};\n")
    print(f"wrote {out_path} ({total_bytes} B total ADPCM)")


if __name__ == "__main__":
    main()
