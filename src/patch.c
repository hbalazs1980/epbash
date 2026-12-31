/* patch: puts what diff wrote (unified, context or normal) into the files. Hunks are looked for as the GNU patch does it: at their place, then further and further
   from it, then with one or two lines of context less. The new text goes to patch0.tmp; the old file is only touched when that is complete. */
#include "sh.h"
#ifndef HOST
#define NSG 8
typedef struct { Str *s, *t, *h; u32 *hp; u16 n, cap; u8 cr, nolf; u32 z; } Pf;      /* s: the old file, t: the new one; h holds the segments with the lines, or hp */
#else
typedef struct { Str *s, *t, *h; u32 *hp; u16 n, cap; u8 cr, nolf; u32 z; } Pf;
#endif
typedef struct { Vec o, n; u16 a, b, pre, suf; u8 ol, nl, cr; } Hk;     /* the old and the new lines, the first line of them (from 1), lines of context before and behind; ol, nl: the last line has no LF */
typedef struct {
  Pf f; Hk h; Str *in; char *l, *nm, *old, *new_; i16 strip; u8 rev, dry, sil, bak, fwd, force, made, open, inex, crs; u16 maxf; char *out; u16 line, hn, bad, done; i16 off, oadd; Str *rej; u8 st, skip; u8 pend; char *arg;
} Pt;
#ifdef HOST
static u8 banklk;
#else
extern u8 banklk;
#endif
static Pt g;             /* (in the bank: banklk keeps it in the memory) */
#define MISS 0xFFFF
/* ---- the lines of the old file: 24 bits offset, 8 bits of a sum (length, first character) */
static u32 lget(u16 i) {
#ifndef HOST
  if (!g.f.hp) { u32 v; far_rd(g.f.h->segs[i >> 12], (i & 4095) << 2, &v, 4); return v; }
#endif
  return g.f.hp[i];
}
static void lput(u16 i, u32 v) {
#ifndef HOST
  if (!g.f.hp) {
    if (!(i & 4095)) { u16 s; if (i >> 12 >= NSG || !(s = i ? seg_get() : seg_mc())) { errs("patch", g.nm, "too many lines"); sh_abort(2); } g.f.h->segs[i >> 12] = (u8)s; g.f.h->nseg = (u8)(i >> 12) + 1; }
    far_wr(g.f.h->segs[i >> 12], (i & 4095) << 2, &v, 4); return;
  }
#endif
  if (i >= g.f.cap) { errs("patch", g.nm, "too many lines"); sh_abort(2); }
  g.f.hp[i] = v;
}
static u8 sum(cc *s, u16 n) { if (n && s[n - 1] == '\r') n--; return n ? (u8)n ^ (u8)((u8)*s << 1) : 0; }
static void index_(void) {              /* where the lines begin; the entry n is the end */
  Str *s = g.f.s; u32 o = 0, b = 0; u16 k, m, len = 0; char c0 = 0, cl = 0, *p; Pf *f = &g.f;
  f->n = 0; f->cr = f->nolf = 0;
  if (s) while ((m = sfill(s)) != 0) {
    p = s->buf + s->pos; s->pos += m; con_brk(); chkint();
    while (m) {
      k = lfscan(p, m); if (k) { if (!len) c0 = *p; cl = p[k - 1]; len += k; }
      if (k == m) { o += k; break; }
      if (cl != '\r' || !len) ; else { if (!f->n) f->cr = 1; len--; }
      lput(f->n++, b << 8 | (len ? (u8)len ^ (u8)((u8)c0 << 1) : 0)); p += k + 1; m -= k + 1; o += k + 1; b = o; len = 0; cl = 0;
    }
  }
  if (len) { if (cl == '\r') len--; lput(f->n++, b << 8 | (len ? (u8)len ^ (u8)((u8)c0 << 1) : 0)); f->nolf = 1; }
  lput(f->n, o << 8); f->z = o;
}
static u8 same(u16 i, cc *p) {          /* is the line i (from 1) this one? The CR at the end does not count when the patch has none at all */
  u32 v = lget(i - 1); char *l; u16 n = strlen(p), m; u8 r;
  if ((u8)v != sum(p, n)) return 0;
  str_seek(g.f.s, v >> 8); l = sgets_(g.f.s); if (!l) return 0;
  m = strlen(l); if (!g.h.cr && m && l[m - 1] == '\r') l[m - 1] = 0;
  r = eq(l, p); xf(l); return r;
}
static u8 match_(u16 at, u16 pf, u16 sf) {
  Vec *o = &g.h.o; u16 i, e = o->n - sf; chkint();
  if ((i32)at + e - 1 > g.f.n) return 0;
  for (i = pf; i < e; i++) if (!same(at + i, o->v[i])) return 0;
  if (sf == 0 && o->n && g.h.ol && !(at + o->n - 1 == g.f.n)) return 0;
  return 1;
}
static u16 locate(u16 fz, u16 *pf_, u16 *sf_) {         /* the line where the hunk fits, 0: nowhere */
  Hk *h = &g.h; i16 con_ = h->pre > h->suf ? h->pre : h->suf, pf = (i16)fz + h->pre - con_, sf = (i16)fz + h->suf - con_; i32 at = (i32)h->a + g.off, mx, mn = (i32)g.done + 1, pos, neg, o;
  *pf_ = pf < 0 ? 0 : pf; *sf_ = sf < 0 ? 0 : sf;
  if (!h->o.n) return at < mn ? (u16)mn : at > (i32)g.f.n + 1 ? g.f.n + 1 : (u16)at;
  mx = (i32)g.f.n - ((i32)h->o.n - sf) + 1; pos = mx - at; neg = at - mn;
  if (pf < 0 && h->a <= 1) { o = 1 - at; if (g.done <= h->pre && o <= pos && match_(1, 0, *sf_)) { g.off += (i16)o; return 1; } return 0; }       /* the beginning of the file */
  if (sf < 0) { o = at - ((i32)g.f.n - h->o.n + 1); if (o <= neg && at - o >= 1 && match_((u16)(at - o), *pf_, 0)) { g.off -= (i16)o; return (u16)(at - o); } return 0; }     /* its end */
  for (o = 0; o <= pos || o <= neg; o++) {
    if (o <= pos && at + o >= mn && at + o >= 1 && match_((u16)(at + o), *pf_, *sf_)) { g.off += (i16)o; return (u16)(at + o); }
    if (o && o <= neg && at - o <= mx && at - o >= 1 && match_((u16)(at - o), *pf_, *sf_)) { g.off -= (i16)o; return (u16)(at - o); }
  }
  return 0;
}
/* ---- output ------------------------------------------------------------- */
static void put(cc *p, u16 n) { if (g.pend) { g.pend = 0; sputc(g.f.t, '\n'); } sputn(g.f.t, p, n); }
static void copy(u16 upto) {            /* the lines done+1 .. upto of the old file as they are */
  u32 a, e; u16 m; Str *s = g.f.s;
  if (g.done >= upto) return;
  a = lget(g.done) >> 8; e = lget(upto) >> 8; g.done = upto; if (!g.f.t) return;
  str_seek(s, a);
  while (a < e && (m = sfill(s)) != 0) { if (m > e - a) m = (u16)(e - a); put(s->buf + s->pos, m); s->pos += m; a += m; }
  if (upto == g.f.n && g.f.nolf) g.pend = 1;
}
static char *other(cc *x) {             /* the name with another extension */
  char *t = xm(strlen(g.nm) + 14), *q, *e; strcpy(t, g.nm); q = (char *)basen(t); e = strrchr(q, '.'); if (e) *e = 0;
  if (*x != '.') strcpy(q, x); else strcat(q, x); return t;
}
static void msg(cc *a) { if (!g.sil) outs(a); }
static void num(u32 v) { if (!g.sil) outn((i32)v); }
static void reject(void) {
  Hk *h = &g.h; u16 i = 0, j = 0, k; Str *r = g.rej; char t[12];
  if (g.dry) return;
  if (!r) { char *n = other(".rej"); r = g.rej = str_open(n, 1); if (!r) { errfs("patch", n); xf(n); return; } xf(n); outs(""); sputn(r, "--- ", 4); sputn(r, g.nm, strlen(g.nm)); sputn(r, "\n+++ ", 5); sputn(r, g.nm, strlen(g.nm)); sputc(r, '\n'); }
  sputn(r, "@@ -", 4); ltoa10(h->o.n ? h->a : h->a - 1, t); sputn(r, t, strlen(t)); sputc(r, ','); ltoa10(h->o.n, t); sputn(r, t, strlen(t));
  sputn(r, " +", 2); ltoa10(h->n.n ? h->b : h->b - 1, t); sputn(r, t, strlen(t)); sputc(r, ','); ltoa10(h->n.n, t); sputn(r, t, strlen(t)); sputn(r, " @@\n", 4);
  for (k = 0; k < h->pre; k++) { sputc(r, ' '); sputn(r, h->o.v[k], strlen(h->o.v[k])); sputc(r, '\n'); } i = j = h->pre;
  for (; i < h->o.n - h->suf; i++) { sputc(r, '-'); sputn(r, h->o.v[i], strlen(h->o.v[i])); sputc(r, '\n'); }
  for (; j < h->n.n - h->suf; j++) { sputc(r, '+'); sputn(r, h->n.v[j], strlen(h->n.v[j])); sputc(r, '\n'); }
  for (; i < h->o.n; i++) { sputc(r, ' '); sputn(r, h->o.v[i], strlen(h->o.v[i])); sputc(r, '\n'); }
}
static void swap(void) { Hk *h = &g.h; Vec v = h->o; u16 a = h->a; u8 l = h->ol; h->o = h->n; h->n = v; h->a = h->b; h->b = a; h->ol = h->nl; h->nl = l; }
static u8 leq(u16 i, u16 j) {           /* the same line in both halves? With or without an LF is a difference, too */
  Hk *h = &g.h; return eq(h->o.v[i], h->n.v[j]) && (h->ol && i + 1 == h->o.n) == (h->nl && j + 1 == h->n.n);
}
static void hunk(void) {                /* g.h goes into the file */
  Hk *h = &g.h; u16 fz, pf = 0, sf = 0, at = 0, i, nw, mf;
  if (g.rev) swap();
  h->pre = h->suf = 0; while (h->pre < h->o.n && h->pre < h->n.n && leq(h->pre, h->pre)) h->pre++;
  while (h->suf + h->pre < h->o.n && h->suf + h->pre < h->n.n && leq(h->o.n - 1 - h->suf, h->n.n - 1 - h->suf)) h->suf++;
  h->cr = 0; for (i = 0; i < h->o.n; i++) if (*h->o.v[i] && strchr(h->o.v[i], '\r')) h->cr = 1; for (i = 0; i < h->n.n; i++) if (*h->n.v[i] && strchr(h->n.v[i], '\r')) h->cr = 1;
  g.hn++;
  if (g.skip) { g.bad++; reject(); return; }
  mf = h->pre > h->suf ? h->pre : h->suf; if (mf > g.maxf) mf = g.maxf;
  for (fz = 0; fz <= mf; fz++) {
    if ((at = locate(fz, &pf, &sf)) != 0) break;
    if (g.hn == 1 && !g.force) {     /* is it in the file already? */
      u16 a2, x, y; u8 lf; i16 o2 = g.off; swap(); a2 = locate(fz, &x, &y); lf = !y && g.f.nolf != h->ol && h->o.n && a2 + h->o.n - 1 == g.f.n; swap(); g.off = o2;
      if (a2 && !lf) { msg(g.rev ? "Unreversed" : "Reversed (or previously applied)"); msg(" patch detected!  Skipping patch"); msg(g.fwd ? ".\n" : g.rev ? " (without -R it may fit).\n" : " (-R takes it out).\n"); g.skip = 1; g.bad++; reject(); return; }
    }
  }
  nw = (u16)((i16)(at ? at : h->a) + g.oadd);
  if (!at) { msg("Hunk #"); num(g.hn); msg(" FAILED at "); num(nw); msg(".\n"); g.bad++; reject(); return; }
  if (fz || g.off) {
    i16 o = g.off; g.inex = 1; msg("Hunk #"); num(g.hn); msg(" succeeded at "); num(nw); if (fz) { msg(" with fuzz "); num(fz); }
    if (o) { msg(" (offset "); num(o); msg(o == 1 || o == -1 ? " line)" : " lines)"); } msg(".\n");
  }
  copy(at + h->pre - 1);                /* (the lines around the change come from the file; the ones behind it may belong to the next hunk, too) */
  if (g.f.t) for (i = h->pre; i < h->n.n - h->suf; i++) {
    cc *l = h->n.v[i]; put(l, strlen(l)); if (g.f.cr && !h->cr) sputc(g.f.t, '\r');
    if (i + 1 == h->n.n && h->nl) g.pend = 1; else sputc(g.f.t, '\n');
  }
  g.done = at + h->o.n - h->suf - 1; g.oadd += (i16)(h->n.n - h->o.n);
}
/* ---- a file of the patch -------------------------------------------------- */
static u8 there(cc *n) { Ent *e = xm(sizeof(Ent)); u8 r = !fs_stat(n, e) && !(e->attr & A_DIR); xf(e); return r; }
static char *strip(cc *n) {             /* the name in a header, without the first g.strip directories (-1: all of them); 0: none */
  char *t, *q, *p; i16 k; if (!n) return 0;
  t = sdup(n); for (q = t; *q && *q != '\t'; q++) if (*q == '\\') *q = '/'; *q = 0; q = strstr(t, "  "); if (q) *q = 0; q = t + strlen(t); while (q > t && isws((u8)q[-1])) *--q = 0;
  if (eq(t, "/dev/null")) return t;
  if (g.strip < 0) p = (char *)basen(t); else for (p = t, k = g.strip; k; k--) { q = strchr(p, '/'); if (!q) break; while (*q == '/') q++; p = q; }
  p = sdup(p); xf(t); return p;
}
static void room(void) {                /* where the table of the lines goes: RAM segments, or a block of the heap when there are none */
  Pf *f = &g.f; u16 m;
#ifdef HOST
  m = 15000;
#else
  f->h = str_mem(); f->h->segs = xm(NSG); m = seg_mc();
  if (m) { seg_put((u8)m); return; }
  m = heap_big(); if (m > 5000) { m -= 3500; m >>= 2; } else m = 300; if (m > 2000) m = 2000;
#endif
  f->cap = m; f->hp = xm(m << 2);
}
static u8 begin(void) {                 /* the first hunk of a file: which one is it? 0 = ok */
  char *a, *b, *t; Pf *f = &g.f;
  if (g.open) return 0;
  g.open = 1; g.hn = g.bad = g.done = 0; g.off = g.oadd = 0; g.inex = g.made = g.skip = g.pend = 0; g.rej = 0; memset(f, 0, sizeof(Pf));
  if (g.arg) g.nm = sdup(g.arg);
  else {
    a = strip(g.old); b = strip(g.new_); if (g.rev) { t = a; a = b; b = t; }
    if (a && eq(a, "/dev/null")) t = b; else if (b && eq(b, "/dev/null")) t = a; else t = a && there(a) && !(b && strlen(b) < strlen(a) && there(b)) ? a : b && there(b) ? b : b ? b : a;
    g.nm = t && *t ? sdup(t) : 0; xf(a); xf(b);
    if (!g.nm) { errs("patch", 0, "no file name in the patch: patch FILE <PATCH"); g.st = 2; g.open = 2; return 1; }
  }
  msg(g.dry ? "checking file " : "patching file "); msg(g.out ? g.out : g.nm); msg("\n");
  if (there(g.nm)) {
#ifndef HOST
    Ent *e = xm(sizeof(Ent)); fs_stat(g.nm, e); if (e->attr & A_RO && !g.out) { xf(e); errs("patch", g.nm, "it is read only"); g.st = 2; g.open = 2; return 1; } xf(e);
#endif
    f->s = str_open(g.nm, 0); if (!f->s) { errfs("patch", g.nm); g.st = 2; g.open = 2; return 1; }
  } else { g.made = 1; f->s = str_mem(); str_rewind(f->s); }
  room();
  index_();
  if (!g.dry) { char *o = g.out ? sdup(g.out) : other("patch0.tmp"); f->t = str_open(o, 1); if (!f->t) { errfs("patch", o); g.st = 2; g.open = 2; } xf(o); }
  return g.open == 2;
}
static void finish(void) {              /* the end of the hunks of a file */
  Pf *f = &g.f; char *t, *o; u8 e = 0;
  if (!g.open) return;
  if (g.open == 1) {
    werr = 0; if (!g.skip || g.out) copy(f->n);
    if (f->t) str_close(f->t); f->t = 0; e = werr; werr = 0;
    if (f->s) str_close(f->s); f->s = 0;
    if (g.rej) str_close(g.rej); g.rej = 0;
    t = other("patch0.tmp");
    if (g.dry || g.out) ;
    else if (e) { errs("patch", g.nm, "it cannot be written, the old file stays"); fs_unlink(t); g.st = 2; }
    else if (g.skip || (g.hn == g.bad && !g.made)) fs_unlink(t);
    else {
      Ent *x = xm(sizeof(Ent)); u8 empty = !fs_stat(t, x) && !x->size; xf(x);
      o = other(".org");
      if (g.made) { if (g.bad == g.hn) fs_unlink(t); else e = fs_rename(t, basen(g.nm)); }
      else {
        if ((g.bak || g.inex || g.bad) && !eq(o, g.nm)) { fs_unlink(o); e = fs_rename(g.nm, basen(o)); } else e = fs_unlink(g.nm);
        if (!e) { if (empty && ((g.rev ? g.old : g.new_) && !memcmp(g.rev ? g.old : g.new_, "/dev/null", 9))) fs_unlink(t); else e = fs_rename(t, basen(g.nm)); } else { u8 z = fs_err; fs_unlink(t); fs_err = z; }
      }
      xf(o); if (e) { errfs("patch", g.nm); g.st = 2; }
    }
    if (g.bad) {
      num(g.bad); msg(" out of "); num(g.hn); msg(g.hn == 1 ? " hunk " : " hunks "); msg(g.skip ? "ignored" : "FAILED"); if (!g.dry) { o = other(".rej"); msg(" -- saving rejects to file "); msg(o); xf(o); } msg("\n"); if (!g.st) g.st = 1;
    }
    xf(t);
  }
  if (f->s) str_close(f->s); if (f->t) str_close(f->t); if (f->h) str_close(f->h); xf(f->hp); xf(g.nm); g.nm = 0; memset(f, 0, sizeof(Pf)); g.open = 0; con_flush();
}
/* ---- the text of the patch -------------------------------------------------- */
static u8 rl(void) {                    /* the next line in g.l; 0: the end */
  u16 n; xf(g.l); g.l = sgets_(g.in); if (!g.l) return 0; g.line++;
  n = strlen(g.l); if (g.crs && n && g.l[n - 1] == '\r') g.l[n - 1] = 0; return 1;
}
static u16 nr(cc **p) { u16 v = 0; while (isdg(**p)) { v = v * 10 + (u8)(**p - '0'); ++*p; } return v; }
static void bad_(void) { char t[12]; ltoa10(g.line, t); finish(); errs("patch: malformed patch at line", t, g.l ? g.l : "the end"); sh_abort(2); }
static void clr(void) { vec_free(&g.h.o); vec_free(&g.h.n); vec_init(&g.h.o); vec_init(&g.h.n); g.h.ol = g.h.nl = 0; }
static u8 nolf(void) { return g.l && g.l[0] == '\\' && g.l[1] == ' '; }
/* the functions leave the line behind the hunk in g.l (0: the end) */
static void uni(void) {                 /* @@ -a,n +b,m @@ */
  cc *p = g.l + 4; u16 n = 1, m = 1; char c; Hk *h = &g.h;
  clr(); h->a = nr(&p); if (*p == ',') { p++; n = nr(&p); } while (*p == ' ') p++; if (*p++ != '+') bad_(); h->b = nr(&p); if (*p == ',') { p++; m = nr(&p); } if (!n) h->a++; if (!m) h->b++;
  rl();
  while (n || m) {
    if (!g.l) bad_(); c = g.l[0];
    if (nolf()) { rl(); continue; }
    if (c == ' ' || c == '\t' || !c) { cc *t = c == ' ' ? g.l + 1 : g.l; if (!n || !m) bad_(); vec_add(&h->o, sdup(t)); vec_add(&h->n, sdup(t)); n--; m--; c = 3; }
    else if (c == '-') { if (!n) bad_(); vec_add(&h->o, sdup(g.l + 1)); n--; c = 1; }
    else if (c == '+') { if (!m) bad_(); vec_add(&h->n, sdup(g.l + 1)); m--; c = 2; }
    else bad_();
    if (!rl()) { if (n || m) bad_(); break; } if (nolf()) { if (c & 1) h->ol = 1; if (c & 2) h->nl = 1; rl(); }
  }
}
static u8 part(Vec *v, u8 ne, u16 *a, char stop) {      /* one half of a context hunk: "*** 1,5 ****" is in g.l; 1: it has lines */
  cc *p = g.l + 4; u16 b, n; u8 any = 0;
  *a = nr(&p); b = *a; if (*p == ',') { p++; b = nr(&p); } n = b ? b - *a + 1 : 0; if (b < *a) n = 0; if (!n) ++*a;
  rl();
  while (g.l && n) {
    char c = g.l[0], d = g.l[1];
    if (c == stop && d == stop) break; if (!((c == ' ' || c == '!' || c == '-' || c == '+') && (d == ' ' || !d)) && !(!c)) break;
    if (c == '-' && d == '-') break;
    vec_add(v, sdup(d ? g.l + 1 + (d != 0) : "")); { char *l = v->v[v->n - 1]; Sb x; sb_init(&x); sb_c(&x, c ? c : ' '); sb_s(&x, l); xf(l); v->v[v->n - 1] = sb_done(&x); }
    n--; any = 1; if (!rl()) break; if (nolf()) { if (ne) g.h.nl = 1; else g.h.ol = 1; rl(); }
  }
  return any;
}
static void ctx(void) {                 /* the line *************** was read */
  Hk *h = &g.h; u8 x, y; u16 i; Vec *f, *t;
  clr(); if (!rl() || memcmp(g.l, "*** ", 4)) bad_(); x = part(&h->o, 0, &h->a, '-'); if (!g.l || memcmp(g.l, "--- ", 4)) bad_(); y = part(&h->n, 1, &h->b, '*');
  if (!x || !y) {                       /* a half without changes is left out: it is the context of the other one */
    f = x ? &h->o : &h->n; t = x ? &h->n : &h->o; for (i = 0; i < f->n; i++) if (f->v[i][0] == ' ') vec_add(t, sdup(f->v[i]));
    if (t->n) { if (x && h->b > 1 && !h->n.n) h->b--; }
  }
  for (i = 0; i < h->o.n; i++) memmove(h->o.v[i], h->o.v[i] + 1, strlen(h->o.v[i])); for (i = 0; i < h->n.n; i++) memmove(h->n.v[i], h->n.v[i] + 1, strlen(h->n.v[i]));
}
static u8 ncmd(cc *p, u16 *v) {         /* 12,15c13 : v = a, b, command, c, d */
  if (!isdg(*p)) return 0; v[0] = v[1] = nr(&p); if (*p == ',') { p++; if (!isdg(*p)) return 0; v[1] = nr(&p); }
  v[2] = (u8)*p; if (*p != 'a' && *p != 'c' && *p != 'd') return 0; p++; if (!isdg(*p)) return 0; v[3] = v[4] = nr(&p); if (*p == ',') { p++; if (!isdg(*p)) return 0; v[4] = nr(&p); }
  return !*p;
}
static void norm_(u16 *v) {
  Hk *h = &g.h; u16 n = v[2] == 'a' ? 0 : v[1] - v[0] + 1, m = v[2] == 'd' ? 0 : v[4] - v[3] + 1;
  clr(); h->a = v[0] + !n; h->b = v[3] + !m; rl();
  for (; n; n--) { if (!g.l || g.l[0] != '<') bad_(); vec_add(&h->o, sdup(g.l[1] ? g.l + 2 : "")); rl(); if (nolf()) { h->ol = 1; rl(); } }
  if (v[2] == 'c') { if (!g.l || memcmp(g.l, "---", 3)) bad_(); rl(); }
  for (; m; m--) { if (!g.l || g.l[0] != '>') bad_(); vec_add(&h->n, sdup(g.l[1] ? g.l + 2 : "")); rl(); if (nolf()) { h->nl = 1; rl(); } }
}
static void setn(char **t, cc *s) { xf(*t); *t = sdup(s); }
static void all(void) {
  u16 v[5]; u16 any = 0; u8 hd = 0;
  g.l = 0; if (!rl()) return;
  while (g.l) {
    if (!memcmp(g.l, "@@ -", 4) && hd) { uni(); goto one; }
    if (!memcmp(g.l, "*******", 7) && hd) { ctx(); goto one; }
    if (ncmd(g.l, v)) { norm_(v); goto one; }
    if (!memcmp(g.l, "--- ", 4) || !memcmp(g.l, "*** ", 4)) {
      u8 c = g.l[0]; char *t;
      finish(); t = sdup(g.l + 4); if (g.l[strlen(g.l) - 1] == '\r') { g.crs = 1; }
      if (rl() && !memcmp(g.l, c == '-' ? "+++ " : "--- ", 4)) { setn(&g.old, t); setn(&g.new_, g.l + 4); hd = 1; rl(); }
      xf(t); continue;
    }
    if (!memcmp(g.l, "diff ", 5) || !memcmp(g.l, "Index: ", 7)) { finish(); hd = 0; if (g.l[0] == 'I') { setn(&g.old, g.l + 7); setn(&g.new_, g.l + 7); } }
    rl(); continue;
  one:
    any++; if (!begin()) hunk();
  }
  finish(); if (!any) { errs("patch", 0, "Only garbage was found in the patch input."); g.st = 2; }
}
i16 BANKED(c_patch)(i16 n, char **v) {  /* patch [-pN] [-R] [-N] [-f] [-b] [-s] [-F N] [--dry-run] [-o OUT] [-i PATCH] [FILE [PATCH]] */
  i16 i, r; char *p, *pf = 0; u8 k;
  banklk = B48; memset(&g, 0, sizeof(Pt)); g.strip = -1; g.maxf = 2; vec_init(&g.h.o); vec_init(&g.h.n);
  for (i = 1; i < n; i++) {
    p = v[i];
    if (*p != '-' || !p[1]) { if (!g.arg) g.arg = p; else pf = p; continue; }
    if (eq(p, "--dry-run")) { g.dry = 1; continue; } if (eq(p, "--reverse")) { g.rev = 1; continue; }
    if (p[1] == '-') goto us;
    for (p++; (k = *p) != 0; p++) {
      if (k == 'R') g.rev = 1; else if (k == 'N') g.fwd = 1; else if (k == 'f' || k == 't') g.force = 1; else if (k == 'b') g.bak = 1; else if (k == 's') g.sil = 1; else if (k == 'u' || k == 'c' || k == 'n' || k == 'l') ;
      else if (strchr("pFio", k)) {
        p++; if (!*p) { if (++i >= n) goto us; p = v[i]; }
        if (k == 'i') pf = p; else if (k == 'o') g.out = p; else { if (!isdg(*p)) goto us; if (k == 'p') g.strip = (i16)atol_(p); else g.maxf = (u16)atol_(p); }
        break;
      } else goto us;
    }
  }
  if (pf && !eq(pf, "-")) { g.in = str_open(pf, 0); if (!g.in) { errfs("patch", pf); banklk = 0; return 2; } } else g.in = fd[0];
  if (tty(0) && g.in == fd[0]) { us: errs("usage", "patch", "[-pN] [-R] [-b] [-s] [--dry-run] [-i PATCH] [FILE [PATCH]]"); banklk = 0; return 2; }
  all();
  if (g.in != fd[0]) str_close(g.in); clr(); xf(g.l); xf(g.old); xf(g.new_); r = g.st; banklk = 0; return r;
}
