/* mc: the help, the user menu (F2), the file search and the comparison of the directories */
#include "sh.h"
#ifndef HOST
#include "mc.h"
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
extern char glyphs[8][9];
static const char gc[] = "|\177{}`\\[]";
static const char glyph[8][9] = {
  { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 }, { 0, 0, 0, 0, 0x7E, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0x1E, 0x10, 0x10, 0x10, 0x10 }, { 0, 0, 0, 0, 0x70, 0x10, 0x10, 0x10, 0x10 },
  { 0x10, 0x10, 0x10, 0x10, 0x1E, 0, 0, 0, 0 }, { 0x10, 0x10, 0x10, 0x10, 0x70, 0, 0, 0, 0 },
  { 0x10, 0x10, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10, 0x10 }, { 0x10, 0x10, 0x10, 0x10, 0x70, 0x10, 0x10, 0x10, 0x10 } };

static void font(const char (*g)[9]) {
  u8 i, j;
  for (i = 0; i < 8; i++) { if (on > 100) of(); oc(27); oc('K'); oc(gc[i]); for (j = 0; j < 9; j++) oc(g[i][j]); }
  of();
}
u8 *mcpal;                              /* the eight colours of mc (tree.c), 0: not known yet */
static void pal(cc *s) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(s[i]); of(); }
void BANKED(mc_scr)(u8 open) {      /* the colours and the frame characters of mc, and back again */
  li = 0;
  if (!mcpal) mc_pal();
  if (open) {
    con_flush(); os("\033o\033s"); ik(1); pal("\4\4\4\4\4\4\4\4"); oc(26); of();     /* (blue on blue) */
    if (open < 3) font(glyph); pal((cc *)mcpal);          /* 3: the characters stay ([ ] { } | are needed: mcview) */
  } else {
    pal("\0\0\0\0\0\0\0\0"); ik(1); oc(26); font(glyphs); pal("\0\377\0\222\0\266\0\333"); os("\033S\033O"); of(); con_x = 0;
  }
}
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }

u8 BANKED(mc_kinds)(Str *s) {               /* the first bytes: 0 text, 1 a loadable program, 2 binary, 3 BASIC */
  u16 n; u8 r = 0, i, c;
  n = sfill(s);
  if (n > 1 && !s->buf[0]) { c = s->buf[1]; r = c == 4 ? 3 : c == 5 || c == 6 || c == 7 || c == 2 ? 1 : 2; }
  else for (i = 0; i < 100 && i < n; i++) { c = s->buf[i]; if (c < 9 || (c > 13 && c < 26)) r = 2; }
  return r;
}
/* is ALT or CTRL held down? The keyboard driver gives the same code for ENTER with them */
u8 BANKED(mc_alt)(void) {
  u8 b5, a, c;
  far_rd(0xFF, 0x3FFF, &b5, 1);         /* PORTB5: what the EXOS wrote there last (tape and printer bits) */
  c = kb_row((b5 & 0xF0) | 1); a = kb_row((b5 & 0xF0) | 7); kb_row(b5);
  return !(a & 0x80) || !(c & 0x80);
}
/* ---- the lists ---------------------------------------------------- */
void BANKED(mc_put)(Pane *p, u16 k, Fe *e) { if (p->seg) far_wr(p->seg, k, e, ESZ); else memcpy(p->mem + k, e, ESZ); }
static cc *ext(cc *s) { s = strchr(s, '.'); return s ? s : ""; }
static i16 cmpe(Fe *a, Fe *b, u8 s) {
  i16 r = 0;
  if (a->e.name[0] == '.') return -1;
  if (b->e.name[0] == '.') return 1;
  if ((a->e.attr ^ b->e.attr) & A_DIR) return a->e.attr & A_DIR ? -1 : 1;
  if ((s & 7) == 1) r = strcmp(ext(a->e.name), ext(b->e.name));
  else if ((s & 7) == 2) r = a->e.size < b->e.size ? 1 : a->e.size > b->e.size ? -1 : 0;
  else if ((s & 7) == 3) r = a->e.date != b->e.date ? (a->e.date < b->e.date ? 1 : -1) : a->e.time < b->e.time ? 1 : a->e.time > b->e.time ? -1 : 0;
  if (!r) r = strcmp(a->e.name, b->e.name);
  return s & 8 ? -r : r;
}
void BANKED(mc_drop)(Pane *p);
/* While a command runs, the list of p waits in its segment, the order behind the files */
void BANKED(mc_park)(Pane *p) {
  p->pk = 0; strcpy(p->was, p->path);
  if (p->seg && p->ix && p->n <= 16384 / (ESZ + 2)) { p->pk = p->n; far_wr(p->seg, p->n * ESZ, p->ix, p->n * 2); }
  b_mc_drop(p);
}
u8 BANKED(mc_back)(Pane *p, u8 lost) {  /* 1 = it has to be read again: a disk was written, another directory, a floppy (it may be another one) */
  u16 k = p->pk;
  p->pk = 0;
  if (!k || lost || lo(p->path[0]) < 'e' || strcmp(p->path, p->was)) return 1;
  p->ix = xm(k * 2 + 2); far_rd(p->seg, k * ESZ, p->ix, k * 2); p->n = k; return 0;
}
u8 mcsame;
void BANKED(mc_drop)(Pane *p) { xf(p->ix); xf(p->mem); p->ix = 0; p->mem = 0; p->n = 0; }
static u8 od(Pane *p, Dir *d) {         /* opendir and readdir, for a ZIP too */
  char c; u8 r;
  if (!p->zl) return fs_opendir(d, dot);
  c = p->path[p->zl]; p->path[p->zl] = 0;
  r = zip_dir(p->path, p->path + p->zl + (c != 0), 0);
  p->path[p->zl] = c;
  return r;
}
static u8 rd(Pane *p, Dir *d, Ent *e) { /* the hidden files and the filter of the panel */
  while (p->zl ? zip_dir(0, 0, e) : fs_readdir(d, e)) if (!(mcop & 2 && e->attr & 6) && (!p->flt[0] || e->attr & A_DIR || match(p->flt, e->name))) return 1;
  return 0;
}
u8 BANKED(mc_load)(Pane *p, cc *at_) {    /* reads the directory p->path (it is the current one) */
  Dir *d; u16 n = 0, max, i, j, g, t, o = 0, *q; u8 dd = p->path[3] != 0, r, r_;
  b_mc_drop(p); p->tags = 0; p->tagsz = 0; p->more = 0;
  if (mcsame) {
    Pane *x = pn + (p == pn); n = x->n; p->more = x->more; r = 0;
    p->ix = xm(n * 2 + 2); memcpy(p->ix, x->ix, n * 2);
    for (i = t = 0; i < n; i++, t += ESZ) { far_rd(x->seg, t, &f1, ESZ); b_mc_put(p, t, &f1); }
    p->n = n; goto at;
  }
  if (p->pz) { n = mc_pzl(p); r = 0; at_ = 0; goto ix; }
  d = xm(sizeof(Dir));
  if (p->seg) max = 16384 / ESZ;
  else {
    if (!od(p, d)) while (rd(p, d, &f1.e)) n++;
    n += dd; max = heap_free(); max = max > 3000 ? max - 3000 : 0; g = heap_big() - 16; if (g < max) max = g; max /= ESZ + 2; if (max > 32000) max = 0; if (p == pn) max >>= 1;
    if (n < max) max = n;
    p->mem = xm(max * ESZ + 1); n = 0;
  }
  if (dd && max) { memset(&f1, 0, ESZ); strcpy(f1.e.name, ".."); f1.e.attr = A_DIR; b_mc_put(p, n++, &f1); o = ESZ; }
  f1.tag = 0;
  r = od(p, d);
  if (!r) while (rd(p, d, &f1.e)) { if (n >= max) { p->more = 1; if (!p->zl) break; } else { b_mc_put(p, o, &f1); n++; o += ESZ; } }
  xf(d);
ix:
  p->n = n; p->ix = xm(n * 2 + 2);
  for (i = t = 0; i < n; i++, t += ESZ) p->ix[i] = t;
  if (!p->sort) {                       /* the quick way: the tag tells .., directory or file for a moment */
    for (i = t = 0; i < n; i++, t += ESZ) { get(p, i, &f1); f1.tag = f1.e.name[0] == '.' ? 1 : f1.e.attr & A_DIR ? 2 : 3; b_mc_put(p, t, &f1); }
    ixsort(p->seg, p->seg ? (char *)0x8000 : p->mem, p->ix, n);
    for (i = t = 0; i < n; i++, t += ESZ) { r_ = 0; if (p->seg) far_wr(p->seg, t, &r_, 1); else p->mem[t] = 0; }
    goto at;
  }
  if ((p->sort & 7) == 4) goto at;      /* as they are in the directory */
  for (g = 1; g < n / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) for (i = g; i < n; i++) {
    t = p->ix[i]; get(p, i, &f1);
    q = p->ix + i;
    for (j = i; j >= g; j -= g) { get(p, j - g, &f2); if (cmpe(&f2, &f1, p->sort) <= 0) break; *q = q[-(i16)g]; q -= g; }
    *q = t;
  }
at:
  if (p->cur >= n) p->cur = n ? n - 1 : 0;
  if (at_) for (i = 0; i < n; i++) { get(p, i, &f1); if (eq(f1.e.name, at_)) { p->cur = i; break; } }
  if (p->cur < p->top || p->cur >= p->top + ROWS) p->top = p->cur > ROWS / 2 ? p->cur - ROWS / 2 : 0;
  return r;
}

void BANKED(mc_help)(void) {
  outs("\033[36mFile manager like the Midnight Commander\033[0m   (Esc x: ESC then x, instead of ALT)\n"
    " UP DOWN C-p C-n  move     LEFT RIGHT C-v Esc v  page    C-UP/DOWN  first, last\n"
    " TAB other panel  ENTER opens, starts  C-ENTER (Esc ENTER) the name to the line\n"
    " INS C-t SPACE, SHIFT-UP/DOWN  select   + - *  select, unselect a group, invert\n"
    " F1 help F2 menu F3 view F4 edit F5 copy F6 move F7 mkdir F8 delete\n"
    " SHIFT-F1 pull-down menus  SHIFT-F2 quit, or type exit   Esc 1...Esc 8 = F1...F8\n"
    " SHIFT-F4 a new file  SHIFT-F5, F6 copy, rename here\n\n"
    " C-s quick search   C-o the output of the commands   C-u swap    C-r read again\n"
    " Esc ? find a file (C-f)  C-w on the whole card      C-k tree    C-l drive\n"
    " C-\\ hotlist (C-x h adds)  Esc c quick cd   Esc y the directory before\n"
    " Esc i the same directory there   Esc o the directory under the cursor there\n"
    " Esc h history  Esc p, n the commands before, after   Esc t sort   Esc . hidden\n"
    " Esc g r j  top, middle, bottom   Esc , menu bar   Esc a the path to the line\n"
    " C-x d compare directories  C-x C-d compare files   C-x c attributes\n"
    " C-x q quick view (C-q)  C-x i information  C-x t selected names, C-x p path\n"
    " C-x !  the names that a command writes become a list in the panel (or p in Esc ?)\n\n"
    " In the command line: LEFT RIGHT C-a C-e move, C-k C-w cut, ESC ESC clears\n"
    " ENTER on a ZIP or a disk image opens it: F5 copies out and in, F8 deletes.\n"
    " Pictures are shown, music is played; F4 on them: paint, compose.\n"
    " F6 with a pattern renames the selected files: pic##.*  *_old  s/this/that/\n");
}
/* a list in a box: the chosen line or -1; hot: the first character of a line chooses it */
i16 BANKED(mc_pick)(cc *title, Vec *v, u8 hot) {
  u16 cur = 0, top = 0, i, k; u8 h = v->n > 15 ? 15 : v->n, w = 40, x, y, r, n; i16 c;
  li = 0;
  for (i = 0; i < v->n; i++) { n = strlen(v->v[i]); if (n > w) w = n; }
  if (w > 70) w = 70;
  x = (76 - w) / 2; y = (20 - h) / 2;
  ik(5);
  for (r = 0; r < h + 2; r++) {
    at(y + r, x);
    if (r && r <= h) { oc(' '); oc(B_V); rep(' ', w); oc(B_V); }
    else { oc(' '); oc(r ? B_BL : B_TL); rep(B_H, w); oc(r ? B_BR : B_TR); }
    oc(' ');
  }
  n = strlen(title); at(y, x + (w - n) / 2 + 1); oc(' '); os(title); oc(' ');
  for (;;) {
    if (cur < top) top = cur;
    if (cur >= top + h) top = cur - h + 1;
    con_brk();
    if (!keysw) for (r = 0; r < h; r++) { at(y + 1 + r, x + 2); ik(top + r == cur ? 1 : 5); op(v->v[top + r], w); }
    c = key();
    if (c == 13) return cur;
    if (c == 27 || c == 0xFA || c == 0xF2) return -1;
    if (hot == 2 && (c == 0xA0 || c == 0xF8)) return -2 - cur;
    if (hot == 3) { if (lo((u8)c) == 'p') return -2; } else
    if (c == 0xB0) { if (cur) cur--; else cur = v->n - 1; }
    else if (c == 0xB4) { if (++cur >= v->n) cur = 0; }
    else if (c == 0xB8 || c == 0xB1) cur = cur > h ? cur - h : 0;
    else if (c == 0xBC || c == 0xB5) { cur += h; if (cur >= v->n) cur = v->n - 1; }
    else if (hot) for (k = 0; k < v->n; k++) if (lo((u8)v->v[k][0]) == lo((u8)c)) return k;
  }
}

/* ---- find a file -------------------------------------------------- */
static Vec res; static char *pat, *txt;
static u8 has(cc *path) {               /* is txt in the file? (small and capital letters are the same) */
  Str *s = str_open(path, 0); u8 k = 0, r = 0, n = strlen(txt), c, c1 = txt[0], c2 = up(c1); u16 m, i; char *b;
  if (!s) return 0;
  at(22, 30); op(path, 48); of();
  if (sfill(s) > 1 && !s->buf[0] && s->buf[1] == 5) { str_close(s); return 0; }     /* a program: long and no text */
  while (!r && (m = sfill(s)) != 0) {
    for (b = s->buf + s->pos, i = 0; i < m; i++) {
      if (!k) { while (i < m && (c = b[i], c != c1 && c != c2)) i++; if (i == m) break; }
      c = lo((u8)b[i]);
    more:
      if (c == (u8)txt[k]) { if (++k == n) { r = 1; break; } }
      else if (k) {                     /* the longest part that can still go on */
        u8 j; for (j = 1; j < k && memcmp(txt, txt + j, k - j); j++) ;
        k -= j; goto more;
      }
    }
    s->pos += m;
    con_brk(); if (intr) break;
  }
  str_close(s);
  return r;
}
static void walk(char *dir, u8 deep) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); char *t;
  at(22, 30); op(dir, 48); of();
  if (!fs_opendir(d, dir)) while (!intr && res.n < 200 && heap_free() > 3000 && fs_readdir(d, e)) {
    if (e->name[0] == '.') continue;
    con_brk();
    t = joinpath(dir, e->name);
    if (e->attr & A_DIR) {
      if (!*txt && match(pat, e->name)) vec_add(&res, sdup(t));
      if (deep < 8 && strlen(t) < 66) walk(t, deep + 1);
    } else if (match(pat, e->name) && (!*txt || has(t))) { vec_add(&res, t); continue; }
    xf(t);
  }
  xf(d); xf(e);
}
/* asks for a name and looks for it from the directory of the panel down, or (whole) in the list of locate. The answer is
   the name of the chosen file (heap), its directory is in the path of the panel; 0: none. mcmd: run this instead */
char *BANKED(mc_find)(u8 whole) {
  if (whole == 2) { mcmd = 0; return mc_tree(); }
  Sb b; char *r = 0, *p = xm(40), *t = xm(40), *q; i16 k; Pane *a = pn + act;
  strcpy(p, "*"); t[0] = 0; mcmd = 0; vec_init(&res); pat = 0; if (whole) p[0] = 0;
  q = sdup(whole ? "Find a file on the whole card" : "Find a file (from this directory down)");
  r = sdup("Name or pattern, e.g. *.txt"); k = mc_input(q, r, p, 30); xf(q); xf(r); r = 0;
  if (!k || !*p) goto end;
  if (!whole) { q = sdup("Text in the file (empty: any file)"); k = mc_input(q, q, t, 30); xf(q); if (!k) goto end; }
  li = 0; at(22, 0); ik(3); op("Searching... (STOP ends it)", 78); oc(25); of();
  if (whole) {
    if (loc_find(p, &res, 200, 0)) { mcmd = sdup("locate -u; echo The list of the card is ready, search again: F2, 9"); goto end; }
  } else {
    sb_init(&b); k = strchr(p, '*') || strchr(p, '?') || strchr(p, '[');
    if (!k) sb_c(&b, '*'); sb_s(&b, p); if (!k) sb_c(&b, '*');
    pat = sb_done(&b); txt = t;
    for (q = pat; *q; q++) *q = lo((u8)*q);
    for (q = txt; *q; q++) *q = lo((u8)*q);
    walk(a->path, 0);
  }
  intr = 0;
  if (!res.n) vec_add(&res, sdup("(nothing was found)"));
  k = b_mc_pick("Found: ENTER goes there, p: all into the panel", &res, 3);
  if (k == -2 && res.v[0][0] != '(') { if (!mc_pzv(a, &res)) { r = sdup(dot); goto end; } }
  if (k >= 0 && res.v[k][0] != '(') {
    p[0] = 0; q = res.v[k]; if (q[strlen(q) - 1] == '/') q[strlen(q) - 1] = 0;
    r = sdup(basen(q)); q[strlen(q) - strlen(r)] = 0; if (strlen(q) > 3) q[strlen(q) - 1] = 0;
    strcpy(a->path, q); a->pz = 0;
  }
end:
  vec_free(&res); xf(pat); xf(p); xf(t);
  return r;
}

/* ---- compare the directories -------------------------------------- */
static Fe *ea, *eb;
static u16 ntag;
static void tag(Pane *p, u16 i, Fe *e) {
  u16 k = p->ix[i];
  e->tag = 1; p->tags++; p->tagsz += e->e.size; ntag++;
  if (p->seg) far_wr(p->seg, k, e, ESZ); else memcpy(p->mem + k, e, ESZ);
}
static u8 same(void) {
  char *a = joinpath(pn[0].path, ea->e.name), *b = joinpath(pn[1].path, ea->e.name); Str *s = str_open(a, 0), *t = str_open(b, 0); u16 n, m; u8 r = s && t;
  at(22, 30); op(a, 48); of();
  while (r && !intr) {
    n = sfill(s); m = sfill(t);
    if (n != m || memcmp(s->buf + s->pos, t->buf + t->pos, n)) r = 0;
    if (!n) break;
    s->pos += n; t->pos += m; con_brk();
  }
  if (s) str_close(s); if (t) str_close(t);
  xf(a); xf(b);
  return r;
}
u16 BANKED(mc_cmp)(u8 full) {           /* both lists are sorted by name, the directories come first */
  u16 i, j; i16 c; Pane *p = pn, *q = pn + 1; u8 k;
  ea = xm(ESZ); eb = xm(ESZ); ntag = 0; li = 0; ik(3);
  for (k = 0; k < 2; k++) {
    p = pn + k;
    if (p->tags) for (i = 0; i < p->n; i++) { get(p, i, ea); if (ea->tag) { ea->tag = 0; if (p->seg) far_wr(p->seg, p->ix[i], ea, ESZ); else memcpy(p->mem + p->ix[i], ea, ESZ); } }
    p->tags = 0; p->tagsz = 0;
  }
  ntag = 0; p = pn;
  for (i = 0; i < p->n; i++) { get(p, i, ea); if (!(ea->e.attr & A_DIR)) break; }
  for (j = 0; j < q->n; j++) { get(q, j, eb); if (!(eb->e.attr & A_DIR)) break; }
  while (!intr && (i < p->n || j < q->n)) {
    if (i < p->n) get(p, i, ea);
    if (j < q->n) get(q, j, eb);
    c = i >= p->n ? 1 : j >= q->n ? -1 : strcmp(ea->e.name, eb->e.name);
    if (c < 0) tag(p, i++, ea);
    else if (c > 0) tag(q, j++, eb);
    else {
      if (ea->e.size != eb->e.size || (full && !same())) { tag(p, i, ea); tag(q, j, eb); }
      i++; j++;
    }
    con_brk();
  }
  intr = 0; xf(ea); xf(eb);
  return ntag;
}
#endif
