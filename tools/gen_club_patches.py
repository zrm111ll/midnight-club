#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate Midnight Club's 16 Deep House / UKG Synth & Stab + 8 Club Bass FM6 patches
-> firmware/src/dsp/club_patches.h."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fumi_patches import op, voice, pack  # noqa: E402

# Keys / Chord Stab / Toy Synth patches: (name, voice_155, warmth, chorus_amt, gain_pct)
KEYS_PATCHES = [
    # 0: M1 Organ — classic Korg M1 percussive house organ (Alg 32 additive + 4' click)
    ("M1 Organ", voice("M1 Organ", 32, [
        op(r=(99, 70, 40, 62), l=(99, 85, 70, 0), ol=98, fc=1, kvs=2),
        op(r=(99, 68, 38, 62), l=(99, 80, 65, 0), ol=92, fc=2, det=6, kvs=2),
        op(r=(99, 80, 55, 68), l=(99, 0, 0, 0), ol=84, fc=3, kvs=2),
        op(r=(99, 88, 62, 72), l=(99, 0, 0, 0), ol=78, fc=4, det=9, kvs=2),
        op(r=(99, 65, 36, 62), l=(99, 72, 55, 0), ol=76, fc=0, det=7, kvs=1),  # sub octave
        op(r=(99, 92, 70, 75), l=(99, 0, 0, 0), ol=72, fc=6, kvs=3),           # key click
    ], fb=2, lfs=22, lamd=8, trnsp=24), 18, 45, 90),

    # 1: Deep Stab — punchy Detroit/Chicago minor7th FM house chord stab
    ("Deep Stab", voice("Deep Stab", 5, [
        op(r=(99, 54, 28, 56), l=(99, 72, 0, 0), ol=99, kvs=3, rs=2),
        op(r=(99, 68, 42, 60), l=(99, 28, 0, 0), ol=82, fc=1, kvs=4, rs=3),
        op(r=(99, 52, 26, 56), l=(99, 70, 0, 0), ol=92, det=11, kvs=3, rs=2),
        op(r=(99, 74, 48, 62), l=(99, 20, 0, 0), ol=74, fc=2, kvs=4, rs=3),
        op(r=(99, 62, 34, 58), l=(99, 64, 0, 0), ol=80, fc=1, det=4, kvs=3),
        op(r=(99, 80, 54, 65), l=(99, 14, 0, 0), ol=68, fc=3, kvs=4),
    ], fb=4, lfs=18, lpmd=6, lpms=1, trnsp=24), 24, 55, 98),

    # 2: Juno Warm — lush Roland Juno-style chorus polysynth
    ("Juno Warm", voice("Juno Warm", 5, [
        op(r=(88, 36, 22, 46), l=(99, 86, 80, 0), ol=95, det=5, kvs=2),
        op(r=(90, 48, 28, 50), l=(99, 58, 42, 0), ol=76, fc=1, kvs=3),
        op(r=(86, 36, 22, 46), l=(99, 86, 80, 0), ol=93, det=12, kvs=2),
        op(r=(88, 52, 30, 52), l=(99, 52, 38, 0), ol=72, fc=2, kvs=3),
        op(r=(84, 38, 24, 46), l=(99, 82, 74, 0), ol=78, fc=1, det=3, kvs=2),
        op(r=(88, 60, 34, 52), l=(99, 36, 24, 0), ol=64, fc=3, kvs=3),
    ], fb=3, lfs=24, lpmd=10, lamd=8, lpms=1, trnsp=24), 30, 75, 94),

    # 3: DX Rhodes — glassy late-night club electric piano
    ("DX Rhodes", voice("DX Rhodes", 5, [
        op(r=(99, 28, 16, 46), l=(99, 82, 0, 0), ol=99, kvs=2, rs=2, ams=1),
        op(r=(99, 46, 24, 50), l=(99, 48, 0, 0), ol=70, fc=1, kvs=4, rs=3),
        op(r=(99, 26, 15, 46), l=(99, 80, 0, 0), ol=88, det=10, kvs=2, rs=2, ams=1),
        op(r=(99, 76, 50, 58), l=(99, 10, 0, 0), ol=66, fc=14, kvs=4, rs=4),
        op(r=(99, 34, 20, 48), l=(99, 74, 0, 0), ol=74, fc=1, det=4, kvs=3, ams=1),
        op(r=(99, 60, 36, 52), l=(99, 24, 0, 0), ol=58, fc=7, kvs=5),
    ], fb=1, lfs=26, lamd=18, trnsp=24), 16, 50, 102),

    # 4: Garage Plk — snappy UKG bouncy short FM pluck
    ("Garage Plk", voice("Garage Plk", 5, [
        op(r=(99, 64, 36, 62), l=(99, 62, 0, 0), ol=99, kvs=3, rs=3),
        op(r=(99, 76, 46, 64), l=(99, 20, 0, 0), ol=80, fc=2, kvs=4, rs=3),
        op(r=(99, 62, 34, 62), l=(99, 60, 0, 0), ol=88, det=9, kvs=3),
        op(r=(99, 82, 52, 66), l=(99, 12, 0, 0), ol=70, fc=4, kvs=4),
        op(r=(99, 68, 40, 62), l=(99, 54, 0, 0), ol=76, fc=1, det=5, kvs=3),
        op(r=(99, 86, 58, 68), l=(99, 0, 0, 0), ol=62, fc=7, kvs=4),
    ], fb=3, trnsp=24), 12, 35, 104),

    # 5: Dub Chord — deep resonant dub-techno/house chord stab
    ("Dub Chord", voice("Dub Chord", 16, [
        op(r=(96, 44, 24, 48), l=(99, 76, 0, 0), ol=99, kvs=2, rs=2),
        op(r=(98, 60, 32, 54), l=(99, 34, 0, 0), ol=78, fc=1, kvs=4),
        op(r=(98, 56, 30, 52), l=(99, 44, 0, 0), ol=66, fc=2, det=8, kvs=3),
        op(r=(99, 72, 44, 58), l=(99, 20, 0, 0), ol=62, fc=3, kvs=4),
        op(r=(99, 66, 38, 56), l=(99, 30, 0, 0), ol=58, fc=4, kvs=4),
        op(r=(99, 78, 48, 60), l=(99, 14, 0, 0), ol=52, fc=1, det=11, kvs=3),
    ], fb=5, trnsp=24), 36, 40, 96),

    # 6: Velvet Pad — atmospheric midnight lounge pad
    ("Velvet Pad", voice("Velvet Pad", 5, [
        op(r=(34, 38, 99, 28), l=(99, 94, 92, 0), ol=90, det=4, ams=1),
        op(r=(28, 36, 99, 30), l=(99, 84, 82, 0), ol=66, fc=1, kvs=1),
        op(r=(32, 38, 99, 28), l=(99, 94, 92, 0), ol=88, det=12, ams=1),
        op(r=(26, 34, 99, 30), l=(99, 82, 80, 0), ol=62, fc=2, kvs=1),
        op(r=(26, 36, 99, 26), l=(99, 90, 88, 0), ol=78, fc=2, det=7, ams=1),
        op(r=(24, 34, 99, 28), l=(99, 78, 76, 0), ol=52, fc=1),
    ], fb=3, lfs=14, lpmd=10, lamd=14, lpms=1, trnsp=24), 40, 80, 88),

    # 7: Wurli Club — funky gritty club Wurlitzer
    ("Wurli Club", voice("Wurli Club", 5, [
        op(r=(99, 32, 18, 50), l=(99, 78, 0, 0), ol=99, kvs=2, rs=2, ams=1),
        op(r=(99, 52, 28, 54), l=(99, 54, 0, 0), ol=78, fc=2, kvs=5, rs=3),
        op(r=(99, 34, 20, 50), l=(99, 76, 0, 0), ol=86, det=9, kvs=2, ams=1),
        op(r=(99, 64, 38, 56), l=(99, 32, 0, 0), ol=70, fc=3, kvs=5),
        op(r=(99, 42, 24, 52), l=(99, 68, 0, 0), ol=76, fc=1, det=5, kvs=3),
        op(r=(99, 76, 45, 56), l=(99, 18, 0, 0), ol=62, fc=6, kvs=5),
    ], fb=4, lfs=30, lamd=24, trnsp=24), 22, 40, 98),

    # 8: Glass Bell — crystal cyber-bar chime (great for Tombola & Orbit!)
    ("Glass Bell", voice("Glass Bell", 5, [
        op(r=(99, 30, 16, 40), l=(99, 82, 0, 0), ol=96, kvs=2, rs=2),
        op(r=(99, 60, 32, 46), l=(99, 34, 0, 0), ol=64, fc=5, kvs=3),
        op(r=(99, 28, 16, 40), l=(99, 82, 0, 0), ol=88, fc=2, det=10, kvs=2),
        op(r=(99, 72, 42, 50), l=(99, 18, 0, 0), ol=58, fc=7, kvs=3),
        op(r=(99, 42, 24, 44), l=(99, 68, 0, 0), ol=72, fc=1, det=4, kvs=2),
        op(r=(99, 82, 54, 56), l=(99, 0, 0, 0), ol=48, fc=11),
    ], fb=0, trnsp=24), 10, 55, 98),

    # 9: UKG VoxSyn — formant-like nasal garage synth chord
    ("UKG VoxSyn", voice("UKG VoxSyn", 5, [
        op(r=(90, 42, 24, 52), l=(99, 84, 72, 0), ol=96, kvs=2),
        op(r=(94, 56, 34, 56), l=(99, 48, 32, 0), ol=78, fc=3, kvs=3),
        op(r=(88, 40, 22, 52), l=(99, 82, 70, 0), ol=90, det=11, kvs=2),
        op(r=(96, 62, 38, 58), l=(99, 36, 22, 0), ol=72, fc=5, kvs=3),
        op(r=(86, 44, 24, 52), l=(99, 78, 66, 0), ol=78, fc=1, det=5, kvs=2),
        op(r=(94, 68, 40, 58), l=(99, 28, 18, 0), ol=62, fc=4),
    ], fb=3, lfs=28, lpmd=8, lpms=1, trnsp=24), 25, 65, 94),

    # 10: Acid 303 — squelchy FM resonant acid lead/arp
    ("Acid 303", voice("Acid 303", 16, [
        op(r=(99, 58, 30, 62), l=(99, 72, 0, 0), ol=99, kvs=3),
        op(r=(99, 74, 42, 64), l=(99, 32, 0, 0), ol=84, fc=1, kvs=4),
        op(r=(99, 64, 34, 62), l=(99, 54, 0, 0), ol=78, fc=3, kvs=4),
        op(r=(99, 78, 48, 66), l=(99, 24, 0, 0), ol=74, fc=2, kvs=4),
        op(r=(99, 70, 40, 64), l=(99, 40, 0, 0), ol=68, fc=5, kvs=3),
        op(r=(99, 82, 52, 66), l=(99, 20, 0, 0), ol=64, fc=1, det=7),
    ], fb=6, trnsp=24), 15, 25, 94),

    # 11: Rave Piano — bright Korg M1/90s house piano
    ("Rave Piano", voice("Rave Piano", 5, [
        op(r=(99, 40, 22, 52), l=(99, 78, 0, 0), ol=99, kvs=2, rs=2),
        op(r=(99, 58, 32, 56), l=(99, 46, 0, 0), ol=80, fc=1, kvs=4, rs=3),
        op(r=(99, 38, 21, 52), l=(99, 78, 0, 0), ol=92, det=10, kvs=2, rs=2),
        op(r=(99, 66, 38, 58), l=(99, 34, 0, 0), ol=72, fc=2, kvs=4, rs=3),
        op(r=(99, 46, 26, 54), l=(99, 70, 0, 0), ol=78, fc=1, det=5, kvs=3),
        op(r=(99, 78, 50, 62), l=(99, 16, 0, 0), ol=66, fc=4, kvs=4),
    ], fb=3, trnsp=24), 14, 50, 96),

    # 12: Kalimba FM — woody marimba/kalimba percussive synth
    ("Kalimba FM", voice("Kalimba FM", 5, [
        op(r=(99, 44, 24, 50), l=(99, 66, 0, 0), ol=98, kvs=2, rs=2),
        op(r=(99, 76, 48, 58), l=(99, 10, 0, 0), ol=74, fc=4, kvs=4),
        op(r=(99, 42, 24, 50), l=(99, 66, 0, 0), ol=86, fc=1, det=9, kvs=2),
        op(r=(99, 82, 54, 62), l=(99, 0, 0, 0), ol=66, fc=9, kvs=3),
        op(r=(99, 62, 38, 56), l=(99, 44, 0, 0), ol=70, fc=2, det=4, kvs=3),
        op(r=(99, 88, 62, 65), l=(99, 0, 0, 0), ol=48, fc=7),
    ], fb=2, trnsp=24), 16, 30, 104),

    # 13: Neon Lead — glossy cyberpunk portamento-style lead
    ("Neon Lead", voice("Neon Lead", 5, [
        op(r=(96, 48, 28, 56), l=(99, 86, 78, 0), ol=96, det=4, kvs=2),
        op(r=(98, 58, 34, 58), l=(99, 54, 40, 0), ol=78, fc=1, kvs=3),
        op(r=(95, 48, 28, 56), l=(99, 86, 78, 0), ol=92, det=11, kvs=2),
        op(r=(98, 62, 36, 58), l=(99, 46, 32, 0), ol=72, fc=2, kvs=3),
        op(r=(94, 52, 30, 56), l=(99, 80, 72, 0), ol=78, fc=2, det=7, kvs=2),
        op(r=(96, 66, 40, 60), l=(99, 34, 24, 0), ol=64, fc=3),
    ], fb=4, lfs=24, lpmd=14, lpms=2, trnsp=24), 18, 60, 92),

    # 14: Chord Str — classic house disco string ensemble
    ("Chord Str", voice("Chord Str", 5, [
        op(r=(56, 46, 99, 42), l=(99, 92, 88, 0), ol=94, det=3, kvs=1),
        op(r=(52, 44, 99, 42), l=(99, 74, 68, 0), ol=76, fc=1, kvs=2),
        op(r=(54, 46, 99, 42), l=(99, 92, 88, 0), ol=90, det=12, kvs=1),
        op(r=(50, 44, 99, 42), l=(99, 70, 64, 0), ol=70, fc=2, kvs=2),
        op(r=(48, 44, 99, 40), l=(99, 88, 82, 0), ol=78, fc=2, det=8, kvs=1),
        op(r=(48, 42, 99, 42), l=(99, 64, 58, 0), ol=64, fc=3),
    ], fb=4, lfs=22, lpmd=14, lpms=2, trnsp=24), 28, 70, 90),

    # 15: Sub Pluck — warm muted deep house arp pluck
    ("Sub Pluck", voice("Sub Pluck", 5, [
        op(r=(99, 52, 26, 56), l=(99, 68, 0, 0), ol=99, kvs=2),
        op(r=(99, 68, 38, 60), l=(99, 22, 0, 0), ol=68, fc=1, kvs=4),
        op(r=(99, 50, 24, 56), l=(99, 66, 0, 0), ol=88, det=8, kvs=2),
        op(r=(99, 74, 44, 62), l=(99, 12, 0, 0), ol=56, fc=2, kvs=3),
        op(r=(99, 58, 32, 58), l=(99, 56, 0, 0), ol=72, fc=0, det=4, kvs=2),
        op(r=(99, 78, 48, 64), l=(99, 0, 0, 0), ol=46, fc=3),
    ], fb=2, trnsp=24), 38, 35, 102),
]

# Club Bass patches: (name, voice_155, warmth, gain_pct)
BASS_PATCHES = [
    # 0: M1 OrgBs — iconic 90s Deep House / UKG Korg M1 organ bass!
    ("M1 OrgBs", voice("M1 OrgBs", 32, [
        op(r=(99, 62, 34, 62), l=(99, 76, 48, 0), ol=99, fc=1, kvs=1),
        op(r=(99, 66, 38, 62), l=(99, 68, 38, 0), ol=90, fc=2, det=7, kvs=2),
        op(r=(99, 76, 48, 66), l=(99, 0, 0, 0), ol=82, fc=3, kvs=2),
        op(r=(99, 86, 62, 70), l=(99, 0, 0, 0), ol=74, fc=4, kvs=2),
        op(r=(99, 56, 30, 60), l=(99, 84, 64, 0), ol=86, fc=0, det=4, kvs=0),
        op(r=(99, 92, 70, 74), l=(99, 0, 0, 0), ol=68, fc=6, kvs=2),
    ], fb=2, trnsp=24), 20, 96),

    # 1: UKG Sub — ultra-clean weighty 2-step sine-triangle sub bass
    ("UKG Sub", voice("UKG Sub", 5, [
        op(r=(99, 44, 24, 58), l=(99, 92, 82, 0), ol=99, fc=1, kvs=0),
        op(r=(99, 62, 36, 60), l=(99, 26, 12, 0), ol=48, fc=1, kvs=2),
        op(r=(99, 46, 26, 58), l=(99, 88, 76, 0), ol=86, fc=1, det=5, kvs=0),
        op(r=(99, 68, 40, 62), l=(99, 16, 0, 0), ol=38, fc=2, kvs=2),
        op(r=(99, 50, 28, 58), l=(99, 78, 60, 0), ol=64, fc=2, det=3, kvs=1),
        op(r=(99, 76, 48, 64), l=(99, 0, 0, 0), ol=28, fc=3),
    ], fb=1, trnsp=24), 45, 112),

    # 2: Reese Dark — detuned dark UKG/Bassline Reese growl
    ("Reese Dark", voice("Reese Dark", 5, [
        op(r=(92, 42, 24, 54), l=(99, 92, 86, 0), ol=98, fc=1, det=2, kvs=1),
        op(r=(94, 52, 30, 56), l=(99, 72, 60, 0), ol=80, fc=1, kvs=2),
        op(r=(90, 42, 24, 54), l=(99, 92, 86, 0), ol=96, fc=1, det=13, kvs=1),
        op(r=(92, 54, 30, 56), l=(99, 68, 54, 0), ol=76, fc=2, kvs=2),
        op(r=(88, 44, 26, 54), l=(99, 88, 80, 0), ol=82, fc=2, det=9, kvs=1),
        op(r=(90, 58, 34, 58), l=(99, 58, 46, 0), ol=72, fc=1),
    ], fb=5, lfs=18, lpmd=10, lpms=1, trnsp=24), 30, 94),

    # 3: Donk FM — classic UK Garage / Bassline hollow metallic donk!
    ("Donk FM", voice("Donk FM", 5, [
        op(r=(99, 60, 34, 62), l=(99, 66, 0, 0), ol=99, fc=1, kvs=1),
        op(r=(99, 74, 48, 66), l=(99, 14, 0, 0), ol=84, fc=2, kvs=3),
        op(r=(99, 58, 32, 62), l=(99, 64, 0, 0), ol=88, fc=1, det=8, kvs=1),
        op(r=(99, 82, 54, 68), l=(99, 0, 0, 0), ol=76, fc=3, kvs=3),
        op(r=(99, 64, 38, 62), l=(99, 56, 0, 0), ol=72, fc=0, det=4, kvs=1),
        op(r=(99, 86, 58, 70), l=(99, 0, 0, 0), ol=64, fc=5),
    ], fb=3, trnsp=24), 18, 102),

    # 4: Deep 101 — punchy Roland SH-101 house bass
    ("Deep 101", voice("Deep 101", 5, [
        op(r=(99, 54, 30, 60), l=(99, 78, 54, 0), ol=99, fc=1, kvs=1),
        op(r=(99, 68, 42, 64), l=(99, 34, 18, 0), ol=76, fc=1, kvs=3),
        op(r=(99, 52, 28, 60), l=(99, 76, 50, 0), ol=88, fc=1, det=7, kvs=1),
        op(r=(99, 72, 46, 64), l=(99, 26, 10, 0), ol=66, fc=2, kvs=3),
        op(r=(99, 58, 34, 60), l=(99, 70, 44, 0), ol=72, fc=0, kvs=1),
        op(r=(99, 78, 50, 66), l=(99, 18, 0, 0), ol=56, fc=3),
    ], fb=4, trnsp=24), 28, 102),

    # 5: Wobble Bs — LFO-modulated UKG bassline
    ("Wobble Bs", voice("Wobble Bs", 5, [
        op(r=(96, 46, 26, 56), l=(99, 88, 76, 0), ol=99, fc=1, kvs=1, ams=2),
        op(r=(98, 56, 32, 58), l=(99, 64, 48, 0), ol=80, fc=1, kvs=2, ams=3),
        op(r=(94, 46, 26, 56), l=(99, 88, 76, 0), ol=90, fc=1, det=10, kvs=1, ams=2),
        op(r=(96, 58, 34, 58), l=(99, 58, 42, 0), ol=74, fc=2, kvs=2, ams=3),
        op(r=(94, 48, 28, 56), l=(99, 84, 70, 0), ol=76, fc=0, det=4, kvs=1),
        op(r=(96, 62, 36, 58), l=(99, 48, 36, 0), ol=64, fc=3, ams=2),
    ], fb=5, lfs=44, lamd=55, lfw=0, trnsp=24), 22, 98),

    # 6: Lately Bs — legendary TX81Z Solid/Lately house bass
    ("Lately Bs", voice("Lately Bs", 16, [
        op(r=(99, 54, 30, 62), l=(99, 78, 56, 0), ol=99, fc=1, kvs=1),
        op(r=(99, 68, 42, 64), l=(99, 42, 16, 0), ol=78, fc=1, kvs=3),
        op(r=(99, 74, 46, 66), l=(99, 32, 0, 0), ol=72, fc=2, kvs=3),
        op(r=(99, 80, 52, 68), l=(99, 20, 0, 0), ol=66, fc=3, kvs=3),
        op(r=(99, 60, 34, 62), l=(99, 64, 32, 0), ol=70, fc=0, det=7, kvs=2),
        op(r=(99, 82, 54, 68), l=(99, 14, 0, 0), ol=60, fc=4),
    ], fb=4, trnsp=24), 20, 100),

    # 7: Warm 808 — deep subby pitched 808 club bass
    ("Warm 808", voice("Warm 808", 5, [
        op(r=(99, 36, 20, 52), l=(99, 88, 0, 0), ol=99, fc=1, kvs=0),
        op(r=(99, 78, 52, 66), l=(99, 0, 0, 0), ol=62, fc=1, kvs=2),
        op(r=(99, 34, 18, 52), l=(99, 88, 0, 0), ol=84, fc=1, det=4, kvs=0),
        op(r=(99, 82, 58, 68), l=(99, 0, 0, 0), ol=48, fc=2),
        op(r=(99, 40, 22, 52), l=(99, 80, 0, 0), ol=64, fc=1, det=9, kvs=0),
        op(r=(99, 86, 62, 70), l=(99, 0, 0, 0), ol=32, fc=3),
    ], fb=2, trnsp=24), 38, 110),
]


def fmt_bytes(b):
    lines = []
    for k in range(0, len(b), 16):
        lines.append("        " + ", ".join(f"0x{x:02X}" for x in b[k:k + 16]))
    return ",\n".join(lines)


def main():
    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("firmware/src/dsp/club_patches.h")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("w") as f:
        f.write("/* SPDX-License-Identifier: GPL-3.0-only */\n")
        f.write("/* Auto-generated by tools/gen_club_patches.py — DO NOT EDIT. */\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write(f"#define CLUB_NKEY_PATCH_DATA  {len(KEYS_PATCHES)}\n")
        f.write(f"#define CLUB_NBASS_PATCH_DATA {len(BASS_PATCHES)}\n\n")

        f.write("static const char *const CLUB_KEY_PATCH_NAME[CLUB_NKEY_PATCH_DATA] = {\n")
        for name, *_ in KEYS_PATCHES:
            f.write(f'    "{name}",\n')
        f.write("};\n\n")

        f.write("static const uint8_t CLUB_KEY_WARMTH[CLUB_NKEY_PATCH_DATA] = {\n    ")
        f.write(", ".join(str(x[2]) for x in KEYS_PATCHES) + "\n};\n")
        f.write("static const uint8_t CLUB_KEY_CHORUS[CLUB_NKEY_PATCH_DATA] = {\n    ")
        f.write(", ".join(str(x[3]) for x in KEYS_PATCHES) + "\n};\n")
        f.write("static const uint8_t CLUB_KEY_GAIN[CLUB_NKEY_PATCH_DATA] = {\n    ")
        f.write(", ".join(str(x[4]) for x in KEYS_PATCHES) + "\n};\n\n")

        f.write("static const uint8_t CLUB_KEY_PATCH[CLUB_NKEY_PATCH_DATA][128] = {\n")
        for name, v, *_ in KEYS_PATCHES:
            pk = pack(v)
            f.write(f"    {{ /* {name} */\n{fmt_bytes(pk)}\n    }},\n")
        f.write("};\n\n")

        f.write("static const char *const CLUB_BASS_PATCH_NAME[CLUB_NBASS_PATCH_DATA] = {\n")
        for name, *_ in BASS_PATCHES:
            f.write(f'    "{name}",\n')
        f.write("};\n\n")
        f.write("static const uint8_t CLUB_BASS_GAIN[CLUB_NBASS_PATCH_DATA] = {\n    ")
        f.write(", ".join(str(x[3]) for x in BASS_PATCHES) + "\n};\n\n")
        f.write("static const uint8_t CLUB_BASS_PATCH[CLUB_NBASS_PATCH_DATA][128] = {\n")
        for name, v, *_ in BASS_PATCHES:
            pk = pack(v)
            f.write(f"    {{ /* {name} */\n{fmt_bytes(pk)}\n    }},\n")
        f.write("};\n")
    print(f"wrote {out_path}")


if __name__ == "__main__":
    main()
