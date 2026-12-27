/* SPDX-License-Identifier: GPL-3.0-only : the voice through the firmware's audio path: every sound sounds, never clips, ends */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include "mizar_tables.h"
int main(int argc, char **argv)
{
    static int16_t b[FS * 3]; const uint32_t NB = FS * 2u / CTL; uint32_t i, k, f, bad = 0; (void)argc; (void)argv;
    for (i = 0; i < MZ_NSND; i++) {
        const mz_sound_t *d = &MZ_SND[i]; track_t *t = &trk[0]; double s = 0; int32_t pk = 0, tail = 0;
        host_tracks_init(); song.g[G_BPM] = 120; for (k = 1; k < NTRK; k++) trk[k].p[P_LEVEL] = 0;
        host_preset(t, ENGI_DFDACID, 0); for (k = 0; k < 8u; k++) t->p[P_E0 + k] = d->e[k];
        t->p[P_DETUNE] = d->width; t->p[P_ED_FX] = d->noise; t->p[P_ATK] = d->atk; t->p[P_DEC] = d->dec; t->p[P_SUS] = d->sus; t->p[P_REL] = d->rel; t->p[P_DIST] = t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0; t->p[P_LEVEL] = d->lvl; t->p[P_VOICE] = V_LEGATO; t->p[P_GLIDE] = d->glide; t->p[P_M4AMT] = 0; t->p[P_LD_AMP] = 0;
        for (f = 0; f < NB; f++) { int32_t o[2 * CTL]; const uint32_t st = FS / 4u / CTL; const uint32_t n = i >= 10 && i < 21 ? 60 : 40;
            if (f < NB * 3 / 4) { if (f % st == 1) trk_note_on(t, n, f / st % 4 == 3 ? 127 : 100); if (f % st == st * 6 / 10) trk_note_off(t, n); }
            else if (f == NB * 3 / 4) trk_note_off(t, n);
            mix_block(o, CTL); for (k = 0; k < CTL; k++) b[f * CTL + k] = (int16_t)clamp(o[2 * k], -32768, 32767); }
        for (k = 0; k < NB * CTL; k++) { int32_t a = abs(b[k]); if (a > pk) pk = a; if (k < NB * CTL * 3 / 4) s += (double)b[k] * b[k]; else if (k > NB * CTL * 31 / 32 && a > tail) tail = a; }
        s = 20 * log10(sqrt(s / (NB * CTL * 3 / 4)) / 32768); printf("%-13s rms %6.1f dB peak %5d tail %d lvl %d\n", d->name, s, pk, tail, d->lvl);
        if (pk < 1500 || pk > 32000 || (tail > 700 && d->rel < 80)) { bad++; puts("   FAIL"); }
    }
    printf("mizar voice: %u sounds, %u bad\n", (unsigned)MZ_NSND, (unsigned)bad); return bad != 0;
}
