#include "names.h"
/* GteDepthCueLight - GTE routine, almost certainly hand-written: loads RGBC from a0 and IR1-3 from a1-a3, runs DPCL
 * (depth-cue a light colour) and returns the result colour (RGB2). The bytes alone don't prove it was
 * assembly: C with inline GTE instructions compiles to the same 52 bytes. Kept as assembly because it sits between the other
 * hand-written routines, in a block of its own before all the C code, and none of the game's C uses the GTE directly. */

__asm__(
    ".set\tnoreorder\n"
    ".set\tnoat\n"
    ".globl func_800203BC\n"
    ".type func_800203BC, @function\n"
    ".ent\tfunc_800203BC\n"
"func_800203BC:\n"
    "    mtc2 $a0, $6\n"
    "    mtc2 $zero, $8\n"
    "    mtc2 $a1, $9\n"
    "    mtc2 $a2, $10\n"
    "    mtc2 $a3, $11\n"
    "    nop\n"
    "    nop\n"
    "    .word 0x4A680029 /* dpcl */\n"
    "    nop\n"
    "    nop\n"
    "    mfc2 $v0, $22\n"
    "    jr $ra\n"
    "    nop\n"
    ".end\tfunc_800203BC\n"
    ".size func_800203BC, . - func_800203BC\n"
    ".set\tat\n"
    ".set\treorder\n"
);
