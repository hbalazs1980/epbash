/* what happens after an error: the outermost script goes on with its next line; sed and grep end only themselves */
#include "sh.h"
#include "heap.h"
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
extern Str *strs; extern char *rov;
void BANKED(heap_sweep)(void) {
  char *p = hbeg; hs s; Str *f;
  for (f = strs; f; f = f->next) { xkeep(f); if (f->buf) xkeep(f->buf); if (f->segs) xkeep(f->segs); }      /* exec 3>file: it stays open */
  while (p < hend) { s = H(p); if ((s & 1) && !(s & PERM)) H(p) = SZ(s); p += SZ(s); }
  rov = hbeg;
}
u16 BANKED(heap_free)(void) {
  char *p = hbeg; hs s, t = 0;
  while (p < hend) { s = H(p); if (!(s & 1)) t += s; p += SZ(s); }
  return t > 60000 ? 60000 : (u16)t;
}
u16 BANKED(heap_big)(void) {            /* the longest free piece: one block cannot be bigger, however much is free */
  char *p = hbeg; hs s, r = 0, t = 0;
  while (p < hend) { s = H(p); if (s & 1) r = 0; else { r += s; if (r > t) t = r; } p += SZ(s); }
  return t > 60000 ? 60000 : (u16)t;
}
u16 BANKED(heap_temps)(void) {
  char *p = hbeg; hs s; u16 t = 0;
  while (p < hend) { s = H(p); if ((s & 1) && !(s & PERM)) t++; p += SZ(s); }
  return t;
}
/* what an error leaves on the heap: everything temporary which was not there when the script began and is no part of an open stream */
static char **snap(void) {
  char *p; hs s; u16 n = 0; char **t = xkeep(xm((heap_temps() + 2) * sizeof(char *)));
  for (p = hbeg; p < hend; p += SZ(s)) { s = H(p); if ((s & 1) && !(s & PERM)) t[n++] = p + HM; }
  t[n] = 0;
  return t;
}
static void sweep(char **t) {
  char *p, *q; hs s; char **k; Str *z; u8 keep;
  for (p = hbeg; p < hend; p += SZ(s)) {
    s = H(p); if (!(s & 1) || s & PERM) continue;
    q = p + HM; keep = q == (char *)pos.v;
    for (k = t; *k && !keep; k++) if (*k == q) keep = 1;
    for (z = strs; z && !keep; z = z->next) if (q == (char *)z || q == z->buf || q == (char *)z->segs) keep = 1;
    if (!keep) xf(q);
  }
}
Src *rsrc;                              /* the text of the outermost script */
void BANKED(run_top)(void) {
  static u8 eof, dp, sl, in, bk, par; static Str *f[10], *m; static Args p; static u16 bs; static Node *n; static char **sn; static Args *op; static u8 ol, rf[10];
  if (ron) { run_src(); return; }
  sn = snap();
  rsub = subs; dp = depth; sl = scope_lvl; in = interactive; rsrc = src; bs = bsp; bk = rbk = bank_now();
  op = ptop; ol = ptl; ptop = &p; ptl = sl; p = pos;
  ron = 1; n = 0; eof = par = 0;
  if (setjmp(rj)) {                     /* what the line has left behind */
    Str *t; u8 i;
    bsp = bs; rbk = bk; lon = 0;
    if (rin) { fs_chdir(rsb.cwd); opt_e = rsb.e; opt_x = rsb.x; opt_u = rsb.u; opt_f = rsb.f; opt_p = rsb.p_; }
    subs = rsub; depth = dp; cond = 0; nocase = 0; interactive = in; src = rsrc; pos = p;
    while (scope_lvl > sl) scope_pop();
    for (i = 0; i < 10; i++) { t = f[i]; fd[i] = t; if (t) t->refs = rf[i]; }     /* (after 2>&1 the file of the script would never be closed) */
    str_drop(m); fs_sweep(); sweep(sn); arith_reset(); re_done(1); awk_on = 0;
    if (flow != FL_EXIT) flow = opt_e ? FL_EXIT : 0;
    if (par) { par = 0; if (skip_line()) sh_die(status); }
  }
  while (!eof && !flow) {
    if (tr_pend) { tr_pend = 0; trap_run(1); if (flow) break; }
    memcpy(f, fd, sizeof(f)); { u8 i; for (i = 0; i < 10; i++) if (f[i]) rf[i] = f[i]->refs; } m = str_mark(); p = pos; n = 0;
    par = 1; n = parse_cmd(&eof); par = 0;
    if (n) { exec(n); node_free(n); }
  }
  ron = 0; ptop = op; ptl = ol; xf(sn);
}
/* a command whose errors must not end more than itself (LEAF in table.h) */
i16 BANKED(leaf)(u8 b, i16 n, char **v) {
  static u16 bs; static u8 obk; static Str *m, *i, *o; static char **sn; static u8 ir; i16 r;
  sn = snap(); bs = bsp; obk = rbk; rbk = bank_now(); m = str_mark(); i = fd[0]; o = fd[1]; ir = i ? i->refs : 0;
  if (setjmp(lj)) { lon = 0; if (i) i->refs = ir;      /* (else the pipe would never be closed) */
    bsp = bs; rbk = obk; fd[0] = i; fd[1] = o; str_drop(m); fs_sweep(); sweep(sn); xf(sn); re_done(1); return status; }
  lon = 1;
#ifdef HOST
  r = bc_fn(n, v);
#else
  bc_bank = b & 127; r = bcall_(n, v);
#endif
  lon = 0; rbk = obk; xf(sn);
  return r;
}
