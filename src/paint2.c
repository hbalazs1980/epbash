/* paint, the other half: the screen, the files, mixing colours, blocks, letters, the help */
#include "sh.h"
#ifdef HOST
i16 c_paint(i16 n, char **v) { (void)n; (void)v; return 0; }
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg; extern u16 vb;
#include "vid.h"
#include "paint.h"
static cc *say(cc *m) { return strcpy(w->msg, m); }     /* (the text of this bank is not seen from the other one) */
#define stat(m) p_stat(say(m))
static u8 ln_;                          /* rows of points for paint.c, up to 32 in a call: at 128 KB the two banks may take each other's place */
static void hf(void) { if (ln_) p_hls(ln_); ln_ = 0; }
static void hl(i16 y, i16 a, i16 b) { i16 *p = (i16 *)w->q + ln_ * 3; p[0] = y << 4 | w->col; p[1] = a; p[2] = b; if (++ln_ == 32) hf(); }
static u8 gp(i16 x, i16 y) {            /* the colour of a point */
  u16 ad = w->row[y] + ((u16)x >> w->sh); u8 b, m = w->mk[(u8)x & w->pb], c;
  { MAP(ad); b = *PT(ad); UNMAP; }
  if (w->at) { u16 aa = w->ar[y] + ((u16)x >> 3); { MAP(aa); c = *PT(aa); UNMAP; } return b & m ? c & 15 : c >> 4; }
  b &= m; for (c = 0; (w->fb[c] & m) != b; c++) ;
  return c;
}
static void lcol(u16 y, u8 *t) { u16 a = w->tab + (y << 4); far_rd(vs[0], a, t, 16); }  /* a line of the table */
static char *num(char *p, u16 v) { ltoa10(v, p); return p + strlen(p); }
/* ---- colours */
static u8 rgb(u8 r, u8 g, u8 b) {
  return (r & 4) >> 2 | (r & 2) << 2 | (r & 1) << 6 | (g & 4) >> 1 | (g & 2) << 3 | (g & 1) << 7 | (b & 2) << 1 | (b & 1) << 5;
}
static void setc(u16 y, u16 y1, u8 i, u8 v) { u8 *p; for (; y <= y1; y++) { MAP(w->vad); p = PT(w->tab) + (y << 4) + 8 + i; *p = v; UNMAP; } }
static i16 wkey(void) { i16 c; do { hal_wait(); con_brk(); if (intr) { intr = 0; return 27; } c = con_poll(); } while (c < 0); return c; }
void BANKED(p_mix)(u8 one) {               /* k: a colour of all the lines, K: of this line only */
  u8 g[16], v, c[3], s = 0, i, ob = w->bias, *old; i16 k; u16 y; char *p;
  i = w->col; lcol(w->cy, g); v = i < w->np ? g[8 + i] : 0;
  if (i >= w->np) {
    for (;;) {
      p = w->s; strcpy(p, "The colours 8-15: group "); p = num(p + 24, w->bias); strcpy(p, " of 32 (UP DOWN)"); p_stat(w->s);
      k = wkey(); if (k == 0xB0 || k == 0xBC) w->bias = w->bias + 1 & 31; else if (k == 0xB4 || k == 0xB8) w->bias = w->bias - 1 & 31; else { if (k == 27) w->bias = ob; else w->chg = 1; P_BIAS = w->bias; return; }
      P_BIAS = w->bias;
    }
  }
  old = xm(w->ph); for (y = 0; y < w->ph; y++) far_rd(vs[0], w->tab + (y << 4) + 8 + i, old + y, 1);
  c[0] = (v & 1) << 2 | v >> 2 & 2 | v >> 6 & 1; c[1] = (v & 2) << 1 | v >> 3 & 2 | v >> 7; c[2] = v >> 1 & 2 | v >> 5 & 1;
  for (;;) {
    static cc *const cn[] = { "red ", "green ", "blue " }; u8 j;
    p = w->s; for (j = 0; j < 3; j++) { *p++ = j == s ? '>' : ' '; strcpy(p, cn[j]); p = num(p + strlen(p), c[j]); *p++ = j == s ? '<' : ' '; *p++ = ' '; }
    strcpy(p, "arrows, ENTER"); p_stat(w->s);
    k = wkey();
    if (k == 0xB8) s = s ? s - 1 : 2; else if (k == 0xBC) s = s == 2 ? 0 : s + 1;
    else if (k == 0xB0) { if (c[s] < (s == 2 ? 3 : 7)) c[s]++; } else if (k == 0xB4) { if (c[s]) c[s]--; }
    else if (k == 13 || k == ' ') { w->chg = 1; break; } else if (k == 27) break;
    v = rgb(c[0], c[1], c[2]); setc(one ? w->cy : 0, one ? w->cy : w->ph - 1, i, v); p_swat();
  }
  if (k == 27) for (y = 0; y < w->ph; y++) setc(y, y, i, old[y]);     /* (every line may have had its own) */
  xf(old);
}
void BANKED(p_letters)(char *s) {          /* a brush of 4 or more: twice as big */
  u8 y, i, b, g[9], k = w->br > 3 ? 2 : 1, j, l; i16 x = w->cx;
  for (; *s && x < (i16)w->pw; s++, x += 8 * k) for (fontc((u8)*s, g), y = 0; y < 9; y++) {
    for (b = g[y], i = 0; b; i++, b <<= 1) if (b & 128) { l = i; while (b & 128) { b <<= 1; i++; } for (j = 0; j < k; j++) hl(w->cy + y * k + j, x + l * k, x + i * k - 1); if (!b) break; }
  }
  hf(); w->cx = x < (i16)w->pw ? x : w->pw - 1;
}
/* ---- a block: a byte for every point */
cc *BANKED(p_cut)(void) {
  i16 x, y, x0 = w->ax, x1 = w->cx, y0 = w->ay, y1 = w->cy; u8 *b; u16 o = 0;
  if (x0 > x1) { x = x0; x0 = x1; x1 = x; } if (y0 > y1) { y = y0; y0 = y1; y1 = y; }
  w->bn = 0; if ((u32)(x1 - x0 + 1) * (u16)(y1 - y0 + 1) > 16384) return say("It is too big (16384 points at most)");
  if (!w->bseg && !(w->bseg = (u8)seg_mc())) return say("Not enough memory for this");
  w->bw = x1 - x0 + 1; w->bh = y1 - y0 + 1; b = xm(w->bw);
  for (y = y0; y <= y1; y++) { for (x = 0; x < (i16)w->bw; x++) b[x] = gp(x0 + x, y); far_wr(w->bseg, o, b, w->bw); o += w->bw; }
  xf(b); w->bn = o; w->cx = x0; w->cy = y0; return 0;
}
void BANKED(p_putb)(void) {
  u8 *b = xm(w->bw), c, o = w->col; u16 y, x, z, a = 0;
  for (y = 0; y < w->bh; y++, a += w->bw) {
    far_rd(w->bseg, a, b, w->bw);
    for (x = 0; x < w->bw; x = z) { c = b[x]; for (z = x; z < w->bw && b[z] == c; z++) ; w->col = c; if (c || !w->hole) hl(w->cy + y, w->cx + x, w->cx + z - 1); }
  }
  w->col = o; hf(); xf(b);
}
void BANKED(p_flip)(u8 v) {                /* the block: x to the other side, y upside down */
  u8 *a = xm(w->bw), *b = xm(w->bw), t; u16 y, i, j, n = w->bw, e = w->bn - n, o = 0;
  if (!v) for (y = 0; y < w->bh; y++, o += n) { far_rd(w->bseg, o, a, n); for (i = 0, j = n - 1; i < j; i++, j--) { t = a[i]; a[i] = a[j]; a[j] = t; } far_wr(w->bseg, o, a, n); }
  else for (; o < e; o += n, e -= n) { far_rd(w->bseg, o, a, n); far_rd(w->bseg, e, b, n); far_wr(w->bseg, o, b, n); far_wr(w->bseg, e, a, n); }
  xf(a); xf(b);
}
/* ---- files */
static u8 *fb_; static u16 fn_; static u8 fe_;
static void wr(u8 h, u8 *d, u16 n) { while (n--) { fb_[fn_++] = *d++; if (fn_ == 512) { if (fs_write(h, fb_, 512) != 512) fe_ = 1; fn_ = 0; } } }
cc *BANKED(p_save)(void) {
  char *d, *t, *f = w->file; u8 g[18], y1; u16 y; i16 h; u8 pr = 0;
  if (!*f) { if (p_ask(say("File name: "), f, 60) || !*f) { *f = 0; return say("Not saved"); } }
  if (!strchr(basen(f), '.')) strcat(f, ".pic");
  if (newdir(f, 2)) { char b[4]; strcpy(b, "y"); if (p_ask(say("No such directory. Create it (y/n)? "), b, 1) || lo((u8)*b) != 'y' || newdir(f, 3)) { *f = 0; return say("Not saved"); } }
  stat("Saving...");
  d = sdup(f); *((char *)basen(d)) = 0; t = *d ? joinpath(d, "paint0.tmp") : sdup("paint0.tmp"); xf(d);     /* (the old one stays until the new one is ready) */
  h = fs_open(t, 1); if (h < 0) { xf(t); return say("It cannot be written there"); }
  fb_ = xm(512); fn_ = fe_ = 0;
  for (y = 1; y < w->ph; y++) { lcol(y, g); lcol(y - 1, w->t); if (memcmp(g + 8, w->t + 8, w->np)) { pr = 1; break; } }
  memset(g, 0, 18); g[1] = 'I'; g[4] = pr; g[6] = (u8)w->ph; g[7] = w->ph >> 8; g[8] = w->cw; g[9] = w->bord; g[11] = 1; g[16] = w->m; g[17] = w->bias;
  wr((u8)h, g, w->at || w->np == 8 ? 18 : 17);
  for (y = 0; y < (pr ? w->ph : 1); y++) { lcol(y, g); wr((u8)h, g + 8, w->np); }
  for (y1 = !w->at; y1 < 2; y1++) for (y = 0; y < w->ph; y++) { u16 a = y1 ? w->row[y] : w->ar[y]; far_rd(SEG(a), a & 0x3FFF, w->t, w->rb); wr((u8)h, w->t, w->rb); }
  if (fn_ && fs_write((u8)h, fb_, fn_) != (i16)fn_) fe_ = 1;
  xf(fb_); if (fs_close((u8)h)) fe_ = 1;
  if (fe_) { fs_unlink(t); xf(t); return say("Write error (is the disk full?)"); }
  fs_unlink(f); d = sdup(basen(f)); y1 = fs_rename(t, d); xf(d); xf(t);
  if (y1) return say("It is in paint0.tmp, the name is not good");
  w->chg = 0; return say("Saved");
}
static u16 pn2; static u8 *rb_; static u16 rn_;
static void rd(u8 h, u8 *d, u16 n) {    /* (a call of EXDOS takes long: 512 bytes at once) */
  while (n--) { if (pn2 == rn_) { i16 k = fs_read(h, rb_, 512); rn_ = k > 0 ? k : 0; pn2 = 0; if (!rn_) { memset(d, 0, n + 1); return; } } *d++ = rb_[pn2++]; }
}
/* ---- the screen */
static u16 vo; static u8 pv;
static u8 place(u16 *r) {
  u16 k = (vb & 0x3FFF) - 128, l, y; u8 n = w->rb, v;
  for (y = 0; y < w->ph; y++) {
again:
    v = vs[pv]; l = 16384; if (v == 0xFE && fe && vo < k + 128) { if (vo + n <= k) l = k; else vo = k + 128; }
    if (vo + n > l) { if (++pv == nv && (nv == 3 || vget(nv + 1))) return 1; vo = 0; goto again; }
    r[y] = (u16)(v & 3) << 14 | vo; vo += n;
  }
  return 0;
}
static void bar(u8 lines, u8 m, u16 a, u16 b) { memset(lp, 0, 16); lp[0] = -lines; lp[1] = m; lp[2] = 8; lp[3] = 54; *(u16 *)(lp + 4) = w->vad | a; *(u16 *)(lp + 6) = w->vad | b; lp[9] = rgb(5, 6, 3); lput(); }
static cc *setup(u8 h, u8 pr) {         /* the video memory, the table; h: the file, or 255: an empty picture */
  static const u8 c16[8] = { 0, 255, 0x49, 0x92, 0x24, 0xDB, 0xB6, 0x6D }; u16 y, tot; u8 i, x, *t;
  x = w->at ? 2 : 1; i = (u8)(((u32)w->rb * x * w->ph + 8000) >> 14) + 1;
  if (i > 3 || vget(i)) return "not enough video memory";
  if (vs[0] == 0xFE) { vs[0] = vs[nv - 1]; vs[nv - 1] = 0xFE; }
  w->v0 = vs[0]; w->vad = (u16)(vs[0] & 3) << 14;
  w->hint = w->ph <= 220; tot = w->ph + 24 + (w->hint ? 10 : 0); y = w->hint ? 262 : 286; w->mr = tot + 12 > y ? 0 : ((u8)((y - tot) >> 2) - 1) | 1; if (w->mr > 9) w->mr = 9;
  tot += w->mr << 2; la = 0; sync(tot, 0); w->tab = la;
  t = xm(16);
  for (y = 0; y < w->ph; y++) {
    if (h != 255) { if (!y || (pr && !(y % pr))) { memset(t, 0, 8); if (w->np) rd(h, t, w->np); } } else if (!y) memcpy(t, c16, 8);
    memset(lp, 0, 16); lp[0] = 255; lp[1] = w->m & 0xFE; lp[2] = 31 - (w->cw >> 1); lp[3] = lp[2] + w->cw; memcpy(lp + 8, t, 8); lput();
  }
  xf(t); lpb(2, 0x12, 63, 0); w->mtab = la; vo = la + (w->mr + 9) * 16;
  y = w->at ? BW : 2 * BW; w->mbuf = vo; vo += w->mr * y; w->pbuf = vo; vo += w->at ? 8 * BW : BW; w->sbuf = vo; vo += y; w->kbuf = vo; vo += BW; w->txt = vo; vo += 9 * BW; w->tx2 = vo; vo += 9 * BW;
  memset(w->t, 0xF0, BW); for (i = 0; i < (w->at ? 8 : 1); i++) far_wr(vs[0], w->pbuf + i * BW, w->t, BW);     /* (the lines of a bar have the same colours, but points of their own) */
  for (i = 0; i < w->mr; i++) bar(4, w->m & 0xEE, w->mbuf + i * y, w->pbuf);
  lpb(2, 0x12, 63, 0); w->stab = la; bar(8, w->m & 0xEE, w->sbuf, w->pbuf); bar(2, 0x0E, w->kbuf, 0); lpb(1, 0x12, 63, 0); bar(9, 0x1E, w->txt, 0);
  if (w->hint) { lpb(1, 0x12, 63, 0); bar(9, 0x1E, w->tx2, 0); far_rd(vs[0], la - 16, lp, 16); lp[9] = rgb(2, 5, 3); la -= 16; lput(); }
  w->tend = la; pv = 0;
  if ((w->at && place(w->ar)) || place(w->row)) return "not enough video memory";
  for (y = 0; y < w->ph; y++) { u16 a[2]; a[0] = w->at ? w->ar[y] : w->row[y]; a[1] = w->at ? w->row[y] : 0; far_wr(vs[0], w->tab + (y << 4) + 4, a, 4); }
  memset(w->t, 0, 2 * BW); y = w->at ? BW : 2 * BW; far_wr(vs[0], w->sbuf, w->t, y); far_wr(vs[0], w->kbuf, w->t, BW); for (i = 0; i < w->mr; i++) far_wr(vs[0], w->mbuf + i * y, w->t, y);
  if (w->at) memset(w->t, 1, w->rb);
  for (y = 0; y < w->ph; y++) { u8 *q = w->t + (w->at ? w->rb : 0); if (w->at) far_wr(SEG(w->ar[y]), w->ar[y] & 0x3FFF, w->t, w->rb); far_wr(SEG(w->row[y]), w->row[y] & 0x3FFF, q, w->rb); }
  p_text(w->txt, say("")); p_text(w->tx2, say("F1 help SPACE draws F2 saves ESC ends U undo"));
  lptend(w->bias, w->bord);
  if (h != 255) for (x = !w->at; x < 2; x++) for (y = 0; y < w->ph; y++) { u16 a = x ? w->row[y] : w->ar[y]; rd(h, w->t, w->rb); far_wr(SEG(a), a & 0x3FFF, w->t, w->rb); }
  return 0;
}
static u8 mode(u8 m) {                  /* what belongs to the mode; 1: not for us */
  u8 i, k = m >> 5 & 3;
  w->m = m; w->at = (m & 14) == 4; if (!w->at && ((m & 14) != 2 || k == 3)) return 1;
  w->sh = w->at ? 3 : 3 - k; w->pb = (1 << w->sh) - 1; w->comp = w->at || k == 2 ? 16 : k ? 4 : 2; w->np = w->comp == 16 ? 8 : w->comp; w->rb = w->at ? w->cw : w->cw << 1; w->pw = (u16)w->rb << w->sh;
  for (i = 0; i < 16; i++) w->fb[i] = w->comp == 2 || w->at ? i ? 255 : 0 : w->comp == 4 ? (i & 1 ? 0xF0 : 0) | (i & 2 ? 0x0F : 0) : (i & 1 ? 0xC0 : 0) | (i & 2 ? 0x0C : 0) | (i & 4 ? 0x30 : 0) | (i & 8 ? 3 : 0);
  for (i = 0; i <= w->pb; i++) w->mk[i] = (w->sh == 3 ? 0x80 : w->sh == 2 ? 0x88 : 0xAA) >> i;
  { u8 a = 0, b = 0; for (i = 0; i <= w->pb; i++) { a |= w->mk[i]; w->me[i] = a; b |= w->mk[w->pb - i]; w->ms[w->pb - i] = b; } }
  return 0;
}
void BANKED(p_help)(void) {
  static cc *const h[] = { "arrows move, with SHIFT by 8; SPACE draws", "D draw  L line  R rectangle  C circle (at two", "corners SPACE); SHIFT+R, SHIFT+C: full ones", "F fill  S spray  T text (big: brush 4 or more)", "1-8 brush    , . colours    I colour from here",
    "G cut out, then SPACE puts it down (V: again)", "X Y turn it over   O its colour 0 is a hole", "K mixes this colour, SHIFT+K in this line only", "U undo, again: redo   N clears everything", "F2 save   F3 save with another name   ESC end" };
  u8 i;
  for (i = 0; i < 10; i++) { stat(h[i]); if (w->hint) p_text(w->tx2, say(i < 9 ? h[i + 1] : "")); if (wkey() == 27) break; if (w->hint) i++; }
  if (w->hint) p_text(w->tx2, say("F1 help SPACE draws F2 saves ESC ends U undo"));
}
i16 BANKED(c_paint)(i16 n, char **v) {  /* paint [-2 -4 -8 -16] [-s WxH] [file.pic] */
  i16 i, h = -1; u8 m = 0x52, k, pr = 0, *g; u16 x = 160, y = 200; cc *e = 0; char *p; Str *hs;
  for (i = 1; i < n && v[i][0] == '-'; i++) {
    p = v[i] + 1;
    if (eq(p, "2")) m = 0x12, x = 320; else if (eq(p, "4")) m = 0x32, x = 320; else if (eq(p, "8")) m = 0x14, x = 320; else if (eq(p, "16")) m = 0x52, x = 160;
    else if (eq(p, "s") && i + 1 < n && (p = strchr(v[i + 1], 'x')) != 0) { x = (u16)atol_(v[++i]); y = (u16)atol_(p + 1); }
    else goto use;
  }
  if (n - i > 1 || y < 8 || y > MAXH || x < 8 || x > (m == 0x12 ? 736 : m == 0x52 ? 184 : 368)) {
use: errs("usage", v[0], "[-2|-4|-8|-16] [-s WxH] [picture.pic]   (-8: 16 colours, two in 8 points)"); return 2; }
  if (!tty(1) || !tty(0)) { errs(v[0], 0, "needs the screen"); return 1; }
  if (i < n && newdir(v[i], 0)) return 1;
  if (heap_big() < 5100) { errs(v[0], 0, "out of memory"); return 1; }
  w = xm(sizeof(Pw)); memset(w, 0, sizeof(Pw)); lp = xm(16 + 16 + 2 * BW * 2 + 8); w->t = lp + 16; w->q = xm(2 * BW + 4 + 96); rb_ = xm(512); pn2 = rn_ = 0; nv = 0; hs = str_mem(); hs->segs = xm(4); w->fn = xm(9 * 96); for (k = 0; k < 96; k++) { u8 g[9], r; char *q = w->fn + k; fontc(k + 32, g); for (r = 0; r < 9; r++, q += 96) *q = g[r]; }
  if (i < n) { if (strlen(v[i]) > 70) { errs(v[0], v[i], "too long"); goto out; } strcpy(w->file, v[i]); }
  if (i < n && (h = fs_open(v[i], 0)) >= 0) {
    g = w->t; rd((u8)h, g, 17); k = g[11] ? g[11] : 1;
    w->cw = g[8]; w->ph = *(u16 *)(g + 6); w->bord = g[9]; pr = g[4]; m = g[16];
    if (g[0] || g[1] != 'I' || g[10] || g[2] || g[3] || k != 1 || !w->cw || w->cw > 46 || !w->ph || w->ph > MAXH || mode(m)) { e = "not a picture for paint: IVIEW, not packed, 2, 4 or 16 colours, 256 lines at most"; goto out; }
    if (w->np == 8) rd((u8)h, &w->bias, 1);
  } else { w->ph = y; w->cw = m == 0x12 ? (u8)((x + 15) >> 4) : m == 0x52 ? (u8)((x + 3) >> 2) : (u8)((x + 7) >> 3); mode(m); }
  con_flush();
  e = setup(h < 0 ? 255 : (u8)h, pr); if (h >= 0) fs_close((u8)h); h = -1;
  if (e) goto out;
  w->col = w->comp > 2 ? 1 : 1; w->br = 1; w->cx = w->pw >> 1; w->cy = w->ph >> 1; w->d0 = 0xFFFF;
  { u8 r = w->at ? w->rb << 1 : w->rb, per = 16384 / r > 255 ? 255 : (u8)(16384 / r); w->hh = per; k = w->ph > per ? 2 : 1;
    if ((w->us[0] = (u8)seg_get()) != 0) { hs->segs[hs->nseg++] = w->us[0]; if (k == 1) w->un = 1; else if ((w->us[1] = (u8)seg_get()) != 0) { hs->segs[hs->nseg++] = w->us[1]; w->un = 1; } }
    if (w->un) p_keep();
  }
  p_loop();
shut:
  normal();
out:
  if (w->bseg) seg_put(w->bseg);
  if (h >= 0) fs_close((u8)h);
  vfree(); str_close(hs); xf(rb_); xf(lp); xf(w->fn); xf(w->q); xf(w);
  if (e) { errs(v[0], i < n ? v[i] : 0, e); return 1; }
  return 0;
}
#endif
