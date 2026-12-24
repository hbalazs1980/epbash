/* check: the disk itself. Reads the FAT and the directories sector by sector, writes nothing */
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
#define FATW 8192                       /* the segment: 8 KB with a bit for every cluster, then 16 sectors of the FAT */
typedef struct {
  u8 seg, f16, spc, nf, spf, drv, st; u8 sh; u16 fat1, root, data, ents, max, win, cnt; i16 h;
  u8 b[512]; char path[104];
  u32 files, dirs, cl; u16 bad;
} Fat;
static Fat *k; static Str *hs;                         /* holds the segments, so that they are given back after an abort too */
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
static u8 getseg(u8 frc) {
  u8 s = (u8)seg_get(); if (!s && frc) s = seg_force();
  if (s) hs->segs[hs->nseg++] = s; else if (frc) { errs("check", 0, "out of memory"); sh_abort(1); }
  return s;
}
static void segs(void) { hs = str_mem(); hs->segs = xm(4); }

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
  u16 dof = k->max > 61440u ? FATW : FATW - 512;        /* (the end of the bits is free on most disks) */
  m = c ? k->spc : (k->ents + 15) >> 4;
  prog(k->path);
  for (;;) {
    s = c ? k->data + (c - 2) * k->spc : k->root;
    for (cc_ = 0; cc_ < m; cc_++, s++) {
      i = 0;
    again:
      if (rdsec(s, 1, dof)) { sayb("the directory can't be read"); return; }
      if (dof == FATW) k->win = 0xFFFF;
      far_rd(k->seg, dof, k->b, 512);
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
static u16 cmpw(u16 n) {                /* the n bytes at 0 and at FATW: how many sectors are different */
  u16 i, d = 0; u8 *a, *b, f = 0;
  P1ON(k->seg); a = P; b = P + FATW;
  for (i = 0; i < n; i++) { if (!(i & 511)) { d += f; f = 0; } if (*a++ != *b++) f = 1; }
  P1OFF;
  return d + f;
}
u8 BANKED(fat_check)(cc *name, u8 drv, i16 h) {       /* the whole disk; 0: no damage */
  u8 *b, i; u16 n, c, e, w, d; u32 tot, lost = 0; char *t; u8 r = 1;
  k = xm(sizeof(Fat)); memset(k, 0, sizeof(Fat)); segs(); k->seg = getseg(1); k->drv = drv; k->h = h; b = k->b;
  if (rdsec(0, 1, 0)) { errfs("check", name); goto end; }
  far_rd(k->seg, 0, b, 512);
  k->spc = b[13]; k->nf = b[16]; k->ents = b[17] | (u16)b[18] << 8; k->spf = b[22]; k->fat1 = b[14] | (u16)b[15] << 8;
  tot = b[19] | (u16)b[20] << 8; if (!tot) tot = *(u32 *)(b + 32);
  if (b[11] || b[12] != 2 || !k->spc || (k->spc & (k->spc - 1)) || !k->nf || k->nf > 2 || !k->spf || b[23] || !k->ents || !k->fat1 || tot > 65535) {
    errs("check", name, tot > 65535 && !b[11] ? "bigger than 32 MB" : "not a disk with a FAT"); goto end;
  }
  k->root = k->fat1 + k->nf * k->spf; k->data = k->root + ((k->ents + 15) >> 4);
  for (k->sh = 9, i = k->spc; i > 1; i >>= 1) k->sh++;
  if (tot <= k->data) { errs("check", name, "not a disk with a FAT"); goto end; }
  n = ((u16)tot - k->data) >> (k->sh - 9); k->max = n + 2; k->f16 = n >= 4085 || !memcmp(b + 54, "FAT16", 5);      /* (a small partition can be made with 16 bits, too) */
  if ((u32)k->spf * 512 < (k->f16 ? (u32)k->max * 2 : (u32)k->max * 3 / 2)) { errs("check", name, "not a disk with a FAT"); goto end; }
  outs(name); outs(k->f16 ? "  FAT16, " : "  FAT12, "); outn((tot + 1) >> 1); outs(" KB, "); outn((u16)n); outs(" clusters of "); 
  if (k->sh > 9) { outn(1 << (k->sh - 10)); outln(" KB"); } else outln("512 bytes");
  prog("the FAT"); d = 0;
  if (k->nf == 2) for (w = 0; w < k->spf; w += 16) {   /* the two copies */
    i = k->spf - w < 16 ? (u8)(k->spf - w) : 16;
    if (rdsec(k->fat1 + w, i, FATW) || rdsec(k->fat1 + k->spf + w, i, 0)) { prog(0); outs("  "); outln("the FAT can't be read"); k->bad++; break; }
    d += cmpw((u16)i << 9); con_brk(); chkint();
  }
  if (d) { prog(0); outs("  the two copies of the FAT are different in "); outn(d); outln(d == 1 ? " sector" : " sectors"); k->bad++; }
  memset(b, 0, 512); for (n = 0; n < FATW; n += 512) far_wr(k->seg, n, b, 512);
  k->win = 0xFFFF;
  if (!k->f16 && rdsec(k->fat1, k->spf > 12 ? 12 : (u8)k->spf, FATW)) { prog(0); errfs("check", name); goto end; }
  t = k->path; if (drv) { t[0] = 'a' - 1 + drv; t[1] = ':'; } t[drv ? 2 : 0] = '/'; t[drv ? 3 : 1] = 0;
  fdir(0, 1, strlen(t), 10);
  prog("the free room"); w = 0;         /* what belongs to nobody */
  for (c = 2; c < k->max; c = e) {
    if (k->f16) {
      e = (c | 0xFFF) + 1; if (!e || e > k->max) e = k->max;
      if (window(c)) { prog(0); outln("  the FAT can't be read"); k->bad++; break; }
      lost += lostw(c, e, &w);
    } else { e = c + 1; d = nxt(c); if (d == 0xFFF7) w++; else if (d) { far_rd(k->seg, c >> 3, &i, 1); if (!(i & bit_[c & 7])) lost++; } }
    con_brk(); chkint();
  }
  prog(0);
  if (w) { outs("  "); outn((u32)w << k->sh >> 10); outln(" KB is marked as damaged (nothing is written there)"); }
  if (lost) { outs("  "); outn(((lost << k->sh) + 1023) >> 10); outln(" KB belongs to no file (from an interrupted write, it does no harm)"); }
  outs("  "); outn(k->files); outs(k->files == 1 ? " file, " : " files, "); outn(k->dirs); outs(k->dirs == 1 ? " directory: " : " directories: ");
  if (k->bad) { outn(k->bad); outln(k->bad == 1 ? " problem (nothing was changed)" : " problems (nothing was changed)"); } else { outln("no damage"); r = 0; }
end:
  str_close(hs); xf(k); return r;
}

