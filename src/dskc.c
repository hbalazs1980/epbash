/* dsk: writes into disk images (.dsk, .img), makes empty ones, copies floppies to images and back */
#include "sh.h"
static cc *const why[] = { 0, "not found", "the disk is full", "disk error", "exists already as something else, or it is protected", "bad name", "interrupted" };
static cc *img;
static u8 bad(cc *n, u8 r) { if (r) { if (r == 6) intr = 0; errs(img, n, why[r]); } return r; }
static u8 put(cc *f, char *to, u8 deep) {       /* a file or a directory with its files */
  Ent *e = xm(sizeof(Ent)); Dir *d; char *a, *b; i16 h; u8 r = 0;
  outs("  "); outln(to); con_flush();
  if (fs_stat(f, e)) { errfs("dsk", f); r = 1; }
  else if (e->attr & A_DIR) {
    if (!deep) r = bad(to, 5); else r = bad(to, dk_mkdir(to));
    if (!r) {
      d = xm(sizeof(Dir));
      if (!fs_opendir(d, f)) while (r != 6 && fs_readdir(d, e)) {
        if (e->name[0] == '.') continue;
        a = joinpath(f, e->name); b = joinpath(to, e->name); r |= put(a, b, deep - 1); xf(a); xf(b); if (intr) r = 6;
      }
      xf(d);
    }
  } else {
    h = fs_open(f, 0);
    if (h < 0) { errfs("dsk", f); r = 1; } else { r = bad(to, dk_put(to, h, e)); fs_close((u8)h); }
  }
  xf(e); return r;
}
/* an empty image, as EXDOS formats the disks */
static u8 mk(cc *f, u16 kb) {
  static const struct { u16 kb, sec, root; u8 spc, sf, media, spt; } g[] = { { 360, 720, 112, 2, 2, 0xFD, 9 }, { 720, 1440, 112, 2, 3, 0xF9, 9 }, { 1440, 2880, 224, 1, 9, 0xF0, 18 } };
  u8 i, *b; u16 n; i16 h;
  for (i = 0; i < 3 && g[i].kb != kb; i++) ;
  if (i == 3) { errs("dsk", 0, "the size: 360, 720 or 1440"); return 2; }
  h = fs_open(f, 1); if (h < 0) { errfs("dsk", f); return 1; }
  b = xm(512);
  for (n = 0; n < g[i].sec; n++) {
    if (n == 33) { n = g[i].sec - 1; fs_seek((u8)h, (u32)n * 512); }     /* (behind the directory only the last sector: EXDOS takes the room for the rest) */
    memset(b, 0, 512);
    if (!n) {
      static const u8 hd[] = { 0xEB, 0xFE, 0x90, 'E', 'P', 'B', 'A', 'S', 'H', ' ', ' ', 0, 2 };
      memcpy(b, hd, 13); b[13] = g[i].spc; b[14] = 1; b[16] = 2; b[17] = (u8)g[i].root; b[19] = (u8)g[i].sec; b[20] = g[i].sec >> 8;
      b[21] = g[i].media; b[22] = g[i].sf; b[24] = g[i].spt; b[26] = 2; b[510] = 0x55; b[511] = 0xAA; b[38] = 0x29; b[39] = (u8)hal_ticks(); b[40] = hal_ticks() >> 8; memcpy(b + 43, "NO NAME    FAT12   ", 19);
    } else if (n == 1 || n == 1 + g[i].sf) { b[0] = g[i].media; b[1] = b[2] = 0xFF; }
    con_brk();
    if (intr || fs_write((u8)h, b, 512) != 512) { if (!intr) errfs("dsk", f); intr = 0; xf(b); fs_close((u8)h); { char *t = sdup(f); fs_unlink(t); xf(t); } return 1; }
  }
  xf(b); return fs_close((u8)h);
}
#ifdef HOST
static i16 floppy(cc *d, cc *f, u8 wr, u8 y) { (void)d; (void)f; (void)wr; (void)y; return 1; }
#else
#include "hal.h"
extern u8 fs_seg; void fldrv(u8 d); extern u8 wdrv;
static u8 dio(u8 fn, u8 mask, u8 side, u8 trk, u8 n, u8 seg) {  /* DISKIO: n sectors of a track to or from the segment. 0, or the bits of the error */
  extern u8 fseg; u8 r, k, h = FV(73) & 3;    /* (FV works through fr as well) */
  for (k = 0; k < 4; k++) {
    if (k) { fr.bc = (u16)mask << 8; fish(0x80); }         /* (the first call after a change of the disk only tells that) */
    fr.bc = (u16)mask << 8 | side; fr.de = (u16)trk << 8 | 1; fr.hl = (u16)h << 8 | n; fr.ix = 0x4000;
    fseg = seg; r = fish(0x80 | fn); fseg = 0;
    if (!r) return 0;
    con_brk(); if (intr) break;
  }
  return r;
}
static i16 floppy(cc *d, cc *f, u8 wr, u8 y) {
  u8 dv = up((u8)d[0]) - '@', mask, r, spt, hd, t, s, *b, seg, frc = 0; u16 tot, n, trk; i16 h, st = 1; Ent *e; char c;
  fr.bc = (u16)dv << 8; r = fish(22) ? dv : (u8)fr.bc;
  if (d[1] != ':' || r < 1 || r > 4) { errs("dsk", d, "only a floppy drive can be used (A: - D:)"); return 2; }
  mask = 1 << (r - 1);
  if (wdrv) fldrv(wdrv);
  seg = (u8)seg_get(); if (!seg) { seg = seg_force(); frc = 1; }
  if (!seg) { errs("dsk", 0, "not enough memory"); return 1; }
  b = xm(512); e = xm(sizeof(Ent)); h = -1;
  if (wr) {
    h = fs_stat(f, e) ? -1 : fs_open(f, 0);
    if (h < 0) { errfs("dsk", f); goto end; }
    if (fs_read((u8)h, b, 512) != 512) goto geo;
    fs_seek((u8)h, 0);
  } else {
    r = dio(1, mask, 0, 0, 1, seg);
    if (r) { errs("dsk", d, "the disk can't be read"); goto end; }
    far_rd(seg, 0, b, 512);
  }
  tot = b[19] | (u16)b[20] << 8; spt = b[24]; hd = b[26];
  if (b[11] || b[12] != 2 || !tot || tot > 5760 || spt < 8 || spt > 21 || (hd != 1 && hd != 2) || tot % ((u16)spt * hd) || (wr && e->size != (u32)tot * 512)) {
geo:
    errs("dsk", wr ? f : d, wr ? "not the image of a floppy" : "an unknown format"); goto end;
  }
  if (wr) {
    if (!y) {
      outs("Everything on the disk "); outs(d); outs(" is overwritten by "); outs(f); outs(". Go on? (y/n) "); con_flush();
      c = (char)con_key(); outc(c); nl(); if (lo((u8)c) != 'y' && lo((u8)c) != 'i') { st = 3; goto end; }
    }
  } else { h = fs_open(f, 1); if (h < 0) { errfs("dsk", f); goto end; } }
  trk = tot / ((u16)spt * hd); n = (u16)spt * 512; st = 0;
  for (t = 0; t < trk && !st; t++) for (s = 0; s < hd && !st; s++) {
    if (tty(1)) { outs("\r"); outs(wr ? "writing" : "reading"); outs(" track "); outn(t); outc('/'); outn(trk - 1); outc(' '); con_flush(); }
    if (wr) {
      fs_seg = seg; r = fs_read((u8)h, (void *)0x4000, n) != (i16)n; fs_seg = 0;
      if (r) { errfs("dsk", f); st = 1; break; }
      r = dio(2, mask, s, t, spt, seg); if (!r) r = dio(3, mask, s, t, spt, seg);
      if (r) { nl(); errs("dsk", d, r & 64 ? "the disk is write protected" : r & 16 ? "the disk is not formatted for this size (:format a:)" : "write error"); st = 1; }
    } else {
      r = dio(1, mask, s, t, spt, seg);
      if (r) { nl(); errs("dsk", d, "read error"); st = 1; break; }
      fs_seg = seg; r = fs_write((u8)h, (void *)0x4000, n) != (i16)n; fs_seg = 0;
      if (r) { nl(); errfs("dsk", f); st = 1; }
    }
    con_brk(); if (intr) { intr = 0; st = 130; }
  }
  if (tty(1)) nl();
end:
  if (h >= 0) fs_close((u8)h);
  if (wr) { fr.bc = (u16)dv << 8 | 0xFF; fr.de = 0xFF00; fish(14); }        /* EXDOS forgets what it knew of the disk */
  if (st && !wr && h >= 0) { char *z = sdup(f); fs_unlink(z); xf(z); }
  seg_put(seg); (void)frc; xf(b); xf(e);
  return st;
}
#endif
i16 BANKED(c_dsk)(i16 n, char **v) {
  i16 i, st = 0; char *dir = 0, *t, x[12]; u8 y = 0, r; u32 k;
  if (n < 2) goto use;
  i = 2;
  if (i < n && eq(v[i], "-y")) { y = 1; i++; }
  if (i + 1 < n && eq(v[i], "-d")) { dir = v[i + 1]; i += 2; while (*dir == '/') dir++; }
  if (i >= n) goto use;
  if (eq(v[1], "new")) return mk(v[i], i + 1 < n ? (u16)atol_(v[i + 1]) : 720);
  if (eq(v[1], "read") && i + 2 == n) return floppy(v[i], v[i + 1], 0, y);
  if (eq(v[1], "write") && i + 2 == n) return floppy(v[i + 1], v[i], 1, y);
  r = eq(v[1], "add") ? 1 : eq(v[1], "rm") ? 2 : eq(v[1], "mkdir") ? 3 : eq(v[1], "free") ? 4 : 0;
  if (!r || (r < 4 && i + 1 >= n)) goto use;
  img = v[i];
  if (dk_rw(img)) { if (fs_err) errfs("dsk", img); else errs("dsk", img, "not a disk image, or it is protected"); return 1; }
  if (r == 1 && dir && *dir) st = bad(dir, dk_mkdir(dir));
  if (r == 4) { dk_free(&k); ltoa10(k, x); outs(x); outln(" bytes free"); }
  else for (i++; i < n && !st; i++) {
    if (r == 1) {
      t = dir && *dir ? joinpath(dir, basen(v[i])) : sdup(basen(v[i]));
      if (put(v[i], t, 8)) st = 1;
      xf(t);
    } else if (bad(v[i], r == 2 ? dk_del(v[i]) : dk_mkdir(v[i]))) st = 1;
  }
  dk_close();
  return st;
use:
  outln("usage: dsk new IMAGE [360|720|1440]         an empty disk image");
  outln("       dsk add [-d DIR] IMAGE FILE ...      files into the image");
  outln("       dsk rm IMAGE NAME ...                dsk mkdir IMAGE NAME");
  outln("       dsk read A: IMAGE                    a floppy to an image");
  outln("       dsk write [-y] IMAGE A:              an image to a floppy");
  outln("       dsk free IMAGE                       (list, copy out: unzip)");
  return 2;
}
