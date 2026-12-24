/* verify-rodata: 0x800E44BC */
#include "fmv.h"
/* one entry of the disc's list of folders */
typedef struct {
    u8 nameLength, extLength;
    u16 locLo, locHi;
    u16 parent;
    char name[1];
} FOLDER;
int printf(char *, ...);
char *strcpy_(char *, char *);
int toupper(int);
FOLDER *iso_next_folder(FOLDER *);
int iso_same_folder(char *, char *, u8);
int find_file(char *, int, int *);
extern FOLDER *gPathTable;

/* iso_get_file_info: walks down a path like \\FMV\\INTRO.STR */
int iso_get_file_info(char *path, int *out) {
    char folders[8][10];
    char name[16];
    char *s, *d, *p;
    char *want;
    u32 n;
    int count, i, parent, index, loc;
    FOLDER *f;

    count = 0;
    i = 0;
    s = path;
    d = name;
    while (*s != 0) {
        if (*s == '\\') {
            while (*s == '\\')
                s++;
            *d = 0;
            if (d - name > 8) {
                printf("iso9660.c:iso_get_file_info: Directory name is too long\n");
                return 0;
            }
            strcpy_(folders[count], name);
            count++;
            d = name;
        }
        *d++ = toupper(*s++);
    }
    *d = 0;
    n = d - name - 1;
    p = name;
    if (n > 11) {
        printf("iso9660.c:iso_get_file_info: Filename is too long or does not exist\n");
        return 0;
    }
    f = gPathTable;
    parent = 1;
    if (i == 0)
        loc = f->locLo | (f->locHi << 16);
    index = 2;
    f = iso_next_folder(f);
    for (i = 0; i < count; i++) {
        want = folders[i];
        while (f != 0) {
            if (f->parent == parent && iso_same_folder(want, f->name, f->nameLength)) {
                loc = f->locLo | (f->locHi << 16);
                break;
            }
            f = iso_next_folder(f);
            index++;
        }
        if (f == 0)
            return 0;
        parent = index;
        index++;
        f = iso_next_folder(f);
    }
    return find_file(p, loc, out);
}
