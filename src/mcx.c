/* mc: the colours of the files by their type (mc.col), a list of files from anywhere in a panel (panelize), the choice of the viewer, the information panel */
#include "sh.h"
#ifndef HOST
#include "mc.h"
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
/* ---- colours. A line of the screen has a palette of its own in the line parameter table, so every file can have any colour: on the left panel it is the
   ink 3, on the right one the ink 7 of its line. mccol: three colours (file, directory, program), then 3 letters and a colour for each extension, 0 */
static u8 *mccol; static u8 *lc;        /* lc: 2 * 18 colours, what the lines have now */
#define LPB(y, k) (0x3910u + 8 + ((u16)(y) << 4) + ((k) ? 7 : 3))
static cc std[] = "<file>:lightgray\n<dir>:white\n<exe>:brightgreen\nzip tar tgz gz img dsk ima lzh arj:brightmagenta\ntxt doc me man 1st htm md diz:brown\nasm z80 inc s c h pas awk py prj bat mnu ini cfg ext rc:cyan\n"
  "pt3 psg ym vtx stc ay wav epa m3u mp3:green\npic scr bmp gif png:brightcyan\ncsv dat db lst:brightred\ntmp bak org rej:gray\n";
static cc names[] = "black\0" "gray\0" "lightgray\0" "white\0" "red\0" "brightred\0" "green\0" "brightgreen\0" "brown\0" "yellow\0" "blue\0" "brightblue\0" "magenta\0" "brightmagenta\0" "cyan\0" "brightcyan\0";
static const u8 vals[][3] = { { 0, 0, 0 }, { 4, 4, 2 }, { 5, 5, 2 }, { 7, 7, 3 }, { 6, 1, 0 }, { 7, 3, 1 }, { 0, 5, 0 }, { 2, 7, 1 }, { 6, 4, 0 }, { 7, 7, 1 }, { 1, 1, 3 }, { 3, 4, 3 }, { 5, 1, 2 }, { 7, 3, 3 }, { 0, 5, 2 }, { 2, 7, 3 } };
static u8 nick(u8 r, u8 g, u8 b) {
  return (r & 4) >> 2 | (r & 2) << 2 | (r & 1) << 6 | (g & 4) >> 1 | (g & 2) << 3 | (g & 1) << 7 | (b & 2) << 1 | (b & 1) << 5;
}
static u8 hx(char c) { return isdg(c) ? c - '0' : (lo((u8)c) - 'a' + 10) & 15; }
static u8 colour(cc *s) {               /* a name or #RGB */
  cc *n; u8 i;
  while (isws((u8)*s)) s++;
  if (*s == '#' && s[1] && s[2] && s[3]) return nick(hx(s[1]) >> 1, hx(s[2]) >> 1, hx(s[3]) >> 2);
  for (n = names, i = 0; *n; n += strlen(n) + 1, i++) { u8 k = strlen(n); if (!memcmp(s, n, k) && !isal((u8)s[k])) return nick(vals[i][0], vals[i][1], vals[i][2]); }
  return nick(5, 5, 2);
}
static u8 line_(char *l, u8 *d) {       /* a line of mc.col; d: where the extensions go, how many */
  char *c = strchr(l, ':'); u8 v, n = 0, k;
  if (!c || *l == '#') return 0; v = colour(c + 1); *c = 0;
  for (;;) {
    while (isws((u8)*l) || *l == ',' || *l == '.' || *l == '*') l++;
    if (!*l) return n;
    if (*l == '<') { k = l[1] == 'f' ? 0 : l[1] == 'd' ? 1 : 2; mccol[k] = v; while (*l && !isws((u8)*l)) l++; continue; }
    for (k = 0; k < 3; k++) d[k] = *l && !isws((u8)*l) && *l != ',' ? lo((u8)*l++) : ' ';
    d[3] = v; d += 4; n++; while (*l && !isws((u8)*l) && *l != ',') l++;
  }
}
static u8 red(u8 c) { return (c & 1) << 2 | (c >> 2 & 2) | c >> 6 & 1; }
static u8 green(u8 c) { return (c & 2) << 1 | (c >> 3 & 2) | c >> 7; }
#define CMAX 100
void BANKED(mc_cols)(void) {            /* reads the colours again (mc begins, another theme, the file was edited) */
  char *t, *l; Str *s; u8 n = 0, p, i, own; u16 b = 0;
  xf(mccol); mccol = 0; if (!lc) lc = xkeep(xm(36)); memset(lc, 0, 36);
  far_rd(0xFF, 0x3910, &p, 1); if (mcop & 16 || p != 0xF7) return;      /* (the table is not as we know it: no colours) */
  t = joinpath(sdir, "mc.col"); s = str_open(t, 0); xf(t); own = s != 0;
  if (!own) {                           /* our own colours only on a dark paper with a light grey text */
    p = mcpal[0]; if (red(p) + green(p) > 5) return; p = mcpal[1]; if (red(p) < 5 || green(p) < 5 || !(p & 0x24)) return;
    s = str_text(std);
  }
  mccol = xm(CMAX * 4 + 4); mccol[0] = mccol[1] = mccol[2] = mcpal[1];
  while ((l = sgets_(s)) != 0) { for (i = 0, p = 1; l[i]; i++) if (!isws((u8)l[i])) { if (l[i] != ',') p++; } if (n + p / 1 < CMAX || strlen(l) < 40 && n + 14 < CMAX) n += line_(l, mccol + 3 + ((u16)n << 2)); xf(l); }
  str_close(s); mccol[3 + ((u16)n << 2)] = 0; (void)b; xkeep(mccol);
}
static void setl(u8 y, u8 k, u8 c) { u8 *q = lc + (y << 1) + k; if (*q == c) return; *q = c; far_wr(0xFF, LPB(y, k), q, 1); }
void BANKED(mc_lpal)(void) { u8 y, k; if (lc) for (y = 0; y < 18; y++) for (k = 0; k < 2; k++) if (lc[(y << 1) + k]) far_wr(0xFF, LPB(y, k), lc + (y << 1) + k, 1); }        /* all colours were set anew: the ones of the lines again */
u8 BANKED(mc_lset)(u8 k, u8 r, u8 i) {  /* the line r of the list has on the panel k the colour i of the theme: the ink for it */
  if (!mccol) return i; setl(mcmb + 2 + r, k, mcpal[i]); return k ? 7 : 3;
}
u8 BANKED(mc_fcol)(u8 k, u8 r, Fe *e) { /* the ink for a file */
  cc *x = strchr(e->e.name, '.'); u8 d = e->e.attr & A_DIR, c, *q, exe = !d && x && (eq(x, ".com") || eq(x, ".sh") || eq(x, ".bas") || eq(x, ".ext"));
  if (!mccol) return e->tag ? 3 : exe ? 7 : 1;
  r += mcmb + 2;
  if (qv) { setl(r, 0, mcpal[3]); setl(r, 1, mcpal[7]); return e->tag ? 3 : exe ? 7 : 1; }
  if (e->tag) c = mcpal[3]; else if (d) c = mccol[1]; else {
    c = mccol[exe ? 2 : 0];
    if (x) { char a = x[1], b = a ? x[2] : 0, z = b ? x[3] : 0; if (!b) b = z = ' '; if (!z) z = ' '; for (q = mccol + 3; *q; q += 4) if (*q == (u8)a && q[1] == (u8)b && q[2] == (u8)z) { c = q[3]; break; } }
  }
  setl(r, k, c); return k ? 7 : 3;
}
/* ---- a list of files in a panel. The files as in a directory (mc2.c), behind them in the segment: one byte for each, its directory; the directories.
   The path of the panel stays where it was. A name is only good in its own directory: mc_pzin goes there, godir (mc.c) comes back */
#define PZI 0x1900u
#define PZD 0x1A00u
#define PZN 255
u8 mcpzi;                               /* we are in the directory of a file of the list */
static u8 nd;
static void pdir(Pane *p, u16 off, char *b) { u8 n; far_rd(p->seg, PZI + off / ESZ, &n, 1); far_rd(p->seg, PZD + (u16)n * 72, b, 72); }
u8 BANKED(mc_pzin)(Pane *p, u16 i) {    /* 1: the directory is not there */
  char *b; u8 r; if (!p->pz || i >= p->n || !p->ix[i]) return 0;
  b = xm(72); pdir(p, p->ix[i], b); r = fs_chdir(b); mcpzi = 1; xf(b); return r;
}
char *BANKED(mc_pnm)(Pane *p, u16 i, cc *nm) {  /* the name of the file i of the panel for a command (heap) */
  char *b, *t; if (!p->pz || !p->ix[i]) return sdup(nm);
  b = xm(72); pdir(p, p->ix[i], b); t = joinpath(b, nm); xf(b); return t;
}
static void padd(Pane *p, char *path) {
  char *a = fs_abs(path), *q; Fe *f = xm(ESZ); u8 i, k; char *b = xm(72);
  memset(f, 0, ESZ);
  if (p->pz < PZN && strlen(a) < 84 && !fs_stat(a, &f->e) && (q = (char *)basen(a)) != a && f->e.name[0] != '.') {
    if (q - a > 3) q[-1] = 0; else *q = 0;
    if (strlen(a) < 71) {
      for (i = 0; i < nd; i++) { far_rd(p->seg, PZD + (u16)i * 72, b, 72); if (eq(a, b)) break; }
      if (i == nd) { if (nd == 135) { p->more = 1; goto end; } nd++; memset(b, 0, 72); strcpy(b, a); far_wr(p->seg, PZD + (u16)i * 72, b, 72); }
      k = i; i = p->pz++; far_wr(p->seg, PZI + i, &k, 1); mc_put(p, i * ESZ, f);
    }
  } else if (p->pz >= PZN) p->more = 1;
end:
  xf(a); xf(b); xf(f);
}
static u8 pbeg(Pane *p) {               /* 1: no */
  Fe *f; if (!p->seg || p->zl) { char *t = sdup(p->zl ? "Not from inside of a ZIP or an image" : "This needs 256 KB of memory"); mc_say(t, 11); xf(t); return 1; }
  mc_drop(p); nd = 0; p->pz = 1; p->more = 0; p->cur = p->top = 0; f = xm(ESZ); memset(f, 0, ESZ); strcpy(f->e.name, ".."); f->e.attr = A_DIR; mc_put(p, 0, f); xf(f); return 0;
}
u8 BANKED(mc_pzv)(Pane *p, Vec *v) {    /* these paths; 1: no */
  u16 i; if (pbeg(p)) return 1; for (i = 0; i < v->n; i++) padd(p, v->v[i]); return 0;
}
u16 BANKED(mc_pzl)(Pane *p) {           /* the list is read again: what is not there any more falls out */
  u8 i, n = 1, k, c = p->pz; Fe *f = xm(ESZ); char *b = xm(72), *t;
  for (i = 1; i < c; i++) {
    far_rd(p->seg, i * ESZ, f, ESZ); far_rd(p->seg, PZI + i, &k, 1); pdir(p, i * ESZ, b); t = joinpath(b, f->e.name);
    if (!fs_stat(t, &f->e)) { f->tag = 0; mc_put(p, n * ESZ, f); far_wr(p->seg, PZI + n, &k, 1); n++; }
    xf(t);
  }
  xf(f); xf(b); p->pz = n; return n;
}
u8 BANKED(mc_extp)(void) {              /* C-x !: what a command writes is the list. A_... */
  static char *last; char *a = sdup("External panelize"), *b = xm(72), *t = sdup("A command that writes names, e.g. grep -l text *.txt"), *l; Pane *p = pn + act; Str *m, *o; u8 r;
  if (last) strcpy(b, last); else *b = 0; r = mc_input(a, t, b, 58); xf(a); xf(t); if (!r || !*b) { xf(b); return A_NONE; }
  xf(last); last = xkeep(sdup(b)); m = str_mem(); o = fd[1]; fd[1] = m; t = sdup(b); xf(b); run_safe(t, 0); xf(t); fd[1] = o; flow = 0; str_rewind(m);
  if (!pbeg(p)) while ((l = sgets_(m)) != 0) { r = strlen(l); if (r && l[r - 1] == '\r') l[r - 1] = 0; if (*l) padd(p, l); xf(l); }
  str_close(m); return A_LOADP;
}
/* ---- which viewer: the variable VIEWER, else the option */
u8 BANKED(mc_vs)(void) {                /* 1: it is some other command */
  char *t = sdup("VIEWER"); cc *v = var_get(t); u8 r = 0; xf(t);
  if (v && *v) { if (eq(v, "less")) mcop |= 8; else if (eq(v, "mcview")) mcop &= ~8; else r = 1; }
  return r;
}
void BANKED(mc_vt)(void) {              /* the other one of the two */
  char *t = sdup("VIEWER"), *u; b_mc_vs(); mcop ^= 8; if (var_get(t)) { u = sdup(mcop & 8 ? "less" : "mcview"); var_set(t, u); xf(u); } xf(t);
}
/* ---- the information panel */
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
#endif
