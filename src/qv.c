/* mc, Ctrl-Q: the other panel shows what is in the file under the cursor */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#define ob mc_ob
#define W 38
typedef struct { u8 x, ry, lg, cut; char t[W + 1]; char ln[300]; Fe f; char fmt[44]; } Qv;
static Qv *w; static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 n) { for (; n && *s; n--) oc(*s++); for (; n; n--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
/* a row of the panel: s has at most W characters; in: the inks or 0. 1: a key was pressed or the panel is full */
static u8 row(cc *s, u8 *in) {
  u8 i;
  if (w->cut || w->ry >= ROWS) return 1;
  at(mcmb + 2 + w->ry++, w->x); ik(1); oc(B_V);
  for (i = 0; i < W && s[i]; i++) { if (in && s[i] != ' ') ik(in[i]); oc(s[i]); }
  rep(' ', W - i); ik(1); oc(B_V); of();
  con_brk(); if (keysw) w->cut = 1;
  return w->cut || w->ry >= ROWS;
}
static u8 two(cc *a, cc *b) {           /* a name and its value */
  char *t = w->t; u8 n; if (!*b) return 0;
  strcpy(t, a); for (n = strlen(t); n < 11; n++) t[n] = ' '; t[n] = 0; n = strlen(b); if (n > W - 11) n = W - 11; memcpy(t + 11, b, n); t[11 + n] = 0; return row(t, 0);
}
static u8 twon(cc *a, u32 v, cc *u) { char b[24]; ltoa10(v, b); strcat(b, u); return two(a, b); }
static void size_(Ent *e, char *t) { if (e->attr & A_DIR) strcpy(t, "<DIR>"); else if (e->size > 9999999) { ltoa10(e->size >> 10, t); strcat(t, "K"); } else ltoa10(e->size, t); }
static u8 ent(Ent *e) {                 /* a line of a directory */
  char *t = w->t, b[12]; u8 n; memset(t, ' ', W); t[W] = 0;
  t[1] = e->attr & A_DIR ? '/' : ' '; n = strlen(e->name); memcpy(t + 2, e->name, n); size_(e, b); n = strlen(b); memcpy(t + 27 - n, b, n);
  return row(t, 0);
}
static void sum(u16 n, u32 z) { char *t = w->fmt; ltoa10(n, t); strcat(t, n == 1 ? " name, " : " names, "); ltoa10(z, t + strlen(t)); strcat(t, " bytes"); }
static void dirl(cc *nm) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u16 n = 0; u32 z = 0; u8 up_ = nm[0] == '.';
  if (!fs_opendir(d, up_ ? dot : nm)) while (fs_readdir(d, e)) {
    if (e->name[0] == '.') continue;
    n++; if (!(e->attr & A_DIR)) z += e->size;
    if (w->ry < ROWS) ent(e); con_brk(); if (keysw) { w->cut = 1; break; }
  }
  sum(n, z); xf(d); xf(e);
}
static u8 zipl(cc *nm) {                /* a ZIP or a disk image */
  Ent *e = xm(sizeof(Ent)); char *t = sdup(nm), *q = sdup(""); u16 n = 0; u32 z = 0; u8 r = zip_dir(t, q, 0);
  if (!r) while (zip_dir(0, 0, e)) { n++; z += e->size; if (w->ry < ROWS) ent(e); con_brk(); if (keysw) w->cut = 1; }     /* (to the end: it closes the file) */
  sum(n, z); xf(e); xf(t); xf(q); return r;
}
static void text(Str *s) {
  char *l = w->ln, *q; u8 *in = (u8 *)w->t; u8 n, k, x; u16 i; i16 c;
  do {
    for (i = 0; (c = sgetc(s)) >= 0 && c != '\n' && i < 290; ) {
      if (c == 27) { while ((c = sgetc(s)) >= 0 && !isal((u8)c) && c != '\n') ; continue; }
      if (c == '\t') { do l[i++] = ' '; while (i & 7); continue; }
      if (c != '\r') l[i++] = c < 32 ? '.' : (char)c;
    }
    if (c < 0 && !i) return;
    l[i] = 0; utfin(l); q = l; x = 0;
    do {
      n = strlen(q) > W ? W : (u8)strlen(q); k = n;
      if (n == W && !w->lg && q[n] != ' ') { while (k > 20 && q[k - 1] != ' ') k--; if (k == 20) k = n; }
      { char h = q[k]; q[k] = 0; memset(in, 1, W); if (w->lg) { u8 j; x = hline(q, in, n, w->lg, x); for (j = 0; j < n; j++) if (in[j] == 5) in[j] = 7; } k = row(q, in) ? 255 : k; if (k == 255) return; q[k] = h; }
      q += k; while (*q == ' ' && !w->lg) q++;
    } while (*q && !w->lg);
  } while (c >= 0);
}
static void hex(Str *s) {
  static const char hd[] = "0123456789abcdef"; u8 i; i16 c; u16 a = 0; char *t = w->t;
  for (;;) {
    memset(t, ' ', W); t[W] = 0; t[0] = hd[(u8)(a >> 8) & 15]; t[1] = hd[(u8)a >> 4]; t[2] = hd[(u8)a & 15];
    for (i = 0; i < 8; i++) { if ((c = sgetc(s)) < 0) break; t[4 + i * 3] = hd[(u8)c >> 4]; t[5 + i * 3] = hd[c & 15]; t[29 + i] = c > 31 && c < 127 ? (char)c : '.'; }
    if (!i) return; if (row(t, 0) || i < 8) return; a += 8;
  }
}
static void str32(cc *a, char *b) { char t[33]; u8 i; for (i = 0; i < 32; i++) t[i] = b[i] < 32 || b[i] > 126 ? ' ' : b[i]; while (i && t[i - 1] == ' ') i--; t[i] = 0; two(a, t); }
static u16 g2(char *b) { return (u8)b[0] | (u16)(u8)b[1] << 8; }
static u8 music(char *b, u16 n) {       /* 1: it is one */
  cc *k = 0; u8 i, j;
  if (n > 100 && (!memcmp(b, "ProTracker 3.", 13) || !memcmp(b, "Vortex Tracker", 14))) { two("Music", "ProTracker 3"); str32("Title", b + 30); str32("Author", b + 66); return 1; }
  if (n > 60 && (!memcmp(b, "ay", 2) || !memcmp(b, "ym", 2)) && !b[8] && extis(w->f.e.name, ".vtx")) {
    two("Music", "VTX"); b += 16; b[80] = 0;
names:
    for (i = 0; i < 2; i++) { j = strlen(b); if (*b) two(i ? "Author" : "Title", b); b += j + 1; }
    return 1;
  }
  if (n > 120 && !memcmp(b + 4, "LeOnArD!", 8)) {       /* YM5!, YM6! not packed: after the samples (if there are none) title, author */
    two("Music", "YM"); b[119] = 0; if (b[20] || b[21]) return 1;
    b += 34; goto names;
  }
  if (!memcmp(b, "YM", 2) && b[3] == '!') k = "YM";
  else if (!memcmp(b, "PSG\032", 4)) k = "PSG"; else if (!memcmp(b, "ZXAYEMUL", 8)) k = "AY, a Spectrum player"; else if (n > 20 && !memcmp(b + 2, "-lh5-", 5)) k = "YM, packed"; else if (extis(w->f.e.name, ".stc")) k = "Sound Tracker";
  if (k) { two("Music", k); return 1; }
  if (n > 44 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WAVEfmt ", 8)) {
    two("Sound", "WAV"); twon("Frequency", g2(b + 24), " Hz"); twon("Channels", (u8)b[22], ""); twon("Bits", (u8)b[34], "");
    { u32 r = g2(b + 28) | (u32)g2(b + 30) << 16; if (r) twon("Length", w->f.e.size / r, " seconds"); }
    return 1;
  }
  if (extis(w->f.e.name, ".epa")) { two("Sound", "EPA (tools/hang.py)"); return 1; }
  return 0;
}
static u8 picture(char *b) {
  u8 m = b[16], k = (u8)(m >> 5) & 3; u16 x = (u8)b[8], y = g2(b + 6); char t[24];
  if (extis(w->f.e.name, ".scr") && w->f.e.size >= 6912 && w->f.e.size < 7000) { two("Picture", "Spectrum screen, 256 x 192"); return 1; }
  if (b[0] || b[1] != 'I' || !extis(w->f.e.name, ".pic")) return 0;
  if ((m & 14) == 2) x = x * 2 * (8 >> k); else x *= 8;
  ltoa10(x, t); strcat(t, " x "); ltoa10(y, t + strlen(t)); two("Picture", t);
  if ((m & 14) == 4) two("Colours", "16, two in 8 x 1 points"); else twon("Colours", k == 3 ? 256 : 1 << (1 << k), "");
  return 1;
}
static void game(void) {
  char *t = xm(110), *p = t, *q; u8 i; static cc *const k[] = { "Game", "Publisher", "Year", "Kind", "Control" }; Pane *a = pn + act;
  if (!game_inf(w->f.e.name, basen(a->path), t)) for (i = 0; i < 5; i++) { q = strchr(p, '\n'); *q = 0; two(k[i], p); p = q + 1; }
  xf(t);
}
u8 qvi;                                 /* information about the file and the drive (C-x i), not what is in it */
static void info(void) {                /* lines: name, value; an empty name: an empty line */
  char *t = mc_inf(), *p = t, *q;
  while (*p) { q = strchr(p, '\n'); *q = 0; if (*p == ' ' && p[1]) { char *a = p; p = q + 1; q = strchr(p, '\n'); *q = 0; two(a, p); } else row("", 0); p = q + 1; }
  xf(t);
}
void BANKED(mc_qv)(void) {
  Pane *p = pn + act; Str *s; u16 n; u8 i, k; char *b, t[14], *e;
  if (heap_big() < 2600) { at(mcmb + 2, act ? 0 : 40); li = 0; ik(3); oc(B_V); op("Not enough memory", W); of(); return; }
  w = xm(sizeof(Qv)); memset(w, 0, sizeof(Qv)); w->x = act ? 0 : 40; li = 0; on = 0;
  if (!p->n) goto end;
  i = 0; { u16 o = p->ix[p->cur]; if (p->seg) far_rd(p->seg, o, &w->f, ESZ); else memcpy(&w->f, p->mem + o, ESZ); }
  e = w->f.e.name; n = strlen(e);
  at(mcmb, w->x); ik(1); oc(B_TL); i = (u8)(36 - n) >> 1; rep(B_H, i); ik(3); oc(' '); op(e, (u8)n); oc(' '); ik(1); rep(B_H, 36 - i - (u8)n); oc(B_TR);
  at(mcmb + 1, w->x); oc(B_V); ik(3); size_(&w->f.e, t); op(qvi ? " Information" : " Quick view", 26 - (u8)strlen(t)); op(t, (u8)strlen(t)); op(w->f.e.attr & A_DIR ? "" : " bytes", 12); ik(1); oc(B_V);
  at(19, w->x); oc(B_L); rep(B_H, W); oc(B_R); of();
  if (qvi) { info(); goto end; }
  if (p->zl) { two("", w->f.e.attr & A_DIR ? "ENTER opens it" : "F3 shows it, F5 copies it out"); goto end; }
  if (w->f.e.attr & A_DIR) { dirl(e); goto end; }
  if (!w->f.e.size) { row(" (empty file)", 0); goto end; }
  if ((extis(e, ".zip") || extis(e, ".img") || extis(e, ".dsk") || extis(e, ".ima")) && !zipl(e)) goto end;
  if (!(s = str_open(e, 0))) { row(" (it cannot be read)", 0); goto end; }
  n = sfill(s); b = s->buf; w->lg = hlang(e); k = 0;
  if (n > 17 && (picture(b) || music(b, n))) goto shut;
  if (isbas(s)) { Str *m = str_mem(); m->eof = 1; game(); w->lg = 1; bas_list(s, m); m->eof = 0; str_rewind(m); text(m); str_close(m); goto shut; }
  if (n > 1 && !b[0]) { k = 1; if (b[1] == 5) { game(); twon("Program", g2(b + 2), " bytes"); s->pos += 16; row("", 0); } }
  for (i = 0; i < 100 && i < n; i++) if ((u8)b[i] < 9 || (b[i] > 13 && b[i] < 26)) k = 1;
  if (k) hex(s); else text(s);
shut:
  str_close(s);
end:
  memset(w->t, 0, W + 1); while (w->ry < ROWS && !row("", 0)) ;
  if (!w->cut) { at(20, w->x); ik(1); oc(B_V); oc(' '); op(w->fmt, W - 1); oc(B_V); at(21, w->x); oc(B_BL); rep(B_H, W); oc(B_BR); }
  of(); qv = w->cut ? 2 : 1;
  xf(w); con_x = 0;
}
#endif
