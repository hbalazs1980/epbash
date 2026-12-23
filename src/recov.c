/* what happens after an error: the outermost script goes on with its next line; sed and grep end only themselves */
#include "sh.h"
#ifdef HOST
#define bank_now() 0
static u16 bsp;
#else
extern u8 curbank; extern u16 bsp;
#define bank_now() curbank
extern u8 bc_bank; extern Bfn bc_fn;
i16 bcall_(i16 argc, char **argv);
#endif
extern u8 depth, cond, ron, lon, rbk, rin; extern jmp_buf rj, lj; extern Sub *subs, *rsub, rsb;
void BANKED(run_top)(void) {
  static u8 eof, dp, sl, in, bk; static Str *f[10], *m; static Args p; static Src *sc; static u16 bs; static Node *n;
  if (ron) { run_src(); return; }
  rsub = subs; dp = depth; sl = scope_lvl; in = interactive; sc = src; bs = bsp; bk = rbk = bank_now();
  ron = 1; n = 0; eof = 0;
  if (setjmp(rj)) {                     /* what the line has left behind */
    Str *t; u8 i;
    bsp = bs; rbk = bk; lon = 0;
    if (rin) { fs_chdir(rsb.cwd); opt_e = rsb.e; opt_x = rsb.x; opt_u = rsb.u; opt_f = rsb.f; opt_p = rsb.p_; }
    subs = rsub; depth = dp; cond = 0; nocase = 0; interactive = in; src = sc; pos = p;
    while (scope_lvl > sl) scope_pop();
    for (i = 0; i < 10; i++) { t = f[i]; fd[i] = t; }
    str_drop(m); node_free(n); arith_reset();       /* (what else the line had on the heap is swept when the script ends) */
    re_done(1); awk_on = 0;
    if (flow != FL_EXIT) flow = opt_e ? FL_EXIT : 0;
  }
  while (!eof && !flow) {
    if (tr_pend) { tr_pend = 0; trap_run(1); if (flow) break; }
    memcpy(f, fd, sizeof(f)); m = str_mark(); p = pos; n = 0;
    n = parse_cmd(&eof);
    if (n) { exec(n); node_free(n); }
  }
  ron = 0;
}
/* a command whose errors must not end more than itself (LEAF in table.h) */
i16 BANKED(leaf)(const Bi *b, i16 n, char **v) {
  static u16 bs; static u8 obk; static Str *m, *i, *o; i16 r;
  bs = bsp; obk = rbk; rbk = bank_now(); m = str_mark(); i = fd[0]; o = fd[1];
  if (setjmp(lj)) { lon = 0; bsp = bs; rbk = obk; fd[0] = i; fd[1] = o; str_drop(m); re_done(1); return status; }
  lon = 1;
#ifdef HOST
  r = b->fn(n, v);
#else
  bc_bank = b->bank & 127; bc_fn = b->fn; r = bcall_(n, v);
#endif
  lon = 0; rbk = obk;
  return r;
}
