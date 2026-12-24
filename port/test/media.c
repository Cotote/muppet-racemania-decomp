/* Decodes a movie copied off the disc (raw sectors) with the port's code, to compare with another decoder such as ffmpeg. */
#include "../src/port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int psx_DecDCTvlc(const u16 *, u32 *); void psx_DecDCTin(u32 *, int); void psx_DecDCTout(void *, int); void psx_DecDCToutCallback(void (*)(void));
static u8 *strip; static FILE *fv; static u8 pic[320 * 240 * 3]; static int sn;
static void cb(void) { int x, y; for (y = 0; y < 240; y++) for (x = 0; x < 48; x++) pic[y * 960 + sn * 48 + x] = strip[y * 48 + x]; if (++sn < 20) psx_DecDCTout(strip, 48 * 240 / 4); }
int run_media(const char *f) {
    FILE *i = fopen(f, "rb"), *a = fopen("/tmp/our.pcm", "wb"); static u8 s[2352], fr[0x40000]; static u32 key[4]; static s32 mix[4096]; int n = 0, got = 0; strip = malloc(48 * 256); fv = fopen("/tmp/our.rgb", "wb");
    psx_DecDCToutCallback(cb); cd_vol_l = cd_vol_r = 128; cd_serial_l = cd_serial_r = 127; cd_mute = 0;
    while (fread(s, 1, 2352, i) == 2352) {
        if ((s[18] & 0x44) == 0x44) { int k; s16 o[2]; xa_sector(s); for (;;) { memset(mix, 0, 8); extern int xa_one(s16 *); if (!xa_one(o)) break; for (k = 0; k < 1; k++) fwrite(o, 2, 1, a); } continue; }
        if (*(u16 *)(s + 24) != 0x160) continue;
        { int c = *(u16 *)(s + 28), t = *(u16 *)(s + 30); if (c == 0) got = 0; memcpy(fr + c * 2016, s + 56, 2016); if (++got == t) { mdec_size(320, 240); psx_DecDCTvlc((u16 *)fr, key); psx_DecDCTin(key, 3); sn = 0; psx_DecDCTout(strip, 48 * 240 / 4); if (n < 200) fwrite(pic, 1, sizeof pic, fv); n++; } }
    }
    fclose(a); fclose(fv); printf("%d pictures\n", n); return 0;
}
