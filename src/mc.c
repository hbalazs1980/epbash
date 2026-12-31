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
#define cl mccl
#define cn mccn
static u8 sg[4];                        /* the RAM segments of the lists and of the picture (big machines), and of the screen as the commands left it (C-o) */
static u8 pic;                          /* sg[2] has the picture as it is without the box */
static u8 late;                         /* the list of the active panel is to be drawn when no more keys come */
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
  mcpzi = 0;
  if (p->zl) {                          /* the directory of the ZIP */
    char *t = sdup(p->path); u8 i = p->zl; while (t[i - 1] != '/') i--;
    t[i > 3 ? i - 1 : i] = 0; i = fs_chdir(t); xf(t);
    if (!i) return 0;
    p->zl = 0; strcpy(p->path, dot);
  }
  if (fs_chdir(p->path)) { fs_chdir(dot); fs_getcwd(p->path); return 1; } fs_getcwd(p->path); return 0; }
static void cwdp(void) {                /* a command may have changed the directory */
  Pane *p = pn + act; char *t; if (p->zl || mcpzi) return;
  if (p->pz) { t = xm(80); fs_getcwd(t); if (strcmp(t, p->path)) p->pz = 0; xf(t); }
  if (!p->pz) fs_getcwd(p->path);
}
static void reload(void) {              /* both, the active one last: its directory stays the current one */
  Pane *q = pn + (act ^ 1), *p = pn + act; char t1[13], t2[13];
  strcpy(t1, p->at); strcpy(t2, q->at); p->at[0] = q->at[0] = 0;
  if (q->n) { get(q, q->cur, &f1); strcpy(t2, f1.e.name); }
  if (p->n) { get(p, p->cur, &f1); strcpy(t1, f1.e.name); }
  godir(q); mc_load(q, *t2 ? t2 : 0); godir(p);
  mcsame = p->seg && q->seg && !p->zl && !q->zl && !p->pz && !q->pz && p->sort == q->sort && eq(p->path, q->path);
  mc_load(p, *t1 ? t1 : 0); mcsame = 0;
}

/* ---- the picture -------------------------------------------------- */
static u8 isx(cc *n) { n = ext(n); return eq(n, ".com") || eq(n, ".sh") || eq(n, ".bas"); }
static u16 today; static char nt[12];
static void n2(u8 v) { char t = '0'; while (v > 9) { v -= 10; t++; } oc(t); oc('0' + v); }
static void sizes(u32 v, char *t) { if (v > 9999999) { ltoa10(v >> 10, t); strcat(t, "K"); } else ltoa10(v, t); }
static void info(Fe *e) {               /* " size " */
  char t[12];
  if (e->e.attr & A_DIR && !e->e.size) strcpy(t, e->e.name[0] == '.' ? "UP--DIR" : "SUB-DIR"); else sizes(e->e.size, t);
  op(t, -8); oc(' ');
}
static void date(Fe *e) {               /* as in Linux: Dec 25 17:01, or the year when it is not this one */
  static const char mo[] = "???JanFebMarAprMayJunJulAugSepOctNovDec"; u16 d = e->e.date, t = e->e.time; u8 m = (d >> 5 & 15) * 3, y = (d >> 9) + 80;
  if (!d) { rep(' ', 12); return; }
  if (m > 36) m = 0; oc(mo[m]); oc(mo[m + 1]); oc(mo[m + 2]); oc(' '); m = d & 31; if (m < 10) { oc(' '); oc('0' + m); } else n2(m); oc(' ');
  if ((d ^ today) & 0xFE00) { oc(' '); n2(y > 99 ? 20 : 19); n2(y > 99 ? y - 100 : y); } else { n2(t >> 11); oc(':'); n2(t >> 5 & 63); }
}
static u8 vl;                           /* 1: the lines between the columns get the colour of the file, mc_vl makes them right (four pieces of text less in every line) */
static void row(u8 k, u8 r) {           /* a line of the list */
  Pane *p = pn + k; u16 i = p->top + r; u8 c, sep = 1; char nm[14];
  if (qv) { if (k != act) return; qv = 2; }
  at(mcmb + 2 + r, k ? 40 : 0);
  if (i >= p->n) { ik(1); oc(B_V); rep(' ', 15); oc(B_V); rep(' ', 9); oc(B_V); rep(' ', 12); oc(B_V); of(); return; }
  get(p, i, &f1);
  { u8 x = isx(f1.e.name) && !(f1.e.attr & A_DIR); c = mc_fcol(k, r, &f1); nm[13] = x; }
  if (i == p->cur && k == act) c = 5; else if (vl) sep = c;
  ik(sep); oc(B_V); ik(c);
  oc(f1.tag ? '+' : f1.e.attr & A_DIR ? '/' : nm[13] ? '*' : ' ');
  strcpy(nm, f1.e.name); op(nm, 14);
  ik(c == 5 ? 5 : sep); oc(B_V); ik(c);
  info(&f1); ik(c == 5 ? 5 : sep); oc(B_V); ik(c); date(&f1);
  ik(sep); oc(B_V); of();
}
static void mini(u8 k) {                /* the lines below the list: what is selected, the current file */
  Pane *p = pn + k; char t[12]; u8 n;
  if (qv && k != act) return;
  at(19, k ? 40 : 0); ik(1); oc(B_L);
  if (p->tags) { sizes(p->tagsz, t); n = strlen(t); ltoa10(p->tags, nt); n += strlen(nt) + 13; rep(B_H, (38 - n) >> 1); ik(3); oc(' '); os(t); os(" B in "); os(nt); os(p->tags > 1 ? " files" : " file "); ik(1); rep(B_H, 38 - n - ((38 - n) >> 1)); }
  else if (p->more) { rep(B_H, 10); ik(3); os(" more files... "); ik(1); rep(B_H, 13); }
  else rep(B_H, 38);
  oc(B_R); at(20, k ? 41 : 1);
  if (p->pz && p->cur < p->n && p->ix[p->cur]) { char *s, *q; get(p, p->cur, &f1); s = q = mc_pnm(p, p->cur, f1.e.name); if (strlen(s) > 37) q += strlen(s) - 37; oc(' '); op(q, 37); xf(s); }
  else if (p->n) { get(p, p->cur, &f1); oc(' '); op(f1.e.name, 13); info(&f1); oc(' '); date(&f1); oc(' '); oc(f1.e.attr & A_RO ? 'R' : ' '); }
  else rep(' ', 38);
  of();
}
static void title(u8 k) {               /* the path is on the left, as in Linux */
  Pane *p = pn + k; u8 x = k ? 40 : 0, n = strlen(p->path); cc *s = p->path;
  if (qv && k != act) return;
  if (n > 30) { s += n - 30; n = 30; }
  at(mcmb, x); ik(1); oc(B_TL); oc('<'); oc(B_H); if (p->pz) { n += 6; if (n > 32) { s += n - 32; n = 32; } } ik(k == act ? 5 : 1); oc(' '); if (p->pz) os("List: "); os(s); oc(' '); ik(1); rep(B_H, 33 - n); oc('>'); oc(B_TR); of();
}
static void frame(u8 k) {
  Pane *p = pn + k; u8 x = k ? 40 : 0, o = p->sort & 7;
  if (qv && k != act) { qv = 2; return; }
  title(k);
  at(mcmb + 1, x); oc(B_V); ik(3); oc(p->sort & 8 ? '\'' : '.'); oc("nesmu"[o]); if (p->flt[0]) { oc(' '); op(p->flt, 12); } else op("    Name", 13); ik(1); oc(B_V); ik(3); op("  Size", 9); ik(1); oc(B_V); ik(3); op("Modify time", 12); ik(1); oc(B_V);
  at(20, x); oc(B_V); at(20, x + 39); oc(B_V);
  at(21, x); oc(B_BL); rep(B_H, 38); oc(B_BR); of();
}
static void list(u8 k) { u8 r; if (k == act) late = 0; vl = mccol && !qv; for (r = 0; r < ROWS; r++) row(k, r); if (vl) mc_vl(k); vl = 0; mini(k); }
static void cmdline(void) {             /* the inverse character is the cursor */
  u8 w = strlen(pn[act].path), s, k = mccp;
  con_brk(); if (keysw) return;
  if (w > 40) w = 40;
  at(22, 0); ik(7); op(pn[act].path, w); ik(1); os("$ "); w = 76 - w;
  s = k > w ? k - w : 0; cl[cn] = 0;
  { u8 n = cn - s; char *t = cl + s; k -= s; if (n > w) n = w; for (s = 0; s < n; s++) { ik(s == k ? 5 : 1); oc(t[s]); } if (k >= n) { ik(5); oc(' '); } } ik(1); oc(25); of();
}
static void keys(void) {
  static cc *const k[] = { "Help", "Menu", "View", "Edit", "Copy", "RenMov", "Mkdir", "Delete" }; u8 i;
  at(23, 0);
  for (i = 0; i < 8; i++) { ik(1); if (i) oc(' '); oc('1' + i); ik(5); op(k[i], strlen(k[i]) < 6 ? 5 : 6); }
  ik(1); os(" S-F1"); ik(5); os("Menu "); ik(1); os(" S-F2"); ik(5); os("Quit "); ik(1); oc(25);        /* (the Enterprise has eight function keys) */
  of();
}
static void all_(void) { if (mcmb) { of(); mc_bar(255); li = 0; } frame(0); frame(1); list(0); list(1); cmdline(); keys(); }

/* ---- the picture before a dialog (mcw.c), and back ----------------- */
void BANKED(mc_save)(void) { of(); if (!pic) pic = sg[2] && !scr_sav(sg[2], 0); }
#define save b_mc_save
static u8 restore(void) { u8 r = pic; of(); li = 0; pic = 0; if (r) scr_sav(sg[2], 1); mc_lpal(); return r; }
void BANKED(mc_rest)(u8 keep) { if (!restore()) all_(); else pic = keep; }
void BANKED(mc_undlg)(void) { u8 r; if (restore()) return; for (r = 4; r < 15; r++) { row(0, r); row(1, r); } }
static u8 two(cc *t, cc *a, char *b, u8 max) {  /* asks for a text, or (b = 0) yes or no */
  char *x = sdup(t), *y = sdup(a); u8 r = b ? mc_input(x, y, b, max) : mc_ask(x, y); xf(x); xf(y); return r;
}
static void rdo(void) { mc_say(0, 3); }

/* ---- the work ----------------------------------------------------- */
static void group(u8 t);
static void copied(void) {              /* only the other list has changed */
  Pane *p = pn + act, *q = pn + (act ^ 1); char t[13];
  if (p->tags) group(3); t[0] = 0; if (q->n) { get(q, q->cur, &f1); strcpy(t, f1.e.name); }
  godir(q); mc_load(q, t); godir(p); cmdline(); if (!qv) { frame(act ^ 1); list(act ^ 1); }
}
extern u8 con_y; static u8 sg3;                          /* not 0: sg[3] has a picture, of the upper lines or (23, 24) of the lower ones; the line of the cursor, from 1 */
static u8 eachk; static u8 keep;                         /* the lists stay in the memory, even with a small machine */
static void leave(void) {
  u8 i;
  if (!pic) save(); if (late) pic = 0;
  dwr = 0;
  if (!keep) for (i = 0; i < 2; i++) { if (pn[i].n) { get(pn + i, pn[i].cur, &f1); strcpy(pn[i].at, f1.e.name); } mc_park(pn + i); }
  scr(0);
}
static void back(u8 wait) {             /* after a command: the panels again; the lists are only read when something may have changed */
  u8 i, a = 0;
  if (wait && !(mcop & 4)) { con_flush(); if (con_x) nl(); outs("\033[36m(press a key)\033[0m"); con_flush(); key(); outs("\r             \r"); }
  godir(pn + act);
  intr = 0; con_flush(); if (con_x) nl(); con_flush(); con_x = 0; if (sg[3]) sg3 = scr_sav(sg[3], con_y < 22 ? 0 : 2) ? 0 : con_y + 1; scr(1);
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
  if (m) { str_rewind(m); if (!st) { u32 n; m = bas_str(m); n = m->wp; viewer(m, n, v.v[0], mc_kinds(m) != 0 | 64); } str_close(m); }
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
static void runq(char *t) { leave(); run_safe(t, 0); xf(t); if (flow) flow = 0; cwdp(); back(status != 0); }
static u8 opens(cc *nm, u8 f3) {        /* 1: it had a command of its own (mc.ext, or a picture, music ...) */
  char *t = mc_tar(nm, f3);
  if (!t) return 0;
  runq(t); return 1;
}
static void view(cc *nm_) {
  char *nm; u8 r;
  { char *t = mc_view(nm_); if (t) { leave(); run_safe(t, 0); xf(t); back(status > 1); return; } }
  nm = sdup(nm_); r = kind(nm); r = r && r != 3;
  leave();
  r = viewf(nm, r | 64); if (r) errfs("mc", nm);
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
  if (p->pz && nm[0] == '.') { p->pz = 0; godir(p); p->cur = p->top = 0; mc_load(p, 0); frame(act); list(act); cmdline(); return; }
  mc_pzin(p, p->cur);
  if (f1.e.attr & A_DIR) {
    old[0] = 0;
    if (nm[0] == '.') { t = p->path + strlen(p->path); while (t > p->path && t[-1] != '/') t--; strcpy(old, t); }
    t = sdup(nm); i = fs_chdir(t); xf(t);
    if (i) { t = xm(66); fs_errstr(fs_err, t); mc_say(t, 0); xf(t); godir(p); return; }
    p->pz = mcpzi = 0;
    fs_getcwd(p->path); p->cur = p->top = 0; mc_load(p, old);
    frame(act); list(act); cmdline();
    return;
  }
  if (opens(nm, 0)) return;
  if (in_(ext(nm))) { if (p->pz) { fs_getcwd(p->path); p->pz = mcpzi = 0; } if (dive(nm)) mc_say(0, 1); return; }
  k = kind(nm);
  if (k == 1 || k == 3 || eq(ext(nm), ".bas")) {      /* a program: it takes the place of the shell */
    leave(); hist_save(); t = sdup(nm); run_file(t, 0, 0, 1); xf(t); back(1);
  } else if (eq(ext(nm), ".sh")) {
    leave(); t = sdup(nm); run_safe(t, 1); xf(t); if (flow) flow = 0; back(1);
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
static void group(u8 t) {               /* 0 unselect, 1 select, 2 turn over, 3: none is selected any more */
  char *b = xm(40); u16 i; Pane *p = pn + act; u8 k = 1;
  strcpy(b, "*");
  if (t < 2) k = two(t ? "Select" : "Unselect", "Pattern, e.g. *.txt", b, 30);
  if (k) for (i = 0; i < p->n; i++) { get(p, i, &f1); if (t == 3) tagit(i, 0); else if ((!t || !(f1.e.attr & A_DIR)) && (t == 2 || match(b, f1.e.name))) tagit(i, t); }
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
static void cd(char *d) {               /* the active panel goes there; d is freed */
  Pane *p = pn + act; char *m;
  if (fs_chdir(d)) { m = xm(66); fs_errstr(fs_err, m); mc_say(m, 0); xf(m); }
  else { p->zl = p->pz = mcpzi = 0; fs_getcwd(p->path); p->cur = p->top = 0; mc_load(p, 0); }
  xf(d); all_();
}
static void drive(void) {
  char *b = xm(3); save(); b[0] = mc_drv(); b[1] = ':'; b[2] = 0; li = 0;
  if (b[0]) { pic = 0; cd(b); } else { xf(b); b_mc_rest(0); cmdline(); }
}
static void wait_(cc *s) { at(22, 0); ik(3); op(s, 78); oc(25); of(); }
static void run_(char *t) { leave(); run_safe(t, 0); xf(t); if (flow) flow = 0; cwdp(); back(1); }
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
  if (two("Pack into a ZIP", "The name of the ZIP:", b, 120)) { mc_zipcmd(b); run_(mcmd); }
  xf(b);
}
static void comp(void) {
  u8 i, full; u16 n; char *t;
  if (pn[0].zl || pn[1].zl || pn[0].pz || pn[1].pz) { rdo(); return; }
  if (eq(pn[0].path, pn[1].path)) { mc_say(0, 11); return; }
  full = two("Compare directories", "Read the contents of the files too? (slow)", 0, 0);
  for (i = 0; i < 2; i++) if (pn[i].sort) { pn[i].sort = 0; godir(pn + i); mc_load(pn + i, 0); }
  godir(pn + act);
  wait_("Comparing... (STOP ends it)");
  n = mc_cmp(full); li = 0; all_();
  t = xm(60);
  if (n) { ltoa10(n, t); strcat(t, " different files are selected"); }
  mc_say(n ? t : 0, n ? 11 : 13); xf(t);
}
static void edit_(cc *nm) {             /* the built-in editor or $EDITOR */
  char *t = mc_edit(nm);
  leave(); run_safe(t, 0); xf(t); back(status > 1);
  { cc *n = basen(nm); if (!memcmp(n, "mc.co", 5) || !memcmp(n, "MC.CO", 5)) { mc_cols(); all_(); } }
}
static void screen(void) {              /* C-o: the screen of the commands with a prompt, until C-o, C-d or exit; mc_on = 2: a program comes back to here */
  char *l, *r;
  leave(); mc_on = 2;
  if (sg3) { scr_sav(sg[3], sg3 < 23 ? 1 : 3); outs("\033["); outn(sg3); outs(";1H"); } else outs("\033[36m(C-o: back to the panels)\033[0m\n");
  for (;;) {
    con_flush(); if (con_x) nl();
    l = prompt_text(vgets("PS1")); r = readline_(l, 5); xf(l);
    if (!r) break;
    if (*r) { hist_add(r); run_safe(r, 0); }
    xf(r); if (flow) { u8 f = flow; flow = 0; if (f == FL_EXIT) break; }
  }
  mc_on = 1; cwdp(); back(0);
}
static void act_(u8 a) {                /* what mc_each and mc_do want */
  Pane *p = pn + act, *q = pn + (act ^ 1); char *t = mcmd;
  li = 0;
  switch (a) {
  case A_DRAW: all_(); break;
  case A_LOAD: reload(); all_(); break;
  case A_LOADP: { char b[13]; b[0] = 0; if (p->n) { get(p, p->cur, &f1); strcpy(b, f1.e.name); } mc_load(p, b); frame(act); list(act); cmdline(); break; }
  case A_OTHER: godir(q); mc_load(q, 0); godir(p); if (!qv) { frame(act ^ 1); list(act ^ 1); } cmdline(); break;
  case A_RUN: run_(t); break;
  case A_RUNQ: runq(t); break;
  case A_CD: cd(t); break;
  case A_LINE: cmdline(); break;
  case A_MOVE: move((i16)(mcmv - p->cur)); break;
  case A_LIST: list(act); cmdline(); break;
  case A_EDIT: edit_(t); xf(t); break;
  case A_DSK: dsk_(eachk); break;
  case A_UNZ: unz(t); xf(t); break;
  case A_COPIED: copied(); break;
  }
}
static void each(u8 what) { eachk = what & 7; act_(mc_each(what)); li = 0; }
static void run_line(void) {
  char *t; cl[cn] = 0; t = utfout(cl); cn = mccp = 0; leave();
  outs("\033[32m"); outs(pn[act].path); outs("\033[0m$ "); outln(t);
  hist_add(t); run_safe(t, 0); xf(t);
  if (flow != FL_EXIT) { flow = 0; cwdp(); back(1); }
}
i16 BANKED(c_mc)(i16 n, char **v) {
  i16 c; Pane *p; u8 i, esc = 0; u16 g; char *t;
  if (!tty(1) || !tty(0)) { errs("mc", 0, "needs the screen"); return 1; }
  if (ret_st && n == 1) return 0;       /* bash.rc after a return: the old mc comes later */
  if (mc_on) { errs("mc", 0, "already running"); return 1; }
  pn = xm(2 * sizeof(Pane)); memset(pn, 0, 2 * sizeof(Pane)); pic = late = sg3 = qvi = 0; cl = xm(CLM + 2); cn = mccp = act = keep = 0; mc_on = 1;
  if (!mcpal) mc_pal(); mc_cols(); mcmb = !(mcop & 1); mcro = 17 - mcmb;
  for (i = 0; i < 2; i++) { if (!sg[i] && (g = seg_mc()) != 0) sg[i] = (u8)g; pn[i].seg = sg[i]; fs_getcwd(pn[i].path); }
  for (i = 2; i < 4; i++) if (sg[i - 1] && !sg[i]) sg[i] = (u8)(i == 2 ? seg_mc() : seg_get());
  hal_time((u8 *)nt); today = (u16)(u8)nt[5] << 9;
  if (n == 9 && eq(v[1], "-R")) {
    for (i = 0; i < 2; i++) { pn[i].sort = v[3 + i][0] & 15; if (strlen(v[7 + i]) < sizeof(pn[i].path)) strcpy(pn[i].path, v[7 + i]); }
    act = v[2][0] & 1; esc = v[2][0] & 2;
    scr(1);
    for (i = 0; i < 2; i++) { godir(pn + i); mc_load(pn + i, v[5 + i]); }
    godir(pn + act); all_(); if (esc) { esc = 0; screen(); } goto on;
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
    p = pn + act; pic = 0;
    if (qv > 1) { of(); con_brk(); if (!keysw) { mc_pzin(p, p->cur); mc_qv(); li = 0; if (mcpzi) godir(p); } }
    con_brk(); if (late && !keysw) list(act);
    c = key();
    if (late && c != 0xB0 && c != 0xB4 && c != 0xB8 && c != 0xB1 && c != 0xBC && c != 0xB5) list(act);
    if (esc == 1 && (u16)(hal_ticks() - g) > 3) esc = 0;       /* an ESC of long ago */
    if (!esc && mccp == cn && cn < CLM && c >= 32 && c < 127 && (cn || !strchr("+-*\\ ", c))) { cl[cn] = (char)c; mccp = ++cn; cmdline(); continue; }       /* (128 KB: mc_led would come from the disk for every letter, and quick typing would lose some) */
    if (esc) { c = mc_pfx(c, esc); esc = 0; if (!c) continue; }
    else if (mc_led(c)) { cmdline(); continue; }
  again:
    p = pn + act;
    switch (c) {
    case 27: esc = 1; g = hal_ticks(); break;
    case 24: esc = 2; break;
    case 0xB0: case 16: move(-1); break;
    case 0xB4: case 14: move(1); break;
    case 0xB8: case MK_PGUP: move(-(i16)(ROWS - 1)); break;
    case 0xBC: case 22: move(ROWS - 1); break;
    case 0xB1: case 0xB5: if (p->n) { tagit(p->cur, 2); row(act, p->cur - p->top); if (c == 0xB5 ? p->cur + 1 < p->n : p->cur) move(c == 0xB5 ? 1 : -1); mini(act); } break;     /* SHIFT and an arrow: selects */
    case 0xB2: move(-16000); break;
    case 0xB6: move(16000); break;
    case 9: other(); break;
    case 13: if (mc_alt()) { act_(mc_do(MK_NAME)); break; } if (cn) { run_line(); if (flow == FL_EXIT) { flow = 0; goto out; } }      /* exit: back to the shell, not to the BASIC */ else enter(); break;
    case ' ': case 0xA8: case 20: if (p->n) { tagit(p->cur, 2); if (p->cur + 1 < p->n) move(1); else { row(act, p->cur - p->top); mini(act); } mini(act); } break;
    case '+': group(1); break;
    case '-': case '\\': group(0); break;
    case '*': group(2); break;
    case 18: reload(); all_(); break;
    case 21: { char *b = xm(70); strcpy(b, pn[0].path); strcpy(pn[0].path, pn[1].path); strcpy(pn[1].path, b); strcpy(b, pn[0].flt); strcpy(pn[0].flt, pn[1].flt); strcpy(pn[1].flt, b); xf(b); i = pn[0].sort; pn[0].sort = pn[1].sort; pn[1].sort = i; i = pn[0].zl; pn[0].zl = pn[1].zl; pn[1].zl = i; i = pn[0].pz; pn[0].pz = pn[1].pz; pn[1].pz = i; i = pn[0].seg; pn[0].seg = pn[1].seg; pn[1].seg = i; act ^= 1; reload(); all_(); } break;
    case 5: case MK_SAME: strcpy(pn[act ^ 1].path, p->path); pn[act ^ 1].zl = p->zl; pn[act ^ 1].pz = 0; reload(); all_(); break;
    case 0xF1: help(); break;
    case 0xF2: save(); c = mc_menu(); li = 0;
        if (c == K_RUN) run_(mcmd);
        else { if (!restore()) all_(); if (c) goto again; } break;
    case MK_OUT: case 15: screen(); break;
    case 28: c = MK_HOT; goto dflt;
    case MK_FILEL: if (!qv) break; qv = 1; goto qoff;
    case MK_INFO: if (qv && !qvi) qv = 0; qvi = 1; goto qoff;
    case K_QV: if (qv && qvi) qv = 0; qvi = 0; qoff: qv = !qv; if (qv) qv = 2; else { frame(act ^ 1); list(act ^ 1); } list(act); break;
    case K_FIND: case K_LOC: case K_TREE: mckey = 0; find_(c == K_LOC ? 1 : c == K_TREE ? 2 : 0); c = mckey; if (c) goto again; break;
    case K_CMP: comp(); break;
    case MK_DIFF: if (mc_diff()) mc_say(0, 5); else runq(mcmd); break;
    case K_ZIP: if (p->zl) rdo(); else if (p->n) zip_(); break;
    case K_DRV: drive(); break;
    case K_QS: if (p->n && (c = quick()) != 0) goto again; break;
    case 0xF3: case 0xF4: if (p->n) { char nm[13]; get(p, p->cur, &f1); if (f1.e.attr & A_DIR) { enter(); break; } strcpy(nm, f1.e.name); mc_pzin(p, p->cur);
        if (p->zl) { if (c == 0xF3) unz(0); else rdo(); } else if (c == 0xF3) { if (!opens(nm, 1)) view(nm); } else edit_(nm); } break;
    case 0xF5: if (p->n) each(0); break;
    case 0xF6: if (p->n) each(1); break;
    case 0xF7: if (p->zl) dsk_(3); else { c = MK_MKD; goto dflt; } break;
    case 0xF8: case 0xA0: if (p->n) each(2); break;
    case 0xF9: { u16 k = mc_pull(); li = 0; if (!k) break; if (k & 256) other(); c = k & 255; goto again; }
    case 0xFC: c = MK_NEWF; goto dflt;                  /* SHIFT-F4, F5, F6 */
    case 0xFD: if (p->n) each(8); break;
    case 0xFE: if (p->n) each(9); break;
    case 0xFA: goto out;
    default: dflt: if (c > 31 && c < 0xF0) act_(mc_do((u8)c)); li = 0;
    }
  }
out:
  leave();
  { char *a = xm(80); fs_getcwd(a); t = sdup(a); xf(a); a = sdup("PWD"); var_set(a, t); xf(a); xf(t); }
  xf(pn); xf(cl); mc_on = 0;
  return 0;
}
#endif
