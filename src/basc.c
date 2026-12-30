/* basc: the command. IS-BASIC program -> a .com that runs alone (basc.h, bascx.c: expressions, bascs.c: statements, rt/basrt.s: the library, bascr.c). The source is read twice: names and line numbers first, the code in the second pass */
#include "basc.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#endif
static cc *msg(u8 e) {
  switch (e) {
  case X_SYN: return "this cannot be understood here";
  case X_NAME: return "this name is something else, or it does not exist";
  case X_TYPE: return "a number and a text cannot be mixed";
  case X_ARR: return "array without DIM, or an array without its subscript";
  case X_FUN: return "there is no such function";
  case X_LONG: return "the name is too long (31 characters)";
  case X_MEM: return "there is too little memory for it (from 256 KB up)";
  case X_NUM: return "the number is too great";
  case X_QUOTE: return "the quote is not closed";
  case X_STAT: return "the compiler does not know this statement";
  case X_LINE: return "there is no such line";
  case X_BLOCK: return "the end or the beginning of a block is missing (FOR, DO, IF, SELECT, DEF, WHEN)";
  case X_ARGS: return "the arguments are not right";
  case X_OPEN: return "this block has no end";
  case X_ORDER: return "the line numbers do not go up";
  case X_DUP: return "the name is used twice";
  case X_DEEP: return "too many blocks in each other";
  case X_LEN: return "the longest text is 254 characters";
  case X_DIM: return "the number of the subscripts is not right";
  }
  return "the program is too long";
}
static void err(Bc *b) {                /* the first error of a line; the same way as asm */
  u8 e = b->err; char n[12]; cc *m = msg(e); Sb x; char *v, *y;
  b->err = 0;
  if ((e == X_BLOCK || e == X_OPEN) && b->nerr) return;       /* (it may come from another error) */
  if (b->nerr < 250) b->nerr++;
  if (b->nerr > 10) return;
  ltoa10(e == X_OPEN ? (i32)b->lno : b->flno, n);
  if (b->eset && e != X_OPEN) {
    if (b->nerr == 1) {                 /* for the editor: the file, the line, the text */
      v = sdup("ASMERR"); sb_init(&x); sb_s(&x, b->nm); sb_c(&x, '\t'); sb_s(&x, n); sb_c(&x, '\t'); sb_s(&x, m); y = sb_done(&x); var_set(v, y); xf(y); xf(v);
    }
    sb_init(&x); if (b->el) { sb_s(&x, b->el); xf(b->el); }
    for (v = (char *)b->nm; *v; v++) sb_c(&x, *v == '/' ? '\\' : *v);
    sb_c(&x, ':'); sb_s(&x, n); sb_s(&x, ": "); sb_s(&x, m); sb_c(&x, '\n'); b->el = sb_done(&x);
  }
  con_flush();
  { Str *old = fd[1]; fd[1] = fd[2]; outs(b->nm); outs(e == X_OPEN ? ": line " : ":"); outs(n); outs(": "); outln(m); if (b->ln) { outs("    "); outln(b->ln); } fd[1] = old; }
}
static u8 pass(Bc *b, cc *f, u8 k) {
  Str *s = str_open(f, 0); char *l; u16 n;
  if (!s) { errfs("basc", f); return 0; }
  s = bas_str(s); b->lno = b->flno = 0;
  while ((l = sgets_(s)) != 0) {
    n = strlen(l); if (n && l[n - 1] == 13) l[n - 1] = 0;
    b->flno++; b->ln = l; b->tk = T_END; bs(b, k);
    if (b->err) err(b);
    b->ln = 0; xf(l); chkint(); if (intr) break;
  }
  str_close(s); return !intr;
}
static u8 write_(Bc *b, cc *f) {
  Str *o; char h[128]; u16 n = b->pc - 0x100, a = 0, k; u8 *cs = b->cs;
  k = b->code; memset(h, 0, 13); memcpy(h, &k, 2); memcpy(h + 2, &b->vtop, 2); memcpy(h + 4, &b->pc, 2); memcpy(h + 6, &b->ltab, 2); memcpy(h + 8, &b->dt0, 2); memcpy(h + 10, &b->stab, 2); h[12] = b->hnd;
  far_wr(cs[0], 3, h, 13);
  if (!(o = str_open(f, 1))) { errfs("basc", f); return 1; }
  memset(h, 0, 16); h[1] = 5; memcpy(h + 2, &n, 2);
  werr = 0; sputn(o, h, 16);
#ifndef HOST
  if (o->type == S_FILE) {              /* from the segments at once */
    i16 r;
    str_flush(o);
    for (; n && !werr; cs++, n -= a) { a = n > 16384 ? 16384 : n; fs_seg = *cs; r = fs_write(o->h, (void *)0x4000, a); fs_seg = 0; if (r != (i16)a) { errfs("write error", 0); werr = 1; } }
    n = a = 0;
  }
#endif
  for (; a < n && !werr; a += k) { k = n - a > 128 ? 128 : n - a; far_rd(cs[a >> 14], a & 0x3FFF, h, k); sputn(o, h, k); }
  str_close(o); if (werr) fs_unlink(f);
  return werr;
}
i16 BANKED(c_basc)(i16 n, char **v) {
  Bc *b; i16 i, st = 0; u8 q = 0, run = 0; char *p, *f, *of = 0, *t; cc *e; u16 k;
  b = xm(sizeof(Bc)); memset(b, 0, sizeof(Bc));
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'r') run = 1; else if (*p == 'q') q = 1; else if (*p == 'e') b->eset = 1;
    else if (*p == 'o' && !p[1] && i + 1 < n) { of = v[++i]; break; }
    else { errs(v[0], v[i], "invalid option"); xf(b); return 2; }
  }
  if (i != n - 1) { outln("usage: basc [-r run] [-o out.com] [-q quiet] program.bas"); xf(b); return 2; }
  if (of && newdir(of, 0)) { xf(b); return 1; }
  f = xm(strlen(v[i]) + 5); strcpy(f, v[i]); if (!strchr(basen(f), '.')) strcat(f, ".bas");
  if (of) of = sdup(of); else { of = xm(strlen(f) + 5); strcpy(of, f); e = strchr(basen(of), '.'); strcpy(e ? (char *)e : of + strlen(of), ".com"); }
  { char *x = fs_abs(f), *y = fs_abs(of); u8 same = eq(x, y); xf(x); xf(y); if (same) { errs("basc", of, "the source and the target are the same"); st = 1; goto end; } }
  t = sdup("ASMERR"); if (b->eset) var_unset(t); xf(t);
  b->sg = str_mem(); b->sg->segs = xm(4); b->cs = b->sg->segs + 1; b->dl = xm(500); memset(b->dl, 0, 500);
  for (k = 0; k < 2; k++) { u8 g = (u8)seg_mc(); if (!g) {
    errs("basc", 0, msg(X_MEM)); st = 1;
    if (b->eset) { Sb x; char *y; t = sdup("ASMERR"); sb_init(&x); sb_s(&x, f); sb_s(&x, "\t0\t"); sb_s(&x, msg(X_MEM)); y = sb_done(&x); var_set(t, y); xf(y); xf(t); }     /* (for EPVI) */
    goto end;
  } b->sg->segs[k] = g; b->sg->nseg = k + 1; }
  b->lsg = b->sg->segs[0]; b->nm = f; b->vtop = 0xFB80;
  b->code = b->pc = b->pb = 0x100 + RT_SIZE;
  for (k = 0; k < RT_SIZE; k += 128) { char h[128]; u16 m = RT_SIZE - k > 128 ? 128 : RT_SIZE - k; rt_get(k, h); far_wr(b->cs[0], k, h, m); }
  if (!pass(b, f, BS_PRE) || (!b->nerr && !pass(b, f, BS_LINE))) st = 1;
  else if (!b->nerr) { b->ln = 0; bs(b, BS_END); if (b->err) err(b); }
  if (b->nerr) { st = 1; if (b->nerr > 10) { outn(b->nerr); outln(" errors"); } }
  if (!st && !intr) st = write_(b, of);
  if (!st && !q && !intr) { outs(of); outs(": "); outn(b->pc - 0x100 + 16); outs(" bytes, "); outn(b->nl); outln(" lines"); }
  if ((b->eset || !st) && !intr) {      /* ERRORS.ERR beside the source */
    u16 m = (u16)(basen(f) - f); Str *s;
    if (b->el || !st) {
      p = xm(m + 11); memcpy(p, f, m); strcpy(p + m, "errors.err");
      if (!b->el) fs_unlink(p); else if ((s = str_open(p, 1)) != 0) { sputn(s, b->el, strlen(b->el)); str_close(s); } else errfs("basc", p);
      xf(p); xf(b->el);
    }
  }
  for (k = 0; k < HSH; k++) { Sym *s = b->hs[k], *x; for (; s; s = x) { x = s->nx; xf(s->pk); xf(s); } }
  xf(b->d);
end:
  if (b->sg) str_close(b->sg); xf(b->dl); xf(b); xf(f);
  chkint();
#ifndef HOST
  if (run && !st) { ret_sm = 0; st = run_prog(of, 0, 0, 0); }
#endif
  xf(of); return st;
}
