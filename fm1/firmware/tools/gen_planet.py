#!/usr/bin/env python3
"""DFD ACID ENGINE 2 for the FM-1: the planet's ground and where each pixel of the disc looks -> firmware/src/mizar_planet.h
   tools/gen_planet.py <out.h>    (the ground: noise and craters, computed once here; the device only looks it up)"""
import sys, numpy as np
rng = np.random.default_rng(2); W, H, R = 256, 128, 54
y, x = np.mgrid[0:H*2, 0:W*2]; lon = x / (W*2) * 2*np.pi; lat = (y + .5) / (H*2) * np.pi
P = np.stack([np.sin(lat)*np.cos(lon), np.cos(lat), np.sin(lat)*np.sin(lon)], -1)
lat3 = rng.random((34, 34, 34))
def vn(p):
    i = np.floor(p).astype(int); f = p - i; f = f*f*(3-2*f); i %= 33; o = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): o = o + lat3[i[..., 0]+a, i[..., 1]+b, i[..., 2]+c] * (f[..., 0] if a else 1-f[..., 0]) * (f[..., 1] if b else 1-f[..., 1]) * (f[..., 2] if c else 1-f[..., 2])
    return o
h = sum(vn(P*2.1*2**k + 8 + k) * .5**(k+1) * .6 for k in range(5)); al = vn(P*3.2+9)*.6 + vn(P*8+12)*.4
for i in range(210):
    z = rng.uniform(-1, 1); a = rng.uniform(0, 2*np.pi); s = np.sqrt(1-z*z); c = np.array([s*np.cos(a), z, s*np.sin(a)])
    r = rng.uniform(.14, .26) if i < 11 else rng.uniform(.06, .12) if i < 70 else rng.uniform(.03, .055); d = np.arccos(np.clip(P @ c, -1, 1)) / r
    k = np.clip((d-.72)/.28, 0, 1); k = k*k*(3-2*k); o = np.clip((1.45-d)/.45, 0, 1)
    h += np.where(d < 1, (d*d-1)*.75 + k*.62, np.where(d < 1.45, .62*o*o, 0)) * (.2 if i < 11 else .13 if i < 70 else .07)
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / np.maximum(.2, np.sin(lat)); gy = np.roll(h, 1, 0) - np.roll(h, -1, 0)
t = np.clip(.30 + al*.52 - gx*3.6 + gy*3.2, .04, 1); t = t.reshape(H, 2, W, 2).mean((1, 3)); T = (t*255).astype(np.uint8)
CT, SN, L = .94, .34, np.array([.633, .674, .38]); px = []; rows = []
for j in range(2*R):
    ny = (R - j - .5) / R; hw = int(np.sqrt(max(0, 1-ny*ny)) * R + .5); rows.append(hw)
    for i in range(-hw, hw):
        nx = (i+.5)/R; r2 = nx*nx+ny*ny; nz = np.sqrt(max(0, 1-r2)); a, b = nx*CT+ny*SN, -nx*SN+ny*CT
        u = int(np.arctan2(a, nz) / (2*np.pi) * W) % W; v = int(np.arccos(np.clip(b, -1, 1)) / np.pi * H); l = np.clip((np.dot([nx, ny, nz], L) + .13) / 1.13, 0, 1)
        px += [u, min(v, H-1), int(255 * min(1, l**.85 * 1.08))]
def arr(n, a): return f"static const uint8_t {n}[{len(a)}] = {{" + ",".join(map(str, a)) + "};\n"
open(sys.argv[1], 'w').write("/* made by tools/gen_planet.py: the ground (%d x %d) and, for every pixel of the disc, longitude, latitude, light */\n#define PL_R %d\n#define PL_W %d\n#define PL_H %d\n" % (W, H, R, W, H) + arr("PL_ROW", rows) + arr("PL_LOOK", px) + arr("PL_TEX", T.flatten().tolist()))
print("planet", len(px) + T.size, "bytes")
