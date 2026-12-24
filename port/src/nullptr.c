/* On PS1 the memory at address 0 can be read, and the game does so in a few places (a pointer that isn't set yet). A PC stops the
 * program instead. Here such an access is pointed at 64 KB of zeros: the register holding the empty pointer is changed for that one
 * instruction and put back right after it. */
#include "port.h"
#include <string.h>
static u8 zeros[0x10000 + 64]; static int fix_reg = -1; static u32 fix_new, fix_old; int null_hits;
static int base_reg(const u8 *p) { /* which register does this instruction use as its address? (x86 encoding) */
    int m, rm;
    while (*p == 0x66 || *p == 0xF2 || *p == 0xF3 || *p == 0x2E || *p == 0x3E || *p == 0x64 || *p == 0x65) p++;
    if (*p == 0x0F) { p++; if (*p == 0x38 || *p == 0x3A) p++; }
    p++; m = *p >> 6; rm = *p & 7;
    if (m == 3) return -1;
    if (rm != 4) return m == 0 && rm == 5 ? -1 : rm;
    p++; rm = *p & 7;
    if (m == 0 && rm == 5) { rm = *p >> 3 & 7; if (*p >> 6 || rm == 4) return -1; } /* only an index register */
    return rm;
}
/* regs: eax ecx edx ebx esp ebp esi edi. returns 1 if the program can carry on */
int null_fault(u32 addr, u32 *regs[8], u32 eip, u32 *eflags) {
    int r;
    if (addr >= 0x10000 || fix_reg >= 0) return 0;
    r = base_reg((const u8 *)eip);
    if (r < 0 || r == 4) return 0;
    { static u32 seen[256]; static int n; int i; for (i = 0; i < n; i++) if (seen[i] == eip) break; if (i == n && n < 256) { seen[n++] = eip; logf_("empty pointer used at %08X (address %X)\n", eip, addr); } }
    null_hits++;
    fix_reg = r; fix_old = *regs[r]; fix_new = fix_old + (((u32)zeros + 63) & ~63u); *regs[r] = fix_new;
    *eflags |= 0x100; /* stop again after one instruction */
    return 1;
}
int null_step(u32 *regs[8], u32 *eflags) {
    if (fix_reg < 0) return 0;
    if (*regs[fix_reg] == fix_new) *regs[fix_reg] = fix_old;
    fix_reg = -1; *eflags &= ~0x100u; return 1;
}
