// SPDX-License-Identifier: GPL-3.0-only : the FM-1's lines are the web's, note for note
#include "../../../../engine/lab.h"
#include <cstdio>
#include "../firmware/src/mizar_tables.h"
#include "../firmware/src/mizar_gen.h"
int main() { long n = 0, bad = 0; static mizar::Line A, B, C; static mz_line_t a, b, c; auto same = [&](mizar::Line& X, mz_line_t& x) { n++; bool ok = X.len == x.len; for (int i = 0; i < 64; i++) ok &= X.s[i].note == x.s[i].note && X.s[i].flags == x.s[i].flags && X.s[i].gate == x.s[i].gate && X.s[i].vel == x.s[i].vel; bad += !ok; };
  for (unsigned st = 0; st < MZ_NSTY; st++) for (unsigned sc = 0; sc < 8; sc++) for (int key = 0; key < 12; key++) for (unsigned seed = 0; seed < 128; seed++) {
    mizar::makeLine(A, 0, st, key, sc, seed); mz_make(&a, 0, st, key, sc, seed); same(A, a); mizar::makeLine(B, 1, st, key, sc, seed); mz_make(&b, 1, st, key, sc, seed); same(B, b);
    mizar::answer(A, C, 1, key, sc, seed); mz_answer(&a, &c, 1, key, sc, seed); same(C, c); mizar::vary(A, key, sc, seed, 3); mz_vary(&a, seed, 3); same(A, a); }
  printf("mizar generator: %ld lines compared with the web's, %ld differ %s\n", n, bad, bad ? "FAIL" : "ok"); return bad != 0; }
