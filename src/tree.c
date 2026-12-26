/* mc, Ctrl-K: the directories and files of the drive as a tree in the active panel; F2, c: the colours of mc (kept in mc.ini) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#define ob mc_ob
#define W 38
__sfr __at (0xB1) P_B1;
typedef struct { u8 k; char nm[13]; u8 dep, op; u32 z; u16 t, d; } Te;    /* k (first, with the name after it: ixsort) 2: a directory, 3: a file */
#define TZ sizeof(Te)
typedef struct { u8 seg, x, full; char *mem; u16 cap, n, cur, top; Te e, f; char path[100]; } Tr;
static Tr *w; static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 n) { for (; n && *s; n--) oc(*s++); for (; n; n--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static void get(u16 i, Te *e) { if (w->seg) far_rd(w->seg, i * TZ, e, TZ); else memcpy(e, w->mem + i * TZ, TZ); }
static void put(u16 i, Te *e) { if (w->seg) far_wr(w->seg, i * TZ, e, TZ); else memcpy(w->mem + i * TZ, e, TZ); }
static void shift(u16 to, u16 from, u16 n) {    /* n entries to another place. The core is away meanwhile: only this loop */
  u8 *d = w->seg ? (u8 *)0x4000 : (u8 *)w->mem, *s = d + from * TZ, p1 = P_B1, sg = w->seg, down = to < from; u16 k = n * TZ;
  d += to * TZ; if (!down) { d += k; s += k; }
  if (!k) return;
  if (sg) P_B1 = sg;
  if (down) do *d++ = *s++; while (--k); else do *--d = *--s; while (--k);
  P_B1 = p1;
}
/* the path of the entry i: the last ones before it with a smaller depth are above it */
static void path(u16 i) {
  u16 a[12]; u8 n = 0, d; char *p = w->path;
  get(i, &w->f); d = w->f.dep; a[0] = i; 
  while (d) { i--; get(i, &w->f); if (w->f.dep < d) { d--; a[++n] = i; } }
  *p = 0;
  for (;;) { get(a[n], &w->f); if (*p && p[strlen(p) - 1] != '/') strcat(p, "/"); strcat(p, w->f.nm); if (!n--) return; }
}
static u8 opn(u16 i) {                  /* reads the directory i and puts its names behind it. 1: it can't be done */
  Dir *d; Ent *e; u16 m = 0, j, *ix; u8 dep; Te *f = &w->f;
  get(i, f); if (f->k != 2 || f->op || f->dep > 9) return 1;
  dep = f->dep + 1; path(i);
  at(20, w->x + 1); li = 0; ik(3); op(" Reading...", W); of();
  d = xm(sizeof(Dir)); e = xm(sizeof(Ent));
  if (fs_opendir(d, w->path)) { xf(d); xf(e); return 1; }
  while (fs_readdir(d, e)) {
    if (e->name[0] == '.') continue;
    if (w->n + m + m + 2 > w->cap) { w->full = 1; break; }
    f->k = e->attr & A_DIR ? 2 : 3; memset(f->nm, 0, 13); strcpy(f->nm, e->name); f->dep = dep; f->op = 0; f->z = e->size; f->t = e->time; f->d = e->date;
    m++; put(w->cap - m, f);
  }
  xf(d); xf(e);
  ix = xm(m * 2 + 2); for (j = 0; j < m; j++) ix[j] = (w->cap - 1 - j) * TZ;
  if (m) ixsort(w->seg, w->seg ? (char *)0x8000 : w->mem, ix, m);
  get(i, f); f->op = 1; put(i, f); i++;
  shift(i + m, i, w->n - i); w->n += m;
  for (j = 0; j < m; j++, i++) { get(ix[j] / TZ, f); put(i, f); }
  xf(ix); return 0;
}
static void clos(u16 i) {
  u16 j = i + 1; u8 d;
  get(i, &w->f); d = w->f.dep; w->f.op = 0; put(i, &w->f);
  for (; j < w->n; j++) { get(j, &w->f); if (w->f.dep <= d) break; }
  shift(i + 1, j, w->n - j); w->n -= j - i - 1; w->full = 0;
}
static void row(u8 r) {
  u16 i = w->top + r; Te *e = &w->e; u8 c = 1, a, n; char t[12]; cc *x;
  at(mcmb + 2 + r, w->x); ik(1); oc(B_V);
  if (i >= w->n) { rep(' ', W); oc(B_V); of(); return; }
  get(i, e); a = e->dep << 1; n = strlen(e->nm); x = strrchr(e->nm, '.');
  if (e->k == 3 && x && (eq(x, ".com") || eq(x, ".sh") || eq(x, ".bas"))) c = 7;
  if (e->k == 2 && e->dep) c = 3;
  if (i == w->cur) c = 5; else if (c != 1) c = mc_lset(w->x != 0, r, c);
  ik(c); rep(' ', a); oc(e->k == 2 ? e->op ? '-' : '+' : ' '); oc(' '); os(e->nm); a += n + 2; if (e->k == 2 && e->dep) { oc('/'); a++; }
  if (e->k == 2) t[0] = 0; else if (e->z > 9999999) { ltoa10(e->z >> 10, t); strcat(t, "K"); } else ltoa10(e->z, t);
  n = strlen(t); if (a + n < W) { rep(' ', W - 1 - n - a); os(t); oc(' '); } else rep(' ', W - a);
  ik(1); oc(B_V); of();
}
static void num2(u8 v) { oc('0' + v / 10); oc('0' + v % 10); }
static void foot(void) {                /* the date, and the whole path in the line of the commands */
  Te *e = &w->e; char t[12];
  get(w->cur, e); at(20, w->x + 1); ik(w->full ? 3 : 1); oc(' ');
  if (w->full) op("The memory is full: close some", W - 1);
  else if (!e->d) op("", W - 1);
  else { num2(((e->d >> 9) + 80) % 100); oc('-'); num2((u8)(e->d >> 5) & 15); oc('-'); num2(e->d & 31); oc(' '); num2(e->t >> 11); oc(':'); num2((u8)(e->t >> 5) & 63); ltoa10(w->n, t); rep(' ', W - 21 - strlen(t)); os(t); os(" lines"); }
  path(w->cur); at(22, 0); ik(7); op(w->path, 78); of();
}
static void all_(void) { u8 r; for (r = 0; r < ROWS; r++) row(r); foot(); }
static void go(u16 c) {
  u16 o = w->cur, t = w->top;
  w->cur = c; if (c < t) w->top = c > ROWS / 2 ? c - ROWS / 2 : 0; else if (c >= t + ROWS) w->top = c - ROWS / 2;
  con_brk();
  if (t != w->top) { if (!keysw) all_(); else w->top = 0xFFFF - ROWS; return; }       /* (behind the end: the next one draws it) */
  if (o >= t && o < t + ROWS) row((u8)(o - t)); row((u8)(c - w->top)); if (!keysw) foot();
}
static void frame(void) {
  u8 x = w->x;
  li = 0; at(mcmb, x); ik(1); oc(B_TL); rep(B_H, 15); ik(5); os(" Tree "); ik(1); rep(B_H, 17); oc(B_TR);
  at(mcmb + 1, x); oc(B_V); ik(3); op(" ENTER opens   TAB goes there   ESC", W); ik(1); oc(B_V);
  at(19, x); oc(B_L); rep(B_H, W); oc(B_R); at(20, x); oc(B_V); at(20, x + 39); oc(B_V); at(21, x); oc(B_BL); rep(B_H, W); oc(B_BR); of();
}
u8 mckey;                               /* what mc has to do at the chosen place: a key, or 0 */
/* the name of the chosen one (heap; its directory is in the path of the panel; "": the directory itself), or 0 */
char *BANKED(mc_tree)(void) {
  Pane *p = pn + act; char *r = 0, *q, *z; i16 c; u16 i, j; u8 k, old; Str *hs;
  mckey = 0;
  w = xm(sizeof(Tr)); memset(w, 0, sizeof(Tr)); w->x = act ? 40 : 0; hs = str_mem(); hs->segs = xm(1);
  if ((w->seg = (u8)seg_mc()) != 0) { hs->segs[0] = w->seg; hs->nseg = 1; w->cap = 16384 / TZ; }
  else { i = heap_big(); i = i > 2600 ? i - 1800 : 700; if (i > 12000) i = 12000; w->cap = i / TZ; w->mem = xm(i); }
  frame();
  w->e.k = 2; memcpy(w->e.nm, p->path, 2); w->e.nm[2] = '/'; put(0, &w->e); w->n = 1;
  opn(0);
  for (q = p->path + 3; *q; q = z) {    /* the way to the directory of the panel is opened */
    for (z = q; *z && *z != '/'; z++) ;
    k = (u8)(z - q); if (p->zl && !*z) break;
    get(w->cur, &w->e); old = w->e.dep;
    for (i = w->cur + 1; i < w->n; i++) { get(i, &w->e); if (w->e.dep <= old) { i = w->n; break; } if (w->e.dep == old + 1 && !memcmp(w->e.nm, q, k) && !w->e.nm[k]) break; }
    if (i >= w->n || w->e.k != 2) break;
    w->cur = i; opn(i); if (*z) z++;
  }
  w->top = w->cur > ROWS / 2 ? w->cur - ROWS / 2 : 0; all_();
  for (;;) {
    c = key(); con_brk(); i = w->cur; get(i, &w->e);
    switch (c) {
    case 27: case K_TREE: case 0xFA: goto end;
    case 0xB0: if (i) go(i - 1); break;
    case 0xB4: if (i + 1 < w->n) go(i + 1); break;
    case 0xB1: case 0xB2: go(c == 0xB1 && i > ROWS - 1 ? i - (ROWS - 1) : 0); break;
    case 0xB5: case 0xB6: go(c == 0xB5 && i + ROWS - 1 < w->n ? i + ROWS - 1 : w->n - 1); break;
    case 0xBC: if (w->e.k == 2 && w->e.op && i + 1 < w->n) { go(i + 1); break; }     /* RIGHT: opens it, then goes in */
      if (w->e.k == 2 && !w->e.op) { opn(i); all_(); } break;
    case 0xB8: if (w->e.op && i) { clos(i); all_(); break; }        /* LEFT: closes it, then goes to the one above */
      for (k = w->e.dep; i; ) { get(--i, &w->e); if (w->e.dep < k) { go(i); break; } } break;
    case 13: case ' ':
      if (w->e.k == 2) { if (w->e.op) clos(i); else opn(i); if (w->cur >= w->n) w->cur = w->n - 1; all_(); break; }
      if (c == ' ') break;
      mckey = 13;
    case 9: case 0xF3: case 0xF4: case 0xF5: case 0xF6: case 0xF8:
      if (c >= 0xF3) { if (!i) break; mckey = (u8)c; }
      k = w->e.k; path(i);
      if (strlen(w->path) > 68) { mckey = 0; break; }
      if (k == 2 && (c == 9 || c == 0xF3)) { r = sdup(""); mckey = 0; strcpy(p->path, w->path); goto end; }
      r = sdup(basen(w->path)); w->path[strlen(w->path) - strlen(r)] = 0; if (strlen(w->path) > 3) w->path[strlen(w->path) - 1] = 0;
      strcpy(p->path, w->path); goto end;
    default:
      if (c > 32 && c < 127) for (j = 1; j < w->n; j++) { if (++i >= w->n) i = 0; get(i, &w->e); if (w->e.nm[0] == lo((u8)c)) { go(i); break; } }
    }
  }
end:
  str_close(hs); xf(w->mem); xf(w); return r;
}

/* ---- the colours. Paper and ink: the text, titles and selected files, the cursor and the dialogs, programs */
#define NT 9
static const struct { cc *nm; u8 c[8]; } th[NT] = {
#include "../build/themes.inc"
};
static void pal(u8 *s) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(s[i]); of(); }
extern u8 *mcpal;
void BANKED(mc_pal)(void) {             /* reads mc.ini: eight numbers and the options */
  char *t = joinpath(sdir, "mc.ini"), *l, *q; Str *s = str_open(t, 0); u8 i;
  xf(t); mcpal = xkeep(xm(8)); memcpy(mcpal, th[0].c, 8);
  if (!s) return;
  while ((l = sgets_(s)) != 0) {
    if (!memcmp(l, "colours", 7)) for (i = 0, q = l + 7; i < 8; i++) { while (isws((u8)*q)) q++; if (!isdg(*q)) break; mcpal[i] = (u8)atol_(q); while (isdg(*q)) q++; }
    else if (!memcmp(l, "options", 7)) mcop = (u8)atol_(l + 8);
    xf(l);
  }
  str_close(s);
}
void BANKED(mc_ini)(void) {             /* writes it */
  char *t = joinpath(sdir, "mc.ini"), b[12]; Str *s = str_open(t, 1); u8 i; xf(t); if (!s) return;
  sputn(s, "colours", 7); for (i = 0; i < 8; i++) { sputc(s, ' '); ltoa10(mcpal[i], b); sputn(s, b, strlen(b)); }
  sputn(s, "\noptions ", 9); ltoa10(mcop, b); sputn(s, b, strlen(b)); sputc(s, '\n'); str_close(s);
}
void BANKED(mc_theme)(void) {           /* the list; every line shows itself at once */
  u8 i, cur = 0, u; i16 c; u8 *own = xm(8);
  if (!mcpal) b_mc_pal();
  memcpy(own, mcpal, 8); li = 0;
  for (i = u = 0; i < NT; i++) if (!memcmp(own, th[i].c, 8)) { cur = i; u = 1; }
  if (!u) cur = NT;                     /* (their own colours from the file) */
  ik(5);
  for (i = 0; i < NT + 3 + !u; i++) { at(4 + i, 26); oc(' '); if (i && i < NT + 2 + !u) { oc(B_V); rep(' ', 26); oc(B_V); } else { oc(i ? B_BL : B_TL); rep(B_H, 26); oc(i ? B_BR : B_TR); } oc(' '); }
  at(4, 36); os(" Colours ");
  for (;;) {
    pal(cur < NT ? (u8 *)th[cur].c : own);
    con_brk(); if (!keysw) for (i = 0; i < NT + !u; i++) { at(5 + i, 28); ik(i == cur ? 1 : 5); oc(' '); op(i < NT ? th[i].nm : "Your own", 25); }
    at(5 + NT + !u, 28); ik(5); op(" ENTER keeps it, ESC not", 26);
    c = key();
    if (c == 0xB0) cur = cur ? cur - 1 : NT - 1 + !u;
    else if (c == 0xB4) { if (++cur == NT + !u) cur = 0; }
    else if (c == 27) { pal(own); break; }
    else if (c == 13) {
      if (cur == NT) break;
      memcpy(mcpal, th[cur].c, 8); b_mc_ini(); break;
    }
  }
  xf(own);
}
#endif
