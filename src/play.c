/* play: plays the music of the AY chip (ZX Spectrum, Amstrad CPC) on the Dave: ProTracker 3 (.pt3) and PSG (.psg) */
#include "sh.h"
#ifndef PLAYTEST
#include "hal.h"
extern u8 fs_seg;
#endif
const u16 nt[4][96] = {      /* the periods of the notes: 0 ProTracker, 1 Sound Tracker, 2 ASM, 3 ASM of 3.4 */
  {3106, 2931, 2767, 2611, 2465, 2327, 2196, 2073, 1956, 1847, 1743, 1645, 1553, 1466, 1383, 1306, 1232, 1163, 1098, 1036, 978, 923, 871, 823,
   776, 733, 692, 653, 616, 582, 549, 518, 489, 462, 436, 411, 388, 366, 346, 326, 308, 291, 274, 259, 245, 231, 218, 206,
   194, 183, 173, 163, 154, 145, 137, 130, 122, 115, 109, 103, 97, 92, 86, 82, 77, 73, 69, 65, 61, 58, 54, 51,
   49, 46, 43, 41, 39, 36, 34, 32, 31, 29, 27, 26, 24, 23, 22, 20, 19, 18, 17, 16, 15, 14, 13, 12},
  {3832, 3600, 3424, 3200, 3032, 2856, 2696, 2544, 2400, 2272, 2136, 2016, 1916, 1800, 1712, 1600, 1516, 1428, 1348, 1272, 1200, 1136, 1068, 1021,
   958, 900, 856, 800, 758, 714, 674, 636, 600, 568, 534, 504, 479, 450, 428, 400, 379, 357, 337, 318, 300, 284, 266, 252,
   239, 225, 214, 200, 189, 178, 168, 159, 150, 142, 133, 126, 119, 112, 107, 100, 94, 89, 84, 79, 75, 71, 66, 63,
   59, 56, 53, 50, 47, 44, 42, 39, 37, 35, 33, 31, 29, 28, 26, 25, 23, 22, 21, 19, 18, 17, 16, 15},
  {3344, 3157, 2980, 2812, 2655, 2506, 2365, 2232, 2107, 1989, 1877, 1772, 1672, 1578, 1490, 1406, 1327, 1253, 1182, 1116, 1053, 994, 939, 886,
   836, 789, 745, 703, 664, 626, 591, 558, 527, 497, 469, 443, 418, 395, 372, 352, 332, 313, 296, 279, 263, 249, 235, 221,
   209, 197, 186, 176, 166, 157, 148, 140, 132, 124, 117, 111, 105, 99, 93, 88, 83, 78, 74, 70, 66, 62, 59, 55,
   52, 49, 47, 44, 41, 39, 37, 35, 33, 31, 29, 28, 26, 25, 23, 22, 21, 20, 18, 17, 16, 15, 14, 13},
  {3390, 3200, 3020, 2850, 2690, 2540, 2396, 2262, 2136, 2016, 1902, 1796, 1695, 1600, 1510, 1425, 1345, 1270, 1198, 1131, 1068, 1008, 951, 898,
   847, 800, 755, 712, 673, 635, 599, 566, 534, 504, 476, 449, 424, 400, 377, 356, 336, 317, 300, 283, 267, 252, 238, 224,
   212, 200, 189, 178, 168, 159, 150, 141, 133, 126, 119, 112, 106, 100, 94, 89, 84, 80, 75, 71, 67, 63, 60, 56,
   53, 50, 47, 45, 42, 40, 38, 36, 34, 32, 30, 29, 27, 26, 25, 24, 21, 20, 19, 18, 17, 16, 15, 14},
};
typedef struct {
  u16 at, orn, smp; i16 step, delta, slid, tacc; u16 ton;
  u8 ol, ll, sl, sll, po, ps;           /* lengths, loops and places in the ornament and the sample */
  u8 note, to, vol, amp, on, env, skip, nskip, sdel, scnt, gliss, onoff, ond, offd; i8 as, ns, es;
} Ch;
typedef struct {
  Ch c[3], w;                           /* w: the one which is worked on */
  u8 ay[14], newenv;                    /* newenv: the form of the envelope was written */
  u8 type, ver, tab, delay, cnt, npos, lpos, pos, nbase, nadd, edel, ecnt, mix, loops, wait;
  u16 pats, ebase, eslide, eadd; i16 enva;
  u32 size, psg;
  u8 seg[4], nseg;
  u16 orn0, ca, last;                         /* the place of the 32 bytes in cb; the last byte of the file */
  u16 ephase; u8 lev[3];                /* the Dave */
  u8 dv[16];
  char title[34], author[34];
} Mus;
#ifdef PLAYTEST
static Mus mu; static u8 cb[40];
void far_rd(u8 seg, u16 off, void *buf, u16 n);
#elif defined(HOST)
static Mus mu; static u8 cb[40];
#else
static __at (0xBC00) Mus mu;            /* behind the code of the bank (link.py knows it): fast to reach. The bank must not be loaded again while it plays */
static u8 *cb;                          /* the last 32 bytes that were read (heap: far_rd needs page 2) */
#endif
#define M (&mu)
static void miss(u16 a) { mu.ca = a & 0xFFE0; far_rd(mu.seg[a >> 14], mu.ca & 0x3FFF, cb, 32); }
static u8 gb(u16 a) {
  u16 d = a - mu.ca;
  if (d >= 32) { if (a > mu.last) return 0; miss(a); d = a & 31; }
  return cb[(u8)d];
}
static u8 *grab(u16 a, u8 n) {          /* n bytes for once: the lines keep the cache */
  if (a > mu.last) memset(cb + 32, 0, n);
  else if ((a & 0x3FFF) > 0x3FFC) { u8 i; for (i = 0; i < n; i++) cb[32 + i] = gb(a + i); }        /* over the end of a segment */
  else far_rd(mu.seg[a >> 14], a & 0x3FFF, cb + 32, n);
  return cb + 32;
}
static u16 gw(u16 a) { return gb(a) | (u16)gb(a + 1) << 8; }
static u16 freq(u8 n) { if (M->tab == 3 && n) n--; else if (M->tab == 3) return 0xCDA; return nt[M->tab == 3 ? 0 : M->tab == 2 && M->ver <= 4 ? 3 : M->tab][n]; }
static void setorn(Ch *c, u8 n) { u16 a = gw(169 + n * 2); c->ll = gb(a); c->ol = gb(a + 1); c->orn = a + 2; c->po = 0; }
static void setsmp(Ch *c, u8 n) { u16 a = gw(105 + (n & 31) * 2); c->sll = gb(a); c->sl = gb(a + 1); c->smp = a + 2; }
static void setenv_(Ch *c, u8 f) { M->ay[13] = f; M->newenv = 1; M->ebase = (u16)gb(c->at) << 8 | gb(c->at + 1); c->at += 2; c->env = 1; c->po = 0; M->eslide = 0; M->ecnt = 0; }
static void newpos(void) {
  u8 i, p = gb(201 + M->pos);
  for (i = 0; i < 3; i++) M->c[i].at = gw(M->pats + (p + i) * 2);
  M->nbase = 0;
}
static void row(Ch *c) {                /* a line of a channel */
  u8 b, g = 64, n = 0, ef[8], old = c->note; i16 os = c->slid;
  while (g--) {
    b = gb(c->at++);
    if (b >= 0xF0) { setorn(c, b & 15); setsmp(c, gb(c->at++) >> 1); c->env = 0; }
    else if (b >= 0xD1) setsmp(c, b - 0xD0);
    else if (b == 0xD0) break;
    else if (b >= 0xC1) c->vol = b - 0xC0;
    else if (b == 0xC0 || b >= 0x50 && b < 0xB0) {
      c->on = b != 0xC0; if (c->on) c->note = b - 0x50;
      c->ps = c->po = c->scnt = c->onoff = 0; c->as = c->ns = c->es = 0; c->slid = c->tacc = 0;
      break;
    }
    else if (b >= 0xB2) setenv_(c, b - 0xB1);
    else if (b == 0xB1) c->nskip = gb(c->at++);
    else if (b == 0xB0) { c->env = 0; c->po = 0; }
    else if (b >= 0x40) setorn(c, b & 15);
    else if (b >= 0x20) M->nbase = b - 0x20;
    else if (b >= 0x10) { if (b & 15) setenv_(c, b & 15); else { c->env = 0; c->po = 0; } setsmp(c, gb(c->at++) >> 1); }
    else if (b && b < 10 && n < 8) ef[n++] = b;
  }
  while (n) {                           /* the data of the effects stand in the opposite order */
    b = ef[--n];
    if (b == 1) {
      c->sdel = c->scnt = gb(c->at); c->step = gw(c->at + 1); c->at += 3; c->gliss = 1; c->onoff = 0;
      if (!c->scnt && M->ver >= 7) c->scnt = 1;
    } else if (b == 2) {
      c->gliss = 0; c->onoff = 0; c->sdel = c->scnt = gb(c->at); c->step = gw(c->at + 3); c->at += 5; if (c->step < 0) c->step = -c->step;
      c->delta = freq(c->note) - freq(old); c->to = c->note; c->note = old; if (M->ver >= 6) c->slid = os;
      if (c->delta < c->slid) c->step = -c->step;
    } else if (b == 3) c->ps = gb(c->at++);
    else if (b == 4) c->po = gb(c->at++);
    else if (b == 5) { c->ond = gb(c->at); c->offd = gb(c->at + 1); c->at += 2; c->onoff = c->ond; c->scnt = 0; c->slid = 0; }
    else if (b == 8) { M->edel = M->ecnt = gb(c->at); M->eadd = gw(c->at + 1); c->at += 3; }
    else if (b == 9) M->delay = gb(c->at++);
  }
  c->skip = c->nskip;
}
static void step(void) {                /* the 50th of a second of a channel: the one in M->w */
  u8 b0, b1, *p; i8 j;
  M->w.amp = 0; M->mix >>= 1;
  if (M->w.on) {
    p = grab(M->w.smp + ((u16)M->w.ps << 2), 4); b0 = p[0]; b1 = p[1];
    M->w.ton = *(u16 *)(p + 2) + M->w.tacc; if (b1 & 0x40) M->w.tacc = M->w.ton;
    j = M->w.note; if (M->w.ol > 1 || M->w.orn != M->orn0) j += *grab(M->w.orn + M->w.po, 1); if (j < 0) j = 0; else if (j > 95) j = 95;
    M->w.ton = (M->w.ton + M->w.slid + freq(j)) & 0xFFF;
    if (M->w.scnt && !--M->w.scnt) {
      M->w.slid += M->w.step; M->w.scnt = M->w.sdel;
      if (!M->w.gliss && (M->w.step < 0 ? M->w.slid <= M->w.delta : M->w.slid >= M->w.delta)) { M->w.note = M->w.to; M->w.scnt = 0; M->w.slid = 0; }
    }
    if (b0 & 0x80) { if (b0 & 0x40) { if (M->w.as < 15) M->w.as++; } else if (M->w.as > -15) M->w.as--; }
    j = (b1 & 15) + M->w.as; if (j < 0) j = 0; else if (j > 15) j = 15;
    /* the tables of the volumes: 3.5 rounds, the older ones do not */
    if (M->w.vol == 15) M->w.amp = j;
    else M->w.amp = M->ver > 4 ? (u8)(((u16)(M->w.vol * 17 + (M->w.vol > 7)) * j + 128) >> 8) : M->w.vol ? (u8)((M->w.vol + 1) * j >> 4) : 0;
    if (!(b0 & 1) && M->w.env) M->w.amp |= 16;
    if (b1 & 0x80) { j = (b0 & 0x20 ? b0 >> 1 | 0xF0 : b0 >> 1 & 15); j += M->w.es; if (b1 & 0x20) M->w.es = j; M->enva += j; }
    else { M->nadd = (b0 >> 1 & 31) + M->w.ns; if (b1 & 0x20) M->w.ns = M->nadd; }
    M->mix |= b1 >> 2 & 0x24;
    if (++M->w.ps >= M->w.sl) M->w.ps = M->w.sll;
    if (++M->w.po >= M->w.ol) M->w.po = M->w.ll;
  }
  if (M->w.onoff && !--M->w.onoff) { M->w.on = !M->w.on; M->w.onoff = M->w.on ? M->w.ond : M->w.offd; }
}
static void tick3(void) {
  u8 i; Ch *c; u16 e;
  if (!--M->cnt) {
    for (i = 0, c = M->c; i < 3; i++, c++) if (!--c->skip) {
      if (!i && !gb(c->at)) { if (++M->pos >= M->npos) { M->pos = M->lpos; M->loops++; } newpos(); }
      row(c);
    }
    M->cnt = M->delay;
  }
  M->enva = 0; M->mix = 0;
  for (i = 0, c = M->c; i < 3; i++, c++) { M->w = *c; step(); *c = M->w; *(u16 *)(M->ay + i * 2) = M->w.ton; M->ay[8 + i] = M->w.amp; }
  M->ay[6] = M->nbase + M->nadd & 31; M->ay[7] = M->mix;
  e = M->ebase + M->enva + M->eslide; M->ay[11] = (u8)e; M->ay[12] = e >> 8;
  if (M->ecnt && !--M->ecnt) { M->ecnt = M->edel; M->eslide += M->eadd; }
}
static u8 g4(void) {                    /* the next byte of a PSG file (that may be longer than 64 KB) */
  u16 a = (u16)M->psg, b = a & 0xFFE0;
  if (M->psg >= M->size) return 0xFD;
  if (b != M->ca) miss(a);
  M->psg++; return cb[a & 31];
}
static void tickp(void) {
  u8 r;
  if (M->wait) { M->wait--; return; }
  for (;;) {
    r = g4();
    if (r == 0xFF) return;
    if (r == 0xFE) { M->wait = g4() * 4; if (M->wait) M->wait--; return; }
    if (r == 0xFD) { M->loops++; M->psg = 16; return; }
    if (r < 14) { M->ay[r] = g4(); if (r == 13) M->newenv = 1; } else g4();
  }
}
/* 0: it is a music */
static u8 start(void) {
  u8 i, j; Ch *c; char *p; u16 a;
  M->last = (u16)(M->size - 1); miss(0);
  M->title[0] = M->author[0] = 0; M->loops = 0; M->ephase = 0; memset(M->ay, 0, 14); M->ay[7] = 0x3F;
  if (!memcmp(cb, "PSG\032", 4)) { M->type = 1; M->psg = 16; M->wait = 0; return 0; }
  if (memcmp(cb, "ProTracker 3.", 13) && memcmp(cb, "Vortex Tracker", 14)) return 1;
  M->type = 0; i = gb(13); M->ver = i >= '0' && i <= '9' ? i - '0' : 6;
  for (j = 0, p = M->title, a = 30; j < 2; j++, p = M->author, a = 66) {
    for (i = 0; i < 32; i++) { p[i] = gb(a + i); if (p[i] < 32 || p[i] > 126) p[i] = ' '; }
    while (i && p[i - 1] == ' ') i--;
    p[i] = 0;
  }
  M->tab = gb(99) & 3; M->delay = gb(100); M->lpos = gb(102); M->pats = gw(103); M->cnt = 1; M->pos = 0;
  for (i = 0; i < 255 && gb(201 + i) != 255; i++) ;
  M->npos = i; if (!i || M->size < 210) return 1;
  M->nadd = M->ecnt = M->edel = 0; M->ebase = M->eslide = M->eadd = 0;
  for (i = 0, c = M->c; i < 3; i++, c++) { memset(c, 0, sizeof(Ch)); setorn(c, 0); setsmp(c, 1); c->vol = 15; c->skip = c->nskip = 1; }
  M->orn0 = gb(M->c[0].orn) ? 0 : M->c[0].orn;
  newpos();
  return 0;
}
/* The AY divides 1773400 / 16, the Dave 125000: a period of the AY is 1.128 of the Dave. The noise of the Dave has its own clock of 31 kHz
   or a channel which has nothing else to do. The Dave has no envelopes: slow ones are played by the volume, fast ones (the buzzing
   basses) are a tone of that frequency */
static const u8 vt[16] = { 0, 1, 1, 2, 3, 4, 5, 9, 11, 17, 22, 28, 36, 43, 53, 63 };
static u8 envlev(u16 ep) {              /* a slow envelope: its level now, and a step */
  u8 sh = M->ay[13] & 15, ev, v; u16 k = M->ephase >> 4, n;
  v = k & 15;
  if (k < 16) ev = sh & 4 ? v : 15 - v;
  else if (sh < 8 || sh == 9 || sh == 15) ev = 0;
  else if (sh == 11 || sh == 13) ev = 15;
  else ev = (sh == 8) || (sh == 10 && !(k & 16)) || (sh == 14 && (k & 16)) ? 15 - v : v;
  n = ep < 70 ? 512 : 35472u / ep;
  k = M->ephase + n; if (k >= 1024) k = 512 | k & 511;
  M->ephase = k;
  return ev;
}
static u8 m_, no_, nr_, nc_, bz_, ev_;
static u16 ep_;
/* the channel i: left and right are the volumes at level v */
#define CHAN(i, L, R) \
  { u16 n = *(u16 *)(M->ay + i * 2); u8 a = M->ay[8 + i], v; \
    if (a & 16) { \
      if (bz_) { a = 13; if (m_ & 1) { n = ep_ << 4; if (M->ay[13] & 2) n <<= 1; if (n < 4096) m_ &= 0xFE; } } \
      else a = ev_; \
    } \
    v = vt[a & 15]; \
    if (v && !(m_ & 8)) { a = L; if (a > no_) no_ = a; a = R; if (a > nr_) nr_ = a; } \
    M->lev[i] = v; \
    if (m_ & 1) { if (!(m_ & 8)) { if (!nc_ && M->ay[6] > 4) { nc_ = i + 1; n = M->ay[6] & 31; } } else M->lev[i] = 0; v = 0; } \
    else if (n < 8) v = 0; \
    M->dv[8 + i] = L; M->dv[12 + i] = R; \
    a = n >> 8; if (v || nc_ == i + 1) { n += (n >> 3) + (a >> 1) + (a & 1) - 1; if (n > 4095) n = 4095; *(u16 *)(M->dv + i * 2) = n; } \
    m_ >>= 1; }
static void dave(void) {                /* ay[] to dv[] */
  m_ = M->ay[7]; no_ = nr_ = nc_ = 0;
  if (M->newenv) { M->newenv = 0; M->ephase = 0; }
  if ((M->ay[8] | M->ay[9] | M->ay[10]) & 16) {
    ep_ = *(u16 *)(M->ay + 11); if (!ep_) ep_ = 1;
    bz_ = (M->ay[13] & 9) == 8 && ep_ < (M->ay[13] & 2 ? 139 : 278);
    if (!bz_) ev_ = envlev(ep_);
  }
  CHAN(0, v, v >> 1)
  CHAN(1, v - (v >> 2), v - (v >> 2))
  CHAN(2, v >> 1, v)
  M->dv[6] = nc_; M->dv[11] = no_; M->dv[15] = nr_;
}
#ifndef PLAYTEST
#ifdef HOST
/* on the PC: the registers of the other musics, a line for each frame (test/mkmus.py) */
i16 c_play(i16 n, char **v) {
  u8 r[15], t[70], i; u16 f; Ent e;
  (void)start; (void)tick3; (void)tickp; (void)dave;
  if (n < 2 || fs_stat(v[1], &e)) return 1;
  i = mx_open(v[1], e.size, (char *)t); if (i) { outs("error "); outn(i); nl(); return i; }
  outs((char *)t); outc('|'); outs((char *)t + 34); nl();
  memset(r, 0, 15);
  for (f = 0; f < 12000; f++) {
    if (mx_tick(r)) break;
    for (i = 0; i < 15; i++) { outc("0123456789abcdef"[r[i] >> 4]); outc("0123456789abcdef"[r[i] & 15]); } nl();
  }
  mx_close(); return 0;
}
#else
static void ports(u8 *d) __naked {      /* A0h-AFh, but not A7h: the interrupts of the EXOS are set there */
  (void)d;
  __asm
	ld	bc, #0x10A0
1$:	ld	a, c
	cp	#0xA7
	ld	a, (hl)
	inc	hl
	jr	z, 2$
	out	(c), a
2$:	inc	c
	djnz	1$
	ret
  __endasm;
}
void hal_wait(void); u8 seg_slow(u8 s);
void viz_init(void); u8 viz_next(cc *t, cc *a, u16 sec); void viz_off(void); void viz_head(cc *t, cc *a); void viz_time(u16 sec); void viz(u8 *dv, u8 *lev);   /* viz.c */
/* The video interrupt comes 50 times in a second, and the one of the clock once. When a frame took too long, the next ones follow at once:
   the music keeps its time */
extern volatile u8 icnt; void isr(void);
static u8 os, done, vw_;
static void usr(u16 a) { __asm__("di"); far_wr(0xFF, 0x3FED, &a, 2); __asm__("ei"); done = icnt; far_rd(0xFF, 0x3FF0, &os, 1); }
static void frame(void) {
  u8 s;
  for (;;) {
    far_rd(0xFF, 0x3FF0, &s, 1); if (s != os) { os = s; done++; }
    if ((i8)(icnt - done) > 0) break;
    hal_wait();
  }
  done++;
}
static void bar(u8 v) { u8 i; for (i = 0; i < 12; i++) outc(v > i * 5 ? '=' : ' '); }
static void head(cc *f) { outs(M->title[0] ? M->title : f); if (M->author[0]) { outs(" - "); outs(M->author); } nl(); }
static u8 load(cc *f, u32 size) {
  i16 h = fs_open(f, 0); u8 s, i; i16 k;
  if (h < 0) return 1;
  M->size = size;
  for (i = 0; (u32)i << 14 < size; i++) {
    if (i < M->nseg) s = M->seg[i];     /* from the tune before: at 128 KB there is no other */
    else {
      s = (u8)seg_get(); if (!s) s = seg_force();
      if (!s) { fs_close((u8)h); return 2; }
      if (!i) s = seg_slow(s);
      M->seg[M->nseg++] = s;
    }
    fs_seg = s; k = fs_read((u8)h, (void *)0x4000, 16384); fs_seg = 0;
    if (k < 0) { fs_close((u8)h); return 1; }
  }
  fs_close((u8)h); return 0;
}
static void drop(void) { while (M->nseg) seg_put(M->seg[--M->nseg]); }
/* for compose (comp.c): a tune that is ready in the segment sg. 1: it is none */
u8 ply_on(u8 sg, u16 size); void ply_tick(u8 *lev); void ply_off(void);
void BANKED(ply_pre)(void) { }           /* (the bank comes into the memory before the first note) */
u8 BANKED(ply_on)(u8 sg, u16 size) {
  viz_init(); cb = xm(110); memset(M, 0, sizeof(mu)); M->nseg = 1; M->seg[0] = sg; M->size = size;
  if (start()) { xf(cb); return 1; }
  M->psg = 0; usr((u16)isr); con_brk(); return 0;
}
void BANKED(ply_tick)(u8 *lev) {        /* a 50th of a second */
  frame(); ports(M->dv); tick3(); dave(); memcpy(lev, M->lev, 3);
  if (++M->wait == 50) { M->wait = 0; M->psg++; }
  if (vw_) { if (M->wait < 5) viz_time((u16)M->psg); else if (M->cnt != M->delay) viz(M->dv, M->lev); }
}
void BANKED(ply_off)(void) { usr(0); memset(M->dv, 0, 16); ports(M->dv); if (vw_) viz_off(); vw_ = 0; xf(cb); }
u8 BANKED(ply_view)(char *t) { memset(M->dv + 8, 0, 8); ports(M->dv); vw_ = viz_next(t, "", (u16)M->psg); done = icnt; return vw_; }
void BANKED(ply_run)(u8 sg, u16 size) { /* at 128 KB: until a key is pressed */
  u8 l[3]; i16 c;
  if (ply_on(sg, size)) return;
  do { ply_tick(l); c = con_poll(); } while (!intr && c != ' ' && c != 27 && c != 13);
  intr = 0; ply_off();
}
i16 BANKED(c_play)(i16 n, char **v) {   /* play [-l] [-v] [-z] file ... */
  i16 i = 1, st = 0, c; Vec l; u8 loop = 0, mix = 0, r, f, what, vw = 0, want = 0, brk = 0; u16 sec; Ent *e;
  for (; i < n && v[i][0] == '-'; i++) if (eq(v[i], "-l")) loop = 1; else if (eq(v[i], "-z")) mix = 1; else if (eq(v[i], "-v")) want = 1; else i = n;
  if (i >= n) { errs("usage", v[0], "[-l] [-v] [-z] music ...   (.pt3 .psg .ym .vtx .stc .ay .wav .epa, a list: .m3u)"); return 2; }
  st = m3u(v + i, n - i, &l, mix); i = 0; n = l.n;
  if (n == 1 && loop) loop = 2;         /* one tune again and again, or the whole list */
  viz_init(); cb = xm(110);        /* (32 of the tune, 8 for grab, then the title of mx_open and the registers of mx_tick) */
  e = xm(sizeof(Ent)); con_flush(); scr_cur(0);        /* (its bank must be here before the music starts) */
  M->nseg = 0;
  while (i < n && !brk) {              /* (no text may be written while a picture is shown: at 128 KB the bank of the screen gave its memory for it) */
    char *f_ = l.v[i];
    c = 0;
    if (fs_stat(f_, e) || e->attr & A_DIR) { viz_off(); vw = 0; errfs(v[0], f_); st = 1; i++; continue; }
    if (extis(f_, ".wav") || extis(f_, ".epa")) {      /* no music: the sound itself */
      if (vw) { viz_off(); vw = 0; want = 1; }
      drop(); outs(f_); outs(tty(1) ? "   ESC stop, < > another\n" : "\n"); con_flush();
      r = wav_play(f_, e->size); viz_init(); M->nseg = 0;       /* (this bank may have been away) */
      if (r && r < 16) { snd_err(v[0], f_, r); st = 1; }
      if (r == 16) break;
      if (r == 17 && i) i--; else i++;
      if (i == n && loop && !st) i = 0;
      continue;
    }
    if (extis(f_, ".pt3") || extis(f_, ".psg")) {
      r = e->size > 65536 ? 3 : e->size < 16 ? 4 : load(f_, e->size);
      if (!r && start()) r = 4;
    } else {
      if (vw) { viz_off(); vw = 0; want = 1; }        /* (its memory may be needed, and this bank too) */
      drop(); hal_meminfo(cb); r = e->size < 16 ? 4 : cb[5] < 12 ? 2 : mx_open(f_, e->size, (char *)cb + 40);
      viz_init(); memset(M, 0, sizeof(mu)); M->type = 2; M->ay[7] = 0x3F;
      strcpy(M->title, (char *)cb + 40); strcpy(M->author, (char *)cb + 74);
    }
    if (r) {
      viz_off(); vw = 0;
      snd_err(v[0], f_, r);
      st = 1; c = 0;
    } else {
      if (!vw) head(f_);
      sec = 0; f = 0; what = 0; c = -1;
      if (want) { want = 0; con_flush(); vw = viz_next(M->title[0] ? M->title : f_, M->author, 0); }
      else { viz_head(M->title[0] ? M->title : f_, M->author); viz_time(0); }
      usr((u16)isr);
      for (;;) {
        frame(); ports(M->dv);
        if (!M->type) tick3(); else if (M->type == 1) tickp(); else { M->loops += mx_tick(cb + 40); memcpy(M->ay, cb + 40, 14); M->newenv |= cb[54]; }
        dave();
        if (M->loops && loop < 2) break;
        if (++f == 50) { f = 0; sec++; }
        /* one small thing at a time, and not in the frame of a new line: all must be ready before the next interrupt */
        if (vw) {
          if (f < 5) viz_time(sec); else if (f & 7) { if (M->type || M->cnt != M->delay) viz(M->dv, M->lev); } else c = con_poll();
        }
        else if (M->type || M->cnt != M->delay) switch (what++) {
          case 0: if (!tty(1)) { what = 7; c = con_poll(); break; } outc('\r'); if (sec < 600) outc(' '); outn(sec / 60); outc(':'); outc('0' + sec % 60 / 10); outc('0' + sec % 10); con_flush(); break;
          case 2: outs("  A "); bar(M->lev[0]); con_flush(); break;
          case 4: outs("  B "); bar(M->lev[1]); con_flush(); break;
          case 6: outs("  C "); bar(M->lev[2]); con_flush(); break;
          case 7: what = 0; break;
          case 5: case 1:
          c = con_poll();
        }
        if (c >= 0) {
          if (c == ' ') { memset(M->dv + 8, 0, 8); ports(M->dv); do c = con_poll(); while (c < 0 && !intr); done = icnt; if (c == ' ') c = -1; }
          if (c == 'v' || c == 'V' || c == 9) {
            memset(M->dv + 8, 0, 8); ports(M->dv); vw = viz_next(M->title[0] ? M->title : f_, M->author, sec); if (!vw) { nl(); head(f_); } done = icnt; c = -1; what = 0;
          }
        }
        if (c >= 0 || intr) break;
      }
      usr(0); memset(M->dv, 0, 16); ports(M->dv);
      brk = intr; intr = 0;             /* (else the first output would leave the function) */
      if (!vw && tty(1)) nl();
      if (M->type == 2) mx_close();
    }
    if (c == 27 || c == 'q') break;
    if ((c == 0xB8 || c == 0xB0) && i) i--; else i++;
    if (i == n && loop && !st) i = 0;
  }
  viz_off(); drop();
  xf(cb); xf(e); vec_free(&l);
  return st;
}
#endif
#endif
