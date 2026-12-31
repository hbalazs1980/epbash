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
/* the free memory becomes one piece when a big block has no room. Between two commands of the prompt nothing else points to a variable (all = 1), and
   nothing in the outermost script either (a script in $(...) may stand in the middle of ${x#...}: depth). All this is in the bank of run_top:
   at 128 KB a call of another bank for every line loads it from the disk */
static void pack(u8 all) { u16 b = heap_big(); if ((all || b < 4500) && heap_free() - b > 1500) heap_pack(all); }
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
/* may it make a big variable? */
static u8 grows(Node *n) {
  Word *w; cc *s;
  if (n->t == N_PIPE) return 0;
  if (n->t != N_CMD) return 1;
  for (w = n->w; w && is_assign(w->s); w = w->next) for (s = w->s; *s; s++) if (*s == '`' || *s == '$' && !(s[1] == '(' && s[2] == '(')) return 1;
  return 0;
}
void BANKED(run_line_)(Node *n) {
  Node *m, *b;
  for (;;) {                            /* (in as few pieces as possible: after each one this bank is needed again) */
    for (m = n; m->t == N_SEQ && !grows(m->a); m = m->b) ;
    if (m->t != N_SEQ) break;
    b = m->b; m->b = 0; exec(n); m->b = b; n = b;
    if (flow) return;
    if (src->kind == SRC_TTY) pack(1); else if (depth == 1) pack(0);
  }
  exec(n);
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
    if (depth == 1) pack(0);
    par = 1; n = parse_cmd(&eof); par = 0;
    if (n) { run_line_(n); node_free(n); }
  }
  ron = 0; ptop = op; ptl = ol; xf(sn);
}
/* t (k = 0: a line, 1: the name of a script) for mc: an error, no memory or Ctrl-C ends only this, not mc too. ron = 2: a script runs below, but errors do not go there */
typedef struct Rs { struct Rs *up; jmp_buf top; u16 bs; u8 bk, tb, ro, lo, sl, in, dp, ol; Args pos; Src *src; Args *op; Sub *sub; Str *f[10], *m; char **sn; u8 rf[10]; } Rs;
static Rs *rz;
#ifndef HOST
extern u8 topbk;
#endif
void BANKED(run_safe)(char *t, u8 k) {
  static Rs *r; u8 i;
  r = xm(sizeof(Rs)); r->up = rz; rz = r;
  memcpy(r->top, top, sizeof(jmp_buf)); r->bs = bsp; r->bk = rbk; r->ro = ron; r->lo = lon; r->sl = scope_lvl; r->in = interactive; r->dp = depth;
  r->pos = pos; r->src = src; r->op = ptop; r->ol = ptl; r->sub = subs; r->m = str_mark();
  for (i = 0; i < 10; i++) { r->f[i] = fd[i]; r->rf[i] = fd[i] ? fd[i]->refs : 0; }
  r->sn = snap();
#ifndef HOST
  r->tb = topbk; topbk = bank_now();
#endif
  ron = ron ? 2 : 0; lon = 0;
  if (setjmp(top)) {
    Sub *q; u8 in = 0;
    r = rz; con_flush();
    bsp = r->bs; intr = 0;
    for (q = subs; q && q != r->sub; q = q->up) { memcpy(&rsb, q, sizeof(Sub)); in = 1; }
    if (in) { fs_chdir(rsb.cwd); opt_e = rsb.e; opt_x = rsb.x; opt_u = rsb.u; opt_f = rsb.f; opt_p = rsb.p_; }
    subs = r->sub; depth = r->dp; cond = 0; nocase = 0; interactive = r->in; src = r->src; pos = r->pos; ptop = r->op; ptl = r->ol;
    while (scope_lvl > r->sl) scope_pop();
    for (i = 0; i < 10; i++) { fd[i] = r->f[i]; if (fd[i]) fd[i]->refs = r->rf[i]; }
    str_drop(r->m); fs_sweep(); sweep(r->sn); arith_reset(); re_done(1); awk_on = 0; flow = 0;
  } else if (k) run_file(t, 0, 0, 1); else run_string(t);
  r = rz; memcpy(top, r->top, sizeof(jmp_buf)); rbk = r->bk; ron = r->ro; lon = r->lo;
#ifndef HOST
  topbk = r->tb;
#endif
  xf(r->sn); rz = r->up; xf(r);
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
