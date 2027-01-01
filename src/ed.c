/* the line editor, its history and the TAB completion */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern Fh *fh[12];
u8 ed_on;                               /* waiting for the user (the tests look at it) */
#define K_UP 0xB0
#define K_DN 0xB4
#define K_LF 0xB8
#define K_RT 0xBC
/* ---- history: entries <text> 0 in a ring; a RAM segment, or the heap -- */
u8 hseg, hdirty;                 /* hdirty: so many lines are not in the file yet, 255: write it anyway */
char *hmem; u16 hsz, hbeg, hend, hcnt;  /* (histf.c too) */
static char hget(u16 o) { char c; if (!hseg) return hmem[o]; far_rd(hseg, o, &c, 1); return c; }
static void hput(u16 o, char c) { if (!hseg) hmem[o] = c; else far_wr(hseg, o, &c, 1); }
static u16 hinc(u16 o) { return ++o >= hsz ? 0 : o; }
static u16 hdec(u16 o) { return o ? o - 1 : hsz - 1; }
static u16 hnext(u16 o) { while (hget(o)) o = hinc(o); return hinc(o); }
static u16 hprev(u16 o) { o = hdec(o); while (o != hbeg && hget(hdec(o))) o = hdec(o); return o; }
static char *hstr(u16 o) { Sb b; char c; sb_init(&b); while ((c = hget(o)) != 0) { sb_c(&b, c); o = hinc(o); } return sb_done(&b); }
static u16 hroom(void) { return hbeg <= hend ? hsz - (hend - hbeg) : hbeg - hend; }
char *BANKED(hist_get)(u16 back) {       /* the last line (0), the one before (1) ...; heap, 0: there is none */
  u16 o = hend; if (back >= hcnt) return 0;
  do o = hprev(o); while (back--); return hstr(o);
}
static char *hfile(void) { return joinpath(vgets("HOME"), "bash.his"); }
void BANKED(hist_add)(cc *s) {
  char *p; u16 n = strlen(s) + 1; u8 same;
  if (!hsz || n >= hsz / 2 || *s == ' ') return;
  if (hcnt) { p = hstr(hprev(hend)); same = eq(p, s); xf(p); if (same) return; }
  while (hcnt && hroom() <= n + 1) { hbeg = hnext(hbeg); hcnt--; }
  do { hput(hend, *s); hend = hinc(hend); } while (*s++);
  hcnt++; if (hdirty != 255) hdirty++;
}
static void hput_(cc *p, u16 n) { if (!hseg) memcpy(hmem + hend, p, n); else far_wr(hseg, hend, p, n); hend += n; }
/* The file is read in blocks: the lines are in the ring as in the file, only with 0 instead of LF.  Of a long file only the end is read
   (some room stays), and the next writing (histf.c) cuts it. */
void BANKED(hist_init)(void) {
  Str *s; char *f, *p, *q; u16 g, n; u8 mi[8], in = 1; u32 z;     /* in: 0 in a line, 1 at the beginning of one, 2 in the half line at the seek */
  hal_meminfo(mi);
  if (mi[1] > 16 && (g = seg_get()) != 0) { hseg = (u8)g; hsz = 16384; }
  else { hsz = 768; hmem = xkeep(xm(hsz)); }
  f = hfile(); s = str_open(f, 0); xf(f); if (!s) return;
  g = hsz - (hsz >> 3); z = *(u32 *)(fh[s->h]->m + 0x17) - g;
  if ((i32)z > 0) { str_seek(s, z); hdirty = 255; in = 2; }
  while ((n = sfill(s)) != 0) {
    f = p = q = s->buf + s->pos; s->pos += n;
    for (; n; n--, p++) {
      if (*p == '\n') { if (!in) { *q++ = 0; hcnt++; } in = 1; }
      else if (in != 2 && *p && *p != '\r') { *q++ = *p; in = 0; }
    }
    hput_(f, q - f);
  }
  if (!in) { char c = 0; hput_(&c, 1); hcnt++; }    /* (the last line without LF) */
  str_close(s);
}
/* The new lines go along with the state of the shell, if they are few: EPVI, EPZ80 and EPBA come back, so writing the file (a second on a floppy) can wait */
void BANKED(hist_tail)(Sb *b, u16 max) {
  u8 k; char *l; u16 n = b->n;
  if (hdirty > 24 || hdirty > hcnt) return;
  sb_c(b, '\n');                        /* (EPVI takes the text behind #e up to here for its path) */
  for (k = hdirty; k; k--) {
    l = BANKED(hist_get)(k - 1); if (b->n + strlen(l) + 2 > max) { xf(l); b->n = n; return; }
    sb_c(b, 1); sb_s(b, l); xf(l);
  }
  hdirty = 0;
}

/* ---- the line ----------------------------------------------------- */
#define LMAX 500
static char *lb; static u16 ln, cu, base, shown; static char *kill; static u8 noecho;
/* screen: the text starts at the column base of a line; long lines wrap at 80 */
static u16 at;                          /* where the cursor is (from the prompt's line start) */
static void rawc(char c) { sputc(con, c); }
/* accented letters: one byte in lb, UTF-8 outside (utfin, utfout in drv.c) */
static void moveto(u16 p) {             /* p: a position in the line */
  p += base;
  while (at / 80 > p / 80) { rawc(27); rawc('['); rawc('A'); at -= 80; }
  while (at / 80 < p / 80) { rawc(27); rawc('['); rawc('B'); at += 80; }
  while (at > p) { rawc(8); at--; }
  while (at < p) { rawc(27); rawc('['); rawc('C'); at++; }
}
static void putat(u16 from) {           /* redraw from a position, the cursor goes to cu */
  u16 i;
  if (noecho) return;
  moveto(from);
  for (i = from; i < ln; i++) {
    if ((u8)lb[i] >= 0x80) { char x[2], *u; x[0] = lb[i]; x[1] = 0; if ((u8)x[0] < 0x92 || (u8)x[0] == 0x9A) { u = utfout(x); rawc(u[0]); rawc(u[1]); xf(u); } else rawc('?'); }
    else rawc(lb[i]);
    at++; if (!(i & 7)) con_brk();
  }
  for (; i < shown; i++) { rawc(' '); at++; }
  shown = ln;
  if (!(at % 80)) { rawc(' '); rawc(8); }       /* (the cursor waits behind column 80) */
  moveto(cu);
}
static void ins(cc *s, u16 n) {
  u16 i, c = cu;
  if (ln + n > LMAX) return;
  for (i = ln; i > cu; i--) lb[i + n - 1] = lb[i - 1];
  memcpy(lb + cu, s, n); ln += n; cu += n;
  putat(c);
}
static void del(u16 a, u16 b, u8 keep) {        /* removes [a, b) */
  u16 i;
  if (a >= b) return;
  if (keep) { xf(kill); kill = 0; kill = xm(b - a + 1); memcpy(kill, lb + a, b - a); kill[b - a] = 0; xkeep(kill); }
  for (i = b; i < ln; i++) lb[a + i - b] = lb[i];
  ln -= b - a; cu = a;
  putat(a);
}
static u8 hi(cc *s) { for (; *s; s++) if ((u8)*s >= 0x80) return 1; return 0; }
static void setl(cc *s) {               /* s: UTF-8 */
  char *t = 0; u16 n;
  if (hi(s)) { t = sdup(s); utfin(t); s = t; }
  n = strlen(s); if (n > LMAX) n = LMAX; memcpy(lb, s, n); xf(t); ln = cu = n; putat(0);
}
static u8 wch(char c) { return isal((u8)c) || isdg((u8)c) || c == '_' || (u8)c > 127; }
static u16 wleft(void) { u16 p = cu; while (p && !wch(lb[p - 1])) p--; while (p && wch(lb[p - 1])) p--; return p; }
static u16 wright(void) { u16 p = cu; while (p < ln && !wch(lb[p])) p++; while (p < ln && wch(lb[p])) p++; return p; }

/* ---- completion --------------------------------------------------- */
#define TW 16                           /* the columns of the list */
static Vec tv; static u8 tq, tn; static u16 ts;  /* the list on the screen: tq the quote ($: 2, 3), tn the typed part, ts the word */
static void take(u16 i, u8 all) {       /* the name i, all: with the sign behind it */
  char *t = tv.v[i]; u16 k = strlen(t);
  cu -= tn; memcpy(lb + cu, t, tn); cu += tn;
  if (k > tn) ins(t + tn, k - tn); else putat(cu);
  if (!all) return;
  if (tq == 2) ins("}", 1);
  else if (t[k - 1] != '/') { if (tq == 1) ins(&lb[ts - 1], 1); ins(" ", 1); }
}
static void cell(u16 i, u8 on, u8 up_) {        /* an item of the list above the prompt */
  u8 r = up_ - i / 5, c = i % 5 * TW, k;
  u16 z = cu;
  rawc('\r'); outs("\033["); outn(r); rawc('A'); if (c) { outs("\033["); outn(c); rawc('C'); }
  if (on) outs("\033[31m");
  outs(tv.v[i]); k = c + strlen(tv.v[i]); if (k < 79) rawc(on ? '<' : ' ');
  if (on) outs("\033[0m");
  rawc('\r'); outs("\033["); outn(r); rawc('B'); if (at % 80) { outs("\033["); outn(at % 80); rawc('C'); }
  (void)z;
}
static i16 menu(cc *prompt) {           /* the arrows choose; the key that ends it, 0: chosen */
  i16 c; u16 i = 0, k; u8 h = (tv.n + 4) / 5 + (u8)(at / 80);
  for (; prompt && *prompt; prompt++) if (*prompt == '\n') h++;
  for (;;) {
    cell(i, 1, h); con_flush();
    ed_on = 1; c = con_key(); ed_on = 0; k = i;
    if (c == K_RT || c == 9) { if (++i >= tv.n) i = 0; }
    else if (c == K_LF) i = i ? i - 1 : tv.n - 1;
    else if (c == K_DN) { if (i + 5 < tv.n) i += 5; }
    else if (c == K_UP) { if (i > 4) i -= 5; }
    else break;
    cell(k, 0, h);
  }
  cell(i, 0, h);
  if (c != 13 && c != ' ') return c == 27 ? 0 : c;
  take(i, 1);
  return 0;
}
static u8 compl(cc *prompt) {           /* 1: there is a list */
  u16 s = cu, i, k; char *w, *cw; u8 cmd;
  while (s && !strchr(" \t;|&<>()=\"'", lb[s - 1])) s--;
  tq = 0; ts = s;
  if (s && (lb[s - 1] == '"' || lb[s - 1] == '\'')) tq = 1;
  for (i = s - tq; i && lb[i - 1] == ' '; i--) ;
  cmd = !i || strchr(";|&(", lb[i - 1]) != 0;
  w = xm(cu - s + 1); memcpy(w, lb + s, cu - s); w[cu - s] = 0;
  if (cmd || lb[i - 1] == '<' || lb[i - 1] == '>') cw = 0;
  else {                                /* the command of this argument */
    while (i && !strchr(";|&(", lb[i - 1])) i--;
    while (lb[i] == ' ') i++;
    for (k = i; k < s && lb[k] != ' '; k++) ;
    cw = xm(k - i + 1); memcpy(cw, lb + i, k - i); cw[k - i] = 0;
  }
  vec_init(&tv);
  tn = tabs(w, cw, cmd, &tv);
  if (*w == '$') tq = w[1] == '{' ? 2 : 3;
  xf(cw); xf(w);
  if (tv.n) {
    k = strlen(tv.v[0]);                /* the common beginning */
    for (i = 1; i < tv.n; i++) { u16 j = 0; while (j < k && lo((u8)tv.v[i][j]) == lo((u8)tv.v[0][j])) j++; k = j; }
    if (tv.n == 1) take(0, 1);
    else if (k > tn) { char *t = tv.v[0], c = t[k]; t[k] = 0; take(0, 0); t[k] = c; }
    else {                              /* list them */
      moveto(ln); rawc('\n');
      for (i = 0; i < tv.n; i++) outpad(tv.v[i], TW);
      con_flush(); if (con_x) rawc('\n');
      if (prompt) outs(prompt);
      con_flush(); base = con_x; at = base; shown = 0; putat(0);
      return 1;
    }
  }
  vec_free(&tv);
  return 0;
}
/* Ctrl-R: search backwards in the history */
static void rsearch(cc *prompt) {
  char pt[32]; u8 n = 0; u16 h = hend, k = hcnt, h2, k2; char *l = 0, *m; i16 c; u16 u;
  pt[0] = 0;
  for (;;) {
    rawc('\r'); outs("\033[K(search) "); outs(pt); outs(": "); if (l) for (u = 0; l[u] && u < 45; u++) outc(l[u]); con_flush();
    c = con_key();
    if (c == 18) ;
    else if (c == 0xA4 || c == 8) { if (n) pt[--n] = 0; h = hend; k = hcnt; }
    else if (c >= 32 && c < 127 && n < 30) { pt[n++] = (char)c; pt[n] = 0; h = hend; k = hcnt; }
    else break;
    for (h2 = h, k2 = k; k2; ) {
      h2 = hprev(h2); k2--;
      m = hstr(h2);
      if (n && strstr(m, pt)) { xf(l); l = m; h = h2; k = k2; break; }
      xf(m);
    }
  }
  rawc('\r'); outs("\033[K"); if (prompt) outs(prompt);
  at = base; shown = 0;
  if (l && c != 27 && c != 7) { setl(l); } else putat(0);
  xf(l);
  if (c == 13) { ed_on = 2; }
}

char *BANKED(readline_)(cc *prompt, u8 fl) {
  i16 c; u16 h = hend, k = hcnt; char *save = 0, *t; Str *o1 = fd[1]; char ch; u8 tl = 0, la = 0, a;
  fd[1] = con;
  lb = xm(LMAX + 2); ln = cu = shown = 0; noecho = fl & 2;
  if (prompt) outs(prompt);
  con_flush(); base = at = con_x;
  for (;;) {
    con_flush();
    if (ed_on == 2) c = 13; else { ed_on = 1; c = con_key(); }
    ed_on = 0;
    if (tl) {                           /* a list is on the screen: TAB or DOWN choose from it */
      if (!intr && (c == 9 || c == K_DN)) c = menu(prompt);
      vec_free(&tv); tl = 0;
      if (!c) continue;
    }
    if (c == 3 || intr) {
      intr = 0; cu = ln; putat(ln); outs("^C\n"); fd[1] = o1; xf(lb); lb = 0; xf(save);
      if (fl & 4) return sdup("");
      if (tr_set & 2 && !(fl & 1)) { tr_pend = 1; return 0; }
      sh_abort(130);
    }
    if (c == 13) break;
    if (c > 0x80 && c < 0xA0) {         /* ALT and a vowel; again: the next one of its letters */
      a = acckey((u8)c, la == (u8)c && cu ? (u8)lb[cu - 1] : 0);
      if (!a) continue;
      if (la == (u8)c && cu) { lb[cu - 1] = (char)a; putat(cu - 1); } else { ch = (char)a; ins(&ch, 1); }
      la = (u8)c; continue;
    }
    la = 0;
    switch (c) {
    case 15: if (!(fl & 4)) break;      /* the shell below mc: back to the panels */
      setl(""); outs("\r\033[K"); con_flush(); con_x = 0; xf(lb); lb = 0; xf(save); fd[1] = o1; return 0;
    case 4: if (!ln) { xf(lb); lb = 0; xf(save); fd[1] = o1; rawc('\n'); return 0; } /* fall through */
    case 0xA0: if (cu < ln) del(cu, cu + 1, 0); break;
    case 8: case 0xA4: if (cu) del(cu - 1, cu, 0); break;
    case 0xBA: case 0xB9: case 1: if (c == 0xB9 || c == 1) cu = 0; else cu = wleft(); moveto(cu); break;
    case 0xBE: cu = wright(); moveto(cu); break;
    case 0xBD: case 5: cu = ln; moveto(cu); break;
    case K_LF: case 2: if (cu) cu--; moveto(cu); break;
    case K_RT: case 6: if (cu < ln) cu++; moveto(cu); break;
    case 21: del(0, cu, 1); break;
    case 11: h = h; { u16 z = cu; del(z, ln, 1); } break;
    case 23: { u16 e = cu, z = cu; while (z && lb[z - 1] == ' ') z--; while (z && lb[z - 1] != ' ') z--; del(z, e, 1); } break;
    case 0xA6: case 0xA5: del(wleft(), cu, 1); break;
    case 25: if (kill) ins(kill, strlen(kill)); break;
    case 20: if (cu > 1) { if (cu == ln) cu--; ch = lb[cu]; lb[cu] = lb[cu - 1]; lb[cu - 1] = ch; cu++; h = h; { u16 z = cu; cu = z; putat(z - 2); } } break;
    case 12: outs("\033[J"); if (prompt) outs(prompt); at = base; shown = 0; putat(0); break;
    case 9: if (fl & 1) tl = compl(prompt); else ins("\t", 1); break;
    case 18: if (fl & 1) rsearch(prompt); break;
    case 27: setl(""); break;
    case K_UP: case 16:
      if (!(fl & 1) || !k) break;
      if (k == hcnt) { xf(save); lb[ln] = 0; save = utfout(lb); }
      h = hprev(h); k--; t = hstr(h); setl(t); xf(t); break;
    case K_DN: case 14:
      if (!(fl & 1) || k == hcnt) break;
      h = hnext(h); k++;
      if (k == hcnt) setl(save ? save : ""); else { t = hstr(h); setl(t); xf(t); }
      break;
    default:
      if (c >= 32 && c < 127) { ch = (char)c; ins(&ch, 1); }
    }
  }
  ed_on = 0;
  cu = ln; if (!noecho) moveto(ln);
  rawc('\n'); con_flush();
  fd[1] = o1; xf(save);
  lb[ln] = 0; t = hi(lb) ? utfout(lb) : sdup(lb); xf(lb); lb = 0;
  return t;
}
#endif
