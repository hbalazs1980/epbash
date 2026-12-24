/* hexedit: bytes are changed in their place (the length of a file never changes, so its clusters and the FAT stay as they are).
   The changes wait in the memory until F2; before anything is written it is checked that the file is still the same. */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
u8 hexed(cc *f, u32 o) { (void)f; (void)o; return 0; }
B(c_hexed) { (void)n; errs(v[0], 0, "needs the screen"); return 2; }
#else
#include "mc.h"
#define ob mc_ob
#define VH 22
#define NR (VH * 16)
typedef struct { u32 o; u8 v, old, done; } Ch;
typedef struct { u32 size, top, cur; Ch *c; u16 nc, mc; i16 h; u8 pn, nb, lp, pat[16]; char s[34]; u8 cell[NR], ch[NR]; u8 b[512]; } He;
static He *w; static cc *nm;
static u8 on, li;
static const char hd[] = "0123456789ABCDEF";
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static void hx4(u32 o) { u8 r = 28, k; for (k = 0; k < 8; k++, r -= 4) oc(hd[(u8)(o >> r) & 15]); }

static u16 raw(u32 o, u8 *b, u16 n) {
  i16 k; if (o >= w->size) return 0;
  if (w->size - o < n) n = (u16)(w->size - o);
  fs_seek((u8)w->h, o); k = fs_read((u8)w->h, b, n);
  return k < 0 ? 0 : k;
}
/* the bytes from the offset o with the changes; m: 1 at the changed ones */
static u16 get(u32 o, u8 *b, u16 n, u8 *m) {
  Ch *c = w->c; u16 i, k; n = raw(o, b, n);
  for (i = w->nc; i; i--, c++) if (c->o >= o && c->o - o < n) { k = (u16)(c->o - o); b[k] = c->v; if (m) m[k] = 1; }
  return n;
}
static void line(u8 y) {
  u8 k, n; u16 i = (u16)y << 4; u32 o = w->top + i; u8 c;
  at(y, 0);
  if (o >= w->size) { ik(1); oc(25); return; }
  n = w->size - o < 16 ? (u8)(w->size - o) : 16;
  ik(3); hx4(o); ik(1); oc(' '); oc(' ');
  for (k = 0; k < 16; k++) {
    if (k == 8) oc(' ');
    if (k < n) { c = w->cell[i + k]; ik(w->ch[i + k] ? 7 : 1); oc(hd[c >> 4]); oc(hd[c & 15]); ik(1); } else { oc(' '); oc(' '); }
    oc(' ');
  }
  oc(' '); for (k = 0; k < n; k++) { c = w->cell[i + k]; ik(w->ch[i + k] ? 7 : 1); oc(c < 32 || c > 126 ? '.' : (char)c); }
  ik(1); oc(25);
}
static void cur(u8 y_) {                /* the cursor (1), or the byte without it */
  u16 i = (u16)(w->cur - w->top); u8 y = (u8)(i >> 4), x = i & 15, c, n = w->ch[i] ? 7 : 1; if (w->cur >= w->size) return;
  c = w->cell[i];
  at(y, 10 + 3 * x + (x > 7)); ik(y_ && !w->pn && !w->nb ? 5 : n); oc(hd[c >> 4]); ik(y_ && !w->pn ? 5 : n); oc(hd[c & 15]);
  at(y, 60 + x); ik(y_ ? w->pn ? 5 : 3 : n); oc(c < 32 || c > 126 ? '.' : (char)c); ik(1);
}
static void draw(void) {
  u8 y;
  memset(w->ch, 0, NR); get(w->top, w->cell, NR, w->ch);
  for (y = 0; y < VH; y++) line(y);
  of();
}
static void go(u32 o) {                 /* the cursor to o; the window follows */
  if (o >= w->size) o = w->size ? w->size - 1 : 0;
  w->cur = o; w->nb = 0;
  if (o < w->top || o - w->top >= NR) {
    o &= ~15ul;
    if (o < w->top && w->top - o <= 128) o = o > 112 ? o - 112 : 0; else if (o >= w->top && o - w->top < NR + 128) o -= 14 * 16; else o = o > 128 ? o - 128 : 0;
    w->top = o; draw();
  }
}
static void bar(void) {
  char t[12]; u8 i; u8 c = w->size ? w->cell[(u16)(w->cur - w->top)] : 0;
  con_brk(); if (keysw) return;
  at(VH, 0); ik(5); oc(' '); for (i = 0; i < 24 && nm[i]; i++) oc(nm[i]);
  os(w->nc ? " *  " : "    "); hx4(w->cur); oc('/'); hx4(w->size); os("  "); ltoa10(c, t); os(t); os("  "); for (i = 128; i; i >>= 1) oc(c & i ? '1' : '0');
  oc(' '); ik(1); oc(25);
  at(VH + 1, 0); ik(1); os(w->pn ? "TAB hex " : "TAB text"); os("  F2 save  F5 go to  F7 find  F8 undo  ESC end  "); oc(25); of();
}
static i16 say(cc *s) { at(VH + 1, 0); ik(7); oc(' '); os(s); oc(' '); ik(1); oc(25); return key(); }
static u8 ask(cc *p) {                  /* w->s */
  u8 n = 0, i; i16 c;
  for (;;) {
    at(VH + 1, 0); ik(7); os(p); ik(1); for (i = 0; i < n; i++) oc(w->s[i]); ik(5); oc(' '); ik(1); oc(25);
    c = key();
    if (c == 13) { w->s[n] = 0; return n; }
    if (c == 27) { w->s[0] = 0; return 0; }
    if (c == 0xA4 || c == 8) { if (n) n--; } else if (c >= 32 && c < 127 && n < 32) w->s[n++] = (char)c;
  }
}
static u8 hexv(char c) { return isdg((u8)c) ? c - '0' : (c = lo((u8)c)) >= 'a' && c <= 'f' ? c - 87 : 99; }
static void find(void) {                /* from the byte after the cursor */
  u32 o = w->cur + 1; u16 n, i; u8 k, lp = w->lp, c = w->pat[0];
  at(VH + 1, 0); ik(7); os("Searching... (STOP ends it)"); ik(1); oc(25); of();
  while (lp && (n = get(o, w->b, 512, 0)) >= lp) {
    con_brk(); if (intr) { intr = 0; return; }
    for (i = 0; i <= n - lp; i++) if (w->b[i] == c) {
      for (k = 1; k < lp && w->b[i + k] == w->pat[k]; k++) ;
      if (k == lp) { go(o + i); return; }
    }
    o += n - lp + 1;
  }
  say("Not found");
}
static u8 pat(void) {                   /* the text, or bytes in hex: 1 = there is something to look for */
  char *s = w->s; u8 a, b, n = 0;
  if (!ask(w->pn ? " Find the text: " : " Find the bytes (3E 05 ...) or \"text: ")) return 0;
  if (w->pn || *s == '"') { if (!w->pn) { s++; if (*s && s[strlen(s) - 1] == '"') s[strlen(s) - 1] = 0; } for (; *s && n < 16; s++) w->pat[n++] = (u8)*s; }
  else while (*s) {
    if (*s == ' ' || *s == ',') { s++; continue; }
    a = hexv(*s++); if (a > 15) { say("Hex digits only, or a \" before a text"); return 0; }
    b = hexv(*s); if (b > 15) b = a, a = 0; else s++;
    if (n < 16) w->pat[n++] = a << 4 | b;
  }
  return (w->lp = n) != 0;
}
static u8 save(void) {                  /* 0 = everything is on the disk */
  Ent *e; Ch *c, *d; u16 n, k; u8 p, r = 1; u32 s;
  if (!w->nc) return 0;
  at(VH + 1, 0); ik(7); os("Saving..."); ik(1); oc(25); of();
  fs_close((u8)w->h);
  e = xm(sizeof(Ent)); p = fs_stat(nm, e) || e->size != w->size; xf(e);
  w->h = p ? -1 : fs_open(nm, 4);
  if (w->h < 0) {
    char *t = xm(66); if (p) strcpy(t, "The file is not the same any more"); else fs_errstr(fs_err, t);
    w->h = fs_open(nm, 0); say(t); xf(t); return 1;
  }
  for (p = 0; p < 2; p++) {             /* first everything is read and compared with the old bytes, then it is written */
    for (c = w->c, n = w->nc; n; n--, c++) c->done = 0;
    for (c = w->c, n = w->nc; n; n--, c++) if (!c->done) {
      s = c->o & ~511ul;
      k = raw(s, w->b, 512);
      for (d = c; d < w->c + w->nc; d++) if ((d->o & ~511ul) == s) {
        u16 i = (u16)d->o & 511; d->done = 1;
        if (i >= k || w->b[i] != d->old) goto bad;
        w->b[i] = d->v;
      }
      if (p) { fs_seek((u8)w->h, s); if (fs_write((u8)w->h, w->b, k) != (i16)k) goto err; }
    }
  }
  r = 0; w->nc = 0;
err:
  if (r) { char *t = xm(66); fs_errstr(fs_err, t); say(t); xf(t); }
  goto end;
bad:
  say(p ? "Disk error" : "The file is not the same any more: nothing was written");
end:
  if (fs_close((u8)w->h)) { say("Disk error"); r = 1; }
  w->h = fs_open(nm, 0);
  return r;
}
static void set(u8 v_) {                /* the byte under the cursor */
  u16 i = (u16)(w->cur - w->top); Ch *c = w->c + w->nc;
  if (w->nb == 1 && w->nc && c[-1].o == w->cur) c[-1].v = v_;
  else {
    if (w->nc == w->mc) { say("Too many changes: save them first (F2)"); return; }
    c->o = w->cur; c->old = w->cell[i]; c->v = v_; w->nc++;
  }
  w->cell[i] = v_; w->ch[i] = 1; cur(0);
}
/* 1 = the file cannot be opened. o: where the cursor stands */
u8 BANKED(hexed)(cc *f, u32 o) {
  Ent *e = xm(sizeof(Ent)); i16 c; u8 r; u32 z;
  r = fs_stat(f, e); z = e->size; if (!r && e->attr & A_DIR) { r = 1; fs_err = 0x98; } xf(e); if (r) return 1;
  w = xm(sizeof(He)); memset(w, 0, sizeof(He)); nm = f; w->size = z;
  if ((w->h = fs_open(f, 0)) < 0) { xf(w); return 1; }
  w->mc = heap_big() > 6000 ? 500 : 150; w->c = xm(w->mc * sizeof(Ch));
  con_flush(); on = 0; li = 0; os("\033s"); ik(1); oc(26); of();
  w->top = (o & ~15ul); if (w->top >= z) w->top = 0;
  w->cur = w->top; draw(); go(o);
  for (;;) {
    bar(); cur(1); { u8 x = (u8)w->cur & 15; at(w->size ? (u8)((u16)(w->cur - w->top) >> 4) : 0, w->pn ? 60 + x : 10 + 3 * x + (x > 7) + w->nb); } c = key(); cur(0); z = w->cur;
    switch (c) {
    case 0xB0: if (z > 15) go(z - 16); break;
    case 0xB4: if (z + 16 < w->size) go(z + 16); break;
    case 0xB8: if (w->nb) w->nb = 0; else if (z) go(z - 1); break;
    case 0xBC: go(z + 1); break;
    case 0xBA: go(z & ~15ul); break;
    case 0xBE: go(z | 15); break;
    case 0xB1: case 0xB5: {             /* a page: the cursor stays in its line */
      u32 t = w->top; if (c == 0xB1) t = t > NR ? t - NR : 0; else if (t + NR < w->size) t += NR; else { go(w->size - 1); break; }
      if (t == w->top) { go(z & 15); break; }
      z = z - w->top + t; w->top = t; w->nb = 0; if (z >= w->size) z = w->size - 1; w->cur = z; draw(); break; }
    case 0xB2: go(0); break;
    case 0xB6: go(w->size - 1); break;
    case 9: w->pn ^= 1; w->nb = 0; break;
    case 0xF2: if (!save()) draw(); break;
    case 0xF5: if (ask(" Go to (hex; =decimal): ")) {
        char *s = w->s; u8 d, b = 16; if (*s == '=') { s++; b = 10; }
        for (z = 0; (d = hexv(*s)) < b; s++) z = z * b + d;
        if (*s) say("Not a number"); else go(z);
      } break;
    case 0xF7: if (pat()) find(); break;
    case 0xF8: case 0x1A: if (w->nc) { Ch *q = w->c + --w->nc; z = q->o; if (z >= w->top && z - w->top < NR) { w->cur = z; w->nb = 0; draw(); } else go(z); } break;
    case 27: case 0xF3: case 0xFA:
      if (w->nc) {
        c = say("Save the changes?  y = yes  n = no  ESC = back"); c = c < 128 ? lo((u8)c) : c;
        if (c == 'y' || c == 'i') { if (save()) break; } else if (c != 'n') break;
      }
      goto out;
    default:
      if (!w->size) break;
      if (w->pn) { if (c >= 32 && c < 127) { u16 k = w->nc; set((u8)c); if (w->cell[(u16)(z - w->top)] == (u8)c || k != w->nc) go(z + 1); } break; }
      if (c < 127 && (r = hexv((char)c)) < 16) {
        u8 v_ = w->cell[(u16)(z - w->top)];
        if (w->nb) { set((v_ & 0xF0) | r); go(z + 1); } else { set((v_ & 15) | r << 4); w->nb = 1; }
      } else if (c == 'n' && w->lp) find();
    }
  }
out:
  at(VH + 1, 0); ik(1); oc(25); os("\033S"); of(); con_x = 0;
  if (w->h >= 0) fs_close((u8)w->h);
  xf(w->c); xf(w);
  return 0;
}
B(c_hexed) {
  if (n != 2) { errs("usage", v[0], "file"); return 2; }
  if (!tty(0) || !tty(1)) { errs(v[0], 0, "needs the screen"); return 2; }
  if (hexed(v[1], 0)) { errfs(v[0], v[1]); return 1; }
  return 0;
}
#endif
