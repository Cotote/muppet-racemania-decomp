/* The disc: reads the player's own disc image (.chd, .bin, or a .cue naming it) and replaces Sony's CD library.
 * The image can also be stuck on the end of the program itself (see port/bundle.py). */
#include "port.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libchdr/chd.h>
static FILE *f; static u32 nsect; static int ssize, sub; /* sector size in the image; where the user data starts */
static u8 rawbuf[2352];
#define BCD(n) ((n) / 10 << 4 | (n) % 10)
#define UNBCD(n) (((n) >> 4) * 10 + ((n) & 15))
static chd_file *chd; static long part_at, part_size; /* where the image is inside the file */
static uint64_t part_len(void *p) { (void)p; return part_size; }
static size_t part_read(void *b, size_t s, size_t n, void *p) { (void)p; return fread(b, s, n, f); }
static int part_seek(void *p, int64_t o, int w) { (void)p; return fseek(f, w == SEEK_SET ? part_at + (long)o : w == SEEK_END ? part_at + part_size + (long)o : (long)o, w == SEEK_CUR ? SEEK_CUR : SEEK_SET); }
static int part_close(void *p) { (void)p; return 0; }
static const core_file_callbacks part = {part_len, part_read, part_close, part_seek};
static int frames; /* sectors in one packed block */
static const u8 *chd_sector(u32 lba) { /* the last few unpacked blocks are kept */
    static struct { u32 n; u8 *b; } c[8]; static int next; int i; u32 h = lba / frames;
    for (i = 0; i < 8; i++) if (c[i].b && c[i].n == h) return c[i].b + lba % frames * 2448;
    i = next; next = (next + 1) & 7;
    if (!c[i].b) c[i].b = malloc(chd_get_header(chd)->hunkbytes);
    c[i].n = h; if (chd_read(chd, h, c[i].b) != CHDERR_NONE) { logf_("disc image: block %u can't be read\n", h); memset(c[i].b, 0, chd_get_header(chd)->hunkbytes); }
    return c[i].b + lba % frames * 2448;
}
int cd_open(const char *path) {
    char b[1024]; size_t n = strlen(path); u8 h[16];
    if (chd) { chd_close(chd); chd = NULL; }
    if (f) { fclose(f); f = NULL; }
    if (n > 4 && (!strcmp(path + n - 4, ".cue") || !strcmp(path + n - 4, ".CUE"))) {
        FILE *c = fopen(path, "rb"); char l[1024], *q, *e; int ok = 0;
        if (!c) return 0;
        while (!ok && fgets(l, sizeof l, c)) if (strstr(l, "FILE") && (q = strchr(l, '"')) && (e = strchr(q + 1, '"'))) {
            const char *s = strrchr(path, '/'), *s2 = strrchr(path, '\\'); int k;
            if (s2 > s) s = s2;
            *e = 0; k = s ? (int)(s - path + 1) : 0;
            snprintf(b, sizeof b, "%.*s%s", k, path, q + 1); ok = 1;
        }
        fclose(c);
        if (!ok) return 0;
        path = b;
    }
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fread(h, 1, 16, f) != 16) { fclose(f); f = NULL; return 0; }
    part_at = 0; fseek(f, 0, SEEK_END); part_size = ftell(f);
    if (!memcmp(h, "MZ", 2)) { /* a program: is there a disc on the end of it? */
        u32 t[4]; fseek(f, part_size - 16, SEEK_SET);
        if (fread(t, 1, 16, f) != 16 || memcmp(t, "MRMDISC1", 8) || t[2] > (u32)part_size) { fclose(f); f = NULL; return 0; }
        part_at = part_size - 16 - t[2]; part_size = t[2]; fseek(f, part_at, SEEK_SET); if (fread(h, 1, 16, f) != 16) return 0;
    }
    if (!memcmp(h, "MComprHD", 8)) {
        const chd_header *k;
        if (chd_open_core_file_callbacks(&part, NULL, CHD_OPEN_READ, NULL, &chd) != CHDERR_NONE) { logf_("this .chd file can't be read\n"); chd = NULL; fclose(f); f = NULL; return 0; }
        k = chd_get_header(chd); frames = k->hunkbytes / 2448; nsect = k->totalhunks * frames; ssize = 2352; return 1;
    }
    if (!memcmp(h, "\0\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\0", 12)) { ssize = 2352; sub = 24; } else { ssize = 2048; sub = 0; }
    nsect = part_size / ssize;
    return 1;
}
const u8 *cd_raw(u32 lba) {
    if (lba >= nsect) { memset(rawbuf, 0, sizeof rawbuf); return rawbuf; }
    if (chd) { memcpy(rawbuf, chd_sector(lba), 2352); return rawbuf; }
    fseek(f, part_at + (long)lba * ssize, SEEK_SET);
    if (ssize == 2352) { if (fread(rawbuf, 1, 2352, f) != 2352) memset(rawbuf, 0, 2352); }
    else { memset(rawbuf, 0, 24); if (fread(rawbuf + 24, 1, 2048, f) != 2048) memset(rawbuf, 0, 2352); }
    return rawbuf;
}
int cd_read_user(u32 lba, void *buf, int n) { int i; for (i = 0; i < n; i++) memcpy((u8 *)buf + i * 2048, cd_raw(lba + i) + 24, 2048); return n; }

int cd_find(const char *path, u32 *lba, u32 *size) { /* walks the disc's folders */
    static u8 sec[2048]; u32 dl, dn; char part[64];
    cd_read_user(16, sec, 1);
    if (memcmp(sec + 1, "CD001", 5)) return 0;
    dl = *(u32 *)(sec + 156 + 2); dn = *(u32 *)(sec + 156 + 10);
    while (*path == '\\' || *path == '/') path++;
    for (;;) {
        int n = 0, last, found = 0; u32 s;
        while (*path && *path != '\\' && *path != '/' && n < 63) part[n++] = *path++;
        part[n] = 0; last = !*path; while (*path == '\\' || *path == '/') path++;
        for (s = 0; s < (dn + 2047) / 2048 && !found; s++) {
            int o = 0;
            cd_read_user(dl + s, sec, 1);
            while (o < 2048 && sec[o]) {
                int l = sec[o + 32], i; const char *nm = (char *)sec + o + 33;
                for (i = 0; i < l && i < n; i++) { char a = nm[i], b = part[i]; if (a >= 'a' && a <= 'z') a -= 32; if (b >= 'a' && b <= 'z') b -= 32; if (a != b) break; }
                if (i == l && (i == n || part[i] == ';')) found = 1;
                else if (i == n && nm[i] == ';') found = 1;
                if (found) { dl = *(u32 *)(sec + o + 2); dn = *(u32 *)(sec + o + 10); break; }
                o += sec[o];
            }
        }
        if (!found) return 0;
        if (last) { *lba = dl; *size = dn; return 1; }
    }
}
/* ---- the drive ---- */
static u32 pos; static int playing, mode_, ffile, fchan, video; static void (*ready_cb)(int, u8 *); static u8 cur[2352]; static int have, getoff;
int cd_running;
int cd_vol_l = 128, cd_vol_r = 128, cd_serial_l, cd_serial_r, cd_mute;
/* movies */
#define RING 4
static struct { u8 *data; u32 hdr[8]; int full, got, frame; } fr[RING]; static int fr_in, fr_out; static u32 frhead[8];
static void movie_reset(void) { int i; for (i = 0; i < RING; i++) { if (!fr[i].data) fr[i].data = malloc(0x40000); fr[i].full = fr[i].got = 0; fr[i].frame = -1; } fr_in = fr_out = 0; }
static void movie_sector(const u8 *d) {
    const u16 *h = (const u16 *)d; int i = h[2], n = h[3];
    if (h[0] != 0x160 || fr[fr_in].full || i >= 0x40000 / 2016) return;
    if (i == 0 || fr[fr_in].frame != *(int *)(d + 8)) { fr[fr_in].got = 0; fr[fr_in].frame = *(int *)(d + 8); if (i) return; }
    if (i != fr[fr_in].got) return;
    if (i == 0) memcpy(fr[fr_in].hdr, d, 32);
    memcpy(fr[fr_in].data + i * 2016, d + 32, 2016);
    if (++fr[fr_in].got == n) { fr[fr_in].full = 1; fr_in = (fr_in + 1) % RING; }
}
static void step(void) {
    const u8 *r; int sm;
    if (video && fr[fr_in].full) return; /* the game hasn't used the pictures yet: hold the disc */
    r = cd_raw(pos); sm = r[18]; pos++;
    if ((mode_ & 0x40) && (sm & 0x44) == 0x44) {
        if (!(mode_ & 8) || (r[16] == ffile && r[17] == fchan)) xa_sector(r);
        return;
    }
    if (video) { movie_sector(r + 24); return; }
    memcpy(cur, r, 2352); have = 1; getoff = 0;
    if (ready_cb) { static u8 res[8]; ready_cb(1, res); }
}
void cd_tick(void) { /* 150 sectors a second at double speed */
    static int frac; int n;
    cd_running = playing;
    if (!playing) return;
    frac += mode_ & 0x80 ? 150 : 75;
    for (n = frac / 60, frac %= 60; n > 0 && playing; n--) step();
}
static u32 loc2lba(const u8 *p) { return (UNBCD(p[0]) * 60 + UNBCD(p[1])) * 75 + UNBCD(p[2]) - 150; }
static int control(int com, const u8 *p) {
    switch (com) {
    case 0x02: case 0x15: case 0x16: if (p) pos = loc2lba(p); playing = 0; break;
    case 0x06: case 0x1B: if (p) pos = loc2lba(p); xa_flush(); playing = 1; video = 0; break;
    case 0x08: case 0x09: playing = 0; video = 0; break;
    case 0x0B: cd_mute = 1; break;
    case 0x0C: cd_mute = 0; break;
    case 0x0D: if (p) { ffile = p[0]; fchan = p[1]; } break;
    case 0x0E: if (p) mode_ = p[0]; break;
    }
    return 1;
}
int PSX(800A13B0, psx_CdInit)(void) { return 1; }
int PSX(800A15C8, psx_CdSetDebug)(int n) { (void)n; return 0; }
void *PSX(800A1698, psx_CdReadyCallback)(void (*fn)(int, u8 *)) { void *o = (void *)ready_cb; ready_cb = fn; return o; }
int PSX(800A16AC, psx_CdControl)(int com, const u8 *p, u8 *res) { if (res) memset(res, 0, 8); return control(com & 255, p); }
int PSX(800A17E8, psx_CdControlF)(int com, const u8 *p) { return control(com & 255, p); }
int PSX(800A191C, psx_CdControlB)(int com, const u8 *p, u8 *res) { if (res) memset(res, 0, 8); return control(com & 255, p); }
int PSX(800A1184, psx_CdSync)(int m, u8 *res) { (void)m; if (res) { memset(res, 0, 8); res[5] = 2; } return 2; } /* the movie player takes the start of the track (0:02:00) from here */
int PSX(800A1A68, psx_CdMix)(const u8 *v) { cd_vol_l = v[0]; cd_vol_r = v[2]; return 1; }
int PSX(800A1A88, psx_CdGetSector)(void *b, int words) { /* what comes first depends on the sector size chosen with Setmode */
    int o = (mode_ & 0x20 ? 12 : 24) + getoff, n = words * 4;
    if (o + n > 2352) n = 2352 - o;
    if (n > 0) memcpy(b, cur + o, n); getoff += words * 4; return 1;
}
u8 *PSX(800A1B0C, psx_CdIntToPos)(int i, u8 *p) { i += 150; p[2] = BCD(i % 75); i /= 75; p[1] = BCD(i % 60); p[0] = BCD(i / 60); return p; }
int PSX(800A1C10, psx_CdPosToInt)(const u8 *p) { return loc2lba(p); }
typedef struct { u8 loc[4]; u32 size; char name[16]; } CdlFILE;
CdlFILE *PSX(800A33F0, psx_CdSearchFile)(CdlFILE *o, const char *name) {
    u32 l, s; const char *b = strrchr(name, '\\');
    if (!cd_find(name, &l, &s)) {
        static int said; if (said++ < 20) logf_("file not on the disc: %s\n", name);
        vblank_poll(); return NULL;
    }
    psx_CdIntToPos(l, o->loc); o->size = s; strncpy(o->name, b ? b + 1 : name, 15); o->name[15] = 0;
    logf_("disc: %s (%u bytes)\n", name, s);
    return o;
}
int PSX(800A4460, psx_CdRead)(int n, u8 *buf, int m) {
    (void)m;
    playing = 0; video = 0;
    cd_read_user(pos, buf, n); pos += n;
    mem_after_read((u32)buf, n * 2048);
    return 1;
}
int PSX(800A45FC, psx_CdReadSync)(int m, u8 *r) { (void)m; if (r) r[0] = 2; return 0; }
/* ---- movies: the disc keeps running and hands over whole pictures ---- */
int PSX(800A4730, psx_CdRead2)(int m) { mode_ = m & 255; movie_reset(); xa_flush(); video = 1; playing = 1; return 1; }
void PSX(800A47E0, psx_StUnSetRing)(void) { playing = 0; video = 0; }
void PSX(800A4840, psx_StClear)(void) {}
void PSX(800A1130, psx_StSetRing)(void *p, int n) { (void)p; (void)n; }
void PSX(800A49B0, psx_StSetStream)(int m, int s, int e, void *a, void *b) { (void)m; (void)s; (void)e; (void)a; (void)b; }
int PSX(800A4B30, psx_StGetNext)(u32 **addr, u32 **hdr) {
    if (!fr[fr_out].full) { if (!playing) return 1; vblank_wait(); if (!fr[fr_out].full) return 1; }
    *addr = (u32 *)fr[fr_out].data; memcpy(frhead, fr[fr_out].hdr, 32); *hdr = frhead;
    mdec_size(((u16 *)frhead)[8], ((u16 *)frhead)[9]);
    return 0;
}
int PSX(800A4A40, psx_StFreeRing)(u32 *p) { (void)p; fr[fr_out].full = 0; fr[fr_out].frame = -1; fr_out = (fr_out + 1) % RING; return 0; }
int PSX(800A4C10, psx_StCdInterrupt)(void) { return 0; }
