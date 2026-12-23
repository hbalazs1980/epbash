/* pic: shows pictures. IVIEW .pic files (epimgconv or tools/kep.py makes them on a PC), the pictures of VLOAD, Spectrum screens (.scr) */
#include "sh.h"
#ifdef HOST
i16 c_pic(i16 n, char **v) { (void)n; (void)v; return 0; }
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg;
#include "vid.h"
static u16 vo;                          /* the free place in the last video segment */
static u8 *hd;                          /* the header of the file */
/* rows of w bytes from the file: blocks which do not run over the end of a segment. The address of a row: raddr */
static u8 *pb_, pn_, pm_;               /* the colours of the lines are read in blocks: a call of EXDOS takes about 20 ms */
static u32 pp;
static void prd(u8 h, u8 *d, u8 n) {
  if (pn_ == pm_) {
    fs_seek(h, pp); pm_ = (u8)fs_read(h, pb_, 240); pn_ = 0;
  }
  memcpy(d, pb_ + pn_, n); pn_ += n; pp += n;
}
typedef struct { u16 row, n, a; } Blk;
static Blk *bk_; static u8 nb_, pv_;
extern u16 vb;                          /* scrn.c: where the screen of the EXOS begins (FEh); the descriptors of its channels stand before it and must stay */
static u8 place(u8 w, u16 rows) {       /* where they go */
  u16 r = 0, k, l; u8 v = vs[pv_];
  while (r < rows) {
    l = 16384; if (v == 0xFE && fe) { k = (vb & 0x3FFF) - 128; if (vo <= k) l = k; else if (vo < k + 128) vo = k + 128; }
    k = (l - vo) / w; if (k > rows - r) k = rows - r;
    if (k) { Blk *b = bk_ + nb_++; b->row = r; b->n = k; b->a = (u16)(v & 3) << 14 | vo; vo += k * w; r += k; }
    if (r < rows) { if (l < 16384) vo = l + 128; else { if (++pv_ == nv && (nv == 3 || vget(nv + 1))) return 1; v = vs[pv_]; vo = 0; } }
  }
  return 0;
}
static u16 raddr(Blk *b, u8 n, u8 w, u16 r) { while (--n && b[n].row > r) ; return b[n].a + (r - b[n].row) * w; }
static void segclr(u8 s, u16 a) { u8 *t = xm(256); u16 n; memset(t, 0, 256); for (; a < 16384; a += n) { n = 16384 - a; if (n > 256) n = 256; far_wr(s, a, t, n); } xf(t); }
static cc *const bad = "not a picture I know";
static cc *pshow(u8 h, u32 size) {      /* 0: done, else what is wrong */
  u8 w, m, f, nf, pr, np, att, aw, pw, i, bias, bord, na, k; u16 hh, y, r; u8 *pal; Blk *ab;
  bias = 0; bord = 0; nb_ = 0; pv_ = 0; vo = 0;
  if (size >= 6912 && size < 7000 && fs_read(h, hd, 2) == 2 && !(hd[1] == 'I' && !hd[0])) {      /* a Spectrum screen */
    u8 cnt[16], map[16], *a;
    fs_seek(h, 0); if (vget(1)) return "not enough video memory";
    vo = 200 * 16; fs_seg = vs[0]; fs_read(h, (void *)(0x4000 + vo), 6912); fs_seg = 0;
    la = 0; sync(192, 0); a = xm(32);
    for (y = 0; y < 192; y++) {
      if (!(y & 7)) {                   /* a line of the EP has 8 colours of its own: the ones of this row of characters */
        u8 n = 0, c, b;
        far_rd(vs[0], vo + 6144 + (y << 2), a, 32); memset(cnt, 0, 16);
        for (i = 0; i < 32; i++) { b = a[i] & 64 ? 8 : 0; cnt[b + (a[i] & 7)]++; cnt[b + (a[i] >> 3 & 7)]++; }
        cnt[0] += cnt[8]; cnt[8] = 0; memset(lp, 0, 16);
        for (c = 0; c < 8; c++) if (cnt[c] && cnt[c + 8] == 0) map[c] = n++; else if (cnt[c + 8] && !cnt[c]) map[c + 8] = n++;
        for (c = 0; c < 8; c++) if (cnt[c] && cnt[c + 8]) { map[c] = n < 8 ? n++ : 7; map[c + 8] = n < 8 ? n++ : map[c]; }
        for (c = 0; c < 16; c++) if (cnt[c]) lp[8 + map[c]] = (c & 1 ? c & 8 ? 0x24 : 4 : 0) | (c & 2 ? c & 8 ? 0x49 : 9 : 0) | (c & 4 ? c & 8 ? 0x92 : 0x12 : 0);
        map[8] = map[0];
        for (i = 0; i < 32; i++) { b = a[i] & 64 ? 8 : 0; a[i] = map[b + (a[i] & 7)] | map[b + (a[i] >> 3 & 7)] << 4; }
        far_wr(vs[0], vo + 6144 + (y << 2), a, 32);
      }
      lp[0] = 255; lp[1] = 0x14; lp[2] = 15; lp[3] = 47;
      r = (u16)(vs[0] & 3) << 14 | vo; *(u16 *)(lp + 4) = r + 6144 + (y >> 3 << 5);
      *(u16 *)(lp + 6) = r + ((y & 0xC0) << 5) + ((y & 7) << 8) + ((y & 0x38) << 2);
      lput();
    }
    xf(a);
    goto end;
  }
  fs_seek(h, 0);
  if (fs_read(h, hd, 16) != 16) return bad;
  pal = lp + 16; pal[0] = 0; for (i = 1; i < 8; i++) pal[i] = -i;
  if (hd[1] == 'I') {
    if (hd[10]) return "a packed picture (epimgconv: -outfmt 1)";
    if (hd[2] || hd[3]) return "lines with different modes are not supported";
    hh = *(u16 *)(hd + 6); w = hd[8]; pr = hd[4]; nf = hd[11] ? hd[11] : 1; bord = hd[9]; fs_read(h, &m, 1);
  } else if (hd[1] == 11) {             /* VLOAD of the IS-BASIC */
    hh = (u16)hd[5] * 9; w = hd[4]; m = (hd[3] & 3) << 5 | 0x12; if (hd[2] == 1) w >>= 1; else if (hd[2] == 5) m |= 12; else return bad;
    pr = 0; nf = 1; hd[1] = 0; hd[5] = 0;
  } else return bad;
  if (!w || w > 46 || !hh || hh > 296 || nf > 2) return bad;
  att = (m & 14) == 4; aw = att ? w : 0; pw = (m & 14) == 2 ? w * 2 : w;
  if ((m & 14) != 2 && !att && (m & 14) != 14) return bad;
  k = m >> 5 & 3; np = att ? 8 : k == 0 ? 2 : k == 1 ? 4 : k == 2 ? 8 : 0;
  if (hd[1] && (att || k == 2)) fs_read(h, &bias, 1);
  i = (u8)(((u32)(aw + pw + 16) * (hh * nf)) >> 14) + 1;      /* (all at once: it takes time) */
  if (i > 3 || vget(i)) return "not enough video memory";
  if (vs[0] == 0xFE) { vs[0] = vs[nv - 1]; vs[nv - 1] = 0xFE; }
  la = 0; pn_ = pm_ = 0; pp = 17 + (hd[1] && (att || k == 2)); if (!hd[1]) pp = 16;
  for (f = 0; f < nf; f++) {            /* first the lines with their colours, the addresses come later */
    sync(hh, f);
    if (f && !(hd[5] & 4)) { pp = 17 + (att || k == 2); pn_ = pm_; }
    if (!pr && hd[1] && np) prd(h, pal, np);
    for (y = 0; y < hh; y++) {
      if (pr && np && !(y % pr)) prd(h, pal, np);
      memset(lp, 0, 16); lp[0] = 255; lp[1] = m & 0xFE; lp[2] = 31 - (w >> 1); lp[3] = lp[2] + w; memcpy(lp + 8, pal, 8);
      lput();
    }
  }
  vo = la; r = 0;
  if ((aw && place(aw, hh * nf)) || (na = nb_, place(pw, hh * nf))) return "not enough video memory";
  if (!aw) na = 0;
  ab = bk_; la = 0;
  for (f = 0; f < nf; f++) {
    la += 5 * 16;
    for (y = 0; y < hh; y++, la += 16, r++) {
      u16 a[2]; a[0] = raddr(ab + na, nb_ - na, pw, r); a[1] = 0;
      if (att) { a[1] = a[0]; a[0] = raddr(ab, na, aw, r); }
      far_wr(vs[0], la + 4, a, 4);
    }
  }
  for (i = 0; i < nv; i++) if (vs[i] != 0xFE || !fe) segclr(vs[i], i ? 0 : la);
  lptend(bias, bord);                   /* it appears while it is read */
  fs_seek(h, pp);
  for (i = 0; i < nb_; i++) { fs_seg = 0xFC | ab[i].a >> 14; fs_read(h, (void *)(0x4000 | ab[i].a & 0x3FFF), ab[i].n * (i < na ? aw : pw)); }
  fs_seg = 0;
  return 0;
end:
  lptend(bias, bord);
  return 0;
}
i16 BANKED(c_pic)(i16 n, char **v) {    /* pic [-t seconds] file ... */
  i16 i = 1, h, c, st = 0; u16 t = 0, k; Ent *e; cc *m; u8 *bf;
  if (n > 2 && eq(v[1], "-t")) { t = (u16)atol_(v[2]); i = 3; }
  if (i >= n || v[i][0] == '-') { errs("usage", v[0], "[-t seconds] picture ...   (.pic, .scr)"); return 2; }
  bf = xm(16 + 24 + 32 + 16 * sizeof(Blk) + 240); pb_ = bf + 72 + 16 * sizeof(Blk); hd = bf; lp = bf + 16; bk_ = (Blk *)(bf + 72); e = xm(sizeof(Ent));
  while (i < n) {
    nv = 0; c = 0; h = fs_stat(v[i], e) ? -1 : fs_open(v[i], 0);
    if (h < 0) { errfs(v[0], v[i]); st = 1; i++; continue; }
    m = pshow((u8)h, e->size);
    if (!m) {                           /* (not con_key: that one draws a cursor) */
      for (k = t * 50; (!t || k) && (c = con_poll()) < 0 && !intr; k--) hal_sleep(1);
      normal();
    }
    vfree(); fs_close((u8)h);
    if (m) { errs(v[0], v[i], m); st = 1; }
    if (intr) { intr = 0; break; }
    if (c == 27 || c == 'q') break;
    if ((c == 0xB8 || c == 0xB0) && i > 1 && v[i - 1][0] != '-' && !(t && i == 3)) i--; else i++;
  }
  xf(bf); xf(e);
  return st;
}
#endif
