/* SPDX-License-Identifier: GPL-3.0-only
 * MIZAR: one of its two voices (engine/mizar.h) in Felucca's integer terms (Dark Funk Durcal design, Polaris Sound Lab, Merida).
 *   WAVE  saw .. pulse, mixed          SUB   a square an octave down        WIDTH (the track's DTUNE) the pulse's width
 *   CUT RES  24 dB low-pass: two trapezoidal SVFs, the first resonant, up to the edge of ringing (the note plays it then)
 *   ENV DEC  the filter's envelope, started again by every note that is not slid into
 *   ACC   an accent (velocity >= 120): a harder, brighter note       DRIVE  soft saturation before the filter
 * P_ED_FX, which Felucca keeps but does not use, holds the noise (0..63; below 0: only noise, no oscillators).
 * State: s[0] s[1] s[4] s[5] the filters, s[2] the envelope (Q15), s[3] the noise, s[7] the sub's flip-flop; ph[0] the oscillator. */
static void dfdv_note_on(track_t *t, voice_t *v)
{
    v->s[2] = 32767;
    if (!v->s[3]) v->s[3] = 0x1234567;
    if (t->p[P_E2] >= 112) v->s[0] += 9000;                      /* a tap that sets the ringing filter off */
}
static uint32_t dfdv_dec(int32_t d)                              /* DEC 0..127: 12 ms .. 2.5 s (tau), as a Q16 step a sample */
{
    int32_t ms16 = 12 * 16, k;
    for (k = 0; k < d; k++) ms16 += (ms16 * 43 + 512) >> 10;      /* x 1.0429 a step: 2.5 s at 127 */
    return 65536u * 16u / ((uint32_t)ms16 * (FS / 1000u) + 1u) * 1u + (65536u * 16u % ((uint32_t)ms16 * (FS / 1000u) + 1u) ? 1u : 0u);
}
static void dfdv_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const int32_t acc = v->vel >= 120u, wave = p[P_E0], res = p[P_E2], drive = 32768 + p[P_E6] * 900, sub = p[P_E7], nz = p[P_ED_FX];
    const int32_t osc = nz >= 0, noise = nz >= 0 ? nz : -1 - nz, mk = 32768 - p[P_E6] * 110;
    int32_t env = v->s[2], ic1 = v->s[0], ic2 = v->s[1], jc1 = v->s[4], jc2 = v->s[5], ff = v->s[7], cut;
    uint32_t ph = v->ph[0], rnd = (uint32_t)v->s[3], i;
    const uint32_t inc = m->inc, pw = 0x80000000u + (uint32_t)p[P_DETUNE] * 14600000u, ek = dfdv_dec(p[P_E4]);
    tsvf_t f1, f2;
    /* the filter: 14 steps of CUT are an octave; the envelope opens it up to 7, an accent up to 2.5 more, the keyboard 0.4 (1 when it rings) */
    cut = (p[P_E1] << 8) + (int32_t)(((int64_t)env * (p[P_E3] * 197 + (acc ? p[P_E5] * 42 : 0))) >> 15) + (acc ? p[P_E5] * 28 : 0) + (m->pitch16 - 768) * (res >= 112 ? 19 : 7) + m->cutoff;
    tsvf_coef_k(&f1, cut, res < 100 ? 8192 - res * 66 : 1592 - (res - 100) * 57);
    tsvf_coef(&f2, cut + 512, 0);
    for (i = 0; i < n; i++) {
        int32_t s = 0, y;
        if (osc) {
            s = (osc_saw(ph, inc) * (127 - wave) + osc_pulse(ph, inc, pw) * wave) >> 7;
            s += (ff ? sub : -sub) * 170;
        }
        if (ph + inc < ph) ff = !ff;
        ph += inc;
        if (noise) { rnd = rnd * 1664525u + 1013904223u; s += ((int32_t)rnd >> 17) * noise >> 5; }
        s = clamp(s, -60000, 60000) >> 1;
        if (p[P_E6]) s = (softclip((s * (drive >> 8)) >> 7) >> 7) * (mk >> 8);
        y = tsvf_lp(&f1, s >> 1, &ic1, &ic2);
        { int32_t a = y < 0 ? -y : y; if (a > 14000) { a = 14000 + (softclip(a - 14000) >> 1); y = y < 0 ? -a : a; } }
        y = tsvf_lp(&f2, y, &jc1, &jc2);
        out[i] += voice_amp(clamp(y * 2, -32767, 32767), m, i) * 2;
        env -= (int32_t)(((uint32_t)env * ek) >> 16) + (env > 0);
        if (env < 0) env = 0;
    }
    v->ph[0] = ph; v->s[0] = ic1; v->s[1] = ic2; v->s[2] = env; v->s[3] = (int32_t)rnd; v->s[4] = jc1; v->s[5] = jc2; v->s[7] = ff;
}
static const preset_t DFDV_PRESETS[] = {
    {"MIZAR", {0, 44, 34, 58, 58, 64, 16, 57}, {0, 70, 60, 20}, 0, 1, FX(0, 0, 0, 0), PAT(0)},
};
static const engine_t ENG_DFDACID = {                            /* (the symbol Felucca's tables know) */
    .name = "MIZAR",
    .page_title = {"VOICE", "TONE"},
    .edit = {
        {"WAVE", F_PCT, 0, 127, 0, 0, 0}, {"CUT", F_CUTOFF, 0, 127, 44, 0, 0}, {"RES", F_PCT, 0, 127, 34, 0, 0}, {"ENV", F_PCT, 0, 127, 58, 0, 0},
        {"DEC", F_PCT, 0, 127, 58, 0, 0}, {"ACC", F_PCT, 0, 127, 64, 0, 0}, {"DRIVE", F_PCT, 0, 127, 16, 0, 0}, {"SUB", F_PCT, 0, 127, 57, 0, 0},
    },
    .presets = DFDV_PRESETS, .npresets = NELEM(DFDV_PRESETS), .note_on = dfdv_note_on, .render = dfdv_render,
    .knob = {P_E1, P_E2, P_E3, P_E4}, .poly = 1, .keep = 0xFBu, .mem = 0,
};
