/* pictures of our own on the screen: the video memory and the line parameter table of the Nick (pic.c, viz.c) */
__sfr __at (0x80) P_BIAS; __sfr __at (0x81) P_BORDER; __sfr __at (0x82) P_LPL; __sfr __at (0x83) P_LPH;
static u8 vs[3], nv;                    /* the video segments */
static u8 newseg(void) { u8 r = exos(24), s = (u8)fr.bc; if (!r) return s; if (r == 0x7F) seg_put(s); return 0; }
extern u8 bankseg[], curbank; void bank_load(u8 b);
__sfr __at (0xB2) P_B2;
static u8 fe; static u8 *fnt;           /* FEh is lent by the EXOS: the segment with the copy; the character set of the screen's bank */
static void sgcpy(u8 to, u8 from) { u8 *t = xm(256); u16 a; for (a = 0; a < 16384; a += 256) { far_rd(from, a, t, 256); far_wr(to, a, t, 256); } xf(t); }
static u8 slow(u8 s) {                  /* the video memory is slow: this bank changes places with the segment s. What is free then */
  u8 v = bankseg[curbank];
  if (v < 0xFC || s >= 0xFC) return s;
  sgcpy(s, v); bankseg[curbank] = P_B2 = s; return v;
}
/* n segments of the video memory (FCh-FEh): the machine gives them in its own order, the others go back */
static u8 vget(u8 n) {
  u8 *o = xm(256), k = 0, s;
  while (nv < n && k < 250 && (s = newseg()) != 0) if (s >= 0xFC) vs[nv++] = s; else o[k++] = s;
  if (n == 3 && nv == 2 && k && vs[0] != 0xFE && vs[1] != 0xFE) { fe = o[--k]; sgcpy(fe, 0xFE); vs[nv++] = 0xFE; }     /* the upper part belongs to the screen of the EXOS */
  while (nv < n && k < 250 && (s = seg_force()) != 0) if (s >= 0xFC) vs[nv++] = s; else o[k++] = s;
  if (nv < n && k && (s = bankseg[curbank]) >= 0xFC) {   /* 128 KB: this very bank moves away */
    slow(o[--k]); vs[nv++] = s;
  }
  if (nv < n && (s = bankseg[10]) >= 0xFC) { fnt = xm(1152); far_rd(s, 0x3B80, fnt, 1152); bankseg[10] = 0; vs[nv++] = s; }     /* and the one of the screen */
  while (k) seg_put(o[--k]);
  xf(o); return nv < n;
}
static void vfree(void) {
  if (fe) { sgcpy(0xFE, fe); seg_put(fe); fe = 0; nv--; }
  while (nv) seg_put(vs[--nv]);
  if (fnt) { bank_load(10); far_wr(bankseg[10], 0x3B80, fnt, 1152); xf(fnt); fnt = 0; }
}
static void lptset(u16 a) { a >>= 4; P_LPL = (u8)a; P_LPH = (u8)(a >> 8) | 0xC0; }
void hal_wait(void);
static void normal(void) {              /* the screen of EXOS again */
  u16 a; far_rd(0xFF, 0x3FF4, &a, 2); hal_wait(); lptset(a | 0xC000);
  P_BIAS = hal_exosvar(0, 28, 0) >> 3; P_BORDER = hal_exosvar(0, 27, 0);
  hal_wait(); hal_wait(); hal_wait();   /* the Nick goes through our table to its end first: its memory must stay until then */
}
static u8 *lp; static u16 la;           /* a line of the LPT: heap, where it goes */
static void lput(void) { far_wr(vs[0], la, lp, 16); la += 16; }
static void lpb(u8 lines, u8 mode, u8 l, u8 r) { memset(lp, 0, 16); lp[0] = -lines; lp[1] = mode; lp[2] = l; lp[3] = r; lput(); }
static void sync(u16 h, u8 odd) {       /* what stands between two pictures; the interrupt of EXOS comes from here (one line is too short for it) */
  u8 k = (304 - h) / 2;
  lpb(k, 0x92, 63, 0);
  if (odd) { lpb(4, 0x10, 0x20, 63); lpb(1, 0x10, 63, 0x38); lpb(5, 0x12, 6, 63); }
  else { lpb(4, 0x10, 6, 63); lpb(1, 0x10, 63, 0x20); lpb(4, 0x12, 6, 63); }
  lpb((u8)(303 - h - k), 0x12, 63, 0);
}
static void lptend(u8 bias, u8 bord) {  /* the end of the table; the Nick takes it from now on */
  la -= 16; far_rd(vs[0], la, lp, 2); lp[1] |= 1; far_wr(vs[0], la, lp, 2);
  hal_wait(); P_BIAS = bias; P_BORDER = bord; lptset((u16)(vs[0] & 3) << 14);
}
