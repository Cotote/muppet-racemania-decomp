/* A small PS1 processor: runs a function of the game's original machine code against the port's memory and 3D maths chip.
 * Used to check the C versions of the hand-written routines, and by any routine that has no C version yet. */
#include "port.h"
int interp_pure;
u64 interp_steps;
#define STACK 0x807F0000u
static u32 sp_now = STACK;
#define RET 0xDEAD0000u
#define LW(a) (*(u32 *)(a))

static u32 call_native(void *fn, u32 *r) {
    u32 (*f)(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32) = (void *)fn;
    u32 *s = (u32 *)r[29];
    return f(r[4], r[5], r[6], r[7], s[4], s[5], s[6], s[7], s[8], s[9], s[10], s[11]);
}
u32 interp_call(u32 start, const u32 *args, int n) {
    u32 r[32] = {0}, hi = 0, lo = 0, pc = start, npc = pc + 4, sp0 = sp_now;
    int ld_r = 0, i; u32 ld_v = 0;
    r[29] = sp_now - 0x100 & ~7;
    for (i = 0; i < n; i++) { if (i < 4) r[4 + i] = args[i]; LW(r[29] + i * 4) = args[i]; }
    r[31] = RET; r[28] = 0x800B0590;
    for (;;) {
        u32 in, op, rs, rt, rd, imm, a, next = npc, addr; s32 si; int lr = ld_r; u32 lv = ld_v;
        void *fn;
        if (pc == RET) break;
        if (!interp_pure && pc >= 0x80020000u && npc == pc + 4 && (fn = native_at(pc))) /* the hand-written routines call each other in their own way */ {
            sp_now = r[29] - 0x40;
            if (lr) r[lr] = lv;
            r[2] = call_native(fn, r); ld_r = 0;
            pc = r[31]; npc = pc + 4; continue;
        }
        in = *(const u32 *)mem_original(pc);
        interp_steps++;
        op = in >> 26; rs = in >> 21 & 31; rt = in >> 16 & 31; rd = in >> 11 & 31; imm = in & 0xFFFF; si = (s16)imm; a = in >> 6 & 31;
        ld_r = 0; next = npc + 4;
#define W(reg, val) do { u32 v_ = (val); if (lr) { r[lr] = lv; lr = 0; } r[reg] = v_; r[0] = 0; } while (0)
#define LOAD(reg, val) do { ld_v = (val); ld_r = (reg); if (lr == ld_r) lr = 0; } while (0)
#define BR(c) do { if (c) next = npc + (si << 2); } while (0)
        switch (op) {
        case 0:
            switch (in & 63) {
            case 0: W(rd, r[rt] << a); break;
            case 2: W(rd, r[rt] >> a); break;
            case 3: W(rd, (u32)((s32)r[rt] >> a)); break;
            case 4: W(rd, r[rt] << (r[rs] & 31)); break;
            case 6: W(rd, r[rt] >> (r[rs] & 31)); break;
            case 7: W(rd, (u32)((s32)r[rt] >> (r[rs] & 31))); break;
            case 8: next = r[rs]; break;
            case 9: next = r[rs]; W(rd, npc + 4); break;
            case 0x0C: case 0x0D: break;
            case 0x10: W(rd, hi); break;
            case 0x11: hi = r[rs]; break;
            case 0x12: W(rd, lo); break;
            case 0x13: lo = r[rs]; break;
            case 0x18: { s64 v = (s64)(s32)r[rs] * (s32)r[rt]; lo = (u32)v; hi = (u32)(v >> 32); break; }
            case 0x19: { u64 v = (u64)r[rs] * r[rt]; lo = (u32)v; hi = (u32)(v >> 32); break; }
            case 0x1A: { s32 x = r[rs], y = r[rt]; if (y == 0) { hi = x; lo = x < 0 ? 1 : -1; } else if (y == -1) { lo = -(u32)x; hi = 0; } else { lo = x / y; hi = x % y; } break; }
            case 0x1B: if (r[rt]) { lo = r[rs] / r[rt]; hi = r[rs] % r[rt]; } else { hi = r[rs]; lo = -1; } break;
            case 0x20: case 0x21: W(rd, r[rs] + r[rt]); break;
            case 0x22: case 0x23: W(rd, r[rs] - r[rt]); break;
            case 0x24: W(rd, r[rs] & r[rt]); break;
            case 0x25: W(rd, r[rs] | r[rt]); break;
            case 0x26: W(rd, r[rs] ^ r[rt]); break;
            case 0x27: W(rd, ~(r[rs] | r[rt])); break;
            case 0x2A: W(rd, (s32)r[rs] < (s32)r[rt]); break;
            case 0x2B: W(rd, r[rs] < r[rt]); break;
            default: goto bad;
            }
            break;
        case 1: { int c = rt & 1 ? (s32)r[rs] >= 0 : (s32)r[rs] < 0; if (rt & 0x10) W(31, npc + 4); BR(c); break; }
        case 3: W(31, npc + 4); /* fall through */
        case 2: next = (npc & 0xF0000000) | (in & 0x3FFFFFF) << 2; break;
        case 4: BR(r[rs] == r[rt]); break;
        case 5: BR(r[rs] != r[rt]); break;
        case 6: BR((s32)r[rs] <= 0); break;
        case 7: BR((s32)r[rs] > 0); break;
        case 8: case 9: W(rt, r[rs] + si); break;
        case 10: W(rt, (s32)r[rs] < si); break;
        case 11: W(rt, r[rs] < (u32)si); break;
        case 12: W(rt, r[rs] & imm); break;
        case 13: W(rt, r[rs] | imm); break;
        case 14: W(rt, r[rs] ^ imm); break;
        case 15: W(rt, imm << 16); break;
        case 0x12:
            if (in >> 25 & 1) gte_op(in);
            else if (rs == 0) LOAD(rt, gte_mfc(rd));
            else if (rs == 2) LOAD(rt, gte_cfc(rd));
            else if (rs == 4) gte_mtc(rd, r[rt]);
            else if (rs == 6) gte_ctc(rd, r[rt]);
            else goto bad;
            break;
        default:
            addr = r[rs] + si;
            switch (op) {
            case 0x20: LOAD(rt, (s32)*(s8 *)addr); break;
            case 0x21: LOAD(rt, (s32)*(s16 *)addr); break;
            case 0x23: LOAD(rt, LW(addr)); break;
            case 0x24: LOAD(rt, *(u8 *)addr); break;
            case 0x25: LOAD(rt, *(u16 *)addr); break;
            case 0x22: { u32 m = LW(addr & ~3), o = (lr == (int)rt ? lv : r[rt]); int k = addr & 3; LOAD(rt, k == 3 ? m : (o & (0xFFFFFFu >> (k * 8))) | m << (24 - k * 8)); break; }
            case 0x26: { u32 m = LW(addr & ~3), o = (lr == (int)rt ? lv : r[rt]); int k = addr & 3; LOAD(rt, k == 0 ? m : (o & ~(0xFFFFFFFFu >> (k * 8))) | m >> (k * 8)); break; }
            case 0x28: *(u8 *)addr = r[rt]; break;
            case 0x29: *(u16 *)addr = r[rt]; break;
            case 0x2B: LW(addr) = r[rt]; break;
            case 0x2A: { u32 *m = (u32 *)(addr & ~3); int k = addr & 3; *m = k == 3 ? r[rt] : (*m & ~(0xFFFFFFFFu >> (24 - k * 8))) | r[rt] >> (24 - k * 8); break; }
            case 0x2E: { u32 *m = (u32 *)(addr & ~3); int k = addr & 3; *m = k == 0 ? r[rt] : (*m & (0xFFFFFFFFu >> (32 - k * 8))) | r[rt] << (k * 8); break; }
            case 0x32: gte_mtc(rt, LW(addr)); break;
            case 0x3A: LW(addr) = gte_mfc(rt); break;
            default: goto bad;
            }
        }
        if (lr) r[lr] = lv;
        r[0] = 0;
        pc = npc; npc = next;
        continue;
    bad:
        die("PS1 code: unknown instruction %08X at %08X (in %08X)", in, pc, start);
    }
    sp_now = sp0;
    if (ld_r) r[ld_r] = ld_v;
    return r[2];
}
