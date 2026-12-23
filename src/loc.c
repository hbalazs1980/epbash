/* locate: finds a name on the whole card, in a list made before (locate.db: a byte 1 and a directory, then the names in it, a directory with / behind it) */
#include "sh.h"
#ifdef HOST
#define b_loc_find loc_find
static cc sdir[] = "build";
#else
extern char *sdir;
extern u8 dk[27]; extern char (*dn)[12]; void drives(void); u8 curd(void);     /* (drv.c) */
#define CARD 3
#endif
#define SIG "EPLOCAT1\n"
static char *dbn(void) { char *p = xm(strlen(sdir) + 12); strcpy(p, sdir); if (*p && p[strlen(p) - 1] != '/') strcat(p, "/"); strcat(p, "locate.db"); return p; }
static u16 nf, nd;
static void walk(char *dir, Str *s, u8 deep) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); Vec sub; u16 i; u8 n;
  if (tty(1)) { outs("\r\033[K"); outn(nf); outs(" files   "); outs(dir); con_flush(); }
  vec_init(&sub); nd++;
  sputc(s, 1); sputn(s, dir, strlen(dir)); sputc(s, '\n');
  if (!fs_opendir(d, dir)) while (fs_readdir(d, e)) {
    con_brk(); chkint();
    if (e->name[0] == '.') continue;
    n = strlen(e->name); nf++;
    if (e->attr & A_DIR) { if (deep < 9 && strlen(dir) + n < 64) vec_add(&sub, sdup(e->name)); e->name[n++] = '/'; }
    e->name[n] = '\n'; sputn(s, e->name, n + 1);
  }
  xf(e); xf(d);
  for (i = 0; i < sub.n; i++) { char *t = joinpath(dir, sub.v[i]); walk(t, s, deep + 1); xf(t); }
  vec_free(&sub);
}
static u8 make(char **v, i16 n) {       /* the directories v, or the whole card */
  char *f = dbn(), *t, b[4]; Str *s = str_open(f, 1); i16 i;
  if (!s) { errfs("locate", f); xf(f); return 1; }
  nf = nd = 0; sputn(s, SIG, 9);
  if (n) for (i = 0; i < n; i++) { t = fs_abs(v[i]); walk(t, s, 0); xf(t); }
  else {
#ifdef HOST
    strcpy(b, "."); walk(b, s, 0);
#else
    u8 d, any = 0;
    drives(); xf(dn); b[1] = ':'; b[2] = '/'; b[3] = 0;
    for (d = 1; d < 27; d++) if (dk[d] == CARD) { b[0] = 'a' - 1 + d; any = 1; walk(b, s, 0); }
    if (!any) { b[0] = 'a' - 1 + curd(); walk(b, s, 0); }
#endif
  }
  werr = 0; str_close(s);
  if (tty(1)) outs("\r\033[K");
  outn(nf); outs(" files in "); outn(nd); outln(" directories");
  if (werr) { errs("locate", f, "the disk is full"); fs_unlink(f); xf(f); return 1; }
  xf(f);
  return 0;
}
#ifdef HOST
static u8 *fnd(u8 *p, u16 n, u8 c) { return memchr(p, c, n); }
#else
/* the first c in the n bytes from p, or 0 */
static u8 *fnd(u8 *p, u16 n, u8 c) __naked {
  (void)p; (void)n; (void)c;
__asm
	ld	c, e
	ld	b, d
	pop	de
	dec	sp
	pop	af		; a: c
	push	de
	ld	d, a
	ld	a, b
	or	c
	ld	a, d
	jr	z, 1$
	cpir
	jr	nz, 1$
	dec	hl
	ex	de, hl
	ret
1$:	ld	de, #0
	ret
__endasm;
}
#endif
static cc *pt; static char *probe; static u8 pl, wild, full, ups; static Vec *out_; static u16 cnt, maxn;
static char *dir_;                      /* the directory of the names, 80 bytes */
static void hit(char *l) {              /* a line without its LF */
  char *t = joinpath(dir_, l); u8 k = strlen(t), sl = k && t[k - 1] == '/', ok, j = full ? 0 : k - strlen(l); cc *q;       /* (SDCC 4.2 makes wrong code for pointer + a - b) */
  if (sl) t[k - 1] = 0;                 /* (a directory: without the / for the pattern) */
  q = t + j;
  ok = wild ? match(pt, q) : strstr(q, pt) != 0;
  if (ok && cnt < maxn) { if (sl) t[k - 1] = '/'; cnt++; if (out_) vec_add(out_, sdup(t)); else if (!ups) outln(t); }
  xf(t);
}
/* the names that match p: into v, or on the screen (v = 0). 1: there is no list, 2: damaged */
u8 BANKED(loc_find)(cc *p, Vec *v, u16 max, u8 count) {
  char *f = dbn(), *b, *q, *e, *l, *z, *pp, *a; i16 h = fs_open(f, 0); u16 bz = 8192, n, k = 0; i16 g; u8 c, best = 0;
  xf(f); if (h < 0) return 1;
  while (bz > 512 && bz > heap_free() / 3) bz >>= 1;
  b = xm(bz + 1); dir_ = xm(90); dir_[0] = 0; out_ = v; cnt = 0; maxn = max; ups = count;
  if (fs_read((u8)h, b, 9) != 9 || memcmp(b, SIG, 9)) { fs_close((u8)h); xf(b); xf(dir_); return 2; }
  pp = sdup(p); for (a = pp; *a; a++) *a = *a == '\\' ? '/' : lo((u8)*a);
  pt = pp; wild = strchr(pp, '*') || strchr(pp, '?') || strchr(pp, '['); full = strchr(pp, '/') != 0;
  /* the probe: the longest piece without a wildcard; without one, or for a whole path, every line is looked at */
  probe = xm(strlen(pp) + 1); probe[0] = 0;
  if (!full) for (a = pp; *a; ) {
    for (q = a; *q && !strchr("*?[", *q); q++) ;
    if (q - a > best) { best = (u8)(q - a); memcpy(probe, a, best); probe[best] = 0; }
    if (*q == '[') break;
    for (a = q; *a && strchr("*?", *a); a++) ;
  }
  pl = strlen(probe);
  for (;;) {
    con_brk(); chkint();
    g = fs_read((u8)h, b + k, bz - k); n = k + (g > 0 ? g : 0);
    if (!n) break;
    b[n] = 0; z = b + n;
    if (g > 0) while (z > b && z[-1] != '\n') z--;       /* whole lines only */
    if (z == b) { if (g <= 0 || n == bz) break; k = n; continue; }
    c = pl ? (u8)probe[0] : '\n';
    if (!pl) {                          /* line by line */
      for (l = b; l < z; l = e + 1) { e = (char *)fnd((u8 *)l, z - l, '\n'); if (!e) break; *e = 0; if (*l == 1) { strncpy(dir_, l + 1, 89); dir_[89] = 0; } else if (*l) hit(l); if (cnt >= maxn) goto end; }
    } else {
      a = b;                            /* a: the directory lines before it are done */
      for (q = b; q < z && (q = (char *)fnd((u8 *)q, z - q, c)) != 0; ) {
        if (memcmp(q, probe, pl)) { q++; continue; }
        for (l = q; l > b && l[-1] != '\n'; l--) ;
        e = (char *)fnd((u8 *)q, z - q, '\n'); if (!e) break;
        if (*l != 1) {
          f = q; while (f > a && *f != 1) f--;           /* the last directory line before it */
          if (*f == 1) { strncpy(dir_, f + 1, 89); dir_[89] = 0; f = strchr(dir_, '\n'); if (f) *f = 0; }
          a = l; *e = 0; hit(l); *e = '\n';
          if (cnt >= maxn) goto end;
        }
        q = e + 1;
      }
      f = z; while (f > a && *f != 1) f--;
      if (*f == 1) { strncpy(dir_, f + 1, 89); dir_[89] = 0; f = strchr(dir_, '\n'); if (f) *f = 0; }
    }
    if (g <= 0) break;
    k = b + n - z; memcpy(b, z, k);
  }
end:
  fs_close((u8)h); xf(b); xf(dir_); xf(pp); xf(probe);
  if (count) { outn(cnt); nl(); }
  return 0;
}
i16 BANKED(c_locate)(i16 n, char **v) {
  i16 i = 1; u8 u = 0, c = 0, r; u16 max = 0xFFFF; i16 st = 1; char *p;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'u') u = 1; else if (*p == 'c') c = 1; else if (*p == 'i') ;
    else if (*p == 'n') { max = (u16)atol_(p[1] ? p + 1 : i + 1 < n ? v[++i] : ""); break; }
    else goto use;
  }
  if (u) return make(v + i, n - i);
  if (i >= n) { use: outln("usage: locate [-c count] [-n max] name-or-pattern ...\n       locate -u [directory ...]   makes the list again"); return 2; }
  for (; i < n; i++) {
    r = b_loc_find(v[i], 0, max, c);
    if (r) { if (make(0, 0)) return 1; r = b_loc_find(v[i], 0, max, c); if (r) return 1; }        /* the first time */
    if (cnt) st = 0;
  }
  return st;
}
