/* mcview: the viewer of the Midnight Commander of Linux: a row of F keys, text (wrapped or not), hex with editing, search, go to a place, bookmarks, a ruler.
   Its behaviour was taken from the real mcview 4.8.30 by watching it (test/mcv/); the code is our own. The other viewer is less (view.c). */
#include "sh.h"
#ifdef HOST
i16 BANKED(c_mcview)(i16 n, char **v) { return c_less(n, v); }
#else
#include "mc.h"
#define ob mc_ob
#define VB 512
extern u8 banklk;
#define NCH 200                         /* changed bytes that are not saved yet */
u16 plain(cc *p, u16 max);
#include "mcv.h"
/* these variables are in the bank (banklk keeps it in the memory while mcview works) */
static Str *fs; static u32 size, vo, top_, end, cur, m0, m1, mk[10]; static u16 left; static u8 mem, ss, nodraw;
static u8 nib, txt, ed, fnd; static Ch *ch; static u8 nch;   /* hex: the low half of the byte is next, the cursor is in the text, editing */
static char *nm;  static Vp vp; static Mv *w;
static u8 on, li; static u8 *bp; static u16 bl;
static void of(void); static void keys(void);
static u8 dg(u8 k) { u8 r; of(); w->ss = ss; w->v = vp; w->left = left; r = mcv_dlg(k, w); vp = w->v; li = 0; if (w->all) { w->all = 0; nodraw = 1; mcv_dlg(V_KEYS, w); mcv_dlg(V_RULER, w); } return r; }
static void of(void) { static u8 n; u8 k = on + 16; if (on) scr_put(ob, on); on = 0; n += k; if (n < k) con_brk(); }        /* (as in mceds.c) */
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static void op(cc *s, u8 n) { for (; n && *s; n--) oc(*s++); for (; n; n--) oc(' '); }
static void pal(cc *c) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(c[i]); of(); }
static i16 key(void) { i16 c; of(); if (intr) { intr = 0; return 0xFA; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 0xFA; } return c; }

/* ---- the bytes: seekto(offset), then nx() --------------------------- */
static void blk(u32 o) {
  Str *s = fs; u8 sg = (u8)(o >> 14); u16 k = (u16)o & 0x3FFF;
  vo = o;
  if (s->type == S_FILE) { fs_seek(s->h, o); fs_read(s->h, w->b, VB); }
  else if (sg < s->nseg) far_rd(s->segs[sg], k, w->b, VB);
  else if (s->spill >= 0) { fs_seek((u8)s->spill, o - ((u32)s->nseg << 14)); fs_read((u8)s->spill, w->b, VB); }
  else memcpy(w->b, s->buf + k, BUFSZ - k);
}
static void seekto(u32 o) {
  u32 b = o & ~(u32)(VB - 1); u16 k = (u16)o & (VB - 1);
  if (o >= size) { bl = 0; vo = b; bp = 0; return; }
  if (b != vo || !bp) blk(b);
  bp = w->b + k; bl = size - b > VB ? VB - k : (u16)(size - o);
}
static i16 nx(void) {
  if (!bl) { if (!bp || vo + VB >= size) return -1; seekto(vo + VB); con_brk(); }
  bl--; return *bp++;
}
static u32 pos_(void) { return bp ? vo + (bp - w->b) : size; }
static i16 by(u32 o) { seekto(o); return bl ? *bp : -1; }
static u8 utf(u8 c) {                   /* a character of UTF-8 that begins with c: 80h + the accented letter (scrn.c), or a sign for it */
  static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1 };
  i16 d; u8 i, g = 0; u32 o = pos_();
  if (c < 0xC2 || c > 0xEF) return '.';
  d = nx();
  if ((d & 0xC0) != 0x80) { seekto(o); return '.'; }
  if (c == 0xC2 && (u8)d == 0xA3) return 0x9A;
  if (c >= 0xE0) { i = (u8)nx(); return c != 0xE2 || d != 0x80 ? '?' : i > 0x97 && i < 0xA0 ? '"' : i == 0xA6 ? '~' : '-'; }
  if (c == 0xC3 && !(d & 0x20)) { g = 9; d |= 0x20; }
  if (c == 0xC5 && !(d & 1)) { g = 9; d++; }
  if (c == 0xC3 || c == 0xC5) for (i = 0; i < 9; i++) if (ac[i] == (u8)d && (c == 0xC5) == (i == 5 || i == 8)) return 0x80 + g + i;
  return '?';
}
/* ---- one row: cell, ink; the offset of the next one ------------------ */
static const char hd[] = "0123456789ABCDEF";
#define TL (vp.rul == 1 && !vp.hx ? 3 : 1)       /* the first row of the text, */
#define TH (vp.rul && !vp.hx ? 20 : 22)          /* how many */
static u32 hrow(u32 o) {
  char *q = w->cell; u8 *iq = w->ink, k, j, r = 28, x, c, tx = txt, ka, kb, kc; i16 b;
#define IN16(v) (v <= o ? 0 : v - o > 16 ? 16 : (u8)(v - o))
  ka = IN16(m0); kb = IN16(m1); kc = cur - o < 16 ? (u8)(cur - o) : 16;
  for (k = 0; k < 8; k++, r -= 4) { q[k] = hd[(u8)(o >> r) & 15]; iq[k] = 3; }
  for (k = 0, x = 9; k < 16; k++) {
    if ((b = nx()) < 0) break;
    c = (u8)b; r = 1;
    if (nch) for (j = 0; j < nch; j++) if (ch[j].o == o + k) { c = ch[j].v; r = 7; }
    if (k >= ka && k < kb) r = 5;
    q[x] = hd[c >> 4]; q[x + 1] = hd[c & 15]; q[63 + k] = c < 32 || c > 126 ? '.' : (char)c;
    iq[x] = iq[x + 1] = iq[63 + k] = r;
    if (k == kc) { if (tx) { iq[63 + k] = 5; iq[x] = iq[x + 1] = 7; } else { iq[63 + k] = 7; iq[x + (nib != 0)] = 5; } }
    x += 3; if ((k & 3) == 3 && k < 15) { q[x] = B_V; x += 2; }
  }
  return o + 16;
}
static u32 row(u32 o) {
  u16 x = 0, l = vp.unw ? left : 0; i16 c; u8 k, in, y; char *q = w->cell; u8 *iq = w->ink; u32 p;
  memset(q, ' ', 80); memset(iq, 1, 80); seekto(o);
  if (vp.hx) return hrow(o);
  y = m1 > o && m0 < o + 4000;    /* (what was found may be in it) */
  for (;;) {
    if (!vp.unw && x == 80) {          /* the line goes on in the next row */
      p = pos_(); c = nx(); if (c == '\r') { c = nx(); if (c != '\n') { seekto(p); return p; } }
      if (c < 0 || c == '\n') return pos_(); seekto(p); return p;
    }
    if (bl && x < l + 80) {             /* ordinary characters at once */
      u16 m = l + 80 - x; k = bl > m ? m > 200 ? 200 : (u8)m : bl > 200 ? 200 : (u8)bl;
      k = (u8)plain((char *)bp, k); if (k && vp.fmt && (k == bl || bp[k] == 8)) k--;
      if (k) {
        if (x + k > l) {
          u8 s = x < l ? (u8)(l - x) : 0; u8 d = (u8)(x + s - l), n = k - s; memcpy(q + d, bp + s, n);
          if (y) { p = pos_() + s; for (; n; n--, d++, p++) if (p >= m0 && p < m1) iq[d] = 5; }
        }
        bp += k; bl -= k; x += k; continue;
      }
    }
    p = pos_(); c = nx(); in = p >= m0 && p < m1 ? 5 : 1;
    if (c < 0) return size;
    if (c == '\n') return pos_();
    if (x >= l + 80) {                  /* not wrapped: to the end of the line */
      while (bl) { k = 0; while (bl && *bp != '\n') { bp++; bl--; if (!++k) con_brk(); } if (bl) { nx(); return pos_(); } if (nx() == '\n') return pos_(); }
      return pos_();
    }
    if (c == '\r') { u32 z = pos_(); if (nx() == '\n') return pos_(); seekto(z); }
    if (vp.fmt) {                      /* c BS c: bold, _ BS c: underlined */
      u32 z = pos_(); i16 d; if (nx() == 8 && (d = nx()) >= 32 && (d == c || c == '_' || d == '_')) { if (in == 1) in = d == c ? 3 : 7; if (c == '_') c = d; } else seekto(z);
    }
    if (c == '\t') { x = (x + 8) & 0xFFF8; continue; }
    if (c >= 0x80) c = utf((u8)c); else if (c < 32 || c == 127) c = '.';
    if (x >= l) { q[x - l] = (char)c; iq[x - l] = in; }
    x++;
  }
}
static void paint(u8 y) {
  u8 i, n = 80; char *q = w->cell; u8 *iq = w->ink;
  while (n && q[n - 1] == ' ' && iq[n - 1] == 1) n--;
  at(y, 0);
  for (i = 0; i < n; ) { u8 k = iq[i], j = i; while (j < n && iq[j] == k) j++; ik(k); if (j - i > 20) { of(); scr_put(q + i, j - i); i = j; } else for (; i < j; i++) oc(q[i]); }
  if (n < 80) { ik(1); oc(25); }
  of();
}
static u32 lbeg(u32 o) {                /* the beginning of the line of text that has the byte before o */
  u32 p = o - 1; u8 *b; u16 i;
  if (!o) return 0;
  while (p) {
    seekto(p - 1); b = bp; i = b - w->b + 1;
    while (i) { if (*b == '\n') return vo + (b - w->b) + 1; b--; i--; }
    p = vo; con_brk(); if (intr) break;
  }
  return p;
}
static u32 lb(u32 o) { return !o || by(o - 1) == '\n' ? o : lbeg(o); }       /* the beginning of the line that has o */
static u32 rowof(u32 o) {               /* the beginning of the row that has o */
  u32 p, q; if (vp.hx) return o & ~15ul; p = lb(o);
  if (!vp.unw) while ((q = row(p)) <= o && q < size && q != p) p = q;
  return p;
}
static u32 ups(u32 o, u16 k) {          /* k rows up */
  u32 a[24], p; u16 n, m;
  if (vp.hx) { u32 z = (u32)k << 4; return o > z ? o - z : 0; }
  while (k && o) {
    p = lbeg(o); if (vp.unw) { o = p; k--; continue; }
    for (n = 0; p < o; n++) { a[n % 24] = p; p = row(p); }
    m = n > 24 ? 24 : n; if (m > k) m = k;
    k -= m; o = a[(n - m) % 24];
  }
  return o;
}
static u32 nxt(u32 o) { return vp.hx ? o + 16 : row(o); }
static u32 last(void) {                 /* the top when the end is on the last row */
  if (vp.hx) { u32 z = size ? (size - 1) & ~15ul : 0, h = (u32)(TH - 1) << 4; return z > h ? z - h : 0; }
  return ups(size, TH);
}
/* ---- the screen ------------------------------------------------------- */
static void keys(void) { w->ed = ed; dg(V_KEYS); }
static void stat(void) {
  char t[14]; u32 e = vp.hx ? cur : end, z = size; u8 n, i; cc *f = nm;
  if (e > z) e = z;
  at(0, 0); ik(5); n = strlen(f); if (n > 46) { oc('~'); f += n - 45; n = 45; op(f, 47); } else op(f, 48);
  if (vp.hx) { os("0x"); for (i = 32; i; ) { i -= 4; { u8 d = (u8)(e >> i) & 15; oc(d > 9 ? d + 'a' - 10 : d + '0'); } } rep(' ', 17); }
  else { ltoa10(e, t); rep(' ', 9 - strlen(t)); os(t); oc('/'); if (z > 99999ul) { ltoa10(z >> 10, t); strcat(t, "K"); } else ltoa10(z, t); os(t); rep(' ', 17 - strlen(t)); }
  n = !z ? 100 : z > 40000000ul ? (u8)(e / (z / 100)) : (u8)(e * 100 / (vp.hx && z > 1 ? z - 1 : z)); if (n > 100) n = 100; ltoa10(n, t); rep(' ', 4 - strlen(t)); os(t); oc('%'); ik(1); of();
}
static void endof(void) { u8 i; u32 o = top_; for (i = 0; i < TH && o < size; i++) o = nxt(o); end = o > size ? size : o; nodraw = 1; }
static void draw(void) {
  u8 y, n = TH, t = TL; u32 o;
  if (!vp.hx && top_) {                /* the screen is full as long as there is text above */
    for (y = 0, o = top_; y < n && o < size; y++) o = row(o); if (y < n) top_ = ups(top_, n - y);
  }
  for (o = top_, y = 0; y < n; y++) { w->rs[y] = o; if (o < size) o = row(o); else { memset(w->cell, ' ', 80); memset(w->ink, 1, 80); } paint(t + y); }
  end = w->rs[n] = o; if (end > size) end = size; nodraw = 0;
}
static u8 down(void) {                  /* one row; 0: the end is on the screen */
  u8 n = TH, t = TL;
  fnd = 0; if (end >= size) return 0;
  if (nodraw) { top_ = nxt(top_); end = nxt(end); if (end > size) end = size; return 1; }
  memmove(w->rs, w->rs + 1, n * sizeof(u32)); top_ = w->rs[0]; of(); scr_roll(t, t + n - 1, 1);
  w->rs[n] = end = row(w->rs[n - 1]); if (end > size) end = size; paint(t + n - 1); return 1;
}
static u8 up_(void) {
  u8 n = TH, t = TL;
  if (!top_) return 0;
  fnd = 0; top_ = ups(top_, 1); if (nodraw) return 1;
  memmove(w->rs + 1, w->rs, n * sizeof(u32)); w->rs[0] = top_; end = w->rs[n]; if (end > size) end = size; of(); scr_roll(t, t + n - 1, 0); row(top_); paint(t); return 1;
}
static void page(i8 k) {                /* k rows, at once */
  if (k > 0) { if (vp.hx) { u32 m = last(); u32 z = top_ + ((u32)k << 4); top_ = z > m ? top_ > m ? top_ : m : z; } else for (; k && end < size; k--) { nodraw = 1; down(); } }
  else top_ = ups(top_, (u16)-k);
  nodraw = 1; fnd = 0;
}
/* ---- search ------------------------------------------------------------ */
static u8 hexd(u8 c) { return isdg(c) ? c - '0' : (c = lo(c), c >= 'a' && c <= 'f') ? c - 'a' + 10 : 255; }
static u8 wch(i16 c) { return c >= 0 && (isid((u8)c) || c >= 0x80); }
static u8 word(u32 a, u32 b) { return !vp.word || (!(a && wch(by(a - 1))) && !wch(by(b))); }
static u8 *scan(u8 *q, u16 n, u8 a, u8 b) __naked {     /* the first a or b, 0: none */
  (void)q; (void)n; (void)a; (void)b;
  __asm
	pop	bc
	ex	(sp), hl
	push	bc
	ld	b, h
	ld	c, l
	pop	hl
	ex	(sp), hl
1$:	ld	a, d
	or	e
	jr	z, 2$
	ld	a, (hl)
	cp	c
	jr	z, 3$
	cp	b
	jr	z, 3$
	inc	hl
	dec	de
	jr	1$
2$:	ld	hl, #0
3$:	ex	de, hl
	ret
  __endasm;
}
static u8 same(u32 o, u8 ic) {          /* is it at o? */
  u8 i; i16 c; seekto(o);
  for (i = 0; i < w->pln; i++) { c = nx(); if (c < 0 || (ic ? lo((u8)c) != lo(w->pt[i]) : (u8)c != w->pt[i])) return 0; }
  return word(o, o + w->pln);
}
/* from o on; back: the last one that begins at o or before it. 1: m0, m1 */
static u8 find(u32 o, u8 back) {
  u8 ic = !vp.cs && vp.type != 2, c1 = ic ? lo(w->pt[0]) : w->pt[0], c2 = ic ? up(c1) : c1; u8 *q; u16 k;
  if (vp.type & 1) {                   /* line by line */
    u32 ls = lb(o), le, a; char *l; u16 at_, f0 = 0, f1 = 0; u8 r; i16 c;
    for (;;) {
      con_brk(); if (intr) return 0;
      l = xm(1502); seekto(ls); for (k = 0; k < 1500 && (c = nx()) >= 0 && c != '\n'; k++) l[k] = c ? (char)c : 1; l[k] = 0; le = pos_();
      at_ = !back && o > ls ? (u16)(o - ls) : 0; r = 0;
      while (at_ <= k && re_search((cc *)w->pt, l, at_, 1 | ic << 1)) {
        a = ls + re_so[0]; if (back && a > o) break;
        f0 = re_so[0]; f1 = re_eo[0]; at_ = f0 + 1; if (f1 > f0 && word(a, ls + f1)) { r = 1; m0 = a; m1 = ls + f1; if (!back) break; }
      }
      xf(l); if (r) return 1;
      if (back) { if (!ls) return 0; ls = k == 1500 && ls > 1500 ? ls - 1 : ls; ls = lbeg(ls); } else { if (le >= size) return 0; ls = le; }
    }
  }
  if (!back) {
    seekto(o);
    while (bl) {
      con_brk(); if (intr) return 0;
      q = scan(bp, bl, c1, c2); if (!q) { bl = 0; if (vo + VB >= size) return 0; seekto(vo + VB); continue; }
      o = vo + (q - w->b); if (same(o, ic)) { m0 = o; m1 = o + w->pln; return 1; }
      seekto(o + 1);
    }
    return 0;
  }
  if (!size) return 0; if (o >= size) o = size - 1;
  for (;;) {
    seekto(o); con_brk(); if (intr) return 0;
    for (q = bp, k = q - w->b + 1; k; k--, q--) if (*q == c1 || *q == c2) {
      o = vo + (q - w->b); if (same(o, ic)) { m0 = o; m1 = o + w->pln; return 1; }
      seekto(o);
    }
    if (!vo) return 0; o = vo - 1;
  }
}
static void search(u8 dir) {            /* 0 the way of the dialog, 1 forward, 2 backwards; from the place that was found, or from the top after moving */
  u8 back = dir ? dir == 2 : vp.back, r; u32 o, a = m0, b = m1;
  if (!vp.pat[0] || !dg(V_PREP)) return;
  li = 0; at(23, 0); ik(7); os(" Searching... (STOP ends it)"); ik(1); oc(25); of();
  o = fnd ? m0 : vp.hx ? cur : top_;
  r = 0; if (!back) r = find(o + fnd, 0); else if (o) r = find(o - 1, 1);
  if (!r && !intr && (fnd || o) && !dg(back ? V_CONTE : V_CONT)) r = find(back ? size : 0, back);
  keys();
  if (!r) { u8 st = intr; intr = 0; m0 = a; m1 = b; dg(st ? V_STOP : V_NOFND); return; }
  fnd = 1;
  if (vp.hx) { cur = m0; nib = 0; top_ = cur & ~15ul; }
  else top_ = lb(m0) == m0 ? m0 : rowof(m0);
  if (vp.unw && !vp.hx) { u32 p = top_; u16 x = 0; while (p < m0) { seekto(p); x = nx() == '\t' ? (x + 8) & 0xFFF8 : x + 1; p = pos_(); } if (x < left || x >= left + 80) left = x < 80 ? 0 : x - 40; }
  nodraw = 1;
}
/* ---- the file ------------------------------------------------------------ */
static u8 openf(void) {                 /* nm. 0 = ok */
  Ent *e = xm(sizeof(Ent)); Str *t; u8 r = fs_stat(nm, e);
  bp = 0; bl = 0; mem = 0; if (!r && e->attr & A_DIR) { r = 1; fs_err = 0; }
  if (!r) { size = e->size; fs = str_open(nm, 0); if (!fs) r = 1; else if (!vp.raw) { t = bas_str(fs); if (t != fs) { fs = t; size = t->wp; mem = 1; } } }
  xf(e); return r;
}
static void home(void) { fnd = 0; top_ = cur = m0 = m1 = end = 0; left = 0; nodraw = 1; nib = 0; }
static u8 save(void) {                  /* the changed bytes; 1 = ok */
  u8 r;
  if (!nch) return 1;
  str_close(fs); fs = 0; bp = 0; w->a = nm; w->ch = ch; w->nch = nch; r = !dg(V_SAVE);
  if (!(fs = str_open(nm, 0))) { fs = str_mem(); str_rewind(fs); size = 0; r = 0; }
  if (r) nch = 0; nodraw = 1; return r;
}
static u8 leave_(void) {                /* 1: the changes are saved or thrown away */
  u8 r; if (!nch) return 1;
  r = dg(V_QUIT);
  if (r == 0) return save(); if (r == 1) { nch = 0; return 1; } return 0;
}
static void next(u8 back) {             /* the file after or before this one in the directory, by name */
  char *n; Str *s = fs; u32 z = size; u8 m = mem;
  if ((fs->type != S_FILE && !mem) || !leave_()) return;
  w->a = nm; dg(back ? V_LAST : V_NEXT); n = w->a; if (!n) return;
  w->a = nm; nm = n; fs = 0; if (openf()) { dg(V_ERR); if (fs) str_close(fs); xf(n); nm = w->a; fs = s; size = z; mem = m; bp = 0; } else { str_close(s); xf(w->a); ed = 0; home(); }
}
static void goto_(u8 gt) {              /* to the line (gt = 0) or the place w->num */
  u32 v = w->num;
  if (!gt) {                            /* count the LFs */
    if (v) v--; seekto(0);
    while (v) { u16 k; if (!bl) { if (!bp || vo + VB >= size) break; seekto(vo + VB); con_brk(); if (intr) { intr = 0; return; } } k = lfscan((cc *)bp, bl); if (k < bl) { k++; v--; } bp += k; bl -= k; }
    v = v || !bl && !bp ? size : pos_();
  }
  if (v >= size) v = size ? gt ? size - 1 : lb(size - 1) : 0;
  if (vp.hx) { cur = v; nib = 0; top_ = v & ~15ul; } else top_ = rowof(v);
  nodraw = 1; fnd = 0;
}
static void hvis(void) {                /* the cursor of the hex view is on the screen */
  u32 r = cur & ~15ul, e = top_ + ((u32)TH << 4);
  if (r < top_) { top_ = r; nodraw = 1; } else if (r >= e) { top_ = r - ((u32)(TH - 1) << 4); nodraw = 1; }
}
static void hline_(u32 o) { u32 r = o & ~15ul; u8 y; if (r < top_ || nodraw) return; y = (u8)((r - top_) >> 4); if (y < TH) { row(r); paint(TL + y); } }
static void hmove(u32 n) { u32 o = cur; fnd = 0; cur = n; nib = 0; hvis(); if (!nodraw) { hline_(o); if ((o ^ n) & ~15ul) hline_(n); } }
static void change(u8 v) {              /* the byte at the cursor */
  u8 j;
  if (!ch) ch = xm(NCH * sizeof(Ch));
  for (j = 0; j < nch; j++) if (ch[j].o == cur) break;
  if (j == nch) { if (j == NCH) { dg(V_FULL); return; } nch++; ch[j].o = cur; }
  ch[j].v = v;
}
static u8 cval(void) { u8 j; for (j = 0; j < nch; j++) if (ch[j].o == cur) return ch[j].v; return (u8)by(cur); }
static u8 edkey(i16 c) {                /* 1: it was a new value */
  u8 h, v; if (c < 32 || c > 126) return 0;
  if (txt) { change((u8)c); if (cur + 1 < size) hmove(cur + 1); else hline_(cur); return 1; }
  if ((h = hexd((u8)c)) > 15) return 1;
  v = cval(); change(nib ? v & 0xF0 | h : v & 15 | h << 4);
  if (!nib) { nib = 1; hline_(cur); } else if (cur + 1 < size) hmove(cur + 1); else { nib = 0; hline_(cur); }
  return 1;
}
static u8 loop(void) {
  i16 c; u8 esc = 0, num = 0, hn, i; u16 tk = 0; u32 t; char *q;
  for (;;) {
    if (vp.hx) hvis();
    con_brk(); if (!keysw) { if (nodraw) draw(); else of(); con_brk(); if (!keysw) stat(); }
    if (esc) {                          /* ESC alone, for a moment: the end */
      while (!keysw) { hal_sleep(5); con_brk(); if (++tk > 12) break; }
      if (!keysw) c = 27; else c = key();
      esc = 0;
      if (c == 27) goto quit;
      if (isdg(c)) c = c == '0' ? 0xFA : 0xF0 + (c - '0');
      else if (c == 'r') { vp.rul = vp.rul == 2 ? 0 : vp.rul + 1; dg(V_RULER); nodraw = 1; endof(); if (end >= size && !vp.hx) { t = last(); if (top_ > t) top_ = t; } continue; }
      else if (c == 'v') c = 0xB1; else if (c == '<') c = 0xB2; else if (c == '>') c = 0xB6; else continue;
    } else c = key();
    hn = num; if (isdg(c) && !ed) { num = (u8)c; continue; } num = 0;
    if (ed && c != 9 && edkey(c)) continue;
    switch (c) {
    case 27: esc = 1; tk = 0; continue;
    case 0xF3: case 0xFA: case 0xF0: case 'q':
    quit: if (leave_()) return 0; continue;
    case 0xF1: dg(V_HELP); continue;
    case 0xF2: if (!vp.hx) { vp.unw ^= 1; left = 0; top_ = lb(top_); nodraw = 1; keys(); continue; }
      if (fs->type != S_FILE || mem) { dg(V_NOED); continue; }
      ed ^= 1; nib = 0; hline_(cur); keys(); continue;
    case 0xF4: vp.hx ^= 1; ed = fnd = 0; if (vp.hx) { cur = top_; top_ &= ~15ul; } else top_ = rowof(cur); nodraw = 1; keys(); dg(V_RULER); continue;
    case 0xF5: w->num = size; if (!dg(V_GOTO)) goto_(vp.gt); continue;
    case 0xF6: if (vp.hx) save(); continue;
    case 0xF7: case '/': case '?': ask: strcpy(w->in, vp.pat); if (c < 0x80 && c != 'n') vp.back = c == '?'; if (!dg(V_SEARCH) && w->in[0]) { strcpy(vp.pat, w->in); search(0); } continue;
    case 'n': case 0xFF: if (!vp.pat[0]) goto ask; search(0); continue;
    case 'N': search(vp.back ? 1 : 2); continue;
    case 19: search(1); continue;
    case 18: search(2); continue;
    case 0xF8: if (!leave_()) continue; if (fs->type != S_FILE && !mem) continue;
      vp.raw ^= 1; str_close(fs); fs = 0; if (openf()) { dg(V_ERR); if (!fs) { fs = str_mem(); str_rewind(fs); size = 0; } } home(); keys(); continue;
    case 0xF9: vp.fmt ^= 1; nodraw = 1; keys(); continue;
    case 6: case 2: next(c == 2); keys(); continue;
    case 'm': if (hn) mk[hn - '0'] = vp.hx ? cur : top_; continue;
    case 'r': if (hn) { t = mk[hn - '0']; if (t > size) t = 0; if (vp.hx) { cur = t; top_ = t & ~15ul; } else top_ = t; nodraw = 1; fnd = 0; } continue;
    case 0xB2: case 'g': top_ = cur = 0; fnd = nib = 0; left = 0; nodraw = 1; dg(V_RULER); continue;
    case 0xB6: case 'G': fnd = 0; top_ = last(); if (vp.hx && size) cur = size - 1; nodraw = 1; continue;
    }
    if (vp.hx) {
      t = cur; i = nib; nib = 0;
      switch (c) {
      case 9: nib = i; txt ^= 1; hline_(t); break;
      case 0xB8: if (i) hline_(t); else if (t) { hmove(t - 1); if (!txt) { nib = 1; hline_(cur); } } break;
      case 0xBC: if (!i && !txt) { nib = 1; hline_(t); } else if (t + 1 < size) hmove(t + 1); else nib = i; break;
      case 0xB0: case 'k': case 'y': if (t >= 16) hmove(t - 16); goto kn;
      case 0xB4: case 'j': if (t + 16 < size) hmove(t + 16); else if (size && (t ^ (size - 1)) & ~15ul) hmove(size - 1);
      kn: if (i) { nib = 1; if (!nodraw) hline_(cur); } break;
      case 1: case 0xB9: hmove(t & ~15ul); break;
      case 5: case 0xBD: t |= 15; if (t >= size) t = size ? size - 1 : 0; hmove(t); break;
      case 0xB5: case 22: case ' ': case 'f': i = TH; { u32 o = top_; page(i); if (o == top_) { nodraw = 0; break; } cur += top_ - o; if (cur >= size) cur = size - 1; } break;
      case 0xB1: case 'b': { u32 o = top_; page(-TH); cur -= o - top_; } break;
      }
      continue;
    }
    switch (c) {
    case 0xB4: case 'j': case 'e': case 13: case 14: case 0xA0: down(); break;
    case 0xB0: case 'k': case 'y': case 16: case 0xA8: up_(); break;
    case 0xB5: case ' ': case 'f': case 22: page(TH); break;
    case 0xB1: case 'b': case 0xA4: case 8: page(-(i8)TH); break;
    case 'd': page(TH / 2); break;
    case 'u': page(-(i8)(TH / 2)); break;
    case 0xB8: case 'h': case 0xB9: case 0xBC: case 'l': case 0xBD: case 0xBA: case 0xBE: case 1:
      if (!vp.unw) break;
      { u16 l = left; i = c == 0xB9 || c == 0xBD || c == 0xBA || c == 0xBE ? 10 : 1; if (c == 1) l = 0; else if (c == 'l' || (c & 0xFC) == 0xBC) l += i; else l = l > i ? l - i : 0; if (l != left) { left = l; nodraw = 1; if (vp.rul) dg(V_RULER); } } break;
    }
  }
}
/* f: a file, or (s) the title of a stream with size bytes. fl: 1 hex, 2 the text as it is. 0 = ok */
u8 BANKED(mcview)(cc *f, Str *s, u32 z, u8 fl, u32 line) {
  u8 r = 0;
  banklk = B46; w = xm(sizeof(Mv)); memset(w, 0, sizeof(Mv)); vp.hx = fl & 1; bp = 0; bl = 0; on = li = 0;
  ch = 0; nch = 0; fs = 0; mem = txt = ed = 0; memset(mk, 0, sizeof(mk));
  if (s) { fs = s; size = z; nm = sdup(f); } else { nm = fs_abs(f); r = openf(); }
  if (r) { xf(nm); if (fs) str_close(fs); xf(w); banklk = 0; return 1; }
  basg = extis(f, ".bas"); ss = (u8)seg_get(); mc_scr(3); li = 0; home();
  if (line > 1) { w->num = line; goto_(0); }
  keys(); dg(V_RULER); loop();
  mc_scr(0); if (ss) seg_put(ss); if (!s && fs) str_close(fs); xf(w->pt); xf(ch); xf(nm); xf(w); con_x = 0; banklk = basg = 0;
  return 0;
}
#endif
