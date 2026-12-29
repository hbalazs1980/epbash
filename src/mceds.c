/* mcedit: the screen, the loop of the keys, blocks of columns. The variables are in this bank, see mcedt.h. */
#include "sh.h"
#ifndef HOST
#include "mced.h"
extern u8 banklk, ed_on; extern u16 bsp;
#include "mcedt.h"
static u8 clr;                          /* row(): the row is emptied first, the blanks are not drawn */
static u8 on, li;                       /* the bytes in me->ob, the last colour */
/* the keys that are pressed while it draws are looked for after about 200 characters: often enough to lose none, and a look costs as much as ten */
static void of(void) { static u8 n; u8 k = on + 16; if (on) scr_put(me->ob, on); on = 0; n += k; if (n < k) con_brk(); }
static void in(void) { memcpy(&w, &me->w, sizeof(Win)); banklk = B44; basg = w.lang == 1; }
static u16 op(u8 o, u16 a, u8 *p, u16 n) {      /* a function of mced.c */
  u16 r; of(); memcpy(&me->w, &w, HOT); r = me_op(o, a, p, n); in(); on = li = 0; return r;
}
/* ---- the screen ----------------------------------------------------------- */
static void oc(char c) { if (on >= 112) of(); me->ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 108) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 108) of(); oc(27); oc('I'); oc(n); }
static u8 uch(u8 *q, u8 n) {            /* the sign for a character of UTF-8 (80h + ...: an accented letter) */
  static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1 }; u8 c = q[0], d = n > 1 ? q[1] : 0, g = 0, i;
  if (c < 0xC2 || !cont(d)) return '.';
  if (c == 0xC2 && d == 0xA3) return 0x9A;
  if (c == 0xC3 && !(d & 0x20)) { g = 9; d |= 0x20; }
  if (c == 0xC5 && !(d & 1)) { g = 9; d++; }
  if (c == 0xC3 || c == 0xC5) for (i = 0; i < 9; i++) if (ac[i] == d && (c == 0xC5) == (i == 5 || i == 8)) return 0x80 + g + i;
  if (c == 0xE2 && d == 0x80 && n > 2) return q[2] > 0x97 && q[2] < 0xA0 ? '"' : '-';
  return '?';
}
#define NUMW (me->o.nums ? 8 : 0)
static u8 cn, cv;                       /* for the two below: at most so many bytes (1 or more), the value */
static u8 cpr(u8 *d, u8 *s) __naked {   /* the plain characters at the beginning of s go to d. How many */
  (void)d; (void)s; __asm
	ld	a, (_cn)
	ld	c, a
	ld	b, a
1$:	ld	a, (de)
	cp	#32
	jr	c, 2$
	cp	#127
	jr	nc, 2$
	ld	(hl), a
	inc	hl
	inc	de
	djnz	1$
2$:	ld	a, c
	sub	b
	ret
  __endasm;
}
static u8 spn(u8 *s) __naked {          /* the bytes cv at the beginning of s. How many */
  (void)s; __asm
	ld	a, (_cn)
	ld	c, a
	ld	b, a
	ld	a, (_cv)
1$:	cp	(hl)
	jr	nz, 2$
	inc	hl
	djnz	1$
2$:	ld	a, c
	sub	b
	ret
  __endasm;
}
/* one line: the text from o on goes to the row y; the beginning of the next line */
static u16 row(u8 y, u16 o, u16 ln) {
  u8 *q, *cell = (u8 *)me->cell, *ink = me->ink; u8 c, ts = me->o.tabsp, t, st = 0, bw, k5, sp = 0, end = 0, bkm = 0; u16 k, x = 0, b0 = 0, ma = 0xFFFF, mb = 0xFFFF; u16 p = o; u8 vw = 80 - NUMW; u16 lf = w.left; u16 ka, kb, kk = 0, fa_;
  u16 m1 = w.m1, m2 = w.m2; u8 col = w.mk & 4;
  if (!w.mk || o > w.size) ka = kb = 0xFFFF;
  else {
    if ((w.mk & 3) == 1) m2 = w.cu;
    if (m1 > m2) { u16 z = m1; m1 = m2; m2 = z; }
    if (col) { ka = kb = 0xFFFF; if (m2 >= o && (m1 < o || m1 <= eol(o))) { ma = w.mc1; mb = (w.mk & 3) == 1 ? w.cc : w.mc2; if (ma > mb) { k = ma; ma = mb; mb = k; } } }
    else { ka = m1 <= o ? 0 : m1 - o > 0xFFF0 ? 0xFFFF : (m1 - o); kb = m2 <= o ? 0 : m2 - o > 0xFFF0 ? 0xFFFE : (m2 - o); if (ka >= kb) ka = kb = 0xFFFF; }
  }
  memset(cell, ' ', 81); memset(ink, 1, 81);
  bw = lf ? (u8)(lf % 80) : vw; if (!bw) bw = 80;       /* (the colours need the line from its beginning) */
  for (; !end; ) {
    k = rd(p, me->tb, 128); q = me->tb;
    if (!k) break;
    for (; k; ) {
      if (kk == ka) ma = x; if (kk == kb) mb = x;
      c = *q;
      if (c == '\n') { if (kk >= ka && kk < kb && mb == 0xFFFF) mb = x; end = 2; p++; break; }
      if (x - b0 >= bw) {               /* the next 80 columns */
        if (b0 >= lf) { end = 1; break; }
        if (w.lang && me->o.syn) st = hline((char *)cell, ink, bw, w.lang, st);
        b0 += bw; bw = b0 >= lf ? vw : 80; memset(cell, ' ', 81); memset(ink, 1, 81);
      }
      if (c >= 32 && c < 127) {         /* as many plain ones as possible at once */
        u8 xi = (u8)(x - b0); u16 z; cn = k > 80 ? 80 : (u8)k; if (bw - xi < cn) cn = bw - xi;
        if (kk < ka && (z = ka - kk) < cn) cn = (u8)z; if (kk < kb && (z = kb - kk) < cn) cn = (u8)z;
        t = cpr(&cell[xi], q); x += t; q += t; p += t; kk += t; k -= t; continue;
      }
      t = 1;
      if (c == '\t') {
        t = ts - x % ts;
        for (k5 = 0; k5 < t; k5++) {
          if (x + k5 - b0 >= bw) {      /* the tab goes on there */
            if (b0 >= lf) break;
            if (w.lang && me->o.syn) st = hline((char *)cell, ink, bw, w.lang, st);
            b0 += bw; bw = b0 >= lf ? vw : 80; memset(cell, ' ', 81); memset(ink, 1, 81);
          }
          ink[(u8)(x + k5 - b0)] = k5 + 1 == t ? 0x12 : !k5 ? 0x10 : 0x11;
        }
        goto next;
      }
      { u8 xi = (u8)(x - b0);
        if (c < 32) { cell[xi] = '^'; cell[(u8)(xi + 1)] = c + 64; t = 2; }
        else if (c < 0xC0) cell[xi] = '.';
        else { u8 l = utl(c); if (l > k && k < 5 && p + k < w.size) { k = rd(p, me->tb, 128); q = me->tb; } cell[xi] = uch(q, (u8)(k > 4 ? 4 : k)); if (l > k) l = (u8)k; for (k5 = 1; k5 < l && cont(q[k5]); k5++) ; x++; q += k5; p += k5; kk += k5; k -= k5; continue; }
      }
    next:
      x += t; q++; p++; kk++; k--;
    }
  }
  if (kk == ka) ma = x; if (kk == kb) mb = x;
  if (b0 < lf) { memset(cell, ' ', 81); memset(ink, 1, 81); b0 = lf; }
  else if (w.lang && me->o.syn) { hline((char *)cell, ink, x - b0 < bw ? (u8)(x - b0) : bw, w.lang, st); }
  if (mb == 0xFFFF && ma != 0xFFFF && !col) mb = kk == kb ? x : 0xFFFE;
  if (end == 1 && me->o.vtr && cell[vw - 1] == ' ' && ink[vw - 1] == 1) {        /* only blanks behind the edge? then they are trailing ones */
    u16 z = p; do { k = rd(z, me->tb, 128); q = me->tb; z += k; for (; k && (*q == ' ' || *q == '\t'); k--) q++; } while (!k && z < w.size);
    if (!k || *q == '\n') { end = 3; x = lf + vw; }
  }
  if (end != 2) { if (end) p = eol(p) + 1; else p = w.size + 1; }
  /* what the signs become */
  if (me->o.vtr && end != 1 && x > lf) for (k = x - lf; k; k--) { t = (u8)(k - 1); if (t >= vw || cell[t] != ' ') break; if (ink[t] == 1 || ink[t] == 5) { if (ma == 0xFFFF || t + lf < ma || t + lf >= mb) cell[t] = '.'; ink[t] = 7; } }
  for (t = 0; ; t++) {
    cn = vw - t; if (!cn) break; cv = 1; t += spn(&ink[t]); if (t >= vw) break;
    c = ink[t];
    if (c >= 0x10 && c < 0x13) { if (me->o.vtab) { cell[t] = c == 0x10 ? '<' : c == 0x11 ? '-' : '>'; ink[t] = 7; } else ink[t] = 1; }
    else if (c == 5) ink[t] = 7; else if (c == 0x41) ink[t] = 3;
  }
  for (t = 0; t < w.nb; t++) if (w.bm[t] == ln && o <= w.size) { memset(ink, 3, vw); if (cell[0] == ' ') sp = 1; bkm = 1; }
  if (ma != 0xFFFF) { ma = ma > lf ? ma - lf : 0; mb = mb > lf ? mb - lf : 0; for (; ma < mb && ma < vw; ma++) { ink[(u8)ma] = 5; sp = 1; } }
  if (w.f1 < w.f2) { u16 fa = 0xFFFF, fb = 0; if (w.f2 > o && w.f1 < p) { fa = w.f1 > o ? colat(o, w.f1) : 0; fb = colat(o, w.f2 < p ? w.f2 : p); } for (k = lf; k < lf + vw; k++) if (k >= fa && k < fb) { ink[(u8)(k - lf)] = 0x43; sp = 1; } }
  if (me->bk >= o && me->bk < p) { fa_ = colat(o, me->bk) - lf; if (fa_ < vw) ink[(u8)fa_] = 0x43; }     /* the other one of the brackets */
  at(y + 1, 0);
  if (NUMW) { char n[8]; u8 i; ik(5); if (o <= w.size) { ltoa10(ln + 1, n); if (bkm) oc('*'); for (i = strlen(n) + bkm; i < 7; i++) oc(' '); os(n); oc(' '); } else os("        "); }
  k5 = vw; if (ma == 0xFFFF && (x > lf ? x - lf : 0) < vw) k5 = x > lf ? (u8)(x - lf) : 0;
  if (clr) oc(25);
  for (; k5 && cell[k5 - 1] == ' ' && ink[k5 - 1] != 5; k5--) ;
  for (t = 0; t < k5; ) {
    if (clr && cell[t] == ' ' && ink[t] != 5) { cv = ' '; cn = k5 - t; c = spn((u8 *)&cell[t]); if (c > 2 && ma == 0xFFFF) { t += c; at(y + 1, t + NUMW); continue; } }
    if (cell[t] == ' ' && ink[t] != 5) { if (li == 5 || !li) ik(1); if (on > 30) of(); do { me->ob[on++] = ' '; t++; } while (t < k5 && cell[t] == ' ' && ink[t] != 5); continue; }
    ik(ink[t]); cv = ink[t]; cn = k5 - t; if (on > 32) of(); c = spn(&ink[t]); memcpy(&me->ob[on], &cell[t], c); on += c; t += c;
  }
  if (k5 < vw && !clr) { if (!li) ik(1); oc(25); }
  return p;
}
static void num(i32 v, u8 wd, u8 left) { char t[12]; u8 n; ltoa10(v, t); n = strlen(t); if (!left) for (; n < wd; n++) oc(' '); os(t); if (left) for (; n < wd; n++) oc(' '); }
static void bar(void) {                 /* the line above the text */
  u8 n = strlen(w.name), i, m, bs_; u16 c; static const char hx[] = "0123456789ABCDEF"; u8 *b = me->tb;
  of(); at(0, 0); ik(5); bs_ = on; m = n;
  if (n > 17) { for (i = 0; i < 8; i++) oc(w.name[i]); oc('~'); os(&w.name[n - 8]); m = 17; } else os(w.name);
  for (n = m < 16 ? 16 : m, n += 3; m < n; m++) oc(' ');
  oc('['); oc(w.mk && ((w.mk & 3) == 1 || w.m1 != w.m2) ? w.mk & 4 ? 'C' : 'B' : '-'); oc(w.mod ? 'M' : '-'); oc(me->rec ? 'R' : '-'); oc(w.ovw ? 'O' : '-'); oc(']'); oc(' ');
  num(w.cc, 2, 0); os(" L:["); num((i32)w.tl + 1, 3, 0); oc('+'); num(w.cl - w.tl, 2, 0); oc(' '); num((i32)w.cl + 1, 3, 0); oc('/'); num((i32)w.nl + 1, 3, 0); os("] *(");
  num((i32)w.cu, 4, 1); oc('/'); num((i32)w.size, 4, 0); os("b) ");
  if (w.cu >= w.size) os("<EOF>");
  else {
    n = (u8)rd(w.cu, b, 2); c = b[0]; if (c >= 0xC0 && c < 0xE0 && n > 1) c = (c & 31) << 6 | b[1] & 63;
    ltoa10(c, (char *)b); for (i = strlen((char *)b); i < 4; i++) oc('0'); os((char *)b); os(" 0x"); oc(hx[(c >> 8) & 15]); oc(hx[(c >> 4) & 15]); oc(hx[c & 15]);
  }
  if ((u8)(on - bs_) > 74) on = bs_ + 74;
  for (i = on - bs_; i < 74; i++) oc(' '); os("[*][X]"); of();
}
static void keysl(void) {
  static cc *const k[] = { "Help", "Save", "Mark", "Replac", "Copy", "Move", "Search", "Delete" }; u8 i, n; cc *s;
  at(23, 0);
  for (i = 0; i < 8; i++) { ik(1); if (i) oc(' '); oc('1' + i); ik(5); s = k[i]; for (n = 0; *s; n++) oc(*s++); for (; n < 5; n++) oc(' '); }
  ik(1); os(" S-F1"); ik(5); os("Menu "); ik(1); os(" S-F2"); ik(5); os("Quit ");
  ik(1); oc(25); of();
}
static void pic(Pic *p) {               /* what the rows look like depends on this and on the text */
  u16 z; memset(p, 0, sizeof(Pic));
  if (w.mk) {
    p->a = w.m1; p->b = (w.mk & 3) == 1 ? w.cu : w.m2; if (p->a > p->b) { z = p->a; p->a = p->b; p->b = z; }
    if ((p->col = w.mk & 4) != 0) { p->c1 = w.mc1; p->c2 = (w.mk & 3) == 1 ? w.cc : w.mc2; if (p->c1 > p->c2) { z = p->c1; p->c1 = p->c2; p->c2 = z; } }
  }
  p->f1 = w.f1; p->f2 = w.f2; p->left = w.left; p->size = w.size; p->nl = w.nl; p->nb = w.nb; p->lang = w.lang;
  p->op[0] = me->o.tabsp; p->op[1] = me->o.vtr; p->op[2] = me->o.vtab; p->op[3] = me->o.syn; p->op[4] = me->o.nums;
}
/* The whole text: but a line that stands on the screen already, there or in another row, is not drawn again (plan() in mced2.c) */
static void whole(void) {
  u8 y; of(); memcpy(&me->w, &w, HOT); me_dlg(D_PLAN, 0); in(); li = 0;
  clr = !NUMW; for (y = 0; y < WH0; y++) if (me->todo[y]) { row(y, me->rs[y], w.tl + y); of(); } clr = 0;
}
static void draw(void) {                /* what dr says */
  u8 y; u16 o, d, l, *rs = me->rs;
  pic(&me->pn);
  if (dr == 1) {                        /* the line of the cursor; the ones below it only have other places in the text */
    y = (u8)(w.cl - w.tl); o = row(y, w.ls, w.cl); d = o - rs[++y]; if (d) { if (me->bk != 0xFFFF && me->bk >= rs[y]) me->bk += d; for (; y <= WH0; y++) rs[y] += d; }
  } else if (dr == 2) {
    for (y = 0, l = w.tl; y < WH0; y++, l++) if (l >= me->da && l <= me->db) row(y, rs[y], l);
  } else if (dr) whole();
  of(); dr = 0; memcpy(&me->pc, &me->pn, sizeof(Pic)); me->lo_ = me->sf = 0xFFFF;
}
static void roll(u8 up) {               /* the text on the screen moves by one line */
  u16 *rs = me->rs;
  of();
  if (up) { me->stl++; memmove(rs, rs + 1, WH0 * 2); scr_roll(1, WH0, 1); rs[WH0] = row(WH0 - 1, rs[WH0 - 1], me->stl + WH0 - 1); }
  else { me->stl--; memmove(rs + 1, rs, WH0 * 2); rs[0] = bol(rs[1] - 1); scr_roll(1, WH0, 0); row(0, rs[0], me->stl); }
  of();
}
static void show(void) {                /* the cursor must be on the screen */
  u16 v = 80 - NUMW, k; u8 up, own_ = 0;
  w.cc = colat(w.ls, w.cu); if (dr > 3) dr = 3;
  if (w.cc < w.left) { w.left = w.cc; dr = 3; } else if (w.cc >= w.left + v) { w.left = w.cc - v + 1; dr = 3; }
  if (w.cl < w.tl || w.cl >= w.tl + WH0) {
    up = w.cl > w.tl; k = up ? w.cl - w.tl - WH0 + 1 : w.tl - w.cl;
    w.tl = up ? w.tl + k : w.cl; if (dr & 1 || me->stl == 0xFFFF) w.tp = op(O_NTH, w.tl, 0, 0); else own_ = 1;
  }
  if (dr == 3 || w.tl == me->stl) return;
  k = w.tl > me->stl ? w.tl - me->stl : me->stl - w.tl;
  if (dr == 1 || k > 6 || me->stl == 0xFFFF) { if (own_) w.tp = op(O_NTH, w.tl, 0, 0); dr = 3; return; }
  while (w.tl != me->stl) roll(w.tl > me->stl);
  w.tp = me->rs[0];
}
static u16 brack(u16 lo_, u16 hi);
static void bline(u16 o) { u16 *rs = me->rs; u8 y; if (o < rs[0] || o >= rs[WH0]) return; for (y = 0; o >= rs[y + 1]; y++) ; row(y, rs[y], w.tl + y); of(); }
static void pair(void) {                /* the bracket that belongs to the one at the cursor, if it is on the screen */
  u16 o = brack(me->rs[0], me->rs[WH0]), q = me->bk;
  if (o >= w.size) o = 0xFFFF;
  if (o == q) return;
  me->bk = o; if (q != 0xFFFF) bline(q); if (o != 0xFFFF) bline(o);
}
static i16 key(void) {
  i16 c;
  if (me->play) { c = me->mac[me->play++ - 1]; if (me->play > me->nmac) { me->play = 0; if (me->reps) { me->reps--; me->play = 1; } } return c; }
  of(); memcpy(&me->w, &w, HOT); if (intr) { intr = 0; return 3; } os("\033O"); of(); ed_on = 1; c = con_key(); ed_on = 0; os("\033o"); if (intr) { intr = 0; c = 3; }
  if (me->rec) { if (me->nmac < 64) me->mac[me->nmac++] = (u8)c; }
  return c;
}
static const u8 kt[] = { 0xB0, C_UP, 0xB4, C_DOWN, 0xB8, C_LEFT, 0xBC, C_RIGHT, 0xBA, C_WLEFT, 0xBE, C_WRIGHT, 26, C_WLEFT, 24, C_WRIGHT, 0xB2, C_SUP, 0xB6, C_SDN,
  0xB3, C_PGUP, 0xB7, C_PGDN, 0xBB, C_HOME, 0xBF, C_END, 13, C_ENTER, 9, C_TAB, 0xA4, C_BS, 8, C_BS, 0xA0, C_DEL, 4, C_DEL, 25, C_DELL, 11, C_DELE, 21, C_UNDO, 0xA8, C_INS, 0xA9, C_CPASTE, 0xAA, C_CCOPY, 0xA1, C_CCUT,
  19, C_SYN, 12, C_REFR, 17, C_LIT, 15, C_SCREEN, 14, C_NEW, 6, C_BLK, 18, C_MACRO, 0xF1, C_HELP, 0xF2, C_SAVE, 0xF3, C_MARK, 0xF4, C_REPL, 0xF5, C_COPY, 0xF6, C_MOVE, 0xF7, C_FIND, 0xF8, C_REMOVE,
  0xF9, C_MENU, 0xFA, C_QUIT, 0xFB, C_CMARK, 0xFC, C_RAGAIN, 0xFD, C_INSF, 0xFE, C_SAVEAS, 0xFF, C_AGAIN, 0xF0, C_UMENU, 3, C_QUIT, 27, C_ESC, 0 };
static const u8 et[] = { 27, C_QUIT, '<', C_TOP, '>', C_BOT, 'r', C_REDO, 'd', C_DELW, 0xA4, C_DELWB, 8, C_DELWB, 'l', C_GOTO, 'b', C_BRACK, 'n', C_NUMS, 'k', C_BM, 'j', C_BMN, 'i', C_BMP, 'o', C_BMF, 'p', C_PARA, 't', C_SORT, 'u', C_EXT,
  9, C_COMPL, 13, C_DECL, '-', C_DBACK, '+', C_DFWD, 'E', C_HIST, 0xF1, C_UMENU, 0xF2, C_SAVEAS, 0xF3, C_CMARK, 0xF4, C_RAGAIN, 0xF5, C_INSF, 0xF7, C_AGAIN, 0xB2, C_TOP, 0xB6, C_BOT, 'v', C_PGUP, '1', C_HELP, '2', C_SAVE, '3', C_MARK, '4', C_REPL, '5', C_COPY, '6', C_MOVE, '7', C_FIND, '8', C_REMOVE,
  '9', C_MENU, '0', C_QUIT, '_', C_TWRAP, 'e', C_LANG, 0xF9, C_UMENU, 0xFA, C_SAVEAS, 'w', C_NEXT, 'q', C_CLOSE, 0 };
static u8 look(const u8 *t, u8 c) { for (; *t; t += 2) if (*t == c) return t[1]; return 0; }

/* ---- columns ------------------------------------------------------------ */
static void lcol(u16 ls, u16 c1, u16 c2, u16 *a, u16 *b) { *a = atcol(ls, c1); *b = atcol(ls, c2); if (*b < *a) *b = *a; }
static Str *colget(void) {              /* the columns of the block, a line for a line */
  Str *s = str_mem(); u16 a, b, e, p, q, l; u16 c1 = w.mc1, c2 = w.mc2, k, g;
  if (c1 > c2) { k = c1; c1 = c2; c2 = k; }
  a = w.m1; b = w.m2;
  for (l = bol(a); l <= b && l <= w.size; l = e + 1) {
    e = eol(l); lcol(l, c1, c2, &p, &q); g = colat(l, q); if (g < c1) g = c1;
    while (p < q) { k = q - p > TBUF ? TBUF : (q - p); rd(p, me->tb, k); sputn(s, (cc *)me->tb, k); p += k; }
    for (; g < c2; g++) sputc(s, ' '); sputc(s, '\n');
  }
  str_rewind(s); return s;
}
static u8 pad(u16 o, u16 n) { u8 k; while (n) { k = n > 60 ? 60 : (u8)n; memset(me->tb, ' ', k); if (!op(O_INS, o, me->tb, k)) return 0; o += k; n -= k; } return 1; }
static u8 colput(Str *s) {              /* at the cursor */
  char *t; u16 l = w.ls, a, e; u16 c = colat(w.ls, w.cu), g, wd = 0, n; u16 cu = w.cu; u8 r = 1;
  while (r && (t = sgets_(s)) != 0) {
    n = strlen(t); if (n > wd) wd = n;
    if (l > w.size) { me->tb[0] = '\n'; r = (u8)op(O_INS, w.size, me->tb, 1); l = w.size; }
    e = eol(l); a = atcol(l, c); g = colat(l, a);
    if (g < c) r = pad(a, c - g), a += c - g;
    if (r && n) r = (u8)op(O_INS, a, (u8 *)t, n);
    a += n;
    if (r && by(a) != '\n' && n < wd) { r = pad(a, wd - n); a += wd - n; }
    xf(t); l = eol(a) + 1;
  }
  str_close(s); op(O_GOTO, cu, 0, 0); if (w.mk) w.mk = w.mk & 4 | 2; return r;
}
static void coldel(void) {
  u16 a, b, l, p, q; u16 c1 = w.mc1, c2 = w.mc2, n, i;
  if (c1 > c2) { n = c1; c1 = c2; c2 = n; }
  a = w.m1; b = w.m2; l = bol(a); n = count(l, b);
  for (i = 0; i <= n; i++) { lcol(l, c1, c2, &p, &q); if (p < q) op(O_DEL, p, 0, q - p); l = eol(l) + 1; }
}
static void copym(u8 mv) {              /* F5, F6 */
  u16 a, b, c, o, n; Str *s; u8 g;
  g = (w.mk & 7) == 1; o = w.m1;
  if (!op(O_BLK, 0, 0, 0)) return;
  a = w.m1; b = w.m2; c = w.cu; dr = 3;
  if (w.mk & 4) {
    u16 c1 = w.mc1, c2 = w.mc2, k = colat(w.ls, w.cu), l = w.cl; if (c1 > c2) { u16 z = c1; c1 = c2; c2 = z; }
    s = colget(); n = count(bol(a), b);
    if (mv) { coldel(); op(O_LINE, l, 0, 0); op(O_GOTO, atcol(w.ls, k), 0, 0); }
    if (colput(s)) { w.m1 = w.cu; w.mc1 = colat(w.ls, w.cu); w.mc2 = w.mc1 + (c2 - c1); w.mk = 6; w.m2 = op(O_NTH, w.cl + n, 0, 0); }
    return;
  }
  if (mv && c > a && c < b) return;
  if (mv && (n = op(O_LINEAT, a, 0, 0)) < w.tl) { w.tl = n; w.tp = op(O_NTH, n, 0, 0); }      /* (mcedit goes there and comes back) */
  else if (mv && n >= w.tl + WH0 && w.cl < n - WH0 + 1) { w.tl = w.cl; w.tp = w.ls; }
  *(u16 *)me->cell2 = c;
  if (!op(O_INSR, a, me->cell2, b - a)) return;
  if (!mv) { if (g) { w.m1 = o >= c ? o + (b - a) : o; w.mk = 1; } else { if (c == b) w.m2 += b - a; if (c == a) w.m1 += b - a; } }        /* (a block that still grows goes on growing) */
  if (mv) { if (c <= a) op(O_DEL, b, 0, b - a); else { op(O_DEL, a, 0, b - a); c -= b - a; } w.m1 = c; w.m2 = c + (b - a); w.mk = 2; }
  op(O_GOTO, me->o.after ? c + (b - a) : c, 0, 0);
}
static u16 brack(u16 lo_, u16 hi) {      /* the other one of a pair (it is looked for in lo_..hi), or w.size + 1 */
  static cc s[] = "()[]{}"; u8 c = by(w.cu), d; cc *q = strchr(s, c); u16 k, i, n = 0; u16 o = w.cu; u8 *b = me->tb;
  if (!q || !c || w.cu >= w.size) return w.size + 1;
  i = q - s; d = s[i ^ 1]; if (hi > w.size) hi = w.size;
  if (!(i & 1)) { for (; o < hi; o += k) { k = hi - o > TBUF ? TBUF : hi - o; rd(o, b, k); for (i = 0; i < k; i++) { if (b[i] == c) n++; else if (b[i] == d && !--n) return o + i; } } }
  else { for (o++; o > lo_; o -= k) { k = o - lo_ > TBUF ? TBUF : o - lo_; rd(o - k, b, k); for (i = k; i; i--) { if (b[i - 1] == c) n++; else if (b[i - 1] == d && !--n) return o - k + i - 1; } } }
  return w.size + 1;
}

/* ---- the loop -------------------------------------------------------------------------------- */
extern u8 lon, ron, topbk;
static void loop_(void) {               /* the keys (me and the first text are ready: mced3.c) */
  i16 c; u8 k, esc = 0, ol = lon, orn = ron, ob = topbk;        /* (an error must come here, not to the script that called) */
  memcpy(me->keep, top, sizeof(jmp_buf)); me->bs0 = bsp; memcpy(me->f0, fd, sizeof(me->f0)); lon = 0; ron = ron ? 2 : 0; topbk = B44;
  if (setjmp(top)) {                    /* out of memory or Ctrl-C somewhere: the text is still here */
    bsp = me->bs0; memcpy(fd, me->f0, sizeof(me->f0)); in(); on = li = 0; ron = orn ? 2 : 0;
    lowb = 0; me->play = me->rec = 0; intr = 0; me_x(C_FREE, 0); in(); me->kl = 1; dr = 3; me->stl = 0xFFFF; esc = 0;
  }
  while (!me->quit) {
    con_brk();
    if (!keysw && !me->play) { if (me->kl) { me->kl = 0; keysl(); } show(); draw(); pair(); bar(); }
    else w.cc = colat(w.ls, w.cu);
    if (lowb) { lowb = 0; op(O_CMD, C_NOMEM, 0, 0); continue; }
    if (w.cl >= w.tl && w.cl < w.tl + WH0) at((u8)(w.cl - w.tl) + 1, (u8)(w.cc - w.left + NUMW));
    c = key(); k = 0;
    if (w.f1 < w.f2) op(O_NOFND, 0, 0, 0);
    if (!me->play && !me->rec && !esc) { u8 i; for (i = 0; i < me->nm; i++) if (me->mk_[i] == (u8)c) break; if (i < me->nm) { u8 *q = me->mp[i]; me->nmac = q[0]; memcpy(me->mac, q + 1, q[0]); me->play = 1; continue; } }
    if (esc) {
      esc = 0;
      if (c == 0xB0 || c == 0xB4 || c == 0xB8 || c == 0xBC) { op(O_MOVE, look(kt, (u8)c) | 0x400, 0, 0); continue; }
      k = look(et, (u8)c); if (!k) continue;
    } else if (c == 27) { esc = 1; continue; }
    else if (c == 0xB1 || c == 0xB5 || c == 0xB9 || c == 0xBD) { op(O_MOVE, c == 0xB1 ? C_UP : c == 0xB5 ? C_DOWN : c == 0xB9 ? C_LEFT : C_RIGHT, 0, 0); continue; }
    else if (c > 0x80 && c < 0xA0) {    /* ALT and a vowel; again: the next one of its letters */
      static u8 la, lc; static u16 lo_; u8 a = la == (u8)c && lo_ == w.cu ? acckey(la, lc) : acckey((u8)c, 0); char t[2]; char *z;
      if (!a) continue;
      op(O_KEY, 0, 0, 0); t[0] = a; t[1] = 0; z = sdup(t); { char *y = utfout(z); op(O_PUT, la == (u8)c && lo_ == w.cu, (u8 *)y, strlen(y)); xf(y); } xf(z); la = (u8)c; lc = a; lo_ = w.cu; continue;
    }
    else k = look(kt, (u8)c);
    if (!k) { if (c < 32 || c > 126) continue; k = C_CHAR; }
    if (k == C_LIT) { op(O_CMD, k, 0, 0); c = key(); k = C_CHAR; dr = 3; }
    op(O_CMD, k | (u16)c << 8, 0, 0);
  }
  memcpy(top, me->keep, sizeof(jmp_buf)); lon = ol; ron = orn; topbk = ob;
}
u16 BANKED(me_scr)(u8 s, u16 a) {
  u16 r = 0; u8 ob = banklk;
  in(); on = li = clr = 0;
  switch (s) {
  case S_LOOP: loop_(); break;
  case S_DRAW: if (a & 2) { dr = 3; me->stl = 0xFFFF; } if (a & 1) keysl(); show(); draw(); pair(); bar(); at((u8)(w.cl - w.tl) + 1, (u8)(w.cc - w.left + NUMW)); break;
  case S_COPY: copym((u8)a); break;
  case S_COLDEL: coldel(); break;
  case S_COLGET: r = (u16)colget(); break;
  case S_COLPUT: r = colput((Str *)a); break;
  case S_BRACK: r = brack(0, 0xFFFF); break;
  case S_REFR: os("\033o\033s"); ik(1); oc(26); me->kl = 1; dr = 3; me->stl = 0xFFFF; break;
  }
  of(); memcpy(&me->w, &w, HOT); banklk = ob; return r;
}
#endif
