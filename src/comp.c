/* compose: writes music for the three voices of the Dave. The tune is a ProTracker 3 file (.pt3) with our own instruments and chords: play plays it, on
   other machines too. Only what was made here can be read back (the last four bytes tell that) */
#include "sh.h"
#ifdef HOST
i16 c_comp(i16 n, char **v) { (void)n; (void)v; return 0; }
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg, banklk; void hal_wait(void); void hal_meminfo(u8 *b);
u8 ply_on(u8 sg, u16 size); void ply_tick(u8 *lev); void ply_off(void); u8 ply_view(char *t); void ply_run(u8 sg, u16 size); void ply_pre(void);     /* (play.c) */
#define ob mc_ob
#define NP 24                           /* patterns; two more places: the last change, the copy */
#define PSZ 576                         /* 64 rows, 3 voices, 3 bytes: note (0 nothing, 1-96, 97 silence), instrument << 4 | volume, chord */
#define NO 96                           /* the order */
#define P_UNDO g->np
#define P_COPY (g->np + 1)
typedef struct { u8 n, iv, o; } Cell;
typedef struct {
  u8 np; u16 sb, lim, sv, st; u8 sg, eg, delay, npos, loop, rows, pos, ch, row, oct, ins, vol, orn, step, chg, cop, un, upat, solo; u8 ord[NO]; char title[33], file[72], s[82];
  u8 b[64], bn, ty, view, prow, ppos, ptk, playing, lev[3], olev[3], rot; u16 ba, end; Cell c[3]; u8 undo[5]; u8 pl[NO + 2], npl, ln;
} Sng;
static Sng *g; static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static void num(u8 v) { if (v > 99) { oc('0' + v / 100); v %= 100; } oc('0' + v / 10); oc('0' + v % 10); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
#define NI 12
#define NC 10
static cc *const in_[NI] = { "Lead", "Flute", "Pluck", "Organ", "Bass", "Soft bass", "Bass drum", "Snare", "Hi-hat", "Bell", "Laser", "Wind" };
static cc *const cn[NC] = { "-", "major", "minor", "octave", "fourth", "seventh", "minor 7th", "fifth", "echo", "trill" };
/* the instruments: loop, length, then for every 50th of a second: b0, b1 (see step() in play.c), the change of the period */
#define T(v) 1, 0x80 | (v), 0, 0
#define TD(v, d) 1, 0x80 | (v), (u8)(d), (u8)((u16)(d) >> 8)
#define ND(n, v) 1 | (n) << 1, 0x10 | (v), 0, 0
#define NT(n, v, d) 1 | (n) << 1, (v), (u8)(d), (u8)((d) >> 8)
static const u8 smp[] = {
  4, 12, T(15), T(14), T(13), T(12), TD(11, 1), TD(11, 2), TD(11, 1), T(11), TD(11, -1), TD(11, -2), TD(11, -1), T(11),
  5, 9, T(6), T(9), T(11), T(12), T(12), TD(12, 1), TD(12, 1), T(12), T(12),
  11, 12, T(14), T(13), T(12), T(10), T(9), T(8), T(6), T(5), T(4), T(3), T(2), T(0),
  1, 3, T(12), T(12), T(11),
  5, 6, T(15), T(15), T(14), T(13), T(12), T(11),
  7, 8, T(13), T(12), T(11), T(10), T(8), T(6), T(4), T(3),
  6, 7, TD(15, 200), TD(15, 500), TD(14, 900), TD(12, 1400), TD(9, 1900), TD(5, 2400), T(0),
  7, 8, NT(6, 15, 100), ND(8, 14), ND(9, 12), ND(10, 10), ND(11, 7), ND(12, 4), ND(12, 2), T(0),
  3, 4, ND(1, 9), ND(1, 5), ND(1, 2), T(0),
  19, 20, T(15), T(13), T(11), T(12), T(10), T(8), T(9), T(8), T(6), T(7), T(6), T(5), T(5), T(4), T(4), T(3), T(2), T(2), T(1), T(0),
  15, 16, TD(15, 0), TD(15, 20), TD(14, 45), TD(14, 75), TD(13, 110), TD(12, 150), TD(11, 200), TD(10, 260), TD(9, 330), TD(8, 410), TD(7, 500), TD(6, 600), TD(5, 710), TD(4, 830), TD(2, 960), T(0),
  0, 16, ND(20, 3), ND(18, 4), ND(16, 5), ND(14, 6), ND(12, 7), ND(10, 8), ND(9, 9), ND(8, 9), ND(8, 9), ND(9, 9), ND(10, 8), ND(12, 7), ND(14, 6), ND(16, 5), ND(18, 4), ND(20, 4)
};
static const u8 orn[] = { 0, 1, 0, 0, 3, 0, 4, 7, 0, 3, 0, 3, 7, 0, 2, 0, 12, 0, 2, 0, 5, 0, 4, 0, 4, 7, 10, 0, 4, 0, 3, 7, 10, 0, 2, 0, 7, 0, 6, 0, 0, 0, 0xF4, 0xF4, 0xF4, 0, 8, 0, 0, 0, 0, 2, 2, 2, 2 };
/* ---- the cells */
static void rd(u8 p, u8 r) { far_rd(g->sg, g->sb + p * PSZ + r * 9, g->c, 9); }
static void wrt(u8 p, u8 r) { far_wr(g->sg, g->sb + p * PSZ + r * 9, g->c, 9); }
static void cpp(u8 to, u8 from) { u8 r; for (r = 0; r < 64; r++) { if (!(r & 7)) con_brk(); rd(from, r); wrt(to, r); } }
static u8 pat(void) { return g->ord[g->pos]; }
/* ---- the tune -> PT3 in the segment eg */
static void fl(void) { far_wr(g->eg, g->ba, g->b, g->bn); g->ba += g->bn; g->bn = 0; }
static void pb_(u8 v) { if (g->ba + g->bn > g->lim) return; g->b[g->bn++] = v; if (g->bn == 64) { fl(); con_brk(); } }
static u16 here(void) { return g->ba + g->bn; }
static void pw(u16 a, u16 v) { fl(); far_wr(g->eg, a, &v, 2); }
static void voice(u8 p, u8 ch, u8 r0) { /* a voice of a pattern from the row r0 on */
  u8 r, gap, last = 0, n0 = g->rows; Cell *c = g->c + ch, k;
  for (r = r0; r < n0; r++) { rd(p, r); if (c->n || c->iv || c->o) break; }
  if (g->solo) { if (ch == g->ch) { pb_(0xB1); pb_(16); r = g->row; } else { pb_(0xB1); pb_(16); pb_(0xD0); pb_(0); return; } rd(p, r); n0 = r + 1; last = 1; }
  if (r != r0 && !g->solo) { gap = r - r0; pb_(0xB1); pb_(gap); pb_(0xD0); last = gap; }
  while (r < n0) {
    rd(p, r); k = *c; for (gap = 1; r + gap < n0; gap++) { rd(p, r + gap); if (c->n || c->iv || c->o) break; }
    if (gap != last) { pb_(0xB1); pb_(gap); last = gap; }
    if (k.n && k.n < 97 && k.iv >> 4) pb_(0xD0 + (k.iv >> 4)); if (k.n && k.n < 97) pb_(0x40 + k.o); if (k.iv & 15) pb_(0xC0 + (k.iv & 15));
    pb_(!k.n ? 0xD0 : k.n == 97 ? 0xC0 : 0x4F + k.n); r += gap;
  }
  pb_(0);
}
static void tail(void) {                /* the instruments and the chords */
  const u8 *q; u8 i, j; u16 x;
  for (q = smp, i = 0; i < 32; i++) {
    con_brk(); x = here(); if (i && i <= NI) { pw(105 + i * 2, x); if (i == 1) pw(105, x); j = 2 + q[1] * 4; while (j--) pb_(*q++); } else if (i > NI) pw(105 + i * 2, g->end); if (i == 1) g->end = x;
  }
  for (q = orn, i = 0; i < 16; i++) { x = here(); if (i < NC) { pw(169 + i * 2, x); if (!i) g->end = x; j = 2 + q[1]; while (j--) pb_(*q++); } else pw(169 + i * 2, g->end); }
}
static void encode(u8 r0) {             /* the order: g->pl; r0: the first one begins in this row (only its first time) */
  static const char hd[] = "ProTracker 3.5 compilation of "; u8 i, j, n = 0; u16 t, x; u8 map[NP];
  if (g->solo && g->sv) { g->ba = g->sv; g->bn = 0; t = g->st; goto sl; }     /* one note: only the pattern is new */
  g->sv = 0;
  g->ba = 0; g->bn = 0; memset(map, 255, NP);
  for (i = 0; i < 30; i++) pb_(hd[i]);
  for (i = 0; i < 32; i++) pb_(i < strlen(g->title) ? g->title[i] : ' ');
  { static const char by[] = " by EPBASH compose                    "; for (i = 0; i < 37; i++) pb_(by[i]); }
  pb_(0); pb_(g->delay); pb_(g->npl); pb_(g->ln); pb_(0); pb_(0); for (i = 0; i < 96; i++) pb_(0);
  for (i = 0; i < g->npl; i++) { j = g->pl[i]; if (!i && r0) { n = 1; pb_(0); continue; } if (map[j] == 255) map[j] = n++; pb_(map[j] * 3); }
  pb_(255); t = here(); pw(103, t); for (i = 0; i < n; i++) for (j = 0; j < 6; j++) pb_(0);
  if (g->solo) { tail(); g->sv = here(); g->st = t; sl: for (i = 0; i < 3; i++, t += 2) { x = here(); pw(t, x); voice(g->pl[0], i, 0); } fl(); g->end = g->ba; return; }
  if (r0) for (i = 0; i < 3; i++, t += 2) { x = here(); pw(t, x); voice(g->pl[0], i, r0); }
  for (n = r0 ? 1 : 0; ; n++) {
    for (j = 0; j < NP && map[j] != n; j++) ;
    if (j == NP) break;
    for (i = 0; i < 3; i++, t += 2) { x = here(); pw(t, x); voice(j, i, 0); }
  }
  tail();
  { static const char mk[] = "EPCO"; for (i = 0; i < 4; i++) pb_(mk[i]); } fl(); g->end = g->ba;
}
static void whole(void) { memcpy(g->pl, g->ord, g->npos); g->npl = g->npos; g->ln = g->loop; }
static u8 gb(u16 a) { u8 v; far_rd(g->eg, a & 0x3FFF, &v, 1); return v; }
static u16 gw(u16 a) { u16 v; far_rd(g->eg, a & 0x3FFF, &v, 2); return v; }
static u8 decode(u16 size) {            /* 1: it was not made here */
  u8 i, r, p, np = 0, b, sk; u16 a, t; Cell k;
  g->s[4] = 0; far_rd(g->eg, size - 4, g->s, 4); if (!eq(g->s, "EPCO") || size < 300) return 1;
  far_rd(g->eg, 30, g->title, 32); g->title[32] = 0; for (i = 32; i && g->title[i - 1] == ' '; i--) g->title[i - 1] = 0;
  g->delay = gb(100); g->npos = gb(101); g->loop = gb(102); if (!g->npos || g->npos > NO) return 1;
  for (i = 0; i < g->npos; i++) { p = gb(201 + i) / 3; if (p >= g->np) return 1; g->ord[i] = p; if (p >= np) np = p + 1; }
  t = gw(103); g->rows = 0;
  for (p = 0; p < np; p++) for (i = 0; i < 3; i++) {
    a = gw(t); t += 2; sk = 1;
    for (r = 0; r < 64; ) {
      memset(&k, 0, 3); b = gb(a); if (!b) break;
      for (;;) {
        b = gb(a++);
        if (b == 0xB1) sk = gb(a++); else if (b > 0xD0) k.iv |= (b - 0xD0) << 4; else if (b == 0xD0) break; else if (b > 0xC0) k.iv |= b - 0xC0;
        else if (b == 0xC0) { k.n = 97; break; } else if (b >= 0x50 && b < 0xB0) { k.n = b - 0x4F; break; } else if (b >= 0x40 && b < 0x50) k.o = b & 15; else return 1;
      }
      if (!sk || (k.n < 97 && k.n && k.iv >> 4 > NI)) return 1;
      rd(p, r); g->c[i] = k; wrt(p, r); r += sk;
    }
    if (r > g->rows) g->rows = r;       /* (the same everywhere) */
  }
  return g->rows > 64 || !g->rows;
}
static void clr(u8 p) { u8 r; memset(g->c, 0, 9); for (r = 0; r < 64; r++) wrt(p, r); }
static void new_(void) { u8 p; for (p = 0; p < g->np + 2; p++) clr(p); g->delay = 6; g->npos = 1; g->loop = 0; g->rows = 64; g->ord[0] = 0; g->pos = g->row = g->ch = 0; g->un = 0; g->chg = 0; g->title[0] = 0; }
/* ---- the screen */
static const char nn[] = "C-C#D-D#E-F-F#G-G#A-A#B-";
static void cell(Cell *c, u8 hot) {
  if (!c->n && !c->iv && !c->o) { ik(hot ? 5 : 1); if (on > 106) of(); memcpy(ob + on, " --- . . . ", 11); on += 11; return; }    /* most of them are empty */
  ik(hot ? 5 : c->n == 97 ? 3 : c->n ? 1 : 1); oc(' ');
  if (!c->n) os("---"); else if (c->n == 97) os("OFF"); else { u8 k = c->n - 1, o = 1; while (k > 11) { k -= 12; o++; } oc(nn[k * 2]); oc(nn[k * 2 + 1]); oc('0' + o); }
  oc(' '); if (c->iv >> 4) { u8 k = c->iv >> 4; if (!hot) ik(7); oc(k > 9 ? k + 55 : k + '0'); } else oc('.');
  oc(' '); if (c->o) { if (!hot) ik(3); oc('0' + c->o); } else { if (!hot) ik(1); oc('.'); }
  oc(' '); { u8 k = c->iv & 15; if (!hot) ik(1); oc(k ? k > 9 ? k + 55 : k + '0' : '.'); } oc(' ');
}
static void line(u8 r, u8 cur) {        /* a row; cur: 1 the cursor is there, 2 it is played now */
  u8 i; at(3 + (r & 15), 0);
  if (r >= g->rows) { ik(1); rep(' ', 42); of(); return; }
  rd(pat(), r); ik(cur == 2 ? 5 : r & 3 ? 1 : 3); oc(' '); num(r); oc(' '); ik(1); oc(B_V);
  for (i = 0; i < 3; i++) { cell(g->c + i, cur == 2 || (cur && i == g->ch)); ik(1); oc(B_V); }
  of();
}
static void grid(void) { u8 r, a = g->row & 0x30; for (r = a; r < a + 16; r++) { line(r, r == g->row); con_brk(); if (keysw && !g->playing) { g->view = 1; return; } } g->view = 0; }
static void head(void) {
  li = 0; at(0, 0); ik(5); op(" compose", 10); op(g->file[0] ? basen(g->file) : "(no name)", 14); op(g->title, 33); os(g->chg ? " not saved" : "          "); rep(' ', 12); of();
  at(1, 0); ik(3); os("     "); os("Voice A     Voice B     Voice C      "); of();
}
static void side(void) {
  u8 i, k = g->pos > 9 ? g->pos - 9 : 0;
  at(3, 46); ik(3); os("Position "); ik(1); num(g->pos + 1); oc('/'); num(g->npos); ik(3); os("  Pattern "); ik(1); num(pat() + 1); os("  "); 
  at(4, 46); for (i = 0; i < 10; i++, k++) { ik(k == g->pos ? 5 : 1); if (k < g->npos) { num(g->ord[k] + 1); } else os("  "); ik(3); oc(k < g->npos && k == g->loop ? '<' : ' '); }
  at(6, 46); ik(3); os("Speed "); ik(1); num(g->delay); ik(3); os("  Rows "); ik(1); num(g->rows); ik(3); os("  Step "); ik(1); oc('0' + g->step);
  at(8, 46); ik(3); os("Octave     "); ik(1); oc('0' + g->oct);
  at(9, 46); ik(3); os("Instrument "); ik(7); oc(g->ins > 9 ? g->ins + 55 : g->ins + '0'); ik(1); oc(' '); op(in_[g->ins - 1], 12);
  at(10, 46); ik(3); os("Chord      "); oc('0' + g->orn); ik(1); oc(' '); op(cn[g->orn], 12);
  at(11, 46); ik(3); os("Volume     "); ik(1); num(g->vol); oc(' '); of();
}
static void keysh(void) {
  li = 0; at(13, 46); ik(7); os(" 2 3   5 6 7      S D   G H J"); at(14, 46); os("Q W E R T "); oc((char)pkey('y') - 32); os(" U    "); oc((char)pkey('z') - 32); os(" X C V B N M"); at(15, 46); ik(1); os("C D E F G A B +1 C D E F G A B");
  at(17, 46); ik(1); os("SPACE this pattern  ENTER the tune"); at(18, 46); os("A silence   DEL empty   , . octave");
  at(20, 0); ik(1); os(" I O K instrument, chord, volume (SHIFT: back)   < > position   P other pattern "); at(21, 0); os(" F position in, SHIFT-F out   8 copy  9 put  0 clear  + - higher, lower   4 step"); 
  at(23, 0); { cc *s = "\0011\005Help \001 2\005Save \001 3\005Slower\001 4\005Faster\001 5\005Rows \001 6\005Loop \001 7\005Title\001 8\005Undo \001 S-F1\005New \001 ESC\005Quit \001"; for (; *s; s++) if (*s < 8) ik(*s); else oc(*s); } oc(25); of();
}
static void all_(void) { li = 0; head(); side(); keysh(); grid(); }
static void msg(cc *m) { li = 0; at(22, 0); ik(3); op(m, 78); of(); }
static u8 ask(cc *q, char *b, u8 max) { /* 1: ESC */
  u8 n = strlen(b); i16 c;
  for (;;) {
    b[n] = 0; li = 0; at(22, 0); ik(3); os(q); ik(1); { u8 l = strlen(q), k = n > 76 - l ? n - (76 - l) : 0; op(b + k, n - k); ik(5); oc(' '); ik(1); rep(' ', 77 - l - (n - k)); }
    c = key();
    if (c == 13 || c == 27) { msg(""); return c == 27; }
    if (c == 0xA4 || c == 8) { if (n) n--; } else if (c >= 32 && c < 127 && n < max) b[n++] = (char)c;
  }
}
/* ---- hearing it */
static void bars(void) {                /* one voice at a time: how loud it is */
  u8 v = g->rot, l = g->lev[v] >> 3; if (++g->rot == 3) g->rot = 0;
  if (l > 8) l = 8; if (l == g->olev[v]) return; g->olev[v] = l;
  at(2, 5 + v * 12); ik(7); { u8 i; for (i = 0; i < 9; i++) oc(i < l ? '=' : ' '); } of();
}
__sfr __at (0xA0) P_TL; __sfr __at (0xA1) P_TH; __sfr __at (0xA8) P_LV; __sfr __at (0xAC) P_RV;
static void beep(u8 n) {                /* at 128 KB there is no room for the player beside us: the note is a plain tone */
  static const u16 bt[12] = { 3526, 3326, 3141, 2963, 2798, 2640, 2493, 2353, 2220, 2095, 1978, 1867 }; u8 i = 0, o = 0; u16 t;
  while (n > 11) { n -= 12; o++; } t = bt[n] >> o;
  for (; i < 9; i++) { hal_wait(); P_TL = (u8)t; P_TH = t >> 8; P_LV = P_RV = 40; con_brk(); if (i > 3 && keysw) break; }
  P_LV = P_RV = 0;
}
static void play_(u8 what, u8 r0) {     /* 0 this pattern again and again from the row r0 on, 1 the tune from here, 2 only the note under the cursor */
  u8 i, r = r0, t = 0, or_ = g->row, op_ = g->pos, dv = 0, dr = 0, lt = r0, nx = 1; i16 c;
  if (what == 2 && g->sb) { rd(pat(), g->row); beep(g->c[g->ch].n - 1); return; }
  if (what != 1) { g->pl[0] = g->pl[1] = pat(); g->npl = r0 ? 2 : 1; g->ln = r0 ? 1 : 0; }
  else { for (i = 0; i < g->npos; i++) g->pl[i] = g->ord[(u8)(g->pos + i) >= g->npos ? g->pos + i - g->npos : g->pos + i]; g->npl = g->npos; g->ln = 0; }
  if (what == 2) { g->solo = 1; g->npl = 1; g->ln = 0; } else msg("Just a moment...");
  encode(what == 2 ? 0 : r0); g->solo = 0;
  if (g->end >= g->lim) { msg("The tune is too long for the memory"); return; }
  if (g->sb) { msg("SPACE stops the tune"); ply_run(g->eg, g->end); msg(""); return; }
  banklk = 19; if (ply_on(g->eg, g->end)) { banklk = 0; return; }
  if (what == 2) {
    for (i = 0; i < 25 && !intr; i++) { ply_tick(g->lev); con_brk(); if (i > 5 && keysw) break; }
    ply_off(); banklk = 0; return;
  }
  msg(what ? "The tune: SPACE stops, V colours" : "This pattern: SPACE stops, V colours"); g->playing = 1;
  for (;;) {
    ply_tick(g->lev);                   /* (the first call begins the row r) */
    if (!t) {
      if (nx > 1) { if (++g->pos >= g->npos) g->pos = 0; }
      if (!dv) { if (nx || (lt & 0x30) != (r & 0x30)) dr = 0; else if (lt != r) line(lt, 0); line(r, 2); }
      nx = 0; lt = g->row = r; if (++r >= g->rows) { r = 0; if (what) nx = 2; }
    } else if (!dv) {
      if (dr < 16) { u8 q = (lt & 0x30) + dr++; line(q, q == lt ? 2 : 0); if (dr == 16 && what) side(); }
      else bars();
    }
    if (++t >= g->delay) t = 0;
    c = con_poll(); if (intr) { intr = 0; break; }
    if (c == 'v' || c == 'V') { con_flush(); strcpy(g->s, g->title[0] ? g->title : "compose"); dv = ply_view(g->s); if (!dv) { li = 0; mc_scr(1); all_(); msg("SPACE stops, V colours"); } }
    else if (c == ' ' || c == 27 || c == 13) break;
  }
  ply_off(); banklk = 0; g->playing = 0; if (!what) { g->row = or_; g->pos = op_; }
  if (dv) mc_scr(1);
  memset(g->olev, 255, 3); memset(g->lev, 0, 3); g->rot = 0; all_(); for (i = 0; i < 3; i++) bars(); msg("");
}
/* ---- files */
static u8 sure(cc *q);
static u8 save(u8 as) {                 /* 1: not saved */
  char *d, *t; i16 h; u8 r;
  if (as || !g->file[0]) { if (as) g->file[0] = 0; if (ask("File name: ", g->file, 60) || !g->file[0]) { g->file[0] = 0; return 1; } if (!strchr(basen(g->file), '.')) strcat(g->file, ".pt3"); }
  if (newdir(g->file, 2) && (sure("No such directory. Make it? (Y/N)") != 1 || newdir(g->file, 3))) return 1;
  msg("Saving..."); whole(); encode(0); if (g->end >= g->lim) { msg("The tune is too long"); return 1; }
  d = sdup(g->file); *((char *)basen(d)) = 0; t = *d ? joinpath(d, "comp0.tmp") : sdup("comp0.tmp"); xf(d);       /* (the old one stays until the new one is ready) */
  h = fs_open(t, 1); if (h < 0) { xf(t); msg("Cannot write it"); return 1; }
  fs_seg = g->eg; r = fs_write((u8)h, (void *)0x4000, g->end) != (i16)g->end; fs_seg = 0; if (fs_close((u8)h)) r = 1;
  if (r) { fs_unlink(t); xf(t); msg("Write error (disk full?)"); return 1; }
  fs_unlink(g->file); d = sdup(basen(g->file)); r = fs_rename(t, d); xf(d); xf(t); if (r) { msg("Bad name: it is in comp0.tmp"); return 1; }
  g->chg = 0; head(); msg("Saved"); return 0;
}
static u8 load(void) {                  /* 0 ok, 1 it is not there, 2 not ours */
  i16 h = fs_open(g->file, 0), k; if (h < 0) return 1;
  g->sv = 0; fs_seg = g->eg; k = fs_read((u8)h, (void *)0x4000, g->lim + 1); fs_seg = 0; fs_close((u8)h);
  if (k < 300 || k > (i16)g->lim || decode(k)) return 2;
  g->chg = 0; return 0;
}
/* ---- the keys */
static void mark(void) { g->upat = pat(); cpp(P_UNDO, g->upat); g->un = 1; if (!g->chg) { g->chg = 1; head(); } }
static void go(u8 r) { u8 o = g->row; g->row = r; if ((o ^ r) & 0x30 || g->view) grid(); else { line(o, 0); line(r, 1); } }
static void down(void) { if (g->step) go((u8)(g->row + g->step) % g->rows); else line(g->row, 1); }
static void trans(i8 d) {
  u8 r, k; mark();
  for (r = 0; r < g->rows; r++) { if (!(r & 7)) con_brk(); rd(pat(), r); k = g->c[g->ch].n; if (k && k < 97) { k += d; if (k && k < 97) { g->c[g->ch].n = k; wrt(pat(), r); } } }
  grid();
}
static u8 sure(cc *q) { i16 c; msg(q); do c = lo((u8)key()); while (c != 'y' && c != 'i' && c != 'n' && c != 27); msg(""); return c == 27 ? 2 : c != 'n'; }
static void help(void) {
  mc_scr(0); outs("\033[2J\033[H\033[36mcompose: music for the three voices of the Dave\033[0m\n"
    " The tune is a list of positions, each of them plays a pattern of 16-64 rows.\n"
    " A cell:  C#4 1 2 F  = note, instrument, chord, volume (F is the loudest)\n\n"
    " Two lower rows of keys: an octave of the piano, upper two: the next\n"
    " , .   octave                I O K  instrument, chord, volume (SHIFT: back)\n"
    " A     silence               DEL    empties the cell\n"
    " 4     how many rows a note steps down\n"
    " arrows, TAB                 SHIFT+UP DOWN  16 rows    CTRL+UP DOWN  the ends\n\n"
    " SPACE this pattern from the cursor on      ENTER  the tune from this position\n"
    " < >   other position        P  another pattern here (SHIFT-P back)\n"
    " F     a new position after this one with an empty pattern, SHIFT-F takes it out\n"
    " F6    at its end the tune goes on from here\n"
    " 8 9 0 the pattern is copied, put down, emptied\n"
    " + -   the notes of this voice higher, lower\n\n"
    " F2 save   F3 F4 slower, faster (6 is usual)   F5 rows (48: a waltz)   F7 title\n"
    " F8 takes the last change back   S-F1 a new tune   ESC end\n"
    " play -v tune.pt3 shows it with the colours.\n");
  con_flush(); key(); mc_scr(1); all_();
}
i16 BANKED(c_comp)(i16 n, char **v) {   /* compose [tune.pt3] */
  static const char nk[] = "zsxdcvgbhnjmq2w3er5t6y7u"; i16 c; u8 i, r = 0; char *q; Str *hs;
  if (n > 2 || (n == 2 && v[1][0] == '-')) { errs("usage", v[0], "[tune.pt3]"); return 2; }
  if (!tty(1) || !tty(0)) { errs(v[0], 0, "needs the screen"); return 1; }
  if (heap_big() < 2000) { errs(v[0], 0, "out of memory"); return 1; }
  g = xm(sizeof(Sng)); memset(g, 0, sizeof(Sng)); hs = str_mem(); hs->segs = xm(2); on = 0;
  { u8 *b = (u8 *)g->s; hal_meminfo(b); c = b[5] > 12; }
  for (i = 0; i < 2; i++) { u8 s = (u8)seg_get(); if (!s && (!i || c)) s = seg_force(); if (!s) break; hs->segs[hs->nseg++] = s; }
  if (!i) { errs(v[0], 0, "out of memory"); str_close(hs); xf(g); return 1; }
  g->sg = g->eg = hs->segs[0]; g->np = NP; g->lim = 16300;
  if (i == 2) g->eg = hs->segs[1]; else { g->np = 10; g->lim = 9400; g->sb = 16384 - 12 * PSZ; }        /* at 128 KB everything is in one segment */
  new_(); g->oct = 3; g->ins = 1; g->vol = 15; g->step = 1; memset(g->olev, 255, 3);
  if (n == 2) {
    if (strlen(v[1]) > 60) i = 2; else { strcpy(g->file, v[1]); if (!strchr(basen(g->file), '.')) strcat(g->file, ".pt3"); i = load(); }
    if (i == 2) { errs(v[0], v[1], "not made with compose (play plays it), or too long for 128 KB"); str_close(hs); xf(g); return 1; }
  }
  mc_scr(1); all_(); if (!g->sb) ply_pre(); msg(n == 2 && i ? "A new tune. F1: help" : "F1: help");
  for (;;) {
    if (g->view) { con_brk(); if (!keysw) grid(); }
    c = pkey(key()); con_brk();
    if (c > 32 && c < 127 && (q = strchr(nk, (char)c)) != 0) {
      i = (g->oct - 1) * 12 + (u8)(q - nk) + 1; if (i > 96) continue;
      mark(); rd(pat(), g->row); g->c[g->ch].n = i; g->c[g->ch].iv = g->ins << 4 | g->vol; g->c[g->ch].o = g->orn; wrt(pat(), g->row); line(g->row, 1); play_(2, 0); down(); continue;
    }
    switch (c) {
    case 0xB0: go(g->row ? g->row - 1 : g->rows - 1); break;
    case 0xB4: go(g->row + 1 < g->rows ? g->row + 1 : 0); break;
    case 0xB1: go(g->row > 15 ? g->row - 16 : 0); break;
    case 0xB5: go(g->row + 16 < g->rows ? g->row + 16 : g->rows - 1); break;
    case 0xB2: go(0); break;
    case 0xB6: go(g->rows - 1); break;
    case 0xB8: g->ch = g->ch ? g->ch - 1 : 2; line(g->row, 1); break;
    case 0xBC: case 9: if (++g->ch == 3) g->ch = 0; line(g->row, 1); break;
    case 'a': case '1': mark(); rd(pat(), g->row); memset(g->c + g->ch, 0, 3); g->c[g->ch].n = 97; wrt(pat(), g->row); down(); break;
    case 0xA4: case 8: if (g->row) go(g->row - 1);
    case 0xA0: mark(); rd(pat(), g->row); memset(g->c + g->ch, 0, 3); wrt(pat(), g->row); if (c == 0xA0) down(); else line(g->row, 1); break;
    case ',': if (g->oct > 1) g->oct--; side(); break;
    case '.': if (g->oct < 7) g->oct++; side(); break;
    case 'i': if (++g->ins > NI) g->ins = 1; side(); break;
    case 'I': if (!--g->ins) g->ins = NI; side(); break;
    case 'o': if (++g->orn == NC) g->orn = 0; side(); break;
    case 'O': g->orn = g->orn ? g->orn - 1 : NC - 1; side(); break;
    case 'k': if (++g->vol > 15) g->vol = 1; side(); break;
    case 'K': if (!--g->vol) g->vol = 15; side(); break;
    case '4': g->step = g->step == 8 ? 0 : g->step ? g->step << 1 : 1; side(); break;
    case '<': case '[': if (g->pos) { g->pos--; side(); grid(); } break;
    case '>': case ']': if (g->pos + 1 < g->npos) { g->pos++; side(); grid(); } break;
    case 'p': i = pat() + 1; if (i == g->np) i = 0; goto np;
    case 'P': i = pat(); i = i ? i - 1 : g->np - 1;
    np: g->ord[g->pos] = i; g->chg = 1; side(); grid(); break;
    case 'f': if (g->npos < NO) { for (i = g->npos; i > g->pos + 1; i--) g->ord[i] = g->ord[i - 1]; g->npos++; g->pos++; for (i = 0, r = 0; i < g->npos; i++) if (i != g->pos && g->ord[i] >= r) r = g->ord[i] + 1; g->ord[g->pos] = r < g->np ? r : 0; if (g->loop >= g->pos) g->loop++; g->chg = 1; g->row = 0; side(); grid(); } break;     /* a pattern that is not used yet */
    case 'F': if (g->npos > 1) { for (i = g->pos; i + 1 < g->npos; i++) g->ord[i] = g->ord[i + 1]; g->npos--; if (g->pos >= g->npos) g->pos--; if (g->loop >= g->npos) g->loop = 0; g->chg = 1; side(); grid(); } break;
    case 'l': case 'L': case 0xF6: g->loop = g->pos; g->chg = 1; side(); break;
    case '8': cpp(P_COPY, pat()); g->cop = 1; msg("The pattern is copied: 9 puts it down"); break;
    case '9': if (!g->cop) { msg("Nothing was copied yet (8)"); break; } mark(); cpp(pat(), P_COPY); grid(); break;
    case '0': mark(); clr(pat()); grid(); break;
    case '+': trans(1); break;
    case '-': trans(-1); break;
    case ' ': play_(0, g->row); break;
    case 13: g->row = 0; play_(1, 0); break;
    case 0xF1: help(); break;
    case 0xF2: save(0); break;
    case 0xF3: if (g->delay < 20) { g->delay++; g->chg = 1; } side(); break;
    case 0xF4: if (g->delay > 2) { g->delay--; g->chg = 1; } side(); break;
    case 0xF5: g->rows = g->rows > 16 ? g->rows - 16 : 64; if (g->row >= g->rows) g->row = 0; g->chg = 1; side(); grid(); break;
    case 0xF7: case 'T': { char *b = xm(34); strcpy(b, g->title); if (!ask("The title of the tune: ", b, 32)) { strcpy(g->title, b); g->chg = 1; } xf(b); head(); } break;
    case 0xF8: if (g->un) { i = g->upat; { u8 k; Cell s[3]; for (k = 0; k < 64; k++) { if (!(k & 7)) con_brk(); rd(i, k); memcpy(s, g->c, 9); rd(P_UNDO, k); wrt(i, k); memcpy(g->c, s, 9); wrt(P_UNDO, k); } } if (pat() == i) grid(); } break;
    case 0xF9: i = g->chg ? sure("A new tune: the old one is not saved. Go on? (Y/N)") : 1; if (i == 1) { new_(); g->file[0] = 0; all_(); } break;
    case 27: case 0xFA: i = g->chg ? sure("Save the tune? (Y/N, ESC: goes on)") : 0; if (i == 2) break; if (i && save(0)) break; goto out;
    }
  }
out:
  mc_scr(0); str_close(hs); xf(g); con_x = 0; return 0;
}
#endif
