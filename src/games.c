/* games: the list of the programs on the card, with their data, favourites and the last ones started */
#include "sh.h"
#ifdef HOST
i16 c_games(i16 n, char **v) { (void)n; (void)v; return 0; }
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg;
/* ---- drawing (the codes of EXOS, see scrn.c) ---------------------- */
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void eol(void) { oc(25); of(); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

/* ---- the list ----------------------------------------------------- */
/* games.lst: HDR records of RL bytes (sig, at 14 the number of the games, at 16 the directories, at 256 the starts of the groups),
   then a record for every program, sorted by the names. While searching a record is only its first RS bytes */
#define RS 48
#define RL 128
#define HDR 4
#define GSEG 34
typedef struct { char nm[13], dir[35]; char ti[30], pu[18]; u16 yr; u8 ki, pl, ct, fl; char no[26]; } Rec;
#define GR 20                           /* lines of the list on the screen */
static u8 gs[GSEG], ng, rs; static u16 gn, gmax, per; static char *gm; static i16 gf; static u16 *gx;
static Rec *ra, *rb; static u8 ga_on; static u16 gcur;
static cc *const sig = "EPGAMES3";
/* the groups: 0 favourites, 1 the last ones, 2 digits and signs, 3-28 the first letter. A row of the screen is the line of a group or, below an open one, a game */
#define NG 29
#define NF 60
#define NL 10
typedef struct { u16 st[28]; u8 op[NG], nf, nl; u16 fx[NF], lx[NL]; } Grp;     /* st: the first record of the groups 2 ...; st[27] = gn */
static Grp *gr; static u16 gv, gpos, ri; static u8 rg, gpg;      /* gv: rows; rowat: ri = record (NOREC: the line of the group), rg = group */
#define NOREC 0xFFFF
static u8 grp(u8 c) { return c < 'a' ? 0 : c > 'z' ? 26 : c - 'a' + 1; }
static u16 gcnt(u8 g) { return !g ? gr->nf : g == 1 ? gr->nl : gr->st[g - 1] - gr->st[g - 2]; }
static u16 grec(u8 g, u16 k) { return !g ? gr->fx[k] : g == 1 ? gr->lx[k] : gr->st[g - 2] + k; }
static u16 rowof(u8 g) { u8 i; u16 r = 0, n; for (i = 0; i < g; i++) if ((n = gcnt(i)) != 0) r += gr->op[i] ? n + 1 : 1; return r; }
static void rows(void) { gv = rowof(NG); }
static void rowat(u16 v) {
  u16 n;
  for (rg = 0; rg < NG; rg++) if ((n = gcnt(rg)) != 0) {
    if (!v--) { ri = NOREC; return; }
    if (gr->op[rg]) { if (v < n) { ri = grec(rg, v); return; } v -= n; }
  }
}
/* the row of the record i in its group (in g, if it is there), which gets open */
static u16 gshow(u16 i, u8 g) {
  u16 k;
  if (g < 2) for (k = 0; k < gcnt(g); k++) if (grec(g, k) == i) goto ok;
  for (g = 2; gr->st[g - 1] <= i; g++) ;
  k = i - gr->st[g - 2];
ok:
  gr->op[g] = 1; rows(); return rowof(g) + 1 + k;
}
/* the list: records in RAM segments (gs), in the heap (gm, small machines, only while searching), or in the file (gf) */
static void grd(u16 i, Rec *r) {
  if (gx) i = gx[i];
  if (ng) far_rd(gs[i / per], i % per * rs, r, rs);
  else if (gm) memcpy(r, gm + i * RS, RS);
  else { fs_seek((u8)gf, (u32)(i + HDR) * RL); fs_read((u8)gf, r, RL); }
}
static void segs(u16 n) {               /* room for n records */
  u16 g;
  while (ng < GSEG && (u16)ng * per < n && (g = seg_get()) != 0) gs[ng++] = (u8)g;
}
static void gfree(void) { while (ng) seg_put(gs[--ng]); xf(gm); xf(gx); gm = 0; gx = 0; if (gf >= 0) fs_close((u8)gf); gf = -1; }
static u8 gadd(void) {                  /* ra -> the list */
  if (gn >= gmax) return 1;
  if (!gm && gn == (u16)ng * per) { u8 o = ng; segs(gn + 1); if (o == ng) return 1; }
  if (gm) memcpy(gm + gn * RS, ra, RS); else far_wr(gs[gn / per], gn % per * RS, ra, RS);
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
      memset(ra, 0, RS); strcpy(ra->nm, e->name); strcpy(ra->dir, dir); full = gadd();
    }
    xf(t);
  }
  xf(d); xf(e);
}
static i16 gcmp(void) { i16 r = strcmp(ra->nm, rb->nm); return r ? r : strcmp(ra->dir, rb->dir); }
static char *gfile(cc *e) { char *t = xm(strlen(sdir) + 12); strcpy(t, sdir); if (t[strlen(t) - 1] != '/') strcat(t, "/"); strcat(t, "games."); strcat(t, e); return t; }

/* ---- the data of the games ---------------------------------------- */
/* games.dat: "EPGAMEDB", records, records in a block, blocks, 0 (u16); the first key of every block; 64-byte records sorted by the key (tools/mkgames.py) */
#define DR 64
static i16 dh; static u16 dnr, dbl_, dbs; static u32 dst; static char *dix, *dbf; static u16 dcur;
typedef struct { char k[8], ti[30], pu[18]; u16 yr; u8 ki, pl, rk, ct, z[2]; } Dbr;
static u8 dopen(void) {
  char *t = gfile("dat"), b[16];
  dh = fs_open(t, 0); xf(t); if (dh < 0) return 1;
  if (fs_read((u8)dh, b, 16) != 16 || memcmp(b, "EPGAMEDB", 8)) { fs_close((u8)dh); return 1; }
  dnr = *(u16 *)(b + 8); dbl_ = *(u16 *)(b + 10); dbs = *(u16 *)(b + 12);
  dix = xm(dbs * 8); fs_read((u8)dh, dix, dbs * 8); dbf = xm((dbl_ + 1) * DR); dcur = NOREC;
  dst = (16 + (u32)dbs * 8 + DR - 1) & ~(u32)(DR - 1);
  return 0;
}
static u8 dget(u16 b) {                 /* the block b -> dbf; the number of its records */
  u16 n = b + 1 < dbs ? dbl_ : dnr - b * dbl_;
  if (b != dcur) { fs_seek((u8)dh, dst + (u32)b * (dbl_ * DR)); fs_read((u8)dh, dbf, n * DR); dcur = b; }
  return (u8)n;
}
static u8 dkey(cc *s, char *k) {        /* the letters and digits of a name before its dot */
  u8 n = 0;
  memset(k, 0, 9);
  for (; *s && *s != '.' && n < 8; s++) if (isal((u8)*s) || isdg(*s)) k[n++] = lo((u8)*s);
  return n;
}
static Dbr *dfind(cc *name) {           /* the same key, or the best known game whose key begins with a name of 5 letters or more */
  Dbr *best = (Dbr *)(dbf + dbl_ * DR); char k[9]; u8 n = dkey(name, k), i, m, any = 0; u16 a = 0, z = dbs, c; Dbr *r; i16 q;
  if (n < 3) return 0;
  while (a < z) { c = (a + z) >> 1; if (memcmp(dix + c * 8, k, 8) <= 0) a = c + 1; else z = c; }
  if (a) a--;
  for (; a < dbs; a++) {
    m = dget(a);
    for (i = 0, r = (Dbr *)dbf; i < m; i++, r++) {
      if (!memcmp(r->k, k, 8)) return r;
      q = memcmp(r->k, k, n);
      if (q > 0) goto end;
      if (!q && n >= 5 && (!any || r->rk > best->rk)) { memcpy(best, r, DR); any = 1; }
    }
  }
end:
  return any ? best : 0;
}
/* names which say nothing: then the name of the directory */
static u8 dull(cc *s) {
  static cc *const w[] = { "start", "main", "game", "run", "load", "loader", "intro", "boot", "menu", "index", "demo", "test", "autoexec", "setup", "play" }; u8 i; char k[9];
  dkey(s, k); for (i = 0; i < 15; i++) if (eq(k, w[i])) return 1;
  return 0;
}
static void gfill(void) {               /* the data from games.dat into every record of games.lst */
  char *t, *b; i16 h, k, n; u32 p = HDR * RL; Rec *r; Dbr *d; cc *dn_;
  if (dopen()) return;
  t = gfile("lst"); h = fs_open(t, 2); xf(t); if (h < 0) goto end;
  b = xm(8 * RL);
  outs("\r\033[KReading the data of the games..."); con_flush();
  for (;; p += n) {
    fs_seek((u8)h, p); n = fs_read((u8)h, b, 8 * RL); if (n < RL) break;
    con_brk(); chkint();
    for (k = 0, r = (Rec *)b; k < n / RL; k++, r++) {
      dn_ = basen(r->dir); d = dull(r->nm) ? 0 : dfind(r->nm);
      if (!d && *dn_ && !dull(dn_)) d = dfind(dn_);
      if (d) { memcpy(r->ti, d->ti, 30 + 18 + 4); r->ct = d->ct; r->fl = 1; }
    }
    fs_seek((u8)h, p); fs_write((u8)h, b, n);
  }
  xf(b); fs_close((u8)h);
end:
  xf(dix); xf(dbf); fs_close((u8)dh);
}
static cc *const kinds[] = { "", "action", "adventure", "platform", "shooting", "fighting", "maze", "racing", "puzzle", "educational", "simulator", "strategy", "sport" };
#define NK 13
static cc *const ctls[] = { "", "keyboard", "joystick" };
#define NC 3
static u8 word(cc *const *l, u8 n, cc *w) { u8 i; for (i = 1; i < n; i++) if (eq(l[i], w)) return i; return 0; }
static u16 lbound(cc *nm) { u16 a = 0, z = gn, m; while (a < z) { m = (a + z) >> 1; grd(m, rb); if (strcmp(rb->nm, nm) < 0) a = m + 1; else z = m; } return a; }
/* the data of ra into every record with its name */
static void gput(void) {
  u16 i; char *t = gfile("lst"); i16 h = fs_open(t, 2); xf(t);
  for (i = lbound(ra->nm); i < gn; i++) {
    grd(i, rb); if (!eq(rb->nm, ra->nm)) break;
    memcpy(rb->ti, ra->ti, RL - RS);
    if (ng) far_wr(gs[i / per], i % per * RL, rb, RL);
    if (h >= 0) { fs_seek((u8)h, (u32)(i + HDR) * RL); fs_write((u8)h, rb, RL); }
  }
  if (h >= 0) fs_close((u8)h);
}
static void field(char **p, char *d, u8 n) {    /* the next part of a line: up to a TAB */
  char *s = *p, *e = strchr(s, '\t');
  if (e) { *e = 0; *p = e + 1; } else *p = s + strlen(s);
  memset(d, 0, n); strncpy(d, s, n - 1);
}
/* games.usr: what was typed here (F4): name TAB title TAB year TAB publisher TAB kind TAB players TAB control TAB note */
static void guser(void) {
  char *t = gfile("usr"), *l, *p, w[14]; Str *s = str_open(t, 0); u8 *q;
  xf(t); if (!s) return;
  while ((l = sgets_(s)) != 0) {
    chkint(); p = l; utfin(l);
    memset(ra, 0, RL); field(&p, ra->nm, 13); for (q = (u8 *)ra->nm; *q; q++) *q = lo(*q);
    field(&p, ra->ti, 30); field(&p, w, 14); ra->yr = (u16)atol_(w); field(&p, ra->pu, 18); field(&p, w, 14); ra->ki = word(kinds, NK, w);
    field(&p, w, 14); ra->pl = (u8)atol_(w); field(&p, w, 14); ra->ct = word(ctls, NC, w); field(&p, ra->no, 26); ra->fl = 2;
    if (ra->nm[0]) gput();
    xf(l);
  }
  str_close(s);
}
/* a small text file (games.fav, .rec, .usr): the lines that begin like the first n characters of ln go out (0: the same line);
   how: 1 ln becomes the first one, 2 the last one, 0 neither. At most max lines stay */
static void relist(cc *ext, cc *ln, u8 n, u8 how, u16 max) {
  char *t = gfile(ext), *l; Str *m = str_mem(), *s = str_open(t, 0); u8 k = strlen(ln);
  if (how == 1) { sputn(m, ln, k); sputc(m, '\n'); max--; }
  if (s) {
    while ((l = sgets_(s)) != 0) {
      if ((n ? strncmp(l, ln, n) != 0 : !eq(l, ln)) && *l && max) { sputn(m, l, strlen(l)); sputc(m, '\n'); max--; }
      xf(l);
    }
    str_close(s);
  }
  if (how == 2) { sputn(m, ln, k); sputc(m, '\n'); }
  str_rewind(m);
  s = str_open(t, 1);
  if (s) { str_copy(m, s); str_close(s); }
  str_close(m); xf(t);
}
static char *gline(void) { char *t = xm(50); strcpy(t, ra->nm); strcat(t, "\t"); strcat(t, ra->dir); return t; }       /* ra in games.fav and games.rec */
static u8 greads(cc *ext, u16 *x, u8 max) {     /* the records of such a file; the ones that are not on the card are left out */
  char *t = gfile(ext), *l, *p; Str *s = str_open(t, 0); u8 n = 0; u16 i;
  xf(t); if (!s) return 0;
  while (n < max && (l = sgets_(s)) != 0) {
    p = strchr(l, '\t');
    if (p) {
      *p++ = 0;
      for (i = lbound(l); i < gn; i++) { grd(i, rb); if (!eq(rb->nm, l)) break; if (eq(rb->dir, p)) { x[n++] = i; break; } }
    }
    xf(l);
  }
  str_close(s);
  return n;
}
static void gfav(void) {                /* the favourites, sorted */
  u8 i, j; u16 t, *x = gr->fx;
  gr->nf = greads("fav", x, NF);
  for (i = 1; i < gr->nf; i++) { t = x[i]; for (j = i; j && x[j - 1] > t; j--) x[j] = x[j - 1]; x[j] = t; }
}
static u8 isfav(u16 i) { u8 k; for (k = 0; k < gr->nf; k++) if (gr->fx[k] == i) return 1; return 0; }

/* ---- making and loading the list ---------------------------------- */
static u8 gscan(char *dirs) {           /* searches the directories (separated by spaces), sorts, writes the file. dirs: heap, stays */
  u16 i, j, g; char *p, *q, *t, c; Str *s; u16 *x;
  gfree(); gn = 0; full = 0; memset(gr->st, 0, sizeof(gr->st)); rs = RS; per = 16384 / RS;
  g = (heap_big() - 1000) / 2; gmax = g > 4000 ? 4000 : g;
  segs(1);
  if (!ng) { gmax = (heap_big() - 3000) / (RS + 2); gm = xm(gmax * RS); }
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
  t = gfile("lst"); s = str_open(t, 1);
  if (!s) { errfs("games", t); xf(t); gfree(); return 1; }
  xf(t);
  for (i = 0, g = 0; i < 28; i++) { j = gr->st[i]; gr->st[i] = g; g += j; }      /* counts -> starts */
  t = xm(RL * HDR); memset(t, 0, RL * HDR); strcpy(t, sig); *(u16 *)(t + 14) = gn; strncpy(t + 16, dirs, 239); memcpy(t + 256, gr->st, 56); sputn(s, t, RL * HDR); xf(t);
  memset(ra, 0, RL);
  for (i = 0; i < gn; i++) { grd(i, ra); sputn(s, (char *)ra, RL); }
  str_close(s); gfree(); gfill(); nl();
  return 0;
}
static char *gload(void) {              /* opens the list of the disk: the directories it was made from (heap), or 0 */
  char *t = gfile("lst"), *b = xm(RL * HDR); u8 i; u16 m, k;
  gfree(); rs = RL; per = 16384 / RL; gf = fs_open(t, 0); xf(t);
  if (gf < 0 || fs_read((u8)gf, b, RL * HDR) != RL * HDR || strcmp(b, sig)) { xf(b); gfree(); return 0; }
  gn = *(u16 *)(b + 14); memcpy(gr->st, b + 256, 56); segs(gn);
  if ((u16)ng * per < gn) while (ng) seg_put(gs[--ng]);                /* (then the lines are read when they are needed) */
  for (i = 0, m = gn; i < ng; i++) {
    k = m > per ? per : m; m -= k;
    fs_seg = gs[i]; fs_read((u8)gf, (void *)0x4000, k * RL); fs_seg = 0;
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

/* ---- the screen --------------------------------------------------- */
static void gpal(cc *s) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(s[i]); of(); }
static void gscr(u8 open) {
  li = 0; on = 0;
  if (open) { if (!mcpal) mc_pal(); con_flush(); os("\033o\033s"); ik(1); oc(26); gpal((cc *)mcpal); }
  else { ik(1); oc(26); gpal("\0\377\0\222\0\266\0\333"); os("\033S\033O"); of(); con_x = 0; }
}
static void gname(Sb *s) { char *p; if (ra->ti[0]) { sb_s(s, ra->ti); return; } p = strchr(ra->nm, '.'); if (p) *p = 0; sb_s(s, ra->nm); }
static void yr(u16 y, char *t) { if (y) ltoa10(y, t); else *t = 0; }
static void grow(u16 i, u8 y) {
  char *p, *t2, t[8]; u8 c = i == gcur ? 5 : 1; u16 a, n; Sb s;
  at(y, 1);
  if (i >= gv) { ik(1); eol(); return; }
  rowat(i); ik(c);
  if (ri == NOREC) {                    /* + H    12  Hami ... Hunchback */
    n = gcnt(rg); a = grec(rg, 0);
    if (c == 1) ik(3);
    oc(' '); oc(gr->op[rg] ? '-' : '+'); oc(' ');
    if (rg < 2) op(rg ? "Last started" : "Favourites", 14);
    else { t[0] = 'A' - 3 + rg; t[1] = 0; if (rg == 2) strcpy(t, "0-9"); op(t, 5); }
    if (c == 1) ik(1);
    ltoa10(n, t); op(t, 5);
    a = gr->op[rg] ? NOREC : a; sb_init(&s);
    if (a != NOREC) { grd(a, ra); gname(&s); if (n > 1) { sb_s(&s, n > 2 ? " ... " : ", "); grd(grec(rg, n - 1), ra); gname(&s); } }
    op(t2 = sb_done(&s), rg < 2 ? 55 : 64); xf(t2); ik(1); return;
  }
  grd(ri, ra); oc(' '); oc(isfav(ri) ? '*' : ' '); oc(' ');
  p = strchr(ra->nm, '.'); if (p) *p = 0; if (c == 1) ik(3); op(ra->nm, 9); ik(c);
  if (ra->ti[0]) { op(ra->ti, 31); if (c == 1) ik(7); yr(ra->yr, t); op(t, 5); op(ra->pu, 18); ik(c); op(ra->dir, 11); }
  else { if (c == 1) ik(7); op(ra->dir, 36); ik(c); op(p && eq(p + 1, "bas") ? "BASIC" : "", 29); }
  ik(1);
}
static u8 inside(cc *s, cc *b) {        /* is b in s? (b: small letters) */
  u8 n = strlen(b), i;
  for (; *s; s++) { for (i = 0; i < n && lo((u8)s[i]) == (u8)b[i]; i++) ; if (i == n) return 1; }
  return 0;
}
static u16 gseek(cc *b, u16 from) {     /* the first name that begins with b; without one the next title or directory with b in it; gn: none */
  u16 a = lbound(b), m;
  if (a < gn) { grd(a, ra); if (!strncmp(ra->nm, b, strlen(b))) return a; }
  for (a = 0; a < gn; a++) { m = from + a; if (m >= gn) m -= gn; grd(m, ra); if (inside(ra->ti, b) || strstr(ra->dir, b)) return m; con_brk(); if (intr) break; }
  return gn;
}
/* after a program: what the shell runs when it comes back (mc_state in mc2.c) */
u8 BANKED(games_state)(char *t) {       /* t: 20 bytes; 0: no game was started */
  u8 n;
  if (!ga_on) return 0;
  strcpy(t, "games -p "); ltoa10(gpos, t + 9); n = strlen(t); t[n] = ' '; ltoa10(gpg, t + n + 1); strcat(t, "\n");
  return 1;
}
static void gbar(cc *b) {
  char t[12]; u8 any = 0;
  rowat(gcur); at(22, 1); ik(7);
  if (ri != NOREC) {                    /* what does not fit into the line: the full name, the kind, the note */
    grd(ri, ra); oc(' '); os(ra->dir); if (ra->dir[3]) oc('/'); os(ra->nm); os("  ");
    if (ra->ki && ra->ki < NK) { os(kinds[ra->ki]); any = 1; }
    if (ra->pl && ra->ti[0]) { if (any) os(", "); ltoa10(ra->pl, t); os(t); os(ra->pl == 1 ? " player" : " players"); any = 1; }
    if (ra->ct && ra->ct < NC) { if (any) os(", "); os(ctls[ra->ct]); }
    if (ra->no[0]) { ik(3); os("  "); os(ra->no); }
  }
  ik(1); eol();
  at(23, 0); ik(5); oc(' ');
  ltoa10(ri == NOREC ? gn : ri + 1, t); os(t); if (ri != NOREC) { oc('/'); ltoa10(gn, t); op(t, 5); } else op(" games", 7);
  if (*b) { os("Search: "); op(b, 13); op("ENTER start  F2 start alone  ESC clear", 44); }
  else if (ri == NOREC) op("type: search  ENTER open, close  F3 all  F5 new list  ESC end", 65);
  else op("type: search  ENTER start  F4 data  F6 favourite  F7 image  ESC end", 68);
  eol();
}
static void gall(u8 o) { memset(gr->op, o, NG); rows(); }
/* ---- F4: the data of a game --------------------------------------- */
#define FY 6
static cc *const fnm[] = { "Title", "Year", "Publisher", "Kind", "Players", "Control", "Note" };
static const u8 fmx[] = { 29, 4, 17, 0, 2, 0, 25 };
static char (*fb_)[30]; static u8 fk[7];
static void fline(u8 i, u8 cur) {
  at(FY + 2 + i, 16); ik(5); op(fnm[i], 11); ik(cur ? 1 : 5);
  if (!fmx[i]) { cc *w = i == 3 ? kinds[fk[3]] : ctls[fk[5]]; oc('<'); op(*w ? w : "?", 12); oc('>'); op("", 16); }
  else { op(fb_[i], 30); if (cur) { at(FY + 2 + i, 27 + strlen(fb_[i])); ik(3); oc('_'); } }
  of();
}
static void form(void) {                /* ra */
  u8 i, y, n, f = 0, old = 0; i16 c; char *t, *u; Sb s;
  fb_ = xm(210); memset(fb_, 0, 210); strcpy(fb_[0], ra->ti); yr(ra->yr, fb_[1]); strcpy(fb_[2], ra->pu); if (ra->pl) ltoa10(ra->pl, fb_[4]); strcpy(fb_[6], ra->no);
  fk[3] = ra->ki < NK ? ra->ki : 0; fk[5] = ra->ct < NC ? ra->ct : 0;
  for (y = 0; y < 13; y++) { at(FY + y, 13); ik(5); op("", 48); }
  at(FY, 15); op(ra->nm, 13); at(FY + 10, 16); os("UP, DOWN: the next line   LEFT, RIGHT: < >"); at(FY + 11, 16); os("ENTER save   ESC cancel   TAB clear the line");
  for (i = 0; i < 7; i++) fline(i, i == 0);
  for (;;) {
    c = key(); n = strlen(fb_[f]); y = f;
    if (c == 27 || c == 0xFA) { xf(fb_); return; }
    if (c == 13) break;
    if (c == 0xB4) f = f < 6 ? f + 1 : 0;
    else if (c == 0xB0) f = f ? f - 1 : 6;
    else if (!fmx[f]) { i = f == 3 ? NK : NC; if (c == 0xBC || c == ' ') { if (++fk[f] == i) fk[f] = 0; } else if (c == 0xB8) fk[f] = fk[f] ? fk[f] - 1 : i - 1; }
    else if (c == 0xA4 || c == 8) { if (n) fb_[f][n - 1] = 0; }
    else if (c == 9 || c == 21) memset(fb_[f], 0, 30);
    else {
      if (c > 0x80 && c < 0xA0 && (i = acckey((u8)c, old == (u8)c && n ? (u8)fb_[f][n - 1] : 0)) != 0) { if (old == (u8)c && n) n--; old = (u8)c; }
      else { i = (u8)c; old = 0; if (i < 32 || i > 126) continue; if (f == 1 || f == 4) { if (!isdg(i)) continue; } }
      if (n < fmx[f]) { fb_[f][n] = (char)i; fb_[f][n + 1] = 0; }
    }
    if (y != f) { fline(y, 0); old = 0; }
    fline(f, 1);
  }
  memset(ra->ti, 0, RL - RS); strcpy(ra->ti, fb_[0]); ra->yr = (u16)atol_(fb_[1]); strcpy(ra->pu, fb_[2]); ra->ki = fk[3]; ra->pl = (u8)atol_(fb_[4]); ra->ct = fk[5]; strcpy(ra->no, fb_[6]); ra->fl = 2;
  gput();
  sb_init(&s); sb_s(&s, ra->nm); n = s.n + 1;
  for (i = 0; i < 7; i++) { sb_c(&s, '\t'); t = fmx[i] ? utfout(fb_[i]) : sdup(i == 3 ? kinds[fk[3]] : ctls[fk[5]]); sb_s(&s, t); xf(t); }
  u = sb_done(&s); relist("usr", u, n, 2, 60000); xf(u); xf(fb_);
}

/* what games.dat knows about a program: t (110 bytes) = title, publisher, year, kind, control, a line each. 1: nothing */
u8 BANKED(game_inf)(cc *nm, cc *dir, char *t) {
  Dbr *d; char y[6];
  if (dopen()) return 1;
  d = dull(nm) ? 0 : dfind(nm); if (!d && *dir && !dull(dir)) d = dfind(dir);
  if (d) { strcpy(t, d->ti); strcat(t, "\n"); strcat(t, d->pu); strcat(t, "\n"); yr(d->yr, y); strcat(t, y); strcat(t, "\n"); strcat(t, kinds[d->ki < NK ? d->ki : 0]); strcat(t, "\n"); strcat(t, ctls[d->ct < 3 ? d->ct : 0]); strcat(t, "\n"); }
  xf(dix); xf(dbf); fs_close((u8)dh); return !d;
}
i16 BANKED(c_games)(i16 n, char **v) {  /* games [-r] [directory ...] */
  i16 i = 1, c; u8 re = 0, y, k = 0, dirty; char *dirs, *t; u16 top, o; char b[13]; Sb s;
  if (!tty(0) || !tty(1)) { errs(v[0], 0, "needs the screen"); return 1; }
  gf = -1; ng = 0; gm = 0; gx = 0; gcur = 0; gpos = NOREC; gpg = 0; ga_on = 0;
  if (i < n && eq(v[i], "-r")) { re = 1; i++; }
  else if (i + 2 < n && eq(v[i], "-p")) { gpos = (u16)atol_(v[i + 1]); gpg = (u8)atol_(v[i + 2]); i += 3; }
  else if (i < n && v[i][0] == '-') { errs("usage", v[0], "[-r] [directory ...]"); return 2; }
  ra = xm(2 * sizeof(Rec) + sizeof(Grp)); rb = ra + 1; gr = (Grp *)(rb + 1); memset(gr, 0, sizeof(Grp)); gr->op[0] = gr->op[1] = 1; dirs = 0;
  if (i < n) { sb_init(&s); for (; i < n; i++) { t = fs_abs(v[i]); if (s.n) sb_c(&s, ' '); sb_s(&s, t); xf(t); } dirs = sb_done(&s); }
  if (!dirs && !re) { dirs = gload(); if (dirs) goto show; }
rescan:
  gpos = NOREC;
  if (!dirs) dirs = gdirs();
  if (strlen(dirs) > 238) { errs(v[0], 0, "too many directories"); goto err; }
  outs("Searching for programs in "); outs(dirs); outln(" (STOP ends it)");
  if (gscan(dirs)) { if (!gn) outln("No programs were found."); goto err; }
  xf(dirs); dirs = gload();
  if (!dirs) { errfs(v[0], "games.lst"); goto err; }
  guser();
show:
  gfav(); gr->nl = greads("rec", gr->lx, NL);
  gscr(1); b[0] = 0; k = 0;
  rows(); if (gn + gv <= GR) gall(1);                                   /* a short list is open */
  gcur = gpos < gn ? gshow(gpos, gpg) : 0;
  at(0, 1); ik(3); op(" Games", 19); os("SHIFT+up, down: a page   CTRL+up, down: first, last"); at(1, 1); os("   Name     Title                          Year Publisher         Place"); ik(1);
  gbar(b);                              /* the help first: the list needs its time, and with a key held down the bar waits */
  top = gcur > GR / 2 ? gcur - GR / 2 : 0; dirty = 1;
  for (;;) {
    if (gcur < top) { top = gcur; dirty = 1; }
    if (gcur >= top + GR) { top = gcur - GR + 1; dirty = 1; }
    if (dirty) { for (y = 0; y < GR; y++) { grow(top + y, 2 + y); of(); con_brk(); if (keysw) break; } dirty = y < GR; }
    con_brk(); if (!keysw) gbar(b);
    o = gcur; c = key(); rowat(gcur);
    if ((c == 13 || c == 0xF2) && ri != NOREC) {                        /* start: from its own directory */
      gpos = ri; gpg = rg; grd(ri, ra); gscr(0);
      t = gline(); relist("rec", t, 0, 1, NL + 10); xf(t);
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
    if (c == 0xF4 || c == 0xF6 || c == 0xA8) { k = 0; b[0] = 0; }
    if (c == 0xF4) { if (ri != NOREC) { grd(ri, ra); form(); dirty = 1; } continue; }
    if (c == 0xF7 && ri != NOREC) {
      grd(ri, ra);
      if (gpic(ra->dir, ra->nm)) { at(22, 1); ik(3); os(" No picture: put NAME.PIC into the directory pics (next to BASH.COM)"); eol(); key(); }
      gcur = o; continue;
    }
    if (c == 0xF6 || c == 0xA8) {                                       /* a favourite, or not any more */
      if (ri == NOREC) continue;
      grd(ri, ra); t = gline(); y = isfav(ri); if (y || gr->nf < NF) relist("fav", t, 0, y ? 0 : 2, 200); xf(t);
      gfav(); y = rg; o = ri; if (!gr->nf && !y) y = 2;
      if (rg) gcur = gshow(o, y); else rows();
      if (gcur >= gv) gcur = gv - 1;
      dirty = 1; continue;
    }
    if (c > 32 && c < 127) {
      if (k < 12) {
        b[k++] = lo((u8)c); b[k] = 0; o = gseek(b, ri == NOREC ? grec(rg, 0) : ri);
        if (o == gn) b[--k] = 0;
        else { c = gv; o = gshow(o, 2); if (gv != (u16)c) dirty = 1; c = gcur; gcur = o; o = c; }
      }
    } else {
      k = 0; b[0] = 0;
      if (c == 13 || c == 0xF2) { gr->op[rg] ^= 1; dirty = 1; }
      else if (c == 0xB8) { gcur = rowof(rg); if (gr->op[rg]) { gr->op[rg] = 0; dirty = 1; } }                  /* left: close */
      else if (c == 0xBC) { if (!gr->op[rg]) { gr->op[rg] = 1; dirty = 1; } else if (ri == NOREC) gcur++; }     /* right: open, then into it */
      else if (c == 0xF3) { for (y = 2; y < NG && !gr->op[y]; y++) ; gall(y == NG); gr->op[0] = gr->op[1] = 1; rows(); if (ri != NOREC && gr->op[rg]) gcur = gshow(ri, rg); else gcur = rowof(rg); dirty = 1; }
      else if (c == 0xB0) { if (gcur) gcur--; }
      else if (c == 0xB4) { if (gcur + 1 < gv) gcur++; }
      else if (c == 0xB1) gcur = gcur > GR ? gcur - GR : 0;
      else if (c == 0xB5) gcur = gcur + GR < gv ? gcur + GR : gv - 1;
      else if (c == 0xB2) gcur = 0;
      else if (c == 0xB6) gcur = gv - 1;
      else if (c == 0xF9) gcur = gcur ? 0 : gv - 1;     /* the button of the joystick held down */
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
#endif
