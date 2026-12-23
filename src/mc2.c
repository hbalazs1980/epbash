/* mc: the help, the user menu (F2), the file search and the comparison of the directories */
#include "sh.h"
#ifndef HOST
#include "mc.h"
char *mcmd;
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }

/* ---- the lists ---------------------------------------------------- */
void BANKED(mc_put)(Pane *p, u16 k, Fe *e) { if (p->seg) far_wr(p->seg, k, e, ESZ); else memcpy(p->mem + k, e, ESZ); }
static cc *ext(cc *s) { s = strchr(s, '.'); return s ? s : ""; }
static i16 cmpe(Fe *a, Fe *b, u8 s) {
  i16 r = 0;
  if (a->e.name[0] == '.') return -1;
  if (b->e.name[0] == '.') return 1;
  if ((a->e.attr ^ b->e.attr) & A_DIR) return a->e.attr & A_DIR ? -1 : 1;
  if (s == 1) r = strcmp(ext(a->e.name), ext(b->e.name));
  else if (s == 2) r = a->e.size < b->e.size ? 1 : a->e.size > b->e.size ? -1 : 0;
  else if (s == 3) r = a->e.date != b->e.date ? (a->e.date < b->e.date ? 1 : -1) : a->e.time < b->e.time ? 1 : a->e.time > b->e.time ? -1 : 0;
  return r ? r : strcmp(a->e.name, b->e.name);
}
void BANKED(mc_drop)(Pane *p) { xf(p->ix); xf(p->mem); p->ix = 0; p->mem = 0; p->n = 0; }
static u8 od(Pane *p, Dir *d) {         /* opendir and readdir, for a ZIP too */
  char c; u8 r;
  if (!p->zl) return fs_opendir(d, dot);
  c = p->path[p->zl]; p->path[p->zl] = 0;
  r = zip_dir(p->path, p->path + p->zl + (c != 0), 0);
  p->path[p->zl] = c;
  return r;
}
static u8 rd(Pane *p, Dir *d, Ent *e) { return p->zl ? zip_dir(0, 0, e) : fs_readdir(d, e); }
u8 BANKED(mc_load)(Pane *p, cc *at_) {    /* reads the directory p->path (it is the current one) */
  Dir *d = xm(sizeof(Dir)); u16 n = 0, max, i, j, g, t, o = 0, *q; u8 dd = p->path[3] != 0, r;
  b_mc_drop(p); p->tags = 0; p->tagsz = 0; p->more = 0;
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
  p->n = n; p->ix = xm(n * 2 + 2);
  for (i = t = 0; i < n; i++, t += ESZ) p->ix[i] = t;
  for (g = 1; g < n / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) for (i = g; i < n; i++) {
    t = p->ix[i]; get(p, i, &f1);
    q = p->ix + i;
    for (j = i; j >= g; j -= g) { get(p, j - g, &f2); if (cmpe(&f2, &f1, p->sort) <= 0) break; *q = q[-(i16)g]; q -= g; }
    *q = t;
  }
  if (p->cur >= n) p->cur = n ? n - 1 : 0;
  if (at_) for (i = 0; i < n; i++) { get(p, i, &f1); if (eq(f1.e.name, at_)) { p->cur = i; break; } }
  if (p->cur < p->top || p->cur >= p->top + ROWS) p->top = p->cur > ROWS / 2 ? p->cur - ROWS / 2 : 0;
  return r;
}

void BANKED(mc_help)(void) {
  outs("\033[36mMidnight Commander for the Enterprise 128\033[0m\n"
    " UP DOWN       move            LEFT RIGHT    page up / down\n"
    " Ctrl-UP/DOWN  first / last    TAB           the other panel\n"
    " ENTER         open a directory, start a program (.com, .bas),\n"
    "               run a script (.sh), show any other file\n"
    " INS, Ctrl-T   select a file   + - *         select / unselect / invert\n\n"
    " F1 help       F2 menu         F3 view       F4 edit\n"
    " F5 copy       F6 rename/move  F7 mkdir      F8 delete\n"
    " SHIFT-F1 (F9) sort order      SHIFT-F2 (F10) quit\n"
    " ESC and a digit works as a function key (ESC 0 = F10), ESC ESC clears.\n"
    " Ctrl-S quick search: type the beginning of the name, Ctrl-S = next one\n"
    " Ctrl-F find a file  Ctrl-W find on the whole card   Ctrl-L change drive\n"
    " Ctrl-D compare the directories  Ctrl-U swap the panels  Ctrl-R read again\n"
    " Ctrl-E the same directory in both\n\n"
    " ENTER on a ZIP or a disk image (.img, .dsk) opens it like a directory: F5\n"
    " copies files out, F3 shows them. F3 on a BASIC program lists it.\n"
    " ENTER on a picture (.pic, .scr) shows it, on music (.pt3, .psg, .m3u) plays.\n"
    " F2, 5 makes a ZIP. F2, 8 brings the other directory up to date (sync).\n"
    " F8, T puts the files into the trash (trash -l, trash -r).\n"
    " Type a command, ENTER runs it. ALT-ENTER or Ctrl-P puts the file name there.\n");
}
/* a list in a box: the chosen line or -1; hot: the first character of a line chooses it */
static i16 pick(cc *title, Vec *v, u8 hot) {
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
    if (c == 0xB0) { if (cur) cur--; else cur = v->n - 1; }
    else if (c == 0xB4) { if (++cur >= v->n) cur = 0; }
    else if (c == 0xB8 || c == 0xB1) cur = cur > h ? cur - h : 0;
    else if (c == 0xBC || c == 0xB5) { cur += h; if (cur >= v->n) cur = v->n - 1; }
    else if (hot) for (k = 0; k < v->n; k++) if (lo((u8)v->v[k][0]) == lo((u8)c)) return k;
  }
}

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
static cc *const own[] = { "1  Find a file                Ctrl-F", "2  Compare the directories    Ctrl-D", "3  Change the drive           Ctrl-L", "4  Go to a name               Ctrl-S",
  "5  Pack into a ZIP file", "6  Games", "7  The trash", "8  Update the other directory from this one (sync)",
  "9  Find on the whole card     Ctrl-W", "0  Read the names on the card again (for 9)" };
static const u8 okey[] = { K_FIND, K_CMP, K_DRV, K_QS, K_ZIP, 0, 0, 0, K_LOC };
u8 BANKED(mc_menu)(void) {              /* 0, K_RUN (the commands are in mcmd) or the key of one of the functions */
  Vec v; Str *s = mnu(); char *l; i16 k, u = 0; u8 i; Sb b;
  vec_init(&v);
  if (s) {
    while ((l = sgets_(s)) != 0) if (head(l) && v.n < 60) vec_add(&v, l); else xf(l);
    str_close(s);
  }
  u = v.n;
  for (i = 0; i < 10; i++) vec_add(&v, sdup(own[i]));
  k = pick("Menu", &v, 1); vec_free(&v);
  if (k < 0) return 0;
  k -= u;
  if (k == 7) {                         /* it only adds and replaces, nothing is deleted there */
    sb_init(&b); subst(&b, "read -r -p \"Copy the new and changed files to %D? (y/n) \" a; [ \"$a\" = y ] && sync %d %D");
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
  k = pick("Found: ENTER goes there", &res, 0);
  if (k >= 0 && res.v[k][0] != '(') {
    p[0] = 0; q = res.v[k]; if (q[strlen(q) - 1] == '/') q[strlen(q) - 1] = 0;
    r = sdup(basen(q)); q[strlen(q) - strlen(r)] = 0; if (strlen(q) > 3) q[strlen(q) - 1] = 0;
    strcpy(a->path, q);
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
