/* SPDX-License-Identifier: GPL-3.0-only
 * DFD ACID ENGINE 2 for the M-VAVE FM-1 (DARK FUNK DURCAL DESIGN, POLARIS SOUND LAB, MERIDA, YUCATAN, MEXICO), on Felucca 1.8.2's
 * drivers (Huegelton Instruments): keys, knobs, buttons, screen, audio, flash, USB and the sequencer are Felucca's; what is seen
 * and played is this instrument's. Voice A is track 1, voice B track 2 (eng_mizar.c), the drums track 3; track 4 is silent and
 * keeps the settings and the three patterns that are not playing. The lines are the web's and the plug-in's, note for note
 * (mizar_gen.h; the engine's working name was MIZAR, so its files are called that).
 *   PRESETS STYLE   ALGORITHM SOUND (the voice shown)   SELECT TEMPO   K1..K4 the page
 *   OCT+ NEW IDEA   OCT- VARY (SONG page: copy to the next pattern)   ARP ANSWER   GLO voice A / B   LFO DRUMS   SEQ KEEP
 *   FX page: SOUND / TONE / AIR / STEP / SONG   REC MUTE   SCL scale   ENV key   SAVE UNDO   PLAY   HOME help   EDIT language */
#include "mizar_tables.h"
#include "mizar_gen.h"
#include "mizar_planet.h"
#define ACID_MARK 40
#define MZ_SEEDS 128u
#define MZ_HOT 1500u
static const uint16_t MZ_HZ[128] = {30, 32, 33, 35, 37, 38, 40, 42, 45, 47, 49, 52, 54, 57, 60, 63, 66, 70, 73, 77, 81, 85, 89, 94, 98, 103, 108, 114, 120, 126, 132, 139, 146, 153, 161, 169, 178, 187, 196, 206, 217, 228, 239, 251, 264, 278, 292, 306, 322, 338, 355, 373, 392, 412, 433, 455, 478, 502, 528, 555, 583, 612, 643, 676, 710, 746, 784, 824, 865, 909, 955, 1004, 1055, 1108, 1164, 1223, 1285, 1351, 1419, 1491, 1566, 1646, 1729, 1817, 1909, 2006, 2107, 2214, 2326, 2444, 2568, 2698, 2835, 2979, 3130, 3289, 3455, 3630, 3814, 4008, 4211, 4424, 4648, 4884, 5132, 5392, 5665, 5952, 6254, 6571, 6904, 7254, 7621, 8008, 8414, 8840, 9288, 9759, 10253, 10773, 11319, 11893, 12496, 13129, 13794, 14494, 15228, 16000};
static const char *const ACID_KEY[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static struct { uint8_t sty, snd[2], scl, key, seed[2], keep, v, page, info, booted, drums, mute, lvl[2]; uint32_t hot_ms, hot_what, sig, rnd, edit_ms; uint8_t cs, pc, pn, chain, bars, used, id[3], undo; int8_t bar; uint16_t last; } acid = {.pn = 0xFF, .bars = 2, .used = 1, .id = {1, 2, 3}, .sig = ~0u, .rnd = 0x1234567u, .key = 9, .seed = {7, 7}};
static uint32_t acid_rand(void) { acid.rnd = acid.rnd * 1664525u + 1013904223u; return acid.rnd >> 8; }

/* ------------------------------------------------------------------ the lines <-> Felucca's steps ---
 * MIZAR's SLIDE glides into a note from the one before; Felucca's is on the step before, held into the next. */
static mz_line_t mz_l[2];
static void mz_put(uint32_t vi)
{
    track_t *t = &trk[vi]; const mz_line_t *L = &mz_l[vi]; uint32_t i, g = 0, n = 0;
    load_begin(t, UNDO_PAT);
    t->p[P_SLEN] = L->len; t->p[P_SDIV] = 2;
    for (i = 0; i < NSTEP; i++) {
        step_t *st = &t->step[i]; const mz_step_t *s = &L->s[i];
        step_clear(st);
        if (i >= L->len) continue;
        if (s->flags & MZ_ON) {
            st->time = ST_NOTE; st->note[0] = s->note; st->n = 1; st->vel = s->flags & MZ_ACC ? 127 : (uint8_t)(s->vel > 118u ? 118u : s->vel);
            st->flags = (uint8_t)(s->flags & MZ_ACC ? SF_ACCENT : 0u); g += s->gate; n++;
        } else if (s->flags & MZ_TIE) st->time = ST_TIE;
        else continue;
        if ((L->s[(i + 1u) % L->len].flags & (MZ_ON | MZ_SLIDE)) == (MZ_ON | MZ_SLIDE)) st->flags |= SF_SLIDE;
    }
    t->p[P_SGATE] = (int16_t)clamp(n ? (int32_t)(g * 128u / n / 100u) : 70, 8, 127);
    load_end(t);
}
static void mz_take(uint32_t vi)                                  /* what the track holds (after a power-on) */
{
    const track_t *t = &trk[vi]; mz_line_t *L = &mz_l[vi]; uint32_t i;
    mz_clean(L); L->len = (uint8_t)clamp(t->p[P_SLEN], 1, 64);
    for (i = 0; i < L->len; i++) {
        const step_t *st = &t->step[i], *pr = &t->step[(i + L->len - 1u) % L->len];
        if (st->time == ST_NOTE && st->n) L->s[i] = mz_mk(st->note[0], MZ_ON | (st->flags & SF_ACCENT ? MZ_ACC : 0u) | (pr->flags & SF_SLIDE ? MZ_SLIDE : 0u), t->p[P_SGATE] * 100 / 128, st->vel);
        else if (st->time == ST_TIE) L->s[i].flags = MZ_TIE;
    }
}
/* ------------------------------------------------------------------ UNDO: the two lines before the last idea or edit --- */
static mz_line_t mz_u[2];
static void mz_mark(void) { if (acid.edit_ms && fm1_ms - acid.edit_ms < 1200u) { acid.edit_ms = fm1_ms | 1u; return; } acid.edit_ms = fm1_ms | 1u; memcpy(mz_u, mz_l, sizeof mz_u); acid.undo = 1; }
static void mz_mark_now(void) { acid.edit_ms = 0; mz_mark(); acid.edit_ms = 0; }
static void mz_undo(void)
{
    uint32_t v, i; if (!acid.undo) return;
    for (v = 0; v < 2u; v++) { mz_line_t *a = &mz_l[v], *b = &mz_u[v]; uint8_t n = a->len; a->len = b->len; b->len = n; for (i = 0; i < 64u; i++) { const mz_step_t x = a->s[i]; a->s[i] = b->s[i]; b->s[i] = x; } mz_put(v); }
    acid.edit_ms = 0;
}
/* ------------------------------------------------------------------ four patterns: one plays (tracks 1 and 2), three wait in the
 * note bytes of track 4's steps, which never sound (no step of it has a note in use) and are saved with everything else --- */
#define MZ_PB 82u                                                 /* A 16 steps, B 24, two bytes each; the two lengths */
#define MZ_MAXLEN(v) ((v) ? 24u : 16u)
static uint8_t *mz_b(uint32_t i) { return &trk[3].step[1u + i / 4u].note[i & 3u]; }
static void mz_store(uint32_t slot)
{
    uint32_t v, i, o = slot * MZ_PB;
    for (v = 0; v < 2u; v++) { for (i = 0; i < MZ_MAXLEN(v); i++) { const mz_step_t *q = &mz_l[v].s[i]; *mz_b(o++) = q->note & 127u; *mz_b(o++) = (uint8_t)((q->flags & 15u) | (q->vel >> 4 & 7u) << 4); } }
    *mz_b(o++) = mz_l[0].len; *mz_b(o) = mz_l[1].len;
}
static void mz_fetch(uint32_t slot, mz_line_t *L)
{
    uint32_t v, i, o = slot * MZ_PB;
    for (v = 0; v < 2u; v++) { mz_clean(&L[v]); for (i = 0; i < MZ_MAXLEN(v); i++, o += 2u) { const uint8_t f = *mz_b(o + 1u); if (f & 15u) L[v].s[i] = mz_mk(*mz_b(o), f & 15u, 60, (uint32_t)(f >> 4) * 16u + 12u); } }
    for (v = 0; v < 2u; v++) L[v].len = (uint8_t)clamp(*mz_b(o + v), 1, (int32_t)MZ_MAXLEN(v));
}
static void mz_keep_pat(void) { *mz_b(246) = acid.pc; *mz_b(247) = (uint8_t)(acid.chain | acid.bars << 2); *mz_b(248) = acid.used; *mz_b(249) = (uint8_t)(acid.id[0] | acid.id[1] << 2 | acid.id[2] << 4); }
static void mz_reset_pat(void) { uint32_t i; for (i = 0; i < NSTEP; i++) step_clear(&trk[3].step[i]); acid.pc = 0; acid.pn = 0xFF; acid.chain = 0; acid.bars = 2; acid.used = 1; for (i = 0; i < 3u; i++) acid.id[i] = (uint8_t)(i + 1u); mz_keep_pat(); }
static void mz_find_pat(void)
{
    const uint32_t c = *mz_b(246), k = *mz_b(249), a = k & 3u, b = k >> 2 & 3u, d = k >> 4 & 3u;
    if (c > 3u || (1u << c | 1u << a | 1u << b | 1u << d) != 15u || !(*mz_b(248) >> c & 1u)) { mz_reset_pat(); return; }
    acid.pc = (uint8_t)c; acid.id[0] = (uint8_t)a; acid.id[1] = (uint8_t)b; acid.id[2] = (uint8_t)d; acid.used = *mz_b(248) & 15u; acid.chain = *mz_b(247) & 3u; acid.bars = *mz_b(247) >> 2 & 3u; acid.pn = 0xFF;
}
static uint32_t mz_slot(uint32_t p) { uint32_t i; for (i = 0; i < 2u; i++) if (acid.id[i] == p) break; return i; }
static void mz_go(uint32_t p)                                     /* pattern p plays now; one never used starts with an idea of its own */
{
    mz_line_t L[2]; const uint32_t s = mz_slot(p); uint32_t v;
    acid.pn = 0xFF; if (p == acid.pc) return;
    if (acid.used >> p & 1u) mz_fetch(s, L); else for (v = 0; v < 2u; v++) mz_make(&L[v], v, acid.sty, acid.key, acid.scl, (acid.seed[v] + 11u * p) & 127u);
    mz_store(s); acid.id[s] = acid.pc; acid.pc = (uint8_t)p; acid.used |= (uint8_t)(1u << p); acid.undo = 0; acid.edit_ms = 0;
    for (v = 0; v < 2u; v++) { mz_l[v] = L[v]; mz_put(v); trk[v].seq_idx = (uint16_t)(L[v].len - 1u); }
    acid.last = trk[0].seq_idx; acid.bar = -1; acid.cs = 0; mz_keep_pat();
}
static void mz_copy_next(void) { const uint32_t p = (acid.pc + 1u) & 3u, s = mz_slot(p); mz_store(s); acid.id[s] = acid.pc; acid.pc = (uint8_t)p; acid.used |= (uint8_t)(1u << p); acid.pn = 0xFF; mz_keep_pat(); }
static void mz_song(void)                                         /* the main loop: a waiting pattern enters after the line's last step */
{
    const uint32_t i = trk[0].seq_idx, n = mz_l[0].len;
    if (!song.playing) { acid.bar = 0; acid.last = (uint16_t)i; if (acid.pn < 4u) mz_go(acid.pn); return; }
    if (i < acid.last) acid.bar++;
    acid.last = (uint16_t)i;
    if (acid.chain && acid.pn > 3u && acid.bar >= (int32_t)(1u << acid.bars) - 1) acid.pn = (uint8_t)(acid.pc >= acid.chain ? 0u : acid.pc + 1u);
    if (acid.pn < 4u && i + 1u >= n) mz_go(acid.pn);
}
/* ------------------------------------------------------------------ the sounds --- */
static void acid_pump(uint32_t vi, uint32_t amt)                  /* Felucca's LFO through the matrix on AMP: up from every beat */
{
    track_t *t = &trk[vi];
    t->p[P_LSYNC] = 5; t->p[P_LWAVE] = 2; t->p[P_LTRIG] = 1; t->p[P_LPOL] = 1; t->p[P_LD_AMP] = 0;
    t->p[P_M4SRC] = 1; t->p[P_M4DST] = 4; t->p[P_M4AMT] = (int16_t)clamp((int32_t)amt, 0, 63);
}
static void mz_level(uint32_t vi) { trk[vi].p[P_LEVEL] = acid.mute >> vi & 1u ? 0 : acid.lvl[vi]; }
static void acid_sound(uint32_t vi, uint32_t i)
{
    const mz_sound_t *d = &MZ_SND[i % MZ_NSND]; track_t *t = &trk[vi]; uint32_t k; const int16_t pump = t->p[P_M4AMT];
    acid.snd[vi] = (uint8_t)(i % MZ_NSND);
    load_begin(t, UNDO_SOUND);
    if (t->eng_req != ENGI_DFDACID) set_engine_of(t, ENGI_DFDACID);
    apply_preset_to(t, 0);
    for (k = 0; k < 8u; k++) t->p[P_E0 + k] = d->e[k];
    t->p[P_DETUNE] = d->width; t->p[P_ED_FX] = d->noise;
    t->p[P_ATK] = d->atk; t->p[P_DEC] = d->dec; t->p[P_SUS] = d->sus; t->p[P_REL] = d->rel;
    t->p[P_VOICE] = V_LEGATO; t->p[P_GLIDE] = d->glide;
    t->p[P_CHOR] = d->cho; t->p[P_DLY] = d->dly; t->p[P_REV] = d->rev;
    acid.lvl[vi] = d->lvl; mz_level(vi);
    acid_pump(vi, (uint32_t)pump);
    load_end(t);
}
/* ------------------------------------------------------------------ the drums (LFO): Felucca's DRUM engine, a kit per groove --- */
#define ACID_NSTY MZ_NSTY
#define ACID_NGRV 6u
static const char *const ACID_GRV[ACID_NGRV] = {"OFF", "HOUSE", "TECHNO", "BREAKS", "ELECTRO", "RAVE"};
static const uint8_t ACID_GRV_KIT[ACID_NGRV] = {0, 8, 9, 10, 4, 5};            /* -, 77, DEEP, TIGHT, 80, 10 (eng_drum.c DK_*) */
static const uint8_t ACID_STY_GRV[MZ_NSTY] = {1, 2, 2, 4, 1, 2, 1, 3, 2, 0};   /* House .. Slow orbit */
enum { DK = 1, DS = 2, DC = 4, DH = 8, DO = 16, DT = 32, DR = 64, DB = 128 };
static const uint8_t ACID_GRV_BASE[ACID_NGRV][16] = {
    {0},
    {DK, 0, DO, 0, DK | DC, 0, DO, 0, DK, 0, DO, 0, DK | DC, 0, DO, 0},                                    /* HOUSE */
    {DK | DH, DH, DO, DH, DK | DH, DH, DO, DR, DK | DH, DH, DO, DH, DK | DH | DC, DH, DO, DH},              /* TECHNO */
    {DK | DH, 0, DH, 0, DS | DH, 0, DH, DK, DH, 0, DK | DH, 0, DS | DH, 0, DH, 0},                          /* BREAKS */
    {DK | DH, 0, DH, DK, DS | DC | DH, 0, DH, 0, DH, 0, DK | DH, 0, DS | DC | DH, 0, DH, DT},              /* ELECTRO */
    {DK | DH, DH, DO, DH, DK | DS | DH, DH, DO, DH, DK | DH, DH, DO, DH, DK | DS | DH, DH, DO, DS},         /* RAVE */
};
static uint8_t acid_drum_step(uint32_t g, uint32_t s, uint32_t *r)               /* the groove's step, the seed's variation */
{
    uint8_t h = ACID_GRV_BASE[g][s];
    uint32_t v;
    *r = *r * 1664525u + 1013904223u;
    v = *r >> 24;
    switch (g) {
    case 1: if ((s & 1u) && v < 90u) h |= DH; if ((s == 3u || s == 11u) && v > 200u) h |= DR; if (s == 15u && v > 225u) h |= DK; break;
    case 2: if ((s == 3u || s == 13u) && v > 180u) h |= DR; if (s == 14u && v > 200u) h |= DK; break;
    case 3: if ((s == 9u || s == 15u) && v > 150u) h |= DS; if (s == 6u && v > 170u) h |= DK; if (s == 11u && v > 210u) h |= DK; break;
    case 4: if (s >= 13u && v > 150u) h |= DT; if (s == 6u && v > 180u) h |= DK; if ((s & 1u) && v < 60u) h |= DH; break;
    case 5: if (s >= 12u && v > 170u) h |= DS; if (s == 10u && v > 200u) h |= DC; break;
    default: break;
    }
    return h;
}
static void acid_drums_write(void)                                /* track 3 from the groove, the style and the seed */
{
    track_t *t = &trk[2];
    const uint32_t g = acid.drums % ACID_NGRV;
    uint32_t s, r = (acid.sty * 31u + acid.seed[0] + 1u) * 2654435761u + g * 40503u;
    if (!g) {
        t->p[P_LEVEL] = 0;
        for (s = 0; s < NSTEP; s++) step_clear(&t->step[s]);
        return;
    }
    if (t->eng_req != ENGI_DRUM) set_engine_of(t, ENGI_DRUM);
    if (t->p[P_E0] != ACID_GRV_KIT[g] || t->p[P_LEVEL] == 0) {
        apply_preset_to(t, 0);
        t->p[P_E0] = ACID_GRV_KIT[g];
        t->p[P_LEVEL] = 98;
        t->p[P_DLY] = 0;
        t->p[P_REV] = 4;
    }
    t->p[P_SLEN] = 16;
    t->p[P_SDIV] = 2;                                             /* 1/16, as the acid line */
    for (s = 0; s < NSTEP; s++) {
        step_t *st = &t->step[s];
        uint8_t h;
        step_clear(st);
        if (s >= 16u) continue;
        h = acid_drum_step(g, s, &r);
        if (!h) continue;
        st->time = ST_NOTE;
        st->n = 0;
        st->vel = 100;
        st->hit = h;
        st->acc = (uint8_t)(((s & 3u) == 0u ? h & DK : 0u) | ((s == 4u || s == 12u) ? h & (DS | DC) : 0u));
    }
}

static void acid_keep(void)                                       /* the settings, in the silent track 4 */
{
    track_t *t = &trk[3];
    if (t->eng_req != ENGI_DFDACID) set_engine_of(t, ENGI_DFDACID);
    t->p[P_LEVEL] = 0; t->p[P_SLEN] = 1;
    t->p[P_E0] = (int16_t)(100 + acid.drums); t->p[P_E1] = acid.sty; t->p[P_E2] = acid.snd[0]; t->p[P_E3] = acid.snd[1];
    t->p[P_E4] = (int16_t)(acid.scl * 12u + acid.key); t->p[P_E5] = acid.seed[0]; t->p[P_E6] = acid.seed[1]; t->p[P_E7] = (int16_t)(ACID_MARK + acid.keep + acid.mute * 4u);
}
static int acid_recover(void)
{
    const track_t *t = &trk[3]; const int32_t mk = t->p[P_E7] - ACID_MARK; uint32_t i;
    if (trk[0].eng_req != ENGI_DFDACID || trk[1].eng_req != ENGI_DFDACID || t->eng_req != ENGI_DFDACID || mk < 0 || mk > 15 || t->p[P_E0] < 100 || t->p[P_E0] >= 100 + (int16_t)ACID_NGRV) return 0;
    acid.drums = (uint8_t)(t->p[P_E0] - 100); acid.sty = (uint8_t)((uint32_t)t->p[P_E1] % MZ_NSTY);
    acid.snd[0] = (uint8_t)((uint32_t)t->p[P_E2] % MZ_NSND); acid.snd[1] = (uint8_t)((uint32_t)t->p[P_E3] % MZ_NSND);
    acid.scl = (uint8_t)((uint32_t)t->p[P_E4] / 12u % 8u); acid.key = (uint8_t)((uint32_t)t->p[P_E4] % 12u);
    acid.seed[0] = (uint8_t)(t->p[P_E5] & 127); acid.seed[1] = (uint8_t)(t->p[P_E6] & 127); acid.keep = (uint8_t)(mk & 3); acid.mute = (uint8_t)(mk >> 2);
    for (i = 0; i < 2u; i++) { mz_take(i); acid.lvl[i] = trk[i].p[P_LEVEL] > 0 ? (uint8_t)trk[i].p[P_LEVEL] : MZ_SND[acid.snd[i]].lvl; }
    mz_find_pat();
    return 1;
}
static void acid_drums_go(void) { load_begin(&trk[2], UNDO_SOUND | UNDO_PAT); acid_drums_write(); load_end(&trk[2]); }
static void acid_style(uint32_t i, int all)                       /* a style: tempo, sounds, lines; KEEP protects a voice unless all */
{
    uint32_t v;
    const mz_style_t *S = &MZ_STY[i % MZ_NSTY];
    acid.sty = (uint8_t)(i % MZ_NSTY);
    song.g[G_BPM] = S->bpm; song.g[G_SWING] = S->swing;
    for (v = 0; v < 2u; v++) {
        if (!all && (acid.keep >> v & 1u)) continue;
        acid_sound(v, v ? S->snd2 : S->snd1); acid_pump(v, S->pump);
        mz_make(&mz_l[v], v, acid.sty, acid.key, acid.scl, acid.seed[v]); mz_put(v);
    }
    if (acid.drums) acid.drums = ACID_STY_GRV[acid.sty] ? ACID_STY_GRV[acid.sty] : 1u;
    acid_drums_go();
    trk[3].p[P_LEVEL] = 0; if (all) mz_reset_pat();
    acid_keep(); song.sel = acid.v;
}
/* ------------------------------------------------------------------ the hooks Felucca's pages call (none shown) --- */
static int an_page(uint32_t g) { return g >= GR_AN_ALIGN && g <= GR_AN_VISION; }
static void an_knob(uint32_t g, uint32_t slot, int32_t steps) { (void)g; (void)slot; (void)steps; }
static void an_oct(void) {}
static const char *an_act_name(void) { return ""; }
static void an_graph(uint32_t g) { (void)g; }
static void an_columns(uint32_t g) { uint32_t c; (void)g; for (c = 0; c < 4u; c++) draw_column(c, "-", "", "", VAL(c), -1, ICON_AUTO); }
static uint32_t an_sig(void) { return 0; }
static void an_home_vision(void) {}

/* ------------------------------------------------------------------ the main loop --- */
static void andro_poll(void)
{
    lang_es = (uint8_t)(ui_idle >> 7);
    if (!acid.booted) { acid.booted = 1; acid.rnd ^= fm1_ms * 2654435761u; if (!acid_recover()) { acid.drums = 1; acid_style(0, 1); } }
    mz_song();
    an_live_fx = 0;
}
static void acid_hot(uint32_t what) { acid.hot_ms = fm1_ms | 1u; acid.hot_what = what; }
#define MZ_NPG 5u
static const char *const MZ_PAGE[MZ_NPG] = {"SOUND", "TONE", "AIR", "STEP", "SONG"};
static const char *const MZ_KN[MZ_NPG][4] = {{"CUT", "RES", "ENV", "DEC"}, {"WAVE", "SUB", "DRIVE", "ACC"}, {"PUMP", "ECHO", "REVERB", "LEVEL"}, {"STEP", "NOTE", "KIND", "LENGTH"}, {"PATTERN", "PLAYS", "BARS", "SWING"}};
static const char *const MZ_KIND[6] = {"OFF", "NOTE", "ACCENT", "SLIDE", "ACC+SLD", "TIE"};
static const uint8_t MZ_KF[6] = {0, MZ_ON, MZ_ON | MZ_ACC, MZ_ON | MZ_SLIDE, MZ_ON | MZ_ACC | MZ_SLIDE, MZ_TIE};
static const char *const MZ_CHAIN[4] = {"ONE", "A B", "A B C", "A B C D"};
static uint32_t mz_kind(const mz_step_t *q) { return q->flags & MZ_TIE ? 5u : !(q->flags & MZ_ON) ? 0u : 1u + (q->flags & MZ_ACC ? 1u : 0u) + (q->flags & MZ_SLIDE ? 2u : 0u); }
static int mz_in(int32_t n) { uint32_t k; const uint32_t pc = (uint32_t)(n - (int32_t)acid.key + 120) % 12u; for (k = 0; k < MZ_SCALE[acid.scl][0]; k++) if (MZ_SCALE[acid.scl][1u + k] == pc) return 1; return 0; }
static void mz_edit(uint32_t k, int32_t d)                        /* the STEP page's four knobs */
{
    mz_line_t *L = &mz_l[acid.v]; mz_step_t *q; uint32_t i;
    if (acid.cs >= L->len) acid.cs = 0;
    q = &L->s[acid.cs];
    if (k == 0u) { acid.cs = (uint8_t)((acid.cs + d + 8 * L->len) % L->len); return; }
    mz_mark();
    if (k == 3u) { L->len = (uint8_t)clamp(L->len + (d > 0 ? 1 : -1), 1, (int32_t)MZ_MAXLEN(acid.v)); if (acid.cs >= L->len) acid.cs = (uint8_t)(L->len - 1u); mz_put(acid.v); return; }
    if (!(q->flags & MZ_ON)) {                                    /* an empty step takes the note before it */
        int32_t n = mz_root(acid.v, acid.key);
        for (i = 1; i < L->len; i++) { const mz_step_t *o = &L->s[(acid.cs + L->len - i) % L->len]; if (o->flags & MZ_ON) { n = o->note; break; } }
        if (k == 1u) *q = mz_mk(n, MZ_ON, 60, 100); else q->note = (uint8_t)n;
    } else if (k == 1u) { int32_t n = q->note, g; for (g = 0; g < 12; g++) { n += d > 0 ? 1 : -1; if (mz_in(n)) break; } q->note = (uint8_t)clamp(n, 24, 96); }
    if (k == 2u) { q->flags = MZ_KF[(mz_kind(q) + (d > 0 ? 1u : 5u)) % 6u]; q->vel = 100; }
    mz_put(acid.v);
}
static void mz_songknob(uint32_t k, int32_t d)
{
    if (k == 0u) { const uint32_t p = ((acid.pn < 4u ? acid.pn : acid.pc) + (d > 0 ? 1u : 3u)) & 3u; acid.pn = p == acid.pc ? 0xFF : (uint8_t)p; }
    else if (k == 1u) { acid.chain = (uint8_t)clamp(acid.chain + (d > 0 ? 1 : -1), 0, 3); acid.bar = 0; }
    else if (k == 2u) { acid.bars = (uint8_t)clamp(acid.bars + (d > 0 ? 1 : -1), 0, 3); acid.bar = 0; }
    else song.g[G_SWING] = (int16_t)clamp(song.g[G_SWING] + d, 0, 60);
    mz_keep_pat();
}
static int16_t *acid_knob(uint32_t page, uint32_t k, int32_t *hi)
{
    static const uint8_t ID[3][4] = {{P_E1, P_E2, P_E3, P_E4}, {P_E0, P_E7, P_E6, P_E5}, {P_M4AMT, P_DLY, P_REV, P_LEVEL}};
    const uint8_t id = ID[page % 3u][k & 3u];
    *hi = id == P_M4AMT ? 63 : id == P_E2 ? 122 : 127;
    return &trk[acid.v].p[id];
}
static void mz_new(uint32_t v) { acid.seed[v] = (uint8_t)((acid.seed[v] + 1u + acid_rand() % 9u) % MZ_SEEDS); mz_make(&mz_l[v], v, acid.sty, acid.key, acid.scl, acid.seed[v]); mz_put(v); }
static uint8_t mz_moved(int32_t n, int32_t mv, uint32_t key, uint32_t scl)
{
    uint32_t g, k; n += mv;
    for (g = 0; g < 6u; g++) { const uint32_t pc = (uint32_t)(n - (int32_t)key + 120) % 12u; for (k = 0; k < MZ_SCALE[scl][0]; k++) if (MZ_SCALE[scl][1u + k] == pc) break; if (k < MZ_SCALE[scl][0]) break; n--; }
    return (uint8_t)clamp(n, 12, 108);
}
static void mz_rekey(uint32_t key, uint32_t scl)                  /* all four patterns move with the key and settle in the scale, as on the web */
{
    const int32_t mv = ((int32_t)key - acid.key + 18) % 12 - 6; uint32_t v, i, p;
    for (v = 0; v < 2u; v++) { for (i = 0; i < mz_l[v].len; i++) mz_l[v].s[i].note = mz_moved(mz_l[v].s[i].note, mv, key, scl); mz_put(v); }
    for (p = 0; p < 3u; p++) if (acid.used >> acid.id[p] & 1u) for (i = 0; i < 40u; i++) { uint8_t *b = mz_b(p * MZ_PB + i * 2u); *b = mz_moved(*b, mv, key, scl); }
    acid.undo = 0; acid.key = (uint8_t)key; acid.scl = (uint8_t)scl; acid_keep();
}
static void acid_input(void)
{
    const uint32_t pressed = fm1_input_edges(0); uint32_t id, v; int32_t s, k, hi;
    midi_take(); midi_pc_poll(); fm6_poll(); settings_later_poll();
    if ((s = panel_enc(EN_PRESET)) != 0) { acid_style(acid.sty + (s > 0 ? 1u : MZ_NSTY - 1u), 0); acid_hot(20); }
    if ((s = panel_enc(EN_ALGO)) != 0) { acid_sound(acid.v, acid.snd[acid.v] + (s > 0 ? 1u : MZ_NSND - 1u)); acid_keep(); acid_hot(21); }
    if ((s = panel_enc(EN_SELECT)) != 0) { song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + s, 40, 220); acid_hot(22); }
    for (k = 0; k < 4; k++) {
        int16_t *p;
        if ((s = panel_enc(EN_K1 + (uint32_t)k)) == 0) continue;
        if (acid.page > 2u) { if (acid.page == 3u) mz_edit((uint32_t)k, s); else mz_songknob((uint32_t)k, s); acid.sig = ~0u; continue; }
        p = acid_knob(acid.page, (uint32_t)k, &hi);
        *p = (int16_t)clamp(*p + s * (hi > 63 ? 2 : 1), 0, hi);
        if (acid.page == 2u && k == 0) acid_pump(acid.v, (uint32_t)*p);
        if (acid.page == 2u && k == 3) { acid.lvl[acid.v] = (uint8_t)*p; acid.mute &= (uint8_t)~(1u << acid.v); acid_keep(); }
        acid_hot((uint32_t)k + acid.page * 4u);
    }
    for (id = 0; id < 14u; id++) {
        if (!((pressed >> id) & 1u)) continue;
        switch (panel_btn_of(id)) {
        case B_PLAY: transport_req = song.playing || chain_busy() || seq_counting() ? 2u : 1u; break;
        case B_OCTUP:
            if (acid.keep == 3u) { acid_hot(29); break; }
            mz_mark_now(); for (v = 0; v < 2u; v++) if (!(acid.keep >> v & 1u)) mz_new(v);
            if (acid.drums) acid_drums_go();
            acid_keep(); acid_hot(23); break;
        case B_OCTDN:
            if (acid.page == 4u) { mz_copy_next(); acid_hot(33); break; }
            if (acid.keep == 3u) { acid_hot(29); break; }
            mz_mark_now();
            for (v = 0; v < 2u; v++) if (!(acid.keep >> v & 1u)) { mz_vary(&mz_l[v], acid_rand(), 3); mz_put(v); }
            acid_hot(24); break;
        case B_ARP:                                               /* the other voice answers the one shown (or the one kept) */
            v = acid.keep == 1u ? 1u : acid.keep == 2u ? 0u : 1u - acid.v;
            if (acid.keep == 3u) { acid_hot(29); break; }
            mz_mark_now(); mz_answer(&mz_l[1u - v], &mz_l[v], v, acid.key, acid.scl, acid_rand()); mz_put(v); acid_hot(25 + v); break;
        case B_GLO: acid.v ^= 1u; song.sel = acid.v; acid.hot_ms = 0; break;
        case B_FX: acid.page = (uint8_t)((acid.page + 1u) % MZ_NPG); acid.hot_ms = 0; break;
        case B_SEQ: acid.keep ^= (uint8_t)(1u << acid.v); acid_keep(); acid_hot(27); break;
        case B_REC: acid.mute ^= (uint8_t)(1u << acid.v); mz_level(acid.v); acid_keep(); acid_hot(28); break;
        case B_LFO: acid.drums = (uint8_t)((acid.drums + 1u) % ACID_NGRV); acid_drums_go(); acid_keep(); acid_hot(30); break;
        case B_SCL: mz_rekey(acid.key, (acid.scl + 1u) & 7u); acid_hot(31); break;
        case B_ENV: mz_rekey((acid.key + 1u) % 12u, acid.scl); acid_hot(32); break;
        case B_EDIT: lang_es ^= 1u; ui_idle = (uint8_t)(lang_es ? ui_idle | 0x80u : ui_idle & 0x7Fu); settings_later(); break;
        case B_SAVE: mz_undo(); acid_hot(34); break;
        case B_HOME: acid.info ^= 1u; break;
        default: break;
        }
        acid.sig = ~0u;
    }
}
/* ------------------------------------------------------------------ the screen: the planet, the two voices, the hazard band --- */
#define MZ_BG RGB(232, 236, 232)
#define MZ_INK RGB(8, 10, 12)
#define MZ_DIM RGB(92, 98, 100)
#define MZ_WELL RGB(212, 217, 213)
#define MZ_BEAT RGB(178, 184, 180)
#define MZ_A RGB(255, 61, 0)
#define MZ_B RGB(52, 92, 106)
#define MZ_B2 RGB(140, 200, 226)
#define MZ_WHITE RGB(255, 255, 255)
#define MZ_SPACE RGB(4, 6, 8)
#define MZ_FOG RGB(150, 158, 160)
static uint16_t mz_col(uint32_t v) { return v ? MZ_B : MZ_A; }
static void mz_hazard(int32_t x, int32_t y, int32_t w, int32_t h, int32_t off, uint16_t a, uint16_t b) { int32_t i, j; for (j = 0; j < h; j++) for (i = 0; i < w; i++) cv_pset(x + i, y + j, ((uint32_t)(i + j + 1200 - off) / 6u) & 1u ? a : b); }
static struct { uint8_t x, y, v, acc; uint32_t ms; } mz_hit[6]; static uint32_t mz_nh;
static void mz_spot(uint32_t v, uint32_t note, uint32_t k, int32_t *x, int32_t *y)   /* where a note lands: higher is higher, A left, B right (as on the web) */
{
    const int32_t q = clamp((int32_t)note - 28, 0, 48), hy = -4 + q * 46 / 48, h = (int32_t)(mz_hash(k, v + 5u, 9u) >> 8 & 255u);
    *y = -hy; *x = (v ? 1 : -1) * (3 + 32 * h / 256) * (62 - (hy < 0 ? -hy : hy)) / 62;
}
static void mz_glow(int32_t cx, int32_t cy, int32_t r, int32_t amt, uint16_t c)   /* light added to what is there */
{
    int32_t x, y; const int32_t cr = c >> 11, cg = c >> 5 & 63, cb = c & 31;
    for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) {
        const int32_t d = x * x + y * y, px = cx + x, py = cy + y; int32_t k; uint32_t o; uint16_t w;
        if (d >= r * r || (uint32_t)px >= cv_w || (uint32_t)py >= cv_h) continue;
        k = (r * r - d) * 256 / (r * r); k = k * k / 256 * amt / 256;
        o = (uint32_t)py * cv_w + (uint32_t)px; w = swap16(cv_px[o]);
        { const int32_t a = (w >> 11) + cr * k / 128, g = (w >> 5 & 63) + cg * k / 128, b = (w & 31) + cb * k / 128 + (k > 200 ? (k - 200) / 4 : 0);
          cv_px[o] = swap16((uint32_t)(a > 31 ? 31 : a) << 11 | (uint32_t)(g > 63 ? 63 : g) << 5 | (uint32_t)(b > 31 ? 31 : b)); }
    }
}
static void mz_planet(int32_t cx, int32_t cy, uint32_t ms)
{
    const uint8_t *q = PL_LOOK; const uint32_t rot = ms / 4u, r8 = rot >> 7, f = rot & 127u; int32_t y, x;
    for (y = 0; y < 2 * PL_R; y++) {
        const int32_t hw = PL_ROW[y], py = cy - PL_R + y;
        if ((uint32_t)py >= cv_h) { q += 6 * hw; continue; }
        for (x = -hw; x < hw; x++, q += 3) {
            const uint8_t *t = PL_TEX + (uint32_t)q[1] * PL_W; uint32_t l; const int32_t px = cx + x;
            if ((uint32_t)px >= cv_w) continue;
            l = (t[(q[0] + r8) & 255u] * (128u - f) + t[(q[0] + r8 + 1u) & 255u] * f) >> 7;
            l = l * q[2] >> 8; l = 5u + l * 13u / 8u; if (l > 190u) l = 190u + (l - 190u) / 3u; if (l > 255u) l = 255u;
            cv_px[(uint32_t)py * cv_w + (uint32_t)px] = swap16((l * 30u / 255u) << 11 | (l * 62u / 255u) << 5 | (l * 31u / 255u));
        }
    }
}
static void mz_roll(uint32_t v, int32_t y0, int32_t h, int32_t cur, int32_t sel)
{
    const mz_line_t *L = &mz_l[v]; const int32_t n = L->len, muted = acid.mute >> v & 1u; const uint16_t c = muted ? MZ_DIM : mz_col(v); int32_t i, lo = 127, hi = 0;
    for (i = 0; i < n; i++) if (L->s[i].flags & MZ_ON) { lo = L->s[i].note < lo ? L->s[i].note : lo; hi = L->s[i].note > hi ? L->s[i].note : hi; }
    if (hi < lo) { lo = 40; hi = 52; }
    if (hi - lo < 12) { lo -= (12 - hi + lo) / 2; hi = lo + 12; }
    for (i = 0; i < n; i++) {
        const int32_t x = 8 + i * 224 / n, w = 8 + (i + 1) * 224 / n - x - 1; const mz_step_t *s = &L->s[i]; int32_t k = i;
        cv_rect(x, y0, w, h, (i & 3) ? MZ_WELL : MZ_BEAT);
        if (i == cur) cv_rect(x, y0 + h - 4, w, 4, MZ_INK);
        if (i == sel) { cv_rect(x - 1, y0 - 2, w + 2, 2, MZ_INK); cv_rect(x - 1, y0 + h, w + 2, 2, MZ_INK); cv_rect(x - 1, y0 - 2, 2, h + 4, MZ_INK); cv_rect(x + w - 1, y0 - 2, 2, h + 4, MZ_INK); }
        while (k > 0 && (L->s[k].flags & MZ_TIE)) k--;
        if (!(L->s[k].flags & MZ_ON) || !(s->flags & (MZ_ON | MZ_TIE))) continue;
        { const int32_t y = y0 + h - 13 - (L->s[k].note - lo) * (h - 18) / (hi - lo), join = (s->flags & MZ_TIE) || (i + 1 < n && (L->s[i + 1].flags & (MZ_SLIDE | MZ_TIE)));
          if (s->flags & MZ_ACC) cv_rect(x, y - 3, w, 2, MZ_INK);
          cv_rect(x, y, join ? w + 1 : w * 3 / 4, 7, c); }
    }
}
static void mz_num(char *b, int32_t v) { if (v < 0) { str_cpy(b, "-", 2); fmt_int(b + 1, (uint32_t)-v); } else fmt_int(b, (uint32_t)v); }
static void mz_name(char *b, uint32_t n) { str_cpy(b, ACID_KEY[n % 12u], 4); mz_num(b + str_len(b), (int32_t)(n / 12u) - 1); }
static void acid_val(char *b, uint32_t page, uint32_t k, int32_t *f)   /* the value in words; *f the bar, 0..256 */
{
    if (page == 3u) {
        const mz_line_t *L = &mz_l[acid.v]; const mz_step_t *q = &L->s[acid.cs % L->len];
        if (k == 0u) { fmt_int(b, acid.cs + 1u); *f = (acid.cs + 1) * 256 / L->len; } else if (k == 1u) { if (q->flags & MZ_ON) mz_name(b, q->note); else str_cpy(b, "-", 2); *f = q->flags & MZ_ON ? clamp((q->note - 24) * 256 / 72, 0, 256) : 0; }
        else if (k == 2u) { str_cpy(b, MZ_KIND[mz_kind(q)], 10); *f = (int32_t)mz_kind(q) * 256 / 5; } else { fmt_int(b, L->len); *f = L->len * 256 / (int32_t)MZ_MAXLEN(acid.v); }
        return;
    }
    if (page == 4u) {
        const uint32_t p = acid.pn < 4u ? acid.pn : acid.pc;
        if (k == 0u) { b[0] = (char)('A' + p); b[1] = 0; *f = (int32_t)(p + 1u) * 64; } else if (k == 1u) { str_cpy(b, MZ_CHAIN[acid.chain], 10); *f = (acid.chain + 1) * 64; }
        else if (k == 2u) { fmt_int(b, 1u << acid.bars); *f = (acid.bars + 1) * 64; } else { mz_num(b, song.g[G_SWING]); *f = song.g[G_SWING] * 256 / 60; }
        return;
    }
    { int32_t hi, v = *acid_knob(page, k, &hi); *f = v * 256 / hi;
      if (!page && !k) { const uint32_t hz = MZ_HZ[v & 127]; if (hz >= 1000u) { fmt_int(b, hz / 1000u); str_cpy(b + str_len(b), ".", 2); fmt_int(b + str_len(b), hz / 100u % 10u); str_cpy(b + str_len(b), "K", 2); } else fmt_int(b, hz); return; }
      fmt_int(b, (uint32_t)(v * 100 / hi)); }
}
static const char *mz_hot_text(char *b, uint32_t n)
{
    const uint32_t w = acid.hot_what; int32_t f;
    if (w < 12u) { acid_val(b, w / 4u, w & 3u, &f); return MZ_KN[w / 4u][w & 3u]; }
    switch (w) {
    case 20: str_cpy(b, MZ_STY[acid.sty].name, n); return "STYLE";
    case 21: str_cpy(b, MZ_SND[acid.snd[acid.v]].name, n); return "SOUND";
    case 22: fmt_int(b, (uint32_t)song.g[G_BPM]); return "TEMPO";
    case 23: str_cpy(b, MZ_STY[acid.sty].name, n); return "NEW IDEA";
    case 24: str_cpy(b, "CHANGED A BIT", n); return "VARY";
    case 25: str_cpy(b, "A ANSWERS B", n); return "ANSWER";
    case 26: str_cpy(b, "B ANSWERS A", n); return "ANSWER";
    case 27: str_cpy(b, acid.keep >> acid.v & 1u ? "ON" : "OFF", n); return "KEEP";
    case 28: str_cpy(b, acid.mute >> acid.v & 1u ? "ON" : "OFF", n); return "MUTE";
    case 29: str_cpy(b, "BOTH KEPT", n); return "KEEP";
    case 30: str_cpy(b, ACID_GRV[acid.drums % ACID_NGRV], n); return "DRUMS";
    case 31: str_cpy(b, MZ_SCL_NAME[acid.scl & 7u], n); return "SCALE";
    case 33: b[0] = (char)('A' + acid.pc); b[1] = 0; return "COPIED TO";
    case 34: str_cpy(b, acid.undo ? "ONE STEP BACK" : "NOTHING TO UNDO", n); return "UNDO";
    default: str_cpy(b, ACID_KEY[acid.key % 12u], n); return "KEY";
    }
}
static void acid_info_screen(void)
{
    static const char *const LINES[13] = {"PRESETS  STYLE", "ALGORITHM  SOUND", "OCT+ NEW  OCT- VARY", "ARP  ANSWER", "GLO  VOICE A / B", "FX  PAGE", "SEQ  KEEP", "REC  MUTE", "LFO  DRUMS", "SCL SCALE  ENV KEY", "SAVE  UNDO", "EDIT  LANGUAGE", "HOME  BACK"};
    int32_t i;
    cv_begin(240, 120, MZ_SPACE);
    mz_hazard(0, 0, 240, 6, 0, MZ_A, MZ_SPACE); cv_text_on(8, 12, &AF_M, "DFD ACID ENGINE", MZ_WHITE, MZ_SPACE); cv_text_on(14 + text_w(&AF_M, "DFD ACID ENGINE"), 12, &AF_M, "2", MZ_A, MZ_SPACE);
    for (i = 0; i < 6; i++) cv_text_on(8, 35 + i * 14, &AF_S, LINES[i], MZ_WHITE, MZ_SPACE);
    cv_blit(0, 0);
    cv_begin(240, 120, MZ_SPACE);
    for (i = 6; i < 13; i++) cv_text_on(8, (i - 6) * 14, &AF_S, LINES[i], MZ_WHITE, MZ_SPACE);
    cv_text_on(8, 101, &AF_S, "POLARIS SOUND LAB, MERIDA", MZ_FOG, MZ_SPACE);
    mz_hazard(0, 115, 240, 5, 0, MZ_A, MZ_SPACE);
    cv_blit(0, 120);
}
static void mz_tag(int32_t x, int32_t y, uint32_t v, uint16_t c, uint16_t t) { const char b[2] = {(char)('A' + v), 0}; cv_rect(x, y, 15, 15, c); cv_text_on(x + (15 - text_w(&AF_S, b)) / 2, y + 1, &AF_S, b, t, c); }
static void mz_front(int32_t ca, int32_t cb)                      /* the SOUND page: the planet, a rock for every note to come */
{
    static int32_t seen[2] = {-1, -1}; const int32_t cur[2] = {ca, cb}, cx = 178, cy = 64; uint32_t v, k; char b[24]; int32_t x, y, w;
    cv_begin(240, 120, MZ_SPACE);
    for (k = 0; k < 34u; k++) { const uint32_t h = mz_hash(k, 3u, 1u); cv_pset((int32_t)(h % 240u), (int32_t)(h >> 9 & 127u) % 118, h >> 20 & 3u ? RGB(70, 76, 80) : RGB(170, 178, 182)); }
    mz_planet(cx, cy, song.playing ? fm1_ms * 3u : fm1_ms);
    for (v = 0; v < 2u; v++) if (cur[v] != seen[v]) {
        seen[v] = cur[v];
        if (cur[v] >= 0 && (mz_l[v].s[cur[v]].flags & MZ_ON) && !(acid.mute >> v & 1u)) {
            mz_spot(v, mz_l[v].s[cur[v]].note, (uint32_t)cur[v], &x, &y); mz_nh = (mz_nh + 1u) % 6u;
            mz_hit[mz_nh].x = (uint8_t)(cx + x); mz_hit[mz_nh].y = (uint8_t)(cy + y); mz_hit[mz_nh].v = (uint8_t)v; mz_hit[mz_nh].acc = mz_l[v].s[cur[v]].flags & MZ_ACC; mz_hit[mz_nh].ms = fm1_ms | 1u;
        }
    }
    for (k = 0; k < 6u; k++) {                                    /* the hits: a flash, a ring, sparks that fall, embers */
        const uint32_t a = fm1_ms - (mz_hit[k].ms & ~1u), big = mz_hit[k].acc; const uint16_t c = mz_hit[k].v ? MZ_B2 : MZ_A; const int32_t hx = mz_hit[k].x, hy = mz_hit[k].y;
        if (!mz_hit[k].ms || a > 900u) { mz_hit[k].ms = 0; continue; }
        mz_glow(hx, hy, big ? 30 : 21, (int32_t)((900u - a) * (900u - a) / 900u * 270u / 900u), mz_hit[k].v ? RGB(40, 130, 215) : c);
        if (a < 130u) mz_glow(hx, hy, big ? 13 : 8, 380, MZ_WHITE);
        if (a < 480u) { const int32_t r = 5 + (int32_t)a / (big ? 11 : 16), n = r * 7; for (x = 0; x < n; x++) { const int32_t px = hx + r * AN_C(x * 256 / n) / 16384, py = hy + r * AN_S(x * 256 / n) / 16384; cv_pset(px, py, a < 240u ? MZ_WHITE : c); if (big) cv_pset(px + 1, py, c); } }
        if (a < 760u) for (x = 0; x < (big ? 14 : 9); x++) { const uint32_t h = mz_hash((uint32_t)x, mz_hit[k].ms, 2u); const int32_t q = (int32_t)(h >> 8 & 255u), d = (int32_t)(a * (26u + (h & 31u)) / 700u), z = a < 380u ? 3 : 2; cv_rect(hx + d * AN_C(q) / 16384, hy + d * AN_S(q) / 16384 + (int32_t)(a * a / 26000u), z, z, a < 220u ? MZ_WHITE : c); }
    }
    if (song.playing) for (v = 0; v < 2u; v++) {
        const uint32_t pd = step_samples(&trk[v], div_samples(2), trk[v].seq_idx); const int32_t fr = (int32_t)clamp((int32_t)((trk[v].seq_pos >> 4) * 256u / (pd >> 4 ? pd >> 4 : 1u)), 0, 255);
        if (acid.mute >> v & 1u) continue;
        for (k = 1; k < 5u; k++) {
            const uint32_t i = ((uint32_t)cur[v] + k) % mz_l[v].len; const mz_step_t *s = &mz_l[v].s[i]; const int32_t d = (int32_t)k * 256 - fr; uint32_t h; int32_t rx, ry, dx, r;
            if (!(s->flags & MZ_ON)) continue;
            mz_spot(v, s->note, i, &x, &y); h = mz_hash(i, v, 21u); dx = (v ? 1 : -1) * (14 + (int32_t)(h & 7u)); r = s->flags & MZ_ACC ? 4 : 3;
            rx = cx + x + dx * d / 256; ry = cy + y - (8 + (int32_t)(h >> 4 & 7u)) * d / 256;
            cv_line_t(rx, ry, rx + dx * 2 / 3, ry - 6, v ? RGB(50, 78, 92) : RGB(130, 34, 4), 2);
            { int32_t j; for (j = -r; j <= r; j++) { int32_t e = 0; while ((e + 1) * (e + 1) + j * j <= r * r + 1) e++; e -= (int32_t)(h >> (8 + j + r) & 1u) & (j != 0); cv_rect(rx - e, ry + j, 2 * e + 1, 1, RGB(92, 96, 98)); cv_rect(rx + (j > 0), ry + j, e + 1 - (j > 0), 1, j < 1 ? RGB(214, 218, 218) : RGB(150, 154, 156)); } }
        }
    }
    cv_text_on(8, 5, &AF_M, MZ_STY[acid.sty].name, MZ_WHITE, MZ_SPACE);
    for (v = 0; v < 2u; v++) { const int32_t yy = 29 + (int32_t)v * 20, on = v == acid.v; if (on) mz_tag(8, yy, v, v ? MZ_B2 : MZ_A, v ? MZ_INK : MZ_WHITE); else mz_tag(8, yy, v, MZ_SPACE, v ? MZ_B2 : MZ_A); cv_text_on(28, yy + 1, &AF_S, MZ_SND[acid.snd[v]].name, acid.mute >> v & 1u ? MZ_DIM : on ? MZ_WHITE : MZ_FOG, MZ_SPACE); }
    str_cpy(b, ACID_KEY[acid.key], 4); str_cpy(b + str_len(b), " ", 2); w = 8 + text_w(&AF_S, b); cv_text_on(8, 71, &AF_S, ACID_KEY[acid.key], MZ_FOG, MZ_SPACE); cv_text_on(w, 71, &AF_S, MZ_SCL_NAME[acid.scl & 7u], MZ_FOG, MZ_SPACE);
    fmt_int(b, (uint32_t)song.g[G_BPM]); cv_text_on(8, 87, &AF_L, b, MZ_WHITE, MZ_SPACE); w = 14 + text_w(&AF_L, b);
    if (song.playing) mz_hazard(w, 99, 34, 14, (int32_t)(fm1_ms / 40u % 12u), MZ_A, MZ_SPACE); else cv_text_on(w, 101, &AF_S, "BPM", MZ_FOG, MZ_SPACE);
    cv_blit(0, 20);
}
static void mz_songview(void)
{
    uint32_t p; char b[4] = {0, 0, 0, 0};
    cv_begin(240, 120, MZ_BG);
    for (p = 0; p < 4u; p++) {
        const int32_t x = 8 + (int32_t)p * 57, on = p == acid.pc, wait = p == acid.pn, in = acid.chain && p <= acid.chain; const uint16_t c = on ? MZ_INK : MZ_WELL;
        cv_rect(x, 8, 53, 46, c); b[0] = (char)('A' + p); cv_text_on(x + (53 - text_w(&AF_L, b)) / 2, 14, &AF_L, b, on ? MZ_WHITE : acid.used >> p & 1u ? MZ_INK : MZ_BEAT, c);
        if (wait) mz_hazard(x, 48, 53, 6, 0, MZ_A, MZ_INK); else if (in) cv_rect(x, 50, 53, 4, MZ_A);
    }
    cv_text_on(8, 66, &AF_S, "OCT-  COPY TO THE NEXT", MZ_INK, MZ_BG);
    cv_text_on(8, 82, &AF_S, "OCT+  NEW IDEA HERE", MZ_INK, MZ_BG);
    if (acid.chain && song.playing) { const int32_t n = 1 << acid.bars; int32_t i; for (i = 0; i < n; i++) cv_rect(8 + i * 224 / n, 104, 224 / n - 3, 7, i <= acid.bar ? MZ_A : MZ_WELL); }
    cv_blit(0, 20);
}
static void acid_draw(void)
{
    const int32_t ca = song.playing ? (int32_t)(trk[0].seq_idx % mz_l[0].len) : -1, cb = song.playing ? (int32_t)(trk[1].seq_idx % mz_l[1].len) : -1;
    const uint32_t hot = acid.hot_ms && fm1_ms - (acid.hot_ms & ~1u) < MZ_HOT; const uint16_t c = mz_col(acid.v); uint32_t sig = 7, s, v; char b[24]; static uint32_t shown;
#define MZS(x) sig = sig * 31u + (uint32_t)(x)
    if (!scr_frame()) return;
    if (!mz_l[0].len || !mz_l[1].len) return;
    MZS(acid.sty); MZS(acid.snd[0]); MZS(acid.snd[1]); MZS(acid.scl); MZS(acid.key); MZS(acid.keep); MZS(acid.v); MZS(acid.page); MZS(acid.info); MZS(acid.drums); MZS(acid.mute); MZS(song.g[G_BPM]); MZS(song.g[G_SWING]); MZS(lang_es); MZS(hot); MZS(acid.hot_what); MZS(song.playing);
    MZS(acid.cs); MZS(acid.pc); MZS(acid.pn); MZS(acid.chain); MZS(acid.bars); MZS(acid.used); MZS(acid.undo);
    for (v = 0; v < 2u; v++) for (s = 0; s < mz_l[v].len; s++) MZS(mz_l[v].s[s].note * 16u + mz_l[v].s[s].flags);
    for (s = 0; s < 8u; s++) MZS(trk[acid.v].p[P_E0 + s]);
    MZS(trk[acid.v].p[P_M4AMT]); MZS(trk[acid.v].p[P_DLY]); MZS(trk[acid.v].p[P_REV]); MZS(trk[acid.v].p[P_LEVEL]);
    if (acid.page) { MZS(ca); MZS(cb); MZS(acid.bar); }
#undef MZS
    mz_ink();
    if (sig == acid.sig && !ui.force) {                           /* only the planet moves: about 16 pictures a second, 8 at rest */
        if (!acid.info && !acid.page && fm1_ms - shown >= (song.playing ? 60u : 120u)) { shown = fm1_ms; mz_front(ca, cb); scr_shown(); }
        return;
    }
    acid.sig = sig; ui.force = 0; shown = fm1_ms;
    if (acid.info) { acid_info_screen(); scr_shown(); return; }
    cv_begin(240, 20, MZ_SPACE);
    for (s = 0; s < MZ_NPG; s++) { const int32_t x = (int32_t)s * 48; const uint16_t g = s == acid.page ? MZ_A : MZ_SPACE; cv_rect(x, 0, 48, 20, g); cv_text_on(x + (48 - text_w(&AF_S, MZ_PAGE[s])) / 2, 4, &AF_S, MZ_PAGE[s], s == acid.page ? MZ_WHITE : MZ_FOG, g); }
    cv_blit(0, 0);
    if (!acid.page) mz_front(ca, cb);
    else if (acid.page == 4u) mz_songview();
    else if (acid.page == 3u) { cv_begin(240, 120, MZ_BG); mz_roll(acid.v, 10, 100, acid.v ? cb : ca, acid.cs); cv_blit(0, 20); }
    else {
        cv_begin(240, 120, MZ_BG);
        for (v = 0; v < 2u; v++) { const int32_t y = (int32_t)v * 59; cv_text_on(8, y + 3, &AF_S, v ? "VOICE B" : "VOICE A", v == acid.v ? mz_col(v) : MZ_DIM, MZ_BG); if (acid.keep >> v & 1u) cv_text_on(70, y + 3, &AF_S, "KEEP", MZ_INK, MZ_BG); if (acid.mute >> v & 1u) cv_text_on(110, y + 3, &AF_S, "MUTE", MZ_INK, MZ_BG);
            { const char *t = v ? ACID_GRV[acid.drums % ACID_NGRV] : MZ_STY[acid.sty].name; if (!v || acid.drums) cv_text_on(232 - text_w(&AF_S, t), y + 3, &AF_S, t, MZ_DIM, MZ_BG); }
            mz_roll(v, y + 17, 41, v ? cb : ca, -1); }
        cv_blit(0, 20);
    }
    cv_begin(240, 100, MZ_BG);
    cv_rect(0, 0, 240, 2, MZ_INK); mz_tag(8, 9, acid.v, c, MZ_WHITE); cv_text_on(29, 10, &AF_S, MZ_SND[acid.snd[acid.v]].name, MZ_INK, MZ_BG);
    { int32_t x = 232; if (acid.mute >> acid.v & 1u) { x -= text_w(&AF_S, "MUTE"); cv_text_on(x, 10, &AF_S, "MUTE", MZ_A, MZ_BG); x -= 8; } if (acid.keep >> acid.v & 1u) { x -= text_w(&AF_S, "KEEP"); cv_text_on(x, 10, &AF_S, "KEEP", MZ_INK, MZ_BG); x -= 8; }
      if (x == 232) { fmt_int(b, (uint32_t)song.g[G_BPM]); cv_text_on(x - text_w(&AF_S, b), 10, &AF_S, b, MZ_INK, MZ_BG); } }
    b[0] = 0;
    if (hot) { const char *l = mz_hot_text(b, sizeof b); cv_text_on(8, 34, &AF_S, l, MZ_DIM, MZ_BG); cv_text_on(8, 50, &AF_L, b, MZ_INK, MZ_BG); if (acid.hot_what < 12u) { int32_t f; char t[24]; acid_val(t, acid.hot_what / 4u, acid.hot_what & 3u, &f); cv_rect(8, 88, 224, 6, MZ_WELL); cv_rect(8, 88, 224 * f / 256, 6, c); } }
    else for (s = 0; s < 4u; s++) {
        const int32_t x = 8 + (int32_t)s * 57; int32_t f = 0;
        cv_text_on(x, 36, &AF_S, MZ_KN[acid.page][s], MZ_DIM, MZ_BG); acid_val(b, acid.page, s, &f); cv_text_on(x, 51, text_w(&AF_M, b) > 54 ? &AF_S : &AF_M, b, MZ_INK, MZ_BG);
        cv_rect(x, 77, 51, 6, MZ_WELL); cv_rect(x, 77, 51 * f / 256, 6, c); cv_rect(clamp(x + 51 * f / 256 - 2, x, x + 48), 74, 3, 12, MZ_INK);
    }
    cv_blit(0, 140);
    scr_shown();
}
static void acid_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, nd[FM1_NCOL] = {0}; uint32_t c, k; static uint8_t ready;
    if (fm1_led_anim_on()) return;
    if (!ready) { led_pos_init(); ready = 1; }
    led_put(nl, panel.btn[B_FX], acid.page != 0u); led_put(nl, panel.btn[B_SAVE], acid.undo); led_put(nl, panel.btn[B_GLO], acid.v != 0u); led_put(nl, panel.btn[B_SEQ], acid.keep >> acid.v & 1u);
    led_put(nl, panel.btn[B_REC], acid.mute >> acid.v & 1u); led_put(nl, panel.btn[B_LFO], acid.drums != 0u); led_put(nl, panel.btn[B_HOME], acid.info);
    for (k = 0; k < NB; k++) led_put(nd, panel.btn[k], 1);
    if (song.playing) { led_clear(nd, panel.btn[B_PLAY]); nl[LED_PLAY_GREEN >> 3] |= (uint8_t)(1u << (LED_PLAY_GREEN & 7u)); }
    for (c = 0; c < FM1_NCOL; c++) { fm1_led_dim[c] = nd[c]; fm1_led_breath[c] = 0; fm1_led_mid[c] = 0; fm1_led[c] = nl[c]; }
}
