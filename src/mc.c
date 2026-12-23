/* mc: the two-panel file manager */
#include "sh.h"
#ifdef HOST
#define ret_st 0
#else
extern u8 ret_st;
#endif
#ifndef HOST
#include "mc.h"
Pane *pn; u8 act;
#define ob mc_ob
char mc_ob[120]; static u8 on;      /* a piece of output */
static char *cl; static u8 cn;          /* the command line */
static u8 sg[2];                        /* the RAM segments of the lists (big machines) */
#define CLM 120
/* inks: 1 white on blue, 3 yellow on blue, 5 black on cyan, 7 green on blue */
extern char glyphs[8][9];
static const char gc[] = "|\177{}`\\[]";
static const char glyph[8][9] = {
  { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 }, { 0, 0, 0, 0, 0x7E, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0x1E, 0x10, 0x10, 0x10, 0x10 }, { 0, 0, 0, 0, 0x70, 0x10, 0x10, 0x10, 0x10 },
  { 0x10, 0x10, 0x10, 0x10, 0x1E, 0, 0, 0, 0 }, { 0x10, 0x10, 0x10, 0x10, 0x70, 0, 0, 0, 0 },
  { 0x10, 0x10, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10, 0x10 }, { 0x10, 0x10, 0x10, 0x10, 0x70, 0x10, 0x10, 0x10, 0x10 } };

static u8 li, nb;                       /* the current ink; the keys are only looked at now and then: EXOS is slow */
static void of(void) { if (on) scr_put(ob, on); on = 0; if (!(++nb & 3)) con_brk(); }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, i16 w) {          /* exactly |w| columns; w < 0: right aligned */
  i16 n = strlen(s), k = w < 0 ? -w : w;
  if (w < 0) for (; k > n; k--) oc(' ');
  for (; k && *s; k--) oc(*s++);
  for (; k; k--) oc(' ');
}
static void rep(char c, u8 n) { while (n--) oc(c); }
static void font(const char (*g)[9]) {
  u8 i, j;
  for (i = 0; i < 8; i++) { if (on > 100) of(); oc(27); oc('K'); oc(gc[i]); for (j = 0; j < 9; j++) oc(g[i][j]); }
  of();
}
static void pal(cc *s) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(s[i]); of(); }
static void scr(u8 open) {
  li = 0;
  if (open) {
    con_flush(); os("\033o\033s"); ik(1); pal("\4\4\4\4\4\4\4\4"); oc(26); of();     /* (blue on blue) */
    font(glyph); pal("\4\377\4\333\266\0\4\222");
  } else {
    pal("\0\0\0\0\0\0\0\0"); ik(1); oc(26); font(glyphs); pal("\0\377\0\222\0\266\0\333"); os("\033S\033O"); of(); con_x = 0;
  }
}
static i16 key(void) { i16 c; of(); con_brk(); if (intr) { intr = 0; return 27; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

void BANKED(mc_end)(void) { on = 0; scr(0); }   /* after an abort */

/* ---- the lists ---------------------------------------------------- */
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
static void put(Pane *p, u16 k, Fe *e) { if (p->seg) far_wr(p->seg, k, e, ESZ); else memcpy(p->mem + k, e, ESZ); }
static cc *ext(cc *s) { s = strchr(s, '.'); return s ? s : ""; }
static i16 cmpe(Fe *a, Fe *b, u8 s) {
  i16 r = 0;
  if (a->e.name[0] == '.') return -1;
  if (b->e.name[0] == '.') return 1;
  if ((a->e.attr ^ b->e.attr) & A_DIR) return a->e.attr & A_DIR ? -1 : 1;
  if (s == 1) r = strcmp(ext(a->e.name), ext(b->e.name));
  else if (s == 2) r = a->e.size < b->e.size ? 1 : a->e.size > b->e.size ? -1 : 0;
  else if (s == 3) r = a->e.date != b->e.date ? (a->e.date < b->e.date ? 1 : -1) : a->e.time < b->e.time ? 1 : a->e.time > b->e.time ? -1 : 0;
  return r ? r : strcmp(a->e.name, b->e.name);
}
static void drop(Pane *p) { xf(p->ix); xf(p->mem); p->ix = 0; p->mem = 0; p->n = 0; }
static u8 isroot(Pane *p) { return !p->path[3]; }
static Fe f1, f2;
static void load(Pane *p, cc *at_) {    /* reads the directory p->path (it is the current one) */
  Dir *d = xm(sizeof(Dir)); u16 n = 0, max, i, j, g, t, o = 0, *q; u8 dd = !isroot(p);
  drop(p); p->tags = 0; p->tagsz = 0; p->more = 0;
  if (p->seg) max = 16384 / ESZ;
  else {
    if (!fs_opendir(d, dot)) while (fs_readdir(d, &f1.e)) n++;
    n += dd; max = (heap_free() - 3000) / (ESZ + 2); if (max > 32000) max = 0; if (p == pn) max >>= 1;
    if (n < max) max = n;
    p->mem = xm(max * ESZ + 1); n = 0;
  }
  if (dd && max) { memset(&f1, 0, ESZ); strcpy(f1.e.name, ".."); f1.e.attr = A_DIR; put(p, n++, &f1); o = ESZ; }
  f1.tag = 0;
  if (!fs_opendir(d, dot)) while (fs_readdir(d, &f1.e)) { if (n >= max) { p->more = 1; break; } put(p, o, &f1); n++; o += ESZ; }
  xf(d);
  p->n = n; p->ix = xm(n * 2 + 2);
  for (i = t = 0; i < n; i++, t += ESZ) p->ix[i] = t;
  for (g = 1; g < n / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) for (i = g; i < n; i++) {
    t = p->ix[i]; get(p, i, &f1);
    q = p->ix + i;
    for (j = i; j >= g; j -= g) { get(p, j - g, &f2); if (cmpe(&f2, &f1, p->sort) <= 0) break; *q = q[-(i16)g]; q -= g; }
    *q = t;
  }
  if (p->cur >= n) p->cur = n ? n - 1 : 0;
  if (at_) for (i = 0; i < n; i++) { get(p, i, &f1); if (eq(f1.e.name, at_)) { p->cur = i; break; } }
  if (p->cur < p->top || p->cur >= p->top + ROWS) p->top = p->cur > ROWS / 2 ? p->cur - ROWS / 2 : 0;
}
static u8 godir(Pane *p) { if (fs_chdir(p->path)) { fs_chdir(dot); fs_getcwd(p->path); return 1; } fs_getcwd(p->path); return 0; }
static void reload(void) {              /* both, the active one last: its directory stays the current one */
  Pane *q = pn + (act ^ 1), *p = pn + act; char t1[13], t2[13];
  strcpy(t1, p->at); strcpy(t2, q->at); p->at[0] = q->at[0] = 0;
  if (q->n) { get(q, q->cur, &f1); strcpy(t2, f1.e.name); }
  if (p->n) { get(p, p->cur, &f1); strcpy(t1, f1.e.name); }
  godir(q); load(q, *t2 ? t2 : 0); godir(p); load(p, *t1 ? t1 : 0);
}

/* ---- the picture -------------------------------------------------- */
static u8 isx(cc *n) { n = ext(n); return eq(n, ".com") || eq(n, ".sh") || eq(n, ".bas"); }
static void n2(u8 v) { char t = '0'; while (v > 9) { v -= 10; t++; } oc(t); oc('0' + v); }
static void sizes(u32 v, char *t) { if (v > 9999999) { ltoa10(v >> 10, t); strcat(t, "K"); } else ltoa10(v, t); }
static void info(Fe *e) {               /* " size  date time": 9 + 1 + 14 */
  char t[12];
  if (e->e.attr & A_DIR) strcpy(t, e->e.name[0] == '.' ? "UP--DIR" : "<DIR>"); else sizes(e->e.size, t);
  op(t, -8); oc(' ');
}
static void date(Fe *e) {
  u16 d = e->e.date, t = e->e.time;
  if (!d) { rep(' ', 14); return; }
  n2((d >> 9) + 80 > 99 ? (d >> 9) - 20 : (d >> 9) + 80); oc('-'); n2(d >> 5 & 15); oc('-'); n2(d & 31); oc(' '); n2(t >> 11); oc(':'); n2(t >> 5 & 63);
}
static void row(u8 k, u8 r) {           /* a line of the list */
  Pane *p = pn + k; u16 i = p->top + r; u8 c; char nm[14];
  at(2 + r, k ? 40 : 0); ik(1); oc(B_V);
  if (i >= p->n) { rep(' ', 13); oc(B_V); rep(' ', 9); oc(B_V); rep(' ', 14); oc(B_V); of(); return; }
  get(p, i, &f1);
  c = f1.tag ? 3 : isx(f1.e.name) && !(f1.e.attr & A_DIR) ? 7 : 1;
  if (i == p->cur && k == act) c = 5;
  ik(c);
  oc(f1.tag ? '+' : f1.e.attr & A_DIR ? '/' : c == 7 || isx(f1.e.name) ? '*' : ' ');
  strcpy(nm, f1.e.name); op(nm, 12);
  if (c != 5) ik(1); oc(B_V); if (c != 5) ik(c);
  info(&f1); if (c != 5) ik(1); oc(B_V); if (c != 5) ik(c); date(&f1);
  ik(1); oc(B_V); of();
}
static void mini(u8 k) {                /* the line below the list */
  Pane *p = pn + k; char t[12];
  at(20, k ? 41 : 1);
  if (p->tags) { ik(3); ltoa10(p->tags, t); oc(' '); os(t); os(" files, "); { u8 b = strlen(t); ltoa10(p->tagsz, t); op(t, 38 - 9 - b); } }
  else if (p->n) { get(p, p->cur, &f1); ik(1); oc(' '); op(f1.e.name, 13); info(&f1); oc(' '); date(&f1); oc(f1.e.attr & A_RO ? 'R' : ' '); }
  else { ik(1); rep(' ', 38); }
  of();
}
static void title(u8 k) {
  Pane *p = pn + k; u8 x = k ? 40 : 0, n = strlen(p->path), a; cc *s = p->path;
  if (n > 30) { s += n - 30; n = 30; }
  at(0, x); ik(1); oc(B_TL); a = (36 - n) / 2; rep(B_H, a); ik(k == act ? 5 : 1); oc(' '); os(s); oc(' '); ik(1); rep(B_H, 36 - n - a); oc(B_TR); of();
}
static void frame(u8 k) {
  Pane *p = pn + k; u8 x = k ? 40 : 0;
  title(k);
  at(1, x); oc(B_V); ik(3); op(p->sort == 0 ? "'Name" : p->sort == 1 ? "'Name.ext" : " Name", 13); ik(1); oc(B_V); ik(3); op(p->sort == 2 ? " 'Size" : "  Size", 9); ik(1); oc(B_V); ik(3); op(p->sort == 3 ? "  'Date" : "   Date", 14); ik(1); oc(B_V);
  at(19, x); oc(B_L); rep(B_H, 38); oc(B_R);
  at(20, x); oc(B_V); at(20, x + 39); oc(B_V);
  at(21, x); oc(B_BL); rep(B_H, 38); oc(B_BR); of();
  if (p->more) { at(19, x + 10); ik(3); os(" more files... "); }
}
static void list(u8 k) { u8 r; for (r = 0; r < ROWS; r++) row(k, r); mini(k); }
static void cmdline(void) {
  u8 w = strlen(pn[act].path), s;
  con_brk(); if (keysw) return;
  if (w > 40) w = 40;
  at(22, 0); ik(7); op(pn[act].path, w); ik(1); os("$ "); w = 76 - w;
  s = cn > w ? cn - w : 0; cl[cn] = 0; os(cl + s); ik(5); oc(' '); ik(1); oc(25); of();
}
static void keys(void) {
  static cc *const k[] = { "Help", "Menu", "View", "Edit", "Copy", "RenMov", "Mkdir", "Delete", "Sort", "Quit" }; u8 i; char t[4];
  at(23, 0);
  for (i = 0; i < 10; i++) { ltoa10(i + 1, t); ik(1); os(t); ik(5); op(k[i], i == 9 ? 5 : 6); ik(1); if (i < 9) oc(' '); }
  of();
}
static void all_(void) { frame(0); frame(1); list(0); list(1); cmdline(); keys(); }

/* ---- dialogs ------------------------------------------------------ */
static u8 bx, bw;
static void box(cc *title, cc *a, u8 h) {
  u8 i, n = strlen(title), m = strlen(a);
  bw = m + 6 > 50 ? m + 6 : 50; if (bw > 76) bw = 76; bx = (80 - bw) / 2;
  ik(5);
  for (i = 0; i < h + 4; i++) {
    at(7 + i, bx);
    if (i == 0 || i == h + 3) rep(' ', bw);
    else if (i == 1 || i == h + 2) { oc(' '); oc(i == 1 ? B_TL : B_BL); rep(B_H, bw - 4); oc(i == 1 ? B_TR : B_BR); oc(' '); }
    else { oc(' '); oc(B_V); rep(' ', bw - 4); oc(B_V); oc(' '); }
  }
  at(8, bx + (bw - n - 2) / 2); oc(' '); os(title); oc(' ');
  at(9, bx + 3); op(a, bw - 6); of();
}
static void undlg(void) { u8 r; for (r = 5; r < 14; r++) { row(0, r); row(1, r); } }
static u8 ask(cc *title, cc *a) {       /* yes / no */
  i16 c;
  box(title, a, 3); at(11, 28); os("( Y ) Yes      ( N ) No"); of();
  for (;;) { c = lo((u8)key()); if (c == 'y' || c == 'i' || c == 13) { undlg(); return 1; } if (c == 'n' || c == 27 || c == 0xFA) { undlg(); return 0; } }
}
static void say(cc *title, cc *a) { box(title, a, 3); at(11, 31); os("(press a key)"); key(); undlg(); }
static u8 input(cc *title, cc *a, char *b, u8 max) {
  i16 c; u8 n = strlen(b), s, first = 1;
  box(title, a, 3);
  for (;;) {
    con_brk(); b[n] = 0;
    if (keysw) goto next;                 /* more keys are waiting */
    at(11, bx + 3); ik(1); s = n > bw - 8 ? n - (bw - 8) : 0; b[n] = 0; op(b + s, bw - 6); at(11, bx + 3 + n - s); ik(3); oc('_'); ik(1);
  next:
    c = key();
    if (c == 13) { undlg(); return 1; }
    if (c == 27) { undlg(); return 0; }
    if (c == 0xA4 || c == 8) { if (n) n--; }
    else if (c == 21) n = 0;
    else if (c >= 32 && c < 127 && n < max) { if (first) n = 0; b[n++] = (char)c; }
    first = 0;
  }
}

/* ---- the work ----------------------------------------------------- */
static Str *e0, *em;
static void eon(void) { e0 = fd[2]; em = str_mem(); fd[2] = em; }       /* messages are collected */
static void eoff(cc *title) {
  char *l; fd[2] = e0; str_rewind(em); l = sgets_(em); str_close(em);
  if (l) { say(title, l + 6); xf(l); }
}
static void each(u8 what) {             /* 0 copy, 1 move, 2 delete: the tagged files or the current one */
  Pane *p = pn + act, *q = pn + (act ^ 1); char *b = xm(130), *a, *t; Ent *e = xm(sizeof(Ent)); u16 i, cnt = p->tags, one = p->cur; u8 isd = 0, all_yes = 0; char nm[13]; char num[12];
  static cc *const ttl[] = { "Copy", "Rename / Move", "Delete" };
  get(p, one, &f1); strcpy(nm, f1.e.name);
  if (!cnt && nm[0] == '.') { xf(b); xf(e); return; }
  if (cnt) { ltoa10(cnt, num); strcpy(b, num); strcat(b, " files"); } else { strcpy(b, "\""); strcat(b, nm); strcat(b, "\""); }
  if (what == 2) { strcat(b, " will be deleted"); if (!ask(ttl[2], b)) { xf(b); xf(e); return; } }
  else {
    t = sdup(b); strcpy(b, cnt || what == 0 || !eq(p->path, q->path) ? q->path : nm);
    if (b[strlen(b) - 1] != '/' && b[1] == ':') strcat(b, "/");
    { char *u = xm(40); strcpy(u, t); strcat(u, "  to:"); i = input(ttl[what], u, b, 120); xf(u); } xf(t);
    if (!i || !*b) { xf(b); xf(e); return; }
    i = strlen(b); if (b[i - 1] == '/') { isd = 1; if (i > 1 && b[i - 2] != ':') b[i - 1] = 0; }
    if (fs_stat(b, e) == 0 && e->attr & A_DIR) isd = 1;
    else if (isd || cnt > 1) { say(ttl[what], cnt > 1 && !isd ? "The target must be a directory" : "The directory does not exist"); xf(b); xf(e); return; }
  }
  eon();
  for (i = 0; i < p->n; i++) {
    get(p, i, &f1);
    if (cnt ? !f1.tag : i != one) continue;
    strcpy(nm, f1.e.name);
    if (what != 2) {
      a = isd ? joinpath(b, nm) : sdup(b);
      if (clash(nm, a)) { xf(a); fd[2] = e0; say(ttl[what], what ? "The source and the target are the same" : "Copy to where? This is the same directory (TAB: other panel)"); fd[2] = em; break; }
      if (!fs_stat(a, e) && !(e->attr & A_DIR) && !all_yes) {
        t = xm(40); strcpy(t, e->name); strcat(t, " exists. Overwrite?");
        fd[2] = e0; if (!ask(ttl[what], t)) { fd[2] = em; xf(t); xf(a); continue; } fd[2] = em; xf(t);
      }
    } else a = 0;
    at(22, 0); ik(3); op(ttl[what], 16); op(nm, 14); oc(25); of();
    t = sdup(nm);
    if (what == 0) copy_tree(t, a); else if (what == 1) move_file(t, a); else rm_tree(t);
    xf(t); xf(a);
    if (intr) { intr = 0; break; }
  }
  xf(b); xf(e);
  eoff(ttl[what]);
  reload(); all_();
}
static u8 keep;                         /* the lists stay: nothing changes on the disk */
static void leave(void) {
  u8 i;
  if (keep) { scr(0); return; }
  for (i = 0; i < 2; i++) if (pn[i].n) { get(pn + i, pn[i].cur, &f1); strcpy(pn[i].at, f1.e.name); }
  drop(pn); drop(pn + 1); scr(0); }
static void back(u8 wait) {             /* after a command: the panels again */
  if (wait) { con_flush(); if (con_x) nl(); outs("\033[36m(press a key)\033[0m"); con_flush(); key(); }
  godir(pn + act);
  intr = 0; con_x = 0; scr(1); if (!keep) reload(); keep = 0; all_();
}
static char *quote(cc *s) { Sb b; sb_init(&b); sb_c(&b, '\''); sb_s(&b, s); sb_c(&b, '\''); return sb_done(&b); }
static u8 kind(cc *nm) {                /* the first bytes: 0 text, 1 a loadable program, 2 binary, 3 BASIC */
  Str *s = str_open(nm, 0); u16 n; u8 r = 0, i, c;
  if (!s) return 0;
  n = sfill(s);
  if (n > 1 && !s->buf[0]) { c = s->buf[1]; r = c == 4 ? 3 : c == 5 || c == 6 || c == 7 || c == 2 ? 1 : 2; }
  else for (i = 0; i < 100 && i < n; i++) { c = s->buf[i]; if (c < 9 || (c > 13 && c < 26)) r = 2; }
  str_close(s);
  return r;
}
static void view(cc *nm) {
  char *q = quote(nm), *l; Sb b; u8 k;
  k = kind(nm);
  sb_init(&b); if (k) { sb_s(&b, "xxd "); sb_s(&b, q); sb_s(&b, " | more"); } else { sb_s(&b, "more "); sb_s(&b, q); }
  l = sb_done(&b); xf(q); keep = pn->seg && pn[1].seg; leave(); run_string(l); xf(l); back(1);
}
static void enter(void) {               /* ENTER on a file or a directory */
  Pane *p = pn + act; char nm[13], old[13]; u8 k; char *t; u16 i;
  if (!p->n) return;
  get(p, p->cur, &f1); strcpy(nm, f1.e.name);
  if (f1.e.attr & A_DIR) {
    old[0] = 0;
    if (nm[0] == '.') { t = p->path + strlen(p->path); while (t > p->path && t[-1] != '/') t--; strcpy(old, t); }
    t = sdup(nm); i = fs_chdir(t); xf(t);
    if (i) { t = xm(66); fs_errstr(fs_err, t); say("Error", t); xf(t); return; }
    fs_getcwd(p->path); p->cur = p->top = 0; load(p, old);
    frame(act); list(act); cmdline();
    return;
  }
  k = kind(nm);
  if (k == 1 || k == 3 || eq(ext(nm), ".bas")) {      /* a program: it takes the place of the shell */
    leave(); hist_save(); t = sdup(nm); run_file(t, 0, 0, 1); xf(t); back(1);
  } else if (eq(ext(nm), ".sh")) {
    leave(); t = sdup(nm); run_file(t, 0, 0, 1); xf(t); if (flow) flow = 0; back(1);
  } else view(nm);
}
static void tagit(u16 i, u8 t) {        /* 0 off, 1 on, 2 toggle */
  Pane *p = pn + act;
  get(p, i, &f1);
  if (f1.e.name[0] == '.') return;
  if (t == 2) t = !f1.tag;
  if (t == f1.tag) return;
  f1.tag = t; put(p, p->ix[i], &f1);
  if (t) { p->tags++; p->tagsz += f1.e.size; } else { p->tags--; p->tagsz -= f1.e.size; }
}
static void group(u8 t) {
  char *b = xm(40); u16 i; Pane *p = pn + act;
  strcpy(b, "*");
  if (t == 2 || input(t ? "Select" : "Unselect", "Pattern, e.g. *.txt", b, 30))
    for (i = 0; i < p->n; i++) { get(p, i, &f1); if (!(f1.e.attr & A_DIR) && (t == 2 || match(b, f1.e.name))) tagit(i, t); }
  xf(b); list(act);
}
static void move(i16 d) {
  Pane *p = pn + act; i16 c = (i16)p->cur + d; u16 old = p->cur, ot = p->top;
  if (c >= (i16)p->n) c = p->n - 1; if (c < 0) c = 0;
  p->cur = c;
  if (p->cur < p->top) p->top = p->cur;
  if (p->cur >= p->top + ROWS) p->top = p->cur - ROWS + 1;
  if (p->top == ot) { if (old != p->cur) { row(act, old - p->top); row(act, p->cur - p->top); mini(act); } return; }
  if (d == 1 || d == -1) {              /* half a page at once: scrolling is slow here */
    if (d > 0) p->top = p->cur - ROWS / 2; else p->top = p->cur > ROWS / 2 ? p->cur - ROWS / 2 : 0;
    if (p->top + ROWS > p->n && p->n > ROWS) p->top = p->n - ROWS;
  }
  list(act);
}
static void other(void) { act ^= 1; godir(pn + act); title(0); title(1); row(0, pn[0].cur - pn[0].top); row(1, pn[1].cur - pn[1].top); cmdline(); }
static void help(void) { keep = 1; leave(); mc_help(); back(1); }
/* the cursor goes to the next name that begins with b */
static u8 seek(cc *b, u16 from) {
  Pane *p = pn + act; u16 i, k = from; u8 n = strlen(b);
  for (i = 0; i < p->n; i++, k++) {
    if (k >= p->n) k = 0;
    get(p, k, &f1);
    if (!memcmp(f1.e.name, b, n)) { move((i16)(k - p->cur)); return 1; }
  }
  return 0;
}
static i16 quick(void) {                /* Ctrl-S: type the beginning of the name; the key that ends it */
  char b[13]; u8 n = 0; i16 c;
  for (;;) {
    b[n] = 0;
    con_brk(); if (!keysw) { at(22, 0); ik(3); os("Quick search: "); os(b); ik(5); oc(' '); ik(1); oc(25); of(); }
    c = lo((u8)key());
    if ((c == 0xA4 || c == 8) && n) n--;
    else if (c == K_QS) seek(b, pn[act].cur + 1);
    else if (c > 32 && c < 127) { if (n < 12) { b[n] = (char)c; b[n + 1] = 0; if (seek(b, pn[act].cur)) n++; } }
    else break;
  }
  cmdline();
  return c == 27 ? 0 : c;
}
static void drive(void) {
  Pane *p = pn + act; char *b = xm(8); b[0] = 0;
  if (input("Drive", "The letter of the drive (a, b, c...)", b, 1) && isal((u8)*b)) {
    strcpy(b + 1, ":");
    if (fs_chdir(b)) { char *m = xm(66); fs_errstr(fs_err, m); say("Drive", m); xf(m); all_(); }
    else { fs_getcwd(p->path); p->cur = p->top = 0; load(p, 0); frame(act); list(act); cmdline(); }
  }
  xf(b);
}
static void wait_(cc *s) { at(22, 0); ik(3); op(s, 78); oc(25); of(); }
static void find_(void) {
  Pane *p = pn + act; char *b = xm(40), *t = xm(40), *r, *q; Ent *e;
  strcpy(b, "*"); t[0] = 0;
  if (input("Find a file (from this directory down)", "Name or pattern, e.g. *.txt", b, 30) && input("Find a file", "Text in the file (empty: any file)", t, 30)) {
    wait_("Searching... (STOP ends it)");
    r = mc_find(b, t); li = 0; xf(b); xf(t);
    if (r) {                            /* the full name of the chosen file */
      q = (char *)basen(r); b = sdup(q);
      if (q - r > 3) q[-1] = 0; else *q = 0;
      strcpy(p->path, r); godir(p); p->cur = p->top = 0; load(p, b); xf(b); xf(r);
    }
    godir(p); all_();
  } else { xf(b); xf(t); }
}
static void comp(void) {
  u8 i, full; u16 n; char *t;
  if (eq(pn[0].path, pn[1].path)) { say("Compare", "Both panels show the same directory"); return; }
  full = ask("Compare the directories", "Read the contents of the files too? (slow)");
  for (i = 0; i < 2; i++) if (pn[i].sort) { pn[i].sort = 0; godir(pn + i); load(pn + i, 0); }
  godir(pn + act);
  wait_("Comparing... (STOP ends it)");
  n = mc_cmp(full); li = 0; all_();
  t = xm(60);
  if (n) { ltoa10(n, t); strcat(t, " different files are selected"); } else strcpy(t, "The files are the same");
  say("Compare", t); xf(t);
}
static void edit_(cc *nm) {             /* the built-in editor or $EDITOR */
  Sb b; char *q, *t = sdup("EDITOR"); cc *v = var_get(t);
  sb_init(&b); sb_s(&b, v && *v ? v : "edit"); sb_c(&b, ' '); q = quote(nm); sb_s(&b, q); xf(q); xf(t);
  t = sb_done(&b); leave(); run_string(t); xf(t); back(status > 1);
}
static void run_line(void) {
  char *t; cl[cn] = 0; t = sdup(cl); cn = 0; leave();
  outs("\033[32m"); outs(pn[act].path); outs("\033[0m$ "); outln(t);
  hist_add(t); run_string(t); xf(t);
  if (flow != FL_EXIT) { flow = 0; fs_getcwd(pn[act].path); back(1); }
}
/* for a program that ends and comes back: mc -R active sort sort name name path path */
char *BANKED(mc_state)(void) {
  Sb b; u8 i; char *q;
  if (!mc_on) return 0;
  fs_getcwd(pn[act].path);
  sb_init(&b); sb_s(&b, "mc -R "); sb_c(&b, '0' + act);
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); sb_c(&b, '0' + pn[i].sort); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); q = quote(pn[i].at); sb_s(&b, q); xf(q); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); q = quote(pn[i].path); sb_s(&b, q); xf(q); }
  sb_c(&b, '\n');
  return sb_done(&b);
}
/* is ALT or CTRL held down? The keyboard driver gives the same code for ENTER with them */
static u8 mc_alt(void) {
  u8 b5, a, c;
  far_rd(0xFF, 0x3FFF, &b5, 1);         /* PORTB5: what the EXOS wrote there last (tape and printer bits) */
  c = kb_row((b5 & 0xF0) | 1); a = kb_row((b5 & 0xF0) | 7); kb_row(b5);
  return !(a & 0x80) || !(c & 0x80);
}
i16 BANKED(c_mc)(i16 n, char **v) {
  i16 c; Pane *p; u8 i, esc = 0; u16 g; char *t;
  if (!tty(1) || !tty(0)) { errs("mc", 0, "needs the screen"); return 1; }
  if (ret_st && n == 1) return 0;       /* bash.rc after a return: the old mc comes later */
  if (mc_on) { errs("mc", 0, "already running"); return 1; }
  pn = xm(2 * sizeof(Pane)); memset(pn, 0, 2 * sizeof(Pane)); cl = xm(CLM + 2); cn = act = keep = 0; mc_on = 1;
  for (i = 0; i < 2; i++) { if (!sg[i] && (g = seg_get()) != 0) sg[i] = (u8)g; pn[i].seg = sg[i]; fs_getcwd(pn[i].path); }
  if (n == 9 && eq(v[1], "-R")) {
    for (i = 0; i < 2; i++) { pn[i].sort = v[3 + i][0] - '0'; if (strlen(v[7 + i]) < sizeof(pn[i].path)) strcpy(pn[i].path, v[7 + i]); }
    act = v[2][0] - '0';
    scr(1);
    for (i = 0; i < 2; i++) { godir(pn + i); load(pn + i, v[5 + i]); }
    godir(pn + act); all_(); goto on;
  }
  if (n > 1) {
    t = n > 2 ? fs_abs(v[2]) : 0;       /* (before the directory changes) */
    if (!fs_chdir(v[1])) fs_getcwd(pn[0].path);
    if (t && !fs_chdir(t)) fs_getcwd(pn[1].path);
    if (t) xf(t);
  }
  scr(1); reload(); all_();
on:
  for (;;) {
    p = pn + act;
    c = key();
  again:
    p = pn + act;
    if (esc) {
      esc = 0;
      if (c >= '1' && c <= '9') c = 0xF0 + c - '0'; else if (c == '0') c = 0xFA; else { if (c == 27) { cn = 0; cmdline(); } continue; }
    }
    if (c >= 32 && c < 127 && !(!cn && (c == '+' || c == '-' || c == '*' || (c == ' ')))) { if (cn < CLM) { cl[cn++] = (char)c; cmdline(); } continue; }
    switch (c) {
    case 27: esc = 1; break;
    case 0xB0: move(-1); break;
    case 0xB4: move(1); break;
    case 0xB8: case 0xB1: move(-(ROWS - 1)); break;
    case 0xBC: case 0xB5: move(ROWS - 1); break;
    case 0xB2: move(-16000); break;
    case 0xB6: move(16000); break;
    case 9: other(); break;
    case 13: if (mc_alt()) goto name; if (cn) { run_line(); if (flow == FL_EXIT) { flow = 0; goto out; } }      /* exit: back to the shell, not to the BASIC */ else enter(); break;
    case 0xA4: case 8: if (cn) { cn--; cmdline(); } break;
    case ' ': case 0xA8: case 20: if (p->n) { tagit(p->cur, 2); if (p->cur + 1 < p->n) move(1); else { row(act, p->cur - p->top); mini(act); } mini(act); } break;
    case '+': group(1); break;
    case '-': group(0); break;
    case '*': group(2); break;
    case 16: name: if (p->n) { get(p, p->cur, &f1); for (t = f1.e.name; *t && cn < CLM; ) cl[cn++] = *t++; if (cn < CLM) cl[cn++] = ' '; cmdline(); } break;
    case 18: reload(); all_(); break;
    case 21: { char *b = xm(70); strcpy(b, pn[0].path); strcpy(pn[0].path, pn[1].path); strcpy(pn[1].path, b); xf(b); i = pn[0].sort; pn[0].sort = pn[1].sort; pn[1].sort = i; act ^= 1; reload(); all_(); } break;
    case 5: strcpy(pn[act ^ 1].path, p->path); reload(); all_(); break;
    case 0xF1: help(); break;
    case 0xF2: c = mc_menu(); li = 0;
        if (c == K_RUN) { leave(); run_string(mcmd); xf(mcmd); if (flow) flow = 0; fs_getcwd(pn[act].path); back(1); }
        else if (c) { all_(); goto again; } else all_(); break;
    case K_FIND: find_(); break;
    case K_CMP: comp(); break;
    case K_DRV: drive(); break;
    case K_QS: if (p->n && (c = quick()) != 0) goto again; break;
    case 0xF3: case 0xF4: if (p->n) { char nm[13]; get(p, p->cur, &f1); if (f1.e.attr & A_DIR) { enter(); break; } strcpy(nm, f1.e.name);
        if (c == 0xF3) view(nm); else edit_(nm); } break;
    case 0xF5: if (p->n) each(0); break;
    case 0xF6: if (p->n) each(1); break;
    case 0xF7: { char *b = xm(80); b[0] = 0; if (input("Create a new directory", "Name:", b, 70) && *b) { if (fs_mkdir(b)) { char *m = xm(66); fs_errstr(fs_err, m); say("Mkdir", m); xf(m); } else { reload(); load(p, b); all_(); } } xf(b); } break;
    case 0xF8: case 0xA0: if (p->n) each(2); break;
    case 0xF9: p->sort = (p->sort + 1) & 3; load(p, 0); frame(act); list(act); break;
    case 0xFA: goto out;
    }
  }
out:
  leave();
  { char *a = xm(80); fs_getcwd(a); t = sdup(a); xf(a); a = sdup("PWD"); var_set(a, t); xf(a); xf(t); }
  xf(pn); xf(cl); mc_on = 0;
  return 0;
}
#endif
