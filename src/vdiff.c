/* mcdiff: two texts beside each other, the differences in colours; a block can be taken over from either side */
#include "sh.h"
#ifdef HOST
char *getenv(const char *);
static char ob[120];
#define scr_put(p, n)
static u16 lfs(cc *p, u16 n) { u16 i; for (i = 0; i < n; i++) if (p[i] == '\n') break; return i; }
#define utfin(s)
static u8 ed_on; u8 keysw;
#else
#include "mc.h"
#define ob mc_ob
u16 plain(cc *p, u16 max);
#define lfs lfscan
#endif
#define VH 22                           /* rows of text */
#define HW 39                           /* the width of a side */
#define RAW 420
typedef struct { cc *nm; i16 h; u32 size, bo, lo; u32 *ix; u16 n, ll; u8 crlf; char b[512]; } Vf;     /* ix: where each 16th line begins; ll, lo: a line and its place; bo: the block in b */
typedef struct { u8 lg; Vf f[2]; Dh *d; u16 nd, rows, top, cur, sh, sc; u8 hs, mod; char cell[80]; u8 ink[80]; char raw[2][RAW]; u8 rl[2]; char msg[70]; } Vd;       /* sh, sc: the first row and the current difference of the picture on the screen, sh FFFFh: draw it all */
static Vd *w;
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

/* ---- the files ---------------------------------------------------- */
static u16 blk(Vf *f, u32 o) {          /* the block with the offset o; how many bytes are there from it */
  u32 b = o & ~511ul;
  if (o >= f->size) return 0;
  if (b != f->bo) { fs_seek((u8)f->h, b); fs_read((u8)f->h, f->b, 512); f->bo = b; }
  return f->size - b > 512 ? 512 - ((u16)o & 511) : (u16)(f->size - o);
}
static u8 opn(Vf *f) {                  /* 1: it can't be opened */
  Ent *e = xm(sizeof(Ent)); u8 r = fs_stat(f->nm, e); f->size = e->size; xf(e);
  f->bo = 1; f->ix = 0; f->h = r ? -1 : fs_open(f->nm, 0);
  return f->h < 0;
}
static u32 nxln(Vf *f, u32 o) {         /* the line behind the one at o */
  u16 m, k;
  while ((m = blk(f, o)) != 0) { k = lfs(f->b + ((u16)o & 511), m); if (k < m) return o + k + 1; o += m; }
  return f->size;
}
static void index_(Vf *f) {
  u32 o = 0; u16 n = 0, cap = 64; u32 *t;
  f->ix = xm(cap * 4);
  while (o < f->size) {
    if (!(n & 15)) {
      if (n >> 4 == cap) { t = xm(cap * 8); memcpy(t, f->ix, cap * 4); xf(f->ix); f->ix = t; cap *= 2; }
      f->ix[n >> 4] = o; con_brk();
    }
    o = nxln(f, o); n++;
  }
  f->n = n; f->ll = 0; f->lo = 0;
}
static u8 crlf(Vf *f) { u32 o = nxln(f, 0); if (o < 2) return 0; blk(f, o - 2); return f->b[(u16)(o - 2) & 511] == '\r'; }
static u32 ofs(Vf *f, u16 l) {          /* where the line l begins */
  u16 k; u32 o;
  if (l >= f->n) return f->size;
  if (l >= f->ll && l - f->ll < 16) { k = l - f->ll; o = f->lo; } else { k = l & 15; o = f->ix[l >> 4]; }
  while (k--) o = nxln(f, o);
  f->ll = l; f->lo = o; return o;
}
/* ---- the screen --------------------------------------------------- */
static void getl(u8 s, u16 l) {         /* a line of the side s as one-byte characters */
  Vf *f = w->f + s; char *q = w->raw[s]; u32 o = ofs(f, l); u16 m, k, n = 0;
  while (n < RAW - 1 && (m = blk(f, o)) != 0) {
    if (m > RAW - 1 - n) m = RAW - 1 - n;
    k = lfs(f->b + ((u16)o & 511), m); memcpy(q + n, f->b + ((u16)o & 511), k); n += k; if (k < m) break;
    o += m;
  }
  if (n && q[n - 1] == '\r') n--;
  q[n] = 0; if (strlen(q) < n) for (k = 0; k < n; k++) if (!q[k]) q[k] = 1;
  utfin(q);
}
static void put(u8 s, u8 side, u8 in, u16 lo_, u16 hi) {        /* the line in raw[s] on a side, its characters lo_ ... hi - 1 stand out */
  char *q = w->raw[s], c; u16 i, x = 0, e = (u16)w->hs + HW; u8 n, k = side ? 41 : 0, y;
  memset(w->ink + k, in, HW); k -= w->hs;
  for (i = 0; q[i] && x < e; i++) {
#ifndef HOST
    if ((lo_ >= hi || i >= hi || i < lo_) && x >= w->hs && (n = (u8)plain(q + i, i < lo_ && lo_ - i < e - x ? lo_ - i : e - x)) > 3) { y = k + (u8)x; memcpy(w->cell + y, q + i, n); x += n; i += n - 1; continue; }
#endif
    c = q[i]; n = 1; if (c == '\t') { n = 8 - ((u8)x & 7); c = ' '; } else if ((u8)c < 32) c = '.'; else if ((u8)c > 0x91 || c == 127) c = '?';
    for (; n && x < e; n--, x++) if (x >= w->hs) { y = k + (u8)x; w->cell[y] = c; if (i >= lo_ && i < hi) w->ink[y] = 7; }
  }
}
static void show1(u16 r, u8 y) {        /* the row r of the comparison in the line y of the screen */
  u16 a = 0, b = w->nd, m, d, p, s, x, z; Dh *h; char *u, *v; u8 i, j, k, n;
  memset(w->cell, ' ', 80); memset(w->ink, 1, 80); w->cell[39] = '|';
  if (r < w->rows) {
    while (a < b) { m = (a + b) >> 1; if (w->d[m].r <= r) a = m + 1; else b = m; }     /* a - 1: the last difference which begins at r or before it */
    h = a ? w->d + a - 1 : 0; d = h ? r - h->r : 0; m = h ? h->nx > h->ny ? h->nx : h->ny : 0;
    if (h && d < m) {
      i = h->st; w->ink[39] = w->ink[40] = a - 1 == w->cur ? 7 : 5;
      w->cell[39] = i == 1 ? '<' : i == 2 ? '-' : '|'; w->cell[40] = i == 1 ? '-' : i == 2 ? '>' : '|';
      if (d < h->nx) getl(0, h->x + d);
      if (d < h->ny) getl(1, h->y + d);
      if (i == 1) { if (d < h->ny) { put(1, 0, 5, 0, 0); put(1, 1, 5, 0, 0); } }
      else if (i == 2) { if (d < h->nx) { put(0, 0, 5, 0, 0); put(0, 1, 5, 0, 0); } }
      else {
        p = 0; x = z = 0;
        if (d < h->nx && d < h->ny) {   /* what is different in the two lines */
          u = w->raw[0]; v = w->raw[1]; x = strlen(u); z = strlen(v);
          while (p < x && p < z && u[p] == v[p]) p++;
          for (s = 0; s < x - p && s < z - p && u[x - 1 - s] == v[z - 1 - s]; s++) ;
          x -= s; z -= s; if (p + s < 3) x = z = 0;
        }
        if (d < h->nx) put(0, 0, 3, p, x);
        if (d < h->ny) put(1, 1, 3, p, z);
      }
    } else {
      p = h ? h->x + h->nx + d - m : r;
      getl(0, p); put(0, 0, 1, 0, 0); if (w->lg && !w->hs) { hline(w->cell, w->ink, HW, w->lg, 0); for (i = 0; i < HW; i++) if (w->ink[i] == 5) w->ink[i] = 1; memcpy(w->ink + 41, w->ink, HW); } memcpy(w->cell + 41, w->cell, HW);    /* (the same text) */
    }
  }
  at(y, 0);
  u = w->cell; v = (char *)w->ink;
  for (i = 0; i < 80; i = j) {          /* pieces with the same colour */
    k = v[i]; for (j = i + 1; j < 80 && v[j] == k; j++) ;
    n = j - i; ik(k); if (on + n > 118) of(); memcpy(ob + on, u + i, n); on += n;
  }
}
static void nam(u8 s) {
  cc *t = w->f[s].nm; u8 n = strlen(t), i;
  if (n > 35) { t += n - 35; n = 35; }
  oc(w->mod & (1 << s) ? '*' : ' '); os(t); for (i = n; i < 38; i++) oc(' ');
}
static void bar(void) {
  char t[12]; u8 i;
  at(0, 0); ik(7); nam(0); os("  "); nam(1);
  at(23, 0);
  if (w->msg[0]) { ik(7); oc(' '); os(w->msg); w->msg[0] = 0; }
  else {
    ik(5); oc(' '); ltoa10(w->nd ? w->cur + 1 : 0, t); os(t); oc('/'); ltoa10(w->nd, t); os(t); oc(' ');
    ik(1); os(" n p difference  > F5 take right  < F6 take left  u undo  F2 save  ESC");
  }
  ik(1); oc(25); of(); (void)i;
}
static void drawh(u16 k) {              /* only the difference k, when it is on the screen */
  Dh *h = w->d + k; u16 r = h->r, e = r + (h->nx > h->ny ? h->nx : h->ny);
  for (; r < e; r++) if (r >= w->top && r < w->top + VH) show1(r, (u8)(r - w->top) + 1);
}
static void draw(void) {
  u8 y, up = w->top > w->sh;
#ifndef HOST
  if (w->sh != 0xFFFF && (w->top == w->sh + 1 || w->top + 1 == w->sh)) {        /* one line further: the picture moves */
    of();
    if (!scr_roll(1, VH, up)) { w->sh = w->top; if (w->sc != w->cur) { drawh(w->sc); drawh(w->cur); } y = up ? VH - 1 : 0; show1(w->top + y, y + 1); return; }
  }
#endif
  w->sh = 0xFFFF; for (y = 0; y < VH; y++) { con_brk(); if (keysw && y) return; show1(w->top + y, y + 1); } w->sh = w->top; (void)up;
}
static void maxtop(void) { u16 m = w->rows > VH ? w->rows - VH : 0; if (w->top > m) w->top = m; }
static u8 go(u16 k) {                   /* to the difference k. 1: the screen is right already */
  u16 o = w->cur, t = w->top;
  w->cur = k; if (!w->nd) return 0;
  if (w->rows <= VH || (w->d[k].r >= t && w->d[k].r + 4 < t + VH)) { if (!w->cell[0]) return 0; if (o != k) drawh(o); drawh(k); return 1; }
  { w->top = w->d[k].r; w->top -= w->top < 4 ? w->top : 4; } maxtop(); return 0;
}
static void vis(void) {                 /* the current difference follows the screen */
  u16 i; Dh *h;
  if (!w->nd) return;
  h = w->d + w->cur; if (h->r < w->top + VH && h->r + (h->nx > h->ny ? h->nx : h->ny) > w->top) return;
  for (i = 0; i < w->nd; i++) { h = w->d + i; if (h->r + (h->nx > h->ny ? h->nx : h->ny) > w->top) { if (h->r < w->top + VH) w->cur = i; return; } }
}
static void mods(void) { u16 i; w->mod = 0; for (i = 0; i < w->nd; i++) w->mod |= w->d[i].st; }
/* ---- reading and writing ------------------------------------------ */
static void cls(void);
static u8 load(void) {                  /* 0, or 1, 2: the file that can't be opened, 3: not a text */
  u16 i, r; u8 k; Vf *f = w->f;
  w->d = 0; w->nd = 0; f[1].h = -1; f[0].ix = f[1].ix = 0;
  if (opn(f)) return 1;
  if (opn(f + 1)) return 2;
  f[0].crlf = crlf(f); f[1].crlf = crlf(f + 1);
  k = df_make(f[0].nm, f[1].nm, f[0].crlf != f[1].crlf && f[0].size && f[1].size, &w->d, &w->nd);
  if (k) return k;
  index_(f); index_(f + 1);
  for (i = r = 0; i < w->nd; i++) { w->d[i].r = w->d[i].x + r; r += w->d[i].nx > w->d[i].ny ? 0 : w->d[i].ny - w->d[i].nx; }
  w->rows = f->n + r; if (w->cur >= w->nd) w->cur = 0;
  maxtop(); mods(); return 0;
}
static char last;
static void copy(Str *o, Vf *f, u16 a, u16 b, u8 cr) {          /* the lines a ... b - 1 of f; cr: how the lines of the new file end */
  u32 p = ofs(f, a), e = ofs(f, b); u16 m, i; char *q, c;
  if (p < e && last && last != '\n') { if (cr) sputc(o, '\r'); sputc(o, '\n'); }
  while (p < e) {
    m = blk(f, p); if (m > e - p) m = (u16)(e - p);
    q = f->b + ((u16)p & 511);
    if (cr == f->crlf) sputn(o, q, m);
    else for (i = 0; i < m; i++) { c = q[i]; if (c == '\n' && cr) sputc(o, '\r'); if (c != '\r') sputc(o, c); }
    last = q[m - 1]; p += m;
  }
}
static char *tmpn(u8 s) {               /* the new file beside the old one */
  Vf *f = w->f + s; char *t = xm(strlen(f->nm) + 14), *q; strcpy(t, f->nm); q = t + (basen(f->nm) - f->nm); strcpy(q, "mcdiff0.tmp"); q[6] += s; return t;
}
static u8 wrnew(u8 s) {                 /* 0 = ok */
  Vf *f = w->f + s; char *t = tmpn(s); Str *o = str_open(t, 1); u16 i, l = 0; Dh *h; u8 e = 0;
  if (!o) e = fs_err;
  else {
    werr = 0; last = 0;
    for (i = 0; i <= w->nd; i++) {
      h = w->d + i;
      copy(o, f, l, i == w->nd ? f->n : s ? h->y : h->x, f->crlf);
      if (i == w->nd) break;
      l = s ? h->y + h->ny : h->x + h->nx;
      if (h->st == s + 1) { if (s) copy(o, w->f, h->x, h->x + h->nx, f->crlf); else copy(o, w->f + 1, h->y, h->y + h->ny, f->crlf); }
      else copy(o, f, s ? h->y : h->x, l, f->crlf);
    }
    str_close(o); if (werr) { e = fs_err ? fs_err : 1; fs_unlink(t); }
  }
  xf(t); return e;
}
static u8 swap(u8 s) {                  /* the new file takes the place of the old one */
  Vf *f = w->f + s; char *t = tmpn(s); u8 e = 0;
  if (fs_unlink(f->nm)) { e = fs_err; fs_unlink(t); } else if (fs_rename(t, basen(f->nm))) e = fs_err;
  xf(t); return e;
}
static void cls(void) { u8 i; for (i = 0; i < 2; i++) { if (w->f[i].h >= 0) fs_close((u8)w->f[i].h); w->f[i].h = -1; xf(w->f[i].ix); w->f[i].ix = 0; } xf(w->d); w->d = 0; }
static u8 saveall(void) {               /* 0 = ok, the files are closed; else the reason is in msg. First both are written: they need each other */
  u8 m = w->mod, e = 0; char *t;
  at(23, 0); ik(7); os(" Saving..."); ik(1); oc(25); of();
  if (m & 1) e = wrnew(0);
  if (!e && m & 2 && (e = wrnew(1)) != 0 && m & 1) { t = tmpn(0); fs_unlink(t); xf(t); }
  if (!e) { cls(); if (m & 1) e = swap(0); if (m & 2) { u8 e2 = swap(1); if (!e) e = e2; } }
  if (e) { strcpy(w->msg, "Not saved: "); fs_errstr(e, w->msg + 11); w->msg[60] = 0; }
  return e;
}
static u8 taken(u8 st) { if (!w->nd) return 0; w->d[w->cur].st = st; mods(); return 1; }
i16 BANKED(c_mcdiff)(i16 n, char **v) {
  i16 c; u8 r; u16 i, t; char *a, *b; Ent *e;
  if (n != 3) { errs("usage", v[0], "file1 file2"); return 2; }
#ifdef HOST
  if (!getenv("MCDIFF")) return c_diff(n, v);     /* (the tests set it, and give the keys on the input) */
#else
  if (!tty(1) || !tty(0)) return c_diff(n, v);
#endif
  a = sdup(v[1]); b = sdup(v[2]); e = xm(sizeof(Ent));
  if (!fs_stat(b, e) && e->attr & A_DIR) { char *q = joinpath(b, basen(a)); xf(b); b = q; }
  else if (!fs_stat(a, e) && e->attr & A_DIR) { char *q = joinpath(a, basen(b)); xf(a); a = q; }
  xf(e);
  w = xm(sizeof(Vd)); memset(w, 0, sizeof(Vd)); w->f[0].nm = a; w->f[1].nm = b; w->lg = hlang(a); if (w->lg != hlang(b)) w->lg = 0;
  con_flush(); r = load();
  if (r) { if (r == 3) errs(v[0], a, "not a text file"); else errfs(v[0], r == 1 ? a : b); r = 2; goto end; }
  if (!w->nd) { outln("The files are the same"); goto end; }
  li = 0; on = 0; os("\033o\033s\033C"); { static const char pal[] = { 0, 0377, 0044, 0377, 0220, 0377, 0333, 0 }; u8 k; for (k = 0; k < 8; k++) oc(pal[k]); } ik(1); oc(26); of();
  go(0); w->sh = 0xFFFF;
  for (;;) {
    draw();
  same:
    w->sc = w->cur; con_brk(); if (!keysw) bar();
    c = key(); t = w->top;
    switch (c) {
    case 0xB4: case 13: case 'j': w->top++; break;
    case 0xB0: case 'k': if (t) w->top--; break;
    case ' ': case 'f': case 0xB5: w->top += VH; break;
    case 'b': case 0xB1: w->top = t < VH ? 0 : t - VH; break;
    case 'g': case 0xB2: w->top = 0; break;
    case 'G': case 0xB6: w->top = w->rows; break;
    case 0xBC: if (w->hs < 160) w->hs += 8; goto all;
    case 0xB8: if (w->hs) w->hs -= 8; goto all;
    case 'n': case 9: case 0xF7: if (w->cur + 1 < w->nd) { if (go(w->cur + 1)) goto same; } else { strcpy(w->msg, "This is the last difference"); goto same; } goto all;
    case 'p': case 0xFF: if (w->cur) { if (go(w->cur - 1)) goto same; } else { strcpy(w->msg, "This is the first difference"); goto same; } goto all;
    case '>': case 0xF5: r = 2; goto take;
    case '<': case 0xF6: r = 1;
    take:
      if (!taken(r)) goto same;
      drawh(w->cur); if (w->cur + 1 < w->nd && !go(w->cur + 1)) goto all; goto same;
    case ']': case '[': for (i = 0; i < w->nd; i++) if (!w->d[i].st) w->d[i].st = c == ']' ? 2 : 1; mods(); goto all;
    case 'u': case 0xF8: if (taken(0)) drawh(w->cur); goto same;
    case 'U': for (i = 0; i < w->nd; i++) w->d[i].st = 0; mods(); goto all;
    case 's': case 0xF2:
      if (!w->mod) { strcpy(w->msg, "Nothing is changed"); goto same; }
      r = saveall(); if (r && w->d) goto same; { char m[70]; strcpy(m, w->msg); cls(); r = load(); strcpy(w->msg, m[0] ? m : "Saved"); }
      if (r) { r = 2; goto quit; }
      goto all;
#ifdef HOST
    case 4: goto quit;                  /* the end of the input */
#endif
    case 'q': case 27: case 0xF3: case 0xFA:
      r = 0; if (!w->mod) goto quit;
      at(23, 0); ik(7); os(" Save the changes? (y/n) "); ik(1); oc(25); c = key();
      if (c == 'n' || c == 'N' || c == 4) goto quit;
      if (c == 'y' || c == 'Y' || c == 'i' || c == 'I' || c == 13) { if (saveall()) { if (w->d) goto same; r = 2; bar(); key(); } goto quit; }
      goto same;
    default: goto same;
    }
    maxtop(); vis();
    if (w->top == t) goto same;
    continue;
  all: w->sh = 0xFFFF;
  }
quit:
  at(23, 0); ik(1); oc(26); os("\033S\033O\033C"); { static const char pal[] = { 0, 0377, 0, 0222, 0, 0266, 0, 0333 }; u8 k; for (k = 0; k < 8; k++) oc(pal[k]); } of(); con_x = 0;
end:
  cls(); xf(w); xf(a); xf(b);
  return r;
}
