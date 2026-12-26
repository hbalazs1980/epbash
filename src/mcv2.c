/* mcview: its dialogs and what else does not need the text of the file (the bank of mcv.c is full) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#include "mcv.h"
#define ob mc_ob
extern u8 banklk;
static Mv *w; static Vp *vp; static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; con_brk(); }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static void op(cc *s, u8 n) { for (; n && *s; n--) oc(*s++); for (; n; n--) oc(' '); }
static void pal(cc *c) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(c[i]); of(); }
static i16 key(void) { i16 c; of(); if (intr) { intr = 0; return 0xFA; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 0xFA; } return c; }

static u8 hexd(u8 c) { return isdg(c) ? c - '0' : (c = lo(c), c >= 'a' && c <= 'f') ? c - 'a' + 10 : 255; }
static void keys(void) {
  static cc *const k[] = { "Help", "UnWrap", "Quit", "Hex", "Goto", "", "Search", "Raw", "Format", "Quit" }; u8 i, n; cc *s;
  at(23, 0);
  for (i = 0; i < 10; i++) {
    ik(1); if (i == 9) os("10"); else { oc(' '); oc('1' + i); } ik(5); s = k[i];
    if (i == 1) s = vp->hx ? w->ed ? "View" : "Edit" : vp->unw ? "Wrap" : s;
    if (i == 3 && vp->hx) s = "Ascii"; if (i == 5 && vp->hx) s = "Save"; if (i == 6 && vp->hx) s = "HxSrch"; if (i == 7 && vp->raw) s = "Parse"; if (i == 8 && vp->fmt) s = "Unform";
    for (n = 0; *s; n++) oc(*s++); for (; n < 6 && i < 9; n++) oc(' ');
  }
  ik(1); oc(25); of();
}
static void ruler(void) {
  u8 y = vp->rul == 1 ? 1 : 22, i, n; u16 l = !vp->unw ? 0 : w->left; char t[6];
  if (!vp->rul || vp->hx) return;
  at(y, 0); ik(3); for (i = 0; i < 80; i++) { n = (u8)((l + i) % 10); oc(n == 5 ? '*' : !n ? B_V : B_H); }
  y = y == 1 ? 2 : 21; at(y, 0); memset(w->cell, ' ', 80);
  for (i = 0; i < 80; i++) if ((l + i) % 10 == 0 && l + i) { ltoa10(l + i, t); n = strlen(t) - 1; if (n > i) memcpy(w->cell, t + n - i, i + 1); else memcpy(&w->cell[i - n], t, n + 1); }
  w->cell[80] = 0; os(w->cell); of();
}
/* ---- dialogs: a line to type in, choices, buttons --------------------- */
static u8 bx, by_, bw, sv;
static void bar(u8 y, char a, char b) { at(y, bx); ik(5); oc(a); rep(B_H, bw - 2); oc(b); }
static void box(u8 wd, u8 h, cc *t) {
  u8 i, n = strlen(t); bw = wd; bx = (80 - wd) >> 1; by_ = ((24 - h) >> 1) - 1; sv = w->ss && !scr_sav(w->ss, 0) ? 1 : 0; li = 0;
  bar(by_, B_TL, B_TR); at(by_, bx + ((wd - n - 2) >> 1)); oc(' '); os(t); oc(' ');
  for (i = 1; i < h - 1; i++) { at(by_ + i, bx); oc(B_V); rep(' ', wd - 2); oc(B_V); }
  bar(by_ + h - 1, B_BL, B_BR); of();
}
static void shut(void) { of(); if (sv) scr_sav(w->ss, 1); else w->all = 1; li = 0; con_brk(); }
static void btns(cc *b, u8 y, u8 f) { cc *p; u8 n = 0, i = 0; for (p = b; *p; p += strlen(p) + 1) n += strlen(p) + 5; at(by_ + y, bx + ((bw + 1 - n) >> 1)); for (p = b; *p; p += strlen(p) + 1, i++) { ik(i == f ? 1 : 5); os(!i ? "[< " : "[ "); os(p); os(!i ? " >]" : " ]"); ik(5); oc(' '); } }
static u8 say(cc *t, cc *a, cc *b) {    /* the number of the button, 255: ESC */
  u8 n = strlen(a) + 4, f = 0, k = 0; cc *p; i16 c; if (n < 30) n = 30;
  for (p = b; *p; p += strlen(p) + 1) k++;
  box(n, 5, t); at(by_ + 1, bx + ((n - strlen(a)) >> 1)); os(a); bar(by_ + 2, B_L, B_R);
  for (;;) {
    btns(b, 3, f); c = key();
    if (c == 27 || c == 0xFA) { f = 255; break; } if (c == 13) break;
    if (c == 9 || c == 0xBC || c == 0xB4) f = f + 1 < k ? f + 1 : 0; else if (c == 0xB8 || c == 0xB0) f = f ? f - 1 : k - 1;
    else for (k = 0, p = b; *p; p += strlen(p) + 1, k++) if (up((u8)c) == (u8)*p) { f = k; shut(); return f; }
  }
  shut(); return f;
}
static cc dis[] = "Dismiss\0", okc[] = "OK\0Cancel\0", ync[] = "Yes\0No\0Cancel\0", yn[] = "Yes\0No\0";
static cc *const rs_[] = { "Normal", "Regular expression", "Hexadecimal", "Wildcard search", "Case sensitive", "Backwards", "Whole words" };
static cc *const rg[] = { "Line number", "Percents", "Decimal offset", "Hexadecimal offset" };
/* se: the search, else the places. The text is in w->in; 1 = OK */
static u8 ask(u8 se) {
  u8 n = se ? 7 : 4, f = 0, i, l, p, wd = se ? 56 : 36, h = se ? 11 : 10, y0 = se ? 4 : 3, s, first = 1, a, la = 0; char *t = w->in; u8 *o = &vp->cs; i16 c;
  box(wd + 2, h, se ? "Search" : "Goto"); if (se) { at(by_ + 1, bx + 2); os("Enter search string:"); }
  bar(by_ + y0 - 1, B_L, B_R); bar(by_ + h - 3, B_L, B_R); if (!se) y0 = 3; p = l = strlen(t);
  for (;;) {                            /* f: 0 the line, 1-n the choices, then the buttons */
    for (i = 0; i < n; i++) {
      at(by_ + y0 + (i & 3), bx + (i < 4 ? 2 : 28)); ik(i + 1 == f ? 1 : 5);
      if (i < 4) os((se ? vp->type : vp->gt) == i ? "(*) " : "( ) "); else os(o[i - 4] ? "[x] " : "[ ] "); os(se ? rs_[i] : rg[i]);
    }
    s = p > wd - 4 ? p - (wd - 4) : 0; at(by_ + y0 - 2, bx + 2); ik(1); op(t + s, wd - 2); if (!f) { at(by_ + y0 - 2, bx + 2 + p - s); ik(5); oc(p < l ? t[p] : ' '); }
    ik(5); btns(okc, h - 2, f > n ? f - n - 1 : 9);
    c = key();
    if (c == 27 || c == 0xFA) { shut(); return 0; }
    if (c == 13) { shut(); return f != n + 2; }
    if (c == 9 || c == 0xB4) { f = f == n + 2 ? 0 : f + 1; continue; }
    if (c == 0xB0) { f = f ? f - 1 : n + 2; continue; }
    if (f > n) { if (c == 0xB8 || c == 0xBC) f = f == n + 1 ? n + 2 : n + 1; else if (c == ' ') { shut(); return f != n + 2; } continue; }
    if (f) { if (c == ' ') { if (f > 4) o[f - 5] ^= 1; else if (se) vp->type = f - 1; else vp->gt = f - 1; } continue; }
    if (c == 0xB8) { if (p) p--; } else if (c == 0xBC) { if (p < l) p++; } else if (c == 1 || c == 0xB9) p = 0; else if (c == 5 || c == 0xBD) p = l;
    else if (c == 0xA4 || c == 8) { if (p) { p--; memmove(t + p, t + p + 1, l - p); l--; } }
    else if (c == 0xA0 || c == 4) { if (p < l) { memmove(t + p, t + p + 1, l - p); l--; } }
    else if (c == 21) { p = l = 0; t[0] = 0; } else if (c == 11) { l = p; t[l] = 0; }
    else {
      if (c > 0x80 && c < 0xA0) { a = la == (u8)c && p ? acckey((u8)c, (u8)t[p - 1]) : 0; if (a) { t[p - 1] = (char)a; continue; } la = (u8)c; if (!(c = acckey(la, 0))) continue; } else { la = 0; if (c < 32 || c > 126) continue; }
      if (first) { t[0] = 0; p = l = 0; }
      if (l < 58) { memmove(t + p + 1, t + p, l - p + 1); t[p++] = (char)c; l++; }
    }
    first = 0;
  }
}
static u8 prep(void) {                  /* w->pt, w->pln; 0: nothing to look for */
  char *t = utfout(vp->pat); cc *q; Sb b; u8 h, l, ty = vp->type;
  xf(w->pt); w->pt = 0;
  if (ty == 2) {                        /* 41 0x42 "text" */
    sb_init(&b);
    for (q = t; *q; ) {
      if (*q == '"') { q++; while (*q && *q != '"') sb_c(&b, *q++); if (*q) q++; continue; }
      if (*q == '0' && lo((u8)q[1]) == 'x') q += 2;
      if ((h = hexd((u8)*q)) > 15) { q++; continue; } q++; l = hexd((u8)*q); if (l > 15) l = h, h = 0; else q++; sb_c(&b, (char)(h << 4 | l));
    }
    w->pln = (u8)b.n; xf(t); t = sb_done(&b);
  } else if (ty == 3) {                 /* * and ? */
    sb_init(&b); for (q = t; *q; q++) { if (*q == '*') sb_s(&b, "(.*)"); else if (*q == '?') sb_s(&b, "(.)"); else { if (!isid((u8)*q) && (u8)*q < 0x80 && *q != ' ') sb_c(&b, '\\'); sb_c(&b, *q); } } xf(t); t = sb_done(&b);
  }
  if (ty != 2) w->pln = strlen(t); w->pt = (u8 *)t; return w->pln != 0;
}
static void oops(void) { char *t = xm(66); fs_errstr(fs_err, t); t[60] = 0; say("Error", t, dis); xf(t); }
static void next(u8 back) {             /* w->a: the name; the one after or before it in its directory (heap), or 0 */
  Dir *d; Ent *e; char *dir, *b = xm(14), *bn, *nm = w->a; u8 k; i16 c;
  bn = (char *)basen(nm); dir = sdup(nm); k = (u8)(bn - nm); dir[k] = 0; if (k > 3 && dir[k - 1] == '/') dir[k - 1] = 0; if (!k) { xf(dir); dir = sdup(dot); }
  b[0] = 0; d = xm(sizeof(Dir)); e = xm(sizeof(Ent));
  if (!fs_opendir(d, dir)) while (fs_readdir(d, e)) {
    if (e->attr & A_DIR || e->name[0] == '.' || (mcop & 2 && e->attr & 6)) continue;
    c = strcmp(e->name, bn); if (back) c = -c;
    if (c > 0 && (!b[0] || (back ? strcmp(e->name, b) > 0 : strcmp(e->name, b) < 0))) strcpy(b, e->name);
  }
  xf(d); xf(e);
  w->a = b[0] ? k ? joinpath(dir, b) : sdup(b) : 0; xf(dir); xf(b);
}
static u8 num(void) {                   /* what was typed: w->num is the line or the place in the file, 0 = ok */
  char *t = w->in; u8 h; u32 v = 0, z = w->num;
  if (!t[0]) return 1;
  if (vp->gt == 3) { if (t[0] == '0' && lo((u8)t[1]) == 'x') t += 2; for (; (h = hexd((u8)*t)) < 16; t++) v = v << 4 | h; } else v = (u32)atol_(t);
  if (vp->gt == 1) v = v >= 100 ? z : z > 40000000ul ? z / 100 * v : z * v / 100;
  w->num = v; return 0;
}
static u8 wsave(void) {                 /* the changed bytes into the file; 0 = ok */
  i16 h = fs_open(w->a, 4); u8 i, r = 0;
  if (h < 0) { oops(); return 1; }
  for (i = 0; i < w->nch && !r; i++) { fs_seek((u8)h, w->ch[i].o); if (fs_write((u8)h, &w->ch[i].v, 1) != 1) r = 1; }
  if (fs_close((u8)h)) r = 1; if (r) oops(); return r;
}
static void help(void) {
  static cc *const h[] = { "F1  this help                        F2  wrap lines on, off (hex: edit)", "F4  text, hex                        F5  go to a line, percent, place", "F7  search   / forward   ? backwards", "n  the next one     N  the other way   C-s forward   C-r backwards",
    "F8  raw, parsed (BASIC listings)     F9  formatted: bold, underlined", "UP DOWN k j   a line                 LEFT RIGHT h l   sideways (not wrapped)", "SPACE f C-v   C-DOWN   a page down   b Esc v   C-UP   a page up", "d u  half a page                     g G   Esc < Esc >   the ends", "C-LEFT, C-RIGHT   ten columns",
    "0-9 m  a bookmark here               0-9 r  back to the bookmark", "Esc r  ruler above, below, off       C-f C-b  the next, last file", "", "Hex: arrows move the cursor, TAB goes to the text side and back,", "F2 lets you type new bytes, F6 writes them into the file.", "", "F3 F10 q  or Esc Esc  quit          Esc 1 ... Esc 0  =  F1 ... F10" };
  u8 i; box(78, 20, "Help: mcview");
  for (i = 0; i < 16; i++) { at(by_ + 2 + i, bx + 2); os(h[i]); } key(); shut();
}
u8 BANKED(mcv_dlg)(u8 k, Mv *w_) {
  u8 r = 0; w = w_; vp = &w->v; on = li = 0;
  switch (k) {
  case V_SEARCH: r = !ask(1); break;
  case V_GOTO: w->in[0] = 0; r = ask(0) ? num() : 1; break;
  case V_SAVE: r = wsave(); break;
  case V_HELP: help(); break;
  case V_NOFND: say("Search", "Search string not found", dis); break;
  case V_CONT: r = say("Search done", "Continue from beginning?", yn); break;
  case V_CONTE: r = say("Search done", "Continue from end?", yn); break;
  case V_STOP: say("Search", "Stopped", dis); break;
  case V_QUIT: r = say("Quit", "The file was modified. Save it?", ync); break;
  case V_NOED: say("Edit", "This cannot be edited here", dis); break;
  case V_FULL: say("Edit", "Save the changes first (F6)", dis); break;
  case V_ERR: oops(); break;
  case V_PREP: r = prep(); break;
  case V_NEXT: case V_LAST: next(k == V_LAST); break;
  case V_KEYS: keys(); break;
  case V_RULER: ruler(); break;
  }
  return r;
}
i16 BANKED(c_mcview)(i16 n, char **v) { /* mcview [+line] file ... */
  i16 i, st = 0; u8 any = 0; u32 line = 0; Str *s, *m = 0;
  for (i = 1; i < n; i++) {
    if (v[i][0] == '+' && isdg(v[i][1])) { line = (u32)atol_(v[i] + 1); continue; }
    if (v[i][0] == '-' && v[i][1]) continue;
    any = 1;
    if (!tty(1)) { if ((s = str_open(v[i], 0)) != 0) { str_copy(s, fd[1]); str_close(s); } else goto bad; }
    else if (mcview(v[i], 0, 0, 0, line)) { bad: errfs(v[0], v[i]); st = 1; }
    line = 0;
  }
  if (any) return st;
  if (tty(0)) { errs("usage", v[0], "[+line] file ..."); return 2; }
  if (!tty(1)) { str_copy(fd[0], fd[1]); return 0; }
  s = fd[0];
  if (s->type != S_MEM || s->rp != (s->nseg || s->spill >= 0 ? 0 : s->wp) || s->pos) { m = str_mem(); str_copy(s, m); str_rewind(m); s = m; }
  { char *t = sdup("(pipe)"); mcview(t, s, s->wp, 0, 0); xf(t); }
  if (m) str_close(m);
  return 0;
}
#endif
