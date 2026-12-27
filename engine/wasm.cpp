// MIZAR · WebAssembly entry (no libc): the page's sound thread, its exports and its generator
#include "lab.h"
extern "C" {
void* memset(void* d, int c, unsigned long n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, unsigned long n) { unsigned char* a = (unsigned char*)d; const unsigned char* b = (const unsigned char*)s; while (n--) *a++ = *b++; return d; }
}
inline void* operator new(unsigned long, void* p) noexcept { return p; }
using namespace mizar; alignas(16) static unsigned char MEM[sizeof(Engine)]; static Engine& E = *(Engine*)MEM; static float L[MAXB], R[MAXB];
#define X extern "C" __attribute__((visibility("default")))
X void init(float sr) { new (MEM) Engine(); E.init(sr); } X void process(int n) { E.process(L, R, n > MAXB ? MAXB : n); } X float* outL() { return L; } X float* outR() { return R; }
X float* params() { return E.p; } X int np() { return NP; } X int nv() { return NV; } X void set(int i, float v) { E.set(i, v); } X void snap() { for (int i = 0; i < NP; i++) E.smooth[i] = E.p[i]; }
X const char* pid(int i) { return pdef(i).id; } X float plo(int i) { return pdef(i).lo; } X float phi(int i) { return pdef(i).hi; } X float pde(int i) { return i == NV + V_RANGE ? 2 : pdef(i).def; } X int pst(int i) { return pdef(i).steps; }
X uint8_t* pat(int s) { return (uint8_t*)&E.pat[s & 7]; } X int patSize() { return (int)sizeof(Pat); }
X void play() { E.play(); } X void stop() { E.stop(); } X void on(int v, int n, float ve) { E.liveOn(v & 1, n, ve); } X void off(int v, int n) { E.liveOff(v & 1, n); } X void panic() { E.panic(); }
X void slot(int s) { E.slot = s & 7; } X void queue(int s) { if (E.playing) E.queued = s & 7; else E.slot = s & 7; } X uint8_t* chain() { return E.chain; } X void nchain(int n) { E.nchain = n; }
X int curSlot() { return E.slot; } X int stepNow(int v) { return E.q[v & 1].now; } X float level(int v) { return E.lvl[v & 1]; } X float cut(int v) { return E.v[v & 1].cut; } X float gr() { return E.gr; } X int bars(int s) { return E.barsOf(s & 7); } X int chainAt() { return E.ichain; }
X float* scope() { return E.scope; } X int nev() { return E.nev; } X int* evs() { return (int*)E.ev; }
X int nsnd() { return NSND; } X const char* sndName(int i) { return SND[i].name; } X const char* sndGroup(int i) { return SND[i].group; } X void sound(int v, int i) { applySound(E.p, v & 1, i); }
X int nsty() { return NSTY; } X const char* styName(int i) { return STY[i].name; } X int styBpm(int i) { return STY[i].bpm; } X int stySnd(int i, int v) { return v ? STY[i].snd2 : STY[i].snd1; } X float stySwing(int i) { return STY[i].swing; } X float styPump(int i) { return STY[i].pump; }
X const char* sclName(int i) { return SCALE_NAME[i & 7]; } X int inScale(int s, int pc) { const uint8_t* q = SCALE[s & 7]; for (int i = 0; i < q[0]; i++) if (q[1 + i] == pc) return 1; return 0; }
X void gen(int s, int v, int sty, int key, int sc, int seed) { makeLine(E.pat[s & 7].l[v & 1], v & 1, sty, key, sc, (uint32_t)seed); }
X void ans(int s, int v, int key, int sc, int seed) { answer(E.pat[s & 7].l[!(v & 1)], E.pat[s & 7].l[v & 1], v & 1, key, sc, (uint32_t)seed); }
X void var(int s, int v, int key, int sc, int seed, int am) { vary(E.pat[s & 7].l[v & 1], key, sc, (uint32_t)seed, am); }
