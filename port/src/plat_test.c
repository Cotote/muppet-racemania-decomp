/* A computer with no screen: runs the game as fast as it can, presses buttons from a script and saves pictures. For testing.
 * mrm_test DISC [-n pictures] [-s script] [-o folder] [-w sound.wav]   script lines: TIME BUTTONS(hex) [HOLD] | TIME shot */
#define _GNU_SOURCE
#include <unistd.h>
#include "port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <signal.h>
#include <ucontext.h>
#include <execinfo.h>
static int maxn = 600, every = 0; static const char *outdir = "/tmp/shots"; static FILE *wav; static struct { int t, b, hold, who; } sc[4096]; static int nsc; static int now;
void die(const char *f, ...) { va_list v; va_start(v, f); fprintf(stderr, "STOPPED at picture %d: ", now); vfprintf(stderr, f, v); fputc('\n', stderr); va_end(v); fflush(NULL); abort(); }
int plat_init(void) { return 1; }
#define RACERS 0x800C30A8u
static u32 hash;
void plat_present(const u32 *rgb, int w, int h) {
    int i, shot = every && now % every == 0; 
    for (i = 0; i < nsc; i++) if (sc[i].b == -1 && sc[i].t == now) shot = 1;
    for (i = 0; i < w * h; i += 7) hash = hash * 31 + rgb[i];
    if (shot) { char n[300]; FILE *f; snprintf(n, sizeof n, "%s/%05d.ppm", outdir, now); f = fopen(n, "wb"); fprintf(f, "P6 %d %d 255\n", w, h); for (i = 0; i < w * h; i++) { u8 c[3] = {rgb[i] >> 16, rgb[i] >> 8, rgb[i]}; fwrite(c, 1, 3, f); } fclose(f); }
    { static int crs = -2; if (crs == -2) crs = getenv("COURSE") ? atoi(getenv("COURSE")) : -1; if (crs >= 0 && *(s16 *)0x800B0AF4 >= 0 && *(int *)0x800B0FAC == 0x1E) *(s16 *)0x800B0AF4 = crs; } /* COURSE=n: the demo race is on course n */
    if (getenv("AUTO")) for (i = 0; i < 4; i++) if (*(s8 *)0x800B07CA >= i) *(u16 *)(RACERS + i * 0x504 + 0x496) |= 1; /* the computer drives for the players */
    if (getenv("DBG") && now % 60 == 0) fprintf(stderr, "%d: shown %d,%d %dx%d on=%d rgb24=%d polys=%u buf=%08X\n", now, disp.x, disp.y, disp.w, disp.h, disp.on, disp.rgb24, gpu_polys, *(u32 *)0x800B0A6C);
    if (getenv("GUN") && *(int *)0x800B0A94 > 60) { ((u8 *)RACERS)[0x4D4] = 0x40; ((u8 *)RACERS)[0x4D0] = atoi(getenv("GUN")); } /* player 1 always has something to shoot */
    if (getenv("PUT") && *(int *)0x800B0A94 > 60) { int x, y, z, a; u8 *r = (u8 *)RACERS; sscanf(getenv("PUT"), "%d,%d,%d,%d", &x, &y, &z, &a); if (*(int *)0x800B0A94 < (getenv("PUTFOR") ? atoi(getenv("PUTFOR")) : 1500)) { *(int *)r = x << 5; *(int *)(r + 4) = y << 5; *(int *)(r + 8) = z << 5; *(u16 *)(r + 0xE) = a; *(int *)(r + 0x2F4) = *(int *)(r + 0x2F8) = *(int *)(r + 0x2FC) = 0; } } /* puts player 1 somewhere for the first two seconds */
    if (now == maxn && getenv("RAM")) { FILE *f = fopen(getenv("RAM"), "wb"); fwrite((void *)0x80000000, 1, 1 << 21, f); fclose(f); }
    if (now == maxn && getenv("VRAM")) { FILE *f = fopen(getenv("VRAM"), "wb"); fprintf(f, "P6 1024 512 255\n"); for (i = 0; i < 1024 * 512; i++) { u16 q = vram[i / 1024][i % 1024]; u8 c[3] = {(q & 31) << 3, (q >> 5 & 31) << 3, (q >> 10 & 31) << 3}; fwrite(c, 1, 3, f); } fclose(f); }
    if (++now > maxn) { fprintf(stderr, "finished %d pictures, hash %08X\n", maxn, hash); if (wav) { long n = ftell(wav); u32 q; fseek(wav, 4, 0); q = n - 8; fwrite(&q, 4, 1, wav); fseek(wav, 40, 0); q = n - 44; fwrite(&q, 4, 1, wav); fclose(wav); } exit(0); }
}
void plat_audio(const s16 *lr, int n) { if (wav) fwrite(lr, 4, n, wav); }
void plat_input(PadIn *p, int n) { int i; memset(p, 0, sizeof *p * n); p[0].connected = 1; if (getenv("PADS")) for (i = 1; i < n; i++) { p[i] = p[0]; p[i].connected = p[i].analog = 1; p[i].lx = p[i].ly = p[i].rx = p[i].ry = 128; } p[0].lx = p[0].ly = p[0].rx = p[0].ry = 128; for (i = 0; i < nsc; i++) if (sc[i].b >= 0 && now >= sc[i].t && now < sc[i].t + sc[i].hold) { int k; for (k = 0; k < (getenv("PADS") ? n : 1); k++) if (sc[i].who >> k & 1) p[k].buttons |= sc[i].b; }
    if (getenv("MONKEY") && now > 2100) { /* presses buttons at random; mostly keeps driving */
        static u32 r; static u16 b[2]; int k; if (!r) r = atoi(getenv("MONKEY")) * 2654435761u + 1;
        for (k = 0; k < 2; k++) { if (now % 12 == k) { static const u16 pick[16] = {0x4000, 0x4000, 0x4000, 0x4080, 0x4020, 0x4080, 0x4020, 0x40, 0x10, 8, 0x8000, 0x2000, 0x1000, 0x400, 0x800, 0x4040}; r ^= r << 13; r ^= r >> 17; r ^= r << 5; b[k] = pick[r >> 8 & 15]; if ((b[k] & 0x1008) && (r >> 16 & 3)) b[k] = 0x4000; } p[k].buttons |= now % 12 < 9 ? b[k] : b[k] & 0x40A0; }
    } }
void plat_rumble(int a, int b, int c) { (void)a; (void)b; (void)c; }
int plat_vblank_due(void) { return 0; }
void plat_sleep_to_vblank(void) {}
int null_fault(u32, u32 *[8], u32, u32 *); int null_step(u32 *[8], u32 *);
static void crash(int s, siginfo_t *i, void *u) {
    ucontext_t *c = u; u32 *g = (u32 *)c->uc_mcontext.gregs, *rg[8] = {&g[REG_EAX], &g[REG_ECX], &g[REG_EDX], &g[REG_EBX], &g[REG_ESP], &g[REG_EBP], &g[REG_ESI], &g[REG_EDI]};
    if (s == SIGSEGV && null_fault((u32)i->si_addr, rg, g[REG_EIP], &g[REG_EFL])) return;
    if (s == SIGTRAP && null_step(rg, &g[REG_EFL])) return;
    void *bt[40]; int n; u32 *sp = (u32 *)c->uc_mcontext.gregs[REG_ESP]; (void)s;
    fprintf(stderr, "CRASH at picture %d: address %p, code %08X\n", now, i->si_addr, (u32)c->uc_mcontext.gregs[REG_EIP]);
    (void)sp; n = backtrace(bt, 40); backtrace_symbols_fd(bt, n, 2); _exit(3);
}
int game_start(const char *); void game_run(void); int run_tests(void); int run_media(const char *);
int main(int ac, char **av) {
    int i, tests = 0; struct sigaction sa; static u8 alt[65536]; stack_t ss = {alt, 0, sizeof alt};
    setvbuf(stderr, NULL, _IOLBF, 0);
    sigaltstack(&ss, NULL); memset(&sa, 0, sizeof sa); sa.sa_sigaction = crash; sa.sa_flags = SA_SIGINFO | SA_ONSTACK; sigaction(SIGSEGV, &sa, 0); sigaction(SIGILL, &sa, 0); sigaction(SIGFPE, &sa, 0); sigaction(SIGBUS, &sa, 0); sigaction(SIGABRT, &sa, 0); sigaction(SIGTRAP, &sa, 0);
    for (i = 2; i < ac; i++) {
        if (!strcmp(av[i], "-n")) maxn = atoi(av[++i]);
        else if (!strcmp(av[i], "-e")) every = atoi(av[++i]);
        else if (!strcmp(av[i], "-o")) outdir = av[++i];
        else if (!strcmp(av[i], "-t")) tests = 1;
        else if (!strcmp(av[i], "-w")) { u8 h[44] = "RIFF....WAVEfmt \20\0\0\0\1\0\2\0"; *(u32 *)(h + 24) = 44100; *(u32 *)(h + 28) = 176400; h[32] = 4; h[34] = 16; memcpy(h + 36, "data", 4); wav = fopen(av[++i], "wb"); fwrite(h, 1, 44, wav); }
        else if (!strcmp(av[i], "-s")) { FILE *f = fopen(av[++i], "r"); char l[200], w[50]; while (fgets(l, 200, f)) { int t, h = 6, who = 15; if (sscanf(l, "%d %49s %d %d", &t, w, &h, &who) < 2) continue; sc[nsc].t = t; sc[nsc].who = who; sc[nsc].hold = h; sc[nsc++].b = !strcmp(w, "shot") ? -1 : (int)strtol(w, 0, 16); } fclose(f); }
    }
    mem_init();
    if ((i = game_start(av[1])) != 1) die("disc problem %d", i);
#ifdef TESTS
    if (getenv("MEDIA")) return run_media(getenv("MEDIA"));
    if (tests) return run_tests();
#endif
    game_run(); fprintf(stderr, "game returned\n"); return 0;
}
