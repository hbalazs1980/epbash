/* asm: the assembler of the shell. One line -> bytes is the common core z80asm.c (also in the tutor EPZ80); here are the two passes, the
   files, the labels, the listing.  The variables of both files are in this bank (--dataseg in tools/link.py): the bank must stay in the
   memory while asm works (banklk), and nothing here may be given to far_rd/far_wr or to another bank. */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern u8 banklk;
#endif
#define HAVE_U8
#define AS_MAX 255
#include "z80asm.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#define DEEP 5                          /* files in each other */
#define NTS 4                           /* segments for the labels (16 bits for an address) */
#define HMAX 256
#define SHEAD 7                         /* a label: next (2), scope (2), value (2), length, name */
#define NMAX 31
static struct { Str *s; char *nm; u16 ln; } in[DEEP];
static u8 lv, raw, eset, beg, nerr, own, l7, np; static u16 end;       /* own: the program opens a channel itself (EXOS 1) */
static Str *hs;                         /* the segments hang on a stream: an abort frees them */
#define ntb hs->nseg
#define tb hs->segs
static u16 *hsh, stp, nsym, room; static char *tmem, *rec;
static Str *o, *ls; static u32 fp, org0;
static char *el;                        /* asm -e: the lines of ERRORS.ERR (on the heap) */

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
  case AE_NOLAB: return "EQU needs a name";
  case AE_EXTRA: return "extra text at the end";
  case 40: return "the file cannot be read";
  case 41: return "INCLUDE is too deep";
  case 42: return "ORG goes back";
  case 43: return "a .com program begins at 0100h (or: asm -b)";
  }
  return "beyond 0FFFFh";
}
/* ---- the labels: in RAM segments, or on the heap when there is none */
static void trd(u16 a, u8 n) { if (ntb) far_rd(tb[a >> 14], a & 0x3FFF, rec, n); else memcpy(rec, tmem + a, n); }
static void twr(u16 a, u8 n) { if (ntb) far_wr(tb[a >> 14], a & 0x3FFF, rec, n); else memcpy(tmem + a, rec, n); }
static u16 symh(char *n, u8 l, u16 *sc) {
  u8 h = l, i; *sc = *n == '.' ? as_scope : 0; h += (u8)*sc;
  for (i = 0; i < l; i++) h = (u8)(h << 1 | h >> 7) ^ up(n[i]);
  return h;
}
static u16 look(char *n, u8 l) {        /* the address + 1, its record in rec; 0 = none */
  u16 sc, h = symh(n, l, &sc), a; u8 i;
  for (a = hsh[h]; a; a = *(u16 *)rec) {
    trd(a - 1, SHEAD);
    if ((u8)rec[6] != l || *(u16 *)(rec + 2) != sc) continue;
    trd(a - 1, SHEAD + l);
    for (i = 0; i < l; i++) if (up(rec[SHEAD + i]) != up(n[i])) break;
    if (i == l) return a;
  }
  return 0;
}
u8 sym_get(char *n, u8 l, u16 *v) { if (!look(n, l)) return 0; *v = *(u16 *)(rec + 4); return 1; }
u8 sym_set(char *n, u8 l, u16 v) {
  u16 a = look(n, l), sc, h;
  if (a) { if (as_pass == 1) return AE_DUP; if (*(u16 *)(rec + 4) != v) { *(u16 *)(rec + 4) = v; twr(a - 1, SHEAD); } return AE_OK; }
  if (l > NMAX) return AE_LABEL;
  h = symh(n, l, &sc);
#ifndef HOST
  if (ntb) {
    if ((stp & 0x3FFF) + SHEAD + NMAX > 0x4000) {
      if ((stp & 0x3FFF) + SHEAD <= 0x4000) { memset(rec, 0, SHEAD); twr(stp, SHEAD); }
      if (ntb == NTS || !(tb[ntb] = (u8)seg_get())) return AE_FULL;
      stp = (u16)ntb++ << 14;
    }
  } else
#endif
  if (stp + SHEAD + l > room) return AE_FULL;
  *(u16 *)rec = hsh[h]; *(u16 *)(rec + 2) = sc; *(u16 *)(rec + 4) = v; rec[6] = l; memcpy(rec + SHEAD, n, l);
  twr(stp, SHEAD + l); hsh[h] = stp + 1; stp += SHEAD + l; nsym++;
  return AE_OK;
}
/* ---- output */
static char *hx(char *p, u8 v) { u8 c = v >> 4, i; for (i = 0; i < 2; i++) { *p++ = c < 10 ? c + '0' : c + 55; c = v & 15; } return p; }
static void pw(cc *p, u16 n);
static u8 put(u16 n) {                  /* n bytes are coming for as_at: the place in the file */
  if (!n) return 0;
  if (!beg) { beg = 1; if (as_at < 0x100 && !raw) return 43; org0 = fp = raw ? as_at : 0x100; }
  if (as_at < fp) return 42;
  if ((u32)as_at + n > 0x10000ul) return 44;
  for (; fp < as_at; fp++) if (as_pass == 2) pw("", 1);
  fp += n; return 0;
}
#define STUB 142                        /* (sync.c) */
static u8 pre, wn; static char sv[3];
static void pw(cc *p, u16 n) {          /* to the program */
  for (; n && pre && wn < 3; n--) { sv[wn] = *p++; sputc(o, wn ? (u8)(end >> (wn == 1 ? 0 : 8)) : 0xC3); wn++; }
  if (n) sputn(o, p, n);
}
static void outh(cc *p) {               /* the 16 bytes of an EXOS application */
  char h[16]; u16 n = (u16)(end - org0); (void)p; if (pre) n += STUB;
  memset(h, 0, 16); h[1] = 5; h[2] = (char)n; h[3] = (char)(n >> 8); sputn(o, h, 16);
}
static void list(cc *t) {               /* address, bytes, line */
  char b[20], *p; u8 i = 0, k, eq_ = as_kind == AS_EQU || as_kind == AS_ORG;
  do {
    p = b; memset(b, ' ', 20);
    if (as_kind != AS_NONE || i) { u16 a = eq_ ? as_val : as_at + i; hx(hx(p, a >> 8), (u8)a); if (as_kind == AS_EQU) b[4] = '='; }
    p = b + 6; for (k = 0; k < 4 && i < as_n; k++, i++) p = hx(p, as_out[i]) + 1;
    sputn(ls, b, t || k ? 19 : 0); if (t) sputn(ls, t, strlen(t));
    sputc(ls, '\n'); t = 0;
  } while (i < as_n);
}
static void lsym(void) {
  u16 a = 0, e; char b[5]; u8 k = 0, j;
  sputn(ls, "\n", 1);
  while (a < stp) {
    if (ntb && (a & 0x3FFF) + SHEAD > 0x4000) { a = (a | 0x3FFF) + 1; continue; }
    trd(a, SHEAD); j = rec[6];
    if (!j) { a = (a | 0x3FFF) + 1; if (!a) break; continue; }      /* the rest of the segment */
    trd(a, SHEAD + j); e = *(u16 *)(rec + 4);
    hx(hx(b, e >> 8), (u8)e); b[4] = ' '; sputn(ls, b, 5); sputn(ls, rec + SHEAD, j);
    a += SHEAD + j;
    if (++k == 4) { k = 0; sputc(ls, '\n'); } else for (; j < 15; j++) sputc(ls, ' ');
  }
  if (k) sputc(ls, '\n');
}
static void err(u8 e, cc *t) {
  char b[12]; cc *m = msg(e); u16 l = in[lv].ln;
  if (nerr < 250) nerr++;
  if (nerr > 10) return;
  ltoa10(l, b);
  if (nerr == 1 && eset) {              /* for the editor: the file, the line, the text */
    char *v = sdup("ASMERR"), *w; Sb x;
    sb_init(&x); sb_s(&x, in[lv].nm); sb_c(&x, '\t'); sb_s(&x, b); sb_c(&x, '\t'); sb_s(&x, m); w = sb_done(&x); var_set(v, w); xf(w); xf(v);
  }
  if (eset) {                           /* the list for :cn, :cp of the editor: path:line: message */
    Sb x; sb_init(&x); if (el) { sb_s(&x, el); xf(el); }
    sb_s(&x, in[lv].nm); sb_c(&x, ':'); sb_s(&x, b); sb_s(&x, ": "); sb_s(&x, m); sb_c(&x, '\n'); el = sb_done(&x);
  }
  con_flush();
  { Str *old = fd[1]; fd[1] = fd[2]; outs(in[lv].nm); outs(":"); outs(b); outs(": "); outs(m); nl(); if (t) { outs("    "); outln(t); } fd[1] = old; }
}
static char *near_(cc *p, u8 n) {       /* the file p[n] beside the file which names it, or as it is */
  char *q = xm(n + 1), *r, *d; cc *b; Ent *e = xm(sizeof(Ent));
  memcpy(q, p, n); q[n] = 0; for (r = q; *r; r++) if (*r == '\\') *r = '/';
  b = basen(in[lv].nm);
  if (q[0] != '/' && !strchr(q, ':') && b != in[lv].nm) {
    d = sdup(in[lv].nm); d[b - in[lv].nm] = 0; r = joinpath(d, q); xf(d);
    if (!fs_stat(r, e)) { xf(q); q = r; } else xf(r);
  }
  xf(e); return q;
}
static u8 incbin(void) {
  char *q = near_(as_file, as_filen); Ent *e = xm(sizeof(Ent)); Str *s = 0; u8 r = 40; u16 k;
  if (!fs_stat(q, e) && !(e->attr & A_DIR) && (as_pass == 1 || (s = str_open(q, 0)) != 0)) {
    if (e->size > 0xFFFF) r = 44; else r = put((u16)e->size);
    if (!r) { as_pc += (u16)e->size; if (s) while ((k = sfill(s)) != 0) { pw(s->buf + s->pos, k); s->pos += k; } }
  }
  str_close(s); xf(e); xf(q); return r;
}
static void elist(cc *f, u8 st) {       /* ERRORS.ERR beside the source: written after errors, an old one goes away after a good translation */
  u16 n = (u16)(basen(f) - f); char *p; Str *s;
  if (!el && st) return;
  p = xm(n + 11); memcpy(p, f, n); strcpy(p + n, "errors.err");
  if (!el) fs_unlink(p);
  else if ((s = str_open(p, 1)) != 0) { sputn(s, el, strlen(el)); str_close(s); }
  else errfs("asm", p);
  xf(p); xf(el); el = 0;
}
static void close_(void) { str_close(in[lv].s); xf(in[lv].nm); }
static u8 pass(cc *f) {                 /* 0: the file cannot be opened */
  char *t; u8 e; u16 k;
  lv = 0; in[0].nm = sdup(f); in[0].ln = 0; as_pc = 0x100; as_scope = 0; beg = 0; org0 = fp = 0x100;
  if (!(in[0].s = str_open(f, 0))) { errfs("asm", f); xf(in[0].nm); return 0; }
  for (;;) {
    if (intr) break;
    t = sgets_(in[lv].s);
    if (!t) { close_(); if (!lv) return 1; lv--; continue; }
    in[lv].ln++; k = strlen(t); if (k && t[k - 1] == '\r') t[k - 1] = 0;
    if (in[lv].ln == 1 && !lv && !memcmp(t, ";dasm", 5)) np = 1;   /* dasm: made of a whole program: it needs no start part */
    e = asm_line(t);
    if (!e) switch (as_kind) {
    case AS_CODE: case AS_DATA:
      if (as_n > 1 && as_out[0] == 0xF7 && as_out[1] == 1 && as_kind == AS_CODE || l7 && as_out[0] == 1) own = 1;
      l7 = as_out[as_n - 1] == 0xF7;
      e = put(as_n); if (!e && as_pass == 2) pw((char *)as_out, as_n); break;
    case AS_SPACE: e = put(as_val); if (!e && as_pass == 2) { char c = (char)as_fill; for (k = as_val; k; k--) pw(&c, 1); } break;
    case AS_INCBIN: e = incbin(); break;
    }
    else as_n = 0;
    if (e) err(e, t);
    if (ls && as_pass == 2) list(t);
    if (as_kind == AS_END && !e) { xf(t); break; }
    if (as_kind == AS_INCLUDE && !e) {
      if (lv + 1 == DEEP) err(41, t);
      else {
        char *q = near_(as_file, as_filen); Str *s = str_open(q, 0);
        if (s) { lv++; in[lv].s = s; in[lv].nm = q; in[lv].ln = 0; } else { err(40, t); xf(q); }
      }
    }
    xf(t);
  }
  for (;;) { close_(); if (!lv) break; lv--; }
  return 1;
}
B(c_asm) {
  i16 i, st = 0; char *p, *f, *of = 0, *lf = 0, *t; u8 run = 0, q = 0, k; cc *e;
  eset = raw = np = 0; o = ls = 0; el = 0;
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'E') return asm_back(n, v);
    if (*p == 'r') run = 1; else if (*p == 'b') raw = 1; else if (*p == 'q') q = 1; else if (*p == 'e') eset = 1; else if (*p == 'n') np = 1;
    else if ((*p == 'o' || *p == 'l') && !p[1] && i + 1 < n) { if (*p == 'o') of = v[++i]; else lf = v[++i]; break; }
    else { errs(v[0], v[i], "invalid option"); return 2; }
  }
  if (i != n - 1) { outln("usage: asm [-r run] [-o out.com] [-l listing] [-b no header] [-n no screen] [-q quiet] file.asm"); return 2; }
#ifndef HOST
  banklk = B32;
#endif
  f = xm(strlen(v[i]) + 5); strcpy(f, v[i]); if (!strchr(basen(f), '.')) strcat(f, ".asm");
  if (of) of = sdup(of);
  else { of = xm(strlen(f) + 5); strcpy(of, f); e = strchr(basen(of), '.'); strcpy(e ? (char *)e : of + strlen(of), raw ? ".bin" : ".com"); }
  { char *a = fs_abs(f), *b = fs_abs(of), *c = lf ? fs_abs(lf) : sdup(""); k = eq(a, b) || eq(a, c) || eq(b, c); xf(a); xf(b); xf(c); }
  if (k) { errs("asm", of, "the source and the target are the same"); st = 1; goto end; }
  t = sdup("ASMERR"); if (eset) var_unset(t); xf(t);
  hsh = xm(HMAX * 2); memset(hsh, 0, HMAX * 2); rec = xm(SHEAD + NMAX + 1); stp = nsym = 0; nerr = 0; tmem = 0; hs = str_mem(); hs->segs = xm(NTS);
#ifndef HOST
  if ((tb[0] = (u8)seg_get()) != 0) ntb = 1; else
#endif
  {
#ifdef HOST
    room = 60000;
#else
    room = heap_big(); room = room > 3500 ? room - 2500 : 1000; if (room > 6000) room = 6000;
#endif
    tmem = xm(room);
  }
  as_pass = 1; own = l7 = 0;
  if (!pass(f)) st = 1;
  else if (!nerr && !intr) {
    if (!(o = str_open(of, 1))) { errfs("asm", of); st = 1; }
    else {
      if (lf && !(ls = str_open(lf, 1))) { errfs("asm", lf); st = 1; }
      end = fp; pre = wn = 0;
      if (!raw) { if (!own && !np && fp - org0 < 0x3C00) { pre = 1; if (end < 0x103) end = 0x103; } outh(of); }
      as_pass = 2; werr = 0; if (!st) { pass(f); if (pre && !werr) { while (wn < 3) pw("", 1); asm_stub(o, end, (u8)sv[0] | (u16)(u8)sv[1] << 8, sv[2]); } }
      if (ls) { lsym(); str_close(ls); ls = 0; }
      str_close(o); o = 0;
      if (werr) st = 1;
      if (st || nerr || intr) fs_unlink(of);
    }
  }
  if (nerr) { st = 1; if (nerr > 10) { outn(nerr); outln(" errors"); } }
  if (!st && !q && !intr) { outs(of); outs(": "); outn(fp - org0); outs(" bytes, "); outn(nsym); outln(" labels"); }
  str_close(hs);
  xf(tmem); xf(rec); xf(hsh);
  if (eset && !intr) elist(f, (u8)st);
end:
#ifndef HOST
  banklk = 0;
#endif
  xf(f);
  chkint();
  if (run && !st) {
    if (raw) { errs("asm", of, "has no header, it cannot be run"); st = 1; }
#ifndef HOST
    else { ret_sm = fp - org0 < 0x3C00; st = run_prog(of, 0, 0, 0); }
#endif
  }
  xf(of); return st;
}
