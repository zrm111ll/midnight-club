#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate Midnight Club's 120x120 VA-11 Hall-A style pixel-art sprites & 4 neon themes
-> firmware/src/app/club_art.h."""
import sys
from pathlib import Path

# Semantic palette indices (0 = transparent for sprites):
#  1: obsidian ink       2: shelf bg deep      3: shelf bg mid       4: mullion/frame
#  5: bar edge hi        6: shelf glow dark    7: shelf glow mid     8: shelf glow bright
#  9: neon cyan core    10: neon cyan hot     11: bottle dark       12: bottle mid
# 13: bottle glow       14: patron hood       15: patron hi
# 16: bar wall deep     17: bar wall mid      18: bar wall hot      19: bar wall hi
# 20: skin shadow       21: skin base         22: skin blush
# 23: hair obsidian     24: hair indigo       25: hair highlight
# 26: vest dark         27: vest purple       28: vest hi
# 29: shirt shadow      30: shirt white
# 31: tie dark          32: tie crimson
# 33: cloth dark        34: cloth magenta
# 35: stool dark        36: stool mid
# 37: tap chrome        38: tap highlight
# 39: glass rim         40: text cream        41: text muted        42: neon coral
# 43: neon mint         44: pure white        45: led green         46: led pink/red
# 47: hud gold/hi

CHAR_MAP = {
    '.': 0,
    'k': 1,   # obsidian ink
    'w': 20,  # skin shadow
    's': 21,  # skin base
    'b': 22,  # blush
    'H': 23,  # hair obsidian
    'h': 24,  # hair indigo
    'i': 25,  # hair hi
    'V': 26,  # vest dark
    'v': 27,  # vest purple
    'u': 28,  # vest hi
    'E': 29,  # shirt shadow
    'e': 30,  # shirt white
    'R': 31,  # tie dark
    'r': 32,  # tie crimson
    'M': 33,  # cloth dark
    'm': 34,  # cloth magenta
    'c': 37,  # chrome
    'C': 38,  # chrome hi
    'g': 39,  # glass cyan rim
    'G': 10,  # neon cyan hot
    'p': 18,  # neon magenta
    'P': 19,  # neon pink hi
    'W': 44,  # pure white
    'D': 14,  # patron hood dark
    'd': 15,  # patron hi
    'y': 47,  # gold/hi
    'z': 46,  # pink-red
}

THEMES = [
    ("VA-11 NEON", {
        0: 0x000000, 1: 0x090712, 2: 0x100e24, 3: 0x191838, 4: 0x262654,
        5: 0x3b4478, 6: 0x071d3d, 7: 0x0b3a6e, 8: 0x1266a3,
        9: 0x19a8db, 10: 0x5ef0ff, 11: 0x092447, 12: 0x134c7d,
        13: 0x329bd1, 14: 0x0e1021, 15: 0x283561,
        16: 0x731043, 17: 0xa6175d, 18: 0xd92579, 19: 0xff59a9,
        20: 0xc98b79, 21: 0xf2b59b, 22: 0xeb7c82,
        23: 0x110c21, 24: 0x231b45, 25: 0x4b3b80,
        26: 0x1e133b, 27: 0x362366, 28: 0x573b99,
        29: 0xc8cbe0, 30: 0xf4f5ff,
        31: 0x871429, 32: 0xd9263c,
        33: 0x8c1957, 34: 0xe6358e,
        35: 0x140d17, 36: 0x291a2e,
        37: 0x62738c, 38: 0xb8d4eb,
        39: 0x7df7ff, 40: 0xf2f6ff, 41: 0x8b95bd, 42: 0xff5c8a,
        43: 0x42f5d1, 44: 0xffffff, 45: 0x45f29c, 46: 0xff3b7f,
        47: 0x5ef0ff,
    }),
    ("TOKYO 2AM", {
        0: 0x000000, 1: 0x0c0714, 2: 0x181029, 3: 0x24193d, 4: 0x392961,
        5: 0x563f8c, 6: 0x1b0b3d, 7: 0x351470, 8: 0x5c26a8,
        9: 0x9c4dff, 10: 0xd99eff, 11: 0x22104a, 12: 0x452282,
        13: 0x7b45c7, 14: 0x120d21, 15: 0x34265c,
        16: 0x852616, 17: 0xb83c1c, 18: 0xe85d24, 19: 0xff914d,
        20: 0xc98b79, 21: 0xf2b59b, 22: 0xeb7c82,
        23: 0x120b1f, 24: 0x281842, 25: 0x52347d,
        26: 0x1c1538, 27: 0x332863, 28: 0x554496,
        29: 0xc8cbe0, 30: 0xf4f5ff,
        31: 0x871429, 32: 0xd9263c,
        33: 0x9c331c, 34: 0xff6b3d,
        35: 0x170d14, 36: 0x2e1a24,
        37: 0x726e8c, 38: 0xc9c4eb,
        39: 0xd99eff, 40: 0xfff5ed, 41: 0x9a8fb8, 42: 0xff6685,
        43: 0x45f5b8, 44: 0xffffff, 45: 0x5eff9c, 46: 0xff4d6d,
        47: 0xffb347,
    }),
    ("LONDON UKG", {
        0: 0x000000, 1: 0x060f12, 2: 0x0b1c21, 3: 0x122b33, 4: 0x1e454f,
        5: 0x2e6875, 6: 0x062924, 7: 0x0b4f43, 8: 0x12826b,
        9: 0x1ec79f, 10: 0x6bffd8, 11: 0x083029, 12: 0x115e4e,
        13: 0x24a386, 14: 0x0b171a, 15: 0x224247,
        16: 0x3f1469, 17: 0x5c1f99, 18: 0x8133cf, 19: 0xb26eff,
        20: 0xc98b79, 21: 0xf2b59b, 22: 0xeb7c82,
        23: 0x0f0e1c, 24: 0x1f223d, 25: 0x40497a,
        26: 0x171430, 27: 0x2b2657, 28: 0x473f87,
        29: 0xc8cbe0, 30: 0xf4f5ff,
        31: 0x871429, 32: 0xd9263c,
        33: 0x541b87, 34: 0xa245f2,
        35: 0x0f0d17, 36: 0x211b2e,
        37: 0x628087, 38: 0xb8e2eb,
        39: 0x6bffd8, 40: 0xf0fffb, 41: 0x7ba3a0, 42: 0xff6e99,
        43: 0x5ef0ff, 44: 0xffffff, 45: 0x6bff96, 46: 0xff4f7b,
        47: 0xffe066,
    }),
    ("AFTERHOURS", {
        0: 0x000000, 1: 0x12080e, 2: 0x1f0f19, 3: 0x2e1726, 4: 0x4a253d,
        5: 0x6e375b, 6: 0x36081a, 7: 0x610f2d, 8: 0x991c48,
        9: 0xe6326e, 10: 0xff75a3, 11: 0x400b1e, 12: 0x751536,
        13: 0xb82859, 14: 0x1a0b14, 15: 0x4a2038,
        16: 0x592f0a, 17: 0x8a4b12, 18: 0xbd6a1c, 19: 0xf29c38,
        20: 0xc98b79, 21: 0xf2b59b, 22: 0xeb7c82,
        23: 0x140b18, 24: 0x2b1833, 25: 0x543261,
        26: 0x261224, 27: 0x452040, 28: 0x6e3666,
        29: 0xc8cbe0, 30: 0xf4f5ff,
        31: 0x871429, 32: 0xd9263c,
        33: 0x80204c, 34: 0xd9387e,
        35: 0x170d12, 36: 0x2e1a24,
        37: 0x856a75, 38: 0xebd1dc,
        39: 0xff75a3, 40: 0xfff2f7, 41: 0xb08998, 42: 0xff5277,
        43: 0x52f2d5, 44: 0xffffff, 45: 0x66f2a3, 46: 0xff3b5c,
        47: 0xffd166,
    }),
]

# Twin-tail VA-11 Bartender (26 wide x 45 tall)
BARTENDER_0 = [
    ".........kkkkkkk..........",
    ".......kkHHhhHHHkk........",
    "......kHHhihhihHHHk.......",
    ".....kHHhhhhhhhhHHHk......",
    ".....kHhHHhhhhhhHHhk......",
    "....kHHhHssssssssHhhk.....",
    "....kHhhHskssssksHhhk.....",
    "....kHhhHsbssssbsHhhk.....",
    "....kHhhHswwsswwsHhhk.....",
    "....kHhhksssssssskhhk.....",
    "...kHhhkkwsssssswkkhhk....",
    "...kHhhk..kwwwwk..khhk....",
    "...kHhhk.keereek..khhk....",
    "..kHhhk.keeRreeek..khhk...",
    "..kHhhk.keVVrVVeek.khhk...",
    "..kHhk..keVVrVVeeek.khhk..",
    "..kHhk.keeVVrVVVeek.khhk..",
    "..kHhk.keEVVVVVVEek.khhk..",
    "..kHk..keEVVVVVVEek..kHk..",
    "..kk...keeVVVVVVeek...kk..",
    "......kessVVvvVVssek......",
    "......keskVVvvVVssek......",
    ".....kesskggggggksek......",
    ".....kesk.gGGGGgksek......",
    ".....kss..kGGGGk.ssk......",
    "......kmmk.kggk.kmmk......",
    "......kMmmk.kk.kMmk.......",
    "......kMMmkVVVVkMk........",
    ".......kMmkVVVVkk.........",
    "........kkVVVVVVk.........",
    ".........kVVvvVVk.........",
    ".........kVVvvVVk.........",
    ".........kVVvvVVk.........",
    ".........kVVVVVVk.........",
    ".........kVVVVVVk.........",
    ".........kssssssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........kwwkkwwk.........",
    ".........kwwkkwwk.........",
    ".........kkk..kkk.........",
    "..........................",
]

# Frame 1: Eyes blink + subtle cloth/glass gleam
BARTENDER_1 = list(BARTENDER_0)
BARTENDER_1[6] = "....kHhhHs------sHhhk.....".replace("-", "w")
BARTENDER_1[23] = ".....kesk.gGWWGgksek......"

# Shaker raise pose for LIVE FILL! (26 x 45)
SHAKER_0 = [
    ".........kkkkkkk..........",
    ".......kkHHhhHHHkk........",
    "......kHHhihhihHHHk.......",
    ".....kHHhhhhhhhhHHHk......",
    ".....kHhHHhhhhhhHHhk......",
    "....kHHhHssssssssHhhk.....",
    "....kHhhHskssssksHhhk.....",
    "....kHhhHsbssssbsHhhk.....",
    "....kHhhHswwsswwsHhhk.....",
    "...kHhhksssssssskhhk......",
    "...kHhhkkwsssssswkkhhk....",
    "..kccck..kwwwwk..kccck....",
    "..kcCck.keereek..kcCck....",
    "..kcCckkeeRreeekkccCck....",
    "..kccckeeVVrVVeeekccck....",
    "..kssskeeVVrVVVeeksssk....",
    "..kHhk..keVVVVVeek.khhk...",
    "..kHhk..kEVVVVVVEk.khhk...",
    "..kHk...kEVVVVVVEk..kHk...",
    "..kk....kVVVVVVVVk...kk...",
    "........kVVvvvvVVk........",
    "........kVVvvvvVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    "........kVVVVVVVVk........",
    ".........kVVvvVVk.........",
    ".........kVVvvVVk.........",
    ".........kVVvvVVk.........",
    ".........kVVVVVVk.........",
    ".........kVVVVVVk.........",
    ".........kssssssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........ksskkssk.........",
    ".........kwwkkwwk.........",
    ".........kwwkkwwk.........",
    ".........kkk..kkk.........",
    "..........................",
]

SHAKER_1 = list(SHAKER_0)
SHAKER_1[10] = "..kccckkkwsssssswkkccck..."
SHAKER_1[11] = "..kcWCck.kwwwwk..kcWCck..."
SHAKER_1[12] = "..kccck.keereek..kccck...."
SHAKER_1[13] = "..kssskkeeRreeekksssk....."

# Hooded patron sitting on left backlit shelf (18 x 22)
PATRON = [
    ".....kkkkkkk......",
    "...kkDDDDDDDkk....",
    "..kDDDDdDDDDDDk...",
    ".kDDDddkDDDDDDDk..",
    ".kDDdksWsDDDDDDk..",
    ".kDDdkssskDDDDDk..",
    ".kDDdksgskDDDDDk..",
    ".kDDdkssskDDDDDk..",
    "..kDDdwwwDDDDDk...",
    "..kDDDDDDDDDDDk...",
    "...kkDDDDDDDkk....",
    "..kDDDDDDDDDDDk...",
    ".kDDDDdDDDDdDDDk..",
    ".kDDDDDDDDDDDDDk..",
    ".kDDDDDDDDDDDDDk..",
    "kDDDDDDDDDDDDDDDk.",
    "kDDDDDDDDDDDDDDDk.",
    "kDDDDDDDDDDDDDDDk.",
    "kDDDDDDDDDDDDDDDk.",
    "kDDDDDDDDDDDDDDDk.",
    "kDDDDDDDDDDDDDDDk.",
    "kkkkkkkkkkkkkkkkk.",
]

# Chrome cocktail tap (6 x 14)
TAP = [
    ".kkkk.",
    "kccCck",
    "kccCck",
    "kccgck",
    "kccgck",
    "kccCck",
    ".kcck.",
    ".kcck.",
    ".kcck.",
    ".kcck.",
    "kcccck",
    "kccCck",
    ".kcck.",
    ".kkkk.",
]

# Neon cocktail glass on bar counter (8 x 12)
GLASS_0 = [
    "..pppp..",
    ".kPPPPk.",
    ".kpPPpk.",
    ".kppppk.",
    ".kppppk.",
    "..kppk..",
    "..kcck..",
    "..kcck..",
    "..kcck..",
    ".kcccck.",
    "kcccccck",
    "kkkkkkkk",
]

GLASS_1 = [
    ".p.PP.p.",
    ".kPPPPk.",
    ".kpWWpk.",
    ".kppppk.",
    ".kppppk.",
    "..kppk..",
    "..kcck..",
    "..kcck..",
    "..kcck..",
    ".kcccck.",
    "kcccccck",
    "kkkkkkkk",
]


def encode_sprite(rows, w, h):
    assert len(rows) == h, f"height {len(rows)} != {h}"
    out = []
    for r in rows:
        assert len(r) == w, f"width {len(r)} != {w}: {r}"
        for ch in r:
            out.append(CHAR_MAP[ch])
    return out


def emit_sprite_array(f, name, frames, w, h):
    f.write(f"#define {name}_W {w}\n")
    f.write(f"#define {name}_H {h}\n")
    f.write(f"#define {name}_N {len(frames)}\n")
    f.write(f"static const uint8_t {name}[{len(frames)}][{w * h}] = {{\n")
    for fr in frames:
        px = encode_sprite(fr, w, h)
        f.write("    {")
        f.write(",".join(str(x) for x in px))
        f.write("},\n")
    f.write("};\n\n")


def main():
    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("firmware/src/app/club_art.h")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("w") as f:
        f.write("/* SPDX-License-Identifier: GPL-3.0-only */\n")
        f.write("/* Auto-generated by tools/gen_club_art.py — DO NOT EDIT. */\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write(f"#define CLUB_NTHEME {len(THEMES)}\n\n")
        f.write("static const char *const CLUB_THEME_NAME[CLUB_NTHEME] = {\n")
        for name, _ in THEMES:
            f.write(f'    "{name}",\n')
        f.write("};\n\n")
        f.write("static const uint32_t CLUB_THEME_PAL[CLUB_NTHEME][48] = {\n")
        for name, pal in THEMES:
            f.write(f"    {{ /* {name} */\n        ")
            vals = [f"0x{pal.get(i, 0):06X}u" for i in range(48)]
            for k in range(0, 48, 8):
                f.write(", ".join(vals[k:k + 8]) + ("," if k < 40 else ""))
                if k < 40:
                    f.write("\n        ")
            f.write("\n    },\n")
        f.write("};\n\n")

        emit_sprite_array(f, "SPR_BARTENDER", [BARTENDER_0, BARTENDER_1], 26, 45)
        emit_sprite_array(f, "SPR_SHAKER", [SHAKER_0, SHAKER_1], 26, 45)
        emit_sprite_array(f, "SPR_PATRON", [PATRON], 18, 22)
        emit_sprite_array(f, "SPR_TAP", [TAP], 6, 14)
        emit_sprite_array(f, "SPR_GLASS", [GLASS_0, GLASS_1], 8, 12)
    print(f"wrote {out_path}")


if __name__ == "__main__":
    main()
