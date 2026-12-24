/* files of FAT disk images (.img, .dsk): unzip and mc see an image as a ZIP */
#include "sh.h"
#include "zip.h"
#define DEEP 8
typedef struct { u8 h, f16, spc, deep, nf, dirty; u16 nclu, rootn, sf, hint; u32 fat0, root0, data0, fo, eo;      /* the FAT is at fat0, 512 bytes of it from fo are in fb */
  u16 clu[DEEP], ix[DEEP]; u8 pl[DEEP];  /* the open directories: first cluster of the rest, entry, length of the path */
  u16 fclu; u32 fsz; u8 fb[512]; } Dsk;
static Dsk *k_;
static u8 rdat(u32 o, void *b, u16 n) { fs_seek(k_->h, o); return fs_read(k_->h, b, n) != (i16)n; }
#define W(p) (*(u8 *)(p) | (u16)((u8 *)(p))[1] << 8)
static u8 wdat(u32 o, void *b, u16 n) { fs_seek(k_->h, o); return fs_write(k_->h, b, n) != (i16)n; }
static u8 fout(void) {                  /* what was changed in fb goes to every copy of the FAT */
  Dsk *k = k_; u8 i, r = 0; u16 n = 512; u32 o = (u32)k->sf * 512;
  if (!k->dirty) return 0;
  k->dirty = 0; if (k->fat0 + o - k->fo < 512) n = (u16)(k->fat0 + o - k->fo);
  for (i = 0; i < k->nf; i++) r |= wdat(k->fo + o * i, k->fb, n);
  return r;
}
static u8 *fpos(u16 c) {                /* the place of the cluster c in fb */
  Dsk *k = k_; u32 o = k->fat0 + (k->f16 ? (u32)c * 2 : (u32)c + (c >> 1));
  if (o < k->fo || o - k->fo > 510) { fout(); k->fo = o & ~127ul; fs_seek(k->h, k->fo); if (fs_read(k->h, k->fb, 512) < 2) { k->fo = 0xFFFFFFF0ul; return 0; } }
  return k->fb + (u16)(o - k->fo);
}
static u16 fraw(u16 c) {                /* what the FAT says of c */
  u8 *p = fpos(c); u16 v;
  if (!p) return 1;
  v = W(p); if (!k_->f16) v = c & 1 ? v >> 4 : v & 0xFFF;
  return v;
}
static u16 fnext(u16 c) { u16 v = fraw(c); return v < 2 || v >= k_->nclu ? 0 : v; }     /* the cluster after c, 0: the end (or nonsense) */
#define CO(c) (k_->data0 + (u32)((c) - 2) * ((u16)k_->spc * 512))
static void shut(void) { fs_close(k_->h); xf(k_); k_ = 0; }
void BANKED(dk_close)(void) { shut(); }
static u8 dopen(cc *f, u8 m) {
  Dsk *k; u8 *b; i16 h = fs_open(f, m); u16 rs, sf; u32 tot; u8 nf;
  if (h < 0) return 1;
  k = k_ = xm(sizeof(Dsk)); k->h = (u8)h; b = k->fb;
  if (rdat(0, b, 512) || (b[0] != 0xEB && b[0] != 0xE9 && b[0] != 0) || W(b + 11) != 512) goto no;
  k->spc = b[13]; nf = b[16]; rs = W(b + 14); k->rootn = W(b + 17); tot = W(b + 19); sf = W(b + 22);
  if (!tot) tot = W(b + 32) | (u32)W(b + 34) << 16;
  if (!k->spc || k->spc & (k->spc - 1) || !rs || b[16] - 1 > 1 || !k->rootn || !sf || b[21] < 0xF0) goto no;
  k->fat0 = (u32)rs * 512; k->root0 = k->fat0 + (u32)sf * b[16] * 512; k->data0 = k->root0 + ((u32)(k->rootn + 15) >> 4) * 512;
  tot -= k->data0 >> 9; if (tot & 0x80000000ul) goto no;
  tot /= k->spc; if (tot > 65520u) goto no;
  k->f16 = tot > 4084; k->nclu = (u16)tot + 2; k->fo = 0xFFFFFFF0ul; k->deep = 1; k->nf = nf; k->sf = sf; k->hint = 2; k->dirty = 0; k->clu[0] = 0; k->ix[0] = 0; k->pl[0] = 0;
  return 0;
no:
  shut(); fs_err = 0;
  return 1;
}
/* is f a disk image? 0: yes, it is open */
u8 BANKED(dk_open)(cc *f) { return dopen(f, 0); }
u8 BANKED(dk_rw)(cc *f) { return dopen(f, 4); }        /* the same, to write into it */
/* the next file or directory. path: its whole name (SN + 16), a directory ends in / ; 0: no more */
u8 BANKED(dk_next)(Ent *e, char *path) {
  Dsk *k = k_; u8 b[32], d, i, n, dot; u16 m; u32 o; char *p;
  for (;;) {
    chkint();
    if (!k->deep) return 0;
    d = k->deep - 1; m = k->ix[d];
    if (!k->clu[d]) {                   /* the root */
      if (d || m >= k->rootn) { k->deep--; continue; }
      o = k->root0 + (u32)m * 32;
    } else {
      if (m == (u16)k->spc * 16) { k->clu[d] = fnext(k->clu[d]); k->ix[d] = m = 0; if (!k->clu[d]) { k->deep--; continue; } }
      o = CO(k->clu[d]) + m * 32;
    }
    k->ix[d]++;
    if (rdat(o, b, 32) || !b[0]) { k->deep--; continue; }
    if (b[0] == 0xE5 || b[0] == '.' || b[11] & A_VOL) continue;
    p = path + k->pl[d]; dot = 0;
    for (n = i = 0; i < 11; i++) {
      if (b[i] <= ' ') continue;
      if (i > 7 && n < 9 && !dot) { p[n++] = '.'; dot = 1; }
      p[n++] = b[i] == '/' || b[i] > 126 ? '_' : lo(b[i]);
    }
    p[n] = 0; if (!n) continue;
    strcpy(e->name, p); e->attr = b[11]; e->time = W(b + 22); e->date = W(b + 24);
    e->size = b[11] & A_DIR ? 0 : W(b + 28) | (u32)W(b + 30) << 16;
    k->fclu = W(b + 26); k->fsz = e->size;
    if (b[11] & A_DIR) {
      p[n++] = '/'; p[n] = 0; m = p + n - path;
      if (k->deep < DEEP && m < 64 - 13 && k->fclu > 1 && k->fclu < k->nclu) { k->clu[k->deep] = k->fclu; k->ix[k->deep] = 0; k->pl[k->deep++] = (u8)m; }
    }
    return 1;
  }
}
/* the data of the last file: to the open file h, or (h < 0) to the stream s (0: only read). 1: damaged, 2: cannot write */
u8 BANKED(dk_data)(i16 h, Str *s) {
  Dsk *k = k_; u32 left = k->fsz, cl = (u32)k->spc * 512, o, len; u16 c = k->fclu, x, n, bz = 512, f = heap_big(); char *b; u8 r = 0;
  while (bz < 8192 && bz < f / 4) bz <<= 1;
  b = xm(bz);
  while (left && !r) {
    if (c < 2 || c >= k->nclu) { r = 1; break; }
    o = CO(c); len = cl; x = 0;
    while (len < left && (x = fnext(c)) == c + 1) { len += cl; c = x; }         /* clusters in one piece are read together */
    c = x; if (len > left) len = left;
    left -= len; fs_seek(k->h, o);
    while (len && !r) {
      chkint();
      n = len < bz ? (u16)len : bz; len -= n;
      if (fs_read(k->h, b, n) != (i16)n) r = 1;
      else if (h >= 0) { if (fs_write((u8)h, b, n) != (i16)n) r = 2; } else if (s) sputn(s, b, n);
    }
  }
  xf(b);
  return r;
}

/* ---- writing. The answers: 0 done, 1 not found, 2 full, 3 disk error, 4 exists as something else, 5 bad name ---- */
static void fset(u16 c, u16 v) {
  u8 *p = fpos(c); u16 o;
  if (!p) return;
  if (!k_->f16) { o = W(p); v &= 0xFFF; v = c & 1 ? (o & 15) | v << 4 : (o & 0xF000) | v; }
  p[0] = (u8)v; p[1] = v >> 8; k_->dirty = 1;
}
static u16 fnew(u16 prev) {             /* a free cluster, linked behind prev; 0: the disk is full */
  Dsk *k = k_; u16 c;
  for (c = k->hint; c < k->nclu; c++) if (!fraw(c)) { fset(c, 0xFFFF); if (prev) fset(prev, c); k->hint = c + 1; return c; }
  k->hint = c; return 0;
}
static void fdel(u16 c) {
  u16 x;
  if (c > 1 && c < k_->hint) k_->hint = c;
  while (c > 1 && c < k_->nclu) { x = fnext(c); fset(c, 0); if (c < k_->hint) k_->hint = c; c = x; }
}
static u16 nfree(void) { u16 c, r = 0; for (c = k_->hint; c < k_->nclu; c++) if (!fraw(c)) r++; return r; }     /* (nothing is free before hint) */
u8 BANKED(dk_free)(u32 *n) { *n = (u32)nfree() * k_->spc * 512; return 0; }
static u8 zero(u16 c) {                 /* an empty cluster for a directory */
  u8 *z = xm(512), i, r = 0; memset(z, 0, 512);
  for (i = 0; i < k_->spc; i++) r |= wdat(CO(c) + (u16)i * 512, z, 512);
  xf(z); return r;
}
/* looks for the name n (11 characters) in the directory d (0: the root): 0 found, b is its entry and eo the place of that.
   1: not there; eo is a free place then (0: none, the root is full) */
static u8 dfind(u16 d, u8 *n, u8 *b) {
  Dsk *k = k_; u32 o, fr_ = 0; u16 m = 0, c = d, x;
  for (;;) {
    if (!d) { if (m >= k->rootn) break; o = k->root0 + (u32)m * 32; }
    else {
      if (m == (u16)k->spc * 16) {
        x = fnext(c); if (!x) { if (!fr_) { x = fnew(c); if (x) { zero(x); fr_ = CO(x); } } break; }
        c = x; m = 0;
      }
      o = CO(c) + m * 32;
    }
    m++;
    if (rdat(o, b, 32)) break;
    if (!b[0] || b[0] == 0xE5) { if (!fr_) fr_ = o; if (!b[0]) break; continue; }
    if (!(b[11] & A_VOL) && !memcmp(b, n, 11)) { k->eo = o; return 0; }
  }
  k->eo = fr_; return 1;
}
static u8 nm11(cc *s, u8 *t) {          /* a name as it stands in the directory. 1: it can't be one */
  u8 i = 0, c, e = 8;
  memset(t, ' ', 11);
  if (!*s || *s == '.') return 1;
  for (; (c = *s) != 0; s++) {
    if (c == '.') { if (e == 11) return 1; i = 8; e = 11; continue; }
    if (i >= e || c <= ' ' || c > 126 || strchr("\"*+,/:;<=>?[\\]|", c)) return 1;
    t[i++] = up(c);
  }
  return 0;
}
/* the directory of path is in *d, its last name in n and (if it exists) its entry in b: 0. 1: only the name is missing, 2: more than that, 3: a bad name */
static u8 dwalk(char *p, u16 *d, u8 *n, u8 *b) {
  char *q, t[14]; u8 r, l;
  *d = 0;
  for (;;) {
    while (*p == '/') p++;
    for (q = p; *q && *q != '/'; q++) ;
    l = q - p; if (!l || l > 12) return 3;
    memcpy(t, p, l); t[l] = 0; while (*q == '/') q++;
    if (nm11(t, n)) return 3;
    r = dfind(*d, n, b);
    if (!*q) return r;
    if (r || !(b[11] & A_DIR)) return 2;
    *d = W(b + 26); p = q;
  }
}
static u8 dput(u8 *b, u16 c, Ent *e, u32 size) {        /* writes the entry (its name is in b) to eo */
  u8 i; u32 o = k_->eo;
  for (i = 12; i < 22; i++) b[i] = 0;
  b[11] = e->attr; b[22] = (u8)e->time; b[23] = e->time >> 8; b[24] = (u8)e->date; b[25] = e->date >> 8;
  b[26] = (u8)c; b[27] = c >> 8; b[28] = (u8)size; b[29] = (u8)(size >> 8); b[30] = (u8)(size >> 16); b[31] = (u8)(size >> 24);
  i = fout();
  return wdat(o, b, 32) | i ? 3 : 0;
}
/* the open file h becomes path in the image */
u8 BANKED(dk_put)(char *path, i16 h, Ent *e) {
  Dsk *k = k_; u8 n[11], b[32], r; u16 d, old = 0, c, prev = 0, first = 0, x, bz = 512, m, p, f, w; u32 left = e->size, room, at = 0, cl = (u32)k->spc * 512; char *q;
  r = dwalk(path, &d, n, b);
  if (r > 1) return r == 2 ? 1 : 5;
  if (!r) { if (b[11] & (A_DIR | A_RO)) return 4; old = W(b + 26); }
  else if (!k->eo) return 2;
  for (c = old, room = nfree(); c > 1 && c < k->nclu; c = fnext(c)) room++;
  if (left > room * cl) { fout(); return 2; }
  if (old) fdel(old);
  f = heap_big(); while (bz < 8192 && bz < f / 4) bz <<= 1;
  q = xm(bz); room = 0; r = 0;
  while (left && !r) {
    m = left < bz ? (u16)left : bz; left -= m;
    if (fs_read((u8)h, q, m) != (i16)m) { r = 3; break; }
    for (p = 0; p < m && !r; p += w) {
      if (!room) { c = fnew(prev); if (!c) { r = 2; break; } if (!first) first = c; prev = c; at = CO(c); room = cl; }
      x = 0;
      while (room < (u16)(m - p)) {      /* neighbours are written together */
        x = fnew(prev); if (!x) { r = 2; break; }
        if (x != prev + 1) break;
        prev = x; room += cl; x = 0;
      }
      w = room < (u16)(m - p) ? (u16)room : m - p;
      if (wdat(at, q + p, w)) r = 3;
      at += w; room -= w;
      if (x) { prev = x; at = CO(x); room = cl; }
    }
    con_brk(); if (intr) r = 6;
  }
  xf(q);
  if (r) { fdel(first); if (old) { b[0] = 0xE5; wdat(k->eo, b, 32); } fout(); return r; }       /* (the old one is gone) */
  memcpy(b, n, 11);
  return dput(b, first, e, e->size);
}
u8 BANKED(dk_mkdir)(char *path) {
  u8 n[11], b[32], r; u16 d, c; Ent e; u32 o, at;
  r = dwalk(path, &d, n, b);
  if (r > 1) return r == 2 ? 1 : 5;
  if (!r) return b[11] & A_DIR ? 0 : 4;
  o = k_->eo; if (!o) return 2;
  c = fnew(0); if (!c) { fout(); return 2; }
  { u8 t[6]; hal_time(t); e.time = (u16)t[2] << 11 | (u16)t[1] << 5 | t[0] >> 1; e.date = (u16)t[5] << 9 | (u16)t[4] << 5 | t[3]; }
  e.attr = A_DIR; r = zero(c); at = CO(c);
  memset(b, ' ', 11); b[0] = '.'; k_->eo = at; r |= dput(b, c, &e, 0);
  b[1] = '.'; k_->eo = at + 32; r |= dput(b, d, &e, 0);
  memcpy(b, n, 11); k_->eo = o; r |= dput(b, c, &e, 0);
  return r ? 3 : 0;
}
static void deld(u16 c, u8 deep) {      /* the files of a directory */
  u8 b[32]; u16 m, d = c;
  while (c && deep) {
    for (m = 0; m < (u16)k_->spc * 16; m++) {
      if (rdat(CO(c) + m * 32, b, 32) || !b[0]) goto end;
      if (b[0] == 0xE5 || b[0] == '.' || b[11] & A_VOL) continue;
      if (b[11] & A_DIR) deld(W(b + 26), deep - 1); else fdel(W(b + 26));
    }
    c = fnext(c);
  }
end:
  fdel(d);
}
u8 BANKED(dk_del)(char *path) {         /* a file, or a directory with all that is in it */
  u8 n[11], b[32], r; u16 d, c;
  r = dwalk(path, &d, n, b); if (r) return r == 3 ? 5 : 1;
  c = W(b + 26); if (c == 1 || c >= k_->nclu) c = 0;
  if (b[11] & A_DIR) { if (c) deld(c, DEEP); } else fdel(c);
  b[0] = 0xE5; r = wdat(k_->eo, b, 32);
  return fout() | r ? 3 : 0;
}
