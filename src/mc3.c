/* mc: the commands that it makes: the user menu (F2), the types of the files, archives, disk images */
#include "sh.h"
#ifndef HOST
#include "mc.h"
char *mcmd;
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
/* ---- the user menu: mc.mnu, the format of the real mc (a line with a letter and a title, indented commands) */
static Str *own2(cc *n) {              /* the one of the current directory (not of a root: it may be left there by an older installation), or the one beside BASH.COM */
  char *t = xm(80); Str *s = 0;
  fs_getcwd(t); if (t[3]) s = str_open(n, 0);
  xf(t); if (!s) { t = joinpath(sdir, (char *)n); s = str_open(t, 0); xf(t); }
  return s;
}
static Str *mnu(void) { return own2("mc.mnu"); }
static u8 head(cc *l) { return *l && !isws((u8)*l) && *l != '#' && *l != '+' && *l != '='; }
static u8 in3(cc *l, cc *nm) {          /* is the end of nm one of the list (three letters and a space each) */
  char x[4]; u8 k; nm = strrchr(nm, '.'); if (!nm) return 0;
  for (k = 0; k < 3; k++) x[k] = nm[1] && *nm ? lo((u8)*++nm) : ' ';
  for (; *l; l += 4) if (!memcmp(l, x, 3)) return 1;
  return 0;
}
static void qname(Sb *b, cc *s) { sb_c(b, '\''); sb_s(b, s); sb_c(b, '\''); }
/* for a program that ends and comes back: mc -R active sort sort name name path path */
char *BANKED(mc_state)(void) {
  Sb b; u8 i, k, g; Pane *p; char t[20];
  g = games_state(t);
  if (!mc_on) return g ? sdup(t) : 0;
  for (i = 0, p = pn; i < 2; i++, p++)
    if (p->zl) { for (k = p->zl; p->path[k - 1] != '/'; k--) ; p->path[k > 3 ? k - 1 : k] = 0; p->zl = 0; }     /* (the directory of the ZIP) */
    else if (i == act) fs_getcwd(p->path);
  sb_init(&b); if (g) sb_s(&b, t); sb_s(&b, "mc -R "); sb_c(&b, '0' + act + (mc_on & 2));     /* (+2: the shell of C-o) */
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); sb_c(&b, '@' + pn[i].sort); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); qname(&b, pn[i].at); }
  for (i = 0; i < 2; i++) { sb_c(&b, ' '); qname(&b, pn[i].path); }
  sb_c(&b, '\n');
  return sb_done(&b);
}
static void curf(Sb *b, Pane *p) { Fe *e = xm(ESZ); if (p->n) { char *t; get(p, p->cur, e); t = mc_pnm(p, p->cur, e->e.name); qname(b, t); xf(t); } xf(e); }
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
    case 't': e = xm(ESZ); for (i = 0; i < p->n; i++) { get(p, i, e); if (e->tag) { char *t = mc_pnm(p, i, e->e.name); qname(b, t); xf(t); sb_c(b, ' '); } } xf(e); break;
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
/* mc.ext (beside the files or beside BASH.COM): which command opens what: "txt doc : edit %f"; a line with F3 in front is for F3 */
static char *byext(cc *nm, u8 f3) {     /* the command without % (heap) or 0 */
  char *l, *r = 0, *c, *p; Str *s = own2("mc.ext"); cc *e = strrchr(nm, '.'); u8 k, j; Sb b;
  if (!s) return 0;
  e = e ? e + 1 : "-";                  /* - : without a dot */
  while (!r && (l = sgets_(s)) != 0) {
    c = strchr(l, ':');
    if (*l != '#' && c) {
      *c++ = 0; p = l; while (isws((u8)*p)) p++;
      k = p[0] == 'F' && p[1] == '3' && isws((u8)p[2]); if (k) p += 2;
      if (k == f3) for (;;) {
        while (isws((u8)*p) || *p == ',') p++;
        if (!*p) break;
        for (j = 0; p[j] && !isws((u8)p[j]) && p[j] != ','; j++) ;
        k = p[j]; p[j] = 0; if (match(p, e)) { while (isws((u8)*c)) c++; sb_init(&b); subst(&b, c); r = sb_done(&b); }
        p[j] = k; p += j; if (r) break;
      }
    }
    xf(l);
  }
  str_close(s); return r;
}
u8 BANKED(mc_ren)(char *pat) {          /* F6 with * or # in the new name: ren. 0: do mcmd */
  Sb b; char *t;
  sb_init(&b); sb_s(&b, "ren "); qname(&b, pat); sb_c(&b, ' '); t = sdup("%s"); subst(&b, t); xf(t);
  mcmd = sb_done(&b); return 0;
}
extern struct { u32 off; u16 size; } banktab[];
char *BANKED(mc_tar)(cc *nm, u8 f3) {          /* files with a command of their own: archives, pictures, music; 0: the viewer */
  Sb b; cc *c = 0; u8 g = extis(nm, ".gz") && !extis(nm, ".tgz");
  char *x = byext(nm, f3);
  if (x) return x;
  if (extis(nm, ".pic") || extis(nm, ".scr")) c = "pic %s"; else if (in3("pt3 psg ym  vtx stc ay  wav epa m3u ", nm)) c = "play %s";
  else if (in3("asm z80 ", nm)) c = "epz80 %s 2>/dev/null || epvi %s || edit %s";   /* the tutor, the editor */
  else if (!f3 && banktab[49].size && in3("csv tsv ", nm)) c = "sheet %s";
  if (!c && !g && !extis(nm, ".tar") && !extis(nm, ".tgz")) return 0;
  sb_init(&b);
  if (c) subst(&b, c); else { sb_s(&b, g ? "zcat " : "tar tvf "); qname(&b, nm); sb_s(&b, " | less"); }
  return sb_done(&b);
}
void BANKED(mc_zipcmd)(char *nm) {      /* nm: the ZIP; the selected files or the current one */
  Sb b; char *t = sdup("%s");
  sb_init(&b); sb_s(&b, "zip -r "); qname(&b, nm); sb_c(&b, ' '); subst(&b, t); xf(t); mcmd = sb_done(&b);
}
/* what: 0 the selected files of this panel go into the disk image or ZIP of the other one, 2 they are deleted, 3 a new directory. 0: do mcmd, 1: it can't be written, 2: given up */
u8 BANKED(mc_dsk)(u8 what) {
  Pane *p = pn + act, *q = what ? p : pn + (act ^ 1); Sb b; char *in = q->path + q->zl, *t, *u, c = *in; u16 i; Fe *e; u8 r, h;
  if (what == 1 || (p->zl && !what)) return 1;
  *in = 0; r = extis(q->path, ".zip"); u = sdup(q->path); *in = c;
  if (r && what == 3) { xf(u); return 1; }      /* (a ZIP has no empty directories) */
  if (c) in++;
  sb_init(&b); sb_s(&b, r ? what ? "zip -dq " : *in ? "zip -p " : "zip " : what == 0 ? "dsk add -d " : what == 2 ? "dsk rm " : "dsk mkdir ");
  if (!what && (!r || *in)) { qname(&b, in); sb_c(&b, ' '); }
  qname(&b, u); sb_c(&b, ' ');
  if (!what) { t = sdup("%s"); subst(&b, t); xf(t); }
  else {
    t = xm(80); strcpy(t, in); if (*in) strcat(t, "/"); e = xm(ESZ); h = strlen(t);
    if (what == 3) { char *x = sdup("Create a directory in the disk image"), *y = sdup("Name:"); t[h] = 0; if (mc_input(x, y, t + h, 12) && t[h]) qname(&b, t); else what = 9; xf(x); xf(y); }
    else for (i = 0; i < p->n; i++) { get(p, i, e); if (p->tags ? e->tag : i == p->cur && e->e.name[0] != '.') { strcpy(t + h, e->e.name); qname(&b, t); sb_c(&b, ' '); } }
    xf(t); xf(e);
  }
  if (what != 9 && what != 3) {
    t = xm(60); strcpy(t, what ? "The files are deleted from the " : "The files are copied into the "); strcat(t, r ? "ZIP" : "disk image"); e = 0;
    in = sdup(what ? "Remove" : "Copy"); if (!mc_ask(in, t)) what = 9; xf(t); xf(in);
  }
  xf(u); t = sb_done(&b);
  if (what == 9) { xf(t); return 2; }
  mcmd = t; return 0;
}
/* mcdiff: the two selected files, or the current one and the same name on the other panel (or the current file there). 0: do mcmd */
u8 BANKED(mc_diff)(void) {
  Pane *p = pn + act, *q = pn + (act ^ 1); Sb b; u16 i, k; Fe *e = xm(ESZ); char *t, *nm = 0; u8 r = 1;
  sb_init(&b); sb_s(&b, "mcdiff ");
  if (p->zl || (q->zl && p->tags != 2)) goto end;
  if (p->tags == 2) { t = sdup("%t"); subst(&b, t); xf(t); r = 0; goto end; }
  if (!p->n || p->tags > 1) goto end;
  for (i = 0; i < p->n; i++) { get(p, i, e); if (p->tags ? e->tag : i == p->cur) break; }
  if (e->e.attr & A_DIR) goto end;
  nm = sdup(e->e.name); t = mc_pnm(p, i, nm); qname(&b, t); xf(t); k = 0xFFFF;
  for (i = 0; i < q->n; i++) { get(q, i, e); if (e->e.attr & A_DIR) continue; if (eq(e->e.name, nm)) { k = i; break; } if (i == q->cur) k = i; }
  if (k == 0xFFFF) goto end;
  get(q, k, e); t = q->pz ? mc_pnm(q, k, e->e.name) : joinpath(q->path, e->e.name); sb_c(&b, ' '); qname(&b, t); xf(t); r = 0;
end:
  xf(e); xf(nm); mcmd = sb_done(&b); if (r) xf(mcmd);
  return r;
}
static cc *const own[] = { "1  Find a file                Ctrl-F", "2  Compare the directories    Ctrl-D", "3  Change the drive           Ctrl-L", "4  Go to a name               Ctrl-S",
  "5  Pack into a ZIP file", "6  Games", "7  The trash", "8  Update the other directory from this one (sync)",
  "9  Find on the whole card     Ctrl-W", "0  Read the names on the card again (for 9)",
  "d  Compare two files side by side   C-x C-d", "q  Quick view on the other panel    Ctrl-Q", "a  Source of a program (dasm, EPVI)", "k  Check the disk: damages, copies, sizes",
  "i  Read the floppy A: into a disk image", "o  Write this disk image to the floppy A:",
  "t  The tree of the drive     Ctrl-K", "m  Colours", "u  Bring back deleted files (undelete)" };
static const u8 okey[] = { K_FIND, K_CMP, K_DRV, K_QS, K_ZIP, 0, 0, 0, K_LOC, 0, MK_DIFF, K_QV, 0, 0, 0, 0, K_TREE };
u8 BANKED(mc_own)(u8 k) {               /* these are done by commands: K_RUN, or 0 */
  Sb b;
  if (k == 7) {                         /* it only adds and replaces, nothing is deleted there */
    sb_init(&b); subst(&b, "read -r -p \"Copy the new and changed files to %D? (y/n) \" a; [ \"$a\" = y ] && sync %d %D");
    mcmd = sb_done(&b); return K_RUN;
  }
  if (k == 13) { mcmd = sdup("check | less"); return K_RUN; }
  if (k == 12) {                        /* a source text beside the program; an old one is kept */
    sb_init(&b); subst(&b, "A=%f; if [ \"${A##*.}\" != com ]; then echo \"$A is not a .com program\"; false; else [ -e \"${A%.*}.asm\" ] || echo \"dasm $A ...\" && dasm -o \"${A%.*}.asm\" \"$A\" && ${EDITOR:-edit} \"${A%.*}.asm\"; fi"); mcmd = sb_done(&b); return K_RUN;
  }
  if (k == 17) { mc_theme(); return 0; }
  if (k == 18) {
    Pane *p = pn + act; char c = p->path[p->zl];
    sb_init(&b); sb_s(&b, "undelete -i"); if (p->zl) { p->path[p->zl] = 0; sb_c(&b, ' '); qname(&b, p->path); p->path[p->zl] = c; }
    mcmd = sb_done(&b); return K_RUN;
  }
  if (k == 14 || k == 15) {
    sb_init(&b); subst(&b, k == 14 ? "read -r -p \"The name of the image: \" a; [ \"$a\" ] && dsk read a: \"$a\"" : "dsk write %f a:");
    mcmd = sb_done(&b); return K_RUN;
  }
  if (k >= 5 && k < 10 && k != 8) { mcmd = sdup(k == 5 ? "games" : k == 9 ? "locate -u" : "trash -l"); return K_RUN; }
  return 0;
}
u8 BANKED(mc_menu)(void) {              /* 0, K_RUN (the commands are in mcmd) or the key of one of the functions */
  Vec v; Str *s = mnu(); char *l; i16 k, u = 0; u8 i; Sb b;
  vec_init(&v);
  if (s) {
    while ((l = sgets_(s)) != 0) if (head(l) && v.n < 60) vec_add(&v, l); else xf(l);
    str_close(s);
  }
  u = v.n;
  for (i = 0; i < 19; i++) vec_add(&v, sdup(own[i]));
  l = sdup("Menu"); k = mc_pick(l, &v, 1); xf(l); vec_free(&v);
  if (k < 0) return 0;
  k -= u;
  if (k >= 0) return k < 17 && okey[k] ? okey[k] : b_mc_own((u8)k);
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

char *BANKED(mc_view)(cc *nm) {         /* the command for F3 when VIEWER is neither less nor mcview, else 0 */
  Sb b; char *t; cc *v; if (!mc_vs()) return 0;
  t = sdup("VIEWER"); v = var_get(t); xf(t); sb_init(&b); sb_s(&b, v); sb_c(&b, ' '); qname(&b, nm); return sb_done(&b);
}
char *BANKED(mc_edit)(cc *nm) {         /* the command for F4: the built-in editor or $EDITOR; nm: heap or RAM */
  Sb b; char *q, *t; cc *v;
  if ((v = extis(nm, ".pic") ? "paint " : extis(nm, ".pt3") ? "compose " : 0) != 0) { sb_init(&b); sb_s(&b, v); qname(&b, nm); return sb_done(&b); }
  t = sdup("EDITOR"); v = var_get(t);
  q = v && *v && !bi_find(v) && !strchr(v, ' ') ? find_cmd(v) : 0;
  sb_init(&b); sb_s(&b, q || (v && (strchr(v, ' ') || bi_find(v))) ? v : "edit"); xf(q); xf(t); sb_c(&b, ' '); qname(&b, nm);
  return sb_done(&b);
}
#endif
