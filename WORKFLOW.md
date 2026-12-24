# Matching a function — workflow and lessons (Muppet RaceMania USA, SLUS_012.37)

Goal: C that compiles to the *exact* bytes of the original function. Done means
`tools/verify.py` prints `EXACT`. Nothing less counts as matched.

## Setup for one function
    python3 tools/getfunc.py func_XXXXXXXX      # -> scratch/func_XXXXXXXX/{in.s, m2c.c, info.txt}

`info.txt` lists: jump tables (+ the `--rodata` address for verify), globals reached via `$gp`
(these are the module's own variables: DEFINE them in your C file, e.g. `short D_800B0EC8;`, or
`char D_800AFEE0 = 0;` if it lives in .sdata (address < 0x800B0000)), globals reached via lui (declare `extern`), calls.

## Tools (always pass `-G8 --asG 0`)
    python3 tools/match.py  F.c FUNC -G8 --asG 0    # MATCH / "N of M instructions differ" + listing
    python3 tools/adiff.py  F.c FUNC -G8 --asG 0    # aligned diff (use while lengths differ)
    python3 tools/verify.py F.c FUNC -G8 --asG 0 [--rodata 0xADDR]   # strict, final: prints EXACT
    python3 tools/declsearch.py F.c FUNC            # random search over local declaration order
                                                    # (needs /* DECLS-BEGIN */ ... /* DECLS-END */ lines)
Each compile takes ~0.2 s, so scripted batches of variants are cheap — use them.
Compiler internals: `cpp -P F.c > f.i; tools/gcc/2.7.2/cc1 -O2 -G8 -mips1 -mcpu=3000 -fgnu-linker
-mno-abicalls -mgpopt -msoft-float -quiet -dc -dS -dl f.i -o f.s` writes RTL dumps (combine/sched/lreg)
in the current dir; use a fresh dir.

## Toolchain facts (proven)
- GCC 2.7.2, -O2, -G8, maspsx (ASPSX 2.56) then GNU as with -G0.
- $gp is used ONLY for variables defined in the same C file. Externs always go through lui/%lo.
- `char` is unsigned by default on this target; write `signed char` / `s8` where the asm uses lb/sign-extends.
- Multiply/divide checks, `/2`, `/4096` patterns (`bgez; addiu 0xFFF; sra 12`) are plain signed division.

## Lessons from func_800351E4 (4 KB, matched)
- Start from m2c, then rewrite with real structs. Struct layout decides offsets, and *how* you index
  decides code: `D_800B0E58[i].s` (array of 4-byte structs) matched where `short X[i*2]` did not.
- Locals: separate struct locals get 8-byte-aligned slots; a 12-byte stride means ONE array of structs.
  Unexplained gaps in the stack frame can be an unused local (still gets a slot if it's a struct/array).
- Memory alias rules of GCC 2.7 decide when a global pointer is reloaded: the original reloaded the
  primitive pointer after `char` stores but not after `short` stores. That pattern appears when the global
  is a plain scalar (`extern POLY_GT4 *p;`), not an array. Don't fake "non-$gp" with `extern T x[]`.
- Sony macros matter: use libgpu's real `P_TAG` bitfield struct and `addPrim/setaddr/getaddr/setlen/setcode`
  definitions (see src/matched/func_800351E4.c) — a hand-rolled mask version gave different code.
- Neighbouring globals read together (e.g. tpage at 0x...10, clut at 0x...12) are often one struct.
- Statement order matters for scheduling; compute temporaries before stores if the asm does.
- REGISTER MISMATCHES often mean the original REUSED a scratch variable for two jobs. If two values in
  different places share an unusual register (e.g. both $a3), try making them the same C variable.
- Declaration order of locals can change register choice (try declsearch.py when only registers differ).
- `-fschedule-insns` is already on at -O2; the post-reload scheduler moves code depending on which
  registers were chosen — fix registers first, scheduling usually follows.

## Lessons from func_800384B4 (5 KB, matched)
- Use `abs()` (declare `int abs(int);`): GCC 2.7 inlines it as `subu; bgez; nop; negu`. A hand-written
  `x < 0 ? -x : x` gives very different code.
- Cross-jumping merges identical branch tails after reload: where an assignment sits relative to a run of
  calls decides which tails merge (and what lands in a delay slot). Try moving assignments before/after calls.
- Struct temporaries in separate `{ }` blocks share one stack slot; declare swap temps in their own blocks
  when the frame is too big or slots are off.
- Two-step pointer maths (`p = base; p += i;`) can allocate differently from `p = &base[i]`; try it for
  stubborn callee-saved register (s-reg) swaps.
- A cast like `(u16)(r % 100 + 1)` can stop GCC from reassociating/hoisting part of a sum.
- declsearch.py often does nothing; structural C changes are what usually fix registers.
- match.py/adiff.py raise a harmless BrokenPipeError when piped into `head`; add `2>/dev/null`.

## Lessons from func_80084490 (5.5 KB + jump table, matched)
- Switches: verify with `--rodata <first jtbl address>`; the jump table bytes then get checked too.
- Pointer-walk loops (`p = arr; ...; p++`) get strength-reduced; the stepping register points at the field
  written by the LAST statement of the body (e.g. +0x17 vs +0x16). Reorder the body to move it.
  With a `short` counter, `arr[i].f` wasn't optimised at all — a walking pointer was needed.
- A global re-loaded right after its own null test may be `volatile` (`extern u16 * volatile X;`).
- `s = a; if (c) s = b;` vs `if (c) s = b; else s = a;` changes reloads and delay-slot layout (join label).
- Placing a global struct-field read right after the first call's result is stored moved a load into
  the original's position and fixed ~280 differences at once: load position follows statement position.

## Lessons from func_8007916C (4.7 KB race update, matched)
- READ THE ALLOCATOR: the `-dl` dump (`f.i.lreg`) has "Register N used R times across L insns" lines;
  global-alloc priority ≈ floor_log2(R)·R/L (uses inside loops count double). Compare those numbers to
  explain s-reg swaps instead of guessing.
- To raise a variable's priority without changing output: duplicate a copy statement in two branches
  (`... else j = i; } else j = i;`) — more references, and cross-jumping merges them back.
- fold merges `!(v & 0x2000) || (v & 0x4000)` into one masked compare; re-reading the array in the
  second half keeps two separate tests.
- If the original keeps a global's ADDRESS in a register and does `lw/sw 0(reg)`, declare it as an array
  and use `x[0]` (a scalar gets lui/%lo each time). (Only for that pattern — see 800351E4 for the reverse.)
- `move v0, sN; beqz v0` around a flag: the flag is an `s8` local holding 0/1.
- Some branch shapes only come out right via jump threading: `if (A && !B) {} else if (A2) {X} else {Y}`.
- adiff.py can hide stack-frame size differences — check match.py once lengths agree.
- Under load (several matchers running) a compile can take several seconds; run big batches in background.

## Lessons from func_8002E3DC (4.4 KB track setup, matched)
- WARNING: match.py masks j/jal targets, so a jump to the WRONG label inside the function still says
  MATCH. Only verify.py EXACT counts.
- A store that sinks for no reason: declaring the global as `int X[1]` (still defined here, still $gp)
  changes alias analysis and can pin the store in place.
- If GCC folds `p = t - 8` into load offsets but the original has `addiu p,t,-8; lw 4(p)`, assign the
  intermediate to a spare variable and overwrite that variable before its next use.
- `short_field = int_field` gives lw+sh; for the original's lhu write `*(short *)&x`.
- If the original jumps past a re-test into a shared tail, write a `goto` to a label before that code.
- Loops with an index used nowhere else: `{ a[k] = (k + 1) * 13; k++; }` style vs for-loop changes code.
- The frame size is a signal: if your rewrite shrinks the frame, you've drifted from the original shape.
- m2c's argument counts can be wrong (leftover live $a1 etc.); check callee definitions.

## Lessons from func_8004A878 (6.4 KB records screen, matched)
- The listed size can hide EXTRA FUNCTIONS: several `jr $ra` each followed by a new prologue means small
  helpers were merged into the size. Write them after the main function in the same file (named
  func_<addr>), use `--size 0x<main size>` with match.py/adiff.py while working, verify.py default size checks all.
- A constant re-created in a temp ($t5) right before use (e.g. `mult`) = a local variable that got no
  register (all s-regs taken). Locals with no register live in stack slots.
- A constant kept in an s-register across code with no call = a variable, not a literal.
- String needing both gp loads AND a cached address: `extern char X[];` before the function, define
  `char X[2] = "?";` after it (still .sdata/gp for maspsx, but GCC treats the address as expensive).
- Empty pointer-stepping loop with signed compare against &arr[8]: `for (k=0;k<8;k++) bit = flags[k];`.
- `rsin`-style table reads need `& 0xFFF` on the index.

## Lessons from func_8003E91C (5.9 KB racer ground update, matched)
- Dead `mult`s in the target: a value computed then overwritten without being read — GCC 2.7 drops the
  add/shift but keeps the mults (e.g. in-place rotate `t = y*c - z*s; z = y*s + z*c; y = t;`, z unread).
- sched1 moves a load next to its consumer only if the destination is set exactly once: in repeated
  macros, use block-local variables initialised at declaration.
- Else-branch placed after a later block, with earlier tests jumping into it:
  `if (A || B) goto apply; if (C) { ...; apply: block } else { ... }`.
- A missing `sll 16` (sign-extension) can mean a short local is reused for other values.
- Merging several short temporaries into ONE variable raises its allocation priority (fixed s1/s2 swap).
- Indexing with a global short directly (`T[D_800B0AB0]`) vs via a local int changes registers.

## Lessons from func_8007BBF0 (5.5 KB pickups update, matched)
- A compare constant held in a register (`li a1,20000` hoisted, `sltu a1,v`) = the source used a
  variable (`u32 lim = 20000; ... > lim`). Literal constants always become immediates.
- Two values sharing one stack slot = one spilled, reused variable.
- Random-byte reads `*D_800B0BCC++` go INSIDE call arguments (left-to-right evaluation); reading into
  locals first changes code a lot.
- A char flag tested in a loop: `s8` gets its zero-extend hoisted like the original; u8/int/short don't.
- Constant position in sums matters: `EBC + 0x30 + B98` vs `EBC + (B98 + 0x30)` (reassociation/CSE).
- Call-argument setup order: loading one argument into a local before the call fixed load order/regs.
- Order of FIRST ASSIGNMENTS (not just declarations) changes register allocation; permute them.
- Background batches must each use their own temp file names (shared p.c corrupted results).

## Lessons from func_80040018/80040428 (car-car collision, 6.3 KB, in progress)
- SPLIT FUNCTIONS: if in.s has no prologue (`addiu $sp,-N`), check the previous function: no `jr $ra`
  means they're one function. Write the whole thing as the head function and alias the tail with a
  top-level `__asm__(".globl func_TAIL\nfunc_TAIL = func_HEAD + 0xOFF");`; compare with
  `match.py F.c HEAD --size <total>`.
- Generic temps reused for different jobs fixed whole blocks of t-registers.
- In `ang = c;` cse keeps whichever register lives longer as the main one.
- A store through a block-local pointer (`{ int *rp = rel; rp[0] = ...; }`) isn't treated as an
  array/struct ref by 2.7's alias heuristic, so later loads can be scheduled above it.
- Memory operands load only when the multiply needs them; to load a field earlier, read it into a
  block-local temp first.
- `p->f |= (*rnd++ < 0) ? 4 : 2` gives the shared-store `ori` pair.
- match.py is now fast (one objdump call); fine to use in scoring loops.
- MATCHED (src/matched/func_80040018.c). What fixed the last 65:
  - The scheduler boosts a "birthing" insn only if its register is set exactly once and still live:
    inline expressions (single-set temps) schedule next to their use; reused named variables drift early.
  - cse keeps as main register of a copy whichever lives longest (by LAST appearance in the insn chain,
    even a dead one): add a later dead reference (`c = 0;`) to keep the short-lived source.
  - `t = expr; a = b; z = t;` makes combine put z's final insn after the `a = b` copy.
  - `p[1]` / `*(p+1)` stores count as array/struct refs for 2.7 alias analysis; `*p` / `*p++` don't.
  - GCC 2.8.1 source (sched.c, cse.c, global.c) explains 2.7.2 well;
    `-dS`/`-dR` dumps show insn priorities and ready-list choices.

## Lessons from func_80069648 (7 KB projectiles update, matched)
- TOOL: `python3 tools/pri.py DIR` prints each call-crossing pseudo's global-alloc priority and final
  register, from `f.i.lreg`/`f.i.greg` (dump with `-dl -dg` into DIR). Use it to decide splits/merges.
- Unsigned range check with the bound in a saved register (`ori sN,0x8000 … sltu v0,v0,sN`): the bound
  is a variable (here a shared scratch `int t = 0x8000;` set before the loop).
- Splitting a variable from an unrelated later use raises its priority; merging counters lowers it.
- A block-local temp is tied to $v0; sharing its C variable with another use elsewhere makes it global ($v1).
- Spill-slot offsets follow declaration order of register-less locals; a 16-byte gap → `int unused[4];`.
- `idx * sizeof(T) + (int)base` vs `&base[idx]`: the sum lands in the index's vs the base's register.
- Field stores may belong after loads of globals in source order (the scheduler keeps that order).

## Lessons from func_80039D90 (8.4 KB quad-model renderer, matched in ~8 min)
- WHY char stores force reloads: GCC 2.7's true_dependence says a varying-address struct-field store
  can't alias a fixed global scalar — EXCEPT for QImode (1-byte) accesses. So byte stores (setlen,
  setcode, r/g/b) reload a global pointer like gPrim; word/halfword field stores don't.
- Walking-pointer loops: the pointer stays in its own register only if dereferenced at offset 0; other
  offsets merge into one extra register based at the offset of the LAST use in the body. An extra
  register at an odd offset (e.g. 0x1F800184) means a plain `p++` loop, not an index loop.
- `call(..., a++, ...)` vs `call(..., a, ...); a++;` put the addiu on opposite sides of arg setup.
- Starting from real structs + the libgpu macros from 800351E4 gave a 99.9% first draft.

## Lessons from func_800441D8 (6.8 KB resource-pack loader; first pass 137 diffs, in progress)
- libgpu `getClut(x,y) (((y)<<6)|(((x)>>4)&0x3f))` reproduces `sll 16; srl 16` + `srl 20` shapes for a
  constant held in a register-less variable (`short cx = 0x300;`).
- Address computation in the delay slot of the `beqz` choosing between two values = `if/else` with the
  whole store statement in each arm (a ternary inside `(...)<<6 | x` gets distributed differently).
- A call-saved register reused across a call for a spilled variable can't be reload's doing (reload
  takes the next free call-clobbered reg, $t3+): it must be a real copy variable.
- After reload, stores to stack spill slots are treated as conflicting with loads through pointer regs.
- `short X[1]` (defined, still $gp) also pins sinking short stores.

## Lessons from func_8006C388 (8.7 KB racer effects switch, matched)
- In big switches, the same odd register across many cases = ONE shared scratch variable.
- A shared variable stuck on the wrong arg register: give it an argument-copy use somewhere (e.g. as a
  call's 3rd arg) — that preference steers global-alloc.
- A saved global copy on the stack despite free s-regs may be an element of a local array.
- `{short w = p->f; if (w >= K) {t = 300 - w; ...} else t = w;}` gives `lh; move; slti; bnez; move`.
- `(32 - t) * 128` keeps sign extension where `<< 7` lets combine drop it.
- `int i = (u8)(x / 52)` vs `u8 i = x / 52` schedule differently.
- A value set in two steps (`sz = r >> 1; sz |= 0x80;`) drifts early like the original; one expression doesn't.
- Separate statements stop fold reassociating `A * (c * 6)`; calls written inline in args fix load order.
- Scripted batches of 8–96 variants (orders, variable roles, types) found most fixes.

## Lessons from func_8007F03C (8.5 KB particle spawner; all code matches, frame size off — in progress)
- -G8 externs ≤ 8 bytes get SYMBOL_REF_FLAG (address cost 1) so cse folds the address into loads; a
  12-byte vector declared `extern int X[1]` kept stores symbolic (`lui at; sw %lo`).
- Hoisted loop invariants come out in first-appearance order: a constant hoisted before a pointer load
  had to be a variable set before the pointer (`w80 = 0x80`).
- 2.7 cse forgets ALL remembered register-address loads after ANY memory write: if the original
  doesn't reload a field after a store, read it into a local first.
- `short_field >> 2` gets narrowed (lhu; sll16; sra18); `(x << 16) >> 18` gave `lh; sra 2`.
- Reusing the same variables for unrelated temps in other blocks dropped ~300 diffs.
  scratch/func_8007F03C/pv.py maps each variable to its register (compiles with -g).
- FRAME SIZE: a pseudo whose only remaining ref is a combine `(use)` insn still gets a stack slot
  (after the real spill slots). Sources: an int `for` counter starting at 0 (loop-entry test), a short
  temp's sign-extension that combine removes. An unused local array instead adds space BEFORE spills.
- Constants held in registers before `mult` (-0x100, 0x300, -0x60) had to be variables.
- GHOST SLOTS explained: a 3-insn combine with newi2pat leaves i2dest's REG_N_REFS stale; its class is
  ST_REGS so it gets a stack slot after the spills. Loop-entry ghosts need an SImode user variable = 0
  as the first slt operand AND live after the branch; short counters can't produce one. Best so far:
  int counters with `j = (u16)(j + 1)` → right frame, 4 diffs (andi instead of move). PARKED.
  Third pass (~2,900 hand/harness variants + permuter) found nothing natural. Untested lead: the two
  extra ghosts come from elsewhere while counters stay short (cf. the existing t==3 ghost: a short
  assigned from a signed-char load then used as int).
- Fourth pass (scratch/func_8007F03C_ghost/NOTES.md): target trace analysis says the 2 missing ghosts
  are trace-free "zero compared 0 < X" ghosts at the two far-loop entries (+0xb4, +0x44c). Any int
  variable set to 0 in the entry block and still used after the entry test gets swapped into the test
  by cse → ghost (short counters keep the right latch) — but it costs a visible register unless the
  variable ends up unallocated, which no natural form achieved. Inline-param constants don't do it.
  Ghost-trace scan first: duplicate sra, lb+lbu / lhu+lh pairs, move-copy of a just-loaded value.
- TOOL: scratch/func_8007F03C_perm/perm3/compile.sh is a permuter compile script that rejects candidates
  with the wrong frame size — reuse it for frame-size problems (the permuter's scoring underweights them).

## Lessons from func_80087EB4 (7.4 KB vehicle table init; 5 diffs left, uses an asm hack — in progress)
- NO `__asm__` register hacks in matched files (empty `__asm__("" :: "r"(p))` to add references is not
  acceptable as a real match). The only allowed asm is the split-function alias line.
- `li $s5,C; sh $s5,FAR; sh $s5,...` + later `lhu $s5,FAR` is one constant used many times that got
  SPILLED (its last-use store is its memory "home"): write every value as a plain constant.
- Recovering the order of independent stores: the scheduler keeps the relative order of stores sharing a
  hard register, and of stores whose value register is loaded once in the block (or $zero). Collect those
  orderings from the target and topologically sort — beat hill-climbing (97%) on a 660-store block.
- in.s operands can be `%lo(D_800DBB44 + 0x2)` — parsers must handle `SYM + 0xN`.
- CSE expresses later constant addresses relative to the first in a block; assign `p = D` before the
  first `D[k]` statement if the target loads `lui/addiu D` directly.
- `for (j = 0, n = 0; j < p->f15C; j++)` with `int n` gives lbu+blez; `u8 n` gives beqz.

- func_800441D8 MATCHED (second pass). Fixes:
  - BREAKING A CSE COPY: `y = cy` puts both in one equivalence class so sign-extensions get shared;
    `y = cy--` re-sets cy right after the copy, breaking the class (y keeps its own register).
  - One int temp reused for several constants/loads (`t = 0x280; a = t; t = 0x100; b = t; t = G;`)
    shares a hard register, so sched2 can't reorder that chain — order came from register sharing.
  - After reload, spill-slot stores conflict with QImode loads through pointer regs (order is final).
  - sched1 picks unboosted priority-1 insns only in "lulls", taking the highest LUID; moving another
    multiply-set assignment (`type = N`) before the copy let the copy win.
  - Diagnostic only (never in final files): `__asm__ volatile("")` between statement groups shows
    whether an ordering needs a barrier.

## Lessons from func_80051698 (44 KB menu state machine; 45 diffs after first pass)
- Huge functions reuse a SMALL SET of function-wide variables across all cases (x, y, item counter,
  loop counter, two int temps, a state short). Merging temporaries into them fixed most registers.
- Macros must use fixed buffers directly (a local copy of a fixed address gets a saved register).
- `X & (1 << n)` inside a condition compiles as `(X >> n) & 1`; the original assigned it first.
- `T[pi << 1]` gives index+symbol access; `T[pi * 2]` gives a pointer.
- Extern array size: `[]` keeps the address in a saved register across calls; a small known size
  (`[4]`) makes it reload each time.
- `if (c) {...; f = 1;} else f = 0;` vs `f = 0; if (c) {...}` changes what cse carries across.
- Duplicated argument setup in both branches = two separate calls in if/else.
- `-gstabs` compile shows which register/slot each variable got.
- For huge functions: align on calls and score per section (scratch/func_80051698/score.py).

- func_80051698 MATCHED (code + 572 bytes rodata). Fixes:
  - If the original has a value in $a0 at a call but ours loads a constant, check whether the callee reads
    $a0 at all — it may take no arguments (leftover register).
  - Loop nesting depth weights allocation priority; one `do { ... } while (0)` around a site deep in
    nested loops flipped a $t0 tie. (Plain C, but use sparingly and comment it.)
  - A constant compared against may be a function-wide shared variable (`c = 30; ... != c`).
  - When only store order is wrong, brute-force all orders of the few stores.
  - Jump tables are emitted `.rdata; .align 3` (8-byte aligned) in source order — the trailing zero words
    in the original are that padding.

## Lessons from func_80070418 (9.4 KB race camera, matched)
- `lui K; slt v0,x,K; beqz`: a literal `x < 0x1000000` folds to `<= 0xFFFFFF`; write
  `x < (lim = 0x1000000)` with a once-assigned variable.
- cse reuses a global read before an `if` (no else) after it; to force the original's reload, read into
  a variable the then-block modifies in place (`k2 = G; if (k2 >= Y) { k2 = (k2 - Y) * …; }`).
- Globals that are really struct members/vectors must be declared as such (`extern Lv D_800D1C4C` +
  #defines for other names) or their loads get scheduled above field stores.
- Plain move from a spilled short with no andi = `short` assigned only constants; `u16` gives andi/lhu.
  sll/sra at a use but not at the assignment = a `short` local.
- Assignment in the delay slot of every switch branch = a `default: x = 0;` arm.
- Recomputing (`r = (d<<7)/1024; b = (d<<7)/1024;`) instead of copying (`b = r;`) flips cse's main register.
- CHECK STRUCT OFFSETS EARLY: one missing 2-byte pad caused hundreds of diffs that looked like scheduling.

## func_80087EB4 second pass (5 diffs; PARKED)
- Hack-free now, but relies on a contrived no-op `p++; p--;` (raises p's global-alloc priority: flow
  counts the refs, then combine deletes the pair). Treat such no-op pairs as NOT acceptable for a final
  match, same as __asm__. Remaining 5: `li $t2,4` placement (sched1 'birthing' boost).
- decomp-permuter (tools/decomp-permuter) works too. Setup example:
  scratch/func_80087EB4_b/perm/ (base.c, target.o, compile.sh, settings.toml); it needs
  `PATH=scratch/FUNC/bin:$PATH` (mips-linux-gnu-objdump symlink).
  Its output still has to be natural C: reject no-op pairs / asm it finds.

## Lessons from func_8008C4AC (11 KB race/session setup; 14 words off, PARKED)
- `rand()/683` as a real `div` with 683 in a register: the divisor was a variable; loop.c only moves a
  user variable's constant if set before any label/branch. `static inline` helpers (PickChar/PickKart)
  with a local `int d = 683` reproduced it.
- An inline function's return value comes back sign-extended through the int return register
  (`move $s0,$v1` copying the extended value).
- `short i < s8 global` compares at 16-bit width (shorten_compare); an `int q = i;` copy fixed it.
- A callee's declared return type (int vs short) changes the caller's sign-extension.
- maspsx adds a load-delay `nop` when a loaded register indexes an array DEFINED in this file (it flags
  it as gp-using) even though the access expands via lui. Workaround used: extern alias symbol at the
  same address minus 1 (`D_800B0C7D[x + 1]`) — questionable, revisit in the full build.
- GCC 2.7 global-alloc priority is floating point; find_reg avoids registers a conflicting variable
  prefers (likely cause of a remaining a0/a1 swap).
- Jump threading may wait until after cse2, keeping two uses of an else label and blocking cse.
- Hill-climbing over statement orders scored on an address range found a constant-store block's order.

- func_8008C4AC MATCHED (second pass): the wrong arg-register choice was fixed by making the stubborn
  value the SAME C variable as a later call argument (`t = D_800B0D46; ... func(t);` gives the shared
  pseudo an $a0 preference, so find_reg steers other temps away). A branch that should be redirected to
  a shared tail depended only on which arm an assignment (`k = 0`) sat in. Chained stores
  `A = B = x` store B first. The `D_800B0C7D[x + 1]` alias stays (maspsx quirk, documented in file).

## Lessons from func_80074A94 (15 KB menu input handler, matched incl. 300 B rodata)
- Compare taken straight from $v0 after a call (`jal f; move s2,v0; sll v0,v0,16`): declare the callee
  as returning `int` (original likely had an implicit declaration), and read back the global just
  stored (`G = r; f(G);`) instead of reusing `(s8)r`.
- `lbu; sll 24` shared by `sra 22` and `sra 19` (two indexes into `[][4]`/`[][8]` tables): assign short
  variables first, then write the second index with direct `(s8)X` expressions.
- A chain of `x == 0 && F&8`, `x == 1 && …` tests reusing one $a0: compare a separate `int x = sel;`.
  A chain ending `else ok = 0` becomes a store-flag (srl 7); `else if (x != 3 || !(F & 0x80)) ok = 0;
  else ok = 1;` keeps the branches.
- Cross-jumping runs after reload, before sched2: a shared tail landing after an index computation means
  that statement was duplicated in both arms; identical-looking blocks NOT merged had different RTL.
- A `goto` from one switch case into another case's identical block reproduced a shared block.
- Changing a flag temp's type (`u8 f` vs `int f`) shifted refs to a shared variable and fixed s-reg swaps.

## Lessons from func_80064B5C (16.7 KB per-frame racer update; all code equal, frame 8 bytes short — PARKED)
- Real size 16656 bytes, 2 jump tables (0x80022E50, 0x80022F50). One ghost slot missing (26 vs 27
  "ST_REGS or none" pseudos in f.i.lreg). `short ang`, `short k = p->f48A`, `s8 f4A6` give the right
  frame but change code. Same family as func_8007F03C — a future "ghost hunt" should do both.
- Checked: gcc-2.7.2-cdk is NOT this game's compiler (thousands of diffs); stay on 2.7.2 (psx).
- Second pass (scratch/func_80064B5C_ghost/NOTES.md): every ghost here = signed narrow load + its
  sll/sra in the same block with the loaded value used afterwards (never in the first block). The
  original has exactly our 15 visible `lh/lb; move` sites, and a CFG scan finds no other candidate, so
  the 27th slot leaves NO trace in code (maybe a folded/cross-jumped ghost, or a reload slot whose
  store was deleted). Frame-correct variants: field_k4 (5 diffs), short ang (7), short k (8).
- BOTH frame puzzles (80064B5C, 8007F03C) give identical results on gcc 2.7.2 psx, plain 2.7.2,
  2.7.2.1, 2.7.2.2 and 2.7.2.3 (tools/gcc/*-gnu), and no -f flag fixes the frame without breaking code.
  So it's a C-shape question, not a toolchain one. PARKED.
- match.py masks relocation offsets, so a wrong field offset on a GLOBAL struct is invisible to it —
  verify.py catches it.
- A real `div` by a register holding 4 whose `li` lands between hoisted invariants = a SHORT divisor variable.
- Rotation code: `-(x * s) + z * c` reproduced the original mult order; `z * c - x * s` didn't.
- Brute-force renaming each temp to every candidate generic variable, scoring one address range,
  fixed most register mismatches (big functions use a handful of fixed generic temps).
- A load reused in a later block can mean the callee takes FEWER args (leftover $a3).
- A retry loop whose address is recomputed each iteration was a `goto` loop.

## Deliverable
- `src/matched/func_XXXXXXXX.c`: self-contained (own typedefs/externs/defined module variables), with a
  short header comment saying what the function does, and verified with verify.py (paste the EXACT line
  in the header comment).
- If you cannot get EXACT, save your best as `src/wip/func_XXXXXXXX.c` with a comment stating the
  match.py result and what's left, and report it honestly.

## func_80087EB4 MATCHED with natural C (third pass)
- The constant block was written per entry through the walker: `p = &D[0]; p->f15C = 4; ...
  p = &D[1]; ...` (same stores as `D[k].f`, but p's weighted refs went 18 -> 80, fixing the $fp/$t9
  swap AND the `li $t2,4` placement with no barrier). Loops: `for (p = D, i = 0; i < 48; i++, p++)`.
- LESSON: when a pointer register is "too weak", ask how the original programmer would have written the
  data — per-entry pointer style is a very plausible 1999 habit and adds real references.

## Categories
- src/matched/        EXACT and natural C (counts as done).
- (src/matched_quirky/ was for EXACT-but-contrived matches; now empty — func_80087EB4 got natural C.)
- src/wip/            not exact yet; header says how close.
- Lesson (func_80087EB4): an empty loop (`do { } while (0);` / `while (0);`) is a real scheduling
  barrier in GCC 2.7 (its loop notes make later insns depend on earlier ones) — good diagnostic.

## Lessons from the small/medium batch (2026-11-08)
- Triage: `tools/autotry.py FUNC...` compiles each raw m2c draft (scratch/FUNC/auto.c) and scores it;
  `tools/show.sh FUNC` prints the draft + first diffs; `tools/promote.py FILE.c FUNC` verifies EXACT and
  saves to src/matched/ (refuses leftover M2C_ macros). Some drafts match as-is (then just clean them up).
- Matrix/struct fills: the C statement order of plain stores is kept by the scheduler; permute store order.
- A loop that steps ONLY a byte offset (`li 0xEC4; ...; addiu -60; bgez`) was written with a byte-offset
  counter: `for (i = 63 * sizeof(S); i >= 0; i -= sizeof(S)) ((S *)((char *)arr + i))->f = 0;`.
  GCC 2.7 never removes an index counter by itself.
- A constant loaded into a register BEFORE the loop counter init was a variable in the source
  (`{ short none = -1; for (...) x = none; }`).
- Byte-fill loop with pointer + counter: `for (i = 255, p = &arr[255]; i >= 0; i--) *p-- = c;`.
- Globals that look like a VECTOR (3 consecutive ints written together): try `extern VECTOR X; X.vx = ...`
  — struct vs scalar memory changes whether loads may move past the stores.
- Parameter shown as never sign-extended but passed on to a call = declared `int`, not `short`.
- Short args on the stack are loaded with lhu; a `char` field set from one means the param was `short`.
- Calls with no `$a0` setup before `jal` take no arguments (m2c may invent them).
- An 8-byte unexplained gap in a small frame: an unused local array (`short unused[4];`).
- Extra `jr $ra` blocks at the end of a listed function are separate small functions; add them after it.
- Fake splits: func_80042FA0/func_80042FA4 are tails of func_80042CC4 (Ghidra seed list split them).
- Sony LIBGPU macros live in include/libgpu.h (bitfield P_TAG addPrim, setPolyFT4, setXYWH, ...); their
  exact form matters (mask-based addPrim does NOT match). Primitive writes go through the global pointer
  each time (`((TILE *)D_800B0EEC)->x0 = ...`), so char stores force reloads like the original.
- Store order inside primitives/structs: brute-force permutations with a small script (7 stores = 5040
  compiles, fine); pairs of per-player globals were written interleaved (C7E,D2C,C7F,D2D,...).
- "Value tested then copied into another register" (`beqz v0; move s1,v0`) = source tested the expression
  and assigned it after: `if (*pp) { p = *pp; ...` / `if (x & M) { v = x & M; ...`.
- Loop bound copied after the entry test (`blez v1; ...; move t3,v1`) = the loop condition reads a global
  each time (`i < D_800B0C34`) and the store inside the loop goes straight to the global array
  (`D_800B0F70[D_800B0BA8] = i;`), not through a local pointer.
- A goto-built retry loop (no loop-invariant hoisting in the original) is a real `goto again;`.
- Locals declared in an inner block get stack slots after the outer address-taken scalars (fixes swapped
  sp offsets of a `char mode` and a `u8 attr[4]`).
- Hidden helpers: a listed function may contain 2-3 functions; match each with
  `match.py FILE func_<addr> --size 0x..` and verify.py checks the whole listed size.
- `&&` chains assigned to a short (`short ok = a && b && c;`) give the "li 0 ... sltiu; move" shape.
- Status 2026-11-08 session: 93 functions done, 39.8% of game code. wip/ holds the parked ones with notes.
- INLINING: when a function contains a copy of another function's body (often with address-taken locals
  left on the stack, e.g. `short col, row` at sp+0x10), the callee was `inline` in the same source file.
  Put a `static inline` copy in the file and call it (func_8008AB5C inlines func_8008AAC8;
  func_800466BC/func_8005CE60 inline the heap save/restore helpers at func_80042494/func_800424E4).
- Divisors loaded with `li` and divided with `div` (not a magic multiply) were variables (`int step = 683;`).
- A retry loop with no constant hoisting and a `goto` back edge is `again: ... goto again;`.
- Small initialized globals (`char D_800B0768[2] = "\\";`) copied as a struct give `lb` via $gp for every
  byte; an uninitialized one makes GCC use lui for the second byte. Read the real bytes from the exe.
- A register that stays busy after a call (counter updated in $v1 not $v0) = the call's result is kept
  and returned (`r = f(...); x++; return r;`).
- Upper-case loop in this game: `i = 0; while (s[i]) { if (s[i] >= 'a' && s[i] <= 'z') s[i] += 0xE0; i++; }`.
- A global pointer reloaded after a char store (lw; sb; ...; lw again) = it's an element of an array
  (MEM_IN_STRUCT). The level-section pointers around D_800D1C50 behave like `D_800D1C40[4]`.
- A frame 8 bytes too big can also be a 5th call argument passed on the stack (sw $zero, 0x10($sp)).
- Primitive fill order in this game's draw helpers: x0, y0, w, h, then r0, g0, b0 (xywh then rgb).

## Lessons (2026-11-13)
- A call whose arg is set to 1/0 in delay slots of jumps to ONE shared `jal` = separate calls in each
  branch (`f(1);` / `f(0);`), merged by cross-jumping. A `flag` variable gives sltiu/xori (func_800837F8).
- Two near-identical blocks that differ only by a pre-shift (`>>10` vs `>>5`) = one `static inline`
  helper called with `v` and `v >> 5` (combine folds the shifts) (func_80041A20, func_800632BC-like).
- A loop-invariant expression hoisted before a loop (sra into a saved reg) was written INSIDE the loop
  (e.g. `(r->f2EC >> 5) - p->y`).
- Struct table with a 4-byte header: `&tbl->e[i]` gives `i*size + 4` added to the base.
- 8-byte empty frames can appear naturally (func_8006F1FC had no locals).
- Decl order of locals decides spill-slot order; brute-force permutations of the declarations.
- `a = b = (cond ? x : y)` with a/b struct fields: each arm stores b directly, then b is reloaded and
  stored again + copied to a (func_800602C4).
- Calls with no `$a2` set take 2 args (CdControl-style `func_800A17E8(int, u8 *)`).
- A local struct copied with lw/sw (not lwl/lwr) needs int alignment: give it an int member.
- An empty 8-byte frame can come from an `inline` helper with short params (func_80072C28 WIP).
- `(short *)(n * 2 + (int)best)` gave the `addu v0,v0,a1` operand order in the heap code (func_80025878).
- A tiny function hidden inside a listed size: find its start with `match.py --size` on the first.
- Base address (lui/addiu) scheduled BEFORE the index shift = the array element was written directly
  (`D_800AD1CC[chr]`) twice and CSE kept the address; a pointer variable `e = &arr[i]` puts it after.
- Unlock bits are a 2D array: `extern int D_800E02C0[][2];` used as `D_800E02C0[chr][kart / 32]` inside a
  `static inline` with short params (gives the 8-byte frame and base-before-shift order).
- Cross-jumped `return 0`: write ONE combined condition `if (!a || (b && c)) return 0;` in the loop.
- Load/store interleaving is decided by GCC's alias classes: a load may be hoisted over a store only when
  one side is a struct/array member through a pointer (`q->f`, `p[i]`) and the other is a plain scalar at
  a fixed (stack) address (`*(int *)(tmp + 4)`). So: `*(int *)x` (scalar) vs `x->f` / `x[i]` (aggregate)
  changes the order. Colour words copied as `*(int *)((char *)q + 0x24) = *(int *)(tmp + 0)` (func_800398F8).
- A struct copy with a runtime `(a|b) & 3` alignment check = struct assignment of a 2-byte-aligned
  type (`*(Raw *)tmp = *(Raw *)q`, Raw = struct of shorts) larger than a few words.
- `p = mdl; n = p[0]; q = p + 1; p = q + n*3;` (copying the param first) fixed register choice.
- The declared RETURN TYPE of a called function changes register allocation (`extern void f()` vs
  `extern int f()`): when 1-3 register-only diffs remain, try `int` (found by the permuter, func_800311AC).
- When a call's last instructions are shared by two branches (`jal` + delay `addu a1,a2,a1`), write the
  call in both branches with the pointer in a local `p` and the offset expression inline: `f(&r, p + (...))`.
- Variables are often REUSED for a second purpose (loop counter `i` as the delta later, `look` as the
  angle delta, `next` as a temp index): when one register holds two unrelated things, use one variable.
- if/else-if chains on a mode value, not `switch`, when the compares come in source order (1, 2, 7, 20).
- A loop that is NOT optimised (invariant sign-extension stays inside, e.g. `start` re-extended each pass) = written with `goto again;` instead of do/while (func_80090670).
- `li A` sitting in a branch delay slot + `li B` on the fall-through (instead of one hoisted before): the source is `r |= A; else r |= B;` on a variable that is 0 (func_80090D00).
- Un-folded boolean (`li 1; move 0; bnez`) with loads repeated per test = `static inline short test(...)` (short return type blocks the jump folding) with `if (expr < 0) return 0; return 1;` (func_8003D760).
- A short that is re-sign-extended although its values are small = it is a REUSED variable (e.g. the loop counter `i` reused as points). Whole function without loop optimisation = goto loops (func_80082450).
- PsyQ debug trap `break 1` inside `do { VSync(0); trap; } while (flag == 0)`: write `__asm__ volatile(".word 0x0001000D")` (GNU as encodes `break 1` differently) (func_8005EA94).
- A global load that does NOT hoist above a struct-member store = the global is itself a struct member (`extern List D_x; D_x.head`). Shared tail `*idx += f()` in both if/else arms explains a reload of `*idx` after the join (func_800925A8).
- Pointer biv + second pointer at +2 with -1/0 offsets = source walks the pointer (`p += 3`) and indexes p[0], p[1], p[2]. Saved-register order of params in the prologue depends on short vs int param types (func_80045C48).
- More split functions: func_80042CC4 runs on through func_80042FA0/FA4, and func_80043024 (hidden in FA4's tail) runs into func_80043068; aliases via top-level __asm__ .globl lines.
- A constant loaded AFTER a call but kept in an $s register: it was assigned BEFORE the call in C (sched moves the li past the call; the register choice was already made) (func_8005DC14).
- `t0 = expr & 0xFFF; move s3,t0` (temp first, then the long-lived copy) = a SHORT variable passed to a short inline parameter. Stores in struct FIELD order; the tpage store is just scheduled late (func_800362D4).
- Plain `move` copies of a byte loaded with lbu (then signed slt) = the variable is a SHORT (sign-extension folds to a move because the value is known to fit). A constant step kept in $fp = a step variable (func_8004EEDC).
- lwl/lwr copies from rodata into a char buffer = `strcpy(buf, "literal")` (declare strcpy; 2.7.2 expands it inline) (func_8005DF74).
- 2026-11-18 WIP retries that worked:
  - Store through `short *v` blocks a later global load from hoisting; `SVec *v; v->vx` lets it (func_8003C44C).
  - A field reloaded from memory right after being stored = another store was written in between in C
    (cse forgets after any store); the late store is just scheduled down (func_80087B6C).
  - Struct copy moving 3 words at a time with its own `la` after the prologue = the source address is not
    shared with a later call argument: the original passed fewer args to that call (func_80034AE4).
  - DEAD MULTS (mult without mflo): the unused product was assigned to a PARAMETER variable (`z = (ny * s + z * c) / 4096;` rotating in place). A dead store to a local deletes the mult too; to a parameter it stays (func_8003CCBC).
  - func_8003CD7C (dead-mult family): 3 in-place rotations of (0,4096,0). Working shape: read all six
    sin/cos first; `t = x; x = ..; y = ..;` (Z) `t = x;` `t2 = new y; z = ..;` (X) `x = (t*cy + z*sy)/4096;
    y = t2; z = (-(t*sy) + z*cy)/4096;` (Y, z dead -> its two mults stay). Find such shapes by brute-forcing
    statement patterns (scratch/t/cdb.py style) - the registers tell which value went through a temp.
  - EMPTY 8-byte frame with no stack use + plain `move` copies of sin/cos values = SHORT locals (`short sx = tbl[a] >> 2`): combine folds the sign-extension and leaves a ghost stack slot. Mix short/int per variable (copy = short, no copy = int) and read all values before the stores (func_800251AC).
  - Sound file (8005EC88..): helpers are INLINED copies of func_8005EC88 (`static inline short PlayScaled`),
    with `extern int func_8009B3F0` (int return -> the `sll/sra; move` after the call) (func_8005ED54/EECC).
  - `lhu` + mult with NO sign-extension of a short operand = both operands are short and the product is
    passed as a short argument (C narrows the multiply); a u16 field forces the extension (func_8005EFD8).
  - Jingle queue file: func_800604C8 = `short none = -1; short i = 3; int r = 3; while (q[i] == none ||
    !(q[i] & 0x8000)) { i--; r = i; if (r <= 0) break; } return r;` (a constant held in a register across a
    loop = a VARIABLE; a short index keeps the array base in a register). func_80060580 / func_800606D0
    inline it (`static inline int Scan`) and use `(short)(i + 1) < 3`, `PutMusic(i + 1)`.
  - ONE loop pointer at an odd field offset (accesses at -4/0/+2) = the array's real base symbol is earlier (grep the asm for the nearest D_ symbol used elsewhere) and the fields sit at big offsets (func_80033B98).
  - Real `div` + break with the divisor in an $s register = a SHORT variable divisor set inside the
    outer loop (`d = 683;`); retry loops with no hoisting = goto (func_8008F448).
  - Locals initialised from rodata (`int t[9][4] = {...}`) = a lw/sw copy loop from a rodata label at the
    top; read the values from the ROM and promote with --rodata (func_8008F448).
  - Each branch ending in the same field store with a different constant = the store is LAST in every
    branch (cross-jumping merges the identical `sb $v0` tails) (func_800861F0).
  - Local array initialisers whose data sit in .sdata/.data (not rodata) = write `Offs o = D_xxx;` (struct copy from an extern of a byte-struct type) so the relocation points at the real data (func_80049EC0). 3-byte lb/sb copies = struct copy of a char[3] type.
  - VOID vs INT callee: declaring a called function `extern void` vs `extern int` changes scheduling/regs even when the
    result is unused - try `int` returns when only the instruction order around calls is off (func_80050B2C: 94% -> exact).
  - gp variable accessed as `%gp_rel(D_x + 2)` = an INITIALIZED array/struct (`short D_x[2] = {0, 0};`): maspsx only
    allows gp offsets for .sdata symbols, not .comm ones (func_80035004).
  - Param copied to a register and a SEPARATE temp holding the loop's random pick (`c = rand()/d; ... chr = c;`) gives
    the extra `move` at the loop exit (func_8008B644).
  - Two identical code blocks that differ only in a constant (e.g. 320 vs 512) = one `static inline` helper called
    with a constant argument: inlining substitutes the constant AFTER tree folding, so `pos - (w - sw)` keeps its
    shape (`addiu v1,s0,-0x140; subu`) instead of being reassociated (func_80046DFC).
  - A "struct" whose fields are read in an odd order/regs may really be an int array (`s[0]`, `s[9]`): field access
    through `int *` changed the load order in a loop (func_80046DFC).
  - Extern scalar whose address is kept in a register (`la a1,D_x; lw 0(a1); ... sw 0(a1)`) = declared as an
    array (`extern int D_x[]`, use `D_x[0]`): GCC treats unknown-size objects as not small (func_80046DFC).
  - match.py ignores WHICH symbol a relocation names - `a = b = x;` with the two globals swapped still says MATCH.
    Always trust promote/verify (byte check with real addresses).
  - Return value kept in an $s register (`li s3,1` at the top, `move v0,s3` at the end) = `short ret = 1;` - an int
    constant gets rematerialized instead (func_8004627C).
  - adiff.py's aligned-equal ignores stack-offset differences (frame size!); match.py/verify catch them. A frame 8
    bytes too small with everything else equal = `int unused[2];` (func_8004627C).
  - A param copied to an $s reg at entry and copied again in a call's delay slot = the copy statement is AFTER the
    call in C (`func(); l = vol;`): reorg may fill a jal delay slot from after the call (func_8005F168).
  - Short params used raw (no sll/sra at use) are really `int` params (func_8005F168 pitch/vol).
  - A value computed into one register and copied to another right before its first use (`li a1,48 ... move s6,a1`)
    = a `short` temp assigned in the if/else and copied to the real (int) variable just before use (func_8004A310).
  - Constant kept in a register and re-materialized before each use (`li t3,0x1d0; addu v0,t3,v0`) = a `u16` local
    set to that constant at the top (no fold across the branch) (func_8004A310).
  - Chained stores `a = b = c = v;` write c first; reverse the chain when the stores come out in the wrong order.
  - Display setup/double buffer code (func_8004275C) matched on the first try with a plain `DB D_801AEDE0[2]` struct and a
    `static inline Flip()` used twice.

## Lessons from the 55% -> 60% push (2026-11-19)
  - builtin `abs()`: declare `int abs(int);` and call it. You get `bgez r; nop; negu r` (unfilled delay slot). A
    hand-written `if (v < 0) v = -v` lets reorg steal the next insn instead (func_80035004, 80062E38, 800514AC).
  - D_800D1C58/84/88 are elements [6]/[17]/[18] of `extern CPList *D_800D1C40[]`. The array form naturally gives
    the original's reload of `->n` after the NULL test - no volatile hacks (func_80081DD8, 8006FB2C).
  - Register PRIORITY tricks (global alloc): an extra harmless reference raises a pseudo's priority -
    `rem = best = n % 3;` gave `best` the right $s reg (func_80062E38, found by the permuter).
  - Reuse a PARAMETER instead of a new local when the original keeps one $s reg for both: `model = (int *)(g + n);`
    instead of a separate `q` (func_8002BDAC/8002B7F8: fixed 18 diffs at once).
  - Statement ORDER changes $s-register numbering: brute-force the order of a block of independent assignments
    with `tools/lineperm.py FILE FUNC FIRST LAST` (func_80081DD8: px, pz, x, z order; func_8003CF14).
  - `n - (k*2 + 2)` gets reassociated into `(n-2) - k*2`; `n - (short)(k*2 + 2)` keeps the original shape.
  - Sum order matters: `a + 1 + (b - c)` vs `a + 1 + b - c` (func_80081DD8).
  - Constant kept in an $s reg and re-extended with `sll/srl 16` at every call = a `short x = 0x100;` passed to a
    `short`/`int` parameter (NOT u16): func_80050440 (and 47F1C has the same pattern).
  - `int v = p->f; short t = v;` gives `lhu v0; move a1,v0` (load, then a separate copy) - func_80049FD8.
  - Comparison operand order picks registers: `abs(ang) > lim` vs `lim < abs(ang)`, `ang > lim` vs `lim < ang`
    (func_80090914 - fixed both the $a1 placement and a delay-slot fill).
  - A flag tested through a plain copy (`addu v0,a0,zero; beqz v0`) = a `short` flag set to 0/1 constants; `u8`
    gives `andi 0xff`, `int` tests it directly (func_80090914).
  - func_80093350 is the BIOS `rand()` (A0 call) - it takes no args.
  - The permuter is most useful when the base is already register-only; read its output for the IDEA (extra
    ref, reused variable) and write a clean version.

## Lessons from the 60% -> 65% push (2026-11-19)
  - BIG ONE: `do { stmt; } while (0)` around ONE statement changes gcc 2.7's register allocation without changing the
    code (the loop notes double the reference weight of every pseudo used inside -> its priority goes up). Original
    code got these from macros (`#define EVENT(e) do {...} while (0)`). Brute force it: `tools/dowrap.py FILE FUNC`
    (one statement at a time) and `tools/dogreedy.py FILE FUNC [STEPS]` (keeps the best wrap, repeats).
    Matched with it: func_8008BE68 (event macro), func_80025D8C (scale call), func_800617CC (two wraps).
  - Variable reuse is the other big lever: `tools/varmerge.py FILE FUNC` merges every pair of locals (rename A->B)
    and reports diff counts. func_800617CC: one `short n` = object-loop counter + smoothing step count.
  - A flag copied into a saved register (`move s7,a0` in the loop preheader) = flag computed into a block-local
    temp and assigned to the real variable INSIDE the `if (n > 0)` guard, after `i = 0` (func_80025D8C).
  - `for` loop whose `i = 0` sits in the blez delay slot = `if (n > 0) { i = 0; do {...} while (++.., i < n); }`.
  - Stack args are computed before register args: a ternary 5th arg stored straight into 0x10($sp) is normal.
  - `y - 0x8000 - cy` gives `li v1,0x8000; addu v0,cy,v1; subu y,v0`; `y - (cy + 0x8000)` reassociates into
    `y + -0x8000 - cy` (func_800617CC).
  - Chained stores again: `e->t = e->dur = v` stores dur first.
  - A pointer into a struct array walked by gcc's loop.c gets a BIASED base (`s2 = p + 0x172`, fields at -0x166..);
    that is still plain `p->field` with `p++` in the source (func_80025D8C).
  - Rotations that read every element before writing any (`a0 = m[0][0]; ... r0 = a0*c + b0*s; ... m[0][0] = r0/4096`)
    give the "all mults first, then all divides" shape (func_80024594 WIP).
  - 64B5C / 7F03C frame ghosts: brute force over `(q_ = field)` temps (tools/ghost.py) found nothing either.
  - Copy-variable trick: `kk = expr; k = kk;` or `int f = 0; if (..) f = 1; ... flag = f` inside the `if (n > 0)`
    guard gives the target's extra copy (func_8008650C, func_80025D8C).
  - Loop-invariant expressions written inline get hoisted by loop.c with a copy: `flags = i < 6` and
    `if (i >= 6 || j != 2)` (func_8008EFAC). With `if (i == 6)` known, `D[i][j]` folds to `j*8 + 192`.
  - `& ~0x83FF` instead of `& 0x7C00` keeps an `sra` (func_80060034). A short `x = 0x30` variable passed to
    every call gives the saved-register copies (func_8004CBC8). Hidden functions in a range must live in the
    same .c file - verify.py checks the whole range.
  - GHOST SLOTS, the easy kind (func_800786B4, 1684 bytes): a short/char variable loaded from memory and then
    compared leaves a combine `(use)` -> an 8-byte frame slot. Compare the MEMORY instead
    (`ev = X; if (X == 0x1E)` not `if (ev == 0x1E)`) to drop one; the code stays the same. To list them:
    compile with `-dr -dc` and grep `(use (reg` in the .combine dump (map each used
    pseudo back to its `(set (reg N)` in the .rtl dump).
  - A `for (i = 0; ...)` whose `i = 0` CSE can see makes a loop-entry ghost; an extra early `i = 0;` at the
    top of the function removes it (func_8003BF58 WIP: deleting the early `i = 0` fixed the frame).
  - do{}while(0) wraps also SPLIT cse: a wrap inside a loop made 3 copies of `sp+32`, which raised loop.c's
    savings*lifetime and hoisted it. Removing the wraps kept it in the loop like the original; then
    tools/varmerge.py found the last fix (merge `int k2` into `short i`) - func_80032A40 EXACT.
  - Struct pointer walked with `e++` gets a biased base; `e = &base[i]` at the loop top gives the plain one
    (func_8003BF58). Read a value BEFORE a store that may alias it if the target loads it first.
  - `switch ((short)state)` gives the target's `move v0,state` copy; `case 0: free = p; if (p[0] == 0) state = 1;`
    (unconditional assignment) lets reorg fill the branch delay slot from the fall-through; reusing `p` and
    `src` as temps fixed the rest (func_80025744).
  - An extern array declared `[]` is NOT small data (size unknown) so gcc keeps its address in an $s register
    across calls; declaring it with a small size (`char buf[8]`) makes gcc rematerialize lui/addiu after each
    call like the original (func_80049AC0). Also check signedness of stored constants (0x84 vs -124).
  - The permuter shines once only registers/delay slots differ and the base has NO do{}while(0) (pycparser
    turns them into plain blocks, so the trick is lost in its output). func_800514AC: it found
    `bd = y + 0x19` (reuse a dead short) which fixed a reorg delay-slot choice.
  - func_800376A4 WIP: `do { do { t = D_800C2668; } while (0); } while (0);` fixes the s-register order; the
    loop notes then block sched from moving t's lui/addiu into the load delay (9 diffs left).
  - Last stretch to 65% (all were "registers only" WIPs, fixed by finding how the original wrote it):
    - func_800376A4: `t--; f(t, ...)` instead of `f(t - 1, ...)` (longer live range -> right s-reg order).
    - func_800702C4: the 6-bit fraction reuses the time variable (`i = f / 64; ... f &= 0x3F;`).
    - func_8008B9AC: read the global once (`n = D_800C1E48`), one short `r` for the table offset AND the
      random pick, and the retry loop as a `goto` (a do-while let loop.c hoist the stack-array base).
    - func_800645F4: `snd = -1;` before the switch (no default) gives the original's case layout; 2-byte
      records (`w[k].surf`) give `c + k*2` operand order.
    - func_800870E8 WIP: a bare `return;` in a pointer function (the original returns whatever is in v0 -
      no `move v0,zero` on the early exit). Sloppy-but-real original code shows up like this.
  - General rule that won most of these: when only registers differ, look for a variable the original
    REUSED or a value it computed ONCE (globals read into a local, offsets kept), before brute force.

## Lessons from the push past 65% (2026-11-19, 66.8%)
- Cross-jumping merges identical tails: a store (or call) written in BOTH arms of an if/else becomes one
  instruction at the join, and the value is not known to cse afterwards (it reloads). Signs: the join has a
  single `sb`/`sh`/`jal`, the arms only set the register (func_8002976C `if (d > 0x24000) p->f4B4 = 32;
  else p->f4B4 = d / 4608;`; func_80068C6C life time per arm; two `func_8007D58C(...)` calls per arm).
- Same tail written twice on purpose: `x = (step - D * step) >> 1; D_800B0F19 = D;` in both arms gave the
  original's per-arm `lh; mult` with a shared `mflo` tail (func_8006B1C8).
- Early `return 0;` statements become branches to the epilogue with `v0 = 0` in the delay slot; a final
  `return 0;` after the last test instead leaves an extra `j` + block (func_800263BC).
- Split statements change register ties: `r = 0x2800000; r /= z * 320;`, `r2 = x << 9;
  r2 = ((x << 11) + r2 << 5) / ...` (func_800263BC); `p += 4; return (int)p;` instead of `return p + 4`
  (func_8003BF58); `v = b->buttons; v = ~v;` (func_80043824).
- Variable reuse again: func_8003CF14 keeps the 2nd-edge slope in `h` and the final slope in `sy` (with
  the divisor in `sx`); func_8003C5FC reuses the loop counter `short i` for all index temps.
- An inline function whose divisor parameter is SHORT turns a constant argument into a non-user temp that
  loop.c can hoist out of the outer loop (`li $s1,4` before the loop, shared by two inlined loops) - with an
  int parameter or a user variable it stays inside (func_8006B1C8 WIP). The same Ease2/Ease3 inlines give
  identical code in func_80064B5C (its explicit loop version), but neither frame ghost moved.
- Sign tokens in a macro: `#define Flip(M, a, b, c) ((M)->m[0][0] = a(M)->m[0][0], ...)` with `+`/`-`
  gives the lhu/sh copies and lhu/negu/sh negations of a matrix row flip (a multiply by 1/-1 loads lh).
- Small data: a variable at sym+2 is gp-relative in the target only if it is its own symbol: define
  `D_800AFEF0, D_800AFEF2` (two shorts), not `D_800AFEF0[2]` (func_8003C5FC WIP).
- A big frame with no stack use can be all ghost slots: func_8003C5FC's 0x80 frame is 16 ghosts, no array.
- Two stubs (`void f(void) {}`) can hide at the end of a listed size (func_80029390 + 8002975C/80029764).
- A `case 0:` next to `default:` gives the target's `x == 1 / x < 2 / x == 2` compare tree; put the cases
  in the target's body order (default first) (func_80043824 WIP).

## Lessons from the push to 70% (2026-11-19)
- A spill-free function whose frame is 8/16 bytes too big can have an UNUSED local: with no spills and no
  other locals its offset doesn't matter (func_8007E21C `VECTOR unused;` = 16 bytes; func_80033440's unused
  `short cy[4]` next to cx/cz). Don't use this when there are spills/locals (it shifts them).
- Locals are NOT promoted to SImode by this compiler (`short x` is a HImode pseudo): passing a short var
  to an int/K&R param always sign-extends; `(u16)cx` of a short cx known to be 0x80 gets dropped, but
  `cx & 0xFFFF` keeps the original's sll/srl (func_80047F1C).
- K&R prototypes (`void func_8002FD04();`) + short x/y temps reproduce the HUD calls' `(short)(cx + v)`
  conversions; full prototypes with short params gave different conversion points.
- Strength reduction: a `struct { int n; E e[]; }` table walked with `E *b = tbl->e; b++` gives the
  base+4 pointer giv the original has; one shared `int *pi` (pi[0], pi[1], pi[2]; pi += 3/6/9) for several
  loops fixed the s0/s1 swap (func_8007E21C). Index form on a global pointer is NOT strength-reduced.
- An outer loop written with `goto` (no loop notes) keeps loop.c from hoisting the inner loop's invariants
  out of the outer loop (func_8007E21C `j = 0; outer: ... if (j < 3) { j++; goto outer; }`).
- `(lim = 0x2BF20)` used in a test and the following clamp keeps `slt x, a2` with the constant register
  (a plain `x < 0x2BF20` becomes `0x2BF1F < x`) and fixes the const's register (func_80082708).
- Value reused after a char store: keep it in a QImode local (`u8 c = D_800B0CD8; p->f4BE = c;
  if (c == 1)`) - gives the original's `andi v1,a1,0xff` compare without a reload.
- Function call results reused for unrelated values share one variable in the original (t/x, k/z in
  func_80082708 share s3/s4) - reuse your variables to get the same callee-saved assignment.
- The model/decal drawers (func_800313BC) matched first try once written with libgpu macros
  (setlen/setcode/setSemiTrans/addPrim) and scratchpad constants (`*(int *)0x1F800384`).

## Lessons from the push to 75% (2026-11-20)
- **Where "ghost" stack slots come from.** When a short/char field is loaded into a narrow pseudo and then
  sign-extended with two shifts, combine folds the three insns into one `lh`/`lb` and leaves a
  `(use (reg N))` insn behind. Reg N never gets a hard register, so reload gives it an 8-byte stack slot
  that nothing reads. These slots sit after the real spill slots, so they only change the frame size.
  To see them: `cc1 ... -g -dc` and grep `(use (reg:SI` in the `.combine` dump; the line notes say which
  source line made each one.
- **Frame-size-only mismatch (all code equal, frame N*8 bytes short): fake fix.** Declare `int g;`
  (never set) and put `__asm__("" : : "g"(g));` at the end of the function. g is live for the whole
  function, so it gets no hard register and reload gives it one slot after the spill slots. One per 8
  bytes. Used in func_80064B5C (one) and func_8007F03C (two). The "r" and "X" constraints don't work.
  An unused local array does NOT work here: it lands before the spill slots and shifts them all.
- **GCC drops a (short) sign-extension because it "knows" the value fits.** combine ORs the known bits of
  every set of a pseudo; if all sets are small (e.g. `w = lbu ...` or `w = 0x60`), `0x1E0 - w` is known
  to fit 16 bits. Fake fix (func_80048A0C): `__asm__("" : : "g"(w));` before w's first set makes w live
  at function start, so combine stops trusting its range.
- A local `register int n asm("$7")` reproduces `subu a2,a3,a2` tails (7 kept in a3), but the scheduler
  then puts `li a3` before `li a0` (func_8005C2EC still 1 insn off).
- promote.py fails if the file has its own u8/s8/... typedefs (they clash with common.h). Remove them
  first, and never chain `promote ... | tail && rm` (the pipe hides the failure).

## Lessons from the push toward 80% (2026-11-20)
- **Register asm variables fix pure register-numbering diffs.** `register int x asm("$N");` pins a
  local to a register. Works best for callee-saved roles (s0-s7/fp) or short-lived temps; pinning a
  caller-saved register that other code also uses moves those uses elsewhere and makes things worse.
  Used in func_8006B1C8 (step in s6), func_8002ADA8, func_800330D4, func_8008BAF8, func_80082708,
  func_8008727C. Always mark them `/* FAKE */`.
- **`__asm__ volatile("" : : "r"(a), "r"(b));` is a scheduling barrier.** It fixed instruction order
  when pinned registers were loaded in the wrong order (func_8002ADA8, func_8005C2EC, func_80043824).
- **Hide a constant from GCC:** `__asm__("" : "=r"(v) : "0"(v));` makes v opaque, so GCC keeps it in a
  register (func_8005FF14: the CD read mode held 0 in s2 for an `ori a2, s2, 0x80`).
- **Natural fixes found this round:** a short loaded through a `(signed char)` cast gives the
  lbu + sll + two sra pattern (func_80073E44); `x = t % 3;` BEFORE the `t / 3` store puts the
  quotient in the right register (func_80082708); reuse of a dead local for a repeated constant
  (`s = 0x20; f->f26 = s; f->f27 = s;`, func_800330D4); reusing c for the character id instead of
  ch (func_8008BAF8); `switch (mode)` instead of an if/else-if chain (func_8008727C); case bodies
  that end the same are cross-jumped by GCC, so write them out in full rather than with a goto.
- func_80043824 had the stick bytes in the wrong order (lx, rx, ly, ry is right).
- A new particle loop matched quickly with pointers (e = D_800E0C20; d = D_800D73D0) rather than
  array indexing: GCC 2.7 then makes the extra pointer IVs the original has.

## Lessons from the push toward 82.5% (2026-11-20)
- **Siblings are the fastest wins.** func_80061FC0 was written from its sibling func_800628FC, and
  func_80026F3C from func_800276E8: same macros, same types, often a first compile above 90%.
- **match.py masks `j`/`jal` targets; only verify.py checks them.** func_800628FC "matched" in match.py
  but a `break` had to be `goto found;` (it skips the following `if (r->pad == -1)` check).
- **Pin the RESULT register, not the operand.** When a sum lands in the wrong register because GCC tied
  it to a dying operand, `({ register int s_ asm("$2"); s_ = a + b; s_; })` fixed it (func_8007B800);
  pinning the operand instead moved other things around. A pinned sum plus pinned `dx` fixed the
  distance tests in func_800628FC; func_80061FC0 needed the term kept live past the sum with
  `__asm__ volatile("" : : "r"(dd), "r"(sum));`.
- **A pinned variable copied straight from memory is often ignored** (CSE substitutes the memory
  value). Pins stick when the variable is computed or changed in a loop.
- **A hard-register set is never hoisted out of a loop.** To get a pinned loop invariant after the
  loop-entry test (as loop.c places invariants), write `if (cond) { x = ...; do {...} while (...); }`
  (func_80026F3C).
- **Stack slot order follows declaration order** (earlier declared = lower address, spills after all
  locals); swapping two short declarations fixed spill offsets in func_80026F3C. Unused locals still
  take stack space and their stores stay (func_800342B8 zeroes parts of an unused SVECTOR array).
- `(u8)(f->u - 1) + f->w` gave the `addiu 0xFF` + `addu` form for "u + w - 1" on u8 fields.
- Reusing a variable is real: in func_80081170 the original put range*2 in `best` (dead there).
- `cond ? &a : &b` vs `if/else` vs `x = &b; if (cond) x = &a;` all give different branch layouts; try
  all three when only a beqz/bnez + j differ.

## Lessons from the push toward 85% (2026-11-28)
- **Variable reuse decides register allocation more than anything else.** Three wins in a row came
  from making one variable do several jobs, as the original programmer did:
  func_800859EC (2 KB) went 89% -> 100% by using one `j` for the lift angle, the pulse value and the
  attached-part loop, and the obj-loop counter as the same variable as `idx`; func_8004F688 (3.5 KB)
  jumped from 92% to 99% when the place-layer value reused `mode` (the switch variable), which put it
  in t0. When the target puts two unrelated values in the same s-register, try making them one
  variable before anything else. A loop counter in a lower s-reg than expected is often a reused var.
- **Inline-function parameters make copies.** The place digit block of the HUD functions is an inline
  `Place(p, x, y, layer)`; its parameters are new pseudos (sll/sra copies into other s-regs). Param
  types matter: int params from short caller vars (func_8004F688), short params in func_8004E2A8.
- **Unused BLKmode locals keep stack space.** func_8004F688 needed one unused 8-byte struct in the
  inline (frame 0x70 vs 0x68); verify reports the frame (`addiu $sp`) even when adiff says 100%.
- **`x * 48` as a real `mult`** with the constant in its own register: the multiplier was a u16
  variable (`k = 0x30; ... * k`, loop `x += k`). A literal gives shifts.
- **`t ? a : b` into a variable that appears in t** (`j = j < 16 ? j * 256 : (48 - j) * 128;`)
  evaluates into a temp and then converts (safe_from_p), matching `sll $2...; sll $16,$2,16`.
- `(D_800B0D90 & 0x3F) << 6` kept in place needs `u16 t` (an int is folded into the index shift).
- A buffer address kept in an s-reg across a call came from a `char *str = D_800DFD98` local.
- The permuter found a one-line fix (a copy `s2 = str` before the call, marked FAKE) for an argument
  register loaded early; let it run for 5 minutes once only 1-3 instructions are left.
- jump tables: pass `--rodata ADDR` (the first jtbl address) to verify.py and promote.py, and keep an
  explicit `case 0: break;` when the table starts at 0.
- func_8004CEA0 (3.1 KB) went from 99.2% with two fakes to EXACT with none: the HUD's 0x60 layer
  is a `short a` passed to int parameters, so each pair of calls copies it into s0 (`move $s0,$s2`);
  an int `a` gives `li`, a u16 gives `andi`. The place block is the same inline Place as elsewhere,
  and the buffer is a `buf = D_800DFD98` local in the blocks where the target keeps it in s0.
- A symbol in the middle of a struct array (D_800C3404 = D_800C30A8[0].lap) must be written as
  `D_800C30A8[k].lap[i]`; adiff hides the wrong %lo offset, verify catches it.
- 4E2A8: the permuter replaced the literal 0x60 with an int `layer = 0x60` set between `x = w->x` and
  `y = w->y` (still with one pinned copy) - an int layer variable is the other common HUD shape.

## Lessons from the push toward 87.5% (2026-11-28)
- **Find the sibling first.** func_80027DE0 (3 KB) matched on the first compile after func_800289A0
  was done: same loop, same spills, only the draw calls differ. func_8002C328 was assembled from the
  matched func_8002B7F8 (clip test, GT4 fill) plus func_8002ADA8's hidden helper func_8002B71C (as an
  inline, called three times with levels 3/2/1 - the calls are tail-merged).
- **Repeated tails per case.** In func_800289A0 each switch case ends with its own
  `if (r && !((par + (int)o) & mask)) cnt = mask >> 2; else cnt = 0;` and GCC tail-merges them; writing
  it once after the switch gave a different spill choice (mask lost its register).
- **Spill-slot order = declaration order** of the spilled variables (`int mask, i, save, par, skip`).
  verify catches wrong slots even when adiff says 100%.
- **Scalars at 0x800B0BA0/2/4 were one SVECTOR**: maspsx uses gp only for the exact symbol, so `.vx` is
  gp-relative and `.vy/.vz` are lui-addressed; declaring three shorts let GCC reorder the stores.
- **MEM_IN_STRUCT aliasing**: a store to a struct field was kept before a load of `D_800B0BA8` only once
  that global was declared as an array (`D_800B0BA8[0]`); a scalar is assumed not to alias a struct.
- Calls written as `cond ? a : b` argument vs `if (cond) f(a); else f(b);`: the target had the second
  (both calls tail-merged into one jal), seen as `a0` being computed inside each branch.
- Loop-invariant `&D_800E3A40` was hoisted out of both loops only when written as the array name
  (`D_800E3A40[0] = lvl; f(..., D_800E3A40)`), not through an `int *q` local.
- **Read the loop dump when a constant is hoisted wrongly** (`cc1 ... -dL`, then `x.i.loop`). loop.c
  moves an invariant only if `threshold * savings * lifetime >= insns`, and the threshold drops by 3
  after each move. In func_800474E8 the target hoisted one extra invariant copy (`wh = white` at the
  top of each loop pass), which used up threshold so the 0xFF000000 constant stayed in the loop.
- **Operand order of `addu` shows the source's grouping.** fold reassociates `a + (b - 1)` into
  `(a - 1) + b`, so to get the target's `h + (y - 1)` write `y + (h - 1)`; for `x = x + 1 - w` write
  `x += 1 - w`; `x += gw + 1; x -= sp;` gave the target's two-step form.
- **A range check folds to one compare.** `if (d >= '0' && d <= '9')` with `u8 d` gives
  `addiu -48; sltiu 10` plus the `andi 0xff` on the table index that `d - '0' < 10u` never gave.
- **`(u8)ch == K` vs `c == K`**: when the target compares `andi(ch)` while storing `ch` itself to a
  stack `u8 c`, cast `ch` in each compare; comparing `c` adds a register copy.
- **Compare order changes scheduling**: `ty > D` and `D < ty` are the same test, but only `ty > D`
  loaded D after the sum, as the target did.
- **Types of temps move registers**: `u16 gw` (not u8) and `short wh` (not int) fixed the last
  register swaps in func_800474E8; try the other integer types before anything clever.
- **adiff 100% is not verify**: a `sizeof(POLY_FT4)` (40) where the game checks 0x34 shows up only as an
  immediate difference that adiff masks; verify caught it.

## Lessons from the push toward 90% (2026-11-29)
- **Look for SVECTORs among the globals first.** Three or four shorts at X, X+2, X+4 are usually one
  struct. Declaring them as one fixed func_8002CEBC (camera angles kept before the scratchpad copies)
  and lifted func_8003C5FC from 80% to 96% in one step. A quick script that lists adjacent globals in a
  file finds the candidates.
- **Two copies of the same `if` body can be the original.** In func_80064738 the target reloaded `pos`
  and tested `old` without a sign-extend; the fix was `if (old < 0 && pos > 0) v = ...; else if (old > 0
  && pos < 0) v = ...;` (GCC cross-jumps the two bodies into one, but CSE no longer follows the jump).
- **A limit kept in a variable stays a register compare.** `lim = 0x4000; ... else if (pos > lim)` gives
  `slt lim, pos`, while the constant gives `slti pos, 0x4001`; `-lim` still folds to a constant.
- **A pointer local for one of two constant addresses** (`VECTOR *v = &SCRATCH->pos`) fixed which of the
  two address registers was set up first in the prologue.
- **Short temps**: `short i, b, c` (not int) gave func_8003C5FC's last register choices.
  `tools/typesweep.py FILE FUNC` tries every integer type for each local and keeps what helps.
- Statement-order searches (all orders of 5-8 independent statements, a few hundred compiles) are cheap
  and found the right order in func_8002CEBC and func_80030AD8.
- **One temp for two swaps.** func_80036A34 rotates two 4-byte arrays; the target used the same temp
  for both rotations (`tw = u[3]; ...; u[0] = tw; tw = w[3]; ...`). Two temps shifted every register.
  The permuter found it; it is worth running on any function whose diffs are only register numbers.
- **Statements that store the same constant can be written in any order**; match the target's store
  offsets (func_80036A34 pairs `t->r0` with `t[4].r0`, not the mirrored corner).
- **Compute values before the stores that could alias them.** func_8006FB2C's lerp loads `a[1].y` and
  `a[1].z` before the store to `o1[0]`; writing `dx/dy/dz = a[1] - a[0]` first (then the six stores)
  took it from 72% to 97%. Likewise `x2 = D_800B0BFC; z2 = D_800B0C0C;` (reusing dead parameters
  for the next call's arguments) fixed func_8003DA18's register choice.
- **Rebuild a function from its matched sibling.** func_80037018 and func_80037364 are the same sprite
  code with different sizes; once one matched, copying its source and changing the constants matched
  the other (`w = scale * 2 * t / 64`, not a pre-folded constant).
- **An empty asm copy is the fix when the target has a `move` you cannot get from C.** GCC's CSE folds
  `s = snd;` away, so a copy the original made (often a parameter of an inline helper) disappears.
  `__asm__("" : "=r"(s) : "0"(snd));` makes a copy CSE cannot see through. This matched three
  functions at the end (mark it FAKE):
  - func_8007A7F4: the 2D sound call takes a copy of `snd` made before the menu test.
  - func_80033440: `sv = sn` and `r = hw` copies for the skid corners, plus
    `__asm__ volatile("" : "=r"(q) : "0"(0xF))` to keep the decal size 15 in its own register
    (a plain `q = 15` gets hoisted out of the loop).
  - func_8006FB2C: splitting `sin >> 2` into `<< 16` (load), an asm, then `>>= 18`, inside a statement
    expression, put the `a[1].z` load between the sin load and its shift.
  Where the asm goes matters; a small script that tries it before each statement finds the spot.
- **Read the target for copies first.** A `move` between two registers right before a use (not right
  after the value is computed) almost always means a second variable or an inline parameter.

## Lessons from the 90% → 95% push (2026-12)

- **Empty asm *use* keeps a value alive.** `__asm__("" :: "r"(cx));` after a statement makes GCC keep
  `cx` in its own register until that point, so a later division copies it (`move $5,$4`) instead of
  working in place. This was the last 4 instructions of func_80029F40 (mark it FAKE). Try it after
  every statement near a missing `move`.
- **`do {} while (0);` is a scheduling barrier.** It ends the basic block, so the scheduler cannot move
  stores or loads across it. It fixed the `sh` before `lh` order in func_80029F40's tail (copied from
  the matched sibling func_80029390) and is the tool for store-order problems in long init blocks.
- **`tools/stmtsearch.py`** hill-climbs the order of the lines in a block (random moves, keeps
  non-worse). Give it read-after-write pairs as constraints ("A<<B;C<<D"), or it will happily score
  better by reading a field before it is written. Barrier lines (`do {} while (0);`) and temps can be
  added to the block as movable units.
- **Struct vs scalar stores schedule differently.** GCC 2.7 assumes a store to a struct/array element
  at a fixed address may alias loads through a pointer, but a plain scalar global does not. If the
  target keeps `sum; store; next sum`, make the stores array/struct refs (`D_800DFD8C[0] = ...`); if
  the target hoists loads above the stores, make them plain scalars.
- **Loop-local variables.** Declaring `int x, y, z;` inside a loop body (not reusing the function's
  x/y/z) let the loads be negated in place (func_8007D660 64% → 72%).
- **The squared-distance pattern** in func_80029F40 was `dx = ...; dx *= dx; d = ...; dx += d * d;
  d = ...; d = dx + d * d;` - the accumulation and which variable holds which term both show up in
  the register numbers.
- **`o = D_800D8014[j - 1]`** (a second symbol 4 bytes into the array) gives the loop pointer its own
  `lui/addiu` constant instead of reusing the array base the code before the loop had in a register.
- **Check the frame size by hand**: adiff ignores stack offsets, verify.py does not. A `char
  unused[N]` local sets it.
- **GCC 2.7's scheduler flushes its pending memory list (~32 refs).** In a long run of field stores the
  insn that hits the limit gets a dependency on everything before it, so it acts like a barrier. That is
  why func_800609F4's init block needed one exact statement order. `tools/unitsearch.py` (restarts +
  hill climb over groups of lines, scored with `adiff --strict`, i.e. offsets count) found it where
  one-line moves (stmtsearch.py) were stuck. A pointer load like `t = *ptr++` also orders every later
  store through another pointer after it (they may alias).
- **The original code reuses variables.** Three matches came from that alone: func_8005D080 used its
  column variable `u` as the clip-copy counter, func_80026A50 put the light value in `k` (the random
  state) and func_8009004C reuses `i`, `j`, `dy` after its loops. `tools/varmerge.py FILE FUNC` tries
  every same-typed pair (`--apply A,B` writes the merge). CHECK EVERY MERGE BY HAND: it happily merges
  variables whose lifetimes overlap (that changes the program; it is not a match).
- **Separate variables per branch.** A variable used in both arms of an if/else is a global pseudo and
  is not tied with its temp; giving the first arm its own variable (`int a0 = -X;`) let the load and the
  negate share a register (func_8005D080).
- **Recompute instead of keeping a temp across a call.** If the target recomputes `v - skip` after a
  call (no callee-saved register for it), the source wrote the expression again.
- **Inline functions are visible as parameter copies** (`move $9,$3` of a value that is never changed):
  func_80037B80's PutSprite took byte parameters (u, v, w, h, r, g, b, code) that fold into the packed
  constants only inside the body, so the `lui/ori` of the constant comes after the range check. GCC also
  cross-jumps the identical tails of the inlined copies.
- `adiff.py --lcs` gives the true LCS (difflib's greedy match can misalign long functions) and `--strict`
  counts offsets/immediates too.

## Lessons from func_8006B828 / func_8009004C (2026-12-21)
- Register allocation follows global.c priority = floor_log2(refs)*refs/live_length (refs weighted x2 inside a loop).
  Read `Register N used X times across Y insns` in the -dl .lreg dump to see why a pseudo got / lost a register.
  If the target spills a counter to the stack and keeps another, change ref counts (e.g. reuse the same short
  variable for an earlier unrelated value - here the sound id and the loop counter were one variable).
- Loop-invariant constant hoisting (loop.c): moved if threshold*savings*life >= insn_count, threshold ~29 and it
  drops by ~3 per moved movable. `-dL` dump lists every movable with life/savings. Life of a constant = distance
  from its set to its last use, so statement order (and `0x1000 == x` vs `x == 0x1000`) decides what is hoisted.
- Splitting grouped `case a: case b:` labels into separate identical cases adds refs to a hoisted constant
  (cross-jumping merges the code again).
- Small inline helpers (static inline) give param copies with long lives (hoisted 0x3C in Anim()).
- `short e` with `(u16)(r->ang + e) & 0xFFF` keeps a copy+negate in separate registers without extension.
- Squared distance: `dy = x - x9; dx = dy * dy; dy = y - y9;` (reuse) fixed the last register in 9004C.
- tools: random interleaving search of a case body against verify finds scheduling-safe
  orders fast; permuter found the `tbl` pointer variable and the `- -` add-order trick.
- func_8005E38C: a value the target recomputes (`r.x = x + sx / 4` again inside the later branch) instead
  of a temp kept across calls; the permuter found it by inlining `ty` back into `y + sy`.
- func_8006B828 case 6: a hoisted constant needs a long life (savings*life >= insn_count/threshold); the
  winning order mixes the copy statements between the 0x1000 stores. A random "merge" search of a case body
  against verify.py found it in ~15 minutes.
- Still open at 94.5%: 26A50 (r=&D_800C49BC hoisted after the 1/4 constants), 632BC (tail angle load
  scheduled late), 81170/7D660 (register rotation of long-lived locals), 30474/30AD8 (param registers).

## Lessons from the push to 100% (2026-12-22)
- **Hand-written assembly** (functions splat marks `/* Handwritten function */`) is kept as a top-level
  `__asm__` block: `tools/asmwrap.py FUNC "note" > f.c` writes it. It needs `".set\tnoreorder"` with a TAB
  (maspsx then leaves it alone) and `.ent/.end/.size`. Write `break 1` and GTE ops (`dpcl`) as
  `.word 0x...` (our gas encodes `break 1` differently and maspsx rejects `break 1, 0`). Done: 203F0, 20150,
  20288, 203BC.
- **Texture-table globals are array elements.** `D_800E0040/42/50/52` are `D_800DFF00[20].tpage/.clut`,
  `[21]...`, and `D_800DFFF0` is `D_800DFF00[15].tpage`. Written as array elements they are "in struct",
  so GCC 2.7 keeps their loads after the varying-address sprite / prim stores (a scalar global is assumed
  not to alias those stores and gets hoisted). This alone matched 32120 and 30AD8.
- Sprite batch writers (30474, 30AD8, 30D78) use one order: xy, z, size, rot, tpage, tex, code, then
  `if (++D_800B0A8C >= 64) { func_80011E3C(D_800DF688, D_800B0A8C); D_800B0A8C = 0; }`.
- Parameter types matter: 30474 needed `u16 w` and `u16 flags` (int gave other registers).
- `tools/verify_all.sh` now checks every function in each file (not just the one in the file name), and
  checks tail aliases (`func_B = func_A + OFF`) by verifying func_A over the tail too. It found that
  func_8008AAC8 was `static inline` and so never emitted on its own: plain `inline` emits the out-of-line
  copy and still inlines the call.
- `adiff.py --ops` compares mnemonics only (registers ignored): a quick "is the structure right?" score.
  Near 98-99% means only register allocation / scheduling is left.
- A target that reloads a just-stored stack value (`sh a2,8(sp)` ... `lhu v0,8(sp)`) means that pseudo got
  no hard register and reload used its REG_EQUIV memory: the original had one more live value there.
- Loop hoisting can miss by one insn: 30D78's 0x2C808080 (savings 3, life 3) needs insn_count <= 234 and
  ours is 235-236, so a FAKE `code` variable stands in for now.
- func_80081DC4 is `int f(void *p) { int unused[4]; return 0; }` (the frame comes from the unused array).
- func_80025A5C (inside 259DC): the copied value had to be `short v` (int gave other registers), and an empty
  `do {} while (0);` (FAKE) keeps the header store before the size load.
- func_80030D78 (3 inlined sprite writers): the macro must behave like an inline function - its block
  starts with a copy of the argument (`{ u16 rot = ROT; int rx = ...; int ry = ...; int rz = ...; ...}`).
  The copy gives the `o->rot` load an in-block use, so it is scheduled after the scratch loads like the
  original, and block-local rx/ry/rz get fresh pseudos per copy (fixed the registers). The rot value for
  case 0x40 is computed before the macro. The table-entry globals had to stay separate symbols
  (`D_800E0040[0]`, `D_800E0042[0]`): one `D_800DFF00[20]` base is hoisted into a saved register in a loop.
- func_8002FD04 (rotated sprite, 1844 B): matched once the C reused two temps the way the original did:
  `t` is the rotation temp AND corner 0's screen x, `ty` the rotated y AND corner 0's screen y. The permuter
  pointed at it (it merged x0 into t). Watch out when adding a temp: a local named `u` silently shadowed
  the `u` texture parameter (the permuter "fixed" it with a copy - a sign something was wrong).
  The last insns were fixed by putting `D_800B0B08 = tex;` after `D_800B0EEC += sizeof(POLY_FT4);`
  (order of the trailing global stores changes the final block's scheduling).
- func_80026A50: storing the rotation matrix in column order (m[0][0], m[1][0], m[2][0], m[0][1], ...)
  fixed the sin/cos load order before the prologue and let the old `__asm__` register hack go (now 7 words).
  Still open: a user variable set after a jump inside a loop is only hoisted if all its uses are in that
  block (loop.c), and then CSE turns its uses into absolute addresses; the target's hoisted `r` after the
  loop constants doesn't fit either case yet.
- func_8003D240: `y + D_800B0F62 > expr` (y first) shortened y's life and swapped its saved register with
  x0's; using the later `vu` variable as the first rotation temp (`vu = ...; u = vu;`) fixed the copy.
- WARNING: permuter outputs can change behaviour. scratch/w/3e.c (the old "104 words" 3E59C) only got
  there because the permuter replaced `mm.m[1][1]` by `k0` after k0 had been overwritten. With that fixed
  it is 65.6%. Always re-read permuter changes for semantics before keeping them.
  A generator/search script works for 3E59C (rotation order, statement orders,
  forms); best clean result 65.6% (scratch/w/3e_clean.c). Our build saves an unused s0 (reload spill),
  the target uses no saved registers at all.
- func_800632BC matched by (1) putting the z store before the heading update (the target loads p[0].z
  before the heading store, so in the source the z statement comes first) and (2) writing the rotation
  inline in the stores (`r->x = ox + ((dx * c + dz * s) >> 12);`) instead of r1/r2 temps. Temps vs
  inline expressions change pseudo lifetimes and so the registers; the permuter found (2) by inlining r2.
  The old `register ... asm("$4")` pin was no longer needed. tools/inlinesearch.py tries this
  (inline each single-use temp) automatically.

## 2026-12-22 (later) lessons
- **Variable reuse decides register allocation.** GCC 2.7 gives one hard reg to a whole user variable (no live-range
  splitting), so WHICH variable holds a temp matters. 3D240 went 89% -> 94% by sweeping "which existing variable is
  the rotation temp / the if-block projection" (vu = first temp AND later velocity, nx = projection AND second temp).
  A target `move $6,$4` that our build ties away = the source var is live elsewhere (it is one of the other vars).
  Script idea: coordinate search over (slot -> variable name), check semantics after.
- **A flag can be another branch's loop counter** (81170: the mode-0x81 flag reuses k from the mode-6 loops, +1%).
- **Compare-before-clamp**: when the target computes `slt` for a later `if` early (63C24 `v11 < v10` before the
  `v11 < 0` clamp), the source has a flag computed there - and it changes semantics vs testing after the clamp.
- **(s8) on a random byte**: `lb` vs `lbu` from D_800B0BCC means a cast to s8 at that use.
- **Inline helper vs macro**: if the target evaluates a helper's args AFTER the helper's first `if` (4E8E8 Panel),
  it was a macro, not an inline function (inline args are computed before the body).
- **No `andi 0xff` on r/g/b args** = the caller's prototype had short/int there even if the callee's real one is u8.
- **26A50 r-hoist order** (still open): sched2 ties go by LUID; hoisted movables keep scan order, so `r` must be
  found AFTER the inner-loop constants 1/4. A user var after a jump is only movable if all uses are in its block;
  set inside the if-body it IS hoisted in the right place, but CSE then folds every r->field into absolute
  addresses. Needs a non-user pseudo or a CSE-opaque value - not found yet.
- **$gp needs a definition in the file**: `extern s8 X;` gives lui/lb even under -G8 (--asG 0). Define it (`s8 X;`).
- **Saved-but-unused register** (81170 saves $19 and never touches it): some pseudo got $19 in global alloc and
  all its insns vanished later (reload). Our build without the fake pins uses one saved reg less - a hint that the
  original has one more long-lived variable (or a param copy) than our source.
- **7D660 reads via a pointer register**: the target reads D_800DFD88.x/y/z through a `la` base ($21 hoisted in the
  wheel loop, $17 before section 1) but stores absolute; the stored value is NOT forwarded to the read. That is a
  pointer/other-symbol read vs symbol store (CSE can't see they alias). Our multi-symbol trick (D_800DFD80[2] etc.)
  mimics the no-forwarding; a real pointer variable tried at 3 spots scored lower so far.
- **Loop-invariant temps written by hand**: if the target computes `x >> 10` BEFORE the loop's entry test (blez),
  the source had explicit variables for it (63C24 qx/qy/qz). GCC's loop hoisting puts them AFTER the entry test.
- **Statements after a macro's `if`** (4E8E8 panel 3): when the target computes a copy/sum at the join label of a
  helper's highlight test, those assignments sit between the test and the call in the source.
- **A short var assigned once from a constant** keeps known bits for combine (no sign-ext on `bx - 32`, `ori` for
  `bx + 32`), while a re-assigned one loses them; give the "constant" its own variable.
- **Assignment inside an argument**: target `addiu $5,$y,21; move $y2,$5; ... addiu $5,$5,-12` (temp in the arg reg,
  copied to a callee-saved var) = `func(..., (y2 = y + 0x15) - 12, ...)`. A separate `y2 = y + 0x15;` statement
  computes straight into y2 instead. This took 4E8E8 to 100% code shape (only callee-saved numbering left).
- **One function-scope variable for a macro's local** (4E8E8 `c`): each `{ short c; ... }` expansion is its own
  pseudo and can land in a different reg; the target used one variable for all four panels.
- **ternary vs if/--**: target `move $4,$17 (delay); addiu $4,$17,-1` = `j = c ? s - 1 : s` (CSE keeps s); the
  second time `addiu $4,$4,-1` = `j = s; if (c) j--` once s dies after the copy.
- **SOLVED 4E8E8: phantom refs.** Global-alloc priority uses reg_n_refs counted by flow, BEFORE combine folds things.
  When the target gives a variable a better register than its visible uses justify, it is also set+used somewhere that
  combine folded (`y2 = y - 0x15; f(y2 - 12)` -> `addiu $5,$y,-33`). Here the PANEL macro assigned the shared x / y2.
- **Canonical reg in CSE**: after `j = s`, GCC replaces s by j only if j outlives s (last use later). Block-local
  `j` per macro expansion gives `addiu j,s,-1` in the first copy and `addiu j,j,-1` in the last. Function-scope j
  gives `j,j` everywhere. So this pattern = a macro/block with its own locals.

## 2026-12-22 evening: chsearch.py cracked 7 functions (81170, 3D240, 63C24, 3E59C, 24594, 24AB4 + 4E8E8 by hand)
- **Recipe**: get the SHAPE to ~98% by reading the asm, then list every plausible alternative (statement order, which
  variable holds a temp, operand order, types) as [[a||b]] choices and let tools/chsearch.py anneal (~30 tries/s, 5-8 min).
  Always finish with verify.py, then cut the result down to the simplest exact form.
- **Look at which register a temp lives in**: if it is a named variable's register, the source reused that variable
  (63C24: px/py/pz are also the rotation temps AND the final impulse vector).
- **`bgez / move / negu` = abs()** (GCC builtin). Hand-written `if (x < 0) x = -x` schedules differently.
- **Recomputing `cnt / 4`** instead of a saved variable raises cnt's ref count, hence its register priority (81170).
- **Operand order of a - b**: `(-b + a)` loads b first (3D240's last 2 words).
- **26A50 theory**: direct global accesses go through a compiler temp (hoistable after a jump; base = first field
  touched). Prologue exact with `.x` touched first, but the body needs an opaque pointer. Not solved.
- **7D660 lead**: `volatile` texture bytes + u16 variables give the target's 5 separate loads (scratch/w/7d_volatile_u16.c); order still off.

## 2026-12-22 night: getting rid of the fakes (23 files with asm/register pins -> 4)
These replace the older "fake fix" recipes above. In every solved case the real answer was ordinary C:
- **Reuse a variable** (628FC, 61FC0, 2ADA8, 82708, 33440). Two pins on the same register = one variable. A constant held in
  a variable that is set twice also schedules earlier and is allocated differently (reg_n_sets > 1). `tools/reuse.py FILE FUNC VAR`
  tries every place in a function.
- **`short layer = 0x60;` / `u8 n = 7;` set early** (4DAE0, 4E2A8, 5C2EC). The widened copy used later is a separate register
  that GCC no longer knows is constant (no REG_EQUIV, so its live length is not doubled) -> better register, one shared `li`.
- **Copies that CSE folds away** (`sv = sn`, `s = snd`; 33440, 7A7F4, 29F40): the copy survives if the variable is mentioned
  again further down, even by a store that is later deleted (`s = 0;`).
- **abs() on a value that is never negative** (48A0C `w = abs(info.w)`) compiles to nothing but makes GCC forget its range,
  which keeps a sign extension.
- **`mode = 0; ... mode |= 0x80;`** (5FF14) instead of `mode | 0x80` at the call.
- **Repeat calls in both branches** (26F3C, 43824): `if (c) { f(a); g(); } else { f(b); g(); }`. GCC merges the tails, but the
  extra references change register priority. Same for `if / else if` instead of one big `||` with commas.
- **Write `&cam->lm` out each time** (26F3C) and let the loop pass hoist it, rather than keeping a pointer variable.
- **Plain `s*a + s*b`** (330D4) instead of `(a + b)*s`: GCC does the factoring itself.
- **Statement order of plain stores** (330D4, 33440) alone can move a constant into its own register.
- **Unused local array** = bigger frame without asm, when no spill slots follow it (6B1C8).
- **Empty `do {} while (0)`** next to other fakes can be what forces them (870E8). Remove everything, then re-solve.
- **Shared helper**: if a sibling has an inline helper for the same code (Place() in the HUD functions), use it.
- Tools: `tools/defake.py` (random plain-C rewrites scored against the exact version; FOC=from-to favours source lines),
  `tools/reuse.py`, `tools/ghost.py` (looks for a natural hidden stack slot; found none for 64B5C / 7F03C).
- Still open: 6B1C8 (`step` needs <= 7 references, has 9), 7B800 (second product in $3 for the x/y rows only).

## 2026-12-23: 26A50 solved, 7D660 406 -> 161 words
- **26A50: `do { r = &D_800C49BC; } while (0);`** right before the pointer's uses. The LOOP_END note ends the first CSE pass, so r
  stays opaque and its uses are not rewritten to absolute addresses. All uses are in one basic block, so the loop pass can
  still hoist r, and it lands after the constants that come before it in the loop. Signs of this pattern: a hoisted address
  sitting after other hoisted constants, reg+offset accesses, and values re-read from memory just after being stored.
- (Superseded for 7D660, see below: also check for GCC's constant pool.) **sym+N($gp) only happens for initialised data** (.sdata; .comm symbols with an offset use lui/%lo). So gp access to
  D_800B07B4+1..3 means a struct with an initialiser in that file.
- **The same byte loaded twice** with no volatile: a struct member read inside a call's argument list. Every stack-argument
  store makes CSE forget struct/array members, but not plain scalars.
- tools/defake.py accepts `-` instead of EXACT.c (scores against the target). On an unsolved function it drifts into
  nonsense: use it only when a few words are off.
- Tried on 7D660 and not enough: const struct, all u8/short/unsigned type mixes, reads before/inside the call, macro boundaries.
- 6B1C8 / 7B800 pins: wrapping any range of the loop body / any row in do {} while (0) does not remove them.

### 7D660 SOLVED (2026-12-23): the "struct" was GCC's constant pool
- The bytes E2 40 10 07 at 0x800B07B4 looked like an initialised struct {u, v, size, clut}. They are **not in the source**.
  They are the constants of plain `u8 u = 0xE2, v = 0x40, w = 16, h = 16, clut = 7;`. When such a variable gets no register,
  reload must widen it with an instruction that cannot take a constant, so it puts the byte in the constant pool (.sdata) and
  emits `lbu`. Equal constants share one pool byte: that is the "same byte loaded twice" (w and h).
- **Signs of a pool constant**: unexplained small-data bytes read by one function only, whose values equal constants that the
  same function also builds with `li`; the same byte loaded twice with no volatile; loads the scheduler should not have placed there.
- verify.py has `--sdata ADDR` (and the tag `verify-sdata: ADDR`), which places the pool and compares its bytes with the game.
- The rest was ordinary: `v + (w >> 2)` (a plus: GCC folds the `|` form), one colour pointer for all draws, lengths sharing
  variables, `p->f442 << 1` / `<< 2` written out each time, and `prod = y * m; out = prod >> 7;` with ONE `prod` for every
  row (sign: the last row's product stays in $3 although $2 is already free).
- How it was found: an inline-asm stand-in proved the loads were "free" in the first scheduling pass, so they had to be
  registers at that point, and reload1.c showed which registers can turn into memory.
- mergehc.py / the shared-row-variable trick were also tried on 6B1C8 and 7B800: no change, their pins stay.

GCC 2.7.2 scheduler rules worth knowing:
- priority = longest latency chain from the start of the block; ties keep source order. Loads add 1, mult adds 11.
- An insn that sets a register written only once sinks to just before its first use.
- After a loop note in mid-block, everything depends on the next insn.
- Stack-argument stores never conflict with loads from globals, so memory order is not a constraint there.

## 2026-12-23: the last fakes solved (6B1C8, 7B800, 64B5C, 84490, 7F03C)
- **7B800: a function called without a declaration.** `MakeMatrixZY` was undeclared in the original, so GCC took it to return int.
  That alone put the second product in $3 instead of $2. When one register is off near a call, try removing or changing the
  `extern` lines before touching the maths.
- **6B1C8: write the formula the way a person would.** `(step - n * step) >> 1` never matched. `-((n - 1) * step) / 2` (centre a
  row of n) gives the same instructions, the right registers AND the 16 bytes of frame that an `unused[4]` was faking.
- **64B5C: `t / 2`, not `t >> 1`.** If the value cannot be negative both give the same code, but the division leaves an 8-byte
  unused stack slot: GCC makes a sign fix, later sees it is useless and drops it without clearing its count. `-(x) / C` does
  the same. So a frame that is 8*k bytes too big with identical code = look at divisions first. `tools/negdiv.py CLEAN FAKED FUNC`.
- **84490, 64B5C: `volatile` pointer = really a table entry.** `gLevelSections[n]` is re-read after any byte store, no volatile needed.
- **Copied loops are inlined functions** from the same file: IsFarFromCameras in 7BBF0 / 7F03C, EaseTo2 / EaseTo3 / EaseRacerTilt
  in 6B1C8, RotateOffset in 7F03C (7 times).
- **7F03C: a byte divided by a u8 variable.** `u8 n = 4; g = (u8)*p++ / n;` (or an inline helper with a u8 parameter) becomes a plain
  shift once GCC knows n, but the dropped division leaves an 8-byte slot. Two such divisions = the missing 16 bytes. The bytes
  allow several pairs, so the exact place is a guess.
- How it was found: first make the source as natural as possible (a `done` flag, `if / else if` for the direction bits, inlined real
  functions), then run ghost3.py from that version. The random walk hit it in 6 minutes after failing from the older source;
  ghostmin.py cut the hit down to two lines.
- tools/deunused.py: checked the 15 functions with an unused local for the same division effect; none of them is one.

## 2026-12-23 afternoon: the "odd-looking C" files (every FAKE mark gone)
- **259DC, 29390: block header struct.** `p[-4] = 0; ... p[-3]` with a forced order was `h = (HeapBlock *)*pp - 1; h->used = 0; p = h + 1;`.
- **26A50: a spare array slot.** Seven loose addresses were fields of `gRacers[5]`. Check (address - array) % element size before
  accepting a stand-alone symbol. `r = &gRacers[5];` at the top replaced a do-while(0).
- **4F688: `/ 2` again** (`x = 0x100 - (n - 1) * k / 2`) replaced an unused struct; and a helper that returns its string,
  `DrawText(CountText(buf, n), ...)`, makes GCC copy the pointer first.
- **5D080: real vector + two plain ifs** (`if (w <= 0x100) ...; if (w > 0x100) ...;`). An `if` whose label is used once does not end
  a CSE block, two ifs on the same value do.
- **474E8: the flag was `short`, not `int`.** The mysterious per-letter copy was just its widening, moved out of the loop.
- **6B828: `gVehicleUnlocks[a][b / 32] & (1 << (b & 0x1F))`** written out both times (no pointer, no `- -`), and a
  `short full = 0x1000;` set inside the loop, used by both the compare and the stores.
- **43824: `if / else` that falls through to the common `return 0`** instead of its own early return.
- **51698: set both variables in both branches** (`else { f_ = 1; c_ = 2; }`) instead of an initialiser. It then fits every use
  of the menu macro, so the one hand-expanded copy went back to a normal ITEMB().
- **617CC: an extra step that GCC merges away.** `x = c->x; dx = -c->cx; dx += x;` per axis instead of `dx = c->x - c->cx`. Same
  instructions, but GCC counts how often a variable is mentioned BEFORE merging, so dx gets more weight and wins its register.
  This replaced the second do-while(0) wrapper; working out `d`/`e` before testing them replaced the first. So when a do-while(0) only shifts register priority, try splitting the sum.
- tools/grid.py: give it a few spots and several wordings of each; it compiles every combination. Best first tool for this job.

## 2026-12-23: the two code files on the disc (MEMORY.BIN, FMV.BIN)
- Both load at 0x800E3DD8. `MRM_OVL=memory|fmv` makes the tools use main program + that file as one image. They need `-G0 --asG 0`:
  short strings then go to .rodata, and nothing uses $gp.
- **Sony's sample programs are the best source.** The movie player is Sony's sample (strNext, strCallback, ...) with changes. Its macro
  `bound(w, 8 * PPW) * bound(h, 16) / 2` matched at once, stack size included; hand-written equivalents left the stack 8 bytes short.
  An unexplained 8 bytes of stack can be a multiplication that GCC optimised away, not an unused local.
- **Hoisting budget (loop.c).** `cc1 -dL` prints each "Insn N: regno R (life L), savings S ... moved / not desirable". A value moves out of a
  loop when threshold * savings * life >= insns in the loop; the threshold starts at about 27 and drops by 3 per move. So one more or
  one less constant set inside the loop changes what happens to the ones after it. (func_800E63C8: 0x4F was hoisted instead of 16.)
- **A label that disappears later still hides constants.** `setSemiTrans(p, semi)` with `semi` a variable set to 0 leaves an if/else until after
  the first CSE pass. Constants set before it (w, h, y) are unknown after it, so `h / 2` stays a real division (func_800E63C8).
- **Shared base register for D[0], D[1], D[2]**: plain array indexing gives it, but only if the pseudo gets a register. When it shows up as
  separate lui pairs, look for register pressure (two loops sharing a variable that should be separate), not at the declaration.
- `la D+4` with -4/+4 offsets next to `la D` with 0/4/8: normal, the base depends on which element is used first in the block.
- `while (*s == '\\') s++;` after an `if (*s == '\\')`: the copied first test is removed, but its constant is now set in two places and can't be
  hoisted. do/while looks the same in C and does not match (func_800E6BF0).
- `addiu $s,-1` right after a loop: reorg stole the increment for the delay slot and put it back on the exit path.
- **`d[-1]` in a loop** gives "li constant" before "addiu ptr,-1" at the loop entry; `*--d` gives the other order (func_800E576C).
- After `if (n != len) return`, looping to `len` instead of `n` leaves a register copy before the loop (func_800E6804).
- Error report + `return 0` twice: which copy survives cross-jumping depends on nesting (`if (left >= 64) {...} return 0;`, func_800E590C).
- Read a value back from the struct for the next three stores (`v.b = v.a`) moves the address of the struct up front (func_800E4EB0).
- `x = n - 1` as its own statement after the check (`fd--`) vs. `[fd - 1]` everywhere: a copy into a saved register (func_800E6F48).
- With a `#define strlen func_...` in the name lists, `strlen("text")` is no longer folded by GCC: use `sizeof("text") - 1`.

## 2026-12-23: building from the C code (tools/build.py)
- Each object goes to the address in its function name, its .rodata to its `verify-rodata:` address. The listings in asm/ are cut up so that
  only the parts no C file supplies are assembled. The addresses are fixed: code cannot move, so a changed function must fit in its old place.
- Variables a C file defines (for the $gp rule) are dropped from its object, and the ones in the data listing are used. This is what
  verify.py always did; both now share match.external_data().
- Found by linking everything together: func_8008AAC8 existed twice (its own file, and as the inline helper in func_8008AB5C.c). A non-static
  `inline` function is emitted as well, so the second file already made both. The single file is gone.
- FMV.BIN has 9 bytes of leftover memory in the padding after three strings, one per original source file (movie.c, Malloc.c, iso9660.c).
  Sony's assembler did not clear them. They are listed in build.py. They also mark where one source file ends and the next begins.
