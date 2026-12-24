/* check: looks for damage on a disk (reads the FAT itself, writes nothing), for files that are there twice, and shows what takes the room */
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
extern u8 fseg, wdrv; void fldrv(u8 d);
#define P ((u8 *)0x4000)
/* the segment s is seen at 4000h: the core (and so the library of the compiler) is away between these two */
#define P1ON(s) u8 p1 = P_B1; P_B1 = s
#define P1OFF P_B1 = p1
#endif
extern u8 fs_seg;
#define FATW 8192                       /* the segment: 8 KB with a bit for every cluster, then 16 sectors of the FAT */
#define NTOP 10
#define NEXT 24
#define NRS 12                          /* 2048 files in each */
typedef struct { u32 sz; char *nm; } Top;
typedef struct {
  u8 seg, f16, spc, nf, spf, drv, st; u8 sh; u16 fat1, root, data, ents, max, win, cnt; i16 h;
  u8 b[512]; char path[104];
  u32 files, dirs, cl; u16 bad;
} Fat;
typedef struct {
  Top d[NTOP], f[NTOP]; struct { char e[4]; u32 sz; u16 n; } x[NEXT]; u8 nx;
  Str *t; u32 tn; u8 rs[NRS], nr; u16 n; u8 full;       /* the names; the records {size, place of the name} */
  u8 opt; u32 files; u8 err;
} Usg;
static Fat *k; static Usg *u;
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
static u8 getseg(void) { u8 s = (u8)seg_get(); return s ? s : seg_force(); }

/* ---- the disk ----------------------------------------------------- */
static u8 rdsec(u16 n, u8 c, u16 off) { /* c sectors from the number n on into the segment. 0 = ok */
#ifndef HOST
  if (k->h < 0) {
    fr.de = n; fr.hl = (u16)c << 8 | k->drv; fr.ix = 0x4000 | off; fseg = k->seg; n = fish(18); fseg = 0;
    if (n) fs_err = (u8)n;
    return n != 0;
  }
  fs_seek((u8)k->h, (u32)n << 9); fs_seg = k->seg; n = fs_read((u8)k->h, (void *)(0x4000 | off), (u16)c << 9) != (i16)((u16)c << 9); fs_seg = 0;
  return (u8)n;
#else
  fs_seek((u8)k->h, (u32)n << 9); return fs_read((u8)k->h, host_seg(k->seg) + off, (u16)c << 9) != (u16)c << 9;
#endif
}
static u8 window(u16 c) {               /* the part of the FAT with the cluster c (16 bits an entry) */
  u16 w = c >> 12; u8 n = 16;
  if (w == k->win) return 0;
  k->win = 0xFFFF; w <<= 4;
  if (k->spf - w < 16) n = (u8)(k->spf - w);
  if (rdsec(k->fat1 + w, n, FATW)) return 1;
  k->win = w >> 4; return 0;
}
static u16 nxt(u16 c) {                 /* the entry of the cluster c */
  u16 v = 0;
  if (k->f16) { if (window(c)) return 1; far_rd(k->seg, FATW + ((c & 0xFFF) << 1), &v, 2); return v; }
  far_rd(k->seg, FATW + c + (c >> 1), &v, 2);
  v = c & 1 ? v >> 4 : v & 0xFFF;
  return v >= 0xFF0 ? v | 0xF000 : v;
}
static const u8 bit_[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
/* follows a chain from c inside of the window and marks it. k->st: 0 it goes on in another window, 1 the cluster is taken already, 2 the end, 3 it points to nothing */
static u16 run(u16 c) {
  u16 hi = c & 0xF000, n = k->cnt, max = k->max; u8 s = 0, m, *q; u16 *ft;
  P1ON(k->seg); ft = (u16 *)(P + FATW);
  for (;;) {
    q = P + (c >> 3); m = bit_[c & 7];
    if (*q & m) { s = 1; break; }
    *q |= m; n++; c = ft[c & 0xFFF];
    if (c >= 0xFFF8) { s = 2; break; }
    if (c < 2 || c >= max) { s = 3; break; }
    if ((c & 0xF000) != hi) break;
  }
  P1OFF;
  k->cnt = n; k->st = s;
  return c;
}
static u8 mark(u16 c) {                 /* 1: it was marked */
  u8 v, m = bit_[c & 7]; far_rd(k->seg, c >> 3, &v, 1); if (v & m) return 1; v |= m; far_wr(k->seg, c >> 3, &v, 1); return 0;
}
static u8 chain(u16 c) {                /* k->cnt clusters are good; the state of run(), 4: the FAT can't be read */
  k->cnt = 0;
  for (;;) {
    con_brk(); chkint();
    if (k->f16) { if (window(c)) return 4; c = run(c); if (k->st) return k->st; continue; }
    if (mark(c)) return 1;
    k->cnt++; c = nxt(c);
    if (c >= 0xFFF8) return 2;
    if (c < 2 || c >= k->max) return 3;
  }
}
/* the clusters of the window which are in use but were not marked */
static u16 lostw(u16 c, u16 e, u16 *badc) {
  u16 n = 0, v, w = 0; u16 *ft; u8 m, *q;
  P1ON(k->seg); ft = (u16 *)(P + FATW) + (c & 0xFFF); q = P + (c >> 3); m = bit_[c & 7];
  for (; c != e; c++) {
    v = *ft++;
    if (v) { if (v == 0xFFF7) w++; else if (!(*q & m)) n++; }
    m <<= 1; if (!m) { m = 1; q++; }
  }
  P1OFF;
  *badc += w; return n;
}
static void sayb(cc *what) { prog(0); outs("  "); outs(k->path); outs(": "); outln(what); k->bad++; }
static void entry(u8 *e, u8 dir) {      /* the chain of a file; k->cnt: how many clusters a directory has */
  u16 c = *(u16 *)(e + 26), need, r; u32 z = *(u32 *)(e + 28); char *t; u8 s = 0;
  k->cnt = 0;
  if (dir) z = 0;
  if (!dir && !z && !c) return;
  if (c < 2 || c >= k->max) { sayb(c ? "its data begin outside of the disk" : "its data are nowhere"); return; }
  s = chain(c); k->cl += k->cnt;
  if (s == 4) { sayb("the FAT can't be read here"); return; }
  if (s == 1) { sayb(k->cnt ? "another file uses the same clusters, or its chain runs in a circle" : "another file uses the same clusters"); return; }
  if (s == 3) { sayb(dir ? "the directory is broken" : "the file is broken"); if (dir) return; }
  if (dir) return;
  z = (z + ((u32)k->spc << 9) - 1) >> k->sh; need = z > 0xFFFF ? 0xFFFF : (u16)z;
  if (k->cnt == need || (s == 3 && k->cnt > need)) return;
  t = xm(80);
  if (k->cnt < need) {
    strcpy(t, "only "); ltoa10(((u32)k->cnt << k->sh) >> 10, t + 5); strcat(t, " KB of "); r = strlen(t);
    ltoa10((*(u32 *)(e + 28) + 1023) >> 10, t + r); strcat(t, " KB are there");
  } else { ltoa10(((u32)(k->cnt - need) << k->sh) >> 10, t); strcat(t, " KB more are taken than its size (the file is good)"); }
  sayb(t); if (s == 3) k->bad--;
  xf(t);
}
static u8 good(u8 *e) { u8 i; for (i = 0; i < 11; i++) if (e[i] < 32 && !(e[i] == 5 && !i)) return 0; return !(e[11] & 0xC0); }
/* a directory: from the cluster c on (n clusters), or the root (c = 0) */
static void fdir(u16 c, u16 n, u8 pl, u8 deep) {
  u16 s, m, i; u8 *e, j, l; char *q; u16 cc_, cn;
  m = c ? k->spc : (k->ents + 15) >> 4;
  prog(k->path);
  for (;;) {
    s = c ? k->data + (c - 2) * k->spc : k->root;
    for (cc_ = 0; cc_ < m; cc_++, s++) {
      i = 0;
    again:
      if (rdsec(s, 1, FATW - 512)) { sayb("the directory can't be read"); return; }
      k->win = k->win;                  /* (the last 512 bytes before the FAT: free, a bit is used only up to cluster 61439 there) */
      far_rd(k->seg, FATW - 512, k->b, 512);
      for (; i < 512; i += 32) {
        e = k->b + i;
        if (!e[0]) return;
        if (e[0] == 0xE5 || e[0] == '.' || (e[11] & 0x3F) == 0x0F || (e[11] & 8)) continue;
        if (!good(e)) { sayb("damaged entries in this directory, the rest of it is left out"); return; }
        q = k->path + pl; if (pl && q[-1] != '/') *q++ = '/';
        for (j = 0; j < 11; j++) { if (j == 8 && e[8] != ' ') *q++ = '.'; if (e[j] != ' ') *q++ = lo(e[j]); }
        *q = 0; l = (u8)(q - k->path);
        con_brk(); chkint();
        if (e[11] & A_DIR) {
          k->dirs++; entry(e, 1); cn = *(u16 *)(e + 26);
          if (k->cnt) {
            if (l > 88 || !deep) sayb("too deep, not looked at");
            else { u16 kc = k->cnt; fdir(cn, kc, l, deep - 1); k->path[pl] = 0; i += 32; if (i < 512) goto again; break; }
          }
        } else { k->files++; entry(e, 0); }
        k->path[pl] = 0;
      }
    }
    if (!c || !--n) return;
    c = nxt(c); if (c < 2 || c >= k->max) return;
  }
}
