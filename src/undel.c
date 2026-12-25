/* undelete: brings back deleted files. It only reads the FAT and the directories (sector by sector, as check does): the file that comes back
   is written by the ordinary calls of EXDOS, on another drive piece by piece, on the same one after all of it is in the memory */
#include "sh.h"
#ifdef HOST
u8 *host_seg(u8 s);
#define seg_force() 0
#else
#include "hal.h"
extern u8 fseg, wdrv; void fldrv(u8 d); u8 curd(void);
#endif
extern u8 fs_seg;
#define FATW 8192                       /* the segment: 8 KB for a sector of a directory, then 16 sectors of the FAT */
typedef struct { u16 c; u8 del, s, i, end; } It;        /* a walk in a directory: the cluster (0: the root), it is deleted itself; sector, entry */
typedef struct {
  u8 f16, spc, nf, spf, drv, lfv, sh, seg; u16 fat1, root, data, ents, max, win; i16 h; u32 bs;
  u8 b[512], lf[32], e[32]; char nm[14], to[110];
  u8 best, all; u16 num, cnt, bnum, bd, bt, done, bad;
} Und;
static Und *k; static Str *hs;          /* holds the segments, so that they are given back after an abort too */
static u8 getseg(u8 frc) {              /* 1: it must be, 2: even the segment of a code bank */
  u8 s = (u8)seg_get(); if (!s && frc) s = seg_force();
  if (s) hs->segs[hs->nseg++] = s; else if (frc == 1) { errs("undelete", 0, "out of memory"); sh_abort(1); }
  return s;
}
/* ---- the disk, only reading ---------------------------------------- */
static u8 rds(u32 n, u8 c, u8 sg, u16 off) {    /* c sectors from the number n on. 0 = ok */
#ifndef HOST
  if (k->h < 0) {
    u8 e; fr.de = (u16)n; fr.hl = (u16)c << 8 | k->drv; fr.ix = 0x4000 | off; fseg = sg; e = fish(18); fseg = 0;
    if (e) fs_err = e;
    return e != 0;
  }
  { u8 e; fs_seek((u8)k->h, n << 9); fs_seg = sg; e = fs_read((u8)k->h, (void *)(0x4000 | off), (u16)c << 9) != (i16)((u16)c << 9); fs_seg = 0; return e; }
#else
  fs_seek((u8)k->h, n << 9); return fs_read((u8)k->h, host_seg(sg) + off, (u16)c << 9) != (u16)c << 9;
#endif
}
static u8 used(u16 c) {                 /* the cluster c is in use, or it can't be known */
  u16 v = 1, w, a;
  if (c < 2 || c >= k->max) return 1;
  if (k->f16) { w = c >> 12; a = (c & 0xFFF) << 1; } else { w = 0; a = c + (c >> 1); }
  if (w != k->win) {
    u8 n = 16; k->win = 0xFFFF; if (k->spf - (w << 4) < 16) n = (u8)(k->spf - (w << 4));
    if (rds(k->fat1 + (w << 4), n, k->seg, FATW)) return 1;
    k->win = w;
  }
  far_rd(k->seg, FATW + a, &v, 2);
  if (!k->f16) v = c & 1 ? v >> 4 : v & 0xFFF;
  return v != 0;
}
static u16 nxt(u16 c) {                 /* the next cluster of a living directory, 0: no more */
  u16 v = 0;
  used(c); if (k->win == 0xFFFF) return 0;
  far_rd(k->seg, FATW + (k->f16 ? (c & 0xFFF) << 1 : c + (c >> 1)), &v, 2);
  if (!k->f16) v = c & 1 ? v >> 4 : v & 0xFFF;
  return v < 2 || v >= k->max ? 0 : v;
}
static u32 sec(u16 c) { return k->data + (u32)(c - 2) * k->spc; }
static u8 bsec(u32 n) {                 /* the sector n in k->b */
  if (n == k->bs) return 0;
  k->bs = 0xFFFFFFFF;
  if (rds(n, 1, k->seg, 0)) return 1;
  far_rd(k->seg, 0, k->b, 512); k->bs = n; return 0;
}
static u8 good(u8 *e) { u8 i; for (i = 1; i < 11; i++) if (e[i] < 32 || strchr("\"*+,/:;<=>?[\\]|", e[i]) || (e[i] >= 'a' && e[i] <= 'z')) return 0; return !(e[11] & 0xC8); }
static void it(It *t, u16 c, u8 del) { t->c = c; t->del = del; t->s = t->i = t->end = 0; }
/* the next entry (in k->b, only until the next sector), 0: the end. The long name before it (written on a PC) is kept in k->lf */
static u8 *ent(It *t) {
  u8 *e, m; u16 n;
  for (k->lfv = 0; !t->end; ) {
    if (t->i == 16) {
      t->i = 0; t->s++; m = t->c ? k->spc : (u8)((k->ents + 15) >> 4);
      if (t->s >= m) {
        t->s = 0; if (!t->c) break;
        if (t->del) { n = t->c + 1; if (used(n) || bsec(sec(n)) || !good(k->b) || k->b[0] == '.') n = 0; } else n = nxt(t->c);     /* (a deleted one: the free cluster behind it, if it has entries) */
        if (!(t->c = n)) break;
      }
    }
    if (bsec((t->c ? sec(t->c) : k->root) + t->s)) { errfs("undelete", 0); break; }
    e = k->b + ((u16)t->i++ << 5);
    if (!e[0]) break;
    if ((e[11] & 0x3F) == 0x0F) { memcpy(k->lf, e, 32); k->lfv = 1; continue; }
    if (e[0] == '.' || !good(e)) { k->lfv = 0; continue; }
    return e;
  }
  t->end = 1; return 0;
}
/* ---- an entry: k->e ------------------------------------------------- */
static char first(void) {               /* its first letter, 0: nobody knows it. The long name has it, and a sum of all the letters */
  u8 i, s, c = k->e[0];
  if (c != 0xE5) return lo(c);
  if (!k->lfv || (c = up(k->lf[1])) <= 32 || c > 126) return 0;
  for (s = c, i = 1; i < 11; i++) s = (u8)(s >> 1 | s << 7) + k->e[i];
  return s == k->lf[13] ? lo(c) : 0;
}
static void name(char c) {              /* -> k->nm, with c as the first letter */
  u8 i; char *q = k->nm;
  *q++ = c;
  for (i = 1; i < 11; i++) { if (i == 8 && k->e[8] != ' ') *q++ = '.'; if (k->e[i] != ' ') *q++ = lo(k->e[i]); }
  *q = 0;
}
#define EC (*(u16 *)(k->e + 26))
#define EZ (*(u32 *)(k->e + 28))
#define ISD (k->e[11] & A_DIR)
static u16 clus(void) { return (u16)((EZ + ((u32)k->spc << 9) - 1) >> k->sh); }
/* 0: all of its clusters are free, 1: they are free but others are between them, 2: others use them */
static u8 state(void) {
  u16 c = EC, n; u8 r = 0;
  if (ISD) return used(c) || bsec(sec(c)) || k->b[0] != '.' || *(u16 *)(k->b + 26) != c ? 2 : 0;
  if (!EZ) return 0;
  if (used(c)) return 2;
  for (n = clus(); --n; ) {
    c++; con_brk(); chkint();
    while (used(c)) { r = 1; if (++c >= k->max) return 2; }
  }
  return r;
}
static cc *const st_[] = { "good", "doubtful", "overwritten" };
static void line(void) {
  u8 r; char x[12], c = first();
  name(c ? c : '?'); r = state();
  if (r < 2) k->done++;
  ltoa10(k->num, x); outpad(x, -4); outs("  "); if (ISD) strcat(k->nm, "/"); outpad(k->nm, 14);
  if (ISD) strcpy(x, "<dir>"); else ltoa10(EZ, x);
  outpad(x, -9); outs("  ");
  { Sb b; char *f = sdup("%Y-%m-%d %H:%M"), *t; sb_init(&b); date_text(f, &b, *(u16 *)(k->e + 22), *(u16 *)(k->e + 24)); xf(f); t = sb_done(&b); outpad(*(u16 *)(k->e + 24) ? t : "", 18); xf(t); }
  outln(st_[r]);
}
static u8 mine(It *t, u8 *e) { return t->del || e[0] == 0xE5; }
static u16 list(u16 c, u8 del, char *path, u8 deep) {   /* the deleted ones of a directory, with -a in those below it too */
  It t; u8 *e; u16 n = 0; u8 l = strlen(path);
  it(&t, c, del); k->num = 0;
  while ((e = ent(&t)) != 0) if (mine(&t, e)) {
    memcpy(k->e, e, 32); con_brk(); chkint();
    if (!n++) { if (deep || k->all) { outs(path); outln(":"); } outln("   #  Name               Size  Date              Its data"); }
    k->num = n; line();
  }
  if (k->all && deep < 8) {
    it(&t, c, del);
    while ((e = ent(&t)) != 0) if (e[11] & A_DIR && !mine(&t, e) && l < 80) {
      memcpy(k->e, e, 32); con_brk(); chkint(); name(lo(e[0])); c = EC;
      if (path[l - 1] != '/') { path[l] = '/'; strcpy(path + l + 1, k->nm); } else strcpy(path + l, k->nm);
      { u16 m = k->num; if (c >= 2 && c < k->max) n += list(c, 0, path, deep + 1); k->num = m; } path[l] = 0;
    }
  }
  return n;
}
/* the directory with the name nm in c: living, or deleted (?ame/, or its first letter is typed). k->cnt 1: a deleted one. 0: none */
static u16 sub(u16 c, u8 del, char *nm) {
  It t; u8 *e, r;
  for (r = 0; r < 2; r++) {
    it(&t, c, del);
    while ((e = ent(&t)) != 0) if (e[11] & A_DIR && mine(&t, e) == r) {
      memcpy(k->e, e, 32); { char f = r ? first() : lo(e[0]); name(f ? f : nm[0]); }
      if (!eq(k->nm + (nm[0] == '?'), nm + (nm[0] == '?')) || (nm[0] == '?' && !r)) continue;
      if (r && state()) continue;
      k->cnt = r; return EC;
    }
  }
  return 0;
}
/* ---- writing it ----------------------------------------------------- */
static u8 phys(char c) {                /* the unit of a drive (ASSIGN may have given it another letter) */
#ifdef HOST
  return c;
#else
  u8 d = lo(c) - 'a' + 1; fr.bc = (u16)d << 8; return fish(22) ? d : (u8)fr.bc;
#endif
}
static void fresh(void) {               /* the disk may have changed: nothing is remembered of it */
  k->win = 0xFFFF; k->bs = 0xFFFFFFFF;
#ifndef HOST
  if (wdrv) fldrv(wdrv);
#endif
}
static u8 same(cc *f) { return k->h < 0 && phys(f[0]) == phys('a' - 1 + k->drv); }
static u8 no(cc *a, cc *w) { errs("undelete", a, w); k->bad++; return 1; }
/* the file in k->e becomes f. The clusters are taken as state() has seen them */
static u8 back(char *f) {
  Ent *x = xm(sizeof(Ent)); u8 sm, r, i, p; u16 c, n, w; u32 z = EZ, left; i16 g; char *a = fs_abs(f); Str *old = hs; u32 tot, fre; u8 pc = 32, sc = 0, q; u16 wn = 16384, po = 0;
  r = fs_stat(a, x); xf(x);
  if (!r) { no(f, "exists already (-o another-name)"); xf(a); return 1; }
  sm = same(a);
  if (fs_df(up((u8)a[0]) - '@', &tot, &fre)) { errfs("undelete", f); k->bad++; xf(a); return 1; }
  if (fre < z) { no(f, "there is no room for it"); xf(a); return 1; }
  c = EC; n = z ? clus() : 0; left = z; g = -1; r = 1;
  hs = str_mem(); hs->segs = xm(66);    /* (they are given back at the end) */
  if (!getseg(2)) {                     /* 128 KB: 7 KB beside the FAT; a file that is longer goes to another drive */
    pc = 14; wn = 7168; po = 512; if (sm && z > 7168) { no(f, "there is not enough memory to hold it: give another drive (-o f:/)"); goto end; }
  }
  if (!sm) { g = fs_open(a, 1); if (g < 0) { errfs("undelete", f); goto end; } }
  for (i = 0; left; i++) {              /* a segment full */
    u8 sg;
    if (sm && i && (hs->nseg == 64 || !getseg(2))) { no(f, "there is not enough memory to hold it: give another drive (-o f:/)"); goto end; }
    sg = hs->nseg ? hs->segs[hs->nseg - 1] : k->seg;
    {
      for (p = 0; p < pc && n; p += q) {        /* sc: so many sectors of the cluster are done */
        if (!sc) while (used(c)) if (++c >= k->max) { no(f, "its data are lost"); goto end; }
        q = k->spc - sc; if (q > pc - p) q = pc - p;
        if (rds(sec(c) + sc, q, sg, po + ((u16)p << 9))) { errfs("undelete", f); k->bad++; goto end; }
        sc += q; if (sc == k->spc) { sc = 0; c++; n--; } con_brk(); if (intr) goto end;
      }
      w = left > wn ? wn : (u16)left;
      if (!sm) {
#ifdef HOST
        q = fs_write((u8)g, host_seg(sg) + po, w) != w;
#else
        fs_seg = sg; q = fs_write((u8)g, (void *)(0x4000 | po), w) != (i16)w; fs_seg = 0;
#endif
        if (q) { errfs("undelete", f); goto end; }
      }
      left -= w;
    }
  }
  if (sm) {
    g = fs_open(a, 1); if (g < 0) { errfs("undelete", f); goto end; }
    for (i = 0, left = z; left; i++) {
      w = left > 16384 ? 16384 : (u16)left;
#ifndef HOST
      fs_seg = hs->nseg ? hs->segs[i] : k->seg; w = fs_write((u8)g, (void *)(0x4000 | po), w) != (i16)w ? 0 : w; fs_seg = 0;
#endif
      if (!w) { errfs("undelete", f); goto end; }
      left -= w;
    }
  }
  r = 0;
end:
  if (g >= 0) { if (fs_close((u8)g) && !r) { errfs("undelete", f); r = 1; } if (r) fs_unlink(a); else fs_setattr(a, k->e[11] & 0x27, *(u16 *)(k->e + 22), *(u16 *)(k->e + 24)); }
  if (r && !k->bad) k->bad++;
  str_close(hs); hs = old;
  xf(a); fresh();
  if (intr) chkint();
  return r;
}
static void told(char *f, u8 s) { outs(f); if (ISD) outln("/"); else { outs(", "); outn(EZ); outln(s ? " bytes; other files are between its pieces, look at it" : " bytes"); } con_flush(); k->done++; }
/* the target: a directory (then the name goes to its end) or the name of the file */
static char *into(char *d, char *nm) {
  Ent *x = xm(sizeof(Ent)); char *t; u8 l = strlen(d);
  t = (l && d[l - 1] == '/') || (l == 2 && d[1] == ':') || (!fs_stat(d, x) && x->attr & A_DIR) ? joinpath(d, nm) : sdup(d);
  xf(x); return t;
}
static u8 there(cc *f) { Ent *x = xm(sizeof(Ent)); u8 r = !fs_stat(f, x); xf(x); return r; }
static void tree(u16 c, char *to, u8 deep) {    /* a deleted directory, on another disk */
  It t; u8 *e, s; char *f, a; u16 d;
  if (fs_mkdir(to)) { errfs("undelete", to); k->bad++; return; }
  it(&t, c, 1);
  while ((e = ent(&t)) != 0) {
    memcpy(k->e, e, 32); con_brk(); chkint();
    a = first(); name(a ? a : '_'); f = joinpath(to, k->nm); s = state();
    if (!a) for (a = '0'; a <= '9' && there(f); a++) { xf(f); name(a); f = joinpath(to, k->nm); }     /* (?LMA.TXT and ?LMA.TXT) */
    if (s == 2) no(f, "its data are overwritten");
    else if (ISD) { d = EC; told(f, 0); if (deep < 8) tree(d, f, deep + 1); }
    else if (!back(f)) told(f, s);
    xf(f);
  }
}
static u8 hit(char *pat) {              /* k->e has this name; k->nm: the name that it gets */
  char c = first(), p = lo((u8)pat[0]); u8 w = p == '*' || p == '?' || p == '[';
  name(c ? c : w ? '_' : p);
  return match(pat, k->nm);
}
/* pat: a name or a pattern, or 0 (then the first letter is in k->nm); pk: the number in the list, or 0 */
static u8 take(u16 c, u8 del, char *pat, u16 pk, char *to, u8 other) {
  It t; u8 *e, s, wild, one; u16 n = 0, m = 0; char *f; cc *dfl = to;
  wild = pat && (strchr(pat, '*') || strchr(pat, '?') || strchr(pat, '['));
  one = !wild; k->best = 9; k->bnum = 0;
  it(&t, c, del);
  while ((e = ent(&t)) != 0) if (mine(&t, e)) {
    memcpy(k->e, e, 32); n++; con_brk(); chkint();
    if ((pk && n != pk) || (pat && !hit(pat))) continue;
    m++; s = state();
    if (s < k->best || (s == k->best && (*(u16 *)(k->e + 24) > k->bd || (*(u16 *)(k->e + 24) == k->bd && *(u16 *)(k->e + 22) > k->bt)))) { k->best = s; k->bnum = n; k->bd = *(u16 *)(k->e + 24); k->bt = *(u16 *)(k->e + 22); }
  }
  if (!m) return no(pat, "no such deleted file here");
  if (k->best == 2) return no(pat, m == 1 ? "its data are overwritten, it is lost" : "their data are overwritten");
  if (!other && wild && m > 1) return no(pat, "more than one file: only to another drive (-o f:/), else the first one could be written over the next");
  n = 0; it(&t, c, del);
  while ((e = ent(&t)) != 0) if (mine(&t, e)) {
    n++; if (one ? n != k->bnum : 0) continue;
    memcpy(k->e, e, 32);
    if (pat) { if (!hit(pat)) continue; } else { char a = first(); if (a) name(a); else { strcpy(k->to, k->nm); name(k->to[0]); } }
    s = state(); f = into((char *)dfl, k->nm);
    if (s == 2) no(f, "its data are overwritten");
    else if (ISD) { if (!other) no(f, "a directory can come back only to another drive (-o f:/)"); else { u16 d = EC; told(f, 0); tree(d, f, 0); } }
    else if (!back(f)) told(f, s);
    xf(f); if (one) break;
  }
  if (one && pat && m > 1) { outs("("); outn(m); outln(" deleted files could have this name, this was the best one: undelete, undelete -k number)"); }
  return 0;
}
static u8 mount(cc *nm) {               /* the boot sector. 1: this is no disk for us */
  u8 *b = k->b, i; u32 tot, n;
  if (rds(0, 1, k->seg, 0)) { errfs("undelete", nm); return 1; }
  far_rd(k->seg, 0, b, 512);
  k->spc = b[13]; k->nf = b[16]; k->ents = b[17] | (u16)b[18] << 8; k->spf = b[22]; k->fat1 = b[14] | (u16)b[15] << 8;
  tot = b[19] | (u16)b[20] << 8; if (!tot) tot = *(u32 *)(b + 32);
  k->root = k->fat1 + k->nf * k->spf; k->data = k->root + ((k->ents + 15) >> 4);
  if (b[11] || b[12] != 2 || !k->spc || (k->spc & (k->spc - 1)) || !k->nf || k->nf > 2 || !k->spf || b[23] || !k->ents || !k->fat1 || tot <= k->data) goto bad;
  for (k->sh = 9, i = k->spc; i > 1; i >>= 1) k->sh++;
  n = (tot - k->data) >> (k->sh - 9); if (n > 65524ul) goto bad;
  k->max = (u16)n + 2; k->f16 = n >= 4085 || !memcmp(b + 54, "FAT16", 5);
  if ((u32)k->spf * 512 < (k->f16 ? (u32)k->max * 2 : (u32)k->max * 3 / 2)) goto bad;
  if (k->spc > 32) { errs("undelete", nm, "clusters of more than 16 KB are not known"); return 1; }
  if (tot > 65535 && k->h < 0) { errs("undelete", nm, "above 32 MB EXDOS does not let the sectors be read"); return 1; }
  k->bs = 0; k->win = 0xFFFF; return 0;
bad:
  errs("undelete", nm, "not a disk with a FAT"); return 1;
}
static u8 isimg(cc *f) { return extis(f, ".dsk") || extis(f, ".img") || extis(f, ".ima"); }
static char *ask(cc *q) { char *t = sdup(q), *r = readline_(t, 0); xf(t); return r; }
/* the directories of p (a path without a drive) one after the other from the root on; its cluster, 0xFFFF: none. *del: it is deleted */
static u16 walk(char *p, u8 *del) {
  u16 c = 0; char *q, a;
  *del = 0;
  for (;;) {
    while (*p == '/') p++;
    if (!*p) return c;
    for (q = p; *q && *q != '/'; q++) *q = lo((u8)*q);
    a = *q; *q = 0; c = sub(c, *del, p); *q = a;
    if (!c) return 0xFFFF;
    if (k->cnt) *del = 1;
    p = q;
  }
}
i16 BANKED(c_undel)(i16 n, char **v) {
  i16 i, r = 1; u8 all = 0, ia = 0, del, dir = 0; u16 pk = 0, c; char *p, *to = 0, *f = 0, *q, *in, *o = 0; Ent *x;
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'a') all = 1; else if (*p == 'i') ia = 1; else if (*p == 'l') ;
    else if (*p == 'o' && !p[1] && i + 1 < n) { to = v[++i]; break; }
    else if (*p == 'k' && !p[1] && i + 1 < n) { pk = (u16)atol_(v[++i]); break; }
    else goto use;
  }
  k = xm(sizeof(Und)); memset(k, 0, sizeof(Und)); k->all = all; k->h = -1; x = xm(sizeof(Ent));
  hs = str_mem(); hs->segs = xm(4);
  p = i < n ? v[i++] : 0;
  if (p && isimg(p) && !fs_stat(p, x) && !(x->attr & A_DIR)) {     /* an image, then the name in it */
    k->h = fs_open(p, 0); if (k->h < 0) { errfs(v[0], p); goto end; }
    o = p; if (!to) to = (char *)dot; p = i < n ? v[i++] : 0;
    if (p) while (*p == '/') p++;
    q = sdup("/"); f = joinpath(q, p ? p : ""); xf(q);
    dir = !p;
  } else {
#ifdef HOST
    errs(v[0], p, "not a disk image"); goto end;
#else
    if (!p) p = (char *)dot;
    { u8 l = strlen(p); if (l && p[l - 1] == '/') { if (l > 1 && p[l - 2] != ':') p[l - 1] = 0; dir = 1; } }
    if (strlen(p) == 2 && p[1] == ':') { q = xm(4); q[0] = p[0]; q[1] = ':'; q[2] = '/'; q[3] = 0; f = fs_abs(q); xf(q); dir = 1; }
    else { f = fs_abs(p); if (!dir) dir = strlen(f) < 4 || (!fs_stat(f, x) && x->attr & A_DIR); }
    k->drv = lo((u8)f[0]) - 'a' + 1;
#endif
  }
  if (i < n) goto use2;
  fresh(); k->seg = getseg(1);
  in = o ? f : f + 2;
  if (mount(o ? o : f)) goto end;
  q = in + strlen(in);
  if (!dir) { while (q > in && q[-1] != '/') q--; if (*q) q[-1] = 0; for (p = q; *p; p++) *p = lo((u8)*p); }        /* q: the name */
  c = walk(in, &del);
  if (c == 0xFFFF) { errs(v[0], in, "no such directory"); goto end; }
  if (del && !to && (ia || !dir || pk)) { errs(v[0], 0, "the files of a deleted directory need a place: -o directory"); goto end; }
  if (dir && !pk) {
    char *w = xm(110); strcpy(w, in); if (!*w) strcpy(w, "/"); k->done = 0; k->num = list(c, del, w, 0); xf(w);
    if (!k->num) { outln("No deleted file"); r = 0; goto end; }
    if (!ia) { outn(k->num); outs(" deleted, "); outn(k->done); outln(" can come back: undelete name (with its first letter)"); r = 0; goto end; }
    r = 0; con_flush();
    q = ask("The number of the file (ENTER: none): "); pk = q ? (u16)atol_(q) : 0; xf(q); if (!pk) goto end;
    q = ask("Its first letter: "); if (!q) goto end;
    k->nm[0] = isal((u8)*q) || isdg(*q) ? lo((u8)*q) : '_'; xf(q);
    q = to; if (!q) { q = xm(110); strcpy(q, f); if (strlen(q) < 3) strcat(q, "/"); }
    r = take(c, del, 0, pk, q, !same(q)); if (!to) xf(q);
    goto end;
  }
  if (!to) { to = xm(110); strcpy(to, f); if (strlen(to) < 3) strcat(to, "/"); r = 2; }
  k->nm[0] = '_';
  p = fs_abs(to); i = !same(p); xf(p);
  take(c, del, dir ? 0 : q, pk, to, (u8)i); if (r == 2) xf(to);
  r = k->bad != 0;
end:
  if (k->h >= 0) fs_close((u8)k->h);
  str_close(hs); xf(k); xf(x); xf(f); return r;
use2:
  if (k->h >= 0) fs_close((u8)k->h);
  str_close(hs); xf(k); xf(x); xf(f);
use:
  errs("usage", v[0], "[-ai] [-k number] [-o directory|file] [drive:|directory|image] [name]"); return 2;
}
