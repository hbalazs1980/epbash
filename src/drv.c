/* the drives (df, the list of mc), the game launcher (games), the accented letters of the editors */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
B(c_df) {
  u32 t, f; char x[12];
  if (fs_df(1, &t, &f)) return 1;
  outln("Drive Name          Size K    Used K    Free K  Use%"); t >>= 10; f >>= 10;
  ltoa10(t, x); outpad("a:", 6); outpad("", 11); outpad(x, -9); ltoa10(t - f, x); outpad(x, -10); ltoa10(f, x); outpad(x, -10); outln("");
  return 0;
}
B(c_games) { (void)n; (void)v; return 0; }
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg;

/* ---- the drives --------------------------------------------------- */
#define FLOPPY 1                        /* kinds: EXDOS numbers its own units first, then those of the SD card or the hard disk */
#define RAMD 2
#define CARD 3
static u8 dk[27]; static char (*dn)[12];    /* the kind of each drive (1 = A:), the names */
static u8 kindof(u8 d) {
  u8 p;
  fr.bc = (u16)d << 8; p = fish(22) ? d : (u8)fr.bc;    /* (ASSIGN may give another letter) */
  return p < 5 ? FLOPPY : p == 5 ? RAMD : CARD;
}
static u8 label(u8 d, char *t) {        /* the name of the disk; 1: it can't be read */
  u8 i;
  memset(kf, 0, 48); kf[0] = 0xFF; kf[6] = A_VOL; kf[7] = d; all(); pb[0] = 0; t[0] = 0;
  if (find()) return fs_err != 0xCF;
  memcpy(t, mf + 8, 11); for (i = 11; i && t[i - 1] == ' '; i--) ; t[i] = 0;
  return 0;
}
static u8 curd(void) { return hal_exosvar(0, 71, 0); }
static void drives(void) {              /* fills dk and dn: the card first; floppies are not touched */
  u8 d; u32 m;
  fish(20); m = (u32)fr.de << 16 | fr.hl;
  dn = xm(27 * 12); memset(dk, 0, 27);
  for (d = 1; d < 27; d++, m >>= 1) {
    dn[d][0] = 0;
    if (!((u8)m & 1)) continue;
    dk[d] = kindof(d);
    if (dk[d] != FLOPPY && label(d, dn[d])) dk[d] = 0;
  }
}
static u8 space(u8 d, u32 *t, u32 *f) { u8 r = fs_df(d, t, f); *t >>= 10; *f >>= 10; return r; }
B(c_df) {
  u32 t, f; char b[4], x[12]; u8 d, one = 0, st = 0;
  if (n > 1) { if (!isal((u8)v[1][0])) { errs("usage", v[0], "[drive:]"); return 2; } one = up(v[1][0]) - '@'; }
  drives();
  if (!one && dk[d = curd()] == FLOPPY) { dk[d] = CARD; label(d, dn[d]); }
  if (one && dk[one] == FLOPPY) label(one, dn[one]);
  outln("Drive Name          Size K    Used K    Free K  Use%");
  for (d = 1; d < 27; d++) {
    if (one ? d != one : dk[d] < RAMD) continue;
    con_flush();
    if (space(d, &t, &f)) { b[0] = 'a' + d - 1; b[1] = ':'; b[2] = 0; errfs("df", b); st = 1; continue; }
    b[0] = 'a' + d - 1; b[1] = ':'; b[2] = 0; outpad(b, 6); outpad(dn[d], 11);
    ltoa10(t, x); outpad(x, -9); ltoa10(t - f, x); outpad(x, -10); ltoa10(f, x); outpad(x, -10); ltoa10(t ? (t - f) * 100 / t : 0, x); outpad(x, -5); outln("%");
    con_brk(); chkint();
  }
  xf(dn);
  return st;
}

/* ---- drawing (the codes of EXOS, see scrn.c) ---------------------- */
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void opr(cc *s, u8 w) { u8 n = strlen(s); for (; w > n; w--) oc(' '); os(s); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

/* the list of the drives in mc: the chosen letter or 0. The free space is filled in while no key is pressed */
#define DW 46
u8 BANKED(mc_drv)(void) {
  u8 d, i, k, h = 0, cur = 0, y, r = 0, dr[26]; u32 *sz = xm(26 * 8); u8 st[26]; i16 c; char t[12];
  at(22, 0); li = 0; ik(3); op("Reading the disks...", 78); of();
  drives();
  for (k = CARD; k; k--) for (d = 1; d < 27; d++) if (dk[d] == k && h < 16) { if (d == curd()) cur = h; st[h] = k == FLOPPY ? 2 : 0; dr[h++] = d; }
  if (!h) { xf(sz); xf(dn); return 0; }
  y = (18 - h) / 2; ik(5);
  for (i = 0; i < h + 3; i++) {
    at(y + i, 16); oc(' ');
    if (i && i < h + 2) { oc(B_V); rep(' ', DW); oc(B_V); } else { oc(i ? B_BL : B_TL); rep(B_H, DW); oc(i ? B_BR : B_TR); }
    oc(' ');
  }
  at(y, 34); os(" Drives "); at(y + 1, 18); os("    Name           Size K     Free K");
  for (;;) {
    for (i = 0; i < h; i++) {
      at(y + 2 + i, 18); ik(i == cur ? 1 : 5); d = dr[i];
      oc(' '); oc('@' + d); os(":  "); op(dk[d] == FLOPPY ? "(floppy disk)" : dk[d] == RAMD && !dn[d][0] ? "(RAM disk)" : dn[d], 13);
      if (st[i] == 1) { ltoa10(sz[i * 2], t); opr(t, 8); ltoa10(sz[i * 2 + 1], t); opr(t, 11); } else { os("        "); op(st[i] ? "" : "        ...", 11); }
      rep(' ', DW - 36); of();
      con_brk(); if (keysw) break;
    }
    con_brk();
    while (!keysw) {
      for (i = 0; i < h && st[i]; i++) ;
      if (i == h) break;
      st[i] = space(dr[i], sz + i * 2, sz + i * 2 + 1) ? 2 : 1;
      at(y + 2 + i, 36); ik(i == cur ? 1 : 5);
      if (st[i] == 1) { ltoa10(sz[i * 2], t); opr(t, 8); ltoa10(sz[i * 2 + 1], t); opr(t, 11); } else op("  not readable", 19);
      of(); con_brk();
    }
    c = key();
    if (c == 13) { r = 'a' - 1 + dr[cur]; break; }
    if (c == 27 || c == 0xFA || c == K_DRV) break;
    if (c == 0xB0) cur = cur ? cur - 1 : h - 1;
    else if (c == 0xB4) cur = cur + 1 < h ? cur + 1 : 0;
    else if (c < 128 && isal((u8)c)) { r = lo((u8)c); break; }
  }
  xf(sz); xf(dn);
  return r;
}

/* ---- the game launcher -------------------------------------------- */
#define RS 48                           /* a record: the name (13), the directory (35) */
#define PER 341                         /* records in a segment */
#define GR 20                           /* lines of the list */
#define GSEG 12
typedef struct { char nm[13], dir[35]; } Rec;
static u8 gs[GSEG], ng; static u16 gn, gmax; static char *gm; static i16 gf; static u16 *gx;
static Rec *ra, *rb; static u8 ga_on; static u16 gcur;
static cc *const sig = "EPGAMES2";
#define HDR 4                           /* the file begins with this many records: sig, gn, directories; from record 2: the starts of the groups */
/* the groups: 0 = digits and signs, 1-26 = the first letter. A row of the screen is the line of a group or, below an open one, a game */
typedef struct { u16 st[28]; u8 op[27]; } Grp;                   /* st: the first record; st[27] = gn */
static Grp *gr; static u16 gv, gpos, ri; static u8 rg;           /* gv: rows; rowat: ri = record (NOREC: the line of the group), rg = group */
#define NOREC 0xFFFF
static u8 grp(u8 c) { return c < 'a' ? 0 : c > 'z' ? 26 : c - 'a' + 1; }
static u16 gcnt(u8 g) { return gr->st[g + 1] - gr->st[g]; }
static void rows(void) { u8 g; u16 n; for (g = 0, gv = 0; g < 27; g++) if ((n = gcnt(g)) != 0) gv += gr->op[g] ? n + 1 : 1; }
static void rowat(u16 v) {
  u16 n;
  for (rg = 0; rg < 27; rg++) if ((n = gcnt(rg)) != 0) {
    if (!v--) { ri = NOREC; return; }
    if (gr->op[rg]) { if (v < n) { ri = gr->st[rg] + v; return; } v -= n; }
  }
}
static u16 rowof(u8 g) { u8 i; u16 r = 0, n; for (i = 0; i < g; i++) if ((n = gcnt(i)) != 0) r += gr->op[i] ? n + 1 : 1; return r; }
/* the row of the record i, its group gets open */
static u16 gshow(u16 i) { u8 g = 0; while (gr->st[g + 1] <= i) g++; gr->op[g] = 1; rows(); return rowof(g) + 1 + i - gr->st[g]; }
/* the list: records in RAM segments (gs), in the heap (gm, small machines, only while searching), or in the file (gf) */
static void grd(u16 i, Rec *r) {
  if (gx) i = gx[i];
  if (ng) far_rd(gs[i / PER], i % PER * RS, r, RS);
  else if (gm) memcpy(r, gm + i * RS, RS);
  else { fs_seek((u8)gf, (u32)(i + HDR) * RS); fs_read((u8)gf, r, RS); }
}
static void segs(u16 n) {               /* room for n records */
  u16 g;
  while (ng < GSEG && (u16)ng * PER < n && (g = seg_get()) != 0) gs[ng++] = (u8)g;
}
static void gfree(void) { while (ng) seg_put(gs[--ng]); xf(gm); xf(gx); gm = 0; gx = 0; if (gf >= 0) fs_close((u8)gf); gf = -1; }
static u8 gadd(void) {                  /* ra -> the list */
  if (gn >= gmax) return 1;
  if (!gm && gn == (u16)ng * PER) { u8 o = ng; segs(gn + 1); if (o == ng) return 1; }
  if (gm) memcpy(gm + gn * RS, ra, RS); else far_wr(gs[gn / PER], gn % PER * RS, ra, RS);
  gn++; gr->st[grp((u8)ra->nm[0])]++;
  return 0;
}
static u8 isgame(cc *path, cc *nm) {    /* a program with a header: 5 a machine code program, 4 a BASIC program */
  i16 h; u8 b[2]; cc *e = strchr(nm, '.');
  if (e && !eq(e, ".com") && !eq(e, ".bas") && !eq(e, ".prg")) return 0;
  h = fs_open(path, 0); if (h < 0) return 0;
  b[0] = 1; fs_read((u8)h, b, 2); fs_close((u8)h);
  return !b[0] && (b[1] == 5 || b[1] == 4);
}
static u8 full;
static void walk(cc *dir, u8 deep) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); char *t;
  outs("\r\033[K"); outn(gn); outs(" programs   "); outs(dir); con_flush();
  if (!fs_opendir(d, dir)) while (!full && fs_readdir(d, e)) {
    con_brk(); chkint();
    if (e->name[0] == '.') continue;
    t = joinpath(dir, e->name);
    if (e->attr & A_DIR) { if (deep < 5 && strlen(t) < 35 && !eq(e->name, "trash")) walk(t, deep + 1); }
    else if (isgame(t, e->name) && !(eq(e->name, "bash.com") || eq(e->name, "epvi.com"))) {
      strcpy(ra->nm, e->name); memset(ra->dir, 0, 35); strcpy(ra->dir, dir); full = gadd();
    }
    xf(t);
  }
  xf(d); xf(e);
}
static i16 gcmp(void) { i16 r = strcmp(ra->nm, rb->nm); return r ? r : strcmp(ra->dir, rb->dir); }
static char *gfile(void) { return joinpath(sdir, "games.lst"); }
static u8 gscan(char *dirs) {           /* searches the directories (separated by spaces), sorts, writes the file. dirs: heap, stays */
  u16 i, j, g; char *p, *q, *t, c; Str *s; u16 *x;
  gfree(); gn = 0; full = 0; memset(gr, 0, sizeof(Grp));
  g = (heap_free() - 3500) / 2; gmax = g > 4000 ? 4000 : g;
  segs(1);
  if (!ng) { gmax = (heap_free() - 3000) / (RS + 2); gm = xm(gmax * RS); }
  for (p = dirs; *p; p = q) {
    while (*p == ' ') p++;
    for (q = p; *q && *q != ' '; q++) ;
    if (q == p) break;
    c = *q; *q = 0; t = fs_abs(p); *q = c; walk(t, 0); xf(t);
  }
  outs("\r\033[K"); outn(gn); outln(full ? " programs, the memory is full" : " programs"); con_flush();
  if (!gn) { gfree(); return 1; }
  outs("Sorting..."); con_flush();
  x = xm(gn * 2); for (i = 0; i < gn; i++) x[i] = i;
  gx = x;
  for (g = 1; g < gn / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) for (i = g; i < gn; i++) {
    u16 z = x[i]; grd(i, ra); con_brk(); chkint();
    for (j = i; j >= g; j -= g) { grd(j - g, rb); if (gcmp() >= 0) break; x[j] = x[j - g]; }
    x[j] = z;
  }
  t = gfile(); s = str_open(t, 1);
  if (!s) { errfs("games", t); xf(t); gfree(); return 1; }
  xf(t);
  for (i = 0, g = 0; i < 28; i++) { j = gr->st[i]; gr->st[i] = g; g += j; }      /* counts -> starts */
  t = xm(RS * HDR); memset(t, 0, RS * HDR); strcpy(t, sig); *(u16 *)(t + 14) = gn; strncpy(t + 16, dirs, RS * 2 - 17); memcpy(t + RS * 2, gr->st, 56); sputn(s, t, RS * HDR); xf(t);
  for (i = 0; i < gn; i++) { grd(i, ra); sputn(s, (char *)ra, RS); }
  str_close(s); gfree(); nl();
  return 0;
}
static char *gload(void) {              /* opens the list of the disk: the directories it was made from (heap), or 0 */
  char *t = gfile(), *b = xm(RS * HDR); u8 i; u16 m, k;
  gfree(); gf = fs_open(t, 0); xf(t);
  if (gf < 0 || fs_read((u8)gf, b, RS * HDR) != RS * HDR || strcmp(b, sig)) { xf(b); gfree(); return 0; }
  gn = *(u16 *)(b + 14); memcpy(gr->st, b + RS * 2, 56); segs(gn);
  if ((u16)ng * PER < gn) while (ng) seg_put(gs[--ng]);                /* (then the lines are read when they are needed) */
  for (i = 0, m = gn; i < ng; i++) {
    k = m > PER ? PER : m; m -= k;
    fs_seg = gs[i]; fs_read((u8)gf, (void *)0x4000, k * RS); fs_seg = 0;
  }
  t = sdup(b + 16); xf(b);
  if (ng) { fs_close((u8)gf); gf = -1; }
  return t;
}
static char *gdirs(void) {              /* the partitions called GAME..., without them the whole card, without a card the current drive */
  Sb b; u8 d, k; char t[4];
  drives(); sb_init(&b); t[1] = ':'; t[2] = '/'; t[3] = 0;
  for (k = 0; k < 2 && !b.n; k++) for (d = 1; d < 27; d++) if (dk[d] == CARD && (k || !memcmp(dn[d], "GAME", 4))) { t[0] = 'a' - 1 + d; if (b.n) sb_c(&b, ' '); sb_s(&b, t); }
  if (!b.n) { t[0] = 'a' - 1 + curd(); sb_s(&b, t); }
  xf(dn);
  return sb_done(&b);
}
static void gpal(cc *s) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(s[i]); of(); }
static void gscr(u8 open) {
  li = 0; on = 0;
  if (open) { con_flush(); os("\033o\033s"); ik(1); oc(26); gpal("\4\377\4\333\266\0\4\222"); }
  else { ik(1); oc(26); gpal("\0\377\0\222\0\266\0\333"); os("\033S\033O"); of(); con_x = 0; }
}
static void gname(Sb *s) { char *p = strchr(ra->nm, '.'); if (p) *p = 0; sb_s(s, ra->nm); }
static void grow(u16 i, u8 y) {
  char *p, *t2; u8 c = i == gcur ? 5 : 1;
  at(y, 2);
  if (i >= gv) { ik(1); oc(25); of(); return; }
  rowat(i); ik(c);
  if (ri == NOREC) {                    /* + H    12  hami ... hunchy */
    char t[8]; u16 a = gr->st[rg], n = gcnt(rg);
    if (c == 1) ik(3);
    t[0] = ' '; t[1] = gr->op[rg] ? '-' : '+'; t[2] = ' '; t[3] = 'A' - 1 + rg; t[4] = 0; if (!rg) strcpy(t + 3, "0-9"); op(t, 7);
    if (c == 1) ik(1);
    ltoa10(n, t); op(t, 6);
    if (gr->op[rg]) op("", 45);
    else { Sb s; sb_init(&s); grd(a, ra); gname(&s); if (n > 1) { sb_s(&s, n > 2 ? " ... " : ", "); grd(a + n - 1, ra); gname(&s); } op(t2 = sb_done(&s), 45); xf(t2); }
    ik(1); return;
  }
  grd(ri, ra); os("   ");
  p = strchr(ra->nm, '.'); { u8 b = p && eq(p, ".bas"); if (p) *p = 0; if (c == 1) ik(3); op(ra->nm, 12); ik(c); op(b ? "BASIC" : "", 7); }
  op(ra->dir, 36); ik(1);
}
static u16 gseek(cc *b, u16 from) {     /* the first name that begins with b; without one the next directory with b in it; gn: none */
  u16 a = 0, z = gn, m; u8 n = strlen(b);
  while (a < z) { m = (a + z) >> 1; grd(m, ra); if (strncmp(ra->nm, b, n) < 0) a = m + 1; else z = m; }
  if (a < gn) { grd(a, ra); if (!strncmp(ra->nm, b, n)) return a; }
  for (a = 0; a < gn; a++) { m = from + a; if (m >= gn) m -= gn; grd(m, ra); if (strstr(ra->dir, b)) return m; con_brk(); if (keysw) break; }
  return gn;
}
/* after a program: what the shell runs when it comes back (mc_state in mc2.c) */
u8 BANKED(games_state)(char *t) {       /* t: 20 bytes; 0: no game was started */
  if (!ga_on) return 0;
  strcpy(t, "games -p "); ltoa10(gpos, t + 9); strcat(t, "\n");
  return 1;
}
static void gbar(cc *b) {
  char t[12];
  at(23, 0); ik(5); os(" ");
  rowat(gcur); ltoa10(ri == NOREC ? gn : ri + 1, t); os(t); if (ri != NOREC) { oc('/'); ltoa10(gn, t); op(t, 6); } else op(" games", 8);
  if (*b) { os("Search: "); op(b, 13); os("ENTER start  F2 start alone  ESC clear"); }
  else if (ri == NOREC) os("type: search   ENTER open, close  F3 all  F5 new list  ESC end");
  else os("type: search  ENTER start  F2 start alone  LEFT close  ESC end");
  oc(25); of();
}
static void gall(u8 o) { memset(gr->op, o, 27); rows(); }
B(c_games) {                            /* games [-r] [directory ...] */
  i16 i = 1, c; u8 re = 0, y, k = 0, dirty; char *dirs, *t; u16 top, o; char b[13]; Sb s;
  if (!tty(0) || !tty(1)) { errs(v[0], 0, "needs the screen"); return 1; }
  gf = -1; ng = 0; gm = 0; gx = 0; gcur = 0; gpos = NOREC; ga_on = 0;
  if (i < n && eq(v[i], "-r")) { re = 1; i++; }
  else if (i + 1 < n && eq(v[i], "-p")) { gpos = (u16)atol_(v[i + 1]); i += 2; }
  else if (i < n && v[i][0] == '-') { errs("usage", v[0], "[-r] [directory ...]"); return 2; }
  ra = xm(2 * sizeof(Rec) + sizeof(Grp)); rb = ra + 1; gr = (Grp *)(rb + 1); memset(gr, 0, sizeof(Grp)); dirs = 0;
  if (i < n) { sb_init(&s); for (; i < n; i++) { t = fs_abs(v[i]); if (s.n) sb_c(&s, ' '); sb_s(&s, t); xf(t); } dirs = sb_done(&s); }
  if (!dirs && !re) { dirs = gload(); if (dirs) goto show; }
rescan:
  gpos = NOREC;
  if (!dirs) dirs = gdirs();
  if (strlen(dirs) > RS * 2 - 18) { errs(v[0], 0, "too many directories"); goto err; }
  outs("Searching for programs in "); outs(dirs); outln(" (STOP ends it)");
  if (gscan(dirs)) { if (!gn) outln("No programs were found."); goto err; }
  xf(dirs); dirs = gload();
  if (!dirs) { errfs(v[0], "games.lst"); goto err; }
show:
  gscr(1); b[0] = 0; k = 0;
  rows(); if (gn + gv <= GR) gall(1);                                   /* a short list is open */
  gcur = gpos < gn ? gshow(gpos) : 0;
  at(0, 2); ik(3); os("Games"); at(1, 2); os("   Name                Directory"); ik(1);
  top = gcur > GR / 2 ? gcur - GR / 2 : 0; dirty = 1;
  for (;;) {
    if (gcur < top) { top = gcur; dirty = 1; }
    if (gcur >= top + GR) { top = gcur - GR + 1; dirty = 1; }
    if (dirty) { for (y = 0; y < GR; y++) { grow(top + y, 2 + y); of(); con_brk(); if (keysw) break; } dirty = y < GR; }
    con_brk(); if (!keysw) gbar(b);
    o = gcur; c = key(); rowat(gcur);
    if ((c == 13 || c == 0xF2) && ri != NOREC) {                        /* start: from its own directory */
      gpos = ri; grd(ri, ra); gscr(0);
      t = sdup(ra->dir); y = fs_chdir(t);
      if (y) errfs(v[0], t);
      xf(t);
      if (!y) { t = sdup(ra->nm); gfree(); ga_on = 1; noret = c == 0xF2; hist_save(); run_file(t, 0, 0, 1); noret = 0; ga_on = 0; xf(t); }
      if (con_x) nl(); outs("\033[36m(press a key)\033[0m"); con_flush(); con_key(); nl(); intr = 0;       /* it did not start */
      xf(dirs); dirs = gload(); if (dirs) goto show;
      goto err;
    }
    if (c == 0xF5) { gscr(0); goto rescan; }
    if (c == 27 && k) { k = 0; b[0] = 0; continue; }
    if (c == 27 || c == 0xFA) break;
    if ((c == 0xA4 || c == 8) && k) { b[--k] = 0; continue; }
    if (c > 32 && c < 127) {
      if (k < 12) {
        b[k++] = lo((u8)c); b[k] = 0; o = gseek(b, ri == NOREC ? gr->st[rg] : ri);
        if (o == gn) b[--k] = 0;
        else { c = gv; o = gshow(o); if (gv != (u16)c) dirty = 1; c = gcur; gcur = o; o = c; }
      }
    } else {
      k = 0; b[0] = 0;
      if (c == 13 || c == 0xF2) { gr->op[rg] ^= 1; dirty = 1; }
      else if (c == 0xB8) { gcur = rowof(rg); if (gr->op[rg]) { gr->op[rg] = 0; dirty = 1; } }                  /* left: close */
      else if (c == 0xBC) { if (!gr->op[rg]) { gr->op[rg] = 1; dirty = 1; } else if (ri == NOREC) gcur++; }     /* right: open, then into it */
      else if (c == 0xF3) { for (y = 0; y < 27 && !gr->op[y]; y++) ; gall(y == 27); gcur = rowof(rg); if (gr->op[rg] && ri != NOREC) gcur += 1 + ri - gr->st[rg]; dirty = 1; }
      else if (c == 0xB0) { if (gcur) gcur--; }
      else if (c == 0xB4) { if (gcur + 1 < gv) gcur++; }
      else if (c == 0xB1) gcur = gcur > GR ? gcur - GR : 0;
      else if (c == 0xB5) gcur = gcur + GR < gv ? gcur + GR : gv - 1;
      else if (c == 0xB2) gcur = 0;
      else if (c == 0xB6) gcur = gv - 1;
      if (dirty) rows();
    }
    if (o != gcur && !dirty) {
      if (o >= top && o < top + GR) { grow(o, 2 + (u8)(o - top)); of(); }
      if (gcur >= top && gcur < top + GR) { grow(gcur, 2 + (u8)(gcur - top)); of(); }
      else if (gcur == top + GR || gcur + 1 == top) { top = gcur > GR / 2 ? gcur - GR / 2 : 0; dirty = 1; }     /* half a page at once */
    }
  }
  gscr(0);
err:
  gfree(); xf(dirs); xf(ra);
  return gn ? 0 : 1;
}

/* ---- accented letters --------------------------------------------- */
/* In the line editor and in edit an accented letter is one byte, 80h-91h, as scr_put draws them: aeiooouuu, then the capitals.
   The text is UTF-8 outside. Bytes 80h-91h of other UTF-8 letters wait as 0Eh-1Fh */
static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1, 0x81, 0x89, 0x8D, 0x93, 0x96, 0x90, 0x9A, 0x9C, 0xB0 };    /* the second byte */
static u8 lead(u8 i) { if (i > 8) i -= 9; return i == 5 || i == 8 ? 0xC5 : 0xC3; }
u8 BANKED(acckey)(u8 c, u8 old) {       /* c: the key, ALT and a vowel; old: the letter it changes when it is pressed again (or 0). 0: no such key */
  static const u8 k[] = { 0x81, 0x85, 0x89, 0x8F, 0x95 }, f[] = { 0, 1, 2, 3, 6 }, m[] = { 1, 1, 1, 3, 3 }; u8 i, j;
  for (i = 0; i < 5; i++) if (k[i] == c) {
    j = old - 0x80; if (j >= 18) return 0x80 + f[i];
    c = j > 8 ? 9 : 0; j -= c + f[i];
    if (j >= m[i]) return 0x80 + f[i];
    if (++j == m[i]) { j = 0; c ^= 9; }
    return 0x80 + f[i] + c + j;
  }
  return 0;
}
u8 BANKED(utfin)(char *s) {             /* UTF-8 -> one byte, in its place. 1: it has bytes that would change when it is written back */
  char *d = s; u8 c, i, r = 0;
  while ((c = (u8)*s++) != 0) {
    if (c == 0xC3 || c == 0xC5) {
      for (i = 0; i < 18; i++) if (ac[i] == (u8)*s && lead(i) == c) break;
      if (i < 18) { *d++ = (char)(0x80 + i); s++; continue; }
    }
    if (c >= 0x0E && c < 0x20) r = 1;
    if (c >= 0x80 && c < 0x92) c -= 0x72;
    *d++ = (char)c;
  }
  *d = 0;
  return r;
}
char *BANKED(utfout)(cc *s) {           /* the other way (heap) */
  Sb b; u8 c;
  sb_init(&b);
  while ((c = (u8)*s++) != 0) {
    if (c >= 0x80 && c < 0x92) { c -= 0x80; sb_c(&b, (char)lead(c)); c = ac[c]; }
    else if (c >= 0x0E && c < 0x20) c += 0x72;
    sb_c(&b, (char)c);
  }
  return sb_done(&b);
}
#endif
