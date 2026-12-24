/* Controllers, and memory cards kept as ordinary 128 KB card files (card1.mcr, card2.mcr; emulators can read the same files). */
#include "port.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* ---- controllers ---- */
static u8 *pbuf[NPADS]; static const u8 *act[NPADS]; static PadIn pads[NPADS];
void pads_update(void) {
    int i;
    plat_input(pads, NPADS);
    for (i = 0; i < NPADS; i++) {
        u8 *b = pbuf[i]; PadIn *p = &pads[i];
        if (!b) continue;
        if (!p->connected) { b[0] = 0xFF; continue; }
        b[0] = 0; b[1] = p->analog ? 0x73 : 0x41; *(u16 *)(b + 2) = ~p->buttons;
        b[4] = p->rx; b[5] = p->ry; b[6] = p->lx; b[7] = p->ly;
        if (act[i] && p->analog) plat_rumble(i, act[i][0], act[i][1]);
    }
}
void PSX(800A7BC0, psx_PadInitDirect)(u8 *a, u8 *b) { int i; for (i = 0; i < NPADS; i++) { pbuf[i] = a + i * (b - a); pbuf[i][0] = 0xFF; } }
void PSX(800A5720, psx_PadStartCom)(void) {}
void PSX(800A5740, psx_PadStopCom)(void) {}
int PSX(800A57AC, psx_PadGetState)(int port) { PadIn *p = &pads[port >> 4 & (NPADS - 1)]; return !p->connected ? 0 : p->analog ? 6 : 2; }
int PSX(800A5878, psx_PadInfoMode)(int port, int term, int off) {
    static const int id[2] = {4, 7}; PadIn *p = &pads[port >> 4 & (NPADS - 1)];
    if (!p->connected || !p->analog) return 0;
    if (term == 4) return off < 0 ? 2 : off < 2 ? id[off] : 0;
    if (term == 3) return 1;
    return 7;
}
int PSX(800A5AEC, psx_PadSetActAlign)(int port, const u8 *a) { (void)port; (void)a; return 1; }
int PSX(800A5B24, psx_PadSetMainMode)(int port, int off, int lock) { (void)port; (void)off; (void)lock; return 1; }
void PSX(800A5B6C, psx_PadSetAct)(int port, const u8 *a, int n) { (void)n; act[port >> 4 & (NPADS - 1)] = a; }

/* ---- memory cards ---- */
#define SW 0xF4000001u
#define HW 0xF0000011u
static u8 card[2][0x20000]; static u8 loaded[2]; char card_dir[1024] = "";
static struct { int used, c, first, size, pos, mode; } fd[16];
static u8 *frame(int c, int n) { return card[c] + n * 128; }
static void sum(u8 *f) { int i; u8 x = 0; for (i = 0; i < 127; i++) x ^= f[i]; f[127] = x; }
static void save(int c) { char n[1100]; FILE *f; snprintf(n, sizeof n, "%scard%d.mcr", card_dir, c + 1); f = fopen(n, "wb"); if (f) { fwrite(card[c], 1, 0x20000, f); fclose(f); } else logf_("could not write %s\n", n); }
static void wipe(int c) {
    int i; memset(card[c], 0, 0x20000);
    memcpy(frame(c, 0), "MC", 2); sum(frame(c, 0));
    for (i = 1; i < 16; i++) { u8 *f = frame(c, i); f[0] = 0xA0; f[8] = f[9] = 0xFF; sum(f); }
    for (i = 16; i < 36; i++) { u8 *f = frame(c, i); memset(f, 0xFF, 4); f[8] = f[9] = 0xFF; sum(f); }
    memcpy(frame(c, 63), frame(c, 0), 128);
}
static void load(int c) {
    char n[1100]; FILE *f;
    if (loaded[c]) return;
    loaded[c] = 1; snprintf(n, sizeof n, "%scard%d.mcr", card_dir, c + 1); f = fopen(n, "rb");
    if (!f || fread(card[c], 1, 0x20000, f) != 0x20000 || memcmp(card[c], "MC", 2)) wipe(c);
    if (f) fclose(f);
}
static int device(const char **p) { int c = 0; const char *s = *p; if (!strncmp(s, "bu", 2)) { c = s[2] == '1'; s = strchr(s, ':'); *p = s ? s + 1 : *p + strlen(*p); } load(c); return c; }
static int lookup(int c, const char *n) { int i; for (i = 1; i < 16; i++) if (frame(c, i)[0] == 0x51 && !strncmp((char *)frame(c, i) + 10, n, 20)) return i; return 0; }
static u8 *at(int c, int first, int pos) { int b = first; while (pos >= 0x2000) { b = *(u16 *)(frame(c, b) + 8) + 1; pos -= 0x2000; if (b < 1 || b > 15) return NULL; } return card[c] + b * 0x2000 + pos; }
int PSX(800991A0, psx_open)(const char *n, u32 m) {
    int c = device(&n), i, k, b = lookup(c, n);
    if (m & 0x200) {
        int need = m >> 16, blk[15], got = 0;
        if (b) return -1;
        for (i = 1; i < 16 && got < need; i++) if ((frame(c, i)[0] & 0xF0) == 0xA0) blk[got++] = i;
        if (got < need || !need) return -1;
        for (k = 0; k < need; k++) {
            u8 *f = frame(c, blk[k]); memset(f, 0, 128);
            f[0] = k == 0 ? 0x51 : k == need - 1 ? 0x53 : 0x52; *(u16 *)(f + 8) = k == need - 1 ? 0xFFFF : blk[k + 1] - 1;
            if (k == 0) { *(u32 *)(f + 4) = need * 0x2000; strncpy((char *)f + 10, n, 20); }
            sum(f);
        }
        save(c); b = blk[0];
    }
    if (!b) return -1;
    for (i = 0; i < 16; i++) if (!fd[i].used) { fd[i].used = 1; fd[i].c = c; fd[i].first = b; fd[i].size = *(u32 *)(frame(c, b) + 4); fd[i].pos = 0; fd[i].mode = m; return i; }
    return -1;
}
static int xfer(int h, u8 *p, int n, int wr) {
    int k = n;
    if (h < 0 || h > 15 || !fd[h].used) return -1;
    if (fd[h].pos + n > fd[h].size) return -1;
    while (n > 0) { int l = 0x2000 - (fd[h].pos & 0x1FFF); u8 *q = at(fd[h].c, fd[h].first, fd[h].pos); if (l > n) l = n; if (!q) return -1; if (wr) memcpy(q, p, l); else memcpy(p, q, l); p += l; n -= l; fd[h].pos += l; }
    if (wr) save(fd[h].c);
    event_fire(SW, 4); event_fire(HW, 4); return k;
}
int PSX(800991B0, psx_read)(int h, u8 *p, int n) { return xfer(h, p, n, 0); }
int PSX(800991C0, psx_write)(int h, u8 *p, int n) { return xfer(h, p, n, 1); }
int PSX(800991D0, psx_close)(int h) { if (h >= 0 && h < 16) fd[h].used = 0; return h; }
int PSX(800991E0, psx_format)(const char *n) { int c = device(&n); wipe(c); save(c); return 1; }
int PSX(80099200, psx_erase)(const char *n) {
    int c = device(&n), b = lookup(c, n);
    if (!b) return 0;
    while (b > 0 && b < 16) { u8 *f = frame(c, b); int nx = *(u16 *)(f + 8); f[0] = 0xA0 | (f[0] & 15); sum(f); if (nx == 0xFFFF) break; b = nx + 1; }
    save(c); return 1;
}
typedef struct DIRENTRY { char name[20]; int attr, size; struct DIRENTRY *next; int head; char system[4]; } DIRENTRY;
static int dc, dn; static char pat[24];
DIRENTRY *PSX(800991F0, psx_nextfile)(DIRENTRY *d) {
    int k;
    for (; dn < 16; dn++) {
        const u8 *f = frame(dc, dn);
        if (f[0] != 0x51) continue;
        for (k = 0; pat[k] && pat[k] != '*'; k++) if (pat[k] != '?' && pat[k] != (char)f[10 + k]) break;
        if (pat[k] && pat[k] != '*') continue;
        memset(d, 0, sizeof *d); memcpy(d->name, f + 10, 20); d->size = *(u32 *)(f + 4); d->attr = 0x50; d->head = dn; dn++; return d;
    }
    return NULL;
}
DIRENTRY *PSX(800993B0, psx_firstfile)(const char *n, DIRENTRY *d) { dc = device(&n); strncpy(pat, n, 23); dn = 1; return psx_nextfile(d); }
void PSX(800E8C78, psx_bu_init)(void) {}
void PSX(800E8D08, psx_InitCARD)(int v) { (void)v; }
void PSX(800E8D74, psx_StartCARD)(void) {}
void PSX(800E8DAC, psx_StopCARD)(void) {}
void PSX(800E8CA8, psx_new_card)(void) {}
int PSX(800E8C88, psx_card_info)(int ch) { load(ch >> 4 & 1); event_fire(SW, 4); return 1; }
int PSX(800E8C98, psx_card_load)(int ch) { load(ch >> 4 & 1); event_fire(SW, 4); return 1; }
int PSX(800E8CB8, psx_card_clear)(int ch) { (void)ch; event_fire(HW, 4); return 1; }
int PSX(80099210, psx_Krom2RawAdd)(int sjis) { void *p = card_font(sjis); return p ? (int)p : -1; }
#include "letters.h"
void *card_font(int s) { /* wide Japanese-code letters, digits and signs; anything else is left blank */
    static const struct { u16 code; char ch; } sign[] = {{0x8143, ','}, {0x8144, '.'}, {0x8146, ':'}, {0x8147, ';'}, {0x8148, '?'}, {0x8149, '!'}, {0x8151, '_'}, {0x815E, '/'}, {0x8166, '\''}, {0x8169, '('}, {0x816A, ')'}, {0x817B, '+'}, {0x817C, '-'}, {0x8181, '='}, {0x8193, '%'}, {0x8194, '#'}, {0x8195, '&'}, {0x8196, '*'}, {0x8197, '@'}};
    int c = ' ', i; s &= 0xFFFF;
    if (s >= 0x824F && s <= 0x8258) c = '0' + s - 0x824F; else if (s >= 0x8260 && s <= 0x8279) c = 'A' + s - 0x8260; else if (s >= 0x8281 && s <= 0x829A) c = 'a' + s - 0x8281;
    else for (i = 0; i < (int)(sizeof sign / sizeof *sign); i++) if (sign[i].code == s) c = sign[i].ch;
    return (void *)letters[c - 32];
}
