/* SPDX-License-Identifier: GPL-3.0-only
 * MIZAR: the line generator of engine/lab.h (makeLine, answer, vary) in C: the same style, key, scale and seed give the
 * same notes as the web and the plug-in (tests/mizar_gen_test.cpp compares them). Integer maths, no state. */
#pragma once
#define MZ_ON 1u
#define MZ_ACC 2u
#define MZ_SLIDE 4u                       /* glide into this note from the one before */
#define MZ_TIE 8u
typedef struct { uint8_t note, flags, gate, vel; } mz_step_t;
typedef struct { uint8_t len; mz_step_t s[64]; } mz_line_t;
static uint32_t mz_next(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static uint32_t mz_hash(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; return h; }
static int32_t mz_cl(int32_t x, int32_t a, int32_t b) { return x < a ? a : x > b ? b : x; }
static int32_t mz_degree(uint32_t sc, int32_t d) { const uint8_t *s = MZ_SCALE[sc & 7u]; const int32_t n = s[0]; int32_t o = 0; while (d < 0) { d += n; o--; } while (d >= n) { d -= n; o++; } return o * 12 + s[1 + d]; }
static int32_t mz_root(uint32_t vi, int32_t key) { return (vi ? 48 : 36) + key - (key > 7 ? 12 : 0); }
static mz_step_t mz_mk(int32_t n, uint32_t f, int32_t g, uint32_t v) { mz_step_t s; s.note = (uint8_t)mz_cl(n, 12, 108); s.flags = (uint8_t)f; s.gate = (uint8_t)mz_cl(g, 5, 100); s.vel = (uint8_t)v; return s; }
static void mz_clean(mz_line_t *L) { uint32_t i; for (i = 0; i < 64u; i++) L->s[i] = mz_mk(48, 0, 60, 100); }
static void mz_make(mz_line_t *L, uint32_t vi, uint32_t sty, int32_t key, uint32_t sc, uint32_t seed)
{
    const mz_style_t *S = &MZ_STY[sty % MZ_NSTY];
    uint32_t r = mz_hash(seed + 1u, sty * 2u + vi, 77u) | 1u, m;
    int32_t i, k, d = 0, cnt = 0, motif[8];
    const int32_t t = sc == 6u || sc == 7u ? 1 : 2, f = sc == 6u ? 3 : 4, s7 = sc == 6u ? 4 : sc == 7u ? 5 : 6, sz = MZ_SCALE[sc & 7u][0], root = mz_root(vi, key);
    const int32_t bass[8] = {0, 0, 0, f, s7 - sz, t, sz, f - sz}, lead[8] = {0, t, f, s7, sz, sz + 1, f + 1, sz + t};
    const int32_t gt = vi ? S->g2 : S->g1;
    for (i = 0; i < 4; i++) mz_next(&r);
    mz_clean(L); L->len = vi ? S->len2 : 16u; m = (vi ? S->m2 : S->m1)[mz_next(&r) & 3u];
    for (i = 0; i < 8; i++) {
        if (!vi) motif[i] = i == 0 ? 0 : (mz_next(&r) % 10u < (S->walk ? 6u - S->walk : 8u) ? 0 : bass[mz_next(&r) & 7u]);
        else if (S->walk >= 2u) { d = i ? d + (int32_t)(mz_next(&r) % 5u) - 2 : lead[mz_next(&r) & 3u]; d = mz_cl(d, -1, sz + 3); motif[i] = d; }
        else motif[i] = lead[mz_next(&r) % (i & 1 ? 8u : 4u)];
    }
    if (!vi && !S->walk) { motif[5] = motif[1]; motif[6] = motif[2]; motif[3] = motif[7] = mz_next(&r) & 1u ? t : 0; }
    for (i = 0; i < (int32_t)L->len; i++) {
        const int turn = i >= (int32_t)L->len - 4; int on = (int)((m >> (15 - (i & 15))) & 1u); int32_t deg, n; uint32_t fl = MZ_ON; int32_t g; uint32_t v;
        if (turn && mz_next(&r) % 100u < 18u) on = !on;
        if (i >= 16 && mz_next(&r) % 100u < 40u) on = 0;
        if (!on) { mz_next(&r); mz_next(&r); mz_next(&r); continue; }
        deg = motif[(vi ? cnt : i) & 7];
        if (turn && mz_next(&r) % 100u < 45u) deg = (vi ? lead : bass)[mz_next(&r) & 7u]; else mz_next(&r);
        n = root + mz_degree(sc, deg);
        if (!vi && mz_next(&r) % 100u < S->oct && i) n += 12;
        if (mz_next(&r) % 100u < S->acc && (i & 3)) fl |= MZ_ACC;
        if (cnt && mz_next(&r) % 100u < S->slide && (L->s[i - 1].flags & (MZ_ON | MZ_TIE))) fl |= MZ_SLIDE;
        g = gt + (int32_t)(mz_next(&r) % 20u) - 10; v = 92u + mz_next(&r) % 20u;
        L->s[i] = mz_mk(n, fl, g, v); cnt++;
        if (gt > 90) for (k = i + 1; k < (int32_t)L->len && k < i + 8 && !((m >> (15 - (k & 15))) & 1u); k++) L->s[k].flags = MZ_TIE;
    }
    if ((!cnt || !vi) && !(L->s[0].flags & MZ_ON) && (vi || S->walk)) L->s[0] = mz_mk(root, MZ_ON, gt, 100);
}
static void mz_answer(const mz_line_t *A, mz_line_t *B, uint32_t vi, int32_t key, uint32_t sc, uint32_t seed)
{
    static const int8_t C[3][4] = {{2, 4, 2, 0}, {4, 2, 0, 2}, {0, 4, 7, 4}};
    uint32_t r = mz_hash(seed + 9u, 4242u, vi) | 1u, contour;
    int32_t i, d, last = 0, n = 0;
    const int32_t root = mz_root(vi, key), sz = MZ_SCALE[sc & 7u][0];
    for (i = 0; i < 4; i++) mz_next(&r);
    mz_clean(B); B->len = A->len; contour = mz_next(&r) % 3u;
    for (i = 0; i < (int32_t)A->len; i++) {
        const mz_step_t *a = &A->s[i]; int edge; int32_t g; uint32_t v;
        if (a->flags & (MZ_ON | MZ_TIE)) {
            if (a->flags & MZ_ON) for (d = -21; d < 40; d++) if ((root + mz_degree(sc, d)) % 12 == a->note % 12) { last = ((d % sz) + sz) % sz; break; }
            continue;
        }
        edge = i && (A->s[i - 1].flags & (MZ_ON | MZ_TIE));
        if (mz_next(&r) % 100u > (edge ? 82u : 42u)) continue;
        d = last + C[contour][n & 3]; if (d > sz + 4) d -= sz;
        g = 50 + (int32_t)(mz_next(&r) % 25u); v = 88u + mz_next(&r) % 20u;
        B->s[i] = mz_mk(root + mz_degree(sc, d), MZ_ON | ((n & 3) == 3 ? MZ_ACC : 0u), g, v); n++;
    }
}
static void mz_vary(mz_line_t *L, uint32_t seed, uint32_t amount)
{
    uint32_t r = mz_hash(seed + 3u, 99u, L->len) | 1u, k;
    for (k = 0; k < 4u; k++) mz_next(&r);
    for (k = 0; k < amount; k++) {
        const uint32_t i = 1u + mz_next(&r) % (L->len > 1u ? L->len - 1u : 1u), j = mz_next(&r) % L->len; mz_step_t *s; mz_step_t o; uint32_t w;
        if (i >= L->len) return;
        s = &L->s[i]; o = L->s[j]; w = mz_next(&r) % 6u;
        if (s->flags & MZ_ON) {
            if (w == 0u && (o.flags & MZ_ON)) s->note = o.note;
            else if (w == 1u) s->flags ^= MZ_ACC;
            else if (w == 2u) { if (L->s[i - 1u].flags & (MZ_ON | MZ_TIE)) s->flags ^= MZ_SLIDE; }
            else if (w == 3u) s->note = (uint8_t)mz_cl(s->note + (mz_next(&r) & 1u ? 12 : -12), 24, 84);
            else if (w == 4u) s->flags = 0;
            else s->gate = (uint8_t)(30u + mz_next(&r) % 60u);
        } else if (w < 4u && (o.flags & MZ_ON)) { *s = o; s->flags &= (uint8_t)~MZ_SLIDE; }
    }
}
