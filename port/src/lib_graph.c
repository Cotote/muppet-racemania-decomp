/* Replacements for Sony's graphics library (libgpu), screen timing (libetc) and system calls. */
#include "port.h"
#include <string.h>
typedef struct { s16 x, y, w, h; } RECT;
typedef struct { u32 tag, code[15]; } DR_ENV;
typedef struct { RECT clip; s16 ofs[2]; RECT tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; DR_ENV dr; } DRAWENV;
typedef struct { RECT disp, screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static u32 mode(int dfe, int dtd, int tp) { return 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tp & 0x9FF); }
static u32 texwin(const RECT *t) { return t ? 0xE2000000 | (t->y & 255) >> 3 << 15 | (t->x & 255) >> 3 << 10 | (-t->h & 255) >> 3 << 5 | (-t->w & 255) >> 3 : 0; }

void PSX(80095270, psx_ResetGraph)(int m) { if ((m & 7) == 0) { gpu_reset(); disp.on = 0; } }
void PSX(80095554, psx_SetDispMask)(int on) { disp.on = on; }
int PSX(800955EC, psx_DrawSync)(int m) { (void)m; return 0; }
int PSX(80095770, psx_ClearImage)(const RECT *r, int red, int g, int b) {
    int x, y, w = clamp(r->w, 0, 1023), h = clamp(r->h, 0, 512); u16 col = red >> 3 | g >> 3 << 5 | b >> 3 << 10;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) vram[(r->y + y) & 511][(r->x + x) & 1023] = col;
    return 0;
}
int PSX(80095898, psx_LoadImage)(const RECT *r, const u16 *p) {
    int x, y, w = clamp(r->w, 0, 1024), h = clamp(r->h, 0, 512);
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) vram[(r->y + y) & 511][(r->x + x) & 1023] = *p++;
    return 0;
}
int PSX(800958F8, psx_StoreImage)(const RECT *r, u16 *p) {
    int x, y, w = clamp(r->w, 0, 1024), h = clamp(r->h, 0, 512);
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) *p++ = vram[(r->y + y) & 511][(r->x + x) & 1023];
    return 0;
}
int PSX(80095958, psx_MoveImage)(const RECT *r, int x, int y) {
    u32 p[4];
    if (r->w == 0 || r->h == 0) return -1;
    p[0] = 0x80000000; p[1] = *(const u32 *)r; p[2] = (y << 16) | (x & 0xFFFF); p[3] = *(const u32 *)&r->w;
    gpu_gp0(p, 4); return 0;
}
u32 *PSX(80095AD8, psx_ClearOTagR)(u32 *ot, int n) {
    int i;
    for (i = n - 1; i > 0; i--) ot[i] = (u32)&ot[i - 1] & 0xFFFFFF;
    ot[0] = 0xFFFFFF; return ot;
}
void PSX(80095BE0, psx_DrawOTag)(u32 *p) {
    gpu_draw_list((u32)p);
}
void PSX(80096438, psx_SetDrawEnv)(DR_ENV *o, const DRAWENV *e) {
    int n = 6, x2 = clamp(e->clip.x + e->clip.w - 1, 0, 1023), y2 = clamp(e->clip.y + e->clip.h - 1, 0, 511);
    o->code[0] = 0xE3000000 | clamp(e->clip.x, 0, 1023) | clamp(e->clip.y, 0, 511) << 10;
    o->code[1] = 0xE4000000 | x2 | y2 << 10;
    o->code[2] = 0xE5000000 | (e->ofs[0] & 0x7FF) | (e->ofs[1] & 0x7FF) << 11;
    o->code[3] = mode(e->dfe, e->dtd, e->tpage);
    o->code[4] = texwin(&e->tw);
    o->code[5] = 0xE6000000;
    if (e->isbg) {
        o->code[n++] = 0x60000000 | e->b0 << 16 | e->g0 << 8 | e->r0;
        o->code[n++] = ((e->clip.x - e->ofs[0]) & 0xFFFF) | (u32)(e->clip.y - e->ofs[1]) << 16;
        o->code[n++] = clamp(e->clip.w, 0, 1023) | clamp(e->clip.h, 0, 511) << 16;
    }
    ((u8 *)o)[3] = n;
}
DRAWENV *PSX(80095C50, psx_PutDrawEnv)(DRAWENV *e) { psx_SetDrawEnv(&e->dr, e); e->dr.tag |= 0xFFFFFF; gpu_gp0(e->dr.code, e->dr.tag >> 24); return e; }
DISPENV *PSX(80095E1C, psx_PutDispEnv)(DISPENV *e) {
    disp.x = e->disp.x; disp.y = e->disp.y; disp.w = e->disp.w; disp.h = e->disp.h; disp.sx = e->screen.x; disp.sy = e->screen.y; disp.sw = e->screen.w; disp.sh = e->screen.h; disp.rgb24 = e->isrgb24;
    return e;
}
DRAWENV *PSX(800981A0, psx_SetDefDrawEnv)(DRAWENV *e, int x, int y, int w, int h) {
    e->clip.x = x; e->clip.y = y; e->clip.w = w; e->clip.h = h; e->ofs[0] = x; e->ofs[1] = y; memset(&e->tw, 0, 8);
    e->tpage = 10; e->dtd = 1; e->dfe = h <= 288; e->isbg = 0; e->r0 = e->g0 = e->b0 = 0; return e;
}
DISPENV *PSX(80098260, psx_SetDefDispEnv)(DISPENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); e->disp.x = x; e->disp.y = y; e->disp.w = w; e->disp.h = h; return e; }
int PSX(800982A0, psx_GetTPage)(int tp, int abr, int x, int y) { return (tp & 3) << 7 | (abr & 3) << 5 | (y & 0x100) >> 4 | (x & 0x3FF) >> 6 | (y & 0x200) << 2; }
void PSX(800982E0, psx_SetTile)(u8 *p) { p[3] = 3; p[7] = 0x60; }
void PSX(80098300, psx_SetLineG2)(u8 *p) { p[3] = 4; p[7] = 0x50; }
void PSX(80098320, psx_SetDrawMode)(u32 *p, int dfe, int dtd, int tp, const RECT *tw) { ((u8 *)p)[3] = 2; p[1] = mode(dfe, dtd, tp); p[2] = texwin(tw); }

/* ---- time ---- */
u32 vblank_count; int in_critical; void (*vsync_cb)(void); void (*sound_tick_cb)(void);
void pads_update(void);
static int busy;
static void vblank(void) {
    static u32 frac; s16 buf[1024 * 2]; int n;
    if (busy) return;
    busy = 1;
    vblank_count++;
    cd_tick(); pads_update();
    if (vsync_cb) vsync_cb();
    if (sound_tick_cb) sound_tick_cb();
    frac += 44144; /* 44100 samples a second at 59.94 pictures a second */
    n = frac / 60; frac %= 60;
    spu_tick(buf, n); plat_audio(buf, n);
    gpu_present();
    busy = 0;
}
void vblank_poll(void) { if (!busy && !in_critical && plat_vblank_due()) vblank(); }
void vblank_wait(void) { if (busy) return; plat_sleep_to_vblank(); vblank(); }
void pc_wait_flip(void) { vblank_wait(); }
int PSX(800983C0, psx_VSync)(int n) {
    static u32 last; u32 until;
    if (n < 0) return vblank_count;
    if (n == 1) return 0;
    if (busy) return 0;
    until = n ? last + n : vblank_count + 1;
    if ((s32)(until - vblank_count) < 1) until = vblank_count + 1;
    while ((s32)(until - vblank_count) > 0) vblank_wait();
    last = vblank_count;
    return 0;
}
int PSX(800985F0, psx_ResetCallback)(void) { vsync_cb = 0; return 0; }
void *PSX(80098680, psx_VSyncCallback)(void (*f)(void)) { void *o = (void *)vsync_cb; vsync_cb = f; return o; }
int PSX(800986E4, psx_StopCallback)(void) { vsync_cb = 0; return 0; }
int PSX(800992DC, psx_GetRCnt)(u32 s) { (void)s; return 0; } /* only feeds the developers' speed meter */

/* ---- system calls ---- */
int PSX(80099180, psx_EnterCriticalSection)(void) { in_critical++; return 1; }
void PSX(80099190, psx_ExitCriticalSection)(void) {
    static u32 at; static int spins;
    if (in_critical) in_critical--;
    if (busy || in_critical) return;
    if (at != vblank_count) { at = vblank_count; spins = 0; }
    if (++spins > 60) vblank_wait(); /* the game is just waiting for time to pass */
    else vblank_poll();
}
static struct { u32 cls, spec, mode; void (*fn)(void); u8 used, on, fired; } ev[32];
int PSX(80099100, psx_OpenEvent)(u32 cls, int spec, int m, void (*fn)(void)) {
    int i;
    for (i = 0; i < 32; i++) if (!ev[i].used) { memset(&ev[i], 0, sizeof ev[i]); ev[i].used = 1; ev[i].cls = cls; ev[i].spec = spec; ev[i].mode = m; ev[i].fn = fn; return 0xF1000000 | i; }
    return -1;
}
int PSX(80099110, psx_CloseEvent)(int id) { ev[id & 31].used = 0; return 1; }
int PSX(80099140, psx_EnableEvent)(int id) { ev[id & 31].on = 1; ev[id & 31].fired = 0; return 1; }
int PSX(80099130, psx_TestEvent)(int id) { int f = ev[id & 31].fired; ev[id & 31].fired = 0; if (!f) vblank_poll(); return f; }
int PSX(80099120, psx_WaitEvent)(int id) { (void)id; return 1; }
void event_fire(u32 cls, u32 spec) {
    int i;
    for (i = 0; i < 32; i++) if (ev[i].used && ev[i].on && ev[i].cls == cls && ev[i].spec == spec) { if (ev[i].mode == 0x1000 && ev[i].fn) ev[i].fn(); else ev[i].fired = 1; }
}
