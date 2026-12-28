/* mcedit: the dialogs, the menus and the lists. Their texts are in this bank, so nobody passes any: me_dlg(number, data in the heap). */
#include "sh.h"
#ifndef HOST
#include "mced.h"
#include <stddef.h>
extern u8 ed_on, *mcpal; void mc_pal(void);
static u8 on, li;
#define V '\x92'
#define H '\x93'
#define TL '\x94'
#define TR '\x95'
#define BL '\x96'
#define BR '\x97'
#define LT '\x98'
#define RT '\x99'
static void of(void) { static u8 n; u8 k = on + 16; if (on) scr_put(me->ob, on); on = 0; n += k; if (n < k) con_brk(); }        /* (as in mceds.c) */
static void oc(char c) { if (on >= 112) of(); me->ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 108) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 108) of(); oc(27); oc('I'); oc(n); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void pal(cc *c) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(c[i]); of(); }
static i16 key(void) { i16 c; of(); if (intr) { intr = 0; return 27; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static u16 sv;                          /* the lines that are kept of the picture below + 1, 0: none */
static void open(u8 y, u8 n) { li = on = 0; con_brk(); sv = me->ss && !scr_sav(me->ss, SAVL(y, n)) ? 1 | SAVL(y, n) : 0; con_brk(); }
static void shut(void) { of(); if (sv) scr_sav(me->ss, sv); else me->redr = 1; li = 0; con_brk(); }
static u8 bx, by, bw, bh;
static void hbar(u8 y, char a, char b) { at(y, bx); ik(5); oc(a); rep(H, bw - 2); oc(b); }
static void box(u8 y, u8 w, u8 h, cc *t) {
  u8 i, n = strlen(t);
  bw = w; bh = h; bx = (80 - w) >> 1; by = y;
  hbar(y, TL, TR); if (n) { at(y, bx + ((w - n - 2) >> 1)); oc(' '); os(t); oc(' '); }
  for (i = 1; i < h - 1; i++) { at(y + i, bx); oc(V); rep(' ', w - 2); oc(V); }
  hbar(y + h - 1, BL, BR); of();
}
static u8 tops(u8 h) { return ((24 - h) >> 1) - (h < 13 ? 2 : h < 16 ? 1 : 0); }

/* ---- a dialog from a table: x, y inside of the frame */
typedef struct { u8 t, y, x; cc *s; u16 o; u8 n; } It;
#define O(f) offsetof(Me, f)
enum { TXT = 1, EDT, CHK, RAD, NMB, SEP, VAR };       /* VAR: a text at the place o; EDT: a line, o = the text, n = its width; RAD: n = the value */
static cc ok[] = "OK\0Cancel\0", yn[] = "Yes\0No\0", dis[] = "Dismiss\0";
#define OPTS(y) \
  { SEP, y, 0, 0, 0, 0 }, { RAD, y + 1, 1, "Normal", O(o.stype), 0 }, { RAD, y + 2, 1, "Regular expression", O(o.stype), 1 }, { RAD, y + 3, 1, "Hexadecimal", O(o.stype), 2 }, { RAD, y + 4, 1, "Wildcard search", O(o.stype), 3 }, \
  { CHK, y + 1, 27, "Case sensitive", O(o.scase), 0 }, { CHK, y + 2, 27, "Backwards", O(o.sback), 0 }, { CHK, y + 3, 27, "In selection", O(o.ssel), 0 }, { CHK, y + 4, 27, "Whole words", O(o.sword), 0 }
static const It isea[] = { { TXT, 1, 1, "Enter search string:", 0, 0 }, { EDT, 2, 1, 0, O(pat), 52 }, OPTS(3), { 0 } };
static const It irep[] = { { TXT, 1, 1, "Enter search string:", 0, 0 }, { EDT, 2, 1, 0, O(pat), 52 }, { TXT, 3, 1, "Enter replacement string:", 0, 0 }, { EDT, 4, 1, 0, O(rep), 52 }, OPTS(5), { 0 } };
static const It icon[] = { { VAR, 1, 1, 0, O(msg), 52 }, { TXT, 2, 1, "Replace with:", 0, 0 }, { VAR, 3, 1, 0, O(rep), 52 }, { 0 } };
static const It igot[] = { { TXT, 1, 1, "Enter line:", 0, 0 }, { EDT, 2, 1, 0, O(in), 34 }, { 0 } };
static const It iqui[] = { { VAR, 1, 1, 0, O(msg), 46 }, { TXT, 2, 11, "Save before close?", 0, 0 }, { 0 } };
static const It isas[] = { { TXT, 1, 1, "Enter file name:", 0, 0 }, { EDT, 2, 1, 0, O(in), 58 }, { SEP, 3, 0, 0, 0, 0 }, { TXT, 4, 1, "Change line breaks to:", 0, 0 }, { RAD, 5, 1, "Do not change", O(lbn), 9 }, { RAD, 6, 1, "Unix format (LF)", O(lbn), 0 },
  { RAD, 7, 1, "Windows/DOS format (CR LF)", O(lbn), 1 }, { RAD, 8, 1, "Macintosh format (CR)", O(lbn), 2 }, { 0 } };
static const It ivar[] = { { VAR, 1, 1, 0, O(msg), 66 }, { 0 } };
static const It ifil[] = { { TXT, 1, 1, "Enter file name:", 0, 0 }, { EDT, 2, 1, 0, O(in), 50 }, { 0 } };
static const It isor[] = { { TXT, 1, 1, "Enter sort options (see man sort) separated by whitespace:", 0, 0 }, { EDT, 2, 1, 0, O(in), 58 }, { 0 } };
static const It iext[] = { { TXT, 1, 1, "Enter shell command(s):", 0, 0 }, { EDT, 2, 1, 0, O(in), 58 }, { 0 } };
static const It iopt[] = { { TXT, 1, 2, "Wrap mode", 0, 0 }, { RAD, 2, 3, "None", O(o.wrap), 0 }, { RAD, 3, 3, "Dynamic paragraphing", O(o.wrap), 1 }, { RAD, 4, 3, "Type writer wrap", O(o.wrap), 2 },
  { TXT, 6, 2, "Tabulation", 0, 0 }, { CHK, 7, 3, "Fake half tabs", O(o.half), 0 }, { CHK, 8, 3, "Backspace through tabs", O(o.bstab), 0 }, { CHK, 9, 3, "Fill tabs with spaces", O(o.fill), 0 }, { TXT, 10, 3, "Tab spacing:", 0, 0 }, { NMB, 10, 16, 0, O(o.tabsp), 3 },
  { TXT, 1, 36, "Other options", 0, 0 }, { CHK, 2, 37, "Return does autoindent", O(o.autoi), 0 }, { CHK, 3, 37, "Confirm before saving", O(o.conf), 0 }, { CHK, 4, 37, "Save file position", O(o.savp), 0 }, { CHK, 5, 37, "Visible trailing spaces", O(o.vtr), 0 }, { CHK, 6, 37, "Visible tabs", O(o.vtab), 0 },
  { CHK, 7, 37, "Syntax highlighting", O(o.syn), 0 }, { CHK, 8, 37, "Cursor after inserted block", O(o.after), 0 }, { CHK, 9, 37, "Persistent selection", O(o.pers), 0 }, { CHK, 10, 37, "Group undo", O(o.group), 0 }, { TXT, 11, 37, "Word wrap line length:", 0, 0 }, { NMB, 11, 60, 0, O(o.wlen), 3 }, { 0 } };
static const It ismo[] = { { RAD, 1, 1, "Quick save", O(o.smode), 0 }, { RAD, 2, 1, "Safe save", O(o.smode), 1 }, { RAD, 3, 1, "Do backups with following extension:", O(o.smode), 2 }, { EDT, 3, 42, 0, O(o.bext), 4 }, { 0 } };
static const It irpt[] = { { TXT, 1, 1, "Repeat the macro how many times?", 0, 0 }, { EDT, 2, 1, 0, O(in), 34 }, { 0 } };
static const It idlm[] = { { TXT, 1, 1, "Press the macro's hotkey (ESC: back)", 0, 0 }, { 0 } };
static const It imac[] = { { TXT, 1, 1, "Press the macro's new hotkey (ESC: back)", 0, 0 }, { 0 } };
static const It ilit[] = { { TXT, 1, 1, "Press any key:", 0, 0 }, { 0 } };
static const It ibig[] = { { TXT, 1, 1, "Block is large, you may not be able to undo this action", 0, 0 }, { 0 } };
static const It iabo[] = { { TXT, 1, 3, "mcedit of EPBASH", 0, 0 }, { TXT, 3, 3, "An editor for the Enterprise 128 that looks and works", 0, 0 }, { TXT, 4, 3, "like the mcedit of the Midnight Commander of Linux.", 0, 0 }, { TXT, 5, 3, "It is a program of our own, without code from there.", 0, 0 }, { 0 } };
static const struct { const It *i; cc *t; u8 w, h; cc *b; } dl[] = {
  { isea, "Search", 56, 10, "OK\0Find all\0Cancel\0" }, { irep, "Replace", 56, 12, ok }, { icon, "Confirm replace", 56, 6, "Replace\0All\0Skip\0Cancel\0" }, { igot, "Goto line", 38, 5, ok }, { iqui, "Close file", 50, 5, "Yes\0No\0Cancel\0" },
  { isas, "Save As", 62, 11, ok }, { ivar, "Save file", 0, 4, "Save\0Cancel\0" }, { ifil, "Save block", 54, 5, ok }, { ifil, "Insert file", 54, 5, ok }, { ifil, "Load", 54, 5, ok }, { isor, "Run sort", 62, 5, ok }, { iext, "Paste output of external command", 62, 5, ok },
  { iopt, "Editor options", 70, 14, ok }, { ismo, "Edit Save Mode", 50, 6, ok }, { ilit, "Insert literal", 21, 3, "" }, { ivar, "Search", 0, 4, dis }, { ivar, "Error", 0, 4, dis }, { imac, "Save macro", 46, 3, "" }, { idlm, "Delete macro", 42, 3, "" }, { irpt, "Repeat last commands", 40, 5, ok },
  { ibig, "Warning", 60, 4, "Continue\0Cancel\0" }, { ivar, "File exists", 0, 4, "Overwrite\0Cancel\0" }, { iabo, "About", 60, 9, "OK\0" }, { 0 } };
static void item(const It *i, u8 f, u8 p, u8 s) {        /* f: it has the keys (p: the cursor of a line, s: its first character on the screen) */
  u8 *q = (u8 *)me + i->o, k; char t[6];
  at(by + i->y, bx + 1 + i->x); ik(5);
  switch (i->t) {
  case TXT: os(i->s); break;
  case VAR: op((char *)q, i->n < bw - 4 ? i->n : bw - 4); break;
  case SEP: hbar(by + i->y, LT, RT); break;
  case CHK: case RAD: if (f) ik(1); if (i->t == CHK) { os(*q ? "[x] " : "[ ] "); } else os(*q == i->n ? "(*) " : "( ) "); os(i->s); ik(5); break;
  case NMB: ltoa10(*q, t); q = (u8 *)t; s = 0; /* fall through */
  case EDT: k = strlen((char *)q); ik(1); op(k > s ? (char *)q + s : "", i->n); if (f) { at(by + i->y, bx + 1 + i->x + p - s); ik(3); k = q[p]; oc(k ? k : '_'); } ik(5); break;
  }
}
static u8 btn(cc *b, i8 f) {            /* the line of the buttons; how many */
  u8 n = 0, w = 0, i; cc *p;
  for (p = b; *p; p += strlen(p) + 1) { n++; w += strlen(p) + 5; }
  if (!n) return 0;
  at(by + bh - 2, bx + 1 + ((bw - 1 - w) >> 1)); 
  for (p = b, i = 0; i < n; i++, p += strlen(p) + 1) { ik(i == f ? 1 : 5); os(!i ? "[< " : "[ "); os(p); os(!i ? " >]" : " ]"); ik(5); oc(' '); }
  return n;
}
static u8 dialog(u8 d) {                /* the number of the button, 255: ESC */
  const It *it = dl[d].i, *i; cc *b = dl[d].b; u8 n, nb, f = 0, w = dl[d].w, h = dl[d].h + (*b ? 1 : 0), y, r, first = 1; i8 j; i16 c; char *t; u8 p = 0, s = 0, l; char nt[6]; static u8 la;
  if (!w) { w = strlen(me->msg) + 4; if (w < 30) w = 30; }
  y = tops(h); if (d == D_CONF) y = me->arow < 11 ? 13 : 3;
  open(y, h); box(y, w, h, dl[d].t); if (*b) hbar(y + h - 3, LT, RT);
  for (n = 0, i = it; i->t; i++) { item(i, 0, 0, 0); n++; }
  nb = btn(b, -1); if (!nb) { of(); return 0; }
  for (f = 0; f < n && it[f].t != EDT && (f || it[f].t != RAD); f++) ;     /* the first line to type in, else the first button */
  if (f == n) for (f = 0; f < n && (it[f].t == TXT || it[f].t == VAR || it[f].t == SEP); f++) ;
  c = 0; la = 0;
  for (;; ) {
    i = it + f; t = (char *)me + i->o; if (f < n && i->t == NMB) t = nt;
    if (f < n && (i->t == EDT || i->t == NMB)) { if (i->t == NMB) { ltoa10(*((u8 *)me + i->o), nt); } p = strlen(t); first = 1; }
  again:
    s = 0; if (f < n && i->t == EDT && p >= i->n) s = p - i->n + 1;
    if (f < n) item(i, 1, p, s); btn(b, f < n ? -1 : f - n);
    c = key();
    if (c == 27 || c == 0xFA) { r = 255; break; }
    if (c == 13) { r = f < n ? 0 : f - n; break; }
    if (f < n && (i->t == EDT || i->t == NMB)) {
      u8 m = i->t == NMB ? 3 : i->o == O(o.bext) ? 3 : i->o == O(in) ? 70 : 60; l = strlen(t);
      if (c == 0xB8) { if (p) p--; first = 0; goto again; } if (c == 0xBC) { if (p < l) p++; first = 0; goto again; }
      if (c == 1 || c == 0xB9) { p = 0; first = 0; goto again; } if (c == 5 || c == 0xBD) { p = l; first = 0; goto again; }
      if (c == 0xA4 || c == 8 || c == 0xA0 || c == 4) { if (c == 0xA4 || c == 8) { if (!p) goto again; p--; } if (p < l) memmove(t + p, t + p + 1, l - p); first = 0; goto num; }
      if (c == 11 || c == 21) { t[c == 11 ? p : 0] = 0; if (c == 21) p = 0; goto num; }
      if (c > 0x80 && c < 0xA0) { u8 o = la == (u8)c && p, a = acckey((u8)c, o ? (u8)t[p - 1] : 0); la = (u8)c; if (!a) goto again; if (o) { t[p - 1] = (char)a; goto again; } c = a; goto put; }
      if (c >= 32 && c < 127) {
        la = 0;
      put:
        if (first) { t[0] = 0; p = l = 0; } first = 0;
        if (l < m) { memmove(t + p + 1, t + p, l - p + 1); t[p++] = (char)c; }
      num:
        if (i->t == NMB) { i32 v = atol_(t); *((u8 *)me + i->o) = v > 250 ? 250 : (u8)v; }
        goto again;
      }
    }
    if (f < n) item(i, 0, p, 0);
    if (c == ' ' && f < n) { u8 *q = (u8 *)me + i->o; if (i->t == CHK) *q = !*q; else if (i->t == RAD) { *q = i->n; for (l = 0; l < n; l++) if (it[l].t == RAD && it[l].o == i->o) item(it + l, 0, 0, 0); } continue; }
    if (c == ' ') { r = f - n; break; }
    j = c == 9 || c == 0xB4 || c == 0xBC ? 1 : c == 0xB0 || c == 0xB8 ? -1 : 0;
    if (j) do { f += j; if (f == 255) f = n + nb - 1; if (f == n + nb) f = 0; } while (f < n && (it[f].t == TXT || it[f].t == VAR || it[f].t == SEP));
    else if (f >= n || !(it[f].t == EDT)) { cc *q; u8 k; for (q = b, k = 0; *q; q += strlen(q) + 1, k++) if (lo((u8)*q) == lo((u8)c)) { r = k; goto end; } }
  }
end:
  shut();
  if (d == D_CONF && r == 255) r = 3;
  return r;
}

/* ---- the menus: ~ stands before the letter that chooses the line */
typedef struct { cc *t, *k; u8 c; } Mi;
static const Mi mf[] = { { "~Open file...", "", C_OPEN }, { "~New", "C-n", C_NEW }, { "~Close", "Esc q", C_CLOSE }, { "~History...", "Esc E", C_HIST }, { 0, 0, 1 }, { "~Save", "F2", C_SAVE }, { "Save ~as...", "Esc F2", C_SAVEAS }, { 0, 0, 1 }, { "~Insert file...", "S-F5", C_INSF }, { "Co~py to file...", "C-f", C_BLK }, { 0, 0, 1 },
  { "~User menu...", "S-F8", C_UMENU }, { 0, 0, 1 }, { "A~bout...", "", C_ABOUT }, { 0, 0, 1 }, { "~Quit", "S-F2", C_QUIT }, { 0, 0, 0 } };
static const Mi me_[] = { { "~Undo", "C-u", C_UNDO }, { "~Redo", "Esc r", C_REDO }, { 0, 0, 1 }, { "~Toggle ins/overw", "Ins", C_INS }, { 0, 0, 1 }, { "To~ggle mark", "F3", C_MARK }, { "~Mark columns", "S-F3", C_CMARK }, { "Mark ~all", "", C_MALL }, { "U~nmark", "", C_UNMARK }, { 0, 0, 1 }, { "Cop~y", "F5", C_COPY }, { "Mo~ve", "F6", C_MOVE }, { "~Delete", "F8", C_REMOVE },
  { 0, 0, 1 }, { "C~opy to clipfile", "C-Ins", C_CCOPY }, { "~Cut to clipfile", "S-Del", C_CCUT }, { "Pa~ste from clipfile", "S-Ins", C_CPASTE }, { 0, 0, 1 }, { "~Beginning", "Esc <", C_TOP }, { "~End", "Esc >", C_BOT }, { 0, 0, 0 } };
static const Mi ms[] = { { "~Search...", "F7", C_FIND }, { "Search ~again", "S-F7", C_AGAIN }, { "~Replace...", "F4", C_REPL }, { 0, 0, 1 }, { "~Toggle bookmark", "Esc k", C_BM }, { "~Next bookmark", "Esc j", C_BMN }, { "~Prev bookmark", "Esc i", C_BMP }, { "~Flush bookmarks", "Esc o", C_BMF }, { 0, 0, 0 } };
static const Mi mc_[] = { { "~Go to line...", "Esc l", C_GOTO }, { "~Toggle line state", "Esc n", C_NUMS }, { "Go to matching ~bracket", "Esc b", C_BRACK }, { "Toggle s~yntax highlighting", "C-s", C_SYN }, { 0, 0, 1 }, { "~Find declaration", "Esc Enter", C_DECL }, { "Back from ~declaration", "Esc -", C_DBACK }, { "For~ward to declaration", "Esc +", C_DFWD }, { 0, 0, 1 },
  { "~Refresh screen", "C-l", C_REFR }, { 0, 0, 1 }, { "~Start/Stop record macro", "C-r", C_MACRO }, { "Delete macr~o...", "", C_DELM }, { "Record/Repeat ~actions", "", C_REPT }, { 0, 0, 1 }, { "Run a ~command (screen)", "C-o", C_SCREEN }, { 0, 0, 0 } };
static const Mi mo[] = { { "Insert ~literal...", "C-q", C_LIT }, { "Insert ~date/time", "", C_DATE }, { 0, 0, 1 }, { "~Format paragraph", "Esc p", C_PARA }, { "~Sort...", "Esc t", C_SORT }, { "~Paste output of...", "Esc u", C_EXT }, { "~Complete word", "Esc Tab", C_COMPL }, { 0, 0, 0 } };
static const Mi mw[] = { { "~Next", "Esc w", C_NEXT }, { "~Previous", "", C_PREV }, { "~List...", "", C_WLIST }, { 0, 0, 0 } };
static const Mi mp[] = { { "~General...", "", C_GEN }, { "Save ~mode...", "", C_SMODE }, { "Syntax ~highlighting...", "Esc e", C_LANG }, { 0, 0, 1 }, { "Menu ~file", "", C_MNUF }, { 0, 0, 1 }, { "~Save setup", "", C_SETUP }, { 0, 0, 0 } };
static const Mi *const mm[] = { mf, me_, ms, mc_, mo, mw, mp }; static cc *const mt[] = { "File", "Edit", "Search", "Command", "Format", "Window", "Options" }; static const u8 mx[] = { 1, 10, 19, 30, 42, 53, 64 };
static void mbar(u8 s, u8 o) {          /* o: the one that was chosen before, 255: the whole line */
  u8 i; if (o == 255) { at(0, 0); ik(5); rep(' ', 80); }
  for (i = 0; i < 7; i++) if (o == 255 || (i == s) != (i == o)) { at(0, mx[i]); ik(i == s ? 1 : 5); oc(' '); os(mt[i]); oc(' '); }
}
static void mline(const Mi *m, u8 i, u8 x, u8 w, u8 kw, u8 sel) {
  u8 n = 0, h = 0; cc *q, *z = 0; m += i; at(2 + i, x); ik(5);
  if (!m->t) { oc(LT); rep(H, w); oc(RT); return; }
  oc(V); ik(sel ? 1 : 5); oc(' ');
  for (q = m->t; *q; q++) { if (*q == '~') { z = q + 1; h = n; continue; } oc(*q); n++; }
  rep(' ', w - 1 - kw - n); op(m->k, kw); ik(5); oc(V);
  if (z) { at(2 + i, x + 2 + h); ik(sel ? 3 : 0x45); oc(*z); ik(5); }   /* (its letter comes last: so the line is only one piece) */
}
static u8 menu(void) {                  /* the command, 0: none */
  static u8 m, cur[7]; const Mi *t; u8 n, w, kw, x, k, i, r = 0, down = 0, o = 255; i16 c; cc *q; static cc hot[] = "fescmwo";
  if (m > 6) m = 0;
  open(1, 22); me->msg[0] = 0;
  for (;;) {
    mbar(m, o); o = m; t = mm[m];
    if (!down) {                        /* only the bar has the keys: ENTER or an arrow opens the menu, as in Linux */
      c = key();
      if (c == 27 || c == 0xFA || c == 0xF9) goto out;
      if (c == 0xB8 || c == 0xBC || c == 9) m = c == 0xB8 ? m ? m - 1 : 6 : m < 6 ? m + 1 : 0;
      else if (c == 13 || c == 0xB0 || c == 0xB4) down = 1;
      else for (i = 0; i < 7; i++) if (hot[i] == lo((u8)c)) { m = i; down = 1; }
      continue;
    }
 w = kw = 0;
    for (n = 0; t[n].t || t[n].c; n++) if (t[n].t) { i = strlen(t[n].t); if (i > w) w = i; i = strlen(t[n].k); if (i > kw) kw = i; }
    w += kw + 1; x = mx[m]; if (x + w + 2 > 80) x = 78 - w; k = cur[m]; if (k >= n || !t[k].t) k = 0;
    at(1, x); ik(5); oc(TL); rep(H, w); oc(TR); for (i = 0; i < n; i++) mline(t, i, x, w, kw, i == k); at(2 + n, x); oc(BL); rep(H, w); oc(BR);
    for (;;) {
      c = key(); i = k;
      if (c == 27 || c == 0xFA || c == 0xF9) goto out;
      if (c == 13) { r = t[k].c; cur[m] = k; goto out; }
      if (c == 0xB8 || c == 0xBC || c == 9) { cur[m] = k; m = c == 0xB8 ? m ? m - 1 : 6 : m < 6 ? m + 1 : 0; break; }
      if (c == 0xB0) { do k = k ? k - 1 : n - 1; while (!t[k].t); }
      else if (c == 0xB4) { do k = k + 1 < n ? k + 1 : 0; while (!t[k].t); }
      else for (i = 0; i < n; i++) if (t[i].t) { for (q = t[i].t; *q != '~'; q++) ; if (lo((u8)q[1]) == lo((u8)c)) { r = t[i].c; cur[m] = i; goto out; } }
      if (i < n && i != k) { mline(t, i, x, w, kw, 0); mline(t, k, x, w, kw, 1); }
    }
    of(); if (sv) scr_sav(me->ss, SAVL(1, n + 2) | 1); else { u8 y; ik(1); for (y = 1; y < 23; y++) { at(y, 0); oc(25); } } li = 0;
  }
out:
  if (sv) sv = down ? SAVL(1, n + 2) | 1 : 0; else me->redr = 1;
  of(); if (sv) scr_sav(me->ss, sv); li = 0; return r;
}
/* ---- a list: the title is in me->in. The number of the line, 0xFFFF: ESC; hot: the first letters choose, too */
static u16 pick(Vec *v, u8 hot, u16 cur) {
  u16 t = 0, i; u8 w = strlen(me->in) + 4, h = v->n > 16 ? 16 : v->n, n, y; i16 c; u16 r = 0xFFFF;
  for (i = 0; i < v->n; i++) { n = strlen(v->v[i]) + 4; if (n > w) w = n; } if (w > 74) w = 74; if (w < 30) w = 30;
  y = tops(h + 2); open(y, h + 2); box(y, w, h + 2, me->in);
  for (;;) {
    if (cur < t) t = cur; if (cur >= t + h) t = cur - h + 1;
    con_brk();
    if (!keysw) for (n = 0; n < h; n++) { at(by + 1 + n, bx + 1); ik(t + n == cur ? 1 : 5); oc(' '); op(v->v[t + n], w - 4); oc(' '); }
    c = key();
    if (c == 27 || c == 0xFA) break;
    if (c == 13) { r = cur; break; }
    if (c == 0xB0) cur = cur ? cur - 1 : v->n - 1; else if (c == 0xB4) { if (++cur >= v->n) cur = 0; }
    else if (c == 0xB1 || c == 0xB3 || c == 0xB8) cur = cur > h ? cur - h : 0; else if (c == 0xB5 || c == 0xB7 || c == 0xBC) { cur += h; if (cur >= v->n) cur = v->n - 1; }
    else if (hot) for (i = 0; i < v->n; i++) if (v->v[i][0] == (char)c) { r = i; goto out; }
  }
out:
  shut(); return r;
}
static cc help[] =
  "F2 save       ESC F2 save as...\0F3 mark       SHIFT+F3 columns\0F5 copy  F6 move  F8 delete the block\0F4 replace    F7 search\0SHIFT+F7 search again\0SHIFT+F5 insert a file\0C-f the block into a file\0C-u undo      ESC r redo\0"
  "C-y delete the line\0C-k delete to the end of the line\0ESC d  ESC ERASE delete a word\0C-Ins S-Del S-Ins clipfile\0C-n new file  ESC w next file\0S-F1 menu     S-F2 or ESC ESC quit\0ESC < ESC > the ends of the text\0"
  "SHIFT+arrows mark\0ESC, arrow mark columns\0ALT+up, down a page\0ALT+left, right ends of the line\0CTRL+left, right words\0CTRL+up, down scroll\0ESC l go to a line\0ESC n line numbers\0ESC _ tabs and blanks\0ESC b matching bracket\0ESC k j i o bookmarks\0"
  "ESC p format the paragraph\0ESC t sort the block\0ESC u output of a command\0ESC TAB complete the word\0ESC ENTER find the declaration\0C-r macro     C-q literal\0C-s colours   C-o a command\0";
static void hlp(void) {
  cc *q; u8 i;
  open(1, 20); box(1, 76, 20, "Help: ESC stands for ALT, C- for CTRL");
  for (q = help, i = 0; *q; q += strlen(q) + 1, i++) { at(3 + i % 17, i < 17 ? 4 : 43); os(q); }
  key(); shut();
}
/* ---- the whole text is to be drawn: which rows can stay (they stand in the bank of the menus because the one of the screen is full) */
static u16 nextl(u16 o) {               /* the beginning of the next line */
  Win *w = &me->w; u16 k, r, p, m = 80;
  while (o < w->size) {
    p = o; k = w->gs - o; if (o >= w->gs) { p += w->gl; k = w->size - o; }
    if (k > m) k = m; r = 0x4000 - (p & 0x3FFF); if (k > r) k = r;
    far_rd(w->sg[(u8)(p >> 14)], p & 0x3FFF, me->tb, k); r = lfscan((cc *)me->tb, k); o += r; if (r < k) return o + 1;
    m = TBUF;
  }
  return w->size + 1;
}
#define pa ((u16 *)me->buf)[100]
#define pb ((u16 *)me->buf)[101]
static void part(u16 a, u16 b, u16 o, u16 e) {  /* the part of a..b in the line o..e */
  if (a >= b || b <= o || a >= e) { pa = pb = 0; return; }
  pa = a > o ? a - o : 0; pb = (b < e ? b : e) - o;
}
static u8 other(Pic *p, u16 o, u16 e, Pic *q, u16 u, u16 v) {   /* does the line o..e look different with p than with q, where it was u..v? */
  u16 x, y;
  if (p->col | q->col) {
    x = p->col && p->b >= o && p->a < e; y = q->col && q->b >= u && q->a < v;
    if (x != y || x && (p->c1 != q->c1 || p->c2 != q->c2)) return 1;
  }
  part(p->col ? 0 : p->a, p->col ? 0 : p->b, o, e); x = pa; y = pb; part(q->col ? 0 : q->a, q->col ? 0 : q->b, u, v);
  if (x != pa || y != pb) return 1;
  part(p->f1, p->f2, o, e); x = pa; y = pb; part(q->f1, q->f2, u, v); return x != pa || y != pb;
}
/* Between the texts of then and now the first lo_ and the last sf bytes are the same: the beginning of a line in one of these parts tells which row it was.
   The rows change places, todo says which ones are to be drawn */
#define LPT 0x3914u
static void plan(void) {
  u16 *nr = (u16 *)me->buf, *ad = nr + WH0; u8 *src = (u8 *)(ad + WH0), *us = src + WH0, y, i, j = 0, ok, fix, mv = 0, *c = me->cell2; Pic *n = &me->pn, *q = &me->pc; u16 o = me->w.tp, d, e, *rs = me->rs, k, r, sfx;
  d = n->size - q->size; sfx = me->sf < n->size ? n->size - me->sf : 0; memset(us, 0, WH0); memset(src, 0xFF, WH0); memset(me->todo, 1, WH0);
  ok = me->stl != 0xFFFF && n->left == q->left && n->lang == q->lang && !n->nb && !q->nb && !memcmp(n->op, q->op, 5) && !(n->op[4] && n->nl != q->nl);
  fix = scr_roll(1, 0, 0);              /* 1: the rows cannot be moved */
  for (y = 0; y < WH0; y++) {
    nr[y] = o; e = 0;
    if (ok) for (i = j; i < WH0; i++) {
      k = rs[i]; r = rs[i + 1];
      if (o > n->size) { if (k <= q->size) continue; e = o; }           /* (a row behind the end) */
      else if (k == o && r <= me->lo_ && k < r) e = r;
      else if (o >= sfx && (u16)(o - d) == k && k <= q->size) e = r + d;
      else continue;
      if (fix && i != y) { e = 0; break; }
      me->todo[y] = o <= n->size && (other(n, o, e, q, k, r) || me->bk >= k && me->bk < r);
      src[y] = i; j = i + 1; us[i] = 1; if (i != y) mv = 1; break;
    }
    o = e ? e : o > n->size ? o : nextl(o);
  }
  if (mv) {                             /* a new row gets its own place or one that nobody needs */
    for (y = 0; y < WH0; y++) { far_rd(0xFF, LPT + ((u16)(y + 1) << 4), c, 2); ad[y] = *(u16 *)c; if (src[y] == 0xFF && !us[y]) { src[y] = y; us[y] = 1; } }
    for (y = i = 0; y < WH0; y++) {
      if (src[y] == 0xFF) { while (us[i]) i++; src[y] = i++; }
      if (src[y] != y) { *(u16 *)c = ad[src[y]]; far_wr(0xFF, LPT + ((u16)(y + 1) << 4), c, 2); }
    }
  }
  me->bk = 0xFFFF; memcpy(rs, nr, WH0 * 2); rs[WH0] = o; me->stl = me->w.tl;
}
u16 BANKED(me_dlg)(u8 d, void *p) {
  static Opt keep; Opt *k; u8 r;
  switch (d) {
  case D_MENU: return menu();
  case D_PICK: return pick((Vec *)p, 1, 0);
  case D_WLIST: return pick((Vec *)p, 0, 0);
  case D_HELP: hlp(); return 0;
  case D_OPEN:                          /* the screen of the editor */
    if (!mcpal) mc_pal();
    con_flush(); li = on = 0; os("\033o\033s"); ik(1); pal("\4\4\4\4\4\4\4\4"); oc(26); pal((cc *)mcpal); return 0;
  case D_SHUT: li = on = 0; pal("\0\0\0\0\0\0\0\0"); ik(1); oc(26); pal("\0\377\0\222\0\266\0\333"); os("\033S\033O"); of(); con_x = 0; return 0;
  case D_UNDER: shut(); return 0;
  case D_PLAN: plan(); return 0;
  }
  k = xm(sizeof(Opt)); memcpy(k, &me->o, sizeof(Opt)); (void)keep;
  r = dialog(d); if (r == 255) memcpy(&me->o, k, sizeof(Opt));
  if (!me->o.tabsp) me->o.tabsp = 8;
  xf(k); return r;
}
#endif
