/* The game's memory, laid out as on the PS1. C variables live at their original addresses (the build turns D_800B0D3C into the
 * plain address 0x800B0D3C), so the starting values come straight from the player's own disc and nothing has to be converted.
 * Pointers to functions in that data still hold PS1 addresses; a jump to the PC version is written at each of them. */
#include "port.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
static void *map_at(u32 a, u32 n) { return VirtualAlloc((void *)a, n, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); }
#else
#include <sys/mman.h>
static void *map_at(u32 a, u32 n) {
    void *p = mmap((void *)a, n, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}
#endif
#define OVERLAY 0x800E3DD8u
static u8 *orig; /* copy of the 2 MB as loaded */

void mem_init(void) {
    if (map_at(RAM_BASE, RAM_SIZE) != (void *)RAM_BASE) die("Could not get memory at the address the game needs. Restart the PC and try again.");
    if (map_at(SCRATCH, 0x10000) != (void *)SCRATCH) die("Could not get the small memory block the game needs. Restart the PC and try again.");
    orig = calloc(1, 0x200000);
}

static void put_jump(u32 at, void *fn) {
    u8 *p = (u8 *)at;
    p[0] = 0xE9;
    *(u32 *)(p + 1) = (u32)fn - (at + 5);
}
static int cur_set; /* which of the two extra program files is in memory */

static void hook(int set) {
    const FuncEntry *f;
    for (f = func_table; f->addr; f++)
        if (f->set == set) put_jump(f->addr, f->fn);
}
void mem_load_exe(const u8 *exe, u32 size) {
    u32 dst, n;
    if (size < 0x800 || memcmp(exe, "PS-X EXE", 8)) die("The game program on this disc is not in the expected form.");
    dst = *(u32 *)(exe + 0x18); n = *(u32 *)(exe + 0x1C);
    if (n > size - 0x800) n = size - 0x800;
    memcpy((void *)dst, exe + 0x800, n);
    memcpy(orig + (dst & 0x1FFFFF), exe + 0x800, n);
    hook(0);
}
const u8 *mem_original(u32 a) { return orig + (a & 0x1FFFFF); }

void mem_after_read(u32 a, u32 n) {
    if (a <= OVERLAY && a + n > OVERLAY && *(u32 *)OVERLAY != 0) {
        /* the two files are told apart by size: MEMORY.BIN is 21 KB, FMV.BIN 508 KB */
        cur_set = n > 0x10000 ? 2 : 1;
        memcpy(orig + (OVERLAY & 0x1FFFFF), (void *)OVERLAY, a + n - OVERLAY);
        hook(cur_set);
    }
}
void *native_at(u32 a) {
    static void **tab[3];
    int s, i;
    if (!tab[0]) {
        const FuncEntry *f;
        for (i = 0; i < 3; i++) tab[i] = calloc(0x80000, sizeof(void *));
        for (f = func_table; f->addr; f++) tab[f->set][(f->addr & 0x1FFFFF) >> 2] = f->fn;
    }
    s = a >= OVERLAY && a < 0x80200000 ? cur_set : 0;
    return a >= RAM_BASE && a < 0x80200000 ? tab[s][(a & 0x1FFFFF) >> 2] : NULL;
}
const char *name_at(u32 a) {
    const FuncEntry *f;
    for (f = func_table; f->addr; f++) if (f->addr == a) return f->name;
    return "?";
}
