/* movie player (FMV/FMV.BIN) - shared types */
#ifndef FMV_H
#define FMV_H
#include "common.h"
#include "names_fmv.h"
typedef struct { short x, y, w, h; } RECT;

/* ---- Malloc.c: small memory manager ---- */
#define BLOCK_FREE  0x46524545      /* 'FREE' */
#define BLOCK_USED  0x414C4F43      /* 'ALOC' */
typedef struct BLOCK {
    u32 magic;
    int size;
    struct BLOCK *prev, *next;          /* neighbours in memory */
    struct BLOCK *prevFree, *nextFree;  /* neighbours in the free list */
} BLOCK;
typedef struct {
    int size;
    int avail;
    BLOCK *list[32];                    /* free blocks, one list per power of two */
} HEAP;

/* ---- iso9660.c: reads files off the disc ---- */
typedef struct {
    int fd;                     /* 1-16, 0 = not in use */
    int loc;                    /* first sector */
    int size;                   /* bytes */
    int pos;                    /* next sector to read */
} ISOFILE;
typedef struct { u8 minute, second, sector, track; } CdlLOC;

/* ---- movie.c: movie decoding (after Sony's sample player) ---- */
typedef struct {
    u32 *vlcbuf[2];             /* 0x00 */
    int vlcid;                  /* 0x08 */
    u16 *imgbuf;                /* 0x0C one strip of picture */
    RECT rect[2];               /* 0x10 where the two frames go in video memory */
    int rectid;                 /* 0x20 */
    RECT slice;                 /* 0x24 the strip being drawn */
    int isdone;                 /* 0x2C */
} DECENV;
#define PPW             D_80160084                              /* 2 = 16-bit picture, 3 = 24-bit */
#define bound(val, n)   ((((val) - 1) / (n) + 1) * (n))         /* rounds up to a multiple of n */
#endif
