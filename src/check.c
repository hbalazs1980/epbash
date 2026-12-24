/* check: the files of a disk: which are there twice, and what takes the room (the damages: fatc.c) */
#include "sh.h"
#ifdef HOST
u8 *host_seg(u8 s);
#define seg_force() 0
#define P1ON(s) u8 *P = host_seg(s)
#define P1OFF
#else
#include "hal.h"
#include "mc.h"
__sfr __at (0xB1) P_B1;
extern u8 fseg, wdrv; void fldrv(u8 d); extern u8 dk[27]; extern char (*dn)[12]; void drives(void); u8 curd(void);
#define P ((u8 *)0x4000)
/* the segment s is seen at 4000h: the core (and so the library of the compiler) is away between these two */
#define P1ON(s) u8 p1 = P_B1; P_B1 = s
#define P1OFF P_B1 = p1
#endif
extern u8 fs_seg;
#define NTOP 10
#define NEXT 24
#define NRS 12                          /* 2048 files in each */
typedef struct { u32 sz; char *nm; } Top;
typedef struct {
  Top d[NTOP], f[NTOP]; struct { char e[4]; u32 sz; u16 n; } x[NEXT]; u8 nx;
  Str *t; u32 tn; u8 rs[NRS], nr; u16 n, bs, bo; u8 full;       /* the names; the records {size, place of the name} */
  u8 opt, sg; u32 files, dirs, sum; u16 err;
} Usg;
static Usg *u; static Str *hs;                         /* holds the segments, so that they are given back after an abort too */
#define O_F 1
#define O_D 2
#define O_S 4
#define O_R 8

static void prog(cc *a) {               /* what is looked at now; never into a pipe or a file */
#ifdef HOST
  (void)a;
#else
  u8 n;
  if (!tty(2)) return;
  sputn(con, "\r\033[K", 4);
  if (a) { n = strlen(a); if (n > 76) { a += n - 76; n = 76; } sputn(con, a, n); }
  con_flush();
#endif
}
static void onum(u32 v, i16 w) { char x[12]; ltoa10(v, x); outpad(x, w); }
static void kb(u32 v, i16 w) { onum((v + 1023) >> 10, w); outs(" KB"); }
static u8 getseg(u8 frc) {              /* frc 1: it must be, 2: 0 = there is none */
  u8 s = (u8)seg_get(); if (!s && frc) s = seg_force();
  if (s) hs->segs[hs->nseg++] = s; else if (frc == 1) { errs("check", 0, "out of memory"); sh_abort(1); }
  return s;
}
static void segs(void) { hs = str_mem(); hs->segs = xm(NRS + 4); }

/* ---- the files ---------------------------------------------------- */
static void top_(Top *t, u32 z, cc *nm) {
  u8 i = NTOP - 1;
  if (z <= t[i].sz) return;
  xf(t[i].nm); while (i && t[i - 1].sz < z) { t[i] = t[i - 1]; i--; }
  t[i].sz = z; t[i].nm = sdup(nm);
}
static void ext(char *n, u32 z) {
  char *p = strchr(n, '.'), e[4]; u8 i;
  e[0] = 0; if (p && p != n) { strncpy(e, p + 1, 3); e[3] = 0; }
  for (i = 0; i < u->nx; i++) if (eq(u->x[i].e, e)) break;
  if (i == u->nx) { if (u->nx < NEXT - 1) { strcpy(u->x[i].e, e); u->nx++; } else i = NEXT - 1; }
  u->x[i].sz += z; u->x[i].n++;
}
/* 128 KB: the records and the two buffers in one segment */
static void share(u8 s) { u->rs[0] = u->sg = s; u->bo = 8192; u->bs = 4096; }
static void rec(char *f, u32 z) {
  u32 x[2]; u8 s = (u8)(u->n >> 11);
  if (u->full || !z) return;
  if (s >= u->nr) { if (s >= NRS || !(u->rs[s] = getseg(s ? 0 : 2))) { if (s || !u->sg) { u->full = 1; return; } share(u->sg); } u->nr++; }
  if (u->bo && u->n == 1024) { u->full = 1; return; }
  x[0] = z; x[1] = u->tn; far_wr(u->rs[s], (u->n & 2047) << 3, x, 8); u->n++;
  s = strlen(f) + 1; sputn(u->t, f, s); u->tn += s;
}
static i16 sread(i16 h, u16 off) {      /* 8 KB of a file (4 KB: see share) to the segment */
  off += u->bo;
#ifdef HOST
  return fs_read((u8)h, host_seg(u->sg) + off, u->bs);
#else
  i16 n; fs_seg = u->sg; n = fs_read((u8)h, (void *)(0x4000 | off), u->bs); fs_seg = 0; return n;
#endif
}
static void readall(char *f, u32 z) {
  i16 h, n; u32 t = 0;
  prog(f); h = fs_open(f, 0);
  if (h >= 0) { while ((n = sread(h, 0)) > 0) { t += (u16)n; con_brk(); if (intr) { fs_close((u8)h); chkint(); } } fs_close((u8)h); if (n >= 0 && t == z) return; if (n >= 0) fs_err = 0; }
  prog(0); if (h >= 0 && !fs_err) errs("check", f, "it ends too early"); else errfs("check", f);
  u->err++;
}
static u32 walk(char *dir, u8 deep) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); Vec sub; u16 i; u32 z = 0; char *f;
  prog(dir); vec_init(&sub);
  if (fs_opendir(d, dir)) { prog(0); if (deep || !(u->opt & O_F)) errfs("check", dir); u->err++; }       /* (the FAT told it already) */
  else for (u->dirs++; fs_readdir(d, e); ) {
    con_brk(); chkint();
    if (e->name[0] == '.' && (!e->name[1] || e->name[1] == '.')) continue;
    if (e->attr & A_DIR) { if (deep < 10 && strlen(dir) + strlen(e->name) < 76) vec_add(&sub, sdup(e->name)); continue; }
    u->files++; z += e->size; f = joinpath(dir, e->name);
    if (u->opt & O_S) { top_(u->f, e->size, f); ext(e->name, e->size); }
    if (u->opt & O_D) rec(f, e->size);
    if (u->opt & O_R) { u32 s = e->size; readall(f, s); }
    xf(f);
  }
  xf(e); xf(d);
  for (i = 0; i < sub.n; i++) { f = joinpath(dir, sub.v[i]); z += walk(f, deep + 1); xf(f); }
  vec_free(&sub);
  if (deep && (u->opt & O_S)) top_(u->d, z, dir);
  return z;
}
/* the names again */
static void nameat(u32 o, char *b) {
  Str *s = u->t; u8 sg = (u8)(o >> 14); u16 p = (u16)o & 0x3FFF, n = 104, m;
  if (!s->nseg && s->spill < 0) { memcpy(b, s->buf + p, p + n > BUFSZ ? BUFSZ - p : n); return; }
  if (sg < s->nseg) { m = 0x4000 - p; if (m > n) m = n; far_rd(s->segs[sg], p, b, m); if (m == n) return; b += m; n -= m; o += m; if (++sg < s->nseg) { far_rd(s->segs[sg], 0, b, n); return; } }
  if (s->spill >= 0) { fs_seek((u8)s->spill, o - ((u32)s->nseg << 14)); fs_read((u8)s->spill, b, n); }
}
typedef struct { u16 lo, hi, a, b; } Rec;
static void sortseg(u8 s, u16 n) {      /* the biggest first */
  u16 g, i, j; Rec *r, *x, *y; u16 lo, hi, a, b;
  for (g = 1; g < n; g = g * 3 + 1) ;
  while (g > 1) {
    g /= 3; con_brk(); chkint();
    {
      P1ON(s); r = (Rec *)P;
      for (i = g; i < n; i++) {
        x = r + i; lo = x->lo; hi = x->hi; a = x->a; b = x->b;
        for (j = i; j >= g; j -= g) {
          y = r + (j - g);
          if (y->hi > hi || (y->hi == hi && y->lo >= lo)) break;
          x = r + j; x->lo = y->lo; x->hi = y->hi; x->a = y->a; x->b = y->b;
        }
        x = r + j; x->lo = lo; x->hi = hi; x->a = a; x->b = b;
      }
      P1OFF;
    }
  }
}
#define NG 200
typedef struct { u32 of[NG]; u16 h[NG]; u8 dn[NG]; u8 b[512]; char n1[106], n2[106]; } Grp;
static Grp *g;
static u16 diffat(u16 n) {              /* the 8 KB blocks: 0 = the same */
  u8 *a, *b; u16 r = 0;
  P1ON(u->sg); a = P + u->bo; b = a + u->bs;
  while (n--) if (*a++ != *b++) { r = 1; break; }
  P1OFF;
  return r;
}
static u8 same(void) {                  /* the files n1 and n2 */
  i16 a = fs_open(g->n1, 0), b = fs_open(g->n2, 0), n, m; u8 r = 0;
  if (a >= 0 && b >= 0) for (;;) {
    n = sread(a, 0); m = sread(b, u->bs); con_brk();
    if (n != m || n < 0 || intr) break;
    if (!n) { r = 1; break; }
    if (diffat((u16)n)) break;
  }
  if (a >= 0) fs_close((u8)a);
  if (b >= 0) fs_close((u8)b);
  chkint();
  return r;
}
static u32 waste; static u16 ndup;
static void group(u32 z, u8 n) {        /* n files with the same size */
  u8 i, j, c; i16 h, m; u16 x, y; u8 *p;
  for (i = 0; i < n; i++) {
    nameat(g->of[i], g->n1); prog(g->n1); g->dn[i] = 0; x = 0;
    h = fs_open(g->n1, 0);
    if (h < 0) g->dn[i] = 1;
    else { m = fs_read((u8)h, g->b, 512); fs_close((u8)h); if (m < 0) g->dn[i] = 1; for (p = g->b, y = m; y; y--) x = (x << 1 | x >> 15) ^ *p++; }
    g->h[i] = x; con_brk(); chkint();
  }
  for (i = 0; i < n; i++) {
    if (g->dn[i]) continue;
    c = 1;
    for (j = i + 1; j < n; j++) {
      if (g->dn[j] || g->h[j] != g->h[i]) continue;
      nameat(g->of[i], g->n1); nameat(g->of[j], g->n2);
      if (z > 4096) prog(g->n2);
      if (!same()) continue;
      if (c == 1) { prog(0); if (!ndup++) outln("The same file more than once:"); kb(z, -8); outs("  "); outln(g->n1); }
      prog(0); outpad("", 13); outln(g->n2); g->dn[j] = 1; c++; waste += z;
    }
  }
}
static void dups(void) {
  u16 cu[NRS], left; u32 hz[NRS], z; u8 i, n; u32 x[2];
  if (u->n < 2) { outln("No file is there twice"); return; }
  prog("sorting"); str_rewind(u->t);
  for (i = 0; i < u->nr; i++) {
    left = i == u->nr - 1 ? u->n - ((u16)i << 11) : 2048; sortseg(u->rs[i], left);
    if (left < 2048) { x[0] = 0; far_wr(u->rs[i], left << 3, x, 8); }
    cu[i] = 0; far_rd(u->rs[i], 0, hz + i, 4);
  }
  if (!u->sg && !(u->sg = getseg(u->nr == 1 && u->n < 1024 ? 2 : 1))) share(u->rs[0]);
  g = xm(sizeof(Grp)); waste = 0; ndup = 0;
  for (;;) {
    z = 0; for (i = 0; i < u->nr; i++) if (hz[i] > z) z = hz[i];
    if (!z) break;
    n = 0;
    for (i = 0; i < u->nr; i++) while (hz[i] == z) {
      far_rd(u->rs[i], cu[i] << 3, x, 8);
      if (n == NG) { group(z, n); n = 0; }
      g->of[n++] = x[1]; hz[i] = 0;
      if (++cu[i] < 2048) far_rd(u->rs[i], cu[i] << 3, hz + i, 4);
    }
    if (n > 1) group(z, n);
    con_brk(); chkint();
  }
  prog(0); xf(g);
  if (ndup) { outs("Without the copies "); outn((waste + 1023) >> 10); outln(" KB would be free"); } else outln("No file is there twice");
  if (u->full) { outs("(there is memory only for "); outn(u->n); outln(" files, the others were not compared)"); }
}
static void tops(cc *t, Top *p) {
  u8 i; if (!p->nm) return;
  outln(t); for (i = 0; i < NTOP && p[i].nm; i++) { kb(p[i].sz, -8); outs("  "); outln(p[i].nm); }
}
static void room(void) {
  u8 i, j, m; char b[6];
  tops("The biggest directories:", u->d); tops("The biggest files:", u->f);
  outln("Types:");
  for (j = 0; j < 12; j++) {
    m = 255; for (i = 0; i < NEXT; i++) if (u->x[i].n && (m == 255 || u->x[i].sz > u->x[m].sz)) m = i;
    if (m == 255) break;
    kb(u->x[m].sz, -8); outs("  "); b[0] = '.'; strcpy(b + 1, u->x[m].e); outpad(m == NEXT - 1 ? "others" : u->x[m].e[0] ? b : "(none)", 8); onum(u->x[m].n, -5); outln(u->x[m].n == 1 ? " file" : " files");
    u->x[m].n = 0;
  }
}
static u8 fatdrv(u8 d) {
#ifdef HOST
  (void)d; return 0;
#else
  char b[4]; b[0] = 'a' - 1 + d; b[1] = ':'; b[2] = '/'; b[3] = 0;
  if (wdrv) fldrv(wdrv);
  return fat_check(b, d, -1);
#endif
}
static u8 one(char *a, u8 ps) {         /* a drive, a directory or an image; ps 0: the FAT, 1: the files (after all the FATs: at 128 KB there is one segment for both) */
  Ent *e; u8 r = 0, l = strlen(a), root = 0; i16 h; char *f;
  if (l == 2 && a[1] == ':') { char t[4]; t[0] = a[0]; t[1] = ':'; t[2] = '/'; t[3] = 0; f = fs_abs(t); } else f = fs_abs(a);
#ifndef HOST
  root = f[1] == ':' && strlen(f) < 4;
#endif
  e = xm(sizeof(Ent));
  if (!root && fs_stat(f, e)) { if (!ps) { errfs("check", a); r = 1; } }
  else if (!root && !(e->attr & A_DIR)) {
    if (ps) ;
    else if (!extis(f, ".dsk") && !extis(f, ".img") && !extis(f, ".ima")) { errs("check", a, "not a drive, a directory or a disk image"); r = 1; }
    else if ((h = fs_open(f, 0)) < 0) { errfs("check", a); r = 1; } else { r = fat_check(a, 0, h); fs_close((u8)h); }
  } else {
    if (!ps && u->opt & O_F && (root || !(u->opt & (O_D | O_S | O_R)))) r = fatdrv(lo(f[0]) - 'a' + 1);
    if (ps && u->opt & (O_D | O_S | O_R)) { con_flush(); u->sum += walk(f, 0); }
  }
  xf(e); xf(f); return r;
}
i16 BANKED(c_check)(i16 n, char **v) {
  i16 i; char *p; u8 r = 0, all_ = 0, o = 0, ps; (void)all_;
  for (i = 1; i < n && v[i][0] == '-'; i++) for (p = v[i] + 1; *p; p++) switch (*p) {
    case 'a': all_ = 1; break;
    case 'f': o |= O_F; break;
    case 'd': o |= O_D; break;
    case 's': o |= O_S; break;
    case 'r': o |= O_R; break;
    default: errs("usage", v[0], "[-afdsr] [drive:|directory|image]..."); return 2;
  }
  if (!(o & (O_F | O_D | O_S))) o |= o & O_R ? O_F : O_F | O_D | O_S;
  u = xm(sizeof(Usg)); memset(u, 0, sizeof(Usg)); u->opt = o; u->bs = 8192; u->t = str_mem();
  { Str *t; segs(); t = hs; 
  for (ps = 0; ps < 2; ps++) {
    if (ps && o & O_R) u->sg = getseg(1);
    all_ = all_ != 0;
#ifndef HOST
  if (all_ || i == n) {
    char b[4]; u8 d; b[1] = ':'; b[2] = '/'; b[3] = 0;
    if (all_) { drives(); xf(dn); for (d = 1; d < 27; d++) if (dk[d] == CARD) { b[0] = 'a' - 1 + d; r |= one(b, ps); hs = t; all_ = 2; } }
    if (all_ < 2 && i == n) { b[0] = 'a' - 1 + curd(); r |= one(b, ps); hs = t; }
  }
#endif
    { i16 j; for (j = i; j < n; j++) { r |= one(v[j], ps); hs = t; } }
  }
  prog(0);
  if (u->files) {
    if (o & O_D) dups();
    if (o & O_S) room();
  }
  if (o & (O_D | O_S | O_R) && u->dirs) {
    outn(u->files); outs(u->files == 1 ? " file in " : " files in "); outn(u->dirs); outs(u->dirs == 1 ? " directory, " : " directories, "); outn((u->sum + 1023) >> 10); outln(" KB");
    if (o & O_R) { if (u->err) { outn(u->err); outln(" can't be read"); } else outln("Every file can be read"); }
  }
  for (n = 0; n < NTOP; n++) { xf(u->d[n].nm); xf(u->f[n].nm); }
  str_close(t); str_close(u->t); }
  if (u->err) r = 1;
  xf(u); return r;
}
/* ---- for diff.c */
static void again(Str *s) {
  s->eof = 0; s->pos = 0;
  if (s->type == S_FILE) { fs_seek(s->h, 0); s->len = 0; }
  else if (s->type == S_MEM && (s->nseg || s->spill >= 0)) { s->rp = 0; s->len = 0; }
}
u8 BANKED(df_same)(Str *a, Str *b, u8 *bin) {       /* 1: every byte is the same; the streams go back to the beginning */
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
