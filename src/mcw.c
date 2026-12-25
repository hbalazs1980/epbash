/* mc: the pull-down menus (F9), the dialogs with buttons, copy / move / delete, the ESC and Ctrl-X keys of the Midnight Commander of Linux and what they do,
   the line of the commands. What needs the lists on the screen is done by mc.c: mc_each and mc_do tell it (A_...) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static i16 key(void) { i16 c; of(); con_brk(); if (intr) { intr = 0; return 27; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
u8 mcop, mcmb, mcro;                          /* mc.ini: 1 no menu bar, 2 the hidden files are not shown, 4 no waiting for a key after a command; the lines of the menu bar; of the list */

/* ---- a dialog: one or two lines of text, a line to type in (inp) and buttons ("Yes\0No\0"). The number of the button, 255: ESC.
   A button is chosen by its first capital letter too, when nothing is typed */
static cc *hot(cc *b) { while (*b && !(*b >= 'A' && *b <= 'Z')) b++; return b; }
static u8 dlg(cc *title, cc *t1, cc *t2, cc *btn, char *inp, u8 max) {
  u8 w, h, x, y, i, n, bn = 0, bl = 0, f, r, p = 0, s, first = 1; cc *b; i16 c;
  for (b = btn; *b; b += strlen(b) + 1) { bn++; bl += strlen(b) + 5; }
  n = inp ? strlen(inp) : 0; p = n; h = 1 + (t2 != 0) + (inp != 0);
  w = strlen(title) + 4; if (bl > w) w = bl; if (strlen(t1) > w) w = strlen(t1); if (t2 && strlen(t2) > w) w = strlen(t2); if (inp && w < 56) w = 56; if (w < 30) w = 30; if (w > 70) w = 70;
  mc_save(); li = 0; ik(5); x = (74 - w) >> 1;
  for (i = 0; i < h + 6; i++) {
    at(7 + i, x);
    if (!i || i == h + 5) rep(' ', w + 6);
    else { oc(' '); r = i == 1 ? B_TL : i == h + 4 ? B_BL : i == h + 2 ? B_L : B_V; oc(r); rep(r == B_V ? ' ' : B_H, w + 2); oc(r == B_V ? B_V : r == B_TL ? B_TR : r == B_BL ? B_BR : B_R); oc(' '); }
  }
  at(8, x + 3 + ((w - strlen(title) - 2) >> 1)); oc(' '); os(title); oc(' '); y = 9; x += 3;
  at(y++, x); op(t1, w); if (t2) { at(y++, x); op(t2, w); }
  f = inp ? 255 : 0;                    /* 255: the line has the keys */
  for (;;) {
    con_brk();
    if (inp && !keysw) { inp[n] = 0; s = p > w - 2 ? p - (w - 2) : 0; at(y, x); ik(1); op(inp + s, w); if (f == 255) { at(y, x + p - s); ik(3); oc(p < n ? inp[p] : '_'); } }
    if (!keysw) {
      at(y + (inp ? 2 : 1), x + ((w - bl) >> 1));
      for (b = btn, i = 0; *b; b += strlen(b) + 1, i++) { r = i == f || (!i && f == 255); ik(i == f ? 1 : 5); os(r ? "[<" : "[ "); os(b); os(r ? ">]" : " ]"); ik(5); oc(' '); }
    }
    c = key();
    if (c == 27 || c == 0xFA) { r = 255; break; }
    if (c == 13) { r = f == 255 ? 0 : f; break; }
    if (c == 9 || c == 0xB4) { f = f == 255 ? 0 : f + 1 < bn ? f + 1 : inp ? 255 : 0; continue; }
    if (c == 0xB0) { f = f == 255 ? bn - 1 : f ? f - 1 : inp ? 255 : bn - 1; continue; }
    if (f != 255) {
      if (c == 0xB8) f = f ? f - 1 : bn - 1; else if (c == 0xBC || c == ' ') f = f + 1 < bn ? f + 1 : 0;
      else {
        c = up((u8)c); if (c == 'I') c = 'Y';
        for (b = btn, i = 0; *b; b += strlen(b) + 1, i++) if (*hot(b) == (char)c) { r = i; goto end; }
      }
      continue;
    }
    if (c == 0xB8) { if (p) p--; } else if (c == 0xBC) { if (p < n) p++; } else if (c == 1 || c == 0xB9) p = 0; else if (c == 5 || c == 0xBD) p = n;
    else if (c == 0xA4 || c == 8) { if (p) { p--; n--; memmove(inp + p, inp + p + 1, n - p); } }
    else if (c == 0xA0 || c == 4) { if (p < n) { n--; memmove(inp + p, inp + p + 1, n - p); } }
    else if (c == 21 || c == 11) { if (c == 21) p = 0; n = p; }
    else if (c >= 32 && c < 127) { if (first) n = p = 0; if (n < max) { memmove(inp + p + 1, inp + p, n - p); inp[p++] = (char)c; n++; } }
    first = 0;
  }
end:
  if (inp) inp[n] = 0;
  of(); mc_undlg(); return r;
}
static cc yesno[] = "Yes\0No\0", ok[] = "OK\0", okc[] = "OK\0Cancel\0";
u8 BANKED(mc_ask)(cc *title, cc *a) {       /* yes / no; "Delete": 2 = to the trash */
  if (*title == 'D') { u8 r = dlg(title, a, 0, "Trash\0Delete\0No\0", 0, 0); return r == 0 ? 2 : r == 1; }
  return !dlg(title, a, 0, yesno, 0, 0);
}
u8 BANKED(mc_input)(cc *title, cc *a, char *b, u8 max) { return !dlg(title, a, 0, okc, b, max); }
static void say(cc *t, cc *a) { dlg(t, a, 0, ok, 0, 0); }
void BANKED(mc_say)(cc *a, u8 k) {      /* the messages of mc.c; a: heap or 0 */
  static cc *const m[] = { "Error", "ZIP, disk image", "This file cannot be opened", "ZIP", "This does not work inside of a ZIP or image", "Compare", "No two files to compare", "Mkdir", 0, "Drive", 0, "Compare", "Both panels show the same directory", "Compare", "The files are the same" };
  dlg(m[k], a ? a : m[k + 1], 0, ok, 0, 0);
}
/* ---- copy, move, delete -------------------------------------------- */
static Str *e0, *em;
static void eon(void) { e0 = fd[2]; em = str_mem(); fd[2] = em; }       /* messages are collected */
static void eoff(cc *title) {
  char *l; fd[2] = e0; str_rewind(em); l = sgets_(em); str_close(em);
  if (l) { say(title, l + 6); xf(l); }
}
static char *n2(char *t, u8 v) { *t++ = '0' + v / 10; *t++ = '0' + v % 10; return t; }
static char *sdate(char *t, Ent *e) {   /* size, date, time */
  ltoa10(e->size, t); t += strlen(t); *t++ = ','; *t++ = ' ';
  t = n2(t, ((e->date >> 9) + 80) % 100); *t++ = '-'; t = n2(t, (u8)(e->date >> 5) & 15); *t++ = '-'; t = n2(t, e->date & 31); *t++ = ' ';
  t = n2(t, e->time >> 11); *t++ = ':'; t = n2(t, (u8)(e->time >> 5) & 63); *t = 0; return t;
}
static u8 filled(cc *nm) {              /* a directory with something in it */
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u8 r = 0;
  if (!fs_opendir(d, nm)) while (!r && fs_readdir(d, e)) if (e->name[0] != '.') r = 1;
  xf(d); xf(e); return r;
}
u8 BANKED(mc_each)(u8 what) {           /* 0 copy, 1 move, 2 delete: the selected files or the current one; +8: another name in this directory. A_... */
  Pane *p = pn + act, *q = pn + (act ^ 1); char *b, *a, *t, *u; Ent *e; u16 i, cnt = p->tags, one = p->cur; u8 isd = 0, all_y = 0, all_r = 0, r, k; char nm[13]; cc *ti; u8 here = what & 8;
  static cc *const ttl[] = { "Copy", "Move", "Delete" };
  what &= 7; ti = ttl[what]; if (here) cnt = 0;
  get(p, one, &f1); strcpy(nm, f1.e.name);
  if (!p->n || (!cnt && nm[0] == '.')) return A_NONE;
  if ((p->zl && what) || (q->zl && what != 2 && !here) || (p->zl && here)) return A_DSK;
  b = xm(130); e = xm(sizeof(Ent)); t = xm(60);
  strcpy(t, ti);
  if (cnt) { strcat(t, " "); ltoa10(cnt, t + strlen(t)); strcat(t, " files/directories"); } else { strcat(t, f1.e.attr & A_DIR ? " directory \"" : " file \""); strcat(t, nm); strcat(t, "\""); }
  if (what == 2) { strcat(t, "?"); isd = b_mc_ask(ti, t); xf(t); if (!isd) { xf(b); xf(e); return A_NONE; } }
  else {
    strcat(t, " to:"); strcpy(b, here || (!cnt && what && eq(p->path, q->path)) ? nm : q->path);
    if (b[strlen(b) - 1] != '/' && b[1] == ':') strcat(b, "/");
    k = dlg(ti, t, 0, okc, b, 120); xf(t);
    if (k || !*b) { xf(b); xf(e); return A_NONE; }
    if (p->zl) { xf(e); mcmd = b; return A_UNZ; }
    if (what && (strchr(b, '*') || strchr(b, '#'))) {
      xf(e); if (strchr(b, '/')) { say(ti, "With * or # only a name, no directory"); xf(b); return A_NONE; }
      mc_ren(b); xf(b); return A_RUNQ;
    }
    i = strlen(b); if (b[i - 1] == '/') { isd = 1; if (i > 1 && b[i - 2] != ':') b[i - 1] = 0; }
    if (fs_stat(b, e) == 0 && e->attr & A_DIR) isd = 1;
    else if (isd || cnt > 1) { say(ti, cnt > 1 && !isd ? "The target must be a directory" : "The directory does not exist"); xf(b); xf(e); return A_NONE; }
  }
  eon();
  for (i = 0; i < p->n; i++) {
    get(p, i, &f1);
    if (cnt ? !f1.tag : i != one) continue;
    strcpy(nm, f1.e.name); a = 0;
    if (what != 2) {
      a = isd ? joinpath(b, nm) : sdup(b);
      if (clash(nm, a)) { xf(a); fd[2] = e0; say(ti, what ? "The source and the target are the same" : "Copy to where? This is the same directory (TAB: other panel)"); fd[2] = em; break; }
      if (!fs_stat(a, e) && !(e->attr & A_DIR) && all_y != 1) {
        k = all_y;                      /* 1 all, 2 only when it is newer, 3 none */
        if (!k) {
          t = xm(60); strcpy(t, "\""); strcat(t, e->name); strcat(t, "\" already exists! Overwrite it?");
          u = xm(70); strcpy(u, "New: "); { char *z = sdate(u + 5, &f1.e); strcpy(z, "   Old: "); sdate(z + 8, e); }
          fd[2] = e0; r = dlg("File exists", t, u, "Yes\0No\0All\0Update\0nOne\0aBort\0", 0, 0); fd[2] = em; xf(t); xf(u);
          if (r > 4) { xf(a); break; }
          if (r == 1) k = 3; if (r > 1) k = all_y = r - 1;
        }
        if (k == 3 || (k == 2 && (f1.e.date < e->date || (f1.e.date == e->date && f1.e.time <= e->time)))) { xf(a); continue; }
      }
    } else if (isd == 1 && f1.e.attr & A_DIR && all_r != 1 && filled(nm)) {
      k = all_r;
      if (!k) {
        t = xm(60); strcpy(t, "The directory \""); strcat(t, nm); strcat(t, "\" is not empty."); fd[2] = e0; r = dlg(ti, t, "Delete it with everything in it?", "Yes\0No\0All\0nOne\0aBort\0", 0, 0); fd[2] = em; xf(t);
        if (r > 3) break; if (r == 1) k = 2; if (r == 2) all_r = 1; if (r == 3) k = all_r = 2;
      }
      if (k == 2) continue;
    }
    li = 0; at(22, 0); ik(3); op(ti, 8); op(nm, 14); oc(25); of();
    t = sdup(nm);
    if (what == 0) copy_tree(t, a); else if (what == 1) move_file(t, a); else if (isd > 1) trash_put(t); else rm_tree(t);
    xf(t); xf(a);
    if (intr) { intr = 0; break; }
  }
  k = !what && isd && !here && eq(b, q->path) && !eq(p->path, q->path) && p->seg;
  xf(b); xf(e);
  eoff(ti);
  return k ? A_COPIED : A_LOAD;
}
/* ---- the line of the commands ---------------------------------------- */
char *mccl; u8 mccn, mccp; static u16 hp;
static void ins(cc *s) {                /* text at the cursor */
  u8 n = strlen(s); if (mccn + n > CLM) return;
  memmove(mccl + mccp + n, mccl + mccp, mccn - mccp); memcpy(mccl + mccp, s, n); mccn += n; mccp += n;
}
static void set(char *s) { u8 n = strlen(s); if (n > CLM) n = CLM; memcpy(mccl, s, n); mccn = mccp = n; }
u8 BANKED(mc_led)(i16 c) {              /* 1: the key belonged to the line. (The empty line leaves most of them to the panels) */
  static u8 u; u8 p = mccp, n = mccn; char *l = mccl;
  if (c > 0x80 && c < 0xA0) { u8 o = u == (u8)c && p, i = acckey((u8)c, o ? (u8)l[p - 1] : 0); if (!i) return 0; if (o) l[p - 1] = (char)i; else { char t[2]; t[0] = (char)i; t[1] = 0; ins(t); } u = (u8)c; return 1; }
  u = 0;
  if (c >= 32 && c < 127) { char t[2]; if (!n && (c == '+' || c == '-' || c == '*' || c == '\\' || c == ' ')) return 0; t[0] = (char)c; t[1] = 0; ins(t); return 1; }
  if (c == 0xA4 || c == 8) { if (p) { memmove(l + p - 1, l + p, n - p); mccp--; mccn--; } return 1; }
  if (!n) return 0;
  switch (c) {
  case 0xB8: case 2: if (p) mccp--; break;
  case 0xBC: case 6: if (p < n) mccp++; break;
  case 0xB9: case 1: mccp = 0; break;
  case 0xBD: case 5: mccp = n; break;
  case 0xA0: case 4: if (p < n) { memmove(l + p, l + p + 1, n - p - 1); mccn--; } break;
  case 11: mccn = p; break;
  case 23: { u8 k = p; while (k && l[k - 1] == ' ') k--; while (k && l[k - 1] != ' ') k--; memmove(l + k, l + p, n - p); mccn = n - (p - k); mccp = k; } break;
  default: return 0;
  }
  return 1;
}
/* ---- ESC (instead of ALT) and Ctrl-X before a key ---------------------- */
u8 BANKED(mc_pfx)(i16 c, u8 x) {        /* the key for the main loop, 0: nothing */
  static const u8 m[] = { 13, MK_NAME, '?', K_FIND, 'c', MK_CD, 'h', MK_HIST, 'p', MK_PREV, 'n', MK_NEXT, 'i', MK_SAME, 'o', MK_ODIR, 't', MK_SORT, '.', MK_HID, ',', MK_LAY, 'g', MK_TOP, 'r', MK_MID, 'j', MK_BOT,
    'v', MK_PGUP, '<', 0xB2, '>', 0xB6, 's', K_QS, 'y', MK_BACK, 'd', K_DRV, 'a', MK_PATH, 'A', MK_OPATH, '\\', MK_HOT, ' ', MK_DSIZE, 0 };
  static const u8 k[] = { 'd', K_CMP, 4, MK_DIFF, 'c', MK_CHMOD, 'i', MK_INFO, 'q', K_QV, 't', MK_TAGS, 'p', MK_PATH, 16, MK_OPATH, 'h', MK_HOTADD, 0 };
  const u8 *q = x == 2 ? k : m;
  if (x == 1) { if (c == 27) { mccn = mccp = 0; return MK_LINE; } if (c >= '1' && c <= '9') return 0xF0 + (u8)c - '0'; if (c == '0') return 0xFA; if ((u8)c >= 0x80) return (u8)c; }
  for (; *q; q += 2) if (*q == (u8)c) return q[1];
  return 0;
}
/* ---- the pull-down menus ----------------------------------------------- */
typedef struct { cc *t; u8 k; } It;
static const It mpan[] = { { "File listinG", MK_FILEL }, { "Quick view         C-x q", K_QV }, { "Info               C-x i", MK_INFO }, { "Tree                 C-k", K_TREE }, { 0, 1 },
  { "Sort order...      Esc t", MK_SORT }, { "Filter...", MK_FILT }, { 0, 1 }, { "Change drive...      C-l", K_DRV }, { "Rescan               C-r", 18 }, { 0, 0 } };
static const It mfile[] = { { "View                  F3", 0xF3 }, { "Edit                  F4", 0xF4 }, { "edit New file       S-F4", MK_NEWF }, { "Copy                  F5", 0xF5 }, { "cHmod              C-x c", MK_CHMOD }, { "Rename/Move           F6", 0xF6 },
  { "Mkdir                 F7", 0xF7 }, { "Delete                F8", 0xF8 }, { "Quick cd           Esc c", MK_CD }, { 0, 1 }, { "select Group           +", '+' }, { "Unselect group         -", '-' }, { "Invert selection       *", '*' }, { 0, 1 }, { "eXit                 F10", 0xFA }, { 0, 0 } };
static const It mcom[] = { { "User menu             F2", 0xF2 }, { "Directory tree       C-k", K_TREE }, { "Find file          Esc ?", K_FIND }, { "find on the whole cArd C-w", K_LOC }, { "Swap panels          C-u", 21 }, { "switch Panels off    C-o", MK_OUT },
  { "Compare directories C-x d", K_CMP }, { "compare Two files  C-x C-d", MK_DIFF }, { "show dIrectory sizes", MK_DSIZE }, { 0, 1 }, { "command History    Esc h", MK_HIST }, { "directory hOtlist", MK_HOT }, { "undeLete files...", MK_OWN + 18 }, { 0, 1 },
  { "pack into a Zip...", K_ZIP }, { "sYnchronize directories", MK_OWN + 7 }, { "check the disK", MK_OWN + 13 }, { "edit Extension file", MK_EXT }, { "edit Menu file", MK_MNU }, { 0, 0 } };
static const It mopt[] = { { "Menu bar            Esc ,", MK_LAY }, { "Hidden files        Esc .", MK_HID }, { "Pause after run", MK_PAUSE }, { 0, 1 }, { "Appearance...", MK_COLOR }, { 0, 0 } };
static const It *const men[] = { mpan, mfile, mcom, mopt, mpan };
static cc *const mt[] = { "Left", "File", "Command", "Options", "Right" };
static const u8 mx[] = { 2, 14, 26, 41, 56 };
void BANKED(mc_bar)(u8 s) {             /* the line of the menus; s: this one is open (255: none) */
  u8 i; li = 0; on = 0; at(0, 0); ik(5); rep(' ', 80); for (i = 0; i < 5; i++) { at(0, mx[i]); ik(i == s ? 1 : 5); oc(' '); os(mt[i]); oc(' '); } of();
}
static void pline(const It *t, u8 i, u8 n, u8 x, u8 k) {        /* the row i of an open menu; the line k is chosen */
  cc *z, *y; u8 j = 0, l = i - 1; char o = ' ';
  at(1 + i, x); ik(5);
  if (!i || i > n || !t[l].t) { oc(!i ? B_TL : i > n ? B_BL : B_L); rep(B_H, 29); oc(!i ? B_TR : i > n ? B_BR : B_R); of(); return; }
  if (t == mopt && l < 3 && !(mcop & 1 << l)) o = '+';
  oc(B_V); if (l == k) ik(1); oc(o); z = hot(t[l].t);
  for (y = t[l].t; *y; y++, j++) { u8 h = y == z && l != k; if (h) ik(3); oc(y == t[l].t ? up((u8)*y) : y == z ? lo((u8)*y) : *y); if (h) ik(5); }
  rep(' ', 28 - j); ik(5); oc(B_V); of();
}
u16 BANKED(mc_pull)(void) {             /* the key of what was chosen, +256: on the other panel. 0: nothing */
  static u8 m = 1; static u8 cur[5]; u8 i, n, x, r = 0, k; const It *t; i16 c;
  mc_save();
  for (;;) {
    b_mc_bar(m); t = men[m]; for (n = 0; t[n].t || t[n].k; n++) ; x = mx[m] > 48 ? 48 : mx[m] - 1; k = cur[m]; li = 0;
    for (i = 0; i < n + 2; i++) pline(t, i, n, x, k);
    for (;;) {
      c = key();
      if (c == 27 || c == 0xFA || c == 0xF9) { mc_rest(0); return 0; }
      i = k;
      if (c == 0xB0) { do k = k ? k - 1 : n - 1; while (!t[k].t); }
      else if (c == 0xB4) { do k = k + 1 < n ? k + 1 : 0; while (!t[k].t); }
      else if (c == 0xB8 || c == 0xBC || c == 9) { cur[m] = k; m = c == 0xB8 ? m ? m - 1 : 4 : m == 4 ? 0 : m + 1; break; }
      else if (c == 13) { r = t[k].k; break; }
      else { c = up((u8)c); for (i = 0; i < n; i++) if (t[i].t && *hot(t[i].t) == (char)c) { k = i; r = t[i].k; } if (r) break; i = k; }
      if (i != k) { pline(t, i + 1, n, x, k); pline(t, k + 1, n, x, k); }
    }
    if (r) { cur[m] = k; mc_rest(0); return (m == 0 && act) || (m == 4 && !act) ? 256 | r : r; }
    mc_rest(1);
  }
}
/* ---- the new functions -------------------------------------------------- */
static char *cfile(cc *n) { return joinpath(sdir, n ? n : "mc.hot"); }
static void hotsv(Vec *v, u16 not) {    /* the list goes back without the line not */
  char *t = cfile(0); Str *s = str_open(t, 1); u16 i; xf(t);
  if (!s) { say("Directory hotlist", "mc.hot cannot be written"); return; }
  for (i = 1; i < v->n; i++) if (i != not) { sputn(s, v->v[i], strlen(v->v[i])); sputc(s, '\n'); }
  str_close(s);
}
static u8 hotl(u8 add) {                /* 1: mcmd is the directory */
  Vec v; Str *s; char *l, *t; i16 k; u8 r = 0;
  for (;;) {
    vec_init(&v); vec_add(&v, sdup("(add this directory)"));
    t = cfile(0); s = str_open(t, 0); xf(t);
    if (s) { while ((l = sgets_(s)) != 0) if (*l && v.n < 60) vec_add(&v, l); else xf(l); str_close(s); }
    if (add) k = 0; else { t = sdup("Directory hotlist (DEL: takes it out)"); k = mc_pick(t, &v, 2); xf(t); li = 0; }
    if (k == 0) { Pane *p = pn + act; char c = p->path[p->zl]; if (p->zl) p->path[p->zl] = 0; vec_add(&v, sdup(p->path)); p->path[p->zl] = c; hotsv(&v, 0); }
    else if (k <= -3) hotsv(&v, -2 - k);
    else if (k > 0) { mcmd = sdup(v.v[k]); r = 1; }
    vec_free(&v); if (k <= -3) { mc_rest(1); continue; }
    return r;
  }
}
static u32 du(char *d_, u8 deep) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u32 z = 0; char *t;
  if (!fs_opendir(d, d_)) while (!intr && fs_readdir(d, e)) {
    con_brk(); if (e->name[0] == '.') continue;
    if (e->attr & A_DIR) { if (deep < 8) { t = joinpath(d_, e->name); z += du(t, deep + 1); xf(t); } } else z += e->size;
  }
  xf(d); xf(e); return z;
}
static void sizes(void) {               /* the selected directories, the current one, or on .. all of them */
  Pane *p = pn + act; u16 i; u8 all; char *t;
  get(p, p->cur, &f1); all = !p->tags && f1.e.name[0] == '.';
  li = 0; at(22, 0); ik(3); op("Counting... (STOP ends it)", 78); of();
  for (i = 0; i < p->n && !intr; i++) {
    get(p, i, &f1); if (!(f1.e.attr & A_DIR) || f1.e.name[0] == '.' || !(all || (p->tags ? f1.tag : i == p->cur))) continue;
    t = sdup(f1.e.name); { u32 z = du(t, 0); xf(t); get(p, i, &f1); if (f1.tag) p->tagsz += z - f1.e.size; f1.e.size = z ? z : 1; mc_put(p, p->ix[i], &f1); }
  }
  intr = 0;
}
static void chm(void) {
  Pane *p = pn + act; u8 a, k; u16 i; char *t = xm(40), *b = xm(90); static const u8 bit[] = { 1, 2, 4, 32 }; static cc *const nm[] = { "Read only", "Hidden", "System", "Archive" };
  get(p, p->cur, &f1); a = f1.e.attr & 0x27; if (p->tags) { ltoa10(p->tags, t); strcat(t, " files/directories"); } else strcpy(t, f1.e.name);
  for (;;) {
    char *q = b; for (k = 0; k < 4; k++) { *q++ = a & bit[k] ? '+' : '-'; strcpy(q, nm[k]); q += strlen(q) + 1; }
    strcpy(q, "sEt"); q += 4; strcpy(q, "Cancel"); q[7] = 0;
    k = dlg("Attributes", t, 0, b, 0, 0); if (k < 4) { a ^= bit[k]; continue; }
    break;
  }
  if (k == 4) for (i = 0; i < p->n; i++) {
    get(p, i, &f1); if (f1.e.name[0] == '.' || !(p->tags ? f1.tag : i == p->cur)) continue;
    { char *n = sdup(f1.e.name); k = fs_setattr(n, a, f1.e.time, f1.e.date); xf(n); if (k) { fs_errstr(fs_err, b); say("Attributes", b); break; } }
  }
  xf(t); xf(b);
}
static void nv(Sb *b, cc *n, cc *v) { sb_s(b, n); sb_c(b, '\n'); sb_s(b, *v ? v : "-"); sb_c(b, '\n'); }
static void nn(Sb *b, cc *n, u32 v, cc *u) { char t[40]; ltoa10(v, t); strcat(t, u); nv(b, n, t); }
char *BANKED(mc_inf)(void) {            /* the information panel (C-x i): lines for qv.c, a name (with a space before it) and its value, or "-" */
  Pane *p = pn + act; Sb b, d; u32 x, y; u8 i; char t[4]; static cc *const n[] = { "read only ", "hidden ", "system ", 0, "directory ", "archive " };
  get(p, p->cur, &f1); sb_init(&b); sb_s(&b, "-\n"); nv(&b, " File", f1.e.name); if (f1.e.attr & A_DIR && !f1.e.size) nv(&b, " Size", "a directory"); else nn(&b, " Size", f1.e.size, " bytes");
  sb_init(&d); if (f1.e.date) { char *q = sdup("%Y-%m-%d %H:%M"); date_text(q, &d, f1.e.time, f1.e.date); xf(q); } { char *q = sb_done(&d); nv(&b, " Modified", q); xf(q); }
  sb_init(&d); for (i = 0; i < 6; i++) if (n[i] && f1.e.attr & 1 << i) sb_s(&d, n[i]); { char *q = sb_done(&d); nv(&b, " Attribs", q); xf(q); }
  sb_s(&b, "-\n"); nv(&b, " Directory", p->path); nn(&b, " Files", p->n, "");
  t[0] = up((u8)p->path[0]); t[1] = ':'; t[2] = 0;
  if (!fs_df(t[0] - '@', &x, &y)) { x >>= 10; y >>= 10; sb_s(&b, "-\n"); nv(&b, " Drive", t); nn(&b, " Total", x, " KB"); nn(&b, " Free", y, " KB"); }
  sb_s(&b, "-\n"); nn(&b, " Memory", heap_free(), " bytes free");
  return sb_done(&b);
}
u16 mcmv;                               /* A_MOVE: the cursor goes to this line */
u8 BANKED(mc_do)(u8 c) {
  Pane *p = pn + act, *q = pn + (act ^ 1); char *b, *t; u8 r = A_NONE; u16 i;
  switch (c) {
  case MK_LINE: return A_LINE;
  case MK_HID: mcop ^= 2; mc_ini(); return A_LOAD;
  case MK_LAY: mcop ^= 1; mcmb = !(mcop & 1); mcro = 17 - mcmb; mc_ini(); p->top = q->top = 0; return A_DRAW;
  case MK_PAUSE: mcop ^= 4; mc_ini(); return A_NONE;
  case MK_TOP: mcmv = p->top; return A_MOVE;
  case MK_MID: i = p->top + ROWS / 2; goto mv;
  case MK_BOT: i = p->top + ROWS - 1; mv: mcmv = i < p->n ? i : p->n - 1; return A_MOVE;
  case MK_HOTADD: hotl(1); say("Directory hotlist", "This directory is in it now (C-\\)"); return A_NONE;
  case MK_HOT: mc_save(); r = hotl(0); mc_rest(0); return r ? A_CD : A_NONE;
  case MK_BACK: if (!p->back[0]) return A_NONE; mcmd = sdup(p->back); return A_CD;
  case MK_ODIR: if (p->zl) return A_NONE; get(p, p->cur, &f1); t = sdup(p->path);
    if (p->n && f1.e.attr & A_DIR) {
      if (f1.e.name[0] == '.') { for (b = t + strlen(t); *b != '/'; b--) ; b[b - t == 2] = 0; } else { char *n = joinpath(t, f1.e.name); xf(t); t = n; }
    }
    if (strlen(t) < 70) { strcpy(q->path, t); q->zl = 0; q->cur = q->top = 0; r = A_OTHER; } xf(t); return r;
  case MK_PATH: case MK_OPATH: t = c == MK_PATH ? p->path : q->path; ins(t); if (t[strlen(t) - 1] != '/') ins("/"); return A_LINE;
  case MK_NAME: if (!p->n) return A_NONE; get(p, p->cur, &f1); ins(f1.e.name); ins(" "); return A_LINE;
  case MK_TAGS: if (!p->tags) return b_mc_do(MK_NAME); for (i = 0; i < p->n; i++) { get(p, i, &f1); if (f1.tag) { ins(f1.e.name); ins(" "); } } return A_LINE;
  case MK_PREV: case MK_NEXT:
    if (!mccn) hp = 0;
    if (c == MK_NEXT && hp < 2) { hp = 0; mccn = mccp = 0; return A_LINE; }
    t = hist_get(c == MK_PREV ? hp : hp - 2); if (t) { set(t); xf(t); hp += c == MK_PREV ? 1 : -1; } return A_LINE;
  case MK_HIST: { Vec v; i16 k; vec_init(&v); for (i = 0; i < 60 && heap_free() > 2500 && (t = hist_get(i)) != 0; i++) vec_add(&v, t);
    if (!v.n) { vec_free(&v); return A_NONE; } mc_save(); t = sdup("Command history"); k = mc_pick(t, &v, 0); xf(t); if (k >= 0) { set(v.v[k]); r = A_LINE; } vec_free(&v); mc_rest(0); return r; }
  case MK_SORT: { Vec v; i16 k; static cc *const s[] = { "Name", "Extension", "Size", "Modify time", "Unsorted", "Reverse order" };
    vec_init(&v); for (i = 0; i < 6; i++) { t = xm(20); t[0] = i == 5 ? p->sort & 8 ? '+' : ' ' : (p->sort & 7) == i ? '>' : ' '; t[1] = ' '; strcpy(t + 2, s[i]); vec_add(&v, t); }
    mc_save(); t = sdup("Sort order"); k = mc_pick(t, &v, 0); xf(t); vec_free(&v); mc_rest(0); if (k < 0) return A_NONE; if (k == 5) p->sort ^= 8; else p->sort = p->sort & 8 | (u8)k; return A_LOADP; }
  case MK_FILT: b = xm(18); strcpy(b, p->flt); if (!dlg("Filter", "Only these files are shown, e.g. *.txt (empty: all of them)", 0, okc, b, 15)) { if (eq(b, "*") || eq(b, "*.*")) *b = 0; for (t = b; *t; t++) *t = lo((u8)*t); strcpy(p->flt, b); r = A_LOADP; } xf(b); return r;
  case MK_CD: b = xm(72); *b = 0; if (!dlg("Quick cd", "Directory (or a drive, e.g. g:/)", 0, okc, b, 68) && *b) { mcmd = eq(b, "-") ? sdup(p->back) : sdup(b); r = A_CD; } xf(b); return r;
  case MK_DSIZE: if (p->zl || !p->n) return A_NONE; sizes(); return A_LIST;
  case MK_CHMOD: get(p, p->cur, &f1); if (p->zl || !p->n || (!p->tags && f1.e.name[0] == '.')) return A_NONE; chm(); return eq(p->path, pn[act ^ 1].path) ? A_LOAD : A_LOADP;
  case MK_NEWF: if (p->zl) return A_NONE; b = xm(72); *b = 0; if (!dlg("Edit a new file", "Name:", 0, okc, b, 68) && *b) { mcmd = sdup(b); r = A_EDIT; } xf(b); return r;
  case MK_EXT: mcmd = cfile("mc.ext"); return A_EDIT;
  case MK_MNU: mcmd = cfile("mc.mnu"); return A_EDIT;
  case MK_COLOR: mc_save(); mc_theme(); mc_rest(0); return A_NONE;
  case MK_MKD: b = xm(80); *b = 0; if (!dlg("Create a new directory", "Enter directory name:", 0, okc, b, 70) && *b) { if (fs_mkdir(b)) { t = xm(66); fs_errstr(fs_err, t); say("Mkdir", t); xf(t); } else { strcpy(p->at, strlen(b) < 13 ? b : ""); r = A_LOAD; } } xf(b); return r;
  }
  if (c >= MK_OWN && c < MK_OWN + 20) return mc_own(c - MK_OWN) == K_RUN ? A_RUN : A_NONE;
  return A_NONE;
}
#endif
