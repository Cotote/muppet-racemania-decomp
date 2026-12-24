/* The Windows side: window, sound output, keyboard and gamepads, timing, and finding the disc. */
#include "port.h"
#include <windows.h>
#include <commdlg.h>
#include <SDL.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
static SDL_Window *win; static SDL_Renderer *ren; static SDL_Texture *tex; static int tw, th; static SDL_AudioDeviceID aud; static SDL_GameController *pad[NPADS]; static char base[1024], disc[1024];
#define TITLE "Muppet RaceMania"
static int full, smooth = 1; static u64 freq, next_; static int fast;
extern char card_dir[];
int game_start(const char *); void game_run(void);
int null_fault(u32, u32 *[8], u32, u32 *); int null_step(u32 *[8], u32 *);

void die(const char *f, ...) {
    char b[1024]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); logf_("STOPPED: %s\n", b);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, b, win); ExitProcess(1);
}
static void settings(int save) {
    char n[1100], l[1100]; FILE *f; snprintf(n, sizeof n, "%ssettings.txt", base);
    if (save) { if ((f = fopen(n, "w"))) { fprintf(f, "disc=%s\nfullscreen=%d\nsmooth=%d\n", disc, full, smooth);
        fclose(f); } return; }
    if (!(f = fopen(n, "r"))) return;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (!strncmp(l, "disc=", 5)) snprintf(disc, sizeof disc, "%s", l + 5); sscanf(l, "fullscreen=%d", &full); sscanf(l, "smooth=%d", &smooth);
    }
    fclose(f);
}
static void pads_open(void) { int i, n = 0; for (i = 0; i < NPADS; i++) if (pad[i]) { SDL_GameControllerClose(pad[i]); pad[i] = NULL; } for (i = 0; i < SDL_NumJoysticks() && n < NPADS; i++) if (SDL_IsGameController(i)) pad[n++] = SDL_GameControllerOpen(i); }
static u64 t0;
static void quit(void) { settings(1); logf_("ran %u pictures in %.1f seconds\n", vblank_count, (double)(SDL_GetPerformanceCounter() - t0) / freq); SDL_Quit(); ExitProcess(0); }
static void events(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) quit();
        if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED) pads_open();
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            SDL_Scancode k = e.key.keysym.scancode;
            if (k == SDL_SCANCODE_F11 || (k == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))) { full = !full; SDL_SetWindowFullscreen(win, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); SDL_ShowCursor(!full); }
            if (k == SDL_SCANCODE_F10) { smooth = !smooth; tw = 0; }
            if (k == SDL_SCANCODE_ESCAPE && full) { full = 0; SDL_SetWindowFullscreen(win, 0); SDL_ShowCursor(1); }
        }
    }
    fast = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB] && !(SDL_GetModState() & KMOD_ALT);
}
void plat_present(const u32 *rgb, int w, int h) {
    int ww, wh; SDL_Rect r; static int left_out;
    events();
    if (SDL_GetPerformanceCounter() > next_ && left_out < 3) { left_out++; return; } /* late already: leaves out a picture rather than slow down */
    left_out = 0;
    if (!tex || w != tw || h != th) { if (tex) SDL_DestroyTexture(tex); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, smooth ? "1" : "0"); tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w, h); tw = w; th = h; }
    SDL_UpdateTexture(tex, NULL, rgb, w * 4);
    SDL_GetRendererOutputSize(ren, &ww, &wh);
    if (ww * 3 > wh * 4) { r.h = wh; r.w = wh * 4 / 3; } else { r.w = ww; r.h = ww * 3 / 4; }
    r.x = (ww - r.w) / 2; r.y = (wh - r.h) / 2;
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); SDL_RenderCopy(ren, tex, NULL, &r); SDL_RenderPresent(ren);
}
void plat_audio(const s16 *lr, int n) { /* stretched by up to half a percent so the sound card and the game's clock stay together */
    static double t; static s16 last[2]; s16 o[2200]; int k = 0, q; double step;
    if (!aud || fast) return;
    q = SDL_GetQueuedAudioSize(aud) / 4;
    if (q == 0) { static const s16 z[2 * 1800]; SDL_QueueAudio(aud, z, sizeof z); }
    if (q > 9000) return;
    step = 1 + (q - 2600) / 2600. * .005; if (step > 1.006) step = 1.006; if (step < .994) step = .994;
    while (t < n && k < 1098) {
        int i = (int)t; double f = t - i; const s16 *a = i ? lr + (i - 1) * 2 : last, *b = lr + i * 2;
        o[k * 2] = (s16)(a[0] + (b[0] - a[0]) * f); o[k * 2 + 1] = (s16)(a[1] + (b[1] - a[1]) * f); k++; t += step;
    }
    t -= n; if (t < 0) t = 0; last[0] = lr[n * 2 - 2]; last[1] = lr[n * 2 - 1];
    SDL_QueueAudio(aud, o, k * 4);
}
typedef struct { u8 key; u16 b; } Key;
static u16 keys(const Key *k) { const u8 *key = SDL_GetKeyboardState(NULL); u16 b = 0; if (SDL_GetModState() & KMOD_ALT) return 0; for (; k->key; k++) if (key[k->key]) b |= k->b; return b; }
#define K(k, b) {SDL_SCANCODE_##k, b}
void plat_input(PadIn *p, int n) {
    static const Key one[] = {K(UP, 0x10), K(RIGHT, 0x20), K(DOWN, 0x40), K(LEFT, 0x80), K(RETURN, 8), K(BACKSPACE, 1), K(X, 0x4000), K(SPACE, 0x4000), K(C, 0x2000), K(Z, 0x8000), K(S, 0x1000), K(Q, 0x400), K(E, 0x800), K(1, 0x100), K(3, 0x200), {0}};
    static const struct { u8 c; u16 b; } cm[] = {{SDL_CONTROLLER_BUTTON_DPAD_UP, 0x10}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0x20}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0x40}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, 0x80}, {SDL_CONTROLLER_BUTTON_START, 8}, {SDL_CONTROLLER_BUTTON_BACK, 1},
        {SDL_CONTROLLER_BUTTON_A, 0x4000}, {SDL_CONTROLLER_BUTTON_B, 0x2000}, {SDL_CONTROLLER_BUTTON_X, 0x8000}, {SDL_CONTROLLER_BUTTON_Y, 0x1000}, {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0x400}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0x800}, {SDL_CONTROLLER_BUTTON_LEFTSTICK, 2}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, 4}};
    int i, k;
    for (i = 0; i < n; i++) {
        SDL_GameController *c = pad[i]; p[i].buttons = 0; p[i].lx = p[i].ly = p[i].rx = p[i].ry = 128; p[i].connected = i == 0 || c; p[i].analog = c != NULL;
        if (!c) continue;
        for (k = 0; k < (int)(sizeof cm / sizeof *cm); k++) if (SDL_GameControllerGetButton(c, cm[k].c)) p[i].buttons |= cm[k].b;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 8000) p[i].buttons |= 0x100;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000) p[i].buttons |= 0x200;
        p[i].lx = (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX) >> 8) + 128; p[i].ly = (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY) >> 8) + 128;
        p[i].rx = (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX) >> 8) + 128; p[i].ry = (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTY) >> 8) + 128;
    }
    p[0].buttons |= keys(one);
}
void plat_rumble(int i, int small, int big) { static int s[NPADS], b[NPADS], t[NPADS]; if (!pad[i]) return; small = !!small; if (small == s[i] && big == b[i] && --t[i] > 0) return; s[i] = small; b[i] = big; t[i] = 20; SDL_GameControllerRumble(pad[i], big * 257, small ? 0x8000 : 0, 500); }
#define PERIOD (freq * 1001 / 60000)
static void ticked(u64 t) { if (!next_ || t > next_ + PERIOD * 5 || fast) next_ = t; next_ += PERIOD; } /* sets the time of the next one. After a long pause: doesn't try to catch up */
int plat_vblank_due(void) { u64 t = SDL_GetPerformanceCounter(); if (t < next_) return 0; ticked(t); return 1; }
void plat_sleep_to_vblank(void) {
    u64 t; while (!fast && (t = SDL_GetPerformanceCounter()) < next_) { u64 ms = (next_ - t) * 1000 / freq; if (ms > 2) SDL_Delay((Uint32)ms - 1); }
    ticked(SDL_GetPerformanceCounter());
}
int plat_init(void) { return 1; }
static LONG CALLBACK trap(EXCEPTION_POINTERS *e) {
    CONTEXT *c = e->ContextRecord; EXCEPTION_RECORD *r = e->ExceptionRecord; u32 *rg[8] = {(u32 *)&c->Eax, (u32 *)&c->Ecx, (u32 *)&c->Edx, (u32 *)&c->Ebx, (u32 *)&c->Esp, (u32 *)&c->Ebp, (u32 *)&c->Esi, (u32 *)&c->Edi}; static int once;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && null_fault(r->ExceptionInformation[1], rg, c->Eip, (u32 *)&c->EFlags)) return EXCEPTION_CONTINUE_EXECUTION;
    if (r->ExceptionCode == EXCEPTION_SINGLE_STEP && null_step(rg, (u32 *)&c->EFlags)) return EXCEPTION_CONTINUE_EXECUTION;
    if ((r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION || r->ExceptionCode == EXCEPTION_INT_DIVIDE_BY_ZERO || r->ExceptionCode == EXCEPTION_BREAKPOINT || r->ExceptionCode == EXCEPTION_PRIV_INSTRUCTION) && !once++) {
        const FuncEntry *f, *best = NULL; u32 bp = c->Ebp; int i; char b[600]; int n;
        for (f = func_table; f->addr; f++) if ((u32)f->fn <= c->Eip && (!best || (u32)f->fn > (u32)best->fn)) best = f;
        n = snprintf(b, sizeof b, "The game crashed in %s (+%X), address %08X, picture %u.\nCalled from:", best ? best->name : "?", best ? (u32)c->Eip - (u32)best->fn : 0u, r->NumberParameters > 1 ? (u32)r->ExceptionInformation[1] : 0, vblank_count);
        for (i = 0; i < 6 && bp > 0x10000 && !IsBadReadPtr((void *)bp, 8); i++, bp = *(u32 *)bp) { u32 ip = *(u32 *)(bp + 4); best = NULL; for (f = func_table; f->addr; f++) if ((u32)f->fn <= ip && (!best || (u32)f->fn > (u32)best->fn)) best = f; n += snprintf(b + n, sizeof b - n, " %s", best ? best->name : "?"); }
        die("%s\n\nPlease report this text on GitHub, with what you were doing.", b);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static int try_disc(const char *p) { int r = game_start(p); if (r == 1) { if (p != disc) snprintf(disc, sizeof disc, "%s", p); return 1; } return 0; }
static int find_disc(int ac, char **av) {
    static const char *ext[] = {"*.chd", "*.cue", "*.bin", "*.img", "*.iso"}; WIN32_FIND_DATAA fd; char p[1400]; int i;
    if (ac > 1 && try_disc(av[1])) return 1;
    if (GetModuleFileNameA(NULL, p, sizeof p) && game_start(p) == 1) return 1; /* the disc is built in */
    if (disc[0] && try_disc(disc)) return 1;
    for (i = 0; i < 5; i++) { HANDLE h; snprintf(p, sizeof p, "%s%s", base, ext[i]); h = FindFirstFileA(p, &fd); if (h != INVALID_HANDLE_VALUE) { do { snprintf(p, sizeof p, "%s%s", base, fd.cFileName); if (try_disc(p)) { FindClose(h); return 1; } } while (FindNextFileA(h, &fd)); FindClose(h); } }
    for (;;) {
        OPENFILENAMEA o; char f[1024] = ""; memset(&o, 0, sizeof o); o.lStructSize = sizeof o; o.lpstrFile = f; o.nMaxFile = sizeof f; o.lpstrTitle = "Choose your Muppet RaceMania disc image (USA)";
        o.lpstrFilter = "Disc image (*.chd, *.cue, *.bin, *.img, *.iso)\0*.chd;*.cue;*.bin;*.img;*.iso\0All files\0*.*\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameA(&o)) return 0;
        if (try_disc(f)) return 1;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, TITLE, "That isn't the USA version of Muppet RaceMania (SLUS-01237). Pick the .chd, .cue or .bin file of that disc.", NULL);
    }
}
int main(int ac, char **av) {
    SDL_AudioSpec w = {0}; char *b;
    mem_init(); /* first, before anything else can take the addresses */
    AddVectoredExceptionHandler(1, trap);
    SetProcessDPIAware();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
    b = SDL_GetBasePath(); snprintf(base, sizeof base, "%s", b ? b : ""); strcpy(card_dir, base);
    if (!getenv("MRM_LOG")) { static char l[1100]; snprintf(l, sizeof l, "MRM_LOG=%slog.txt", base); putenv(l); }
    settings(0);
    if (!find_disc(ac, av)) return 0;
    settings(1);
    win = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!win) die("Could not open a window: %s", SDL_GetError());
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED); if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) die("Could not start drawing: %s", SDL_GetError());
    if (full) SDL_ShowCursor(0);
    w.freq = 44100; w.format = AUDIO_S16SYS; w.channels = 2; w.samples = 512; aud = SDL_OpenAudioDevice(NULL, 0, &w, NULL, 0); if (aud) SDL_PauseAudioDevice(aud, 0); else logf_("no sound: %s\n", SDL_GetError());
    pads_open(); freq = SDL_GetPerformanceFrequency(); t0 = SDL_GetPerformanceCounter();
    game_run(); quit(); return 0;
}
