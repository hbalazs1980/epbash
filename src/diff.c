/* diff: the usual and the unified format, whole directories (Myers' algorithm, as GNU diff has it) */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
static u16 lfs(cc *p, u16 n) { u16 i; for (i = 0; i < n; i++) if (p[i] == '\n') break; return i; }
#else
u16 lfscan(cc *p, u16 n);
#define lfs lfscan
#endif
/* a file: a hash of 24 bits for every line; the lines are read again when they are printed */
typedef struct { Str *s; cc *nm; u16 n; u16 *h; u8 *g; u8 *chm, *ch; u16 at; u8 nolf; } Fl;    /* ch: 1 = the line is changed (ch[-1] and ch[n] are 0) */
static Fl *fa, *fb;
static i16 *fd_, *bd_; static u16 vmax;
static u8 dq, du, dr, dN, di, dw, dbl, dcr; static u16 dcx;
static void again(Str *s) {
  s->eof = 0; s->pos = 0;
  if (s->type == S_FILE) { fs_seek(s->h, 0); s->len = 0; }
  else if (s->type == S_MEM && (s->nseg || s->spill >= 0)) { s->rp = 0; s->len = 0; }
}
static Str *inp(cc *f) {
  Str *s, *m;
  if (!eq(f, "-")) return str_open(f, 0);
  m = str_mem(); s = fd[0]; if (s) str_copy(s, m); str_rewind(m);
  return m;
}
static u8 rdall(Fl *f) {                /* counts and hashes the lines */
  u16 n = 0, m, k, h, i; u8 g, c, e = 0, sp; char *p; Str *s = f->s;
  while ((m = sfill(s)) != 0) {
    p = s->buf + s->pos; s->pos += m; e = p[m - 1] != '\n';
    while (m) { k = lfs(p, m); if (k == m) break; n++; k++; p += k; m -= k; }
  }
  f->nolf = e; n += e; f->n = n; f->at = 0;
  if (n > 8000 || heap_free() < n * 4 + 900) { errs("diff", f->nm, "too many lines for the memory"); sh_abort(1); }
  f->h = xm(n * 2 + 2); f->g = xm(n + 1); f->chm = xm(n + 2); f->ch = f->chm + 1; memset(f->chm, 0, n + 2);
  again(s); i = 0; h = 0; g = 1; sp = 0;
  while ((m = sfill(s)) != 0) for (p = s->buf + s->pos, s->pos += m; m; m--) {
    c = *p++;
    if (c == '\n') { f->h[i] = h; f->g[i++] = g; h = 0; g = 1; sp = 0; continue; }
    if (dw | dbl) { if (isws(c) || c == '\r') { sp = 1; continue; } if (sp && dbl) { h = (h << 5) - h + 32; g += 32; } sp = 0; }
    if (c == '\r' && dcr) continue;
    if (di) c = lo(c);
    h = (h << 5) - h + c; g = (u8)(g << 1 | g >> 7) ^ c;
  }
  if (e) { f->h[i] = h; f->g[i] = dw | dbl ? g : ~g; }
  again(s);
  return 0;
}
static void rdone(Fl *f) { xf(f->h); xf(f->g); xf(f->chm); str_close(f->s); f->s = 0; f->h = 0; f->g = 0; f->chm = 0; }
#define SAME(x, y) (fa->h[x] == fb->h[y] && fa->g[x] == fb->g[y])
/* the middle of a shortest way from (x0, y0) to (x1, y1) */
static u16 mx, my;
static void middle(u16 x0, u16 x1, u16 y0, u16 y1) {
  i16 *f, *b; i16 dmin = (i16)(x0 - y1), dmax = (i16)(x1 - y0), fm = (i16)(x0 - y0), bm = (i16)(x1 - y1), fmin = fm, fmax = fm, bmin = bm, bmax = bm, d, t, u; u8 odd = (u8)(fm - bm) & 1; i16 x, y, a0 = x0, a1 = x1, b0 = y0, b1 = y1;       /* (signed: a diagonal can begin before the first line) */
  f = fd_ - (dmin - 1); b = bd_ - (dmin - 1);
  f[fm] = (i16)x0; b[bm] = (i16)x1;
  for (;;) {
    chkint();
    if (fmin > dmin) f[--fmin - 1] = -1; else ++fmin;
    if (fmax < dmax) f[++fmax + 1] = -1; else --fmax;
    for (d = fmax; d >= fmin; d -= 2) {
      t = f[d - 1]; u = f[d + 1]; x = t < u ? u : t + 1; y = x - d;
      while (x < a1 && y < b1 && SAME(x, y)) x++, y++;
      f[d] = x;
      if (odd && bmin <= d && d <= bmax && b[d] <= x) { mx = x; my = y; return; }
    }
    if (bmin > dmin) b[--bmin - 1] = 32767; else ++bmin;
    if (bmax < dmax) b[++bmax + 1] = 32767; else --bmax;
    for (d = bmax; d >= bmin; d -= 2) {
      t = b[d - 1]; u = b[d + 1]; x = t < u ? t : u - 1; y = x - d;
      while (a0 < x && b0 < y && SAME(x - 1, y - 1)) x--, y--;
      b[d] = x;
      if (!odd && fmin <= d && d <= fmax && x <= f[d]) { mx = x; my = y; return; }
    }
  }
}
static void comp(u16 x0, u16 x1, u16 y0, u16 y1) {
  u16 a, b;
  for (;;) {
    while (x0 < x1 && y0 < y1 && SAME(x0, y0)) x0++, y0++;
    while (x0 < x1 && y0 < y1 && SAME(x1 - 1, y1 - 1)) x1--, y1--;
    if (x0 == x1) { while (y0 < y1) fb->ch[y0++] = 1; return; }
    if (y0 == y1) { while (x0 < x1) fa->ch[x0++] = 1; return; }
    if (x1 - x0 + (y1 - y0) > vmax) {   /* little memory: piece by piece, not the shortest result */
      a = vmax / 2; b = x1 - x0 > a ? a : x1 - x0; a = y1 - y0 > a ? a : y1 - y0; mx = x0 + b; my = y0 + a;
    } else middle(x0, x1, y0, y1);
    a = mx; b = my;
    comp(x0, a, y0, b); x0 = a; y0 = b;
  }
}
/* moves the groups of changed lines to where they join others, or as far down as possible */
static void shift(Fl *f, Fl *g) {
  u8 *c = f->ch, *o = g->ch; u16 i = 0, j = 0, e = f->n, s, r, k;
#define EQ(x, y) (f->h[x] == f->h[y] && f->g[x] == f->g[y])
  for (;;) {
    while (i < e && !c[i]) { while (o[j++]) ; i++; }
    if (i == e) break;
    s = i; while (c[++i]) ;
    while (o[j]) j++;
    do {
      r = i - s;
      while (s && EQ(s - 1, i - 1)) { c[--s] = 1; c[--i] = 0; while (c[(i16)s - 1]) s--; while (o[(i16)--j]) ; }
      k = o[(i16)j - 1] ? i : e;
      while (i != e && EQ(s, i)) { c[s++] = 0; c[i++] = 1; while (c[i]) i++; while (o[++j]) k = i; }
    } while (r != i - s);
    while (k < i) { c[--s] = 1; c[--i] = 0; while (o[(i16)--j]) ; }
  }
}
/* ---- output ------------------------------------------------------- */
static void lines(Fl *f, u16 a, u16 b, char m) {        /* the lines a ... b - 1, with m before them (0: nothing is printed) */
  Str *s = f->s; u16 n, k; u8 start; char *p;
  while (f->at < b) {
    if (m && f->at >= a) { if (tty(1)) { outs(m == '-' || m == '<' ? "\033[31m" : m == '+' || m == '>' ? "\033[32m" : ""); } outc(m); if (!du) outc(' '); }
    for (start = 0; !start && (n = sfill(s)) != 0; s->pos += k) {
      p = s->buf + s->pos; k = lfs(p, n); if (k < n) { k++; start = 1; }
      if (m && f->at >= a) sputn(fd[1], p, k);
    }
    if (m && f->at >= a) { if (!start) outs("\n\\ No newline at end of file\n"); if (tty(1) && m != ' ') outs("\033[0m"); }
    f->at++;
  }
}
static void rng(u16 a, u16 b) {         /* lines a ... b - 1 */
  if (du) { outn(b == a ? a : a + 1); if (b - a != 1) { outc(','); outn(b - a); } }
  else { outn(b == a ? a : a + 1); if (b > a + 1) { outc(','); outn(b); } }
}
static void name(char m, Fl *f, cc *nm) {
  u8 i; Ent *e; char *t, *u; Sb b;
  for (i = 0; i < 3; i++) outc(m);
  outc(' '); outs(nm); outc('\t');
  e = xm(sizeof(Ent)); sb_init(&b); t = sdup("%Y-%m-%d %H:%M:%S");
  if (f->s->type != S_FILE || fs_stat(nm, e)) date_text(t, &b, 0, 0xFFFF); else date_text(t, &b, e->time, e->date);
  xf(e); xf(t); u = sb_done(&b); outln(u); xf(u);
}
static void show(void) {
  u16 i = 0, j = 0, x, y, x2, y2, k, m; u8 *a = fa->ch, *b = fb->ch, first = 1;
  for (;;) {
    while (i < fa->n && !a[i] && !b[j]) i++, j++;
    if (i >= fa->n && j >= fb->n) break;
    x = i; y = j;
    if (!du) {
      while (a[i]) i++;
      while (b[j]) j++;
      rng(x, i); outc(x == i ? 'a' : y == j ? 'd' : 'c'); rng(y, j); nl();
      lines(fa, x, i, '<'); if (x < i && y < j) outln("---"); lines(fb, y, j, '>');
      continue;
    }
    if (first) { name('-', fa, fa->nm); name('+', fb, fb->nm); first = 0; }
    for (;;) {                          /* the end of the hunk: groups at most 2 * dcx lines apart belong together */
      while (a[i]) i++;
      while (b[j]) j++;
      for (k = 0; i + k < fa->n && !a[i + k] && !b[j + k]; k++) if (k > 2 * dcx) break;
      if (k > 2 * dcx || (i + k >= fa->n && !b[j + k])) break;
      i += k; j += k;
    }
    k = x < dcx ? x : dcx; x -= k; y -= k; m = fa->n - i; if (m > dcx) m = dcx; x2 = i + m; y2 = j + m;
    if (tty(1)) outs("\033[36m");
    outs("@@ -"); rng(x, x2); outs(" +"); rng(y, y2); outs(" @@"); if (tty(1)) outs("\033[0m"); nl();
    while (x < x2 || y < y2) {
      for (k = x; k < x2 && !a[k] && !b[y + k - x]; k++) ;
      lines(fa, x, k, ' '); y += k - x; lines(fb, 0, y, 0); x = k;
      for (k = x; a[k]; k++) ;
      lines(fa, x, k, '-'); x = k;
      for (k = y; b[k]; k++) ;
      lines(fb, y, k, '+'); y = k;
    }
    i = x2; j = y2;
  }
}
/* ---- files and directories ---------------------------------------- */
static char *opts;                      /* for the line "diff -r a b" */
static u8 same(Str *a, Str *b, u8 *bin) {       /* 1: every byte is the same; the streams go back to the beginning */
  u16 n, m; u8 r = 1, f = 1;
  *bin = 0;
  for (;;) {
    n = sfill(a); m = sfill(b);
    if (f) { if ((n && memchr(a->buf + a->pos, 0, n)) || (m && memchr(b->buf + b->pos, 0, m))) *bin = 1; f = 0; }
    if (m < n) n = m;
    if (!n) { if (sfill(a) || sfill(b)) r = 0; break; }
    if (memcmp(a->buf + a->pos, b->buf + b->pos, n)) { r = 0; break; }
    a->pos += n; b->pos += n;
  }
  again(a); again(b);
  return r;
}
static void work(void) {                /* finds the differences of fa and fb */
  u16 k;
  rdall(fa); rdall(fb);
  k = heap_free(); k = k < 1700 ? 50 : (k - 1500) / 4; if (k > heap_big() / 4) k = heap_big() / 4; vmax = fa->n + fb->n + 3; if (vmax > k) vmax = k;
#ifdef VMX
  vmax = VMX;
#endif
  fd_ = xm(vmax * 2 + 2); bd_ = xm(vmax * 2 + 2); vmax -= 3;
  comp(0, fa->n, 0, fb->n); shift(fa, fb); shift(fb, fa);
  xf(bd_); xf(fd_);
}
/* for mcdiff: the list of the differences, sorted; cr: a CR doesn't count. 0 = done, 1 / 2 = a / b can't be opened, 3 = binary */
u8 BANKED(df_make)(cc *a, cc *b, u8 cr, Dh **o, u16 *no) {
  Fl *f = xm(2 * sizeof(Fl)); u8 bin, r = 0; u16 i, j, n; Dh *h; u8 *p, *q;
  memset(f, 0, 2 * sizeof(Fl)); fa = f; fb = f + 1; fa->nm = a; fb->nm = b; di = dw = dbl = 0; dcr = cr; *o = 0; *no = 0;
  fa->s = str_open(a, 0); if (!fa->s) { xf(f); return 1; }
  fb->s = str_open(b, 0); if (!fb->s) { str_close(fa->s); xf(f); return 2; }
  if (!same(fa->s, fb->s, &bin)) {
    if (bin) r = 3;
    else {
      work(); p = fa->ch; q = fb->ch;
      for (h = 0; ; h = *o = xm((n + 1) * sizeof(Dh))) {     /* (first they are counted) */
        for (i = j = n = 0; ; n++) {
          while (i < fa->n && !p[i] && !q[j]) i++, j++;
          if (i >= fa->n && j >= fb->n) break;
          if (h) { h[n].x = i; h[n].y = j; h[n].st = 0; }
          while (p[i]) i++;
          while (q[j]) j++;
          if (h) { h[n].nx = i - h[n].x; h[n].ny = j - h[n].y; }
        }
        if (h) break;
      }
      *no = n;
    }
  }
  rdone(fa); rdone(fb); xf(f); return r;
}
static i16 files(cc *a, cc *b, u8 rec, u8 miss) {       /* miss: 1 / 2 = a / b does not exist, it counts as empty */
  Fl *f; u8 bin, r; i16 st = 0;
  f = xm(2 * sizeof(Fl)); memset(f, 0, 2 * sizeof(Fl)); fa = f; fb = f + 1;
  fa->nm = a; fb->nm = b;
  fa->s = miss == 1 ? str_mem() : inp(a); if (!fa->s) { errfs("diff", a); xf(f); return 2; }
  if (miss == 1) str_rewind(fa->s);
  fb->s = miss == 2 ? str_mem() : inp(b); if (!fb->s) { errfs("diff", b); str_close(fa->s); xf(f); return 2; }
  if (miss == 2) str_rewind(fb->s);
  r = same(fa->s, fb->s, &bin);
  if (r) goto out;
  if ((dq && !(di | dw | dbl)) || bin) { st = 1; outs(bin && !dq ? "Binary files " : "Files "); outs(a); outs(" and "); outs(b); outln(" differ"); goto out; }
  work();
  if (memchr(fa->ch, 1, fa->n) || memchr(fb->ch, 1, fb->n)) {
    st = 1;
    if (dq) { outs("Files "); outs(a); outs(" and "); outs(b); outln(" differ"); }
    else { if (rec) { outs("diff"); outs(opts); outc(' '); outs(a); outc(' '); outln(b); } show(); }
  }
out:
  rdone(fa); rdone(fb); xf(f);
  return st;
}
static u8 isdir(cc *p, u8 *no) { Ent *e = xm(sizeof(Ent)); u8 r = 0; *no = 0; if (!eq(p, "-")) { if (fs_stat(p, e)) *no = 1; else r = (e->attr & A_DIR) != 0; } xf(e); return r; }
static u8 list(cc *p, Vec *l) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u8 r = fs_opendir(d, p);
  vec_init(l); if (r) { if (dN) r = 0; else errfs("diff", p); } else while (fs_readdir(d, e)) vec_add(l, sdup(e->name));
  xf(d); xf(e); vec_sort(l, 0);
  return r;
}
static i16 dirs(cc *a, cc *b) {
  Vec x, y; u16 i = 0, j = 0; i16 r, st = 0, k; char *p, *q, *m; u8 da, db_, no;
  if (list(a, &x) | list(b, &y)) st = 2;
  while (i < x.n || j < y.n) {
    chkint();
    r = i >= x.n ? 1 : j >= y.n ? -1 : strcmp(x.v[i], y.v[j]);
    m = r <= 0 ? x.v[i] : y.v[j]; p = joinpath(a, m); q = joinpath(b, m); k = 0;
    da = r <= 0 && isdir(p, &no); db_ = r >= 0 && isdir(q, &no);
    if (dN && dr && (da || db_) && (da == db_ || r)) k = dirs(p, q);
    else if (r && (!dN || da || db_)) { outs("Only in "); outs(r < 0 ? a : b); outs(": "); outln(m); k = 1; }
    else if (r) k = files(p, q, 1, r < 0 ? 2 : 1);
    else if (da && db_) { if (dr) k = dirs(p, q); else { outs("Common subdirectories: "); outs(p); outs(" and "); outln(q); } }
    else if (da || db_) { outs("File "); outs(p); outs(da ? " is a directory while file " : " is a regular file while file "); outs(q); outln(db_ ? " is a directory" : " is a regular file"); k = 1; }
    else k = files(p, q, 1, 0);
    if (k > st) st = k;
    xf(p); xf(q);
    if (r <= 0) i++;
    if (r >= 0) j++;
  }
  vec_free(&x); vec_free(&y);
  return st;
}
B(c_diff) {
  i16 i = 1, st; char *p, *t; u8 a, b, na, nb; Sb o;
  dq = du = dr = dN = di = dw = dbl = dcr = 0; dcx = 3; sb_init(&o);
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    sb_c(&o, ' '); sb_s(&o, v[i]);
    for (p = v[i] + 1; *p; p++) switch (*p) {
      case 'q': dq = 1; break;
      case 'u': du = 1; break;
      case 'r': dr = 1; break;
      case 'N': dN = 1; break;
      case 'i': di = 1; break;
      case 'w': dw = 1; break;
      case 'b': dbl = 1; break;
      case 'a': break;
      case 'U': du = 1; if (p[1]) p++; else if (i + 1 < n) { p = v[++i]; sb_c(&o, ' '); sb_s(&o, p); } else goto use; dcx = (u16)atol_(p); while (isdg(p[1])) p++; break;
      default: goto use;
    }
  }
  if (n - i != 2) goto use;
  opts = sb_done(&o);
  a = isdir(v[i], &na); b = isdir(v[i + 1], &nb);
  if (na || nb) {
    if (dN && na != nb) st = files(v[i], v[i + 1], 0, na ? 1 : 2);
    else { if (na) { isdir(v[i], &a); errfs("diff", v[i]); } if (nb) { isdir(v[i + 1], &a); errfs("diff", v[i + 1]); } st = 2; }
  } else if (a && b) st = dirs(v[i], v[i + 1]);
  else if (a) { t = joinpath(v[i], basen(v[i + 1])); st = files(t, v[i + 1], 0, 0); xf(t); }
  else if (b) { t = joinpath(v[i + 1], basen(v[i])); st = files(v[i], t, 0, 0); xf(t); }
  else st = files(v[i], v[i + 1], 0, 0);
  xf(opts);
  return st;
use:
  p = sb_done(&o); xf(p);
  errs("usage", v[0], "[-uqrNbwi] [-U lines] file1 file2   (or two directories)"); return 2;
}
