/* file tools */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
static i16 usage(char **v, cc *u) { errs("usage", v[0], u); return 2; }
static u8 isdir(cc *p) { Ent *e = xm(sizeof(Ent)); u8 r = !fs_stat(p, e) && (e->attr & A_DIR); xf(e); return r; }
static u8 yes(cc *q, cc *f) { i16 c, d; Str *o = fd[1]; fd[1] = fd[2]; outs(q); outs(" `"); outs(f); outs("'? "); con_flush(); fd[1] = o; c = d = sgetc(tty(0) ? con : fd[0]); while (d >= 0 && d != '\n') d = sgetc(tty(0) ? con : fd[0]); return (c | 32) == 'y' || (c | 32) == 'i'; }

/* ---- ls ----------------------------------------------------------- */
static u8 la, ll, l1, lr, lt, lS, lh, ld, lp, lR;
typedef struct Le { struct Le *next; Ent e; char *nm; } Le;
static i16 lcmp(Le *a, Le *b) {
  i16 r = 0;
  if (lt) r = a->e.date != b->e.date ? (a->e.date < b->e.date ? 1 : -1) : a->e.time != b->e.time ? (a->e.time < b->e.time ? 1 : -1) : 0;
  if (lS) r = a->e.size != b->e.size ? (a->e.size < b->e.size ? 1 : -1) : 0;
  if (!r) r = strcmp(a->nm, b->nm);
  return lr ? -r : r;
}
static void lins(Le **l, Ent *e, cc *nm) {
  Le *x = xm(sizeof(Le));
  memcpy(&x->e, e, sizeof(Ent)); x->nm = sdup(nm);
  x->next = *l; *l = x;
}
static Le *lsort(Le *l) {               /* halves, merged */
  Le *a, *b = l, *h, **q = &h;
  if (!l || !l->next) return l;
  for (a = l->next; a && a->next; a = a->next->next) b = b->next;
  a = b->next; b->next = 0; b = lsort(a); a = lsort(l);
  while (a && b) if (lcmp(a, b) < 0) { *q = a; q = &a->next; a = *q; } else { *q = b; q = &b->next; b = *q; }
  *q = a ? a : b;
  return h;
}
static void human(u32 s, char *t) {
  if (!lh || s < 1024) { ltoa10(s, t); return; }
  if (s < 10240) { u16 k = (u16)((s * 10 + 1023) >> 10); ltoa10(k / 10, t); t += strlen(t); *t++ = '.'; *t++ = '0' + k % 10; *t++ = 'K'; *t = 0; }
  else { ltoa10((s + 1023) >> 10, t); strcat(t, "K"); }
}
static void lname(Le *x) {
  u8 d = x->e.attr & A_DIR, c = tty(1); cc *p = strrchr(x->nm, '.');
  if (c) { if (d) outs("\033[36m"); else if (p && (eq(p, ".com") || eq(p, ".sh") || eq(p, ".bas"))) outs("\033[32m"); else if (p && (eq(p, ".zip") || eq(p, ".tar") || eq(p, ".tgz") || eq(p, ".gz"))) outs("\033[33m"); }
  outs(x->nm); if (d && lp) outc('/');
  if (c) outs("\033[0m");
}
static void lshow(Le *l) {
  Le *x, **a; u16 n = 0, w = 0, k, rows, cols, r, c; char t[12]; Sb b; char *s;
  if (ll) {
    for (x = l; x; x = x->next) {
      outc(x->e.attr & A_DIR ? 'd' : '-'); outs("r"); outc(x->e.attr & A_RO ? '-' : 'w'); outc(x->e.attr & A_HID ? 'h' : '-'); outc(x->e.attr & A_SYS ? 's' : '-'); outc(x->e.attr & A_ARC ? 'a' : '-');
      human(x->e.size, t); outpad(t, -9); outs("  ");
      sb_init(&b); s = sdup("%Y-%m-%d %H:%M  "); date_text(s, &b, x->e.time, x->e.date); xf(s); s = sb_done(&b); outs(s); xf(s);
      lname(x); nl();
    }
  } else if (l1 || !tty(1)) for (x = l; x; x = x->next) { lname(x); nl(); }
  else {
    for (x = l; x; x = x->next) { n++; k = strlen(x->nm) + (x->e.attr & A_DIR && lp ? 1 : 0); if (k > w) w = k; }
    if (!n) return;
    a = xm(n * sizeof(Le *)); for (k = 0, x = l; x; x = x->next) a[k++] = x;
    w += 2; cols = 80 / w; if (!cols) cols = 1; rows = (n + cols - 1) / cols;
    for (r = 0; r < rows; r++) {
      for (c = 0; (k = c * rows + r) < n; c++) { lname(a[k]); if (k + rows < n) { k = strlen(a[k]->nm) + (a[k]->e.attr & A_DIR && lp ? 1 : 0); for (; k < w; k++) outc(' '); } }
      nl();
    }
    xf(a);
  }
}
static void lfree(Le *l) { Le *x; for (; l; l = x) { x = l->next; xf(l->nm); xf(l); } }
static u8 ldir(cc *path, u8 head, u8 *first) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); Le *l = 0, *x; u8 r;
  r = fs_opendir(d, path);
  if (r) { errfs("ls", path); xf(d); xf(e); return 1; }
  while (fs_readdir(d, e)) if (la || (e->name[0] != '.' && !(e->attr & (A_HID | A_SYS)))) lins(&l, e, e->name);
  if (head) { if (!*first) nl(); outs(*path ? path : "."); outln(":"); }
  *first = 0;
  xf(d); xf(e);
  l = lsort(l); lshow(l);
  if (lR) for (x = l; x; x = x->next) if (x->e.attr & A_DIR) { char *p = joinpath(*path ? path : ".", x->nm); ldir(p, 1, first); xf(p); }
  lfree(l);
  return 0;
}
B(c_ls) {
  i16 i = 1, k, st = 0; char *p; Le *f = 0; Ent *e; u8 first = 1; Vec s;
  la = ll = l1 = lr = lt = lS = lh = ld = lp = lR = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) switch (*p) {
    case 'a': case 'A': la = 1; break; case 'l': ll = 1; break; case '1': l1 = 1; break; case 'r': lr = 1; break;
    case 't': lt = 1; break; case 'S': lS = 1; break; case 'h': lh = 1; break; case 'd': ld = 1; break;
    case 'F': case 'p': lp = 1; break; case 'R': lR = 1; break; case 'C': break;
    default: return usage(v, "[-al1rtShdpR] [file ...]");
  }
  if (tty(1)) lp = 1;
  if (i >= n) { if (ld) { outln("."); return 0; } return ldir("", lR, &first); }
  e = xm(sizeof(Ent)); vec_init(&s);
  for (k = i; k < n; k++) {
    if (fs_stat(v[k], e)) { errfs("ls", v[k]); st = 2; }
    else if (!(e->attr & A_DIR) || ld) lins(&f, e, v[k]);
    else vec_add(&s, v[k]);
  }
  xf(e);
  if (f) { f = lsort(f); lshow(f); lfree(f); first = 0; }
  vec_sort(&s, 0);
  for (k = 0; k < (i16)s.n; k++) if (ldir(s.v[k], n - i > 1 || lR, &first)) st = 2;
  xf(s.v);
  return st;
}

/* ---- cp mv rm ----------------------------------------------------- */
#define CBUF 1024
static u8 vb;
#ifndef HOST
extern u8 fs_seg;
/* how much of a long file is copied: in the last line of mc, or with cp -v */
static void prog(u32 d, u32 s, u8 *o) {
  char b[40]; u8 p, i, k;
  while (s > 0xFFFFul) { s >>= 1; d >>= 1; }
  p = s ? (u8)(d * 100 / s) : 100; if (p == *o || (!mc_on && !(vb && tty(1)))) return;
  *o = p; k = 0;
  if (mc_on) { b[0] = 27; b[1] = '='; b[2] = 22 + 33; b[3] = 38 + 33; k = 4; } else b[k++] = '\r';
  b[k++] = '[';
  for (i = 0; i < 20; i++) b[k++] = i < p / 5 ? '#' : '.';
  b[k++] = ']'; b[k++] = ' '; ltoa10(p, b + k); strcat(b, "%"); k = strlen(b);
  if (mc_on) scr_put(b, k); else { outs(b); if (p == 100) outs("\r\033[K"); con_flush(); }
}
#endif
static u8 mving; static cc *cpn(void) { return mving ? "mv" : "cp"; }
/* The file a, whose entry e came from fs_stat or fs_readdir in the call just before (so nobody searches for it again): 0 ok, errors are printed.
   e: heap, stays, but it is changed */
static i16 cfile(cc *a, cc *b, Ent *e) {
  i16 h, g, k; char *t; u8 r = 1;
#ifndef HOST
  u8 o = 255; u16 sg; u32 dn = 0;
#endif
  t = xm(CBUF);                         /* (first: when there is no memory, nothing is touched) */
  h = fs_open(a, 5);
  if (h < 0) { errfs(cpn(), a); xf(t); return 1; }
  if (vb) { outs(a); outs(" -> "); outln(b); }
  g = fs_open(b, 1);
  if (g < 0) { errfs(cpn(), b); fs_close((u8)h); xf(t); return 1; }
#ifndef HOST
  sg = 0;
  if (e->size > 4096 && (sg = seg_get()) != 0) for (;;) {                /* 16 KB at once through a RAM segment */
    if (e->size > 20000) prog(dn, e->size, &o);
    fs_seg = (u8)sg; k = fs_read((u8)h, (void *)0x4000, 16384); fs_seg = 0;
    if (k <= 0) { r = k < 0; break; }
    fs_seg = (u8)sg; r = fs_write((u8)g, (void *)0x4000, k) != k; fs_seg = 0;
    if (r) { errfs(cpn(), b); break; }
    r = 1; dn += k; con_brk(); if (intr) break;
  }
  if (sg) seg_put((u8)sg);
  else
#endif
  for (;;) {
    k = fs_read((u8)h, t, CBUF);
    if (k <= 0) { r = k < 0; break; }
    if (fs_write((u8)g, t, k) != k) { errfs(cpn(), b); break; }
#ifndef HOST
    con_brk();
    if (e->size > 20000) { dn += k; prog(dn, e->size, &o); }
#endif
    if (intr) break;
  }
  fs_close((u8)h); if (fs_close((u8)g)) r = 1;
  if (r) fs_unlink(b);
  else fs_setattr(0, e->attr | A_ARC, e->time, e->date);
  xf(t);
  if (!mc_on) chkint();                 /* (mc looks at intr itself) */
  return r;
}
i16 BANKED(copy_file)(cc *a, cc *b) {
  Ent *e = xm(sizeof(Ent)); i16 r = 1;
  if (fs_stat(a, e)) errfs(cpn(), a);
  else if (e->attr & A_DIR) errs(cpn(), a, "is a directory");
  else r = cfile(a, b, e);
  xf(e); return r;
}
static u8 same(cc *a, cc *b) { while (*a && lo(*a) == lo(*b)) a++, b++; return *a == *b; }
static char *target(cc *src_, cc *dst) { char *t; if (!isdir(dst)) return sdup(dst); t = sdup(src_); { u16 l = strlen(t); if (l > 1 && t[l - 1] == '/') t[l - 1] = 0; } { char *r = joinpath(dst, basen(t)); xf(t); return r; } }
u8 BANKED(clash)(cc *a, cc *b) {
  char *x = fs_abs(a), *y = fs_abs(b); u16 l = strlen(x); u8 r = 0;
  if (eq(x, y)) r = 1; else if (!strncmp(x, y, l) && (y[l] == '/' || x[l - 1] == '/')) r = 2;
  xf(x); xf(y);
  return r;
}
static i16 ctree(cc *a, cc *b, Ent *e) {        /* a file or a whole directory; e: see cfile */
  Dir *d; char *x, *y; i16 st = 0;
  if (!(e->attr & A_DIR)) return cfile(a, b, e);
  if (!isdir(b) && fs_mkdir(b)) { errfs(cpn(), b); return 1; }
  d = xm(sizeof(Dir));
  if (fs_opendir(d, a)) { errfs(cpn(), a); st = 1; }
  else {                                /* (nothing is written into a meanwhile, see clash: d keeps its place) */
    while (!intr && fs_readdir(d, e)) { x = joinpath(a, e->name); y = joinpath(b, e->name); if (ctree(x, y, e)) st = 1; xf(x); xf(y); }
#ifndef HOST
    if (d->first && !intr) { errs(cpn(), a, "cannot read the whole directory"); st = 1; }
#endif
    if (intr) st = 1;
  }
  xf(d);
  return st;
}
i16 BANKED(copy_tree)(cc *a, cc *b) {
  if (clash(a, b)) { errs("cp", a, "the source and the target are the same"); return 1; }
  { Ent *e = xm(sizeof(Ent)); i16 r = 1; if (fs_stat(a, e)) errfs(cpn(), a); else r = ctree(a, b, e); xf(e); return r; }
}
B(c_cp) {
  i16 i = 1, st = 0; char *p, *t; u8 rec = 0, ask = 0; Ent *e;
  vb = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) { if ((*p | 32) == 'r' || *p == 'a') rec = 1; else if (*p == 'v') vb = 1; else if (*p == 'i') ask = 1; else if (*p != 'f' && *p != 'p') return usage(v, "[-riv] source ... target"); }
  if (n - i < 2) return usage(v, "[-riv] source ... target");
  if (n - i > 2 && !isdir(v[n - 1])) { errs("cp", v[n - 1], "not a directory"); return 1; }
  e = xm(sizeof(Ent));
  for (; i < n - 1; i++) {
    if (fs_stat(v[i], e)) { errfs(cpn(), v[i]); st = 1; continue; }
    if ((e->attr & A_DIR) && !rec) { errs("cp", v[i], "is a directory (use -r)"); st = 1; continue; }
    t = target(v[i], v[n - 1]);
    if (ask && !fs_stat(t, e) && !yes("cp: overwrite", t)) ;
    else if (copy_tree(v[i], t)) st = 1;
    xf(t);
  }
  xf(e);
  return st;
}
static i16 rtree(cc *a, u8 dir) {
  Dir *d; Ent *e; Vec l; u16 i; char *x; i16 st = 0;
  if (dir) {
    d = xm(sizeof(Dir)); e = xm(sizeof(Ent)); vec_init(&l);
    if (!fs_opendir(d, a)) while (fs_readdir(d, e)) { x = xm(strlen(e->name) + 2); *x = e->attr & A_DIR ? 'd' : 'f'; strcpy(x + 1, e->name); vec_add(&l, x); }
    xf(d); xf(e);
    for (i = 0; i < l.n; i++) { x = joinpath(a, l.v[i] + 1); if (!mc_on) chkint(); if (intr || rtree(x, *l.v[i] == 'd')) st = 1; xf(x); }
    vec_free(&l);
    if (intr) return 1;
  }
  if (vb) { outs("removed "); outln(a); }
  if (fs_unlink(a)) { errfs("rm", a); st = 1; }
  return st;
}
i16 BANKED(rm_tree)(cc *a) { return rtree(a, isdir(a)); }
/* move or rename; over the drive limit: copy and delete */
i16 BANKED(move_file)(cc *a, cc *b) {
  char *db, *da, *nm; i16 st = 0; Ent *e; u8 ex;
  if (clash(a, b)) { errs("mv", a, "the source and the target are the same"); return 1; }
  e = xm(sizeof(Ent)); ex = !fs_stat(b, e) && !(e->attr & A_DIR); xf(e);
  db = sdup(b); db[basen(b) - b] = 0; da = sdup(a); da[basen(a) - a] = 0; nm = (char *)basen(b);
  if (ex && fs_unlink(b)) { errfs("mv", b); st = 1; }
  else if (same(da, db)) { if (fs_rename(a, nm)) { errfs("mv", a); st = 1; } }
  else {
    u16 l = strlen(db); if (l > 1 && db[l - 1] == '/' && db[l - 2] != ':') db[l - 1] = 0;
    if (same(basen(a), nm) && !fs_move(a, *db ? db : dot)) ;
    else {
      mving = 1; st = copy_tree(a, b); mving = 0;
      if (!st && !intr) st = rm_tree(a);
    }
  }
  xf(db); xf(da);
  return st;
}
B(c_mv) {
  i16 i = 1, st = 0; char *p, *t; u8 ask = 0; Ent *e;
  vb = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) if (*p == 'i') ask = 1; else if (*p == 'v') vb = 1; else if (*p != 'f') return usage(v, "[-iv] source ... target");
  if (n - i < 2) return usage(v, "[-iv] source ... target");
  if (n - i > 2 && !isdir(v[n - 1])) { errs("mv", v[n - 1], "not a directory"); return 1; }
  e = xm(sizeof(Ent));
  for (; i < n - 1; i++) {
    if (fs_stat(v[i], e)) { errfs("mv", v[i]); st = 1; continue; }
    t = target(v[i], v[n - 1]);
    if (ask && !fs_stat(t, e) && !yes("mv: overwrite", t)) ;
    else if (move_file(v[i], t)) st = 1;
    xf(t);
  }
  xf(e);
  return st;
}
B(c_rm) {
  i16 i = 1, st = 0; char *p; u8 rec = 0, f = 0, ask = 0; Ent *e;
  vb = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) { if ((*p | 32) == 'r') rec = 1; else if (*p == 'f') f = 1; else if (*p == 'i') ask = 1; else if (*p == 'v') vb = 1; else return usage(v, "[-rfiv] file ..."); }
  if (i >= n && !f) return usage(v, "[-rfiv] file ...");
  e = xm(sizeof(Ent));
  for (; i < n; i++) {
    if (fs_stat(v[i], e)) { if (!f) { errfs("rm", v[i]); st = 1; } continue; }
    if ((e->attr & A_DIR) && !rec) { errs("rm", v[i], "is a directory (use -r)"); st = 1; continue; }
    p = (char *)basen(v[i]);
    if ((e->attr & A_DIR) && (eq(p, ".") || eq(p, "..") || eq(v[i], "/") || (v[i][1] == ':' && (!v[i][2] || eq(v[i] + 2, "/"))))) { errs("rm", v[i], "refusing to remove"); st = 1; continue; }
    if (ask && !yes("rm: remove", v[i])) continue;
    if (rm_tree(v[i])) st = 1;
  }
  xf(e);
  return st;
}
B(c_mkdir) {
  i16 i = 1, st = 0; u8 par = 0; char *p;
  if (i < n && eq(v[i], "-p")) { par = 1; i++; }
  if (i >= n) return usage(v, "[-p] directory ...");
  for (; i < n; i++) {
    if (par) for (p = v[i] + 1; *p; p++) if (*p == '/' && p[1] && p[-1] != ':') { *p = 0; if (!isdir(v[i])) fs_mkdir(v[i]); *p = '/'; }
    if (par && isdir(v[i])) continue;
    if (fs_mkdir(v[i])) { errfs("mkdir", v[i]); st = 1; }
  }
  return st;
}
B(c_rmdir) {
  i16 i, st = 0;
  if (n < 2) return usage(v, "directory ...");
  for (i = 1; i < n; i++) { if (!isdir(v[i])) { errs("rmdir", v[i], "not a directory"); st = 1; } else if (fs_unlink(v[i])) { errfs("rmdir", v[i]); st = 1; } }
  return st;
}
static u16 fdate(u8 *t) { return ((u16)t[5] << 9) | ((u16)t[4] << 5) | t[3]; }
static u16 ftime(u8 *t) { return ((u16)t[2] << 11) | ((u16)t[1] << 5) | (t[0] >> 1); }
B(c_touch) {
  i16 i, st = 0, h; Ent *e = xm(sizeof(Ent)); u8 t[6];
  hal_time(t);
  for (i = 1; i < n; i++) {
    if (!fs_stat(v[i], e)) { if (e->attr & A_DIR || !fs_setattr(v[i], e->attr, ftime(t), fdate(t))) continue; }
    else { h = fs_open(v[i], 1); if (h >= 0 && !fs_close((u8)h)) continue; }
    errfs("touch", v[i]); st = 1;
  }
  xf(e);
  return st;
}
B(c_chmod) {                            /* +r -w ... or a FAT attribute list */
  i16 i, st = 0; Ent *e = xm(sizeof(Ent)); u8 on, a; char *p; u8 at;
  if (n < 3) { xf(e); return usage(v, "[+-][whsa] file ...   (w: writable, h: hidden, s: system, a: archive)"); }
  for (i = 2; i < n; i++) {
    if (fs_stat(v[i], e)) { errfs("chmod", v[i]); st = 1; continue; }
    at = e->attr; on = 1;
    for (p = v[1]; *p; p++) {
      if (*p == '+') on = 1; else if (*p == '-') on = 0;
      else { a = *p == 'w' ? A_RO : *p == 'h' ? A_HID : *p == 's' ? A_SYS : *p == 'a' ? A_ARC : 0; if ((*p == 'w') != on) at |= a; else at &= ~a; }
    }
    if (fs_setattr(v[i], at, e->time, e->date)) { errfs("chmod", v[i]); st = 1; }
  }
  xf(e);
  return st;
}

/* ---- find --------------------------------------------------------- */
static char *fnm, **fex; static i16 fexn; static u8 fty, fdel, fprt, fmax, finm; static i32 fsz; static char fsc;
static void ftest(cc *path, Ent *e) {
  cc *b = basen(path); Vec a; i16 i;
  if (fnm) { nocase = finm; i = match(fnm, b); nocase = 0; if (!i) return; }
  if (fty && (fty == 'd') != ((e->attr & A_DIR) != 0)) return;
  if (fsc) { if (e->attr & A_DIR) return; if (fsc == '+' ? (i32)e->size <= fsz : fsc == '-' ? (i32)e->size >= fsz : (i32)e->size != fsz) return; }
  if (fex) {
    vec_init(&a);
    for (i = 0; i < fexn; i++) { char *p = strstr(fex[i], "{}"); if (p) { Sb s; cc *q; sb_init(&s); for (q = fex[i]; q < p; q++) sb_c(&s, *q); sb_s(&s, path); sb_s(&s, p + 2); vec_add(&a, sb_done(&s)); } else vec_add(&a, sdup(fex[i])); }
    if (a.n) run_argv(a.v, a.n);
    vec_free(&a);
  }
  if (fdel) rm_tree(path);
  if (fprt) outln(path);
}
static void fwalk(cc *path, u8 lvl) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); Le *l = 0, *x; char *p;
  la = 1; lt = lS = lr = 0;
  if (!fs_opendir(d, path)) while (fs_readdir(d, e)) lins(&l, e, e->name);
  xf(d); xf(e);
  for (x = l; x; x = x->next) {
    p = joinpath(path, x->nm);
    if (!fdel) ftest(p, &x->e);
    if ((x->e.attr & A_DIR) && lvl < fmax) fwalk(p, lvl + 1);
    if (fdel) ftest(p, &x->e);
    xf(p);
    if (flow) break;
  }
  lfree(l);
}
B(c_find) {
  i16 i = 1, np, k; Ent *e = xm(sizeof(Ent)); i16 st = 0; static cc *const dot[] = { "." }; char **ps = v + 1;
  fnm = 0; fex = 0; fty = fdel = finm = 0; fprt = 1; fmax = 255; fsc = 0;
  while (i < n && v[i][0] != '-') i++;
  np = i - 1; if (!np) { ps = (char **)dot; np = 1; }
  for (; i < n; i++) {
    if (eq(v[i], "-print")) { fprt = 1; continue; }
    if (eq(v[i], "-delete")) { fdel = 1; fprt = 0; continue; }
    if (i + 1 >= n) { xf(e); return usage(v, "[dir ...] [-name pat] [-type f|d] [-size [+-]N[k]] [-maxdepth N] [-delete] [-exec cmd {} ;]"); }
    if (eq(v[i], "-name")) fnm = v[++i]; else if (eq(v[i], "-iname")) { fnm = v[++i]; finm = 1; }
    else if (eq(v[i], "-type")) fty = v[++i][0]; else if (eq(v[i], "-maxdepth")) fmax = (u8)atol_(v[++i]);
    else if (eq(v[i], "-size")) { char *p = v[++i]; fsc = '='; if (*p == '+' || *p == '-') fsc = *p++; fsz = atol_(p); while (isdg((u8)*p)) p++; if (*p == 'k') fsz <<= 10; }
    else if (eq(v[i], "-exec")) { fex = v + i + 1; for (fexn = 0; i + 1 < n && !eq(v[i + 1], ";"); i++) fexn++; i++; fprt = 0; }
    else { errs("find", v[i], "unknown predicate"); xf(e); return 1; }
  }
  for (k = 0; k < np; k++) {
    if (fs_stat(ps[k], e)) { errfs("find", ps[k]); st = 1; continue; }
    if (!fdel) ftest(ps[k], e);
    if ((e->attr & A_DIR) && fmax) fwalk(ps[k], 1);
  }
  xf(e);
  return st;
}
