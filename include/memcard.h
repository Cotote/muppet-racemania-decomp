/* memory card screen (BITS/MEMORY.BIN) - shared types */
#ifndef MEMCARD_H
#define MEMCARD_H
#include "common.h"
#include "names_memory.h"
typedef struct { short x, y, w, h; } RECT;

/* Sony's memory card file header (first 0x200 bytes of a save file) */
typedef struct {
    char magic[2];              /* 0x00 "SC" */
    u8 type;                    /* 0x02 0x10 + number of icon frames */
    u8 blocks;                  /* 0x03 */
    u16 title[32];              /* 0x04 Shift-JIS */
    char reserve[28];           /* 0x44 */
    u16 clut[16];               /* 0x60 */
    u8 icon[3][128];            /* 0x80 */
} CARD_HEADER;

/* one directory entry, as firstfile/nextfile fill it in */
typedef struct DIRENTRY {
    char name[20];
    int attr;
    int size;                   /* 0x18 */
    struct DIRENTRY *next;
    int head;
    char system[4];
} DIRENTRY;

typedef struct {                /* 0x20C bytes of progress and times */
    int times[74];
    s8 percent;                 /* 0x128 first number in the save title */
    s8 f129[3];
    int rest[56];
} SAVE_DATA;

typedef struct {
    CARD_HEADER hdr;
    int checksum;               /* 0x200 */
    SAVE_DATA data;             /* 0x204 */
    u8 pad[0x2000 - 0x410];
} SAVE_FILE;

typedef struct {
    u8 f0, f1;
    u8 changed[2];              /* 0x02 */
    u8 state[2];                /* 0x04 0 = card in, 1 = not checked, 2 = no card, 3 = directory read, 4 = unformatted */
    u8 noFiles[2];              /* 0x06 */
    int count[2];               /* 0x08 files on the card */
    int freeBlocks[2];          /* 0x10 */
    int tries[2];               /* 0x18 */
    int swEvent[4];             /* 0x20 done, error, timeout, new card */
    int swNew;                  /* 0x30 */
    int hwEvent[4];             /* 0x34 */
    u8 iconFrames;              /* 0x44 */
    int showIcons;              /* 0x48 */
    int iconX, iconY;           /* 0x4C */
    int clutX, clutY;           /* 0x54 */
    int gameFiles[2];           /* 0x5C */
    u8 isOurs[2][15];           /* 0x64 */
    SAVE_FILE file[2];          /* 0x84 */
    u16 clut[16];               /* 0x4084 */
    u8 icon[3][128];            /* 0x40A4 */
    CARD_HEADER header[2][16];  /* 0x4224 */
    DIRENTRY dir[2][16];        /* 0x8224 */
} CARD;
extern CARD *D_800B0DBC;
#endif
