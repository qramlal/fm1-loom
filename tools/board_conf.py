#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOOM-8's build settings for the board (fm1.toml conf_gen: fm1-base's build runs this in app/ and reads what it
prints over fm1.toml's own lines). The FM-1 (the default): nothing, fm1.toml as it is. The M-VAVE SMK-37
(FM1B_BOARD=smk37, or board = "smk37" in fm1.toml; the Pro only: FM1B_MODEL other than pro is refused):

  app_end          the FM-1's bigger app slot is not the SMK's (its app area is the board's, 0x4000..0x9CFFF)
  gen, resources   the resource region without the 909 cymbals (tools/gen_res.py --no-cymbals): the SMK's data area
                   has 4 sectors for it, not 22 (app.h); the voices play without their samples
  ble_central      off: the SMK's board layer (fm1-base's 37 keys, 16 pads, faders, wheels) takes ~1.5 KB more SRAM
                   than the FM-1's, and LOOM-8 keeps 1,656 B spare. Connecting to a Bluetooth MIDI controller is what
                   a keyboard needs least (measured 2026-12-04: with it 144 B free, without 1,992 B; Bluetooth MIDI
                   with a computer, Bluetooth audio and the ten USB audio channels stay)
"""
import os
import re
import sys
from pathlib import Path

conf = Path("fm1.toml").read_text()


def setting(key):
    m = re.search(rf"^{key}\s*=\s*\"([^\"]*)\"", conf, re.M)
    return m[1] if m else None


board = os.environ.get("FM1B_BOARD") or setting("board") or "fm1"
if board != "smk37":
    sys.exit(0)

gen = re.search(r"^gen\s*=\s*\[(.*?)\]", conf, re.M | re.S)
if not gen:
    raise SystemExit("board_conf.py: no gen list in fm1.toml")
steps = re.findall(r'"([^"]*)"', gen[1])
if not any("gen_res.py {gen}" in s for s in steps):
    raise SystemExit("board_conf.py: fm1.toml's gen has no tools/gen_res.py step")
steps = [s.replace("gen_res.py {gen}", "gen_res.py --no-cymbals {gen}") for s in steps]

model = os.environ.get("FM1B_MODEL") or setting("model") or "pro"
if model != "pro":                              # (the Pro only: the port's target; the Elite's release identity is
    raise SystemExit(f"board_conf.py: LOOM-8 on the SMK-37 is built for the Pro only, not {model!r}")   # over 20)

print('app_end = ""')
print("ble_central = false")
if not os.environ.get("FM1B_MODEL") and not setting("model"):
    print('model = "pro"')
print("gen = [" + ", ".join(f'"{s}"' for s in steps) + "]")
print('resources_what = "the jacquard wavetables and the large text"')
print('resources_what_ja = "jacquard のウェーブテーブル、大きな文字"')
