/* asm: the command, the files, the messages. The assembler itself is in asm.c, z80mac.c and z80asm.c */
#include "asmi.h"
#ifndef HOST
#include "hal.h"
#endif
#define HAVE_U8
#include "z80asm.h"
#define STUB 142                        /* (sync.c) */
#define MAXL 128                        /* (MAC_LEN) */
#define B(x) i16 BANKED(x)(i16 n, char **v)
static cc *msg(u8 e) {
  switch (e) {
  case AE_MNEM: return "unknown instruction";
  case AE_OPER: return "this instruction has no such operand";
  case AE_SYNTAX: return "bad number or expression";
  case AE_UNDEF: return "undefined label";
  case AE_DUP: return "the label is defined twice";
  case AE_RANGE8: return "does not fit in 8 bits";
  case AE_JR: return "JR/DJNZ is too far (use JP)";
  case AE_DISP: return "the displacement is -128 ... 127";
  case AE_BIT: return "the bit is 0 ... 7";
  case AE_LABEL: return "bad label (31 characters at most)";
  case AE_LONG: return "too many bytes in the line";
  case AE_STR: return "the quote is not closed";
  case AE_DIV: return "division by zero";
  case AE_FULL: return "too many labels for the memory";
  case AE_NOLAB: return "EQU and DEFL need a name";
  case AE_EXTRA: return "extra text at the end";
  case AE_PAIR: return "ENDM, ELSE or ENDIF without its beginning";
  case AE_OPEN: return "ENDM or ENDIF is missing";
  case AE_DEEP: return "the macros are too deep in each other";
  case AE_ROOM: return "no room for the macros";
  case 40: return "the file cannot be read";
  case 41: return "INCLUDE is too deep";
  case 42: return "ORG goes back";
  case 43: return "a .com program begins at 0100h (or: asm -b)";
  case 45: return "no INCLUDE in a macro or REPT";
  }
  return "beyond 0FFFFh";
}
static void err(AsmC *c, u8 e, cc *t) {
  char b[12], b2[12]; cc *m = msg(e); char *nm = c->in[c->lv].nm, *w; u16 l = c->in[c->lv].ln; Sb x;
  if (c->nerr < 250) c->nerr++;
  if (c->nerr > 10) return;
  if (c->back != 0xFFFF && c->back < l) l -= c->back;
  ltoa10(l, b);
  sb_init(&x); sb_s(&x, m);
  if (c->mn) { ltoa10(c->ml, b2); sb_s(&x, " (macro "); sb_s(&x, c->mn); sb_s(&x, ", line "); sb_s(&x, b2); sb_c(&x, ')'); }
  w = sb_done(&x); m = w;
  if (c->eset) {
    char *v, *y;
    if (c->nerr == 1) {                 /* for the editor: the file, the line, the text */
      v = sdup("ASMERR"); sb_init(&x); sb_s(&x, nm); sb_c(&x, '\t'); sb_s(&x, b); sb_c(&x, '\t'); sb_s(&x, m); y = sb_done(&x); var_set(v, y); xf(y); xf(v);
    }
    sb_init(&x); if (c->el) { sb_s(&x, c->el); xf(c->el); }           /* the list for :cn, :cp of the editor: path:line: message */
    sb_s(&x, nm); sb_c(&x, ':'); sb_s(&x, b); sb_s(&x, ": "); sb_s(&x, m); sb_c(&x, '\n'); c->el = sb_done(&x);
  }
  con_flush();
  { Str *old = fd[1]; fd[1] = fd[2]; outs(nm); outs(":"); outs(b); outs(": "); outs(m); nl(); if (t && *t) { outs("    "); outln(t); } fd[1] = old; }
  xf(w);
}
static char *near_(AsmC *c, char *q) {  /* the file q beside the one which names it, or as it is. q is on the heap, it is freed */
  char *nm = c->in[c->lv].nm, *r, *d; cc *b; Ent *e = xm(sizeof(Ent));
  for (r = q; *r; r++) if (*r == '\\') *r = '/';
  b = basen(nm);
  if (q[0] != '/' && !strchr(q, ':') && b != nm) {
    d = sdup(nm); d[b - nm] = 0; r = joinpath(d, q); xf(d);
    if (!fs_stat(r, e)) { xf(q); q = r; } else xf(r);
  }
  xf(e); return q;
}
u8 BANKED(asm_inc)(AsmC *c, char *q, u8 ps) {
  Ent *e = xm(sizeof(Ent)); u8 r = 40;
  q = near_(c, q); c->fs = 0;
  if (!fs_stat(q, e) && !(e->attr & A_DIR)) { if (e->size > 0xFFFF) r = 44; else if (ps == 1 || (c->fs = str_open(q, 0)) != 0) { r = 0; c->la = (u16)e->size; } }
  xf(e); xf(q); return r;
}
u16 BANKED(asm_room)(AsmC *c) {
  u16 r;
  c->hm = str_mem(); c->hm->segs = xm(1);
#ifndef HOST
  if ((c->hm->segs[0] = (u8)seg_get()) != 0) { c->hm->nseg = 1; return 0x4000; }
#endif
  r = heap_big(); r = r > 1500 ? r - 1200 : 0; if (r > 5000) r = 5000; if (r) c->mm = xm(r); return r;
}
static void start(AsmC *c) {
  c->hsh = xm(HMAX * 2); memset(c->hsh, 0, HMAX * 2); c->rec = xm(140); c->hs = str_mem(); c->hs->segs = xm(NTS);
#ifndef HOST
  if ((c->hs->segs[0] = (u8)seg_get()) != 0) { c->hs->nseg = 1; return; }
#endif
#ifdef HOST
  c->room = 60000;
#else
  { u16 r = heap_big(); r = r > 3500 ? r - 2500 : 1000; c->room = r > 6000 ? 6000 : r; }
#endif
  c->tmem = xm(c->room);
}
static void head(AsmC *c) {             /* the 16 bytes of an EXOS application */
  char h[16]; u16 z = c->len; if (c->pre) z += STUB;
  memset(h, 0, 16); h[1] = 5; h[2] = (char)z; h[3] = (char)(z >> 8); sputn(c->o, h, 16);
}
/* ---- the listing */
static char *hx(char *p, u8 v) { u8 c = v >> 4, i; for (i = 0; i < 2; i++) { *p++ = c < 10 ? c + '0' : c + 55; c = v & 15; } return p; }
void BANKED(asm_list)(AsmC *c, char *t) {       /* address, bytes, line. + = made by a macro or a REPT */
  char b[20], *p; u8 i = 0, k; Str *ls = c->ls; cc *x = t;
  do {
    p = b; memset(b, ' ', 20);
    if (c->lk || i) { u16 a = c->la; if (c->lk < 2) a += i; hx(hx(p, a >> 8), (u8)a); if (c->lk == 2) b[4] = '='; }
    p = b + 6; for (k = 0; k < 4 && i < c->ln; k++, i++) p = hx(p, (u8)c->lb[i]) + 1;
    if (x && c->lm) b[17] = '+';
    sputn(ls, b, x || k ? 19 : 0); if (x) sputn(ls, x, strlen(x));
    sputc(ls, '\n'); x = 0;
  } while (i < c->ln);
  xf(t);
}
static void trd(AsmC *c, u16 a, u8 n) { Str *s = c->hs; if (s->nseg) far_rd(s->segs[a >> 14], a & 0x3FFF, c->rec, n); else memcpy(c->rec, c->tmem + a, n); }
static void lsym(AsmC *c) {
  Str *ls = c->ls; char *rec = c->rec; u16 stp = c->stp; u8 ntb = c->hs->nseg;
  u16 a = 0, e; char b[5]; u8 k = 0, j;
  sputn(ls, "\n", 1);
  while (a < stp) {
    if (ntb && (a & 0x3FFF) + SHEAD > 0x4000) { a = (a | 0x3FFF) + 1; continue; }
    trd(c, a, SHEAD); j = rec[6];
    if (!j) { a = (a | 0x3FFF) + 1; if (!a) break; continue; }      /* the rest of the segment */
    trd(c, a, SHEAD + j); e = *(u16 *)(rec + 4);
    a += SHEAD + j; if (rec[SHEAD] == '!') continue;               /* (a macro) */
    hx(hx(b, e >> 8), (u8)e); b[4] = ' '; sputn(ls, b, 5); sputn(ls, rec + SHEAD, j);
    if (++k == 4) { k = 0; sputc(ls, '\n'); } else for (; j < 15; j++) sputc(ls, ' ');
  }
  if (k) sputc(ls, '\n');
}
static void elist(AsmC *c, cc *f, u8 st) {      /* ERRORS.ERR beside the source: written after errors, an old one goes away after a good translation */
  u16 n = (u16)(basen(f) - f); char *p; Str *s;
  if (!c->el && st) return;
  p = xm(n + 11); memcpy(p, f, n); strcpy(p + n, "errors.err");
  if (!c->el) fs_unlink(p);
  else if ((s = str_open(p, 1)) != 0) { sputn(s, c->el, strlen(c->el)); str_close(s); }
  else errfs("asm", p);
  xf(p); xf(c->el); c->el = 0;
}
static void close_(AsmC *c) { str_close(c->in[c->lv].s); xf(c->in[c->lv].nm); }
static u8 pass(AsmC *c, cc *f, u8 n) {  /* 0: the file cannot be opened */
  char *t; u8 e, stop = 0; u16 k;
  c->lv = 0; c->in[0].nm = sdup(f); c->in[0].ln = 0; c->mn = 0; c->back = 0;
  if (!(c->in[0].s = str_open(f, 0))) { errfs("asm", f); xf(c->in[0].nm); return 0; }
  asm_pass(c, n); if (n == 2 && !c->raw) head(c);
  while (!intr && !stop) {
    t = sgets_(c->in[c->lv].s);
    if (!t) { if (!c->lv) break; close_(c); c->lv--; continue; }
    k = strlen(t); if (k && t[k - 1] == '\r') t[k - 1] = 0;
    if (++c->in[c->lv].ln == 1 && !c->lv && !memcmp(t, ";dasm", 5)) c->np = 1;   /* dasm: made of a whole program: it needs no start part */
    k = strlen(t);
    if (k > MAXL) {                     /* a long line may be short enough without its comment */
      u8 qu = 0; u16 j;
      for (j = 0; t[j] && (qu || t[j] != ';'); j++) if (qu ? t[j] == qu : t[j] == '"' || (t[j] == '\'' && (!j || up(t[j - 1]) != 'F'))) qu = qu ? 0 : t[j];
      k = j > MAXL ? 255 : j;
    }
    e = asm_feed(c, t, (u8)k);
    if (e) { if (!intr) err(c, e, c->tx); xf(c->tx); xf(c->mn); c->mn = 0; c->back = 0; stop = c->stop; if (stop) c->kind = 1; }
    else if (c->kind == 1) stop = 1;
    else if (c->kind == 2) {
      if (c->lv + 1 == DEEP) { err(c, 41, t); xf(c->fn); }
      else {
        char *q = near_(c, c->fn); Str *s = str_open(q, 0);
        if (s) { c->lv++; c->in[c->lv].s = s; c->in[c->lv].nm = q; c->in[c->lv].ln = 0; } else { err(c, 40, t); xf(q); }
      }
    }
    xf(t);
  }
  if (!intr && !(stop && c->stop) && (e = asm_open()) != 0) err(c, e, 0);
  for (;;) { close_(c); if (!c->lv) break; c->lv--; }
  return 1;
}
B(c_asm) {
  i16 i, st = 0; u16 ln; char *p, *f, *of = 0, *lf = 0, *t; u8 run = 0, q = 0, k, good = 0; cc *e; AsmC *c = xm(sizeof(AsmC));
  memset(c, 0, sizeof(AsmC));
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'E') { xf(c); return asm_back(n, v); }
    if (*p == 'r') run = 1; else if (*p == 'b') c->raw = 1; else if (*p == 'q') q = 1; else if (*p == 'e') c->eset = 1; else if (*p == 'n') c->np = 1;
    else if ((*p == 'o' || *p == 'l') && !p[1] && i + 1 < n) { if (*p == 'o') of = v[++i]; else lf = v[++i]; break; }
    else { errs(v[0], v[i], "invalid option"); xf(c); return 2; }
  }
  if (i != n - 1) { outln("usage: asm [-r run] [-o out.com] [-l listing] [-b no header] [-n no screen] [-q quiet] file.asm"); xf(c); return 2; }
  f = xm(strlen(v[i]) + 5); strcpy(f, v[i]); if (!strchr(basen(f), '.')) strcat(f, ".asm");
  if (of) of = sdup(of);
  else { of = xm(strlen(f) + 5); strcpy(of, f); e = strchr(basen(of), '.'); strcpy(e ? (char *)e : of + strlen(of), c->raw ? ".bin" : ".com"); }
  { char *a = fs_abs(f), *b = fs_abs(of), *d = lf ? fs_abs(lf) : sdup(""); k = eq(a, b) || eq(a, d) || eq(b, d); xf(a); xf(b); xf(d); }
  if (k) { errs("asm", of, "the source and the target are the same"); st = 1; goto end; }
  t = sdup("ASMERR"); if (c->eset) var_unset(t); xf(t);
  start(c); asm_init(c);
  if (!pass(c, f, 1)) st = 1;
  else if (!c->nerr && !intr) {
    if (!(c->o = str_open(of, 1))) { errfs("asm", of); st = 1; }
    else {
      if (lf && !(c->ls = str_open(lf, 1))) { errfs("asm", lf); st = 1; }
      werr = 0; if (!st) { pass(c, f, 2); good = 1; }
    }
  }
  asm_done(c, good);
  if (good && c->ls) lsym(c);
  str_close(c->ls); str_close(c->hs); str_close(c->hm); xf(c->tmem); xf(c->mm); xf(c->rec); xf(c->hsh);
  if (c->o) { str_close(c->o); if (werr) st = 1; if (st || c->nerr || intr) fs_unlink(of); }
  if (c->nerr) { st = 1; if (c->nerr > 10) { outn(c->nerr); outln(" errors"); } }
  if (!st && !q && !intr) { outs(of); outs(": "); outn(c->len); outs(" bytes, "); outn(c->nsym); outln(" labels"); }
  if (c->eset && !intr) elist(c, f, (u8)st);
end:
  k = c->raw; ln = c->len; xf(f); xf(c);
  chkint();
  if (run && !st) {
    if (k) { errs("asm", of, "has no header, it cannot be run"); st = 1; }
#ifndef HOST
    else { ret_sm = ln < 0x3C00; st = run_prog(of, 0, 0, 0); }
#endif
  }
  xf(of); return st;
}
