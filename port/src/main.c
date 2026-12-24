/* Start-up: find the disc, load the program data from it, and run the game's own MainLoop. */
#include "port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
int MainLoop_800786B4(void) __asm__(
#ifdef _WIN32
    "_"
#endif
    "func_800786B4");
void patch_data(void);
void logf_(const char *f, ...) { static FILE *o; va_list v; if (!o) { o = getenv("MRM_LOG") ? fopen(getenv("MRM_LOG"), "w") : stderr; if (!o) o = stderr; } va_start(v, f); vfprintf(o, f, v); va_end(v); fflush(o); }
int game_start(const char *disc) {
    u32 lba, size; u8 *b;
    if (!cd_open(disc)) return 0;
    if (!cd_find("SLUS_012.37", &lba, &size)) return -1;
    b = malloc(size + 2048); cd_read_user(lba, b, (size + 2047) / 2048);
    gpu_reset();
    mem_load_exe(b, size); free(b);
    return 1;
}
void game_run(void) { MainLoop_800786B4(); }
