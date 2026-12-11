# LOOM-8 on the M-VAVE SMK-37

LOOM-8 also builds for the M-VAVE SMK-37 Pro and Elite (the same hardware; tools/board_conf.py refuses the MKE-P37), on
fm1-base's SMK-37 board (`board = "smk37"`, felucca-bsp `boards/smk37/`). It is the same LOOM-8: this manual's pages,
buttons and knobs work as they do on the FM-1. The SMK adds:

| SMK-37 | LOOM-8 |
| --- | --- |
| The 37 keys (C3..C6) | notes, on every page, on the track the keys play, at the key's velocity: the middle 27 sound where the FM-1's keys do, and OCTAVE -/+ move all of them. Recorded live while recording; step record and chord mode take them as they take a MIDI keyboard's. On a kit, its sounds on the middle 27 keys as on the FM-1 and nothing on the outer ten |
| The 16 pads | the FM-1's 16 white keys in reading order (top row steps 1-8, bottom row 9-16), lit in the selected track's colour: what the FM-1's key lights show (steps on, the playhead, scenes, a kit's sounds; on Steps a synth note's length lights the steps it lasts over, dim). On Arrange and the GLOBE pages (but the shared LFO) they are the performance pads instead: the top row the mutes of tracks 1-8 at the mixer, as Mix's black keys (a tap mutes or unmutes, a double tap solos and keeps it, a tap then ends it, a hold solos while held; SCALE held: wet only), lit in each track's colour (full soloed or selected, half on, dim wet, faint muted); the bottom row 8 scenes (full the one playing, the one cued blinking, faint the ones in use). OCTAVE -/+ there page the 8 scenes: 1-8, 9-16, 17-24, 25-32 |
| (the FM-1's 11 black keys) | the mutes on the performance pads (above); their other tile jobs (a kit's sound picks, some throws) have no control on the SMK |
| The keys on a chord track | with the track's KEYS set to chords (EDIT's SEL list), the middle 27 keys are the FM-1's keys again: the black keys are the chord buttons and the white keys the roots, as the manual's Chords section has them; the outer ten are silent. With CHORD LAYOUT on orchid (ChoralRoot's chord playing) every one of the 37 keys is a root and, on the play pages, the pads are the chord block (the manual's "The orchid layout"); on the step pages they stay the steps In the top layouts the 11 chord buttons are the black keys F#3..F#5 in order (M6 M7 M9, sus2 sus4, m6 m7 m9, M m, HOLD): HOLD is F#5, and A#5, the keybed's last black key, is HOLD too. The Chords page draws the buttons, lit while they count, and the chord played last |
| Buttons | the FM-1's 14 functions under the SMK's labels (fm1-base: FX, SCALE = SEL, CHORD = ENV, NOTE REPEAT = LFO, PARA = EDIT, GLOBE = GLO, PATCH = HOME, BT = SAVE, ARP, SEQ, SEQ PLAY, SEQ REC, OCTAVE -/+) |
| PARA | the Engine pages; pressed again on them, the Envelope pages (amp and filter envelopes, the filter, the mod envelopes; a kit's key envelope and filter), and again Engine. A step held: PARA locks its engine settings, CHORD its envelopes, as EDIT and ENV do on the FM-1 |
| CHORD | its own pages for the track the keys play: Chords (KNOB 1 KEYS notes/chords, KNOB 2 LAYOUT, KNOB 3 QUANTIZE, KNOB 4 VOICING: orchid's) and Key (KNOB 1 the key, KNOB 2 the scale: the conductor's, which the chords and the tracks that follow play in; KNOB 3 KEY MODE, KNOB 4 the chord scale: orchid's). PRESETS (K7) steps through orchid's progressions. A setting the layout has not shows -. The envelopes: PARA |
| < and > | on Steps, Steps 2, Weave and the MOD lanes the bar before or after (OCTAVE moves the keys there); in a list its rows; elsewhere the button's page before or after, as SCALE (SELECT) turns them |
| SEQ REC + SEQ PLAY (stopped) | records live from step 1 after a count-in: a bar, 4 3 2 1 on the screen (with COUNT off; COUNT's bars or on-a-note when set). It clicks unless Setup's CLICK is off |
| Encoders | K6 SELECT, K7 PRESETS, K8 ALGORITHM (the other way round from the FM-1's order), K1..K4 the FM-1's knobs, K5 the master volume |
| Faders | the levels of tracks 1-4; FADER BANK switches them to tracks 5-8 (the screen says which). A fader takes over a level only once it reaches it, so nothing jumps after a scene, a project or a knob changed it |
| Pitch wheel | bends the track the keys play by up to 2 semitones, as MIDI pitch bend on its channel does. While a list is open (SCALE) it scrolls the rows instead, and on CHORD's Key page it steps the scale: one step as it leaves the middle, more while held, faster the further it is pushed; it bends nothing until it is back at rest |
| Mod wheel | the LFO amount of the track the keys play, from none (at rest) to +100 % (CC 1's value 64..127); only while that track's LFO is on, and not on a kit. It takes over the amount as the faders do |
| TRS jack | MIDI OUT (what goes to the computer over USB) |

The faders and the mod wheel act as their CCs would (CC 7, CC 1): recorded into the track's lane while recording,
and sent out with CC OUT on. The pitch wheel is not recorded or sent.

Not yet: the pedal and KBANK do nothing in LOOM-8 yet.

## What differs from the FM-1

The SMK-37 keeps more of its flash for the stock firmware (its calibration, Bluetooth pairing and resources), so:

- **The 909 ride and crash are silent.** The resource region has jacquard's wavetables and the large text, not the
  909 cymbals' samples (71 KB).
- **The sample bank is 164 KB** (200 KB on the FM-1). LOOM-8's own sounds take 109 KB of it, so about 53 KB is left
  for yours (7 s at 11 kHz, 3.5 s at 22 kHz). `tools/loom_samples.py` and the samples page find the board from the
  bank's size; `--board smk37` builds an image offline.
- **Chords** (Orchestr8's chord mode, CoralFlower's chord playing, and the orchid layout, ChoralRoot's: the manual's
  Chords section) are in the SMK's build only (app.h `APP_CHORDS`): the FM-1's app slot has no room for them.
- **No Bluetooth audio**, and **no Bluetooth MIDI devices** (connecting to a Bluetooth MIDI controller): the RAM
  goes to the SMK's board layer and the chords. Bluetooth MIDI with a computer and the ten USB audio channels
  are as on the FM-1.

## Build

```
FM1B_BOARD=smk37 ./build.sh                    # app/build/loom-smk37.fwsc and loom-smk37-res.bin (Pro)
FM1B_BOARD=smk37 FM1B_MODEL=elite ./build.sh   # loom-smk37-elite.fwsc (identity SMK-37 Elite_1XXYYZZ: a one-digit
                                               # id prefix, the identity being 20 characters at most)
FM1B_BOARD=smk37 ./build.sh --host             # the simulator: app/build/host/loom-smk37_host
```

`tools/board_conf.py` (fm1.toml `conf_gen`) sets what the SMK build changes; everything in the app is behind
`PLAT_SMK37`, and the FM-1 build is unchanged.

## Before you install: back up the whole flash

Part of an SMK-37's flash is unique to the unit (its key and pad calibration at 0xC1000, Bluetooth pairing at
0xC0000, the chip key at 0xFF000) and cannot be downloaded again. LOOM-8 never writes those ranges, but back up first:
the procedure (the update loader's soft key into the mask-ROM bootloader, two reads with jl-uboot-tool, `trimdat`
at 0xC1224) is in [genkigenki/fm1-to-smk37 docs/02-update-and-recovery.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/02-update-and-recovery.md).

Then install `loom-smk37.fwsc` (an Elite: `loom-smk37-elite.fwsc`) (fm1-base's `tools/fm1_install.py` or its installer page: the package is checked
against the connected model). The resource region isn't in the SMK's package (its update loader has none): the
installer writes `loom-smk37-res.bin` after the update. Then add LOOM-8's sounds to the sample bank
(`tools/loom_samples.py factory`, or the install page does it).

## Going back to the stock firmware

LOOM-8 keeps its samples and projects where the stock firmware keeps its settings and presets (0x9D000..0xBFFFF,
0xC2000..0xE9FFF), and releases the stock firmware's marker sector at the first start. Install M-VAVE's own full
package to go back: LOOM-8's data is lost, and the stock firmware starts with its defaults (the calibration,
Bluetooth pairing and stock resources are never touched, so they come back as they were). Back up first
(`tools/loom_samples.py backup`, fm1-base's backup page).

## Status

Not yet run on a unit: fm1-base's SMK-37 layer is itself not confirmed on hardware (it follows Melodee's SMK port,
which runs on an Elite). The packages build with every check passing, and the simulator runs the SMK build.
