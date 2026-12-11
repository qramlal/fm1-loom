/* SPDX-License-Identifier: GPL-3.0-only
 * Orchestr8: CoralFlower's chord playing on any melodic track (cf/cf_chord.c, cf/cf_theory.c: CoralFlower 0.7.1 by
 * FicusFicusov, GPL-3.0-only). A track's KEYS (EDIT's SEL list) is notes, as LOOM-8 always played, or chords: then
 * the keys go through cf_chord (Top: the black keys are chord buttons, the white keys roots; Side: the lowest keys
 * are the buttons and the rest a piano of roots; Lock latches the buttons) and the chord it asks for plays the track
 * through engine_key, so any engine plays chords, and live recording takes them as it takes any key (seq_key, in the
 * render). The key and scale are the conductor's (seq.brain_key, brain_scale), so the chords and the brain agree.
 *
 * Included by ui.c, before keyboard_down. One chord state, the selected track's: changing track lets it go.
 * The SMK-37's fifth layout, orchid, is ChoralRoot's chord playing instead (orchid.c: the keys roots, the pads the
 * chord block). Stored per track in proj.trk[t].rsv[3] (bit 0 is the weave's PLAYS; orchid.c the rest of orchid's): */
#include "cf/cf_chord.h"

#define CH_ON 0x02u                     /* KEYS: chords */
#define CH_ALG_SH 2                     /* 2 bits: CH_ALG[] (0 Top Lock, CoralFlower's default) */
#define CH_Q_SH 4                       /* 2 bits: CH_Q[] (0 Basic, CoralFlower's default) */
#define CH_NALG 4
#define CH_ORC 0x40u                    /* LAYOUT orchid (orchid.c): bits 2..5 then its voicing */
#define CH_KEYM 0x80u                   /* orchid's Key Mode */
#define CH_NQ 3
static const uint8_t CH_ALG[CH_NALG] = {CF_ALG_TOP_LOCK, CF_ALG_TOP, CF_ALG_SIDE_LOCK, CF_ALG_SIDE};
static const char *const CH_ALG_NAME[CH_NALG] = {"top lock", "top", "side lock", "side"};
static const uint8_t CH_Q[CH_NQ] = {CF_Q_BASIC, CF_Q_FULL, CF_Q_OFF};
static const char *const CH_Q_NAME[CH_NQ] = {"basic", "full", "off"};
/* the conductor's scales (seq.h BS_*) as CoralFlower's */
static const uint8_t CH_SCALE[NBS] = {CF_SC_MAJOR, CF_SC_MINOR, CF_SC_DORIAN, CF_SC_MIXOLYDIAN, CF_SC_LYDIAN,
                                      CF_SC_PHRYGIAN, CF_SC_HARM_MINOR, CF_SC_MAJ_PENT, CF_SC_MIN_PENT,
                                      CF_SC_CHROMATIC};
_Static_assert(NBS == 10, "chords.c CH_SCALE: a scale for each of the conductor's");

static cf_chord_t chs;                  /* the selected track's chord state */
static int8_t chs_trk = -1;             /* the track it plays (-1 none) */
static uint8_t chs_n, chs_note[CF_MAX_NOTES];   /* the notes sounding on chs_trk now */
static uint32_t chs_keys;               /* the keys down in chord mode (KM_CHORD) */
static uint8_t chs_hold;                /* HOLD was on at the last chords_apply */

static int chords_on(int trk)
{
    return trk >= 0 && trk < NTRK && !is_drum(trk) && (proj.trk[trk].rsv[3] & CH_ON) != 0;
}
static int chords_orc(int trk) { return (proj.trk[trk].rsv[3] & CH_ORC) != 0; }
static int chords_alg(int trk) { return proj.trk[trk].rsv[3] >> CH_ALG_SH & 3u; }
static int chords_q(int trk) { return (proj.trk[trk].rsv[3] >> CH_Q_SH & 3u) % CH_NQ; }
static void chords_cfg(int trk, cf_chord_cfg_t *g)
{
    cf_chord_defaults(g);
    g->algo = CH_ALG[chords_alg(trk)];
    g->quantize = CH_Q[chords_q(trk)];
    g->tonic = (uint8_t)(seq.brain_key % 12u);
    g->scale = CH_SCALE[seq.brain_scale % NBS];
    g->octave = (int8_t)clampi(ui.oct, -3, 3);   /* (CoralFlower's octave 0 sounds an octave under the keys: CF_OCT_BASE) */
}
static int chs_has(const uint8_t *v, int n, int x)
{
    for (int i = 0; i < n; i++)
        if (v[i] == x)
            return 1;
    return 0;
}
/* the notes to sound now (nw, n), played: what stopped sounding let go, what is new pressed (at vel); the chord is
 * what a step writes next (chord_remember). hold: HOLD is on */
static void chords_play(const uint8_t *nw, int n, int srec, int vel, int hold)
{
    int i;
    if (chs_trk < 0)
        return;
    for (i = 0; i < chs_n; i++)
        if (!chs_has(nw, n, chs_note[i])) {
            engine_key(chs_trk, chs_note[i], 0, 0);
            chord_del(chs_note[i]);
        }
    for (i = 0; i < n; i++)
        if (!chs_has(chs_note, chs_n, nw[i])) {
            engine_key(chs_trk, nw[i], 1, vel);
            chord_remember(nw[i]);
            if (srec)
                step_rec_key(nw[i]);
        }
    memcpy(chs_note, nw, (size_t)n);
    chs_n = (uint8_t)n;
    /* HOLD tapped off and the chord gone: the track's hold player keeps what it was given (its own latch) and would
     * ring on, so its notes go too (the user, 2026-12-03: "the hold not releasing on chords") */
    if (chs_hold && !hold && !n && proj.trk[chs_trk].par[TP_PLAYER] % NPL == PL_HOLD)
        engine_track_off(chs_trk);   /* (engine_keys_off now keeps a held player's notes) */
    chs_hold = (uint8_t)hold;
}
/* the chord cf_chord asks for, played, and its name said */
static void chords_apply(int srec)
{
    const cf_chord_out_t *o = &chs.out;
    int n = o->sounding ? o->n : 0;
    if (chs_trk < 0)
        return;
    chords_play(o->note, n, srec, 127, o->hold);
    if (n && !o->single) {
        cf_spell_t sp;
        char nm[16];
        cf_key_spell(chs.cfg.tonic, chs.cfg.scale, &sp);
        cf_chord_name(o->root_pc, o->mask, o->bass_pc, &sp, nm);
        say("CHORD", nm);
#if PLAT_SMK37
        chd_now[0] = 0;
        s_cat(chd_now, nm);                      /* (the Chords page shows it: pages.c draw_chords) */
#endif
    }
}
static void chords_set(int trk, int what, int d);
#include "orchid.c"                     /* the SMK-37's orchid layout: ChoralRoot's chord playing */
/* every key up, every latch and HOLD cleared, the notes let go */
static void chords_release(void)
{
    orc_release();
    orc.hold = orc.lock = orc.lq = orc.lext = 0;
    cf_chord_reset(&chs);
    chs_keys = 0;
    chords_apply(0);
    chs_hold = 0;
}
/* a chord-mode key down (1) or up (0) */
static void chords_key(int k, int down, int srec)
{
    if (chs_trk >= 0 && chords_orc(chs_trk)) {   /* (orchid: a pad, the FM-1's white key it stands for) */
        orc_pad(ordinal(WHITE_K, 16, k), down);
        return;
    }
    chs_keys = down ? chs_keys | 1u << k : chs_keys & ~(1u << k);
    if (cf_chord_key(&chs, k, down))
        chords_apply(srec && down);
    if (!down && srec && !chs_keys && ui.srec_down) {   /* (step record: the chord's keys all up, its notes on the
                                                         * step, the cursor moves on once) */
        ui.srec_down = 1;
        step_rec_key_up();
    }
}
/* every frame: the selected track, its settings, the conductor's key and the octave followed */
static void chords_frame(void)
{
    int t = sel_trk();
    cf_chord_cfg_t g;
    static uint8_t orcm;                 /* (the layout was orchid: a change of layout lets everything go too) */
#if PLAT_SMK37
    chd_btns = chs_trk >= 0 ? chs.out.buttons : 0;   /* (the Chords page's buttons lit: pages.c draw_chords) */
    chd_hold = (uint8_t)(chs_trk >= 0 && chs.out.hold);
#endif
    if (!chords_on(t))
        t = -1;
    if (t != chs_trk || (t >= 0 && chords_orc(t) != orcm)) {
        chords_release();
        chs_trk = (int8_t)t;
        orcm = (uint8_t)(t >= 0 && chords_orc(t));
        if (t >= 0) {
            chords_cfg(t, &g);
            cf_chord_init(&chs, &g);
        }
        return;
    }
    if (t < 0)
        return;
    chords_cfg(t, &g);
    if (chords_orc(t)) {                 /* (orchid: the key and scale for the names; a chord sounding keeps its notes) */
        chs.cfg = g;
        return;
    }
    if (memcmp(&g, &chs.cfg, sizeof g)) {
        cf_chord_config(&chs, &g);
        chords_apply(0);
    }
}
/* the lights: chord-mode's buttons dim (the layout), the ones in effect (held or latched) and HOLD lit */
static void chords_lights(uint32_t *k, uint32_t *dim)
{
    int idx;
    if (chs_trk < 0)
        return;
    if (chords_orc(chs_trk)) {
        orc_lights(k, dim);
        return;
    }
    for (int i = 0; i < CF_NKEYS; i++)
        if (cf_key_role(chs.cfg.algo, i, &idx) == CF_ROLE_BUTTON) {
            if (cf_is_off(&chs.cfg, idx) ? chs.out.hold : chs.out.buttons >> idx & 1u)
                *k |= 1u << i;
            else
                *dim |= 1u << i;
        }
}
/* EDIT's SEL list (ALGORITHM turns them): 0 KEYS, 1 LAYOUT (the four, then orchid on the SMK-37), 2 QUANTIZE; orchid's
 * 3 KEY MODE, 4 its SCALE, 5 VOICING, 6 PROGRESSION */
static void chords_set(int trk, int what, int d)
{
    uint8_t r;
    if (trk < 0 || trk >= NTRK || is_drum(trk))
        return;
    r = proj.trk[trk].rsv[3];
    if (what == 0)
        r = (uint8_t)(d > 0 ? r | CH_ON : r & ~CH_ON);
    else if (what == 1) {
#if PLAT_SMK37
        int nl = CH_NALG + 1, l = r & CH_ORC ? CH_NALG : chords_alg(trk);
#else
        int nl = CH_NALG, l = chords_alg(trk);
#endif
        l = (l + d + nl) % nl;
        if (l == CH_NALG)                /* (orchid: its voicing 0 in bits 2..5) */
            r = (uint8_t)((r & ~(15u << CH_ALG_SH)) | CH_ORC);
        else if (r & CH_ORC)             /* (out of orchid: Quantize basic again) */
            r = (uint8_t)((r & ~(CH_ORC | 15u << CH_ALG_SH)) | (uint32_t)l << CH_ALG_SH);
        else
            r = (uint8_t)((r & ~(3u << CH_ALG_SH)) | (uint32_t)l << CH_ALG_SH);
    } else if (what == 2)
        r = (uint8_t)((r & ~(3u << CH_Q_SH)) | (uint32_t)((chords_q(trk) + d + CH_NQ) % CH_NQ) << CH_Q_SH);
    else if (what == 3)
        r = (uint8_t)(d > 0 ? r | CH_KEYM : r & ~CH_KEYM);
    else if (what == 5)
        r = (uint8_t)((r & ~(15u << CH_ALG_SH)) | ((uint32_t)clampi(orc_voicing(trk) + d, -6, 6) & 15u) << CH_ALG_SH);
    else if (what == 4)
        orc_set_rsv9((orc_scale_set() + d + OR_NSCALE + 1) % (OR_NSCALE + 1), orc_prog());
    else if (what == 6)
        orc_set_rsv9(orc_scale_set(), (orc_prog() + d + OR_NPROG + 1) % (OR_NPROG + 1));
    if (r != proj.trk[trk].rsv[3]) {
        proj.trk[trk].rsv[3] = r;
        mark_dirty();
    }
}
