/* asm: the command, the files, the messages. The assembler itself is in asm.c, z80mac.c and z80asm.c */
#include "asmi.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#else
u8 *host_seg(u8 s);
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
  case 47: return "the program would be written over this source";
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
    for (v = nm; *v; v++) sb_c(&x, *v == '/' ? '\\' : *v);           /* (EPVI gives the path to the EXDOS as it is) */
    sb_c(&x, ':'); sb_s(&x, b); sb_s(&x, ": "); sb_s(&x, m); sb_c(&x, '\n'); c->el = sb_done(&x);
  }
  con_flush();
  { Str *old = fd[1]; fd[1] = fd[2]; outs(nm); outs(":"); outs(b); outs(": "); outs(m); nl(); if (t && *t) { outs("    "); outln(t); } fd[1] = old; }
  xf(w);
}
static char *near_(AsmC *c, char *q) {  /* the file q beside the one which names it, or as it is. q is on the heap, it is freed */
  char *nm = c->in[c->lv].nm, *r, *d; cc *b; Ent *e = xm(sizeof(Ent));
  for (r = q; *r; r++) if (*r == '\\') *r = '/';
  b = basen(nm);
  if (q[0] != '/' && !strchr(q, ':')) for (;;) {
    if (b != nm) {
      d = sdup(nm); d[b - nm] = 0; r = joinpath(d, q); xf(d);
      if (!fs_stat(r, e)) { xf(q); q = r; break; }
      xf(r);
    }
    if (!c->prj || nm == c->prj) break;
    nm = c->prj; b = basen(nm);         /* beside the project */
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
  if ((c->hm->segs[0] = (u8)seg_get()) != 0) { c->hm->nseg = 1; return 0x4000; }
  r = heap_big(); r = r > 1500 ? r - 1200 : 0; if (r > 5000) r = 5000; if (r) c->mm = xm(r); return r;
}
static void start(AsmC *c) {
  c->hsh = xm(HMAX * 2); memset(c->hsh, 0, HMAX * 2); c->rec = xm(140); c->hs = str_mem(); c->hs->segs = xm(NTS);
  if ((c->hs->segs[0] = (u8)seg_get()) != 0) { c->hs->nseg = 1; return; }
#ifdef HOST
  c->room = 60000;
#else
  { u16 r = heap_big(); r = r > 3500 ? r - 2500 : 1000; c->room = r > 6000 ? 6000 : r; }
#endif
  c->tmem = xm(c->room);
}
static Str *segm(void) {                /* a stream in the memory that has its first segment, or 0 */
  u8 g = (u8)seg_get(); Str *s;
  if (!g) return 0;
  s = str_mem(); s->segs = xm(1); s->segs[0] = g; s->nseg = 1; return s;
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
    trd(c, a, SHEAD); j = rec[6] & 127;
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
/* ---- reading the source: 16 KB at once when there is a segment for it */
#ifdef HOST
static u16 farln(u8 sg, u16 o, char *to, u16 n) { u16 k = 0; while (k < n) { far_rd(sg, o + k, to + k, 1); if (to[k++] == '\n') break; } return k; }
#else
static u8 fl_s; static u16 fl_o; static char *fl_t;
static u16 fl(u16 n) __naked {          /* n > 0 bytes at most, up to the LF. How many */
  (void)n; __asm
	push	hl
	ld	b, h
	ld	c, l
	in	a, (0xB1)
	ld	(3$+1), a
	ld	hl, (_fl_o)
	set	6, h
	ld	de, (_fl_t)
	ld	a, (_fl_s)
	out	(0xB1), a
1$:	ld	a, (hl)
	ldi
	jp	po, 2$
	cp	#10
	jp	nz, 1$
2$:
3$:	ld	a, #0
	out	(0xB1), a
	pop	hl
	or	a
	sbc	hl, bc
	ex	de, hl
	ret
  __endasm;
}
static u16 farln(u8 sg, u16 o, char *to, u16 n) { fl_s = sg; fl_o = o; fl_t = to; return fl(n); }
#endif
static i16 rd16(Str *s) {
  i16 r;
#ifdef HOST
  r = fs_read(s->h, host_seg(s->segs[0]), 16384);
#else
  fs_seg = s->segs[0]; r = fs_read(s->h, (void *)0x4000, 16384); fs_seg = 0;
#endif
  return r;
}
static u8 openf(AsmC *c, char *nm) {    /* the file nm (heap) for the level c->lv */
  Str *s; u8 g, k; char *a = fs_abs(nm);
  k = eq(a, c->oa) || (c->ob && eq(a, c->ob)) ? 47 : 40; s = k == 47 ? 0 : str_open(nm, 0); xf(a); c->lk = k;      /* (the program must not be written over a source) */
  c->in[c->lv].s = s; c->in[c->lv].nm = nm; c->in[c->lv].ln = 0;
  if (!s) return 0;
  if (s->type == S_FILE && c->hs->nseg && (g = (u8)seg_get()) != 0) { s->segs = xm(1); s->segs[0] = g; s->nseg = 1; }
  return 1;
}
static char *getl(AsmC *c) {            /* the next line, or 0. Give it back with putl() */
  Str *s = c->in[c->lv].s; u16 k = 0, n; char *p;
  if (!s->nseg) return sgets_(s);
  if (!c->ln_) c->ln_ = xm(c->lcap = 256);
  for (;;) {
    n = s->len - s->pos;
    if (!n) {
      i16 r = 0;
      chkint();
      if (!s->eof) r = rd16(s);
      if (r <= 0) { s->eof = 1; if (!k) return 0; break; }
      s->pos = 0; s->len = n = r;
    }
    if (n > c->lcap - 1 - k) n = c->lcap - 1 - k;
    n = farln(s->segs[0], s->pos, c->ln_ + k, n); s->pos += n; k += n;
    if (c->ln_[k - 1] == '\n') { k--; break; }
    if (k == c->lcap - 1) { p = xm(c->lcap * 2); memcpy(p, c->ln_, k); xf(c->ln_); c->ln_ = p; c->lcap *= 2; }
  }
  if (k && c->ln_[k - 1] == '\r') k--;
  c->ln_[k] = 0; return c->ln_;
}
static void putl(AsmC *c, char *t) { if (t != c->ln_) xf(t); }
/* ---- the project: a list of sources, as if they were included one after the other */
static char *prjl(char *t) {            /* a line of it without spaces around it, 0 = nothing for us */
  char *e;
  while (*t == ' ' || *t == '\t') t++;
  for (e = t + strlen(t); e > t && (u8)e[-1] <= ' '; e--) ;
  *e = 0; return !*t || *t == ';' || *t == '#' ? 0 : t;
}
static char *prjfind(cc *f) {           /* f: a source. The project it belongs to (heap), or 0 */
  char *a = fs_abs(f), *p = 0; u8 i; cc *b; Ent *e = xm(sizeof(Ent));
  for (i = 0; i < 2 && !p; i++) {
    b = basen(a); if (b == a) break;
    a[b - a] = 0; p = joinpath(a, "project.prj");
    if (fs_stat(p, e) || e->attr & A_DIR) { xf(p); p = 0; }
    { u16 n = strlen(a); if (n < 2 || a[n - 2] == ':') break; a[n - 1] = 0; }        /* one higher */
  }
  xf(a); xf(e); return p;
}
static char *beside(cc *f, cc *q) {     /* q as seen from the directory of f */
  char *d, *r; cc *b = basen(f);
  if (q[0] == '/' || strchr(q, ':') || b == f) return sdup(q);
  d = sdup(f); d[b - f] = 0; r = joinpath(d, q); xf(d); return r;
}
static u8 prjhead(AsmC *c, char **of, char **lf) {     /* out=, list=, and the name of the program from the first file. 0 = no file in it */
  Str *s = str_open(c->prj, 0); char *t, *p, *q, *o = 0; u8 any = 0, n;
  if (!s) { errfs("asm", c->prj); return 0; }
  while ((t = sgets_(s)) != 0) {
    for (q = t; *q; q++) if (*q == '\\') *q = '/';
    p = prjl(t);
    if (p && (q = strchr(p, '=')) != 0) {
      n = 0; if ((up(p[0]) == 'O' && up(p[1]) == 'U' && up(p[2]) == 'T')) n = 1; else if (up(p[0]) == 'L' && up(p[1]) == 'I' && up(p[2]) == 'S' && up(p[3]) == 'T') n = 2;
      for (q++; *q == ' '; q++) ;
      if (n == 1 && !*of && *q) *of = beside(c->prj, q); else if (n == 2 && !*lf && *q) *lf = beside(c->prj, q);
    } else if (p && !any) { any = 1; o = beside(c->prj, basen(p)); }
    xf(t);
  }
  str_close(s);
  if (!any) errs("asm", c->prj, "no source file in it");
  else if (!*of) { cc *d = strchr(basen(o), '.'); *of = xm(strlen(o) + 5); strcpy(*of, o); strcpy(d ? *of + (d - o) : *of + strlen(o), c->raw ? ".bin" : ".com"); }
  xf(o); return any;
}
static u8 pass(AsmC *c, cc *f, u8 n) {  /* 0: the file cannot be opened */
  char *t; u8 e, stop = 0; u16 k, ln = 0; Str *s;       /* ln: c->in[c->lv].ln, there when it is needed */
  c->lv = 0; c->mn = 0; c->back = 0;
  if (!openf(c, sdup(f))) { errfs("asm", f); xf(c->in[0].nm); return 0; }
  asm_pass(c, n); if (n == 2 && !c->raw) head(c);
  s = c->in[0].s;
  while (!intr && !stop) {
    if (s->nseg && s->len - s->pos > 255 && c->ln_ && (k = farln(s->segs[0], s->pos, c->ln_, 255), c->ln_[k - 1] == '\n')) {      /* (most of the lines) */
      s->pos += k; t = c->ln_; k--;
    } else {
      t = getl(c);
      if (!t) { if (!c->lv) break; close_(c); c->lv--; s = c->in[c->lv].s; ln = c->in[c->lv].ln; continue; }
      k = strlen(t);
    }
    if (k && t[k - 1] == '\r') k--;
    t[k] = 0; ln++;
    if (c->prj && !c->lv) {
      char *q = prjl(t); if (!q || strchr(q, '=')) { putl(c, t); continue; }
      c->kind = 2; c->fn = sdup(q); e = 0; goto kind;
    }
    if (ln == 1 && c->lv == (c->prj != 0) && !memcmp(t, ";dasm", 5)) c->np = 1;   /* dasm: made of a whole program: it needs no start part */
    if (k > MAXL) {                     /* a long line may be short enough without its comment */
      u8 qu = 0; u16 j;
      for (j = 0; t[j] && (qu || t[j] != ';'); j++) if (qu ? t[j] == qu : t[j] == '"' || (t[j] == '\'' && (!j || up(t[j - 1]) != 'F'))) qu = qu ? 0 : t[j];
      k = j > MAXL ? 255 : j;
    }
    e = asm_feed(c, t, (u8)k);
kind:
    if (!e && !c->kind) { putl(c, t); continue; }
    c->in[c->lv].ln = ln;
    if (e) { if (!intr) err(c, e, c->tx); xf(c->tx); xf(c->mn); c->mn = 0; c->back = 0; stop = c->stop; if (stop) c->kind = 1; }
    else if (c->kind == 1) stop = 1;
    else if (c->kind == 2) {
      if (c->lv + 1 + !c->prj == DEEP) { err(c, 41, t); xf(c->fn); }
      else {
        char *q = near_(c, c->fn); c->lv++;
        if (openf(c, q)) { s = c->in[c->lv].s; ln = 0; } else { c->lv--; err(c, c->lk, t); xf(q); }
      }
    }
    putl(c, t);
  }
  c->in[c->lv].ln = ln; e = asm_open(); if (!intr && !(stop && c->stop) && e) err(c, e, 0);
  for (;;) { close_(c); if (!c->lv) break; c->lv--; }
  return 1;
}
/* ---- the program from the first pass: see asm_re() in asm.c */
static void patch(Str *m, u16 o, char *p, u16 n) {
  u16 k = 0x4000 - (o & 0x3FFF); u8 s = o >> 14;
  if (k > n) k = n;
  far_wr(m->segs[s], o & 0x3FFF, p, k); if (n > k) far_wr(m->segs[s + 1], 0, p + k, n - k);
}
static u8 quick(AsmC *c, cc *of) {      /* 0 = a second pass is needed, 1 = the program is written (or could not be: werr) */
  Str *m = c->im, *r = c->rw, *o; u8 i, ok = 1; i16 k; u16 h[2], left, n, at = 0; char *t;
  if (!m || !c->one || m->spill >= 0 || r->spill >= 0 || c->len < 3) return 0;
  str_rewind(m); str_rewind(r); t = xm(MAXL + 2);
  if (r->nseg > 3) ok = 0;
  while (ok && at != (u16)r->wp) {      /* the text, LF, address, scope; it may go over into the next segment */
    for (i = 0; ; ) { n = 0x4000 - (at & 0x3FFF); if (n > MAXL + 1 - i) n = MAXL + 1 - i; n = farln(r->segs[at >> 14], at & 0x3FFF, t + i, n); i += (u8)n; at += n; if (t[i - 1] == '\n' || i > MAXL) break; }
    t[i - 1] = 0;
    for (i = 0; i < 4; i += (u8)n) { n = 0x4000 - (at & 0x3FFF); if (n > 4 - i) n = 4 - i; far_rd(r->segs[at >> 14], at & 0x3FFF, (u8 *)h + i, n); at += n; }
    chkint(); if (intr || asm_re(c, h, t)) ok = 0; else { n = c->la; n -= c->org; patch(m, n, c->lb, c->ln); }
  }
  xf(t); if (!ok) return 0;
  c->pre = !c->raw && !c->own && !c->np && c->len < 0x3C00;
  if (c->pre) { char *x = xm(3); n = c->len + 0x100; far_rd(m->segs[0], 0, x, 3); memcpy(c->lb, x, 3); x[0] = (char)0xC3; x[1] = (char)n; x[2] = (char)(n >> 8); far_wr(m->segs[0], 0, x, 3); xf(x); }
  werr = 0;
  if (!(o = c->o = str_open(of, 1))) { errfs("asm", of); werr = 1; return 1; }
  if (!c->raw) head(c);
  left = c->len; i = 0;
#ifndef HOST
  if (o->type == S_FILE) {
    str_flush(o);
    for (; left && !werr; i++, left -= n) {
      n = left > 16384 ? 16384 : left; fs_seg = m->segs[i]; k = fs_write(o->h, (void *)0x4000, n); fs_seg = 0;
      if (k != (i16)n) { errfs("write error", 0); werr = 1; }
    }
  } else
#endif
  { u16 a = 0; for (; left; left -= n, a += n) { n = left > 128 ? 128 : left; far_rd(m->segs[a >> 14], a & 0x3FFF, c->rec, n); sputn(o, c->rec, n); } }
  if (c->pre && !werr) asm_stub(o, 0x100 + c->len, (u8)c->lb[0] | (u16)(u8)c->lb[1] << 8, c->lb[2]);
  return 1;
}
B(c_asm) {
  i16 i, st = 0; u16 ln; char *p, *f, *of = 0, *lf = 0, *t; u8 run = 0, q = 0, k, good = 0, pj = 0; cc *e; AsmC *c = xm(sizeof(AsmC));
  memset(c, 0, sizeof(AsmC));
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'E') { xf(c); return asm_back(n, v); }
    if (*p == 'r') run = 1; else if (*p == 'b') c->raw = 1; else if (*p == 'q') q = 1; else if (*p == 'e') c->eset = 1; else if (*p == 'n') c->np = 1; else if (*p == 'p') pj = 1;
    else if ((*p == 'o' || *p == 'l') && !p[1] && i + 1 < n) { if (*p == 'o') of = v[++i]; else lf = v[++i]; break; }
    else { errs(v[0], v[i], "invalid option"); xf(c); return 2; }
  }
  if (i == n) { pj = 2; c->prj = prjfind("x"); }
  if (i < n - 1 || (pj == 2 && !c->prj)) {
    outln("usage: asm [-r run] [-o out.com] [-l listing] [-b no header] [-n no screen] [-q quiet] file.asm\n       asm [...]   without a file: the sources in project.prj"); xf(c); return 2;
  }
  if ((of && newdir(of, 0)) || (lf && newdir(lf, 0))) { xf(c); return 1; }
  if (of) of = sdup(of); if (lf) lf = sdup(lf);
  if (pj < 2) {
    f = xm(strlen(v[i]) + 5); strcpy(f, v[i]); if (!strchr(basen(f), '.')) strcat(f, ".asm");
    if (extis(f, ".prj")) c->prj = fs_abs(f); else if (pj) { c->prj = prjfind(f); if (c->eset) { p = fs_abs(f); xf(f); f = p; } }
  }
  if (c->prj) {
    if (pj < 2) xf(f); f = sdup(c->prj);
    if (!prjhead(c, &of, &lf)) { st = 1; goto end; }
  }
  if (!of) { of = xm(strlen(f) + 5); strcpy(of, f); e = strchr(basen(of), '.'); strcpy(e ? (char *)e : of + strlen(of), c->raw ? ".bin" : ".com"); }
  { char *a = fs_abs(f), *b = fs_abs(of), *d = lf ? fs_abs(lf) : sdup(""); k = eq(a, b) || eq(a, d) || eq(b, d); xf(a); c->oa = b; c->ob = d; }
  if (k) { errs("asm", of, "the source and the target are the same"); st = 1; goto end; }
  t = sdup("ASMERR"); if (c->eset) var_unset(t); xf(t);
  start(c); asm_init(c);
  if (c->hs->nseg && !lf && (c->im = segm()) != 0 && !(c->rw = segm())) { str_close(c->im); c->im = 0; }
  if (!pass(c, f, 1)) st = 1;
  else if (!c->nerr && !intr && quick(c, of)) st = werr;
  else if (!c->nerr && !intr) {
    str_close(c->im); str_close(c->rw); c->im = c->rw = 0;
    if (!(c->o = str_open(of, 1))) { errfs("asm", of); st = 1; }
    else {
      if (lf && !(c->ls = str_open(lf, 1))) { errfs("asm", lf); st = 1; }
      werr = 0; if (!st) { pass(c, f, 2); good = 1; }
    }
  }
  asm_done(c, good);
  if (good && c->ls) lsym(c);
  str_close(c->im); str_close(c->rw); xf(c->ln_);
  str_close(c->ls); str_close(c->hs); str_close(c->hm); xf(c->tmem); xf(c->mm); xf(c->rec); xf(c->hsh);
  if (c->o) { str_close(c->o); if (werr) st = 1; if (st || c->nerr || intr) fs_unlink(of); }
  if (c->nerr) { st = 1; if (c->nerr > 10) { outn(c->nerr); outln(" errors"); } }
  if (!st && !q && !intr) { outs(of); outs(": "); outn(c->len); outs(" bytes, "); outn(c->nsym); outln(" labels"); }
  if ((c->eset || !st) && !intr) elist(c, f, (u8)st);
end:
  xf(c->oa); xf(c->ob); k = c->raw; ln = c->len; xf(f); xf(lf); xf(c->prj); xf(c);
  chkint();
  if (run && !st) {
    if (k) { errs("asm", of, "has no header, it cannot be run"); st = 1; }
#ifndef HOST
    else { ret_sm = ln < 0x3C00; st = run_prog(of, 0, 0, 0); }
#endif
  }
  xf(of); return st;
}
