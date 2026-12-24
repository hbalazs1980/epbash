/* mc: the commands that it makes: the user menu (F2), the types of the files, archives, disk images */
#include "sh.h"
#ifndef HOST
#include "mc.h"
char *mcmd;
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
/* ---- the user menu: mc.mnu, the format of the real mc (a line with a letter and a title, indented commands) */
static Str *mnu(void) {
  char *t = joinpath(sdir, "mc.mnu"); Str *s = str_open("mc.mnu", 0);
  if (!s) s = str_open(t, 0);
  xf(t); return s;
}
static u8 head(cc *l) { return *l && !isws((u8)*l) && *l != '#' && *l != '+' && *l != '='; }
static void qname(Sb *b, cc *s) { sb_c(b, '\''); sb_s(b, s); sb_c(b, '\''); }
/* for a program that ends and comes back: mc -R active sort sort name name path path */
char *BANKED(mc_state)(void) {
  Sb b; u8 i, k, g; Pane *p; char t[20];
  g = games_state(t);
  if (!mc_on) return g ? sdup(t) : 0;
  for (i = 0, p = pn; i < 2; i++, p++)
    if (p->zl) { for (k = p->zl; p->path[k - 1] != '/'; k--) ; p->path[k > 3 ? k - 1 : k] = 0; p->zl = 0; }     /* (the directory of the ZIP) */
    else if (i == act) fs_getcwd(p->path);
  sb_init(&b); if (g) sb_s(&b, t); sb_s(&b, "mc -R "); sb_c(&b, '0' + act);
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); sb_c(&b, '0' + pn[i].sort); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); qname(&b, pn[i].at); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); qname(&b, pn[i].path); }
  sb_c(&b, '\n');
  return sb_done(&b);
}
static void curf(Sb *b, Pane *p) { Fe *e = xm(ESZ); if (p->n) { get(p, p->cur, e); qname(b, e->e.name); } xf(e); }
static void subst(Sb *b, cc *l) {       /* %f %F file (here, other panel), %d %D directory, %t selected files, %s selected or the current */
  Pane *p = pn + act, *q = pn + (act ^ 1); u16 i; Fe *e;
  for (; *l; l++) {
    if (*l != '%' || !l[1]) { sb_c(b, *l); continue; }
    switch (*++l) {
    case 'f': curf(b, p); break;
    case 'F': curf(b, q); break;
    case 'd': qname(b, p->path); break;
    case 'D': qname(b, q->path); break;
    case 's': if (!p->tags) { curf(b, p); break; }
    case 't': e = xm(ESZ); for (i = 0; i < p->n; i++) { get(p, i, e); if (e->tag) { qname(b, e->e.name); sb_c(b, ' '); } } xf(e); break;
    case '%': sb_c(b, '%'); break;
    default: sb_c(b, '%'); sb_c(b, *l);
    }
  }
  sb_c(b, '\n');
}
char *BANKED(mc_zipnm)(void) {          /* a name for the ZIP: on the other panel, as the current file */
  Pane *p = pn + act, *q = pn + (act ^ 1); char *b = xm(130), *t; Fe *e = xm(ESZ);
  strcpy(b, q->zl ? "" : q->path); if (*b && b[strlen(b) - 1] != '/') strcat(b, "/");
  get(p, p->cur, e); if (e->e.name[0] != '.') strcat(b, e->e.name); xf(e);
  t = strrchr(b, '.'); if (t && !strchr(t, '/')) *t = 0; strcat(b, ".zip");
  return b;
}
char *BANKED(mc_tar)(cc *nm) {          /* files with a command of their own: archives, pictures, music; 0: the viewer */
  Sb b; cc *c = 0; u8 g = extis(nm, ".gz") && !extis(nm, ".tgz");
  if (extis(nm, ".pic") || extis(nm, ".scr")) c = "pic %s"; else if (extis(nm, ".pt3") || extis(nm, ".psg") || extis(nm, ".m3u")) c = "play %s";
  if (!c && !g && !extis(nm, ".tar") && !extis(nm, ".tgz")) return 0;
  sb_init(&b);
  if (c) subst(&b, c); else { sb_s(&b, g ? "zcat " : "tar tvf "); qname(&b, nm); sb_s(&b, " | less"); }
  return sb_done(&b);
}
void BANKED(mc_zipcmd)(char *nm) {      /* nm: the ZIP; the selected files or the current one */
  Sb b; char *t = sdup("%s");
  sb_init(&b); sb_s(&b, "zip -r "); qname(&b, nm); sb_c(&b, ' '); subst(&b, t); xf(t); mcmd = sb_done(&b);
}
/* what: 0 the selected files of this panel go into the disk image of the other one, 2 they are deleted, 3 a new directory. 0: do mcmd, 1: it can't be written, 2: given up */
u8 BANKED(mc_dsk)(u8 what) {
  Pane *p = pn + act, *q = what ? p : pn + (act ^ 1); Sb b; char *in = q->path + q->zl, *t, *u, c = *in; u16 i; Fe *e; u8 r;
  if (what == 1 || (p->zl && !what)) return 1;
  *in = 0; r = extis(q->path, ".zip"); u = sdup(q->path); *in = c;
  if (r) { xf(u); return 1; }
  if (c) in++;
  sb_init(&b); sb_s(&b, what == 0 ? "dsk add -d " : what == 2 ? "dsk rm " : "dsk mkdir ");
  if (!what) { qname(&b, in); sb_c(&b, ' '); }
  qname(&b, u); sb_c(&b, ' ');
  if (!what) { t = sdup("%s"); subst(&b, t); xf(t); }
  else {
    t = xm(80); strcpy(t, in); if (*in) strcat(t, "/"); e = xm(ESZ); r = strlen(t);
    if (what == 3) { char *x = sdup("Create a directory in the disk image"), *y = sdup("Name:"); t[r] = 0; if (mc_input(x, y, t + r, 12) && t[r]) qname(&b, t); else what = 9; xf(x); xf(y); }
    else for (i = 0; i < p->n; i++) { get(p, i, e); if (p->tags ? e->tag : i == p->cur && e->e.name[0] != '.') { strcpy(t + r, e->e.name); qname(&b, t); sb_c(&b, ' '); } }
    xf(t); xf(e);
  }
  if (what != 9 && what != 3) {
    t = xm(60); strcpy(t, what ? "The files are deleted from the image" : "The files are copied into the disk image"); e = 0;
    in = sdup(what ? "Remove" : "Copy"); if (!mc_ask(in, t)) what = 9; xf(t); xf(in);
  }
  xf(u); t = sb_done(&b);
  if (what == 9) { xf(t); return 2; }
  mcmd = t; return 0;
}
static cc *const own[] = { "1  Find a file                Ctrl-F", "2  Compare the directories    Ctrl-D", "3  Change the drive           Ctrl-L", "4  Go to a name               Ctrl-S",
  "5  Pack into a ZIP file", "6  Games", "7  The trash", "8  Update the other directory from this one (sync)",
  "9  Find on the whole card     Ctrl-W", "0  Read the names on the card again (for 9)",
  "i  Read the floppy A: into a disk image", "o  Write this disk image to the floppy A:" };
static const u8 okey[] = { K_FIND, K_CMP, K_DRV, K_QS, K_ZIP, 0, 0, 0, K_LOC };
u8 BANKED(mc_menu)(void) {              /* 0, K_RUN (the commands are in mcmd) or the key of one of the functions */
  Vec v; Str *s = mnu(); char *l; i16 k, u = 0; u8 i; Sb b;
  vec_init(&v);
  if (s) {
    while ((l = sgets_(s)) != 0) if (head(l) && v.n < 60) vec_add(&v, l); else xf(l);
    str_close(s);
  }
  u = v.n;
  for (i = 0; i < 12; i++) vec_add(&v, sdup(own[i]));
  l = sdup("Menu"); k = mc_pick(l, &v, 1); xf(l); vec_free(&v);
  if (k < 0) return 0;
  k -= u;
  if (k == 7) {                         /* it only adds and replaces, nothing is deleted there */
    sb_init(&b); subst(&b, "read -r -p \"Copy the new and changed files to %D? (y/n) \" a; [ \"$a\" = y ] && sync %d %D");
    mcmd = sb_done(&b); return K_RUN;
  }
  if (k > 9) {
    sb_init(&b); subst(&b, k == 10 ? "read -r -p \"The name of the image: \" a; [ \"$a\" ] && dsk read a: \"$a\"" : "dsk write %f a:");
    mcmd = sb_done(&b); return K_RUN;
  }
  if (k >= 5 && k != 8) { mcmd = sdup(k == 5 ? "games" : k == 9 ? "locate -u" : "trash -l"); return K_RUN; }
  if (k >= 0) return okey[k];
  k += u;
  if (!(s = mnu())) return 0;
  sb_init(&b); i = 0;
  while ((l = sgets_(s)) != 0) {
    if (head(l)) k--;
    else if (k == -1 && *l && isws((u8)*l)) { cc *t = l; while (isws((u8)*t)) t++; subst(&b, t); }
    xf(l);
  }
  str_close(s);
  mcmd = sb_done(&b);
  return K_RUN;
}

char *BANKED(mc_edit)(cc *nm) {         /* the command for F4: the built-in editor or $EDITOR; nm: heap or RAM */
  Sb b; char *q, *t = sdup("EDITOR"); cc *v = var_get(t);
  q = v && *v && !bi_find(v) && !strchr(v, ' ') ? find_cmd(v) : 0;
  sb_init(&b); sb_s(&b, q || (v && strchr(v, ' ')) ? v : "edit"); xf(q); xf(t); sb_c(&b, ' '); qname(&b, nm);
  return sb_done(&b);
}
#endif
