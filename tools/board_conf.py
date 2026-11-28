#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOOM-8's build settings for the board (fm1.toml conf_gen: fm1-base's build runs this in app/ and reads what it
prints over fm1.toml's own lines). The FM-1 (the default): nothing, fm1.toml as it is. The M-VAVE SMK-37
(FM1B_BOARD=smk37, or board = "smk37" in fm1.toml; FM1B_MODEL pro (the default) or elite; an Elite gets a one-digit id_prefix):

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
if model not in ("pro", "elite"):               # (the Pro and the Elite: the port's targets)
    raise SystemExit(f"board_conf.py: LOOM-8 on the SMK-37 is built for the Pro and the Elite, not {model!r}")

print('app_end = ""')
if model == "elite":                            # the package identity is 20 characters at most: "SMK-37 Elite_" leaves 7
    print('id_prefix = "FM-1_1"')               # digits, so one prefix digit (dev SMK-37 Elite_100, release _1XXYYZZ)
print("ble_central = false")
print("bt_audio = false")                      # (room in SRAM for the chords, app/chords.c: the user, 2026-12-06)
if not os.environ.get("FM1B_MODEL") and not setting("model"):
    print('model = "pro"')
print("gen = [" + ", ".join(f'"{s}"' for s in steps) + "]")
print('resources_what = "the jacquard wavetables and the large text"')
print('resources_what_ja = "jacquard のウェーブテーブル、大きな文字"')
