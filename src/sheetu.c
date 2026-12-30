/* sheet: the screen and the keys, and the reading of a file (sheet.c has the cells) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#endif
#include "mcv.h"
#ifdef HOST
#define con_brk()
#endif
u8 BANKED(sh_load)(Str *s, Sh *x) {     /* the file into the cells (SO_OPEN was there); 1: no memory */
  Sb b; i16 c; u8 qu = 0, was = 0, i, col = 0, wd, sep = x->sep, full = 0; u16 row = 0, k, n; u16 ct[3]; u8 first = 1, nl0 = 0, lastc = 0;
  n = sfill(s); memset(ct, 0, 6);
  if (n > 2 && (u8)s->buf[s->pos] == 0xEF && (u8)s->buf[s->pos + 1] == 0xBB) { s->pos += 3; n -= 3; x->bom = 1; }
  for (k = 0; k < n; k++) { c = s->buf[s->pos + k]; if (c == '"') qu ^= 1; else if (!qu) { if (c == '\n') break; if (c == '\r') x->crlf = 1; if (c == ';') ct[0]++; if (c == ',') ct[1]++; if (c == '\t') ct[2]++; } }
  qu = 0; if (!sep) sep = ct[2] && ct[2] >= ct[0] && ct[2] >= ct[1] ? '\t' : ct[0] && ct[0] * 2 >= ct[1] ? ';' : ',';
  x->sep = sep; sb_init(&b);
  for (;;) {
    c = sgetc(s); if (intr) { x->cut = 1; break; }
    if (qu) {
      if (c < 0) x->cut = 1; else { if (c == '"') { c = sgetc(s); if (c == '"') { sb_c(&b, '"'); continue; } qu = 0; } else { if (b.n < 250) sb_c(&b, (char)c); else x->cut = 1; continue; } }
    }
    if (c == '\r') { i16 d = sgetc(s); if (d == '\n' || d < 0) c = d; else { sb_c(&b, '\r'); c = d; } }
    if (c == '"' && !b.n && !was) { qu = was = 1; nl0 = 0; continue; }
    if (c >= 0 && c != sep && c != '\n') { nl0 = 0; if (b.n < 250) sb_c(&b, (char)c); else x->cut = 1; continue; }
    if (c < 0 && nl0) break;
    if (b.n || was) {
      if (row >= 1024 || col >= 64) x->cut = 1;
      else { if (b.n) memcpy(x->t, b.p, b.n); x->t[b.n] = 0; wd = *x->t == '=' ? 8 : b.n > 28 ? 28 : (u8)b.n; if (x->wid[col] < wd + 1) x->wid[col] = wd + 1; x->r = row; x->c = col; x->fl = was && *x->t != '=' ? 8 : 0; full = sh_op(SO_PUT, x); }
    }
    b.n = 0; was = 0; if (full) { x->cut = 1; break; }
    if (c == sep) { if (col < 255) col++; nl0 = 0; continue; }
    if (first) lastc = col; else if (lastc != col) x->ragged = 1; first = 0; if (col >= x->cols && col < 64) x->cols = col + 1; col = 0; if (row < 1024) { row++; if (row > x->rows) x->rows = row; }
    if (c < 0) break; nl0 = 1; con_brk();
  }
  xf(sb_done(&b)); for (i = 0; i < 64; i++) if (x->wid[i] < 6) x->wid[i] = x->wid[i] ? 6 : 9;
  x->r = x->c = 0; x->t[0] = 0; x->fl = 0; sh_op(SO_PUT, x); return full;
}
#ifndef HOST
#undef ROWS
#include "mcvd.h"
static Sh *x; static u16 tr; static u8 lc, mod, mark; static i16 pend;   /* the first row and column on the screen; r2, c2: the other end of the mark; pend: a key for led */
#define ROWS 20
/* a line to type in; what ended it. fresh: the first character begins a new text */
static i16 led(u8 y, u8 x0, u8 wd, char *t, u8 max, u8 fresh) {
  u8 l, p, s; i16 c; char *u;
  utfin(t); p = l = strlen(t);
  for (;;) {
    s = p >= wd ? p - wd + 1 : 0; at(y, x0); ik(1); op(t + s, wd); at(y, x0 + p - s); ik(5); oc(p < l ? t[p] : ' ');
    if (pend) { c = pend; pend = 0; } else c = key();
    if (c == 0xB8) { if (p) p--; } else if (c == 0xBC) { if (p < l) p++; } else if (c == 1 || c == 0xBB || c == 0xBA) p = 0; else if (c == 5 || c == 0xBF || c == 0xBE) p = l;
    else if (c == 0xA4 || c == 8) { if (p) { p--; memmove(t + p, t + p + 1, l - p); l--; } }
    else if (c == 0xA0 || c == 4) { if (p < l) { memmove(t + p, t + p + 1, l - p); l--; } }
    else if (c == 21) { l = p = 0; t[0] = 0; }
    else {
      u8 a = acckey((u8)c, p ? (u8)t[p - 1] : 0);
      if (a) { if (p && (u8)t[p - 1] >= 0x80 && (u8)t[p - 1] < 0x92 && a != t[p - 1] && fresh == 2) { t[p - 1] = a; continue; } c = a; fresh = 2; goto in; }
      if (c >= 32 && c < 127) { a = 0; fresh = fresh == 1; goto in; }
      u = utfout(t); if (strlen(u) <= max) strcpy(t, u); else t[0] = 0; xf(u); return c;
in:   if (fresh == 1) { l = p = 0; } if (!a) fresh = 0;
      if (l + 1 < max) { memmove(t + p + 1, t + p, l - p + 1); t[p++] = (char)c; l++; t[l] = 0; } continue;
    }
    fresh = 0;
  }
}
static u8 inp(cc *ti, u8 max) {         /* w->in; 1 = OK */
  i16 c; box(50, 3, ti); do c = led(by_ + 1, bx + 2, 46, w->in, max, 1); while (c != 13 && c != 27 && c != 0xFA); shut(); return c == 13 && w->in[0];
}
static void name(u16 r, u8 c, char *t) { u8 i = 0; if (c > 25) t[i++] = 'A' - 1 + c / 26; t[i++] = 'A' + c % 26; ltoa10(r + 1, t + i); }
static u8 colx(u8 c) { u8 i, s = 5; for (i = lc; i < c; i++) s = s + x->wid[i] > 80 ? 80 : s + x->wid[i]; return s; }
static u8 inm(u16 r, u8 c, u16 cr, u8 cc_) { /* in the mark? */
  u16 a = x->r2, b = cr; u8 d = x->c2, e = cc_; if (!mark) return 0; if (a > b) { b = a; a = cr; } if (d > e) { e = d; d = cc_; } return r >= a && r <= b && c >= d && c <= e;
}
static void cell(u16 r, u8 c, u16 cr, u8 cc_, u8 a) {  /* one cell at the column a, where the output is already; the cursor of the table is at cr, cc_ */
  u8 n = x->wid[c], l, k; char *s = x->s; k = n; if (a + n > 80) n = 80 - a;
  x->r = r; x->c = c; sh_op(SO_GET, x); for (; *s; s++) if (*s == '\r' || *s == '\n' || *s == '\t') *s = ' '; s = x->s; if ((u8)*s && strlen(s)) utfin(s);
  l = strlen(s);
  ik((r == cr && c == cc_) != inm(r, c, cr, cc_) ? 5 : x->fl & 4 ? 7 : x->fl & 1 ? 3 : 1);
  if (x->fl & 6 && !(x->fl & 8)) { if (l > k - 1) { if (n) { rep('#', n - 1); oc(' '); } } else { if (n < k) { op(s, n); } else { rep(' ', k - 1 - l); os(s); oc(' '); } } } else op(s, n - 1), oc(' ');
  x->r = cr; x->c = cc_;
}
static void cellat(u16 r, u8 c, u16 cr, u8 cc_) { u8 a = colx(c); if (a >= 80 || r < tr || r >= tr + ROWS || c < lc) return; at((u8)(r - tr) + 3, a); cell(r, c, cr, cc_, a); }
static void rowat(u16 r) {
  u8 c, a = 5, n; char t[8]; u16 cr = x->r; u8 cc_ = x->c;
  con_brk(); at((u8)(r - tr) + 3, 0); ik(5); if (r < 1024) ltoa10(r + 1, t); else t[0] = 0; rep(' ', 4 - strlen(t)); os(t); oc(' ');
  for (c = lc; c < 64 && a < 80; c++) { cell(r, c, cr, cc_, a); n = x->wid[c]; a = n > 80 - a ? 80 : a + n; }
  if (a < 80) { ik(1); oc(25); }
}
static void head(void) {                /* the first lines */
  char t[8]; u8 c, a, n; cc *f = x->nm ? x->nm : "(new)";
  at(0, 0); ik(5); n = strlen(f); if (n > 50) f += n - 50; oc(' '); os(f); os(mod ? " *" : ""); n = strlen(f); rep(' ', (mod ? 58 : 60) - n); name(x->r, x->c, t); op(t, 8); if (mark) { oc('-'); name(x->r2, x->c2, t); op(t, 10); } else op(x->cut ? "read only" : "", 11);
  sh_op(SO_GET, x); at(1, 0); ik(1); name(x->r, x->c, t); op(t, 6); { char *s = x->t; for (; *s; s++) if (*s == '\n' || *s == '\r') *s = ' '; utfin(x->t); } op(x->t, 74);
}
static void heads(void) {
  char t[8]; u8 c, a, n, i; at(2, 0); ik(5); rep(' ', 5);
  for (c = lc; c < 64 && (a = colx(c)) < 80; c++) { name(0, c, t); t[strlen(t) - 1] = 0; n = x->wid[c]; if (a + n > 80) n = 80 - a; i = (n - 1) >> 1; rep(' ', i); op(t, n - i); }
  if (c == 64 && colx(64) < 80) oc(25);
}
static void skeys(void) {
  static cc *const k[] = { "Help", "Save", "Mark", "Edit", "Copy", "Paste", "Search", "Delete" }; u8 i;
  at(23, 0); for (i = 0; i < 8; i++) { ik(1); if (i) oc(' '); oc('1' + i); ik(5); op(k[i], strlen(k[i]) < 6 ? 5 : 6); } ik(1); os(" S-F1"); ik(5); os("Menu "); ik(1); os(" S-F2"); ik(5); os("Quit "); ik(1); oc(25); of();
}
static void sdraw(void) { u8 i; heads(); for (i = 0; i < ROWS; i++) rowat(tr + i); }
static u8 fail(u8 k) {                  /* 1: it did not work */
  if (!k) return 0; if (x->full) say("Error", "No more memory for cells: save the table", dis); else if (fs_err) oops(); else say("Error", "It does not fit (64 columns, 1024 rows)", dis); return 1;
}
static u8 save(void) {                 /* through a file of its own: the old one stays until the new one is whole */
  char *t, *b; Str *o; u8 r; cc *f = basen(x->nm); Ent *e;
  b = sdup(x->nm); b[f - x->nm] = 0; t = xm(strlen(b) + 11); strcpy(t, b); strcat(t, "sheet0.tmp"); xf(b);
  o = str_open(t, 1); if (!o) { xf(t); return 1; }
  werr = 0; x->o = o; sh_op(SO_OUT, x); str_close(o); r = werr; werr = 0; e = xm(sizeof(Ent));
  if (r) { fs_unlink(t); fs_err = 0; } else { u8 old = !fs_stat(x->nm, e), z; if (old) r = fs_unlink(x->nm); if (r) old = 0; else r = fs_rename(t, basen(x->nm)); if (r && !old) { z = fs_err; fs_unlink(t); fs_err = z; } }     /* (a name that the disk does not take) */
  xf(e); xf(t); return r;
}
static u8 ssave(void) {                 /* 0 = ok */
  u8 r; if (x->cut) { say("Save", "A part of the file did not fit: read only", dis); return 1; }
  if (!x->nm) { w->in[0] = 0; if (!inp("Save as", 60)) return 1; x->nm = fs_abs(w->in); }
  if (newdir(x->nm, 2)) { strcpy(w->in, "y"); if (!inp("No such directory. Create it (y/n)?", 1) || lo((u8)w->in[0]) != 'y' || newdir(x->nm, 3)) { xf(x->nm); x->nm = 0; return 1; } }
  at(23, 0); ik(7); os("Saving..."); ik(1); oc(25); of(); fs_err = 0; r = save(); skeys(); if (r) { if (fs_err) oops(); else say("Error", "The disk is full, the old file stays", dis); return 1; } mod = 0; return 0;
}
static cc *const mn[] = { "Sort by this column", "sort Down", "insert Row", "delete roW", "insert Column", "delete coLumn", "column wIdth", "Goto a cell", "sAve as", "save the Values only", "Next separator" };
static u8 menu(void) {
  u8 f = 0, i; i16 c; cc *s; box(30, 13, "Menu");
  for (;;) {
    for (i = 0; i < 11; i++) { at(by_ + 1 + i, bx + 1); ik(i == f ? 1 : 5); oc(' '); op(mn[i], 27); }
    c = key(); if (c == 27 || c == 0xFA || c == 0xF9) { f = 255; break; } if (c == 13) break;
    if (c == 0xB4) f = f == 10 ? 0 : f + 1; else if (c == 0xB0) f = f ? f - 1 : 10;
    else { c = up((u8)c); for (i = 0; i < 11; i++) { for (s = mn[i]; *s && !(*s >= 'A' && *s <= 'Z'); s++) ; if ((u8)*s == c) { f = i; goto out; } } }
  }
out:
  shut(); return f;
}
static void shelp(void) {
  static cc *const h[] = { "arrows   move          SHIFT+arrows   mark cells", "CTRL+arrows   a page          ALT+arrows   the ends", "ENTER, TAB   a cell down, to the right          ERASE, DEL   empty it",
    "Type a number, a text or a formula. '12 is a text.", "", "F2 save   F3 mark, unmark   F4 change the cell   F5 copy the marked cells", "F6 paste here, or fill the marked cells   F7 search   F8 empty the cells", "S-F1 menu: sort, insert, delete, width, go to, save as   S-F2 quit", "",
    "Formulas:  =B2*C2   =(A1+3)/2^4   =A1&\" text\"   =B2*27%   $A$1 stays", "SUM(B2:B9) AVG MIN MAX COUNT   IF(A1>5;1;0)   ROUND(A1;2) ABS INT", "", "#DIV/0!  division by zero     #VALUE!  a text, not a number", "#CIRC!  it needs itself       #SYNTAX!  not understood" };
  u8 i; box(76, 17, "Help: sheet"); for (i = 0; i < 14; i++) { at(by_ + 1 + i, bx + 2); os(h[i]); } key(); shut();
}
static void rect_(void) {               /* the mark, or the cell: r0 ... c1 */
  u16 a = x->r, b = mark ? x->r2 : a; u8 c = x->c, d = mark ? x->c2 : c;
  if (a > b) { x->r0 = b; x->r1 = a; } else { x->r0 = a; x->r1 = b; } if (c > d) { x->c0 = d; x->c1 = c; } else { x->c0 = c; x->c1 = d; }
}
i16 BANKED(sh_ui)(char *nm, u8 sep) {
  u16 or_, r, f0 = 0, f1 = 0, g; u8 oc_, c0 = 0, c1 = 0, clip = 0, all = 1, i, m0; i16 c; char fnd[62];
  w = xm(sizeof(Mv)); memset(w, 0, sizeof(Mv)); x = xm(sizeof(Sh)); memset(x, 0, sizeof(Sh)); on = li = 0; tr = 0; lc = mod = mark = 0; fnd[0] = 0;
  x->nm = nm ? fs_abs(nm) : 0; x->sep = sep; if (!nm) fs_err = 0;
  w->ss = (u8)seg_mc(); i = (u8)seg_mc(); if (!i) { if (w->ss) seg_put(w->ss); xf(w); xf(x); errs("sheet", 0, "needs 256 KB of memory"); return 1; } seg_put(i);
  outs("Loading...\r"); con_flush(); sh_op(SO_OPEN, x); i = 1;
  if (x->nm) { Str *s = str_open(x->nm, 0); if (s) { sh_load(s, x); str_close(s); i = 0; } } if (i) { if (!x->sep) x->sep = ';'; memset(x->wid, 9, 64); sh_op(SO_SEP, x); }
  mc_scr(3); li = 0; skeys();
  if (x->cut) say("sheet", "A part of the file does not fit: read only", dis);
  for (;;) {
    if (x->r < tr) { tr = x->r; all = 1; } if (x->r >= tr + ROWS) { tr = x->r - ROWS + 1; all = 1; }
    if (x->c < lc) { lc = x->c; all = 1; } while (lc < x->c && colx(x->c) + x->wid[x->c] > 80) { lc++; all = 1; }
    if (w->all) { w->all = 0; all = 1; skeys(); }
    if (all && !keysw) { sdraw(); all = 0; }
    head(); of();
    if (!keysw && !sh_op(SO_CALC, x)) { sdraw(); head(); }
    c = key(); or_ = x->r; oc_ = x->c;
    i = c & 3;
    if (c >= 0xB0 && c <= 0xBF) {
      if (i == 1) { if (!mark) { mark = 1; x->r2 = x->r; x->c2 = x->c; } }
      switch (c & 0xFC) {
      case 0xB0: x->r = i == 3 ? 0 : i == 2 ? x->r > ROWS ? x->r - ROWS : 0 : x->r ? x->r - 1 : 0; if (i == 2) tr = tr > ROWS ? tr - ROWS : 0, all = 1; break;
      case 0xB4: x->r = i == 3 ? x->rows ? x->rows - 1 : 0 : i == 2 ? x->r + ROWS : x->r + 1; if (x->r > 1023) x->r = 1023; if (i == 2 && tr + ROWS < 1024) tr += ROWS, all = 1; break;
      case 0xB8: if (i == 3) x->c = 0; else if (i == 2) { x->c = x->c > 5 ? x->c - 5 : 0; } else if (x->c) x->c--; break;
      case 0xBC: if (i == 3) x->c = x->cols ? x->cols - 1 : 0; else if (i == 2) { x->c = x->c < 58 ? x->c + 5 : 63; } else if (x->c < 63) x->c++; break;
      }
      goto moved;
    }
    switch (c) {
    case 13: if (x->r < 1023) x->r++; goto moved;
    case 9: if (x->c < 63) x->c++; goto moved;
    case 0xF1: shelp(); continue;
    case 0xF2: ssave(); continue;
    case 0xF3: mark ^= 1; x->r2 = x->r; x->c2 = x->c; all = 1; continue;
    case 27: if (mark) { mark = 0; all = 1; } continue;
    case 0xF5: rect_(); f0 = x->r0; f1 = x->r1; c0 = x->c0; c1 = x->c1; clip = 1; mark = 0; all = 1; continue;
    case 0xF6: if (!clip) continue; rect_(); r = x->r2; i = x->c2; x->r2 = x->r0; x->c2 = x->c0; g = f1 - f0; x->r3 = mark && x->r1 > x->r0 + g ? x->r1 : x->r0 + g; g = c1 - c0; x->c3 = mark && x->c1 > x->c0 + g ? x->c1 : x->c0 + g;
      x->r0 = f0; x->r1 = f1; x->c0 = c0; x->c1 = c1; fail(sh_op(SO_PASTE, x)); mod = 1; mark = 0; all = 1; continue;
    case 0xF7: strcpy(w->in, fnd); if (!inp("Search", 60)) continue; strcpy(fnd, w->in); strcpy(x->t, fnd); if (sh_op(SO_FIND, x)) say("Search", "Search string not found", dis); goto moved;
    case 0xF8: case 0xA0: case 0xA4: case 8: rect_(); if (mark && c == 0xF8 && say("Delete", "Empty the marked cells?", yn)) continue; sh_op(SO_CLR, x); mod = 1; mark = 0; all = 1; continue;
    case 0xF9:
      i = menu(); if (i == 255) continue; rect_(); x->a = i < 4 ? x->r : x->c; x->b = i & 1 ? -1 : 1;
      switch (i) {
      case 0: case 1: if (!mark) { x->r0 = 0; x->r1 = x->rows ? x->rows - 1 : 0; oc_ = say("Sort", "Is the first row a heading?", yn); if (oc_ == 255) continue; if (!oc_) x->r0 = 1; } if (x->r1 >= x->rows) x->r1 = x->rows - 1; if (!x->rows || x->r0 >= x->r1) continue; at(23, 0); ik(7); os("Sorting..."); ik(1); oc(25); sh_op(SO_SORT, x); skeys(); break;
      case 2: case 3: if (fail(sh_op(SO_ROW, x))) continue; break;
      case 4: case 5: if (fail(sh_op(SO_COL, x))) continue; break;
      case 6: ltoa10(x->wid[x->c], w->in); if (inp("Column width (3-60)", 3)) { g = (u16)atol_(w->in); if (g > 2 && g < 61) x->wid[x->c] = (u8)g; } all = 1; continue;
      case 7: w->in[0] = 0; if (inp("Go to the cell, e.g. B12", 8)) { char *s = w->in; g = 0; while (isal((u8)*s)) g = g * 26 + up((u8)*s++) - 64; if (g && g < 65) x->c = (u8)g - 1; g = (u16)atol_(s); if (g && g <= 1024) x->r = g - 1; } goto moved;
      case 8: case 9: strcpy(w->in, x->nm && strlen(x->nm) < 60 ? x->nm : ""); if (inp(i == 8 ? "Save as" : "Save what is seen, not the formulas, as", 60)) { char *o = x->nm; Ent *e = xm(sizeof(Ent)); x->nm = fs_abs(w->in); m0 = fs_stat(x->nm, e) || !say("Save", "The file exists. Write over it?", yn); xf(e); r = mod; x->vals = i == 9; if (!m0 || ssave() || i == 9) { if (i == 9 && m0) mod = (u8)r; xf(x->nm); x->nm = o; } else xf(o); x->vals = 0; } continue;
      case 10: x->sep = x->sep == ';' ? ',' : x->sep == ',' ? 9 : ';'; sh_op(SO_SEP, x); mod = 1; say("Separator", x->sep == ';' ? "The file gets semicolons ;" : x->sep == ',' ? "The file gets commas ," : "The file gets tabulators", dis); continue;
      }
      mod = 1; mark = 0; all = 1; continue;
    case 0xF0: case 0xFA:
      if (mod) { i = say("Quit", "The table was modified. Save it?", ync); if (i > 1 || (!i && ssave())) continue; }
      goto quit;
    }
    if (c == 0xF4 || (c >= 32 && c < 127) || acckey((u8)c, 0)) {
      i = x->fl & 8; sh_op(SO_GET, x); if (c != 0xF4) { i = 0; x->t[0] = 0; pend = c; }
      { u8 k; for (k = 0; x->t[k]; k++) if (x->t[k] == '\n' || x->t[k] == '\r') break; if (x->t[k]) { say("Edit", "It has more lines: it cannot be changed here", dis); continue; } }
      c = led(1, 6, 73, x->t, 250, 0);
      if (c != 27 && c != 0xFA) { x->fl = i; if (x->t[0] == '\'') { memmove(x->t, x->t + 1, strlen(x->t)); x->fl = 8; } fail(sh_op(SO_SET, x)); mod = 1; if (c == 0xB0) { if (x->r) x->r--; } else if (c == 9) { if (x->c < 63) x->c++; } else if (x->r < 1023) x->r++; }
      all = 0; if (mark) { mark = 0; all = 1; } goto two;
    }
    continue;
moved:
    if (mark) { all = 1; continue; }
two:
    if (!all && !keysw) { u16 r1 = x->r; u8 c2 = x->c; if (r1 >= tr && r1 < tr + ROWS) { cellat(or_, oc_, r1, c2); cellat(r1, c2, r1, c2); } }
  }
quit:
  of(); sh_op(SO_END, x); if (w->ss) seg_put(w->ss); mc_scr(0); xf(x->nm); xf(x); xf(w); con_x = 0; return 0;
}
#endif
