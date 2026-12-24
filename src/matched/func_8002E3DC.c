#include "names.h"
/* InitTrackData - track/level data setup after loading.
 * Resets race globals, then walks the loaded level file (D_800B0EE8): registers its point-list
 * chunks (path chunks get their points shrunk to shorts and a surface normal via the GTE helpers),
 * relocates the two object lists (offsets -> pointers) and builds a rotation(+scale) matrix per
 * object, computes zone bounding boxes, and fills the placement table at D_800B0EE8 + arg1.
 * Returns the number of bytes used in that table.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 * verify.py: EXACT InitTrackData: all 4432 bytes identical at 0x8002E3DC
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { int vx, vy, vz, pad; } VECTOR;

typedef struct { int x, y, z; } Vec3;
typedef struct { short x, y, z, nx, ny, nz; } SRec;
typedef union { Vec3 i; SRec s; } Rec;
typedef struct { short count; short type; Rec r[1]; } Chunk;

typedef struct { VECTOR a, b, out; } Scratch;
#define SCR ((Scratch *)0x1F800200)

typedef struct { int minx, miny, minz, maxx, maxy, maxz; int dist; Chunk *chunk; char *data; } Zone;

typedef struct { Vec3 pos; short rot[3]; u8 unk12; u8 pad13; char *p14; char *p18; } ObjA;
typedef struct { Vec3 pos; short rot[3]; short scale[3]; u8 unk18; u8 pad19[3]; char *p1C; char *p20; } ObjB;

typedef struct {
    short m[3][3];
    short pad12;
    void *obj;
    int unk18;
    int unk1C;
    short unk20;
    short pad22, pad24;
    u8 unk26, unk27;
} Inner;

typedef struct { u8 pad[0xC]; u16 unkC; u8 flags; u8 padF; Inner *inner; } Item;
typedef struct { int count; Item *items[1]; } ItemList;

typedef struct { Vec3 pos; short scale[3]; short flags; short rot[3]; short pad; } Placed;

typedef struct { u8 unk0, unk1, unk2, unk3; short x, y, w, h; } DispInfo;

int D_800B0A6C;
int D_800B0B18;
int D_800B0B2C;
int D_800B0B64;
int D_800B0BB0;
int D_800B0BC8;
int D_800B0BE4;
Placed *D_800B0C1C;
int D_800B0C24;
ItemList *gObjects;
int D_800B0C2C;
int D_800B0C44;
int D_800B0C6C;
int D_800B0C74;
int D_800B0CB8[1];   /* declared as an array: as a plain scalar, sched1 moves its store and registers change */
int D_800B0CCC;
int gDrawDistance;
int D_800B0DA0;
int D_800B0DF0;
int D_800B0DF4;
int D_800B0E14;
int D_800B0E3C;
int D_800B0E6C;
int D_800B0E90;
char *D_800B0EE8;
Item *D_800B0F00;
int D_800B0F1C;
Item *D_800B0FB4;

extern short gEvent;
extern int D_800B0C34;
extern s8 gSplitScreen;
extern short *D_800B0D20;
extern short *D_800B0E2C;
extern s8 D_800B0E38;
extern int gCourse;
extern short D_800B4998;
extern short D_800B499A;
extern DispInfo D_800BBC38;
extern Chunk *D_800D1C48[];
extern short D_800D4C68[];
extern u8 D_800D6C90[][32];
extern Zone D_800E3478[24];
extern int D_800E382C, D_800E3830, D_800E3A44, D_800E3A48;

extern void func_8001F54C(short *, Inner *);
extern short CountObjectPolys(Item *);
extern void SetDrawDistance(int);
extern void BuildDepthTables(int);
extern void ResetCameraZones(int);
extern void VectorNormal(VECTOR *, VECTOR *);
extern void OuterProduct0(VECTOR *, VECTOR *, VECTOR *);

#define C ((Chunk *)p)
int abs(int);

int InitTrackData(int arg0, int arg1) {
    short arr[1];
    int i;
    int j;
    short idx;
    char *p;
    Item *q;
    Inner *m;
    ObjA *oa;
    ObjB *ob;
    Rec *r;
    Rec *last;
    Placed *t;
    int flag;
    Scratch *sc;
    int type;
    int k;

    D_800B0D20 = D_800D4C68;
    D_800B0E2C = &D_800D4C68[0x709];
    for (k = 0; k < 0x708;) {
        D_800D4C68[k] = (k + 1) * 13;
        k++;
    }
    sc = SCR;
    D_800D4C68[0x708] = 0;
    D_800B4998 = 0;
    D_800B499A = 0x2EE0;
    D_800B0DF4 = 0;
    D_800B0DA0 = 0;
    D_800B0B64 = 0;
    D_800B0E90 = 0;
    D_800B0DF0 = 0;
    D_800B0C2C = 0;
    if (gCourse == 29 || gCourse == 30 || gEvent == 3 || D_800B0E38 >= 7) {
        D_800B0F1C = 0x4000;
        D_800B0C44 = 0x4000;
    } else if (gSplitScreen != 0) {
        D_800B0F1C = 0;
        D_800B0C44 = 0xC00;
    } else {
        D_800B0F1C = 0xC00;
        D_800B0C44 = 0xF80;
    }
    D_800B0B2C = -1;
    D_800B0BE4 = 0;
    D_800B0DA0 = 0;
    D_800B0B64 = 0;
    D_800B0CCC = 0;
    D_800B0E14 = 0;
    D_800E382C = 0x200;
    D_800E3830 = 0xF0;
    D_800E3A44 = 0x200;
    D_800E3A48 = 0xF0;
    SetDrawDistance(0);
    BuildDepthTables(gDrawDistance);
    D_800B0C24 = 1;
    D_800B0E3C = 0x244;
    D_800B0C6C = 0;
    D_800B0C74 = 0;
    D_800B0CB8[0] = 0;
    D_800B0A6C = 0xC00;
    D_800B0B18 = 0;
    D_800B0C34 = 0;
    p = D_800B0EE8;
    for (j = 0; j < 24; j++) {
        D_800E3478[j].chunk = 0;
    }
    for (i = 0; i < 1; i++) {
        arr[i] = 0;
    }
    idx = 0x41;
    D_800B0E6C = -1;
    i = *(int *)p;
    p += 4;
    for (; i > 0; i--) {
        type = C->type;
        if (type < 0) {
            D_800D1C48[-type] = C;
            p += ((C->count * 3 + 1) / 2) * 4 + 0x10;
        } else {
            if (type == 0x40) {
                /* zone marker: remember it, bounds are computed further down */
                D_800E3478[D_800B0C34].chunk = C;
                D_800B0C34++;
                goto plain;
            } else if (type > 0x40) {
                /* path chunk: register it and work out its surface normal */
                D_800D1C48[idx] = C;
                D_800B0CB8[0] = 1;
                type = (int)D_800D1C48[idx] + C->count * 12;   /* end of the point list */
                r = (Rec *)(type - 8);                          /* last point */
                type = 0;   /* the original reuses `type` as scratch here; this kills it so CSE keeps r */
                if (D_800B0E6C < r->i.y) {
                    D_800B0E6C = r->i.y;
                }
                D_800D6C90[r->i.x][arr[r->i.x]] = idx;
                D_800D6C90[r->i.x][arr[r->i.x] + 1] = r->i.y;
                arr[r->i.x] += 2;
                r = D_800D1C48[idx]->r;
                for (j = 0; j < C->count; j++) {
                    last = r++;
                    last->s.x = last->i.x >> 2;
                    last->s.y = last->i.y >> 2;
                    last->s.z = last->i.z >> 2;
                }
                sc->a.vx = (D_800D1C48[idx]->r[1].s.x - D_800D1C48[idx]->r[0].s.x) / 4;
                sc->a.vy = (D_800D1C48[idx]->r[1].s.y - D_800D1C48[idx]->r[0].s.y) / 4;
                sc->a.vz = (D_800D1C48[idx]->r[1].s.z - D_800D1C48[idx]->r[0].s.z) / 4;
                sc->b.vx = (D_800D1C48[idx]->r[2].s.x - D_800D1C48[idx]->r[0].s.x) / 4;
                sc->b.vy = (D_800D1C48[idx]->r[2].s.y - D_800D1C48[idx]->r[0].s.y) / 4;
                sc->b.vz = (D_800D1C48[idx]->r[2].s.z - D_800D1C48[idx]->r[0].s.z) / 4;
                OuterProduct0(&sc->b, &sc->a, &sc->out);
                while (abs(sc->out.vx) > 0x4000 || abs(sc->out.vy) > 0x4000 || abs(sc->out.vz) > 0x4000) {
                    sc->out.vx >>= 2;
                    sc->out.vy >>= 2;
                    sc->out.vz >>= 2;
                }
                VectorNormal(&sc->out, &sc->out);
                last = D_800D1C48[idx]->r;
                last->s.nx = *(short *)&sc->out.vx;   /* original reads the low halves (lhu) */
                last->s.ny = *(short *)&sc->out.vy;
                last->s.nz = *(short *)&sc->out.vz;
                idx++;
            } else {
                D_800D1C48[type] = C;
            }
            if (C->type == 0x3F) {
                p += C->count * 16 + 4;
            } else {
plain:
                p += C->count * 12 + 4;
            }
        }
    }
    for (i = 0; i < 1; i++) {
        D_800D6C90[i][arr[i]] = 0xFF;
        D_800D6C90[i][arr[i] + 1] = 0xFF;
    }
    D_800B0E6C++;
    p += *(int *)p * 128 + 4;
    D_800B0F00 = (Item *)p;
    for (q = (Item *)p; q->flags != 0; q++) {
    }
    p = (char *)(q + 1);
    gObjects = (ItemList *)p;
    p = (char *)D_800B0F00;   /* p (s0) carries the list start, as in the original */
    D_800B0BC8 = 0;
    t = (Placed *)(D_800B0EE8 + arg1);
    m = (Inner *)((char *)t + (gObjects->count + 1) * sizeof(Placed));
    D_800B0C1C = t;
    for (q = (Item *)p; q->flags != 0; q++) {
        D_800B0BC8++;
        if (q->flags & 0x80) {
            q->flags = (q->flags | 0x50) - 0x10;
            q->unkC &= 0x7FFF;
        }
        if (!(q->flags & 8)) {
            q->inner = (Inner *)((char *)q->inner + (int)D_800B0EE8);
            oa = (ObjA *)q->inner;
            oa->p14 += (int)D_800B0EE8;
            if (q->flags & 0x20) {
                q->flags |= 0x40;
                oa->p18 += (int)D_800B0EE8;
            }
            func_8001F54C(oa->rot, m);
            m->obj = oa;
            m->unk18 = 0;
            m->unk1C = 0;
            q->inner = m;
            m->unk20 = CountObjectPolys(q);
            m++;
            oa->unk12 &= 0xF;
        } else {
            q->inner = (Inner *)((char *)q->inner + (int)D_800B0EE8);
            ob = (ObjB *)q->inner;
            ob->p1C += (int)D_800B0EE8;
            if (q->flags & 0x20) {
                q->flags |= 0x40;
                ob->p20 += (int)D_800B0EE8;
            }
            func_8001F54C(ob->rot, m);
            m->m[0][0] = m->m[0][0] * ob->scale[0] / 4096;
            m->m[1][0] = m->m[1][0] * ob->scale[0] / 4096;
            m->m[2][0] = m->m[2][0] * ob->scale[0] / 4096;
            m->m[0][1] = m->m[0][1] * ob->scale[1] / 4096;
            m->m[1][1] = m->m[1][1] * ob->scale[1] / 4096;
            m->m[2][1] = m->m[2][1] * ob->scale[1] / 4096;
            m->m[0][2] = m->m[0][2] * ob->scale[2] / 4096;
            m->m[1][2] = m->m[1][2] * ob->scale[2] / 4096;
            m->m[2][2] = m->m[2][2] * ob->scale[2] / 4096;
            m->obj = ob;
            m->unk18 = 0;
            m->unk1C = 0;
            q->inner = m;
            m->unk20 = CountObjectPolys(q);
            m++;
            ob->unk18 &= 0xF;
        }
    }
    p = (char *)(q + 1);
    gObjects = (ItemList *)p;
    p += gObjects->count * 4 + 8;
    D_800B0FB4 = (Item *)p;
    for (q = (Item *)p; q->flags != 0; q++) {
        D_800B0BC8++;
        if (q->flags & 0x80) {
            q->flags = (q->flags | 0x50) - 0x10;
        }
        m->unk26 = 0;
        m->unk27 = 0;
        m->unk18 = 0;
        m->unk1C = 0;
        if (!(q->flags & 8)) {
            q->inner = (Inner *)((char *)q->inner + (int)D_800B0EE8);
            oa = (ObjA *)q->inner;
            oa->p14 += (int)D_800B0EE8;
            if (q->flags & 0x20) {
                q->flags |= 0x40;
                oa->p18 += (int)D_800B0EE8;
            }
            func_8001F54C(oa->rot, m);
            m->obj = oa;
            q->inner = m;
            m->unk20 = CountObjectPolys(q);
            m++;
            oa->unk12 &= 0xF;
        } else {
            q->inner = (Inner *)((char *)q->inner + (int)D_800B0EE8);
            ob = (ObjB *)q->inner;
            ob->p1C += (int)D_800B0EE8;
            if (q->flags & 0x20) {
                q->flags |= 0x40;
                ob->p20 += (int)D_800B0EE8;
            }
            func_8001F54C(ob->rot, m);
            m->m[0][0] = m->m[0][0] * ob->scale[0] / 4096;
            m->m[1][0] = m->m[1][0] * ob->scale[0] / 4096;
            m->m[2][0] = m->m[2][0] * ob->scale[0] / 4096;
            m->m[0][1] = m->m[0][1] * ob->scale[1] / 4096;
            m->m[1][1] = m->m[1][1] * ob->scale[1] / 4096;
            m->m[2][1] = m->m[2][1] * ob->scale[1] / 4096;
            m->m[0][2] = m->m[0][2] * ob->scale[2] / 4096;
            m->m[1][2] = m->m[1][2] * ob->scale[2] / 4096;
            m->m[2][2] = m->m[2][2] * ob->scale[2] / 4096;
            m->obj = ob;
            q->inner = m;
            m->unk20 = CountObjectPolys(q);
            m++;
            ob->unk18 &= 0xF;
        }
    }
    p = D_800B0EE8 + arg1;
    flag = 0;
    if (((int *)p)[-1] != -1) {
        p -= ((int *)p)[-1];
        for (i = 0; i < D_800B0C34; i++) {
            int dx, dy, dz;
            D_800E3478[i].minx = 0x7FFFFFFF;
            D_800E3478[i].miny = 0x7FFFFFFF;
            D_800E3478[i].minz = 0x7FFFFFFF;
            D_800E3478[i].maxx = 0x80000000;
            D_800E3478[i].maxy = 0x80000000;
            D_800E3478[i].maxz = 0x80000000;
            for (j = 0; j < 2; j++) {
                if (D_800E3478[i].chunk->r[j].i.x < D_800E3478[i].minx) D_800E3478[i].minx = D_800E3478[i].chunk->r[j].i.x;
                if (D_800E3478[i].chunk->r[j].i.y < D_800E3478[i].miny) D_800E3478[i].miny = D_800E3478[i].chunk->r[j].i.y;
                if (D_800E3478[i].chunk->r[j].i.z < D_800E3478[i].minz) D_800E3478[i].minz = D_800E3478[i].chunk->r[j].i.z;
                if (D_800E3478[i].chunk->r[j].i.x > D_800E3478[i].maxx) D_800E3478[i].maxx = D_800E3478[i].chunk->r[j].i.x;
                if (D_800E3478[i].chunk->r[j].i.y > D_800E3478[i].maxy) D_800E3478[i].maxy = D_800E3478[i].chunk->r[j].i.y;
                if (D_800E3478[i].chunk->r[j].i.z > D_800E3478[i].maxz) D_800E3478[i].maxz = D_800E3478[i].chunk->r[j].i.z;
            }
            dx = (D_800E3478[i].maxx - D_800E3478[i].minx) >> 5;
            dy = (D_800E3478[i].maxy - D_800E3478[i].miny) >> 5;
            dz = (D_800E3478[i].maxz - D_800E3478[i].minz) >> 5;
            D_800E3478[i].data = p;
            D_800E3478[i].dist = dx * dx + dy * dy + dz * dz;
            p += *(short *)p;
        }
        flag = 1;
    }
    ResetCameraZones(flag);
    D_800B0BB0 = 0x190;
    for (i = 0; i <= gObjects->count; i++) {
        if (gObjects->items[i] != 0) {
            gObjects->items[i] = (Item *)((char *)gObjects->items[i] + (int)D_800B0EE8);
            D_800B0C1C[i].flags = gObjects->items[i]->flags;
            m = gObjects->items[i]->inner;
            ob = m->obj;
            D_800B0C1C[i].pos.x = ob->pos.x;
            D_800B0C1C[i].pos.y = ob->pos.y;
            D_800B0C1C[i].pos.z = ob->pos.z;
            D_800B0C1C[i].rot[0] = ob->rot[0];
            D_800B0C1C[i].rot[1] = ob->rot[1];
            D_800B0C1C[i].rot[2] = ob->rot[2];
            D_800B0C1C[i].scale[0] = ob->scale[0];
            D_800B0C1C[i].scale[1] = ob->scale[1];
            D_800B0C1C[i].scale[2] = ob->scale[2];
        }
    }
    D_800BBC38.unk0 = 1;
    D_800BBC38.w = 0x200;
    D_800BBC38.h = 0xF0;
    D_800BBC38.unk3 = 0;
    D_800BBC38.x = 0;
    D_800BBC38.y = 0;
    return D_800B0BC8 * 40 + (gObjects->count + 1) * 28;
}
