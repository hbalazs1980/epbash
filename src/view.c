/* less and the viewer of mc: text with word wrap, or hex; only what is on the screen is read */
#include "sh.h"
#ifdef HOST
i16 BANKED(c_less)(i16 n, char **v) {   /* not on a screen: cat */
  i16 i = 1; Str *s;
  do {
    s = i < n ? str_open(v[i], 0) : fd[0];
    if (!s) { errfs(v[0], v[i]); return 1; }
    if (i < n) s = bas_str(s);
    str_copy(s, fd[1]); if (i < n) str_close(s);
  } while (++i < n);
  return 0;
}
u8 viewer(Str *s, u32 size, cc *title, u8 hex) { (void)size; (void)title; (void)hex; str_copy(s, fd[1]); return 0; }
#else
#include "mc.h"
u8 b_hline(char *q, u8 *in, u8 n, u8 k, u8 st); u8 b_hlang(cc *f); u8 rtrim(char *q);
#define ob mc_ob
#define VB 512
#define VH 23
typedef struct { Str *s; u32 size, vo, rs[VH + 1], mo, me; char pat[31]; char cell[80]; u8 ink[80]; u8 b[VB]; u8 ib[4]; char it[40]; u8 lg, st; u16 ad; } Vw;     /* lg: the language (hl.c), st: what is open where the line behind the screen begins, ad: the address of the byte 0 */
static u8 bsv;                          /* the next text is the list of a BASIC program */
static Vw *w; u16 plain(cc *p, u16 max);
static u8 on, li, hx, col, nlf;         /* hx: 0 text, 1 hex, 2 instructions; col: the line has colours; nlf: it ends with a line of the text */
 static u8 *bp; static u16 bl;       /* bp, bl: the next bytes of the block */
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

/* ---- the bytes: seekto(offset), then nx() ------------------------- */
static void blk(u32 o) {                /* the block of the offset o comes into w->b */
  Str *s = w->s; u8 sg = (u8)(o >> 14); u16 k = (u16)o & 0x3FFF;
  w->vo = o;
  if (s->type == S_FILE) { fs_seek(s->h, o); fs_read(s->h, w->b, VB); }
  else if (sg < s->nseg) far_rd(s->segs[sg], k, w->b, VB);
  else if (s->spill >= 0) { fs_seek((u8)s->spill, o - ((u32)s->nseg << 14)); fs_read((u8)s->spill, w->b, VB); }
  else memcpy(w->b, s->buf + k, BUFSZ - k);
}
static void seekto(u32 o) {
  u32 b = o & ~(u32)(VB - 1); u16 k = (u16)o & (VB - 1);
  if (o >= w->size) { bl = 0; w->vo = b; bp = 0; return; }
  if (b != w->vo || !bp) blk(b);
  bp = w->b + k; bl = w->size - b > VB ? VB - k : (u16)(w->size - o);
}
static i16 nx(void) {
  if (!bl) { if (!bp || w->vo + VB >= w->size) return -1; seekto(w->vo + VB); con_brk(); }
  bl--; return *bp++;
}
static u8 utf(u8 c) {                    /* an UTF-8 character that begins with c: 80h + the number of the accented letter (scrn.c), or a sign for it */
  static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1 };
  i16 d; u8 i, g = 0;
  if (c < 0xC2 || c > 0xEF) return '.';
  d = nx();
  if ((d & 0xC0) != 0x80) { if (d >= 0) { bp--; bl++; } return '.'; }
  if (c == 0xC2 && (u8)d == 0xA3) return 0x9A;
  if (c >= 0xE0) { i = (u8)nx(); return c != 0xE2 || d != 0x80 ? '?' : i > 0x97 && i < 0xA0 ? '"' : i == 0xA6 ? '~' : '-'; }
  if (c == 0xC3 && !(d & 0x20)) { g = 9; d |= 0x20; }
  if (c == 0xC5 && !(d & 1)) { g = 9; d++; }
  for (i = 0; i < 9; i++) if (ac[i] == (u8)d && (c == 0xC5) == (i == 5 || i == 8) && c < 0xC6 && c != 0xC4 && c != 0xC2) return 0x80 + g + i;
  return '?';
}
static u32 pos_(void) { return bp ? w->vo + (bp - w->b) : w->size; }

/* ---- a line of the screen: cell, ink; returns the offset of the next one */
static const char hd[] = "0123456789abcdef";
static u32 row(u32 o) {
  u8 x = 0, sx = 0, in = 1, k; i16 c; u32 so = 0; u8 hl; char *q = w->cell; u8 *iq = w->ink;
  memset(q, ' ', 80); memset(iq, 1, 80); seekto(o); col = hx; nlf = 1;
  if (hx == 2) {                        /* an instruction */
    u16 a = (u16)o + w->ad;
    for (k = 0; k < 4; k++) w->ib[k] = (u8)nx();
    k = dis_row(w->ib, a, w->it); if (k > w->size - o) k = (u8)(w->size - o);
    for (c = 0, x = 12; c < 4; c++, x -= 4) { q[c] = hd[(u8)(a >> x) & 15]; iq[c] = 3; }
    for (x = 0, q += 6, iq += 6; x < k; x++, q += 3, iq += 3) {
      sx = w->ib[x]; q[0] = hd[sx >> 4]; q[1] = hd[sx & 15]; if (o + x >= w->mo && o + x < w->me) iq[0] = iq[1] = 7;
      w->cell[50 + x] = sx < 32 || sx > 126 ? '.' : (char)sx; w->ink[50 + x] = 5;
    }
    memcpy(w->cell + 20, w->it, strlen(w->it)); b_hline(w->cell + 20, w->ink + 20, 28, 2, 0);
    return o + k;
  }
  if (hx) {
    u8 r = 28;
    for (k = 0; k < 8; k++, r -= 4) { q[k] = hd[(u8)(o >> r) & 15]; iq[k] = 3; }
    in = w->me > o && w->mo < o + 16;
    for (k = 0, q += 10; k < 16; k++) {
      if ((c = nx()) < 0) break;
      if (k == 8) q++;
      if (in && o + k >= w->mo && o + k < w->me) { x = q - w->cell; iq[x] = iq[x + 1] = iq[61 + k] = 7; }
      *q++ = hd[(u8)c >> 4]; *q = hd[c & 15]; q += 2;
      if (c < 32 || c > 126) c = '.';
      w->cell[61 + k] = (char)c;
    }
    return o + k;
  }
  hl = w->me > o && w->mo < o + 400; if (hl) col = 1;
  for (;;) {
    if (!hl && x < 80 && bl) {          /* ordinary characters at once */
      k = 80 - x; if (bl < k) k = (u8)bl;
      k = (u8)plain((char *)bp, k);
      if (k) {
        memcpy(q + x, bp, k); if (in != 1) { memset(iq + x, in, k); col = 1; }
        bp += k; bl -= k; x += k;
        for (hl = x; k; k--) if (q[--hl] == ' ') { sx = hl + 1; so = pos_() - (x - sx); break; }
        hl = 0; continue;
      }
    }
    c = nx();
    if (c < 0 || c == '\n') return pos_();
    if (c == '\r') continue;
    if (c == 27) {                      /* colours: ESC [ n m */
      if ((c = nx()) == '[') { k = 0; while ((c = nx()) >= 0 && isdg((u8)c)) k = k * 10 + (c - '0'); in = k == 32 ? 3 : k == 36 || k == 34 ? 5 : k == 31 || k == 33 ? 7 : 1; }
      continue;
    }
    if (x == 80) {                      /* the line goes on below: from the last word */
      nlf = 0;
      if (sx > 30 && c != ' ') { memset(q + sx, ' ', 80 - sx); return so; }
      while (c == ' ' || c == '\r') c = nx();
      if (c < 0 || c == '\n') { nlf = 1; return pos_(); } return pos_() - 1;
    }
    if (c == '\t') { x = (x + 8) & 0x78; sx = x; so = pos_(); continue; }
    if (c >= 0x80) c = utf((u8)c);
    else if (c < 32 || c == 127) c = '.';
    if (w->me && !((u32)(pos_() - 1 - w->mo) >= w->me - w->mo)) iq[x] = 7; else { iq[x] = in; if (in != 1) col = 1; }
    q[x++] = (char)c;
    if (c == ' ') { sx = x; so = pos_(); }
  }
}
static u32 rowc(u32 o) {                /* a line with the colours of the language */
  o = row(o);
  if (w->lg && !hx) { w->st = b_hline(w->cell, w->ink, rtrim(w->cell), w->lg, w->st); if (nlf) w->st = 0; col = 1; }
  return o;
}
static void paint(u8 y) {
  u8 i, j, k, n = rtrim(w->cell); char *q = w->cell; u8 *iq = w->ink;
  at(y, 0);
  if (!col) { ik(1); of(); if (n) scr_put(w->cell, n); }
  else for (i = 0; i < n; i = j) { k = iq[i]; for (j = i + 1; j < n && (iq[j] == k || q[j] == ' '); j++) ; if (on + (j - i) > 115) of(); ik(k); memcpy(ob + on, q + i, j - i); on += j - i; }
  if (n < 80) oc(25);
  of();
}
static u32 lbeg(u32 o);
static void draw(u32 top) { u8 y;
  w->st = 0; if (w->lg && top && !hx) { u32 p; seekto(top - 1); if (*bp != '\n') for (p = lbeg(top); p < top; ) p = rowc(p); }
  for (y = 0; y < VH; y++) { w->rs[y] = top; if (top < w->size) top = rowc(top); else memset(w->cell, ' ', 80); paint(y); } w->rs[VH] = top; }
/* k lines up from the offset o */
static u32 lbeg(u32 o) {                /* the beginning of the line of text before o */
  u16 k = 0; u32 p = o - 1; u8 *b; u16 i;
  while (p && k < 4000) {
    seekto(p - 1); b = bp; i = b - w->b + 1;
    while (i) { if (*b == '\n') return w->vo + (b - w->b) + 1; b--; i--; k++; }
    p = w->vo;
  }
  return p;
}
static u32 ups(u32 o, u8 k) {
  u32 a[32], p; u8 n, m;
  if (hx == 1) { p = (u32)k << 4; o = (o + 15) & ~15ul; return o > p ? o - p : 0; }
  while (k && o) {
    n = 0;
    if (hx) { m = k << 2; p = o > m ? o - m : 0; } else p = lbeg(o);
    for (; p < o; ) { a[n & 31] = p; n++; p = row(p); }
    m = n > 32 ? 32 : n; if (m > k) m = k;
    k -= m; o = a[(n - m) & 31];
  }
  return o;
}
static void bar(cc *title) {
  char t[12]; u32 e = w->rs[VH]; u8 p;
  con_brk(); if (keysw) return;
  if (e > w->size) e = w->size;
  for (p = 0; p < 24 && title[p]; p++) ;
  at(VH, 0); ik(5); oc(' '); { u8 i; for (i = 0; i < p; i++) oc(title[i]); for (; i < 13; i++) oc(' '); }
  ltoa10(e, t); oc(' '); os(t); oc('/'); ltoa10(w->size, t); os(t); oc(' ');
  p = w->size > 40000000 ? 0 : w->size ? (u8)(e * 100 / w->size) : 100; ltoa10(p, t); os(t); os("% ");
  ik(1); os(hx ? " b g G  / n N  h " : " SPACE b page  g G ends  / n N find  h "); os(hx == 1 ? w->s->type == S_FILE ? "text  d code  e edit" : "text  d code" : "hex"); if (hx == 2) os("  d text"); os("  q"); oc(25); of();
}
static u8 ask(cc *p) {                  /* the text to look for */
  u8 n = 0; i16 c; char *b = w->pat; char old = b[0];
  for (;;) {
    at(VH, 0); ik(7); os(p); ik(1); { u8 i; for (i = 0; i < n; i++) oc(b[i]); } ik(5); oc(' '); ik(1); oc(25);
    c = key();
    if (c == 13) { if (n) b[n] = 0; else b[0] = old; return b[0]; }
    if (c == 27) { if (n) b[0] = 0; return 0; }
    if (c == 0xA4 || c == 8) { if (n) n--; } else if (c >= 32 && c < 127 && n < 30) b[n++] = lo((u8)c);
  }
}
static u8 fold(i16 c) {                 /* small letters without accents */
  if (c >= 0x80) { c = utf((u8)c); if (c >= 0x80) c = "aeiooouuu"[(c - 0x80) % 9]; }
  return lo((u8)c);
}
static u8 find(u32 o) {                 /* forward from o: mo, me */
  i16 c; u8 k, n = strlen(w->pat), c1 = (u8)w->pat[0], c2 = up(c1), a1 = hx ? c1 : 0xC3, a2 = hx ? c1 : 0xC5; u32 s;      /* (a1, a2: accented letters begin) */
  at(VH, 0); ik(7); os("Searching... (STOP ends it)"); oc(25); of();
  seekto(o);
  for (;;) {
    do {
      if (bl) { u8 *q = bp, *e = bp + bl, x; while (q < e && (x = *q, x != c1 && x != c2 && x != a1 && x != a2)) q++; bl = e - q; bp = q; }
      if ((c = nx()) < 0) return 0;
    } while (c != c1 && c != c2 && c != a1 && c != a2 && !intr);
    if (intr) { intr = 0; return 0; }
    s = pos_() - 1;
    if (fold(c) != c1) continue;
    for (k = 1; k < n; k++) { c = nx(); if (c < 0 || fold(c) != (u8)w->pat[k]) break; }
    if (k == n) { w->mo = s; w->me = pos_(); return 1; }
    if (k > 1) seekto(s + 1);
  }
}
static u32 show(void) {                 /* the line with the found text */
  u32 o, p;
  if (hx) return hx == 2 ? w->mo : w->mo & ~15ul;
  for (o = lbeg(w->mo + 1); (p = row(o)) <= w->mo && p < w->size; o = p) ;
  return ups(o, 3);
}
static u8 mcvw(void) {                  /* mc: is mcview the viewer? bit 3 of mcop: less (mc_vs) */
  char *t; u8 r; if (mcop & 8) return 0;
  t = sdup("mcview"); r = bi_find(t); xf(t); return r;       /* (not on the 720 KB floppy) */
}
u8 BANKED(viewer)(Str *s, u32 size, cc *title, u8 hex) {
  u32 t; i16 c; u8 r;
  if (hex & 64) { hex &= 63; if (mcvw()) return mcview(title, s, size, hex, 0); }
  w = xm(sizeof(Vw)); w->s = s; w->size = size; w->lg = b_hlang(title); if (bsv) w->lg = 1; bsv = 0; basg = w->lg == 1; w->mo = w->me = 0; w->pat[0] = 0; bp = 0; bl = 0; hx = hex; on = 0;
  con_flush(); li = 0; os("\033o\033s"); ik(1); oc(26); of();
  seekto(0); w->ad = size > 16 && !bp[0] && bp[1] == 5 ? 0xF0 : 0;
  t = 0;
  for (;;) {
    draw(t);
  same:
    bar(title);
    c = key(); t = w->rs[0];
    switch (c) {
    case 0xB4: case 13: case 'j':
      if (w->rs[VH] >= size) goto same;
      at(VH, 0); oc(25); os("\033S"); of(); { char l[2]; l[0] = ' '; l[1] = '\n'; scr_out(l, 2); } os("\033s");
      for (r = 0; r < VH; r++) w->rs[r] = w->rs[r + 1];
      w->rs[VH] = rowc(w->rs[VH]); paint(VH - 1); goto same;
    case 0xB0: case 'k': if (!t) goto same; t = ups(t, 1); break;
    case ' ': case 'f': case 0xBC: case 0xB5: if (w->rs[VH] >= size) goto same; t = w->rs[VH]; break;
    case 'b': case 0xB8: case 0xB1: if (!t) goto same; t = ups(t, VH); break;
    case 'g': case '<': case 0xB2: t = hx == 2 && w->ad ? 16 : 0; break;
    case 'G': case '>': case 0xB6: t = ups(size, VH); break;
    case 'h': case 0xF4: hx = hx != 1; t = hx ? t & ~15ul : t ? lbeg(t + 1) : 0; break;
    case 'd': case 'D': hx = hx == 2 ? 0 : 2; if (!hx) { t = t ? lbeg(t + 1) : 0; break; } if (w->ad && t < 16) t = 16; break;
    case 'e': case 'E': case 0xF2: if (s->type != S_FILE) goto same;    /* the bytes can be changed */
      if (hexed(title, w->me ? w->mo : t)) goto same;
      bp = 0; hx = 1; t &= ~15ul; w->mo = w->me = 0; li = 0; con_flush(); os("\033o\033s"); ik(1); oc(26); of(); break;
    case '/': case 0xF7: if (!ask(" Find: ")) goto same; t--;   /* fall through */
    case 'n':
      if (!w->pat[0]) goto same;
      if (c == 'n' && w->me) t = w->mo;
      if (!find(t + 1)) { nf: at(VH, 0); ik(7); os(" Not found "); ik(1); oc(25); key(); goto same; }
      t = show(); break;
    case 'N': {
      u32 lm = w->mo, bo = 0, be = 0, o = 0;
      if (!w->pat[0] || !w->me) goto same;
      while (find(o) && w->mo < lm) { bo = w->mo; be = w->me; o = bo + 1; }
      if (!be) { w->mo = lm; w->me = 0; goto nf; }
      w->mo = bo; w->me = be; t = show(); break; }
    case 'q': case 'Q': case 27: case 0xF3: case 0xFA: goto out;
    default: if (c >= '1' && c <= '9') { t = size / 10 * (u8)(c - '0'); t = hx == 2 ? t : hx ? t & ~15ul : lbeg(t + 1); break; } goto same;
    }
  }
out:
  at(VH, 0); ik(1); oc(25); os("\033S\033O"); of(); con_x = 0; basg = 0;
  xf(w);
  return 0;
}
u8 BANKED(viewf)(cc *f, u8 hex) {       /* a file; 0 = ok */
  Ent *e; Str *s; u32 z; u8 r;
  if (hex & 64) { hex &= 63; if (mcvw()) return mcview(f, 0, 0, hex, 0); }
  e = xm(sizeof(Ent));
  r = fs_stat(f, e); z = e->size; xf(e);
  if (r || !(s = str_open(f, 0))) return 1;
  if (!hex) { Str *t = s; s = bas_str(s); if (s != t) { z = s->wp; bsv = 1; } }
  viewer(s, z, f, hex); str_close(s);
  return 0;
}
i16 BANKED(c_less)(i16 n, char **v) {
  i16 i, st = 0; Str *s, *m; u8 any = 0;
  for (i = 1; i < n; i++) {
    if (v[i][0] == '-' && v[i][1]) continue;        /* (-R, -S...: nothing to do) */
    any = 1;
    if (!tty(1)) { if ((s = str_open(v[i], 0)) != 0) { s = bas_str(s); str_copy(s, fd[1]); str_close(s); } else goto bad; }
    else if (viewf(v[i], 0)) { bad: errfs(v[0], v[i]); st = 1; }
  }
  if (any) return st;
  if (tty(0)) { errs("usage", v[0], "file ..."); return 2; }
  if (!tty(1)) { str_copy(fd[0], fd[1]); return 0; }
  s = fd[0]; m = 0;
  if (s->type != S_MEM || s->rp != (s->nseg || s->spill >= 0 ? 0 : s->wp) || s->pos) { m = str_mem(); str_copy(s, m); str_rewind(m); s = m; }
  viewer(s, s->wp, "(pipe)", 0);
  if (m) str_close(m);
  return 0;
}
#endif
