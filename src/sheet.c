/* sheet: a small spreadsheet for .csv files. The cells are in RAM segments: a table of references (128 rows of 64 columns in a segment) and a pool of
   records (a reference is a place in units of 4 bytes). A formula keeps its text and its last value. The dialogs are in mcv2.c (sh_dlg).
   The variables are in the bank (link.py): it stays loaded meanwhile (banklk), and nothing here may be given to far_rd/far_wr or to another bank. */
#include "awk.h"
#include <stddef.h>
#undef cell
#undef rec
#undef find
#undef nr
#undef eval
#ifdef HOST
void *calloc(size_t, size_t); void free(void *);
static u8 *hseg[40]; static u8 hn_; static u8 banklk;
static u8 sg_(void) { hseg[++hn_] = calloc(1, 16384); return hn_; }
static void rd_(u8 s, u16 o, void *b, u16 n) { memcpy(b, hseg[s] + o, n); }
static void wr_(u8 s, u16 o, const void *b, u16 n) { memcpy(hseg[s] + o, b, n); }
#define con_brk()
static i16 con_key_(void) { return 0; }
#define con_key con_key_
#include "mcv.h"
#define seg_get sg_
#define seg_mc sg_
#define far_rd rd_
#define far_wr wr_
#define seg_put(s) free(hseg[s])
#else
#include "mc.h"
#include "mcv.h"
extern u8 banklk;
#endif
#define MC 64                           /* columns, rows */
#define MR 1024
#define TX 250                          /* the characters of a cell */
#define FM 600                          /* formulas */
enum { F_FORM = 1, F_NUM = 2, F_ERR = 4, F_QUO = 8 };
enum { E_SYN = 1, E_DIV, E_VAL, E_CIRC, E_REF, E_WAIT = 9 };
typedef struct { u8 n, rn, fl, g; Num v; char t[TX + 2 + 64]; } Rec;    /* t: the text, then (rn) the text that a formula gives */
#define HD offsetof(Rec, t)
typedef struct { u16 r; u8 c; } Rc;
static Rec *q; static u8 *rs, *ps, *wid; static u8 np, gen, full, sep, dc, dirty; static u16 pu, nf, rows; static u8 cols; static Rc *fm; static char *rb;    /* rb: a row of the table */
/* ---- the store */
static u16 ref(u16 r, u8 c) { u16 x; if (r >= rows || c >= MC || !rs[r >> 7]) return 0; far_rd(rs[r >> 7], ((r & 127) << 7) | (c << 1), &x, 2); return x; }
static u8 get(u16 r, u8 c) {            /* the cell into q; 0: it is empty */
  u16 x = ref(r, c), o; u8 g; u16 k;
  if (!x) { memset(q, 0, HD + 2); return 0; }
  g = ps[x >> 12]; o = (x & 0xFFF) << 2; far_rd(g, o, q, 24); k = HD + q->n + 1 + (q->rn ? q->rn + 1 : 0);
  if (k > 24) far_rd(g, o + 24, (u8 *)q + 24, k - 24);
  return 1;
}
static u8 units(u8 n, u8 rn) { return (u8)((HD + n + 1 + (rn ? rn + 1 : 0) + 3) >> 2); }
static u8 put(u16 r, u8 c) {            /* q into the cell; 1: no memory */
  u16 x = ref(r, c); u8 u = units(q->n, q->rn), h[4], i; char *z;
  if (!q->n) { if (x) { x = 0; far_wr(rs[r >> 7], ((r & 127) << 7) | (c << 1), &x, 2); } return 0; }
  if (r >= rows) rows = r + 1; if (c >= cols) cols = c + 1;
  if (!rs[r >> 7]) { u8 g = (u8)seg_mc(); if (!g) return full = 1; z = xm(128); memset(z, 0, 128); for (i = 0; i < 128; i++) far_wr(g, (u16)i << 7, z, 128); xf(z); rs[r >> 7] = g; }
  if (x) { far_rd(ps[x >> 12], (x & 0xFFF) << 2, h, 4); if (units(h[0], h[1]) < u) x = 0; }
  if (!x) {
    if ((pu & 0xFFF) + u > 0xFF9) pu = (pu | 0xFFF) + 1;
    if ((pu >> 12) == np) { u8 g = np < 16 ? (u8)(np < 2 ? seg_mc() : seg_get()) : 0; if (!g) return full = 1; ps[np++] = g; pu |= 1; }
    x = pu; pu += u; far_wr(rs[r >> 7], ((r & 127) << 7) | (c << 1), &x, 2);
  }
  far_wr(ps[x >> 12], (x & 0xFFF) << 2, q, HD + q->n + 1 + (q->rn ? q->rn + 1 : 0)); return 0;
}
/* a number; with another separator than the comma 1,5 is one too */
static u8 numv(cc *s, Num *r) {
  Num x; u8 k; char *t, *p; if (!*s || (u8)*s > '9') return 0;
  if (sep == ',' || !(p = strchr(s, ','))) { t = sdup(s); k = looks(t, &x); }
  else { t = sdup(s); p = strchr(t, ','); *p = '.'; k = !strchr(p + 1, ',') && looks(t, &x); if (k) dc = 1; }
  xf(t); *r = x; return k;
}
static void fdel(u16 r, u8 c) { u16 i; Rc *f = fm; for (i = 0; i < nf; i++, f++) if (f->r == r && f->c == c) { *f = fm[--nf]; return; } }
static void setc(u16 r, u8 c, cc *t, u8 quo) {  /* a new text for the cell (heap) */
  u16 n = strlen(t); Num v; u8 fl = quo ? F_QUO : 0;
  if (ref(r, c)) { get(r, c); if (q->fl & F_FORM) fdel(r, c); }
  if (n > TX) n = TX;
  if (*t == '=' && n > 1) { if (nf < FM) { fm[nf].r = r; fm[nf++].c = c; fl |= F_FORM; } } else if (!quo && numv(t, &v)) fl |= F_NUM;
  q->n = (u8)n; q->rn = 0; q->fl = fl; q->g = 0; if (fl & F_NUM) q->v = v; memcpy(q->t, t, n); q->t[n] = 0;
  put(r, c);
}
static char *nstr(Num *v) {             /* a number as text (heap) */
  char *f, *t, *p; if (!v->e) { t = xm(12); ltoa10(v->m, t); return t; }
  f = sdup("%.10g"); t = fmtv(f, 0, v); xf(f); if (dc && (p = strchr(t, '.')) != 0) *p = ','; return t;
}
static cc *const en[] = { "", "#SYNTAX!", "#DIV/0!", "#VALUE!", "#CIRC!", "#REF!" };
static char *show(void) {               /* what is seen of the cell in q (heap) */
  if (!(q->fl & F_FORM)) return sdup(q->t); if (q->fl & F_ERR) return sdup(en[(u8)q->v.m]); if (q->fl & F_NUM) return nstr(&q->v); return sdup(q->rn ? q->t + q->n + 1 : "");
}
/* ---- formulas */
static cc *p; static u8 er, sk, dep, abs_; static u16 rr; static u8 rc;    /* sk: this branch does not count */
static void ws(void) { while (*p == ' ') p++; }
static u8 refp(void) {                  /* B12, $B$12: rr, rc, abs_ (1 the column, 2 the row) */
  cc *s = p; u16 r = 0; u8 c = 0, k = 0; abs_ = 0;
  if (*s == '$') { s++; abs_ = 1; }
  for (; isal((u8)*s) && *s != '_' && k < 3; s++, k++) c = c * 26 + (up((u8)*s) - 'A' + 1);
  if (!k || k > 2) return 0; if (*s == '$') { s++; abs_ |= 2; }
  if (!isdg(*s)) return 0; while (isdg(*s) && r < 5000) r = r * 10 + (*s++ - '0');
  if (isid((u8)*s) || *s == '(' || !r || r > MR || c > MC) return 0;
  rr = r - 1; rc = c - 1; p = s; return 1;
}
static void vf(Val *v) { if (v->t == T_STR) xf(v->s); v->t = T_UN; }
static void nz(Num *n, i32 v) { n->m = v; n->e = 0; }
static void cellv(u16 r, u8 c, Val *v) {
  v->t = T_UN; if (sk || !get(r, c)) return;
  if (q->fl & F_FORM && q->g != gen) { er = E_WAIT; return; }
  if (q->fl & F_ERR) { er = (u8)q->v.m; return; }
  if (q->fl & F_NUM) { v->t = T_NUM; v->n = q->v; } else { v->t = T_STR; v->s = show(); }
}
static void tonum(Val *v) {
  if (v->t == T_NUM) return;
  if (v->t == T_STR) { Num x; u8 k = numv(v->s, &x); vf(v); if (!k) { if (!sk && !er) er = E_VAL; nz(&x, 0); } v->n = x; } else nz(&v->n, 0);
  v->t = T_NUM;
}
static void totxt(Val *v) { if (v->t == T_NUM) v->s = nstr(&v->n); else if (v->t == T_UN) v->s = sdup(""); v->t = T_STR; }
static void op2(char o, Val *a, Val *b) {
  tonum(a); tonum(b); if (er || sk) return;
  if (o == '^') {
    Num x = a->n, y; i16 n = (i16)b->n.m, i; if (b->n.e || b->n.m > 200 || b->n.m < -200) { er = E_VAL; return; }
    nz(&y, 1); for (i = n < 0 ? -n : n; i; i--) arith_('*', &y, &x); if (n < 0) { if (!y.m) { er = E_DIV; return; } nz(&x, 1); arith_('/', &x, &y); y = x; } a->n = y; return;
  }
  if (o == '/' && !b->n.m) { er = E_DIV; return; }
  arith_(o, &a->n, &b->n);
}
static void ex(Val *v);
static i8 cmp_(Val *a, Val *b) {
  Num x; i16 c;
  if (a->t == T_STR || b->t == T_STR) { totxt(a); totxt(b); c = strcmp(a->s, b->s); return c < 0 ? -1 : c > 0; }
  tonum(a); tonum(b); x = a->n; arith_('-', &x, &b->n); return x.m < 0 ? -1 : x.m > 0;
}
static u8 arg(void) { ws(); if (*p == ';' || (*p == ',' && !(dc && isdg(p[1]) && isdg(p[-1])))) { p++; return 1; } return 0; }
enum { FN_SUM, FN_AVG, FN_MIN, FN_MAX, FN_COUNT, FN_IF, FN_ROUND, FN_ABS, FN_INT };
static cc fnm[] = "SUM\0" "AVG\0" "MIN\0" "MAX\0" "COUNT\0" "IF\0" "ROUND\0" "ABS\0" "INT\0" "AVERAGE\0";
static u16 cnt; static Num *ac;          /* (on the heap: another bank counts with it) */
#define acc (*ac)
static void add_(u8 f, Val *v) {
  if (v->t != T_NUM) return; cnt++;
  if (f <= FN_AVG) arith_('+', &acc, &v->n);
  else if (f <= FN_MAX) { Num x; if (cnt == 1) { acc = v->n; return; } x = v->n; arith_('-', &x, &acc); if (f == FN_MIN ? x.m < 0 : x.m > 0) acc = v->n; }
}
static void trn(Num *n) { while (n->e < 0) { n->m /= 10; n->e++; if (!n->m) n->e = 0; } }
static void aggr(u8 f, Val *v) {
  Num a0 = acc, x; u16 n0 = cnt; Num a; u16 n; cc *s;
  nz(&acc, 0); cnt = 0;
  do {
    ws(); s = p;
    if (refp() && (ws(), *p == ':')) {
      u16 r0 = rr, r1, r; u8 c0 = rc, c1, c; p++; ws(); if (!refp()) { er = E_SYN; break; }
      r1 = rr; c1 = rc; if (r1 < r0) { r = r0; r0 = r1; r1 = r; } if (c1 < c0) { c = c0; c0 = c1; c1 = c; } if (r1 >= rows) r1 = rows ? rows - 1 : 0;
      if (!sk) for (r = r0; r <= r1 && !er; r++) { con_brk(); for (c = c0; c <= c1 && !er; c++) { cellv(r, c, v); if (!er) add_(f, v); vf(v); } }
    } else {
      p = s; a = acc; n = cnt; ex(v); acc = a; cnt = n; if (er) break; if (v->t == T_STR && f != FN_COUNT) tonum(v); add_(f, v); vf(v);
    }
  } while (!er && arg());
  if (!er) { if (f == FN_COUNT) nz(&acc, cnt); else if (f == FN_AVG) { if (!cnt) { if (!sk) er = E_DIV; } else { nz(&x, cnt); arith_('/', &acc, &x); } } }
  v->t = T_NUM; v->n = acc; acc = a0; cnt = n0;
}
static void func(u8 f, Val *v) {
  Val b; u8 yes, s0;
  if (f <= FN_COUNT) { aggr(f, v); return; }
  ex(v); if (er) return;
  if (f == FN_IF) {
    tonum(v); yes = v->n.m != 0; s0 = sk; v->t = T_UN;
    if (!arg()) { er = er ? er : E_SYN; return; }
    if (!yes) sk = 1; ex(v); sk = s0; if (er) return; if (!yes) vf(v);
    b.t = T_UN; if (arg()) { if (yes) sk = 1; ex(&b); sk = s0; if (yes) vf(&b); else *v = b; }
    return;
  }
  tonum(v); if (er) { if (er != E_WAIT) return; return; }
  if (f == FN_ABS) { if (v->n.m < 0) v->n.m = -v->n.m; return; }
  b.t = T_UN; if (f == FN_ROUND && arg()) ex(&b); tonum(&b); if (er) return;
  if (f == FN_ROUND) {
    Num h; i16 d = b.n.e ? 0 : (i16)b.n.m; if (v->n.m) v->n.e += d; nz(&h, v->n.m < 0 ? -5 : 5); h.e = -1; arith_('+', &v->n, &h); trn(&v->n); if (v->n.m) v->n.e -= d;
  } else { Num x = v->n, o; trn(&v->n); if (x.m < 0) { arith_('-', &x, &v->n); if (x.m) { nz(&o, 1); arith_('-', &v->n, &o); } } }
  { Num o; nz(&o, 1); arith_('*', &v->n, &o); }          /* (makes it an ordinary number again) */
}
static void prim(Val *v) {
  v->t = T_UN; ws(); if (er) return;
  if (*p == '(') { p++; if (++dep > 10) { er = E_SYN; return; } ex(v); dep--; ws(); if (!er) { if (*p == ')') p++; else er = E_SYN; } }
  else if (*p == '"') {
    Sb b; sb_init(&b); for (p++; *p && (*p != '"' || p[1] == '"'); p++) { if (*p == '"') p++; sb_c(&b, *p); } if (*p) p++; else er = E_SYN; v->t = T_STR; v->s = sb_done(&b);
  } else if (isdg(*p) || (*p == '.' && isdg(p[1]))) {
    char *t = xm(26); cc *s, *s1; u8 i = 0; for (s = p; i < 24 && (isdg(*s) || *s == '.' || (*s == ',' && dc && isdg(s[1]) && i)); s++) t[i++] = *s == ',' ? '.' : *s; t[i] = 0;
    s1 = t; ak_num(&s1, &v->n); v->t = T_NUM; if (*s1) er = E_SYN; p = s; xf(t);
  } else if (*p == '#') er = E_REF;
  else if (refp()) cellv(rr, rc, v);
  else {
    cc *n = fnm; u8 f, k;
    for (f = 0; *n; n += k + 1, f++) { u8 i; k = strlen(n); for (i = 0; i < k && up((u8)p[i]) == (u8)n[i]; i++) ; if (i == k && p[i] == '(') break; }
    if (!*n) { er = E_SYN; return; } if (f == 9) f = FN_AVG;
    p += k + 1; if (++dep > 10) { er = E_SYN; return; } func(f, v); dep--; ws(); if (!er) { if (*p == ')') p++; else er = E_SYN; }
  }
  ws(); if (*p == '%' && !er) { Val h; p++; h.t = T_NUM; nz(&h.n, 100); op2('/', v, &h); }
}
static void una(Val *v) {
  u8 ng = 0; Val b; ws(); while (*p == '-' || *p == '+') { if (*p++ == '-') ng ^= 1; ws(); }
  prim(v); ws(); if (*p == '^' && !er) { p++; b.t = T_UN; una(&b); if (!er) op2('^', v, &b); vf(&b); }
  if (ng && !er) { tonum(v); v->n.m = -v->n.m; }
}
static void bin(Val *v, u8 l) {         /* 0 + - &, 1 * / */
  Val b; char o;
  if (l) una(v); else bin(v, 1);
  for (;;) {
    ws(); o = *p; if (er || !(l ? o == '*' || o == '/' : o == '+' || o == '-' || o == '&')) return;
    p++; if (l) una(&b); else bin(&b, 1);
    if (!er) { if (o == '&') { u16 n; char *t; totxt(v); totxt(&b); n = strlen(v->s); if (n + strlen(b.s) > 60) er = E_VAL; else { t = xm(n + strlen(b.s) + 1); strcpy(t, v->s); strcpy(t + n, b.s); vf(v); v->t = T_STR; v->s = t; } } else op2(o, v, &b); }
    vf(&b);
  }
}
static void ex(Val *v) {
  Val b; char o, o2 = 0; i8 k;
  bin(v, 0); ws(); o = *p; if (er || (o != '<' && o != '>' && o != '=')) return;
  p++; if (*p == '=' || (o == '<' && *p == '>')) o2 = *p++;
  bin(&b, 0); if (er) { vf(&b); return; } k = cmp_(v, &b); vf(v); vf(&b);
  v->t = T_NUM; nz(&v->n, o == '=' ? !k : o2 == '>' ? k != 0 : o == '<' ? k < 0 || (o2 && !k) : k > 0 || (o2 && !k));
}
static u8 ev(u16 r, u8 c) {             /* one formula; 1: it has to wait for another one */
  Val v; char *f = sdup(q->t); u8 n;
  p = f + 1; er = sk = dep = 0; ex(&v); ws(); if (!er && *p) er = E_SYN; xf(f);
  if (er == E_WAIT) { vf(&v); return 1; }
  get(r, c); q->g = gen; q->fl &= ~(F_NUM | F_ERR); q->rn = 0;
  if (er) { q->fl |= F_ERR; nz(&q->v, er); } else if (v.t == T_STR) { n = strlen(v.s); if (n > 62) n = 62; if (n) { q->rn = n; memcpy(q->t + q->n + 1, v.s, n); q->t[q->n + 1 + n] = 0; } }
  else { tonum(&v); q->fl |= F_NUM; q->v = v.n; }
  vf(&v); put(r, c); return 0;
}
static u8 calc(void) {                  /* everything that is not of this generation; 1: a key came */
  u8 any, wait, back = 0; u16 i, k;
  do {
    any = wait = 0;
    for (i = 0; i < nf; i++) {
      Rc f; k = back ? nf - 1 - i : i; f = fm[k]; get(f.r, f.c); if (q->g == gen) continue;
#ifndef HOST
      con_brk(); if (keysw) return 1;
#endif
      if (ev(f.r, f.c)) wait = 1; else any = 1;
    }
    back ^= 1;
  } while (any && wait);
  if (wait) for (i = 0; i < nf; i++) { Rc f; f = fm[i]; get(f.r, f.c); if (q->g != gen) { q->g = gen; q->rn = 0; q->fl = (q->fl & ~F_NUM) | F_ERR; nz(&q->v, E_CIRC); put(f.r, f.c); } }
  dirty = 0; return 0;
}
static void redo(void) { if (++gen == 0) gen = 1; dirty = 1; }
/* the formula t with other references (heap): kind 0 moved by dr, dc; 1 rows from a on by dr; 2 columns from a on by dr; 3 the row a is now the row dr */
static char *adj(cc *t, u8 kind, i16 a, i16 dr, i8 dc_) {
  Sb b; cc *s; u8 str = 0; i16 r, c;
  sb_init(&b); s = p; p = t;
  while (*p) {
    if (*p == '"') str ^= 1;
    if (str || (p > t && (isid((u8)p[-1]) || p[-1] == '$')) || !refp()) { sb_c(&b, *p++); continue; }
    r = rr; c = rc;
    if (!kind) { if (!(abs_ & 2)) r += dr; if (!(abs_ & 1)) c += dc_; }
    else if (kind == 1) { if (dr < 0 && r == a) r = -1; else if (r >= a) r += dr; }
    else if (kind == 2) { if (dr < 0 && c == a) c = -1; else if (c >= a) c += (i8)dr; }
    else if (r == a) r = dr;
    if (r < 0 || c < 0 || r >= MR || c >= MC) { sb_s(&b, "#REF!"); continue; }
    if (abs_ & 1) sb_c(&b, '$'); if (c > 25) sb_c(&b, (char)('A' - 1 + c / 26)); sb_c(&b, (char)('A' + c % 26)); if (abs_ & 2) sb_c(&b, '$'); sb_n(&b, r + 1);
  }
  p = s; return sb_done(&b);
}
static void adjall(u8 kind, i16 a, i16 dr) {    /* every formula */
  u16 i; Rc f; char *t; u8 qu;
  for (i = nf; i--; ) { f = fm[i]; get(f.r, f.c); qu = q->fl & F_QUO; t = adj(q->t, kind, a, dr, 0); if (strcmp(t, q->t)) { u16 k; setc(f.r, f.c, t, qu); /* it is the last one now: back to its place */ k = nf - 1; if (k != i) { Rc x = fm[k]; fm[k] = fm[i]; fm[i] = x; } } xf(t); }
}
/* ---- the file */
static void wout(Str *o, Sh *x) {        /* x->vals: what is seen, not the formulas */
  u16 r; u8 c, m, i; char *t, *z; char nlb = '\n';
  if (x->bom) { sputc(o, (char)0xEF); sputc(o, (char)0xBB); sputc(o, (char)0xBF); }
  for (r = 0; r < rows; r++) {
    con_brk(); m = cols; if (x->ragged) while (m && !ref(r, m - 1)) m--;
    for (c = 0; c < m; c++) {
      if (c) sputc(o, sep);
      if (!get(r, c)) continue;
      t = x->vals ? show() : sdup(q->t); i = (q->fl & F_QUO && !(x->vals && q->fl & F_FORM)) || *t == ' ' || *t == '"'; for (z = t; *z && !i; z++) if (*z == sep || *z == '"' || *z == nlb || *z == '\r') i = 1;
      if (i) sputc(o, '"'); for (z = t; *z; z++) { if (*z == '"') sputc(o, '"'); sputc(o, *z); } if (i) sputc(o, '"');
      xf(t);
    }
    if (x->crlf) sputc(o, '\r'); sputc(o, nlb);
  }
}
static void begin(Sh *x) {
  banklk = 49; q = xm(sizeof(Rec)); rs = xm(8); memset(rs, 0, 8); ps = xm(16); wid = x->wid; memset(wid, 0, MC); fm = xm(FM * sizeof(Rc)); rb = xm(128); ac = xm(sizeof(Num)); np = 0; pu = 0; nf = rows = 0; cols = 0; gen = 1; full = sep = dc = 0; dirty = 1;
}
static void end_(void) { u8 i; for (i = 0; i < 8; i++) if (rs[i]) seg_put(rs[i]); for (i = 0; i < np; i++) seg_put(ps[i]); xf(q); xf(rs); xf(ps); xf(fm); xf(rb); xf(ac); banklk = 0; }
/* ---- what the screen asks for */
static void rowrd(u16 r) { if (rs[r >> 7]) far_rd(rs[r >> 7], (r & 127) << 7, rb, 128); else memset(rb, 0, 128); }
static u8 rowwr(u16 r) {
  if (!rs[r >> 7]) { q->n = q->rn = 0; q->fl = 0; q->t[0] = 0; q->n = 1; if (put(r, 0)) return 1; }
  far_wr(rs[r >> 7], (r & 127) << 7, rb, 128); return 0;
}
static u8 rowins(u16 a, i16 d) {        /* a row more or less at a */
  u16 r, i;
  if (d > 0) { if (rows >= MR || a >= rows) return a >= rows ? 0 : 1; for (r = rows; r > a; r--) { rowrd(r - 1); if (rowwr(r)) return 1; } rows++; memset(rb, 0, 128); rowwr(a); }
  else { if (a >= rows) return 0; for (r = a; r + 1 < rows; r++) { rowrd(r + 1); rowwr(r); } memset(rb, 0, 128); rowwr(rows - 1); rows--; }
  for (i = nf; i--; ) if (d < 0 && fm[i].r == a) fm[i] = fm[--nf]; else if (fm[i].r >= a) fm[i].r += d;
  adjall(1, a, d); return 0;
}
static u8 colins(u8 a, i8 d) {
  u16 r, i; char *z = rb + (a << 1); u8 k = (MC - 1 - a) << 1;
  if (d > 0 && cols >= MC) return 1; if (a >= cols) return 0;
  for (r = 0; r < rows; r++) { con_brk(); rowrd(r); if (d > 0) { memmove(z + 2, z, k); z[0] = z[1] = 0; } else { memmove(z, z + 2, k); rb[126] = rb[127] = 0; } rowwr(r); }
  if (d > 0) memmove(wid + a + 1, wid + a, MC - 1 - a); else { memmove(wid + a, wid + a + 1, MC - 1 - a); wid[MC - 1] = 9; } cols += d;
  for (i = nf; i--; ) if (d < 0 && fm[i].c == a) fm[i] = fm[--nf]; else if (fm[i].c >= a) fm[i].c += d;
  adjall(2, a, d); return 0;
}
static u8 key_(u16 r, u8 c, Val *v) { er = sk = 0; cellv(r, c, v); if (er) { v->t = T_STR; v->s = sdup("#"); er = 0; } return v->t == T_NUM ? 0 : v->t == T_STR ? 1 : 2; }
static u8 before(Val *a, u8 ka, Val *b, u8 kb, i16 dir) {      /* numbers, texts, nothing */
  Num x; i16 k; if (ka != kb) return ka < kb; if (ka == 2) return 0;
  if (!ka) { x = a->n; arith_('-', &x, &b->n); k = x.m < 0 ? -1 : x.m > 0; } else { cc *s = a->s, *t = b->s; while (*s && lo((u8)*s) == lo((u8)*t)) { s++; t++; } k = (i16)lo((u8)*s) - lo((u8)*t); }
  return dir < 0 ? k > 0 : k < 0;
}
static u8 sort(Sh *x) {                 /* the rows r0-r1 by the column c, b < 0: down */
  u16 n = x->r1 - x->r0 + 1, i, j, k, l, h, *ix = xm(n * 2), *iv; Val a, b; u8 ka, kb, qu; char *t; Rc f; char *sv;
  for (i = 0; i < n; i++) {
    con_brk(); ka = key_(x->r0 + i, x->c, &a); l = 0; h = i;
    while (l < h) { k = (l + h) >> 1; kb = key_(x->r0 + ix[k], x->c, &b); if (before(&a, ka, &b, kb, x->b)) h = k; else l = k + 1; vf(&b); }
    memmove(ix + l + 1, ix + l, (i - l) * 2); ix[l] = i; vf(&a);
  }
  iv = xm(n * 2); for (i = 0; i < n; i++) iv[ix[i]] = x->r0 + i;
  for (i = nf; i--; ) {                 /* a formula goes on with its own row */
    f = fm[i]; if (f.r < x->r0 || f.r > x->r1 || iv[f.r - x->r0] == f.r) continue;
    get(f.r, f.c); qu = q->fl & F_QUO; t = adj(q->t, 3, f.r, iv[f.r - x->r0], 0); setc(f.r, f.c, t, qu); xf(t); f = fm[i]; fm[i] = fm[nf - 1]; fm[nf - 1] = f;
  }
  sv = xm(128);
  for (i = 0; i < n; i++) if (ix[i] != i) {
    rowrd(x->r0 + i); memcpy(sv, rb, 128);
    for (j = i; ix[j] != i; j = k) { k = ix[j]; rowrd(x->r0 + k); rowwr(x->r0 + j); ix[j] = j; }
    memcpy(rb, sv, 128); rowwr(x->r0 + j); ix[j] = j;
  }
  for (i = 0; i < nf; i++) if (fm[i].r >= x->r0 && fm[i].r <= x->r1) fm[i].r = iv[fm[i].r - x->r0];
  xf(sv); xf(ix); xf(iv); return 0;
}
static void pcell(u16 r, u8 c, u16 r1, u8 c1) {
  char *t; u8 qu; if (r1 >= MR || c1 >= MC) return; con_brk(); if (!get(r, c)) { if (ref(r1, c1)) { t = sdup(""); setc(r1, c1, t, 0); xf(t); } return; }
  qu = q->fl & F_QUO; t = q->fl & F_FORM ? adj(q->t, 0, 0, r1 - r, c1 - c) : sdup(q->t); setc(r1, c1, t, qu); xf(t);
}
static void paste(Sh *x) {              /* r0-c1 to r2-c3, as often as it fits */
  u8 h = 0, back = x->r2 > x->r0 || (x->r2 == x->r0 && x->c2 > x->c0), cn = x->c3 - x->c2 + 1, cs = x->c1 - x->c0 + 1, j, c; u16 rn = x->r3 - x->r2 + 1, r_ = x->r1 - x->r0 + 1, i, r; (void)h;
  for (i = 0; i < rn; i++) { r = back ? rn - 1 - i : i; for (j = 0; j < cn; j++) { c = back ? cn - 1 - j : j; pcell(x->r0 + r % r_, x->c0 + c % cs, x->r2 + r, x->c2 + c); } }
}
static u8 has(cc *a, cc *b) {           /* is b (small letters) in a? */
  cc *s, *t; for (; *a; a++) { for (s = a, t = b; *t && lo((u8)*s) == (u8)*t; s++, t++) ; if (!*t) return 1; } return 0;
}
static u8 find_(Sh *x) {                /* from the cell after r, c, round and round; 1: none */
  u32 n = (u32)rows * cols; u16 r = x->r; u8 c = x->c; char *t; u8 k;
  for (t = x->t; *t; t++) *t = lo((u8)*t);
  while (n--) {
    if (++c >= cols) { c = 0; if (++r >= rows) r = 0; con_brk(); if (intr) { intr = 0; return 1; } }
    if (!get(r, c)) continue; t = show(); k = has(t, x->t) || has(q->t, x->t); xf(t); if (k) { x->r = r; x->c = c; return 0; }
  }
  return 1;
}
u8 BANKED(sh_op)(u8 k, Sh *x) {
  u8 r = 0, i; u16 n; char *t;
  banklk = 49;
  switch (k) {
  case SO_OPEN: begin(x); sep = x->sep; break;
  case SO_GET: x->has = get(x->r, x->c); x->fl = q->fl; strcpy(x->t, q->t); if (q->fl & F_FORM && q->g != gen) { strcpy(x->s, "..."); break; } t = show(); n = strlen(t); if (n > 64) n = 64; memcpy(x->s, t, n); x->s[n] = 0; xf(t); break;
  case SO_PUT: sep = x->sep; if (x->t[0] || x->fl) setc(x->r, x->c, x->t, x->fl); if (x->cols > cols) cols = x->cols; if (x->rows > rows) rows = x->rows; return full;
  case SO_SET: setc(x->r, x->c, x->t, x->fl & F_QUO); redo(); r = full; break;
  case SO_CALC: r = dirty ? calc() : 2; break;
  case SO_OUT: wout(x->o, x); break;
  case SO_ROW: r = rowins(x->a, x->b); redo(); break;
  case SO_COL: r = colins((u8)x->a, (i8)x->b); redo(); break;
  case SO_SORT: while (dirty && calc()) con_key(); r = sort(x); redo(); break;
  case SO_PASTE: paste(x); redo(); r = full; break;
  case SO_CLR: for (n = x->r0; n <= x->r1; n++) for (i = x->c0; i <= x->c1; i++) if (ref(n, i)) { t = sdup(""); setc(n, i, t, 0); xf(t); } redo(); break;
  case SO_FIND: r = find_(x); break;
  case SO_SEP: sep = x->sep; break;
  case SO_END: end_(); return 0;
  }
  x->rows = rows; x->cols = cols; x->full = full; return r;
}
#ifdef HOST
char *getenv(const char *); int sscanf(const char *, const char *, ...);
static void hops(char *o, Sh *x) {      /* for the tests: R3+ C2- S1+0,5 (column, direction, rows) P0,0,1,1>2,2,3,3 */
  int a, b, c, d, e, f, g, h; char k;
  for (; *o; o++) {
    if (sscanf(o, "R%d%c", &a, &k) == 2) { x->a = a; x->b = k == '+' ? 1 : -1; sh_op(SO_ROW, x); }
    else if (sscanf(o, "C%d%c", &a, &k) == 2) { x->a = a; x->b = k == '+' ? 1 : -1; sh_op(SO_COL, x); }
    else if (sscanf(o, "S%d%c%d,%d", &a, &k, &b, &c) == 4) { x->c = a; x->b = k == '+' ? 1 : -1; x->r0 = b; x->r1 = c; sh_op(SO_SORT, x); }
    else if (sscanf(o, "P%d,%d,%d,%d>%d,%d,%d,%d", &a, &b, &c, &d, &e, &f, &g, &h) == 8) { x->r0 = a; x->c0 = b; x->r1 = c; x->c1 = d; x->r2 = e; x->c2 = f; x->r3 = g; x->c3 = h; sh_op(SO_PASTE, x); }
    while (*o && *o != ' ') o++; if (!*o) break;
  }
  calc();
}
#endif
i16 BANKED(c_sheet)(i16 n, char **v) {  /* sheet [-v] [-s separator] [file] */
  i16 i; u8 vals = 0, st = 0, sp = 0; char *nm = 0; Str *s; Sh *x;
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) {
    if (v[i][1] == 'v') vals = 1; else if (v[i][1] == 's' && (v[i][2] || i + 1 < n)) { sp = v[i][2] ? v[i][2] : v[++i][0]; if (sp == 't' || sp == '\\') sp = '\t'; } else { errs("sheet", v[i], "usage: sheet [-v] [-s separator] [file]"); return 2; }
  }
  if (i < n) nm = v[i];
  if (vals || !tty(1)) {
    s = nm && !eq(nm, "-") ? str_open(nm, 0) : fd[0]; if (!s) { errfs("sheet", nm); return 1; }
    x = xm(sizeof(Sh)); memset(x, 0, sizeof(Sh)); x->sep = sp; x->vals = vals; begin(x); sh_load(s, x); if (s != fd[0]) str_close(s); redo(); calc();
#ifdef HOST
    if (getenv("SHOPS")) hops(getenv("SHOPS"), x);
#endif
    wout(fd[1], x); st = x->cut; end_(); xf(x); if (st) errs("sheet", nm ? nm : "-", "too big for the memory: a part is missing"); return st;
  }
#ifndef HOST
  if (nm && newdir(nm, 0)) return 1;
  return sh_ui(nm, sp);
#else
  return 0;
#endif
}
