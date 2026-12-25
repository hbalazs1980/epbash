/* mc: the two-panel file manager */
#include "sh.h"
#ifdef HOST
#define ret_st 0
#else
extern u8 ret_st;
#endif
#ifndef HOST
#include "mc.h"
Pane *pn; u8 act; Fe f1, f2;
#define ob mc_ob
u8 qv;
char mc_ob[120]; static u8 on;      /* a piece of output */
static char *cl; static u8 cn;          /* the command line */
static u8 sg[3];                        /* the RAM segments of the lists and of the picture (big machines) */
static u8 pic;                          /* sg[2] has the picture as it is without the box */
static u8 late;                         /* the list of the active panel is to be drawn when no more keys come */
#define CLM 120
/* inks: 1 white on blue, 3 yellow on blue, 5 black on cyan, 7 green on blue */

static u8 li, nb;                       /* the current ink; the keys are only looked at now and then: EXOS is slow */
static void of(void) { if (on) scr_put(ob, on); on = 0; if (!(++nb & 7)) con_brk(); }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, i16 w) {          /* exactly |w| columns; w < 0: right aligned */
  u8 n = strlen(s), k = w < 0 ? -w : w; char *d;
  if (on + k > 118) of();
  d = ob + on; on += k; memset(d, ' ', k); if (n > k) n = k;
  memcpy(w < 0 ? d + (k - n) : d, s, n);
}
static void rep(char c, u8 n) { if (on + n > 118) of(); memset(ob + on, c, n); on += n; }
static void scr(u8 open) { of(); mc_scr(open); li = 0; }
static i16 key(void) { i16 c; of(); con_brk(); if (intr) { intr = 0; return 27; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

void BANKED(mc_end)(void) { on = 0; scr(0); }   /* after an abort */

/* ---- the lists ---------------------------------------------------- */
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
static cc *ext(cc *s) { s = strchr(s, '.'); return s ? s : ""; }
static u8 godir(Pane *p) {
  if (p->zl) {                          /* the directory of the ZIP */
    char *t = sdup(p->path); u8 i = p->zl; while (t[i - 1] != '/') i--;
    t[i > 3 ? i - 1 : i] = 0; i = fs_chdir(t); xf(t);
    if (!i) return 0;
    p->zl = 0; strcpy(p->path, dot);
  }
  if (fs_chdir(p->path)) { fs_chdir(dot); fs_getcwd(p->path); return 1; } fs_getcwd(p->path); return 0; }
static void cwdp(void) { if (!pn[act].zl) fs_getcwd(pn[act].path); }
static void reload(void) {              /* both, the active one last: its directory stays the current one */
  Pane *q = pn + (act ^ 1), *p = pn + act; char t1[13], t2[13];
  strcpy(t1, p->at); strcpy(t2, q->at); p->at[0] = q->at[0] = 0;
  if (q->n) { get(q, q->cur, &f1); strcpy(t2, f1.e.name); }
  if (p->n) { get(p, p->cur, &f1); strcpy(t1, f1.e.name); }
  godir(q); mc_load(q, *t2 ? t2 : 0); godir(p);
  mcsame = p->seg && q->seg && !p->zl && !q->zl && p->sort == q->sort && eq(p->path, q->path);
  mc_load(p, *t1 ? t1 : 0); mcsame = 0;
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
  if (qv) { if (k != act) return; qv = 2; }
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
  if (qv && k != act) return;
  at(20, k ? 41 : 1);
  if (p->tags) { ik(3); ltoa10(p->tags, t); oc(' '); os(t); os(" files, "); { u8 b = strlen(t); ltoa10(p->tagsz, t); op(t, 38 - 9 - b); } }
  else if (p->n) { get(p, p->cur, &f1); ik(1); oc(' '); op(f1.e.name, 13); info(&f1); oc(' '); date(&f1); oc(f1.e.attr & A_RO ? 'R' : ' '); }
  else { ik(1); rep(' ', 38); }
  of();
}
static void title(u8 k) {
  Pane *p = pn + k; u8 x = k ? 40 : 0, n = strlen(p->path), a; cc *s = p->path;
  if (qv && k != act) return;
  if (n > 30) { s += n - 30; n = 30; }
  at(0, x); ik(1); oc(B_TL); a = (36 - n) / 2; rep(B_H, a); ik(k == act ? 5 : 1); oc(' '); os(s); oc(' '); ik(1); rep(B_H, 36 - n - a); oc(B_TR); of();
}
static void frame(u8 k) {
  Pane *p = pn + k; u8 x = k ? 40 : 0;
  if (qv && k != act) { qv = 2; return; }
  title(k);
  at(1, x); oc(B_V); ik(3); op(p->sort == 0 ? "'Name" : p->sort == 1 ? "'Name.ext" : " Name", 13); ik(1); oc(B_V); ik(3); op(p->sort == 2 ? " 'Size" : "  Size", 9); ik(1); oc(B_V); ik(3); op(p->sort == 3 ? "  'Date" : "   Date", 14); ik(1); oc(B_V);
  at(19, x); oc(B_L); rep(B_H, 38); oc(B_R);
  at(20, x); oc(B_V); at(20, x + 39); oc(B_V);
  at(21, x); oc(B_BL); rep(B_H, 38); oc(B_BR); of();
  if (p->more) { at(19, x + 10); ik(3); os(" more files... "); }
}
static void list(u8 k) { u8 r; if (k == act) late = 0; for (r = 0; r < ROWS; r++) row(k, r); mini(k); }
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
static void save(void) { of(); pic = sg[2] && !scr_sav(sg[2], 0); }
static u8 restore(void) { u8 r = pic; of(); li = 0; pic = 0; if (r) scr_sav(sg[2], 1); return r; }
static void box(cc *title, cc *a, u8 h) {
  u8 i, n = strlen(title), m = strlen(a);
  if (!pic) save();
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
static void undlg(void) { u8 r; if (restore()) return; for (r = 5; r < 14; r++) { row(0, r); row(1, r); } }
u8 BANKED(mc_ask)(cc *title, cc *a) {       /* yes / no; "Delete": 2 = to the trash */
  i16 c;
  u8 d = *title == 'D';
  box(title, a, 3); at(11, d ? 20 : 28); if (d) os("( T ) Trash    "); os(d ? "( D ) Delete" : "( Y ) Yes"); os("     ( N ) No"); of();
  for (;;) { c = lo((u8)key()); if (d ? c == 'd' : c == 'y' || c == 'i' || c == 13) { undlg(); return 1; } if (d && (c == 't' || c == 13)) { undlg(); return 2; } if (c == 'n' || c == 27 || c == 0xFA) { undlg(); return 0; } }
}
static void say(cc *title, cc *a) { box(title, a, 3); at(11, 31); os("(press a key)"); key(); undlg(); }
#ifndef HOST
#define input b_mc_input
#define ask b_mc_ask
#endif
u8 input(cc *title, cc *a, char *b, u8 max) {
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

static void rdo(void) { say("ZIP", "This does not work inside of a ZIP or image"); }

/* ---- the work ----------------------------------------------------- */
static Str *e0, *em;
static void eon(void) { e0 = fd[2]; em = str_mem(); fd[2] = em; }       /* messages are collected */
static void eoff(cc *title) {
  char *l; fd[2] = e0; str_rewind(em); l = sgets_(em); str_close(em);
  if (l) { say(title, l + 6); xf(l); }
}
static void group(u8 t); static void unz(char *to); static void dsk_(u8 what); static void runq(char *t);
static void each(u8 what) {             /* 0 copy, 1 move, 2 delete: the tagged files or the current one */
  Pane *p = pn + act, *q = pn + (act ^ 1); char *b = xm(130), *a, *t; Ent *e = xm(sizeof(Ent)); u16 i, cnt = p->tags, one = p->cur; u8 isd = 0, all_yes = 0; char nm[13]; char num[12];
  static cc *const ttl[] = { "Copy", "Rename / Move", "Delete" };
  get(p, one, &f1); strcpy(nm, f1.e.name);
  if (!cnt && nm[0] == '.') { xf(b); xf(e); return; }
  if ((p->zl && what) || (q->zl && what != 2)) { xf(b); xf(e); dsk_(what); return; }
  if (cnt) { ltoa10(cnt, num); strcpy(b, num); strcat(b, " files"); } else { strcpy(b, "\""); strcat(b, nm); strcat(b, "\""); }
  if (what == 2) { strcat(b, " will be deleted"); if (!(isd = ask(ttl[2], b))) { xf(b); xf(e); return; } }
  else {
    t = sdup(b); strcpy(b, cnt || what == 0 || !eq(p->path, q->path) ? q->path : nm);
    if (b[strlen(b) - 1] != '/' && b[1] == ':') strcat(b, "/");
    { char *u = xm(40); strcpy(u, t); strcat(u, "  to:"); i = input(ttl[what], u, b, 120); xf(u); } xf(t);
    if (!i || !*b) { xf(b); xf(e); return; }
    if (p->zl) { xf(e); unz(b); xf(b); return; }
    if (what && (strchr(b, '*') || strchr(b, '#'))) {
      xf(e); if (strchr(b, '/')) say(ttl[1], "With * or # only a name, no directory"); else { mc_ren(b); runq(mcmd); }
      xf(b); return;
    }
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
    if (what == 0) copy_tree(t, a); else if (what == 1) move_file(t, a); else if (isd > 1) trash_put(t); else rm_tree(t);
    xf(t); xf(a);
    if (intr) { intr = 0; break; }
  }
  i = !what && isd && eq(b, q->path) && !eq(p->path, q->path) && p->seg;
  xf(b); xf(e);
  eoff(ttl[what]);
  if (i) { char t2[13]; if (p->tags) group(3); t2[0] = 0; if (q->n) { get(q, q->cur, &f1); strcpy(t2, f1.e.name); } godir(q); mc_load(q, t2); godir(p); cmdline(); if (!qv) { frame(act ^ 1); list(act ^ 1); } }
  else { reload(); all_(); }
}
static u8 keep;                         /* the lists stay in the memory, even with a small machine */
static void leave(void) {
  u8 i;
  if (!pic) save(); if (late) pic = 0;
  dwr = 0;
  if (!keep) for (i = 0; i < 2; i++) { if (pn[i].n) { get(pn + i, pn[i].cur, &f1); strcpy(pn[i].at, f1.e.name); } mc_park(pn + i); }
  scr(0);
}
static void back(u8 wait) {             /* after a command: the panels again; the lists are only read when something may have changed */
  u8 i, a = 0;
  if (wait) { con_flush(); if (con_x) nl(); outs("\033[36m(press a key)\033[0m"); con_flush(); key(); }
  godir(pn + act);
  intr = 0; con_x = 0; scr(1);
  if (!keep) for (i = 0; i < 2; i++) if (mc_back(pn + i, dwr)) a |= 1 << i;
  keep = 0;
  if (a) pic = 0;
  if (a == 3) reload();
  else if (a) { Pane *p = pn + (a >> 1); char t[13]; strcpy(t, p->at); godir(p); mc_load(p, t); godir(pn + act); }
  if (restore()) { cmdline(); keys(); } else all_();
}
static u8 kind(cc *nm) { Str *s = str_open(nm, 0); u8 r; if (!s) return 0; r = mc_kinds(s); str_close(s); return r; }
/* files of a ZIP: the selected ones to a directory (to), or the one under the cursor to the viewer (to = 0) */
static void unz(char *to) {
  Pane *p = pn + act; Vec v; u16 i, k; char *z = sdup(p->path), *in; Str *m = 0; i16 st;
  vec_init(&v); z[p->zl] = 0; in = sdup(p->path[p->zl] ? p->path + p->zl + 1 : "");
  for (i = 0; i < p->n; i++) { get(p, i, &f1); if (to && p->tags ? f1.tag : i == p->cur) vec_add(&v, sdup(f1.e.name)); }
  k = to ? strlen(to) : 0; if (k > 1 && to[k - 1] == '/' && to[k - 2] != ':') to[k - 1] = 0;
  leave();
  outs("\033[36mUnpacking...\033[0m\n"); con_flush();
  if (!to) m = str_mem();
  st = zip_get(z, in, &v, to, m);
  if (m) { str_rewind(m); if (!st) { u32 n; m = bas_str(m); n = m->wp; viewer(m, n, v.v[0], mc_kinds(m) != 0); } str_close(m); }
  xf(z); xf(in); vec_free(&v);
  back(st != 0);
}
static u8 dive(cc *nm) {                /* the ZIP nm, or its directory nm, becomes the directory of the panel */
  Pane *p = pn + act; char *o = sdup(p->path); u8 z = p->zl, k = strlen(o);
  if (k + strlen(nm) + 2 > sizeof(p->path)) { xf(o); return 1; }
  if (p->path[k - 1] != '/') strcat(p->path, "/");
  strcat(p->path, nm); if (!z) p->zl = strlen(p->path);
  p->cur = p->top = 0;
  k = mc_load(p, 0);
  if (k) { p->zl = z; strcpy(p->path, o); mc_load(p, 0); }
  xf(o); frame(act); list(act); cmdline();
  return k;
}
/* runs t; what it says is only shown until a key when it failed */
static void runq(char *t) { leave(); run_string(t); xf(t); if (flow) flow = 0; cwdp(); back(status != 0); }
static u8 opens(cc *nm, u8 f3) {        /* 1: it had a command of its own (mc.ext, or a picture, music ...) */
  char *t = mc_tar(nm, f3);
  if (!t) return 0;
  runq(t); return 1;
}
static void view(cc *nm_) {
  char *nm; u8 r;
  nm = sdup(nm_); r = kind(nm); r = r && r != 3;
  leave();
  r = viewf(nm, r); if (r) errfs("mc", nm);
  xf(nm); back(r);
}
static u8 in_(cc *e) { return eq(e, ".zip") || eq(e, ".img") || eq(e, ".dsk") || eq(e, ".ima"); }
static void enter(void) {               /* ENTER on a file or a directory */
  Pane *p = pn + act; char nm[13], old[13]; u8 k; char *t; u16 i;
  if (!p->n) return;
  get(p, p->cur, &f1); strcpy(nm, f1.e.name);
  if (p->zl) {
    if (!(f1.e.attr & A_DIR)) { unz(0); return; }
    if (nm[0] != '.') { dive(nm); return; }
    for (t = p->path + strlen(p->path); t[-1] != '/'; t--) ;
    strcpy(old, t); if (t - p->path > 3) t--;
    *t = 0; if (t - p->path < p->zl) p->zl = 0;
    p->cur = p->top = 0; mc_load(p, old); frame(act); list(act); cmdline();
    return;
  }
  if (f1.e.attr & A_DIR) {
    old[0] = 0;
    if (nm[0] == '.') { t = p->path + strlen(p->path); while (t > p->path && t[-1] != '/') t--; strcpy(old, t); }
    t = sdup(nm); i = fs_chdir(t); xf(t);
    if (i) { t = xm(66); fs_errstr(fs_err, t); say("Error", t); xf(t); return; }
    fs_getcwd(p->path); p->cur = p->top = 0; mc_load(p, old);
    frame(act); list(act); cmdline();
    return;
  }
  if (opens(nm, 0)) return;
  if (in_(ext(nm))) { if (dive(nm)) say("ZIP, disk image", "This file cannot be opened"); return; }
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
  f1.tag = t; mc_put(p, p->ix[i], &f1);
  if (t) { p->tags++; p->tagsz += f1.e.size; } else { p->tags--; p->tagsz -= f1.e.size; }
}
static void group(u8 t) {               /* 3: none is selected any more */
  char *b = xm(40); u16 i; Pane *p = pn + act;
  strcpy(b, "*");
  if (t > 1 || input(t ? "Select" : "Unselect", "Pattern, e.g. *.txt", b, 30))
    for (i = 0; i < p->n; i++) { get(p, i, &f1); if (t == 3) tagit(i, 0); else if (!(f1.e.attr & A_DIR) && (t == 2 || match(b, f1.e.name))) tagit(i, t); }
  xf(b); list(act);
}
static void move(i16 d) {
  Pane *p = pn + act; i16 c = (i16)p->cur + d; u16 old = p->cur, ot = p->top;
  if (late) ot = 0xFFFF;
  if (c >= (i16)p->n) c = p->n - 1; if (c < 0) c = 0;
  p->cur = c;
  if (p->cur < p->top) p->top = p->cur;
  if (p->cur >= p->top + ROWS) p->top = p->cur - ROWS + 1;
  if (p->top == ot) { if (old != p->cur) { row(act, old - p->top); row(act, p->cur - p->top); mini(act); } return; }
  if (ot != 0xFFFF && (d == 1 || d == -1)) {              /* half a page at once: scrolling is slow here */
    if (d > 0) p->top = p->cur - ROWS / 2; else p->top = p->cur > ROWS / 2 ? p->cur - ROWS / 2 : 0;
    if (p->top + ROWS > p->n && p->n > ROWS) p->top = p->n - ROWS;
  }
  con_brk(); if (keysw) late = 1; else list(act);   /* (the key is held down: the list is drawn when we have caught up with it) */
}
static void other(void) { act ^= 1; godir(pn + act); if (qv) { all_(); return; } title(0); title(1); row(0, pn[0].cur - pn[0].top); row(1, pn[1].cur - pn[1].top); cmdline(); }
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
  Pane *p = pn + act; char b[3];
  b[0] = mc_drv(); b[1] = ':'; b[2] = 0; li = 0;
  if (b[0]) {
    if (fs_chdir(b)) { char *m = xm(66); fs_errstr(fs_err, m); say("Drive", m); xf(m); }
    else { p->zl = 0; fs_getcwd(p->path); p->cur = p->top = 0; mc_load(p, 0); }
  }
  all_();
}
static void wait_(cc *s) { at(22, 0); ik(3); op(s, 78); oc(25); of(); }
static void run_(char *t) { leave(); run_string(t); xf(t); if (flow) flow = 0; cwdp(); back(1); }
static void dsk_(u8 what) {              /* writes into a disk image or a ZIP */
  u8 r = mc_dsk(what);
  li = 0;
  if (r == 1) rdo(); else if (r) all_(); else runq(mcmd);
}
static void find_(u8 w) {               /* the file that was chosen gets under the cursor */
  Pane *p = pn + act; char *b = mc_find(w);
  li = 0;
  late = 1;                             /* (the picture is not clean) */
  if (mcmd) { run_(mcmd); return; }
  if (b) { p->zl = 0; godir(p); p->cur = p->top = 0; mc_load(p, b); xf(b); }
  godir(p); all_();
}
static void zip_(void) {                /* F2: the selected files into a ZIP on the other panel */
  char *b = mc_zipnm();
  if (input("Pack into a ZIP", "The name of the ZIP:", b, 120)) { mc_zipcmd(b); run_(mcmd); }
  xf(b);
}
static void comp(void) {
  u8 i, full; u16 n; char *t;
  if (pn[0].zl || pn[1].zl) { rdo(); return; }
  if (eq(pn[0].path, pn[1].path)) { say("Compare", "Both panels show the same directory"); return; }
  full = ask("Compare the directories", "Read the contents of the files too? (slow)");
  for (i = 0; i < 2; i++) if (pn[i].sort) { pn[i].sort = 0; godir(pn + i); mc_load(pn + i, 0); }
  godir(pn + act);
  wait_("Comparing... (STOP ends it)");
  n = mc_cmp(full); li = 0; all_();
  t = xm(60);
  if (n) { ltoa10(n, t); strcat(t, " different files are selected"); } else strcpy(t, "The files are the same");
  say("Compare", t); xf(t);
}
static void edit_(cc *nm) {             /* the built-in editor or $EDITOR */
  char *t = mc_edit(nm);
  leave(); run_string(t); xf(t); back(status > 1);
}
static void run_line(void) {
  char *t; cl[cn] = 0; t = utfout(cl); cn = 0; leave();
  outs("\033[32m"); outs(pn[act].path); outs("\033[0m$ "); outln(t);
  hist_add(t); run_string(t); xf(t);
  if (flow != FL_EXIT) { flow = 0; cwdp(); back(1); }
}
i16 BANKED(c_mc)(i16 n, char **v) {
  i16 c; Pane *p; u8 i, u = 0, esc = 0; u16 g; char *t;
  if (!tty(1) || !tty(0)) { errs("mc", 0, "needs the screen"); return 1; }
  if (ret_st && n == 1) return 0;       /* bash.rc after a return: the old mc comes later */
  if (mc_on) { errs("mc", 0, "already running"); return 1; }
  pn = xm(2 * sizeof(Pane)); memset(pn, 0, 2 * sizeof(Pane)); pic = late = 0; cl = xm(CLM + 2); cn = act = keep = 0; mc_on = 1;
  for (i = 0; i < 2; i++) { if (!sg[i] && (g = seg_mc()) != 0) sg[i] = (u8)g; pn[i].seg = sg[i]; fs_getcwd(pn[i].path); }
  if (sg[1] && !sg[2]) sg[2] = (u8)seg_mc();
  if (n == 9 && eq(v[1], "-R")) {
    for (i = 0; i < 2; i++) { pn[i].sort = v[3 + i][0] - '0'; if (strlen(v[7 + i]) < sizeof(pn[i].path)) strcpy(pn[i].path, v[7 + i]); }
    act = v[2][0] - '0';
    scr(1);
    for (i = 0; i < 2; i++) { godir(pn + i); mc_load(pn + i, v[5 + i]); }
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
    if (qv > 1) { of(); con_brk(); if (!keysw) { mc_qv(); li = 0; } }
    con_brk(); if (late && !keysw) list(act);
    c = key();
    if (late && c != 0xB0 && c != 0xB4 && c != 0xB8 && c != 0xB1 && c != 0xBC && c != 0xB5) list(act);
  again:
    p = pn + act;
    if (esc) {
      esc = 0;
      if (c >= '1' && c <= '9') c = 0xF0 + c - '0'; else if (c == '0') c = 0xFA; else { if (c == 27) { cn = 0; cmdline(); } continue; }
    }
    if (c > 0x80 && c < 0xA0 && (i = acckey((u8)c, u == (u8)c && cn ? (u8)cl[cn - 1] : 0)) != 0) { if (u == (u8)c && cn) cn--; if (cn < CLM) cl[cn++] = (char)i; u = (u8)c; cmdline(); continue; }
    u = 0;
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
    case 21: { char *b = xm(70); strcpy(b, pn[0].path); strcpy(pn[0].path, pn[1].path); strcpy(pn[1].path, b); xf(b); i = pn[0].sort; pn[0].sort = pn[1].sort; pn[1].sort = i; i = pn[0].zl; pn[0].zl = pn[1].zl; pn[1].zl = i; act ^= 1; reload(); all_(); } break;
    case 5: strcpy(pn[act ^ 1].path, p->path); pn[act ^ 1].zl = p->zl; reload(); all_(); break;
    case 0xF1: help(); break;
    case 0xF2: save(); c = mc_menu(); li = 0;
        if (c == K_RUN) run_(mcmd);
        else { if (!restore()) all_(); if (c) goto again; } break;
    case K_QV: qv = !qv; if (qv) qv = 2; else { frame(act ^ 1); list(act ^ 1); } break;
    case K_FIND: case K_LOC: case K_TREE: mckey = 0; find_(c == K_LOC ? 1 : c == K_TREE ? 2 : 0); c = mckey; if (c) goto again; break;
    case K_CMP: comp(); break;
    case K_DIFF: if (mc_diff()) say("Compare", "No two files to compare"); else runq(mcmd); break;
    case K_ZIP: if (p->zl) rdo(); else if (p->n) zip_(); break;
    case K_DRV: drive(); break;
    case K_QS: if (p->n && (c = quick()) != 0) goto again; break;
    case 0xF3: case 0xF4: if (p->n) { char nm[13]; get(p, p->cur, &f1); if (f1.e.attr & A_DIR) { enter(); break; } strcpy(nm, f1.e.name);
        if (p->zl) { if (c == 0xF3) unz(0); else rdo(); } else if (c == 0xF3) { if (!opens(nm, 1)) view(nm); } else edit_(nm); } break;
    case 0xF5: if (p->n) each(0); break;
    case 0xF6: if (p->n) each(1); break;
    case 0xF7: if (p->zl) dsk_(3); else { char *b = xm(80); b[0] = 0; if (input("Create a new directory", "Name:", b, 70) && *b) { if (fs_mkdir(b)) { char *m = xm(66); fs_errstr(fs_err, m); say("Mkdir", m); xf(m); } else { reload(); mc_load(p, b); all_(); } } xf(b); } break;
    case 0xF8: case 0xA0: if (p->n) each(2); break;
    case 0xF9: p->sort = (p->sort + 1) & 3; mc_load(p, 0); frame(act); list(act); break;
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
