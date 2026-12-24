/* shared by the PC side of the port */
#ifndef PORT_H
#define PORT_H
#include <stdint.h>
#include <stddef.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;
typedef int64_t s64; typedef uint64_t u64;

/* memory (mem.c): the PS1's 2 MB sits at its usual address 0x80000000, so every pointer in the game's data works unchanged */
#define RAM_BASE 0x80000000u
#define RAM_SIZE 0x00800000u /* 8 MB: the game knows about the first 2 */
#define SCRATCH 0x1F800000u
void mem_init(void);
void mem_load_exe(const u8 *exe, u32 size);
const u8 *mem_original(u32 addr); /* the game's own machine code, before the jumps to PC code were written over it */
void mem_after_read(u32 addr, u32 size); /* call after a disc file is loaded: hooks up MEMORY.BIN / FMV.BIN */
typedef struct { u32 addr; void *fn; const char *name; u8 set; } FuncEntry; /* set: 0 main, 1 memory card screen, 2 movie player */
extern const FuncEntry func_table[];
void *native_at(u32 addr);
const char *name_at(u32 addr);

/* the PS1's 3D maths chip (gte.c) */
typedef struct { u32 d[32]; u32 c[32]; } Gte;
extern Gte gte;
void gte_op(u32 op);
u32 gte_mfc(int r); void gte_mtc(int r, u32 v);
u32 gte_cfc(int r); void gte_ctc(int r, u32 v);

/* a small PS1 processor (interp.c), used for testing against the original machine code */
u32 interp_call(u32 addr, const u32 *args, int nargs);
extern int interp_pure; /* 1: never jump into PC code */
extern u64 interp_steps;

/* graphics chip (gpu.c) */
extern u16 vram[512][1024];
void gpu_reset(void);
void gpu_gp0(const u32 *w, int n);
void gpu_draw_list(u32 addr);
typedef struct { int x, y, w, h, sx, sy, sw, sh, rgb24, on; } Display;
extern Display disp;
void gpu_present(void);
extern u32 gpu_polys;
#define NPADS 2

/* disc (cd.c) */
int cd_open(const char *path);
int cd_find(const char *path, u32 *lba, u32 *size);
int cd_read_user(u32 lba, void *buf, int sectors);
const u8 *cd_raw(u32 lba);
void cd_tick(void);
void mdec_size(int w, int h);
void event_fire(u32 cls, u32 spec);
void *card_font(int sjis);
extern int cd_running;

/* sound (spu.c, xa.c) */
void spu_tick(s16 *out, int frames);
void xa_sector(const u8 *raw);
void xa_mix(s32 *out, int frames);
void xa_flush(void);
extern int cd_vol_l, cd_vol_r, cd_serial_l, cd_serial_r, cd_mute;

/* time (time.c) */
void vblank_wait(void); /* wait for the next screen refresh (1/60 s) and do what the PS1 did at that moment */
void vblank_poll(void);
extern u32 vblank_count;
extern int in_critical;
extern void (*vsync_cb)(void);
extern void (*sound_tick_cb)(void);

/* what the computer has to supply (plat_sdl.c or plat_test.c) */
typedef struct { u16 buttons; u8 lx, ly, rx, ry; int connected, analog; } PadIn; /* buttons: PS1 layout, 1 = pressed */
int plat_init(void);
void plat_present(const u32 *rgb, int w, int h);
void plat_audio(const s16 *lr, int frames);
void plat_input(PadIn *p, int n);
void plat_rumble(int pad, int small, int big);
int plat_vblank_due(void); /* has the next 1/60 s started? */
void plat_sleep_to_vblank(void);
void die(const char *fmt, ...) __attribute__((noreturn));
void logf_(const char *fmt, ...);
#ifdef _WIN32
#define SYM(n) "_" n /* the name of a game function as the compiler writes it */
#else
#define SYM(n) n
#endif
#undef PSX
#define PSX(addr, name) name /* marks a replacement for the Sony routine at that address; port/build.py makes the list */
#endif
