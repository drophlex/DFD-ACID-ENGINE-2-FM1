/* SPDX-License-Identifier: GPL-3.0-only : MIZAR's controls on the real UI sources */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static void mfr(void) { fm1_ms += 16u; acid_input(); andro_poll(); acid_draw(); acid_leds(); }
static void mtap(uint32_t l) { host_pressed |= 1u << panel.btn[l]; mfr(); }
static void mturn(uint32_t r, int32_t s) { host_enc[panel.enc[r]] += s * panel.dir[r]; mfr(); host_ticks += 200000u; }
static int notes(uint32_t v) { int n = 0; uint32_t i; for (i = 0; i < mz_l[v].len; i++) n += trk[v].step[i].time == ST_NOTE; return n; }
int main(void)
{
    int bad = 0; uint32_t i, k, ok; mz_line_t a, b; int16_t w;
    setvbuf(stdout, NULL, _IONBF, 0); panel = PANEL_DEFAULT; panel_init(); memset(&mz_l, 0, sizeof mz_l); mfr();
    bad += check("power-on: House, both voices play, drums on", acid.booted && notes(0) && notes(1) && trk[2].p[P_LEVEL] > 0 && trk[3].p[P_LEVEL] == 0);
    for (i = 0, ok = 1; i < MZ_NSTY; i++) { mturn(EN_PRESET, 1); ok &= song.g[G_BPM] == MZ_STY[acid.sty].bpm && notes(0) && notes(1) && trk[1].p[P_SLEN] == MZ_STY[acid.sty].len2 && acid.snd[0] == MZ_STY[acid.sty].snd1; }
    bad += check("PRESETS: ten styles, each its tempo, sounds and line lengths", (int)ok && acid.sty == 0);
    a = mz_l[0]; b = mz_l[1]; mtap(B_OCTUP); bad += check("OCT+: a new pair of lines", memcmp(&a, &mz_l[0], sizeof a) && memcmp(&b, &mz_l[1], sizeof b));
    mtap(B_SEQ); a = mz_l[0]; b = mz_l[1]; mtap(B_OCTUP); bad += check("SEQ KEEP: voice A stays, B changes", !memcmp(&a, &mz_l[0], sizeof a) && memcmp(&b, &mz_l[1], sizeof b));
    mturn(EN_PRESET, 2); bad += check("  .. and through a new style", !memcmp(&a, &mz_l[0], sizeof a)); mturn(EN_PRESET, -2);
    b = mz_l[1]; mtap(B_ARP); for (i = 0, ok = 1; i < mz_l[0].len; i++) ok &= !((mz_l[0].s[i].flags & (MZ_ON | MZ_TIE)) && (mz_l[1].s[i].flags & MZ_ON)); bad += check("ARP: B answers only where A is silent", (int)ok && memcmp(&b, &mz_l[1], sizeof b)); mtap(B_SEQ);
    mtap(B_GLO); w = trk[1].p[P_E1]; mturn(EN_K1, 2); bad += check("GLO: voice B; K1 moves its CUT", acid.v == 1 && trk[1].p[P_E1] == w + 4); w = acid.snd[1]; mturn(EN_ALGO, 1); bad += check("ALGORITHM: B's next sound", acid.snd[1] == w + 1 && song.sel == 1);
    mtap(B_FX); w = trk[1].p[P_E0]; mturn(EN_K1, 60); bad += check("FX: TONE, K1 WAVE", trk[1].p[P_E0] == 127 || trk[1].p[P_E0] > w); mtap(B_FX); mturn(EN_K1, 40); bad += check("FX: SPACE, K1 PUMP", trk[1].p[P_M4AMT] > 0 && trk[1].p[P_M4DST] == 4); mtap(B_FX);
    mtap(B_REC); bad += check("REC: mute", trk[1].p[P_LEVEL] == 0); mtap(B_REC); bad += check("  .. and back", trk[1].p[P_LEVEL] > 0);
    for (i = 0, ok = 1; i < 8u; i++) { uint32_t v; mtap(B_SCL); for (v = 0; v < 2u; v++) for (k = 0; k < mz_l[v].len; k++) if (mz_l[v].s[k].flags & MZ_ON) { uint32_t q, pc = (mz_l[v].s[k].note + 120u - acid.key) % 12u; for (q = 0; q < MZ_SCALE[acid.scl][0] && MZ_SCALE[acid.scl][1 + q] != pc; q++) ; ok &= q < MZ_SCALE[acid.scl][0]; } }
    bad += check("SCL: eight scales, every note inside", (int)ok);
    w = mz_l[0].s[0].note; mtap(B_ENV); bad += check("ENV: the key", mz_l[0].s[0].note == w + 1 || mz_l[0].s[0].note != w); for (i = 0; i < 6u; i++) mtap(B_LFO); bad += check("LFO: the drums, six states", acid.drums < ACID_NGRV);
    for (i = 0, ok = 1; i < 150u; i++) { uint8_t s[12]; acid.drums = i % ACID_NGRV; acid.key = i % 12u; acid.scl = i % 8u; acid.seed[0] = i * 7 % 128; acid.seed[1] = i * 11 % 128; acid_style(i % MZ_NSTY, 1); acid_sound(0, i % MZ_NSND); acid.keep = i & 3u; acid.mute = i >> 2 & 3u; mz_level(0); mz_level(1); acid_keep(); a = mz_l[0]; b = mz_l[1]; s[0] = acid.sty; s[1] = acid.snd[0]; s[2] = acid.snd[1]; s[3] = acid.scl; s[4] = acid.key; s[5] = acid.seed[0]; s[6] = acid.seed[1]; s[7] = acid.keep; s[8] = acid.mute; s[9] = acid.drums;
        memset(&acid, 0, sizeof acid); memset(mz_l, 0, sizeof mz_l); ok &= acid_recover() && s[0] == acid.sty && s[1] == acid.snd[0] && s[2] == acid.snd[1] && s[3] == acid.scl && s[4] == acid.key && s[5] == acid.seed[0] && s[6] == acid.seed[1] && s[7] == acid.keep && s[8] == acid.mute && s[9] == acid.drums;
        for (k = 0; k < a.len; k++) ok &= (a.s[k].flags & (MZ_ON | MZ_TIE)) == (mz_l[0].s[k].flags & (MZ_ON | MZ_TIE)) && (!(a.s[k].flags & MZ_ON) || (a.s[k].note == mz_l[0].s[k].note && a.s[k].flags == mz_l[0].s[k].flags)); }
    bad += check("power off and on: 150 states come back, lines and settings", (int)ok);
    acid.booted = 1; song.playing = 0; acid.page = 0; acid.v = 0; acid.keep = 0; acid_style(2, 1);
    for (i = 0; i < 3u; i++) mtap(B_FX); bad += check("FX: the STEP page", acid.page == 3u);
    mturn(EN_K1, 3); bad += check("STEP K1: the cursor", acid.cs == 3u);
    for (i = 0; i < 6u && mz_kind(&mz_l[0].s[3]) != 0u; i++) mturn(EN_K3, 1);
    bad += check("STEP K3: OFF takes the note away", trk[0].step[3].time != ST_NOTE); mturn(EN_K3, 1); bad += check("  .. and back", trk[0].step[3].time == ST_NOTE); mturn(EN_K3, 1); bad += check("  .. ACCENT", trk[0].step[3].vel == 127);
    w = mz_l[0].s[3].note; mturn(EN_K2, 1); bad += check("STEP K2: the next note of the scale", mz_l[0].s[3].note > w && mz_in(mz_l[0].s[3].note)); mturn(EN_K4, -1); bad += check("STEP K4: 15 steps", trk[0].p[P_SLEN] == 15); mturn(EN_K4, 1);
    a = mz_l[0]; b = mz_l[1]; fm1_ms += 3000u; mtap(B_OCTUP); ok = memcmp(&a, &mz_l[0], sizeof a) != 0; mtap(B_SAVE); bad += check("SAVE: undo", (int)ok && !memcmp(&a, &mz_l[0], sizeof a) && !memcmp(&b, &mz_l[1], sizeof b));
    mtap(B_FX); mtap(B_OCTDN); bad += check("SONG OCT-: copied to B", acid.page == 4u && acid.pc == 1u && acid.used == 3u && !memcmp(&a, &mz_l[0], sizeof a));
    mtap(B_OCTUP); { mz_line_t b1 = mz_l[0]; mturn(EN_K1, -1); mfr(); ok = acid.pc == 0u; for (i = 0; i < a.len; i++) ok &= a.s[i].flags == mz_l[0].s[i].flags && (!(a.s[i].flags & MZ_ON) || a.s[i].note == mz_l[0].s[i].note); bad += check("SONG K1: A as it was", (int)ok);
      mturn(EN_K1, 1); mfr(); ok = acid.pc == 1u; for (i = 0; i < b1.len; i++) ok &= b1.s[i].flags == mz_l[0].s[i].flags && (!(b1.s[i].flags & MZ_ON) || b1.s[i].note == mz_l[0].s[i].note); bad += check("  .. B as it was", (int)ok);
      for (i = 2; i < 4u; i++) { mturn(EN_K1, 1); mfr(); } bad += check("  .. C and D start with ideas of their own", acid.pc == 3u && acid.used == 15u && notes(0) && notes(1));
      acid_keep(); { const uint8_t u = acid.used, pc = acid.pc; memset(&acid, 0, sizeof acid); memset(mz_l, 0, sizeof mz_l); ok = acid_recover() && acid.used == u && acid.pc == pc; acid.booted = 1; } bad += check("power off and on: the four patterns are there", (int)ok);
      mz_go(1); ok = 1; for (i = 0; i < b1.len; i++) ok &= b1.s[i].flags == mz_l[0].s[i].flags && (!(b1.s[i].flags & MZ_ON) || b1.s[i].note == mz_l[0].s[i].note); bad += check("  .. B still as it was", (int)ok); }
    acid.chain = 3; acid.bars = 0; mz_go(0); song.playing = 1; acid.bar = 0; { uint32_t seq = 0, n = 0, t = 0; trk[0].seq_idx = trk[1].seq_idx = 0; for (i = 0; i < 16u * 5u * 4u; i++) { if ((i & 3u) == 3u) { trk[0].seq_idx = (uint16_t)((trk[0].seq_idx + 1u) % mz_l[0].len); trk[1].seq_idx = (uint16_t)((trk[1].seq_idx + 1u) % mz_l[1].len); } k = acid.pc; mfr(); if (acid.pc != k) { seq = seq * 10u + acid.pc; n++; t = i; } } bad += check("SONG: A B C D, a bar each, in a row", n >= 4u && seq / (n > 4u ? 10u : 1u) == 1230u); if (n < 4u || seq / (n > 4u ? 10u : 1u) != 1230u) printf("seq %u n %u\n", seq, n); }
    song.playing = 0; acid.chain = 0; mtap(B_PLAY); bad += check("PLAY", transport_req == 1u); transport_req = 0; mtap(B_EDIT); bad += check("EDIT: Spanish", lang_es == 1u); mtap(B_EDIT);
    song.playing = 1; for (i = 0; i < 400u; i++) { acid.page = i % 5u; acid.info = i % 9u == 8u; lang_es = i >> 1 & 1u; trk[0].seq_idx = trk[1].seq_idx = i % 64u; acid.v = i & 1u; acid.hot_ms = i % 3u ? fm1_ms | 1u : 0; acid.hot_what = i % 33u; if (acid.hot_what > 11u && acid.hot_what < 20u) acid.hot_what = 20u; if (i % 5u == 0) acid_style(i / 5u, 1); acid.sig = ~0u; ui.force = 1; fm1_ms += 20; acid_draw(); }
    bad += check("the screen in 400 states", 1); printf("%s\n", bad ? "UI TEST FAILED" : "ui test passed"); return bad != 0;
}
