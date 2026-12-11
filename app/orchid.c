/* SPDX-License-Identifier: GPL-3.0-only
 * The SMK-37's orchid chord layout: ChoralRoot's chord playing (Quixotic7/ChoralRootFM1 0.46: firmware/src/cr_engine.c
 * the chord tables, Key Mode's table, the voicing; cr_prog.c the factory progressions; GPL-3.0-only), the Telepathic
 * Orchid's way, on a LOOM-8 chord track whose CHORD LAYOUT is orchid (chords.c). As ChoralRoot's SMK-37 build has it:
 * every one of the 37 keys is a root, the pads are the chord block. On the play pages only: on the step pages the
 * pads stay the step grid.
 *
 *   pads (reading order)   DIM  MIN  MAJ  SUS  | KEY   PROG  PROG- PROG+
 *                          6    m7   M7   9    | LOCK  VOIC- VOIC+ HOLD
 *
 * - A type pad (DIM MIN MAJ SUS) and any extensions (6 m7 M7 9) held, then a root: that chord. Two types held: the last
 *   pressed counts. No type: a single note, or with KEY (Key Mode) the chord the scale builds on the root (in C major D
 *   plays Dm, a key outside the scale a sus chord on a neighbour), the extensions added to it.
 * - The chord is fixed when its root goes down (ChoralRoot's Play Style Simple); several roots held sound together.
 * - LOCK (ChoralRoot's defaults, Type key Clears, Ext keys Toggle): the pads pressed stay on when let go; a type pad then
 *   replaces the latched chord with that type alone, an extension pad switches its extension; the latched type pressed
 *   again alone goes off at its release (the extensions stay). LOCK off clears the latch.
 * - VOIC- / VOIC+: the voicing, -6..+6 (each step up moves the lowest note an octave up, each down the highest an
 *   octave down), for the chords from the next root on.
 * - HOLD: the chords stay after the keys go up; a root pressed with none down replaces them, one pressed with others
 *   down joins them. HOLD again: they stop.
 * - PROG: the keys play a progression's stored chords (Ripchord's way, ChoralRoot's six factory progressions: the
 *   lowest key its first chord, C#3 its second ...), moved into the conductor's key, voiced, OCT moving them by
 *   octaves; with a chord pad held or latched a root plays its ordinary chord instead. PROG- / PROG+ pick one.
 *
 * Stored: the track's rsv[3] (chords.c: bit 6 the layout, bit 7 Key Mode, bits 2..5 the voicing, signed); the project's
 * rsv[9] (bits 0..4 the scale Key Mode uses: 0 the conductor's, s + 1 ChoralRoot's scale s; bits 5..7 the progression
 * playing, 0 none). Included by chords.c. */

/* ---- ChoralRoot's tables (cr_engine.c) ---- */
enum { OQ_NONE = 0, OQ_DIM, OQ_MIN, OQ_MAJ, OQ_SUS, OQ_AUG, OQ_POW, OQ_MIN4, OQ_6_3, OQ_6_5, OQ_M6_3, OQ_M6_5, OQ_7B9,
       OQ_COUNT };
/* a quality's intervals: the low nibble the count, the next nibbles the semitones */
static const uint32_t OR_QUALITY[OQ_COUNT] = {0, 0x6303, 0x7303, 0x7403, 0x7503, 0x8403, 0xC703, 0x5303,
                                              0x85304, 0x95204, 0x96404, 0x85204, 0xA74105};
static const uint8_t OR_EXT_IV[4] = {9, 10, 11, 14};   /* the 6, m7, M7, 9 */
#define OR_NSCALE 23
static const char *const OR_SCALE_NAME[OR_NSCALE] = {
    "major", "minor", "dorian", "phrygian", "lydian", "mixolydian", "locrian", "harm minor", "mel minor", "maj pent",
    "min pent", "blues", "phryg dom", "dbl harm", "hirajoshi", "whole tone", "dim w-h", "dim h-w", "bebop dom",
    "bebop maj", "bebop min", "6-dim", "m6-dim"};
/* Key Mode: per scale, per pitch class from the tonic: bits 0..3 the quality, 4..5 the root moved (1 down, 2 up),
 * 8..11 the extensions the scale adds */
static const uint16_t OR_KEYMAP[OR_NSCALE][12] = {
    {0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014, 0x002, 0x014, 0x001},   /* Major */
    {0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014},   /* Minor */
    {0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014},   /* Dorian */
    {0x002, 0x003, 0x024, 0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014},   /* Phrygian */
    {0x003, 0x024, 0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002},   /* Lydian */
    {0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024},   /* Mixolydian */
    {0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014, 0x002, 0x014},   /* Locrian */
    {0x002, 0x014, 0x001, 0x005, 0x014, 0x002, 0x024, 0x003, 0x003, 0x014, 0x024, 0x001},   /* Harm Minor */
    {0x002, 0x014, 0x002, 0x005, 0x014, 0x003, 0x024, 0x003, 0x014, 0x001, 0x014, 0x001},   /* Mel Minor */
    {0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014, 0x002, 0x014, 0x001},   /* Maj Pent */
    {0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014},   /* Min Pent */
    {0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x001, 0x002, 0x003, 0x024, 0x003, 0x014},   /* Blues */
    {0x003, 0x003, 0x014, 0x024, 0x001, 0x002, 0x014, 0x001, 0x005, 0x014, 0x002, 0x024},   /* Phryg Dom */
    {0x003, 0x003, 0x014, 0x024, 0x002, 0x002, 0x014, 0x003, 0x005, 0x014, 0x024, 0x001},   /* Dbl Harm */
    {0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x014},   /* Hirajoshi */
    {0x205, 0x005, 0x205, 0x005, 0x205, 0x005, 0x205, 0x005, 0x205, 0x005, 0x205, 0x005},   /* Whole Tone */
    {0x101, 0x00C, 0x101, 0x101, 0x00C, 0x101, 0x101, 0x00C, 0x101, 0x101, 0x00C, 0x101},   /* Dim W-H */
    {0x203, 0x101, 0x00C, 0x203, 0x101, 0x00C, 0x203, 0x101, 0x00C, 0x203, 0x101, 0x00C},   /* Dim H-W */
    {0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x101},   /* Bebop Dom */
    {0x003, 0x014, 0x002, 0x014, 0x002, 0x003, 0x024, 0x003, 0x101, 0x002, 0x014, 0x001},   /* Bebop Maj */
    {0x002, 0x014, 0x002, 0x003, 0x101, 0x003, 0x014, 0x002, 0x014, 0x001, 0x003, 0x014},   /* Bebop Min */
    {0x103, 0x00C, 0x101, 0x00C, 0x008, 0x101, 0x00C, 0x009, 0x101, 0x202, 0x00C, 0x101},   /* 6-Dim */
    {0x102, 0x00C, 0x101, 0x00A, 0x00C, 0x101, 0x00C, 0x00B, 0x101, 0x201, 0x00C, 0x101},   /* m6-Dim */
};
/* the conductor's scales (seq.h BS_*) as ChoralRoot's (chromatic: Major's chords) */
static const uint8_t OR_COND_SCALE[NBS] = {0, 1, 2, 5, 4, 3, 7, 9, 10, 0};
_Static_assert(NBS == 10, "orchid.c OR_COND_SCALE: a scale for each of the conductor's");
#define OR_NOTES 8                       /* notes in one chord at most (ChoralRoot's CR_CHORD_MAX) */

static void or_sort(uint8_t *a, int n)
{
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && a[j - 1] > a[j]; j--) {
            uint8_t t = a[j];
            a[j] = a[j - 1];
            a[j - 1] = t;
        }
}
/* the chord's notes from its root (cr_chord_base): the quality's, then the extensions (a quality needed); a single
 * note without one */
static int or_chord_base(int root, int q, int ext, uint8_t out[OR_NOTES])
{
    uint8_t iv[OR_NOTES];
    int ni = 0, n = 0, j, k;
    if (q > OQ_NONE && q < OQ_COUNT) {
        uint32_t w = OR_QUALITY[q];
        for (j = 1; j <= (int)(w & 15u); j++)
            iv[ni++] = (uint8_t)(w >> (j * 4) & 15u);
        for (k = 0; k < 4; k++) {
            int dup = 0;
            if (!(ext >> k & 1))
                continue;
            for (j = 0; j < ni; j++)
                dup |= iv[j] == OR_EXT_IV[k];
            if (!dup && ni < OR_NOTES)
                iv[ni++] = OR_EXT_IV[k];
        }
    } else
        iv[ni++] = 0;
    or_sort(iv, ni);
    for (j = 0; j < ni; j++)
        if (root + iv[j] >= 0 && root + iv[j] <= 127)
            out[n++] = (uint8_t)(root + iv[j]);
    return n;
}
/* the voicing (cr_voice_apply): k steps up each move the lowest note an octave up, down the highest an octave down */
static void or_voice(uint8_t *nt, int n, int k)
{
    or_sort(nt, n);
    for (; n && k > 0 && nt[0] + 12 <= 127; k--) {
        nt[0] = (uint8_t)(nt[0] + 12);
        or_sort(nt, n);
    }
    for (; n && k < 0 && nt[n - 1] >= 12; k++) {
        nt[n - 1] = (uint8_t)(nt[n - 1] - 12);
        or_sort(nt, n);
    }
}

/* ---- ChoralRoot's factory progressions (cr_prog.c): eight chords each, from the lowest key, the bass lowest ---- */
#define OR_NPROG 6
#define OR_PKEYS 8
static const char *const OR_PROG_NAME[OR_NPROG] = {"Pop Four", "Jazz ii-V-I", "Neo Soul", "Gospel Walk",
                                                   "Minor Epic", "Dorian Days"};
static const uint8_t OR_PROG[OR_NPROG][OR_PKEYS][5] = {
    {{36, 52, 55, 60, 64}, {47, 55, 59, 62, 67}, {45, 52, 57, 60, 64}, {41, 53, 57, 60, 65},   /* C G/B Am F */
     {40, 55, 60, 64, 67}, {43, 55, 59, 62, 67}, {41, 53, 57, 60, 64}, {43, 55, 60, 62, 67}},  /* C/E G Fmaj7 Gsus4 */
    {{38, 53, 57, 60, 64}, {43, 53, 59, 64, 69}, {36, 52, 55, 59, 62}, {45, 55, 58, 61, 64},   /* Dm9 G13 Cmaj9 A7b9 */
     {38, 53, 60, 64, 69}, {43, 53, 56, 59, 62}, {36, 52, 55, 59, 64}, {36, 52, 57, 62, 67}},  /* Dm9 G7b9 Cmaj7 C6/9 */
    {{39, 55, 58, 62, 65}, {41, 56, 60, 63, 67}, {43, 53, 58, 62, 67}, {44, 55, 60, 63, 68},   /* Ebmaj9 Fm9 Gm7 Abmaj7 */
     {46, 56, 60, 62, 67}, {36, 55, 58, 63, 65}, {44, 60, 63, 67, 70}, {46, 56, 58, 63, 65}},  /* Bb13 Cm11 Abmaj9 Bb7sus4 */
    {{36, 52, 55, 60, 64}, {40, 55, 58, 60, 64}, {41, 53, 57, 60, 65}, {42, 57, 60, 63, 66},   /* C C7/E F F#dim7 */
     {43, 55, 60, 64, 67}, {45, 55, 61, 64, 69}, {38, 53, 57, 60, 65}, {43, 53, 59, 62, 67}},  /* C/G A7 Dm7 G7 */
    {{45, 52, 57, 60, 64}, {41, 53, 57, 60, 65}, {36, 52, 55, 60, 64}, {43, 55, 59, 62, 67},   /* Am F C G */
     {38, 53, 57, 62, 65}, {40, 56, 59, 62, 64}, {40, 57, 60, 64, 69}, {40, 56, 59, 64, 68}},  /* Dm E7 Am/E E */
    {{38, 53, 57, 60, 65}, {40, 55, 59, 62, 67}, {41, 53, 57, 60, 64}, {43, 53, 59, 62, 67},   /* Dm7 Em7 Fmaj7 G7 */
     {45, 55, 60, 64, 67}, {36, 52, 55, 59, 64}, {38, 53, 57, 60, 64}, {43, 53, 59, 64, 69}},  /* Am7 Cmaj7 Dm9 G13 */
};

/* ---- the settings ---- */
#define OR_PADS_BLOCK 0x0F0Fu            /* the chord pads: 0..3 the types, 8..11 the extensions */
enum { OP_KEY = 4, OP_PROG, OP_PROG_DN, OP_PROG_UP, OP_LOCK = 12, OP_VOIC_DN, OP_VOIC_UP, OP_HOLD };
static int orc_voicing(int trk) { return (int)((int8_t)(proj.trk[trk].rsv[3] << 2) >> 4); }   /* bits 2..5, signed */
static int orc_keymode(int trk) { return proj.trk[trk].rsv[3] >> 7 & 1; }
static int orc_scale_set(void) { return proj.rsv[9] & 31u; }      /* 0 the conductor's, s + 1 scale s */
static int orc_scale(void)
{
    int s = orc_scale_set();
    return s && s <= OR_NSCALE ? s - 1 : OR_COND_SCALE[seq.brain_scale % NBS];
}
static int orc_prog(void) { return (proj.rsv[9] >> 5) % (OR_NPROG + 1); }   /* 0 none, p + 1 progression p */
static void orc_set_rsv9(int scale, int prog)
{
    uint8_t r = (uint8_t)((scale & 31) | (prog & 7) << 5);
    if (r != proj.rsv[9]) {
        proj.rsv[9] = r;
        mark_dirty();
    }
}

/* ---- the state: the selected track's (chords.c chs_trk) ---- */
#define OR_NV 8                          /* roots sounding at once */
typedef struct { uint8_t key, down, n, note[OR_NOTES]; } or_voice_t;
static struct {
    uint8_t held;                        /* chord pads down: bits 0..3 DIM MIN MAJ SUS, 4..7 the 6 m7 M7 9 */
    uint8_t order[4], nord;              /* the types down, in press order */
    uint8_t lock, lq, lext;              /* LOCK; the latched type (OQ_DIM..OQ_SUS, 0 none) and extensions */
    uint8_t gest, gq, goff;              /* LOCK: the pads of the press under way, its last type, it began on the
                                          * latched type alone (that type goes off at the release) */
    uint8_t hold;                        /* HOLD */
    uint8_t lastprog;                    /* the progression PROG brings back (1..OR_NPROG) */
    uint8_t nv;
    or_voice_t v[OR_NV];
} orc;

static int orc_last_type(void)
{
    for (int i = orc.nord - 1; i >= 0; i--)
        if (orc.held >> (orc.order[i] - 1) & 1u)
            return orc.order[i];
    return 0;
}
/* the type and extensions in effect: those held, or with LOCK the latch as this press leaves it */
static void orc_eff(int *q, int *x)
{
    int hq = orc_last_type(), hx = orc.held >> 4;
    if (!orc.lock) {
        *q = hq;
        *x = hx;
    } else if (orc.gq && !orc.goff) {    /* (a type: the chord replaced; the extensions pressed with it latch too) */
        *q = orc.gq;
        *x = orc.gest >> 4;
    } else {
        *q = orc.lq;
        *x = orc.lext ^ (orc.gq ? 0 : orc.gest >> 4);
    }
}
/* LOCK: every chord pad up, the press latched */
static void orc_commit(void)
{
    int gx = orc.gest >> 4;
    if (orc.gq) {
        if (orc.goff && !gx && !(orc.gest & 0x0Fu & ~(1u << (orc.gq - 1))))
            orc.lq = 0;                  /* (the latched type again alone: off, its extensions kept) */
        else {
            orc.lq = orc.gq;
            orc.lext = (uint8_t)gx;
        }
    } else
        orc.lext ^= (uint8_t)gx;
    orc.gest = orc.gq = orc.goff = 0;
}

/* every chord sounding, as chords.c plays them */
static void orc_out(int srec, int vel)
{
    uint8_t nw[CF_MAX_NOTES];
    int n = 0;
    for (int i = 0; i < orc.nv; i++)
        for (int j = 0; j < orc.v[i].n && n < CF_MAX_NOTES; j++)
            if (!chs_has(nw, n, orc.v[i].note[j]))
                nw[n++] = orc.v[i].note[j];
    or_sort(nw, n);
    chords_play(nw, n, srec, vel, orc.hold);
}
static void orc_drop(int i)
{
    for (; i + 1 < orc.nv; i++)          /* (no memmove on the device's libc) */
        orc.v[i] = orc.v[i + 1];
    orc.nv--;
}
/* the name of a set of notes (a progression's chord): the root that makes a triad of them, the bass first; a third
 * and a perfect fifth first (G B D over B is G/B, not a B minor without its fifth), then any triad */
static void orc_name_notes(const uint8_t *nt, int n, const cf_spell_t *sp, char out[16])
{
    int bass = nt[0] % 12, best = -1;
    uint32_t bm = 0;
    for (int pass = 0; pass < 2 && best < 0; pass++)
        for (int c = 0; c < n && best < 0; c++) {
            int r = c ? nt[c] % 12 : bass;
            uint32_t m = 0;
            for (int i = 0; i < n; i++) {
                int iv = (nt[i] % 12 - r + 12) % 12;
                m |= 1u << (iv == 2 ? 14 : iv == 5 ? 17 : iv);
            }
            int ty = cf_mask_type(m);
            if (pass ? ty == CF_T_MAJ || ty == CF_T_MIN || ty == CF_T_DIM || ty == CF_T_AUG
                     : (ty == CF_T_MAJ || ty == CF_T_MIN) && (m >> 7 & 1u)) {
                best = r;
                bm = m;
            }
        }
    if (best < 0) {
        cf_pc_name(bass, sp, out);
        return;
    }
    cf_chord_name(best, bm, bass != best ? bass : -1, sp, out);
}
/* a root key down (k: 0 the lowest of the 37, note: its pitch with the octave) or up */
static void orc_root(int k, int note, int on, int vel, int srec)
{
    int i, q, x;
    cf_spell_t sp;
    char nm[16];
    if (chs_trk < 0)
        return;
    if (!on) {
        for (i = 0; i < orc.nv && orc.v[i].key != k; i++)
            ;
        if (i < orc.nv) {
            orc.v[i].down = 0;
            if (!orc.hold) {
                orc_drop(i);
                orc_out(0, vel);
            }
        }
        for (i = 0; i < orc.nv && !orc.v[i].down; i++)
            ;
        if (srec && i == orc.nv && ui.srec_down) {   /* (step record: the keys all up, the step written, on once) */
            ui.srec_down = 1;
            step_rec_key_up();
        }
        return;
    }
    if (orc.hold) {                      /* HOLD: a root with none down replaces the chords held */
        for (i = 0; i < orc.nv && !orc.v[i].down; i++)
            ;
        if (i == orc.nv)
            orc.nv = 0;
    }
    for (i = 0; i < orc.nv && orc.v[i].key != k; i++)
        ;
    if (i < orc.nv)
        orc_drop(i);
    if (orc.nv == OR_NV)
        orc_drop(0);
    or_voice_t *v = &orc.v[orc.nv++];
    v->key = (uint8_t)k;
    v->down = 1;
    v->n = 0;
    orc_eff(&q, &x);
    cf_key_spell(chs.cfg.tonic, chs.cfg.scale, &sp);
    nm[0] = 0;
    if (orc_prog() && !q && !x) {        /* PROG: the key's stored chord */
        int p = orc_prog() - 1, t = seq.brain_key % 12u;
        t = (t > 6 ? t - 12 : t) + ui.oct * 12;
        if (k < OR_PKEYS) {
            for (i = 0; i < 5; i++)
                if (OR_PROG[p][k][i] + t >= 0 && OR_PROG[p][k][i] + t <= 127)
                    v->note[v->n++] = (uint8_t)(OR_PROG[p][k][i] + t);
            or_voice(v->note, v->n, orc_voicing(chs_trk));
            if (v->n)
                orc_name_notes(v->note, v->n, &sp, nm);
        }
    } else {
        int root = note, pc = note % 12;
        if (!q && orc_keymode(chs_trk)) {   /* Key Mode: the scale's chord on the root, the extensions added */
            int e = OR_KEYMAP[orc_scale()][(pc - (int)(seq.brain_key % 12u) + 12) % 12], sh = e >> 4 & 3;
            root += sh == 1 ? -1 : sh == 2 ? 1 : 0;
            q = e & 15;
            x |= e >> 8;
        }
        v->n = (uint8_t)or_chord_base(root, q, x, v->note);
        if (q) {
            uint32_t m = 0;
            for (i = 0; i < v->n; i++)
                m |= 1u << (v->note[i] - root);
            cf_chord_name((root + 12) % 12, m, -1, &sp, nm);
        }
        or_voice(v->note, v->n, orc_voicing(chs_trk));
    }
    orc_out(srec, vel);
    if (nm[0])
        say("CHORD", nm);
#if PLAT_SMK37
    if (nm[0]) {
        chd_now[0] = 0;
        s_cat(chd_now, nm);                      /* (the Chords page shows it: pages.c draw_chords) */
    }
#endif
}
/* every root let go, HOLD and the latch kept */
static void orc_release(void)
{
    orc.nv = 0;
    orc.held = orc.nord = orc.gest = orc.gq = orc.goff = 0;
}
static void orc_say_prog(void)
{
    say("PROGRESSION", orc_prog() ? OR_PROG_NAME[orc_prog() - 1] : "off");
}
static void orc_say_voicing(void)
{
    char s[8];
    int v = orc_voicing(chs_trk);
    s[0] = v < 0 ? '-' : '+';
    num_s((uint32_t)(v < 0 ? -v : v), s + 1);
    say("VOICING", v ? s : "0");
}
/* a pad down (1) or up (0): p 0..15 in reading order */
static void orc_pad(int p, int down)
{
    if (chs_trk < 0 || p < 0 || p > 15)
        return;
    if (OR_PADS_BLOCK >> p & 1u) {       /* a chord pad: its bit in held (the types 0..3, the extensions 4..7) */
        int b = p < 8 ? p : p - 4, ty = p < 4 ? p + 1 : 0;
        if (down) {
            if (orc.lock && !(orc.held | orc.gest))
                orc.goff = (uint8_t)(ty && ty == orc.lq);
            else
                orc.goff = 0;
            orc.held |= (uint8_t)(1u << b);
            orc.gest |= (uint8_t)(1u << b);
            if (ty) {                    /* (the newest last: out of the order, then at its end) */
                int i, j = 0;
                for (i = 0; i < orc.nord; i++)
                    if (orc.order[i] != ty)
                        orc.order[j++] = orc.order[i];
                orc.order[j++] = (uint8_t)ty;
                orc.nord = (uint8_t)j;
                orc.gq = (uint8_t)ty;
            }
        } else {
            orc.held &= (uint8_t)~(1u << b);
            if (orc.lock && !orc.held)
                orc_commit();
            if (!orc.lock && !orc.held)
                orc.gest = orc.gq = orc.goff = 0;
        }
        return;
    }
    if (!down)
        return;
    switch (p) {
    case OP_KEY:
        proj.trk[chs_trk].rsv[3] ^= 0x80u;
        mark_dirty();
        say("KEY MODE", orc_keymode(chs_trk) ? OR_SCALE_NAME[orc_scale()] : "off");
        break;
    case OP_PROG:
        if (orc_prog())
            orc.lastprog = (uint8_t)orc_prog();
        orc_set_rsv9(orc_scale_set(), orc_prog() ? 0 : orc.lastprog ? orc.lastprog : 1);
        orc_say_prog();
        break;
    case OP_PROG_DN: case OP_PROG_UP: {
        int c = orc_prog() ? orc_prog() : orc.lastprog ? orc.lastprog : 1;
        if (orc_prog())
            c = (c - 1 + (p == OP_PROG_UP ? 1 : OR_NPROG - 1)) % OR_NPROG + 1;
        orc.lastprog = (uint8_t)c;
        orc_set_rsv9(orc_scale_set(), c);
        orc_say_prog();
        break;
    }
    case OP_LOCK:
        orc.lock ^= 1u;
        orc.lq = orc.lext = 0;
        orc.gest = orc.gq = orc.goff = 0;
        say("LOCK", orc.lock ? "on" : "off");
        break;
    case OP_VOIC_DN: case OP_VOIC_UP:
        chords_set(chs_trk, 5, p == OP_VOIC_UP ? 1 : -1);
        orc_say_voicing();
        break;
    case OP_HOLD:
        orc.hold ^= 1u;
        if (!orc.hold) {                 /* (HOLD off: the chords whose keys are up stop) */
            for (int i = orc.nv - 1; i >= 0; i--)
                if (!orc.v[i].down)
                    orc_drop(i);
            orc_out(0, 127);
        }
        say("HOLD", orc.hold ? "on" : "off");
        break;
    }
}
/* the pads' lights: the chord pads in effect lit, the others dim; KEY, PROG, LOCK, HOLD lit while on; VOIC- / VOIC+
 * lit while the voicing is below / above 0 */
static void orc_lights(uint32_t *k, uint32_t *dim)
{
    int q, x;
    uint32_t on = 0;
    orc_eff(&q, &x);
    if (q)
        on |= 1u << (q - 1);
    for (int i = 0; i < 4; i++)
        if (x >> i & 1)
            on |= 1u << (8 + i);
    if (orc_keymode(chs_trk))
        on |= 1u << OP_KEY;
    if (orc_prog())
        on |= 1u << OP_PROG;
    if (orc.lock)
        on |= 1u << OP_LOCK;
    if (orc.hold)
        on |= 1u << OP_HOLD;
    if (orc_voicing(chs_trk) < 0)
        on |= 1u << OP_VOIC_DN;
    if (orc_voicing(chs_trk) > 0)
        on |= 1u << OP_VOIC_UP;
    for (int i = 0; i < 16; i++)
        if (on >> i & 1u)
            *k |= 1u << WHITE_K[i];
        else
            *dim |= 1u << WHITE_K[i];
}
/* EDIT's SEL list: an orchid row's value (w: 0 KEY MODE, 1 CHORD SCALE, 2 VOICING, 3 PROGRESSION) */
static const char *orc_list_val(int trk, int w)
{
    static char vs[8];
    int v;
    switch (w) {
    case 0:
        return orc_keymode(trk) ? "on" : "off";
    case 1:
        return orc_scale_set() ? OR_SCALE_NAME[orc_scale()] : "conductor's";
    case 2:
        v = orc_voicing(trk);
        vs[0] = v < 0 ? '-' : '+';
        num_s((uint32_t)(v < 0 ? -v : v), vs + 1);
        return v ? vs : "0";
    default:
        return orc_prog() ? OR_PROG_NAME[orc_prog() - 1] : "off";
    }
}
