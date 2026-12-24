/* Sound: the PS1's 24-voice sound chip in software, Sony's sound library on top of it, and music from the disc (XA). */
#include "port.h"
#include <string.h>
#include <math.h>
/* ---- the chip ---- */
typedef struct {
    int on, pos, loop, frac, pitch, vl, vr; s16 s[31]; int h1, h2, idx; /* s[0..2]: last three samples of the block before */
    int phase, env, wait; u16 a1, a2; int ended;
} Voice;
static u8 ram[0x80000]; static Voice v[24]; static int mvol = 0x3FFF; static float gauss[256][4];
static void block(Voice *p) {
    static const int f0[16] = {0, 60, 115, 98, 122}, f1[16] = {0, 0, -52, -55, -60}; const u8 *b = ram + (p->pos & 0x7FFF0); int sh = b[0] & 15, f = b[0] >> 4, i;
    if (sh > 12) sh = 9;
    p->s[0] = p->s[28]; p->s[1] = p->s[29]; p->s[2] = p->s[30];
    if (b[1] & 4) p->loop = p->pos;
    for (i = 0; i < 28; i++) {
        int n = b[2 + i / 2] >> (i & 1 ? 4 : 0) & 15, t = (s16)(n << 12) >> sh;
        t += (p->h1 * f0[f] + p->h2 * f1[f] + 32) >> 6;
        if (t > 32767) t = 32767; if (t < -32768) t = -32768;
        p->h2 = p->h1; p->h1 = t; p->s[3 + i] = t;
    }
    if (b[1] & 1) { p->pos = p->loop; p->ended = 1; if (!(b[1] & 2)) { p->env = 0; p->phase = 4; } }
    else p->pos += 16;
}
static void env_step(Voice *p) {
    int rate, up, expo, step, cyc;
    if (p->phase == 4) return;
    if (p->wait > 0) { p->wait--; return; }
    switch (p->phase) {
    case 0: rate = p->a1 >> 8 & 0x7F; up = 1; expo = p->a1 >> 15; break;
    case 1: rate = (p->a1 >> 4 & 15) << 2; up = 0; expo = 1; break;
    case 2: rate = p->a2 >> 6 & 0x7F; up = !(p->a2 >> 14 & 1); expo = p->a2 >> 15; break;
    default: rate = (p->a2 & 31) << 2; up = 0; expo = p->a2 >> 5 & 1;
    }
    if (rate == 0x7F && p->phase != 1) { return; }
    cyc = rate < 44 ? 1 : 1 << ((rate >> 2) - 11);
    step = up ? 7 - (rate & 3) : -8 + (rate & 3);
    if (rate < 44) step *= 1 << (11 - (rate >> 2));
    if (expo && up && p->env > 0x6000) cyc *= 4;
    if (expo && !up) step = step * p->env >> 15;
    p->env += step; p->wait = cyc - 1;
    if (p->env < 0) p->env = 0; if (p->env > 0x7FFF) p->env = 0x7FFF;
    if (p->phase == 0 && p->env >= 0x7FFF) p->phase = 1;
    else if (p->phase == 1 && p->env <= ((p->a1 & 15) + 1) * 0x800) p->phase = 2;
    else if (p->phase == 3 && p->env == 0) p->phase = 4;
}
static void key_on(int i, int addr) { Voice *p = &v[i]; int vl = p->vl, vr = p->vr, pt = p->pitch; u16 a = p->a1, b = p->a2; memset(p, 0, sizeof *p); p->vl = vl; p->vr = vr; p->pitch = pt; p->a1 = a; p->a2 = b; p->pos = p->loop = addr; p->on = 1; p->idx = 28; }
void spu_tick(s16 *out, int n) {
    int i, k; static s32 mix[4096];
    if (gauss[0][1] == 0) for (i = 0; i < 256; i++) { float t = i / 256.f, sum = 0; for (k = 0; k < 4; k++) { float x = t + 1 - k; gauss[i][k] = expf(-x * x / (2 * .5666f * .5666f)); sum += gauss[i][k]; } for (k = 0; k < 4; k++) gauss[i][k] /= sum; }
    memset(mix, 0, n * 8);
    for (i = 0; i < 24; i++) {
        Voice *p = &v[i];
        if (!p->on || p->phase == 4) { p->on = 0; continue; }
        for (k = 0; k < n; k++) {
            int s; const float *g; const s16 *q;
            while (p->idx >= 28) { block(p); p->idx -= 28; if (p->phase == 4) break; }
            if (p->phase == 4) break;
            g = gauss[p->frac >> 4]; q = p->s + p->idx;
            s = (int)(q[0] * g[0] + q[1] * g[1] + q[2] * g[2] + q[3] * g[3]);
            s = s * p->env >> 15; env_step(p);
            mix[k * 2] += s * p->vl >> 14; mix[k * 2 + 1] += s * p->vr >> 14;
            p->frac += p->pitch > 0x4000 ? 0x4000 : p->pitch; p->idx += p->frac >> 12; p->frac &= 0xFFF;
        }
    }
    xa_mix(mix, n);
    for (i = 0; i < n * 2; i++) { s32 s = (s32)((s64)mix[i] * mvol >> 14); out[i] = s > 32767 ? 32767 : s < -32768 ? -32768 : s; }
}
/* ---- XA: compressed music and speech, 18 groups of 112 samples in a sector ---- */
#define XN 65536
static s16 xb[XN][2]; static u32 xw, xr; static int xh[2][2], xrate = 37800, xplay; static u32 xfrac;
void xa_flush(void) { xw = xr = 0; xplay = 0; memset(xh, 0, sizeof xh); }
void xa_sector(const u8 *raw) {
    static const int f0[4] = {0, 60, 115, 98}, f1[4] = {0, 0, -52, -55}; int c = raw[19], st = c & 1, g, u, i; const u8 *b = raw + 24;
    if (c >> 4 & 3) return; /* 8-bit sound is never used */
    xrate = c >> 2 & 1 ? 18900 : 37800;
    for (g = 0; g < 18; g++, b += 128) {
        s16 o[8][28];
        for (u = 0; u < 8; u++) {
            int h = b[4 + u], sh = h & 15, f = h >> 4 & 3, ch = st ? u & 1 : 0;
            if (sh > 12) sh = 9;
            for (i = 0; i < 28; i++) {
                int n = b[16 + i * 4 + u / 2] >> (u & 1 ? 4 : 0) & 15, t = (s16)(n << 12) >> sh;
                t += (xh[ch][0] * f0[f] + xh[ch][1] * f1[f] + 32) >> 6;
                if (t > 32767) t = 32767; if (t < -32768) t = -32768;
                xh[ch][1] = xh[ch][0]; xh[ch][0] = t; o[u][i] = t;
            }
        }
        for (u = 0; u < 8; u += st ? 2 : 1) for (i = 0; i < 28; i++) { if (xw - xr >= XN - 1) return; xb[xw % XN][0] = o[u][i]; xb[xw % XN][1] = o[u + st][i]; xw++; }
    }
}
void xa_mix(s32 *out, int n) {
    int i, l = cd_mute ? 0 : cd_vol_l * cd_serial_l, r = cd_mute ? 0 : cd_vol_r * cd_serial_r;
    if (!xplay && xw - xr >= (cd_running ? 6000 : 2)) xplay = 1;
    if (!xplay) return;
    for (i = 0; i < n; i++) {
        int t; const s16 *a, *b;
        if (xw - xr < 2) { xplay = 0; return; }
        a = xb[xr % XN]; b = xb[(xr + 1) % XN]; t = xfrac >> 4;
        out[i * 2] += (int)((s64)(a[0] + ((b[0] - a[0]) * t >> 12)) * l / (128 * 127)); out[i * 2 + 1] += (int)((s64)(a[1] + ((b[1] - a[1]) * t >> 12)) * r / (128 * 127));
        xfrac += (u32)((u64)xrate * 65536 / 44100); xr += xfrac >> 16; xfrac &= 0xFFFF;
    }
}
int xa_one(s16 *o) { if (xr == xw) return 0; o[0] = xb[xr % XN][0]; o[1] = xb[xr % XN][1]; xr++; return 1; } /* for the tests */
/* ---- Sony's library ---- */
typedef struct { u8 prior, mode, vol, pan, center, shift, lo, hi, vw, vt, pw, pt, pbmin, pbmax, r1, r2; u16 adsr1, adsr2; s16 prog, vag; u16 r[4]; } Tone;
typedef struct { u8 tones, mvol, prior, mode, mpan, r0; u16 attr; u32 r1, r2; } Prog;
static struct { const u8 *head; const Prog *prog; const Tone *tone; u8 idx[128]; int addr[256], used, ps; } vab;
static struct { u16 vag, age, env; u8 on, prior; } st[24];
void PSX(8009A9C0, psx_SsInit)(void) { memset(v, 0, sizeof v); memset(st, 0, sizeof st); mvol = 0; }
void PSX(8009AA00, psx_SsSetMVol)(s16 l, s16 r) { (void)r; mvol = l * 0x81; }
void PSX(8009AC80, psx_SsUtReverbOn)(void) {} /* no echo setting is ever chosen by the game, so this does nothing audible */
void PSX(8009AF40, psx_SsSetSerialVol)(int s, s16 l, s16 r) { if ((s8)s == 0) { cd_serial_l = l > 127 ? 127 : l; cd_serial_r = r > 127 ? 127 : r; } }
void PSX(8009B050, psx_SsSetTickMode)(int m) { (void)m; }
void PSX(8009B1A0, psx_SsSetTickCallback)(void (*f)(void)) { sound_tick_cb = f; }
s16 PSX(8009E000, psx_SsVabOpenHead)(const u8 *h, s16 id) {
    int i, n = 0, a = 0x1010; const u16 *t; (void)id;
    if (memcmp(h, "pBAV", 4)) { logf_("sound bank: bad header\n"); return -1; }
    vab.head = h; vab.prog = (const Prog *)(h + 0x20); vab.tone = (const Tone *)(h + 0x820); vab.ps = *(const u16 *)(h + 0x12);
    for (i = 0; i < 128; i++) { vab.idx[i] = n; if (vab.prog[i].tones) n++; }
    t = (const u16 *)(h + 0x820 + vab.ps * 512);
    for (i = 0; i < 256; i++) { a += i ? t[i - 1] * 8 : 0; vab.addr[i] = a; } /* entry 0 is empty; sound n starts after the ones before it */
    vab.addr[0] = 0x1010; vab.used = 1; return 0;
}
s16 PSX(8009E500, psx_SsVabTransBody)(const u8 *b, s16 id) {
    u32 n = *(const u32 *)(vab.head + 12) - 0x820 - vab.ps * 512 - 512; /* whole bank minus its header */
    if (n > sizeof ram - 0x1010) n = sizeof ram - 0x1010;
    memcpy(ram + 0x1010, b, n); return id;
}
s16 PSX(8009E5C0, psx_SsVabTransCompleted)(s16 m) { (void)m; return 1; }
void PSX(8009DF50, psx_SsVabClose)(s16 id) { (void)id; vab.used = 0; }
int snd_pitch(int note, int fine, int center, int shift) { /* the two tables are the game's copy of Sony's */
    const u16 *semi = (const u16 *)0x800AF1C8, *cent = (const u16 *)0x800AF1E0; int f = shift + (s16)fine, n, oct, k;
    n = (s16)note + (f >> 7) - center; f &= 127;
    oct = n >= 0 ? n / 12 : -((11 - n) / 12); k = n - oct * 12; oct -= 2;
    if (oct >= 0) return 0x3FFF;
    oct = -oct; if (oct > 31) return 0;
    return (int)((((u32)semi[k] * cent[f] >> 16) + (1u << (oct - 1))) >> oct);
}
void snd_volume(int master, int pvol, int ppan, int tvol, int tpan, int l, int r, int *ol, int *or_) {
    u32 vol, a, b; int pan, m, q[3], i;
    if (l == r) { m = l; pan = 0x40; } else if (r < l) { m = l; pan = (r << 6) / l; } else { m = r; pan = 0x7F - (l << 6) / r; }
    vol = (u32)((u8)m * (master * 0x3FFF)) / 16129 * pvol * tvol / 16129;
    a = b = vol; q[0] = tpan; q[1] = ppan; q[2] = pan;
    for (i = 0; i < 3; i++) if ((u8)q[i] < 0x40) b = b * q[i] / 63; else a = a * (0x7F - q[i]) / 63;
    *ol = a; *or_ = b;
}
static int start(int vo, int prog, int tone, int note, int fine, int l, int r) {
    const Prog *p = &vab.prog[prog]; const Tone *t = &vab.tone[vab.idx[prog] * 16 + tone]; int a, b;
    snd_volume(vab.head[0x18], p->mvol, p->mpan, t->vol, t->pan, l, r, &a, &b);
    v[vo].vl = a; v[vo].vr = b; v[vo].a1 = t->adsr1; v[vo].a2 = t->adsr2; v[vo].pitch = snd_pitch(note, fine, t->center, t->shift);
    st[vo].vag = t->vag; st[vo].on = 1; st[vo].env = 0x7FFF; st[vo].prior = t->prior; st[vo].age = 0;
    key_on(vo, vab.addr[(u8)t->vag]);
    return vo;
}
static int pick(int prior) { /* a silent voice, or else the least important, quietest, oldest one */
    int i, best = 24, bp = prior, be = 0xFFFF, ba = 0, n = 0;
    for (i = 0; i < 24; i++) {
        if (!st[i].on && !st[i].env) return i;
        if (st[i].prior < bp) { bp = st[i].prior; best = i; be = st[i].env; ba = st[i].age; n = 1; }
        else if (st[i].prior == bp) { n++; if (st[i].env < be || (st[i].env == be && ba < st[i].age)) { be = st[i].env; ba = st[i].age; best = i; } }
    }
    return n ? best : 24;
}
s16 PSX(8009B3F0, psx_SsUtKeyOn)(s16 id, s16 prog, s16 tone, s16 note, s16 fine, s16 l, s16 r) {
    const Tone *t; int vo, i;
    if (id != 0 || !vab.used || prog < 0 || prog >= 128) return -1;
    t = &vab.tone[vab.idx[prog] * 16 + tone];
    if (!t->vag) return -1;
    vo = pick(t->prior); if (vo >= 24) return -1;
    for (i = 0; i < 24; i++) st[i].age++;
    return start(vo, prog, tone, note, fine, l, r);
}
s16 PSX(8009B890, psx_SsUtKeyOnV)(s16 vo, s16 id, s16 prog, s16 tone, s16 note, s16 fine, s16 l, s16 r) {
    if ((u16)vo >= 24 || id != 0 || !vab.used || prog < 0 || prog >= 128 || !vab.tone[vab.idx[prog] * 16 + tone].vag) return -1;
    return start(vo, prog, tone, note, fine, l, r);
}
s16 PSX(8009BBEC, psx_SsUtKeyOffV)(s16 vo) { if ((u16)vo >= 24) return -1; st[vo].on = 0; if (v[vo].on) { v[vo].phase = 3; v[vo].wait = 0; } return 0; }
s16 PSX(8009BC9C, psx_SsUtSetDetVVol)(s16 vo, s16 l, s16 r) { if ((u16)vo >= 24) return -1; v[vo].vl = l; v[vo].vr = r; return 0; }
void PSX(800A0840, psx_SpuSetVoicePitch)(int vo, u16 p) { if ((unsigned)vo < 24) v[vo].pitch = p; }
void PSX(80099AD0, psx_SsSeqCalledTbyT)(void) { int i; for (i = 0; i < 24; i++) { st[i].env = v[i].on ? v[i].env : 0; if (!v[i].on) st[i].on = 0; } }
void PSX(800A07B4, psx_SpuGetAllKeysStatus)(u8 *o) { int i; for (i = 0; i < 24; i++) o[i] = st[i].on ? (v[i].env ? 1 : 3) : (v[i].on && v[i].env ? 2 : 0); }
