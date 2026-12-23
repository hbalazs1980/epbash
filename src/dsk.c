/* files of FAT disk images (.img, .dsk): unzip and mc see an image as a ZIP */
#include "sh.h"
#include "zip.h"
#define DEEP 8
typedef struct { u8 h, f16, spc, deep; u16 nclu, rootn; u32 fat0, root0, data0, fo;      /* the FAT is at fat0, 512 bytes of it from fo are in fb */
  u16 clu[DEEP], ix[DEEP]; u8 pl[DEEP];  /* the open directories: first cluster of the rest, entry, length of the path */
  u16 fclu; u32 fsz; u8 fb[512]; } Dsk;
static Dsk *k_;
static u8 rdat(u32 o, void *b, u16 n) { fs_seek(k_->h, o); return fs_read(k_->h, b, n) != (i16)n; }
#define W(p) (*(u8 *)(p) | (u16)((u8 *)(p))[1] << 8)
static u16 fnext(u16 c) {               /* the cluster after c, 0: the end (or nonsense) */
  Dsk *k = k_; u16 v; u32 o = k->fat0 + (k->f16 ? (u32)c * 2 : (u32)c + (c >> 1));
  if (o < k->fo || o - k->fo > 510) { k->fo = o & ~127ul; fs_seek(k->h, k->fo); if (fs_read(k->h, k->fb, 512) < 2) { k->fo = 0xFFFFFFF0ul; return 0; } }
  v = W(k->fb + (u16)(o - k->fo));
  if (!k->f16) v = c & 1 ? v >> 4 : v & 0xFFF;
  return v < 2 || v >= k->nclu ? 0 : v;
}
#define CO(c) (k_->data0 + (u32)((c) - 2) * ((u16)k_->spc * 512))
static void shut(void) { fs_close(k_->h); xf(k_); k_ = 0; }
void BANKED(dk_close)(void) { shut(); }
/* is f a disk image? 0: yes, it is open */
u8 BANKED(dk_open)(cc *f) {
  Dsk *k; u8 *b; i16 h = fs_open(f, 0); u16 rs, sf; u32 tot;
  if (h < 0) return 1;
  k = k_ = xm(sizeof(Dsk)); k->h = (u8)h; b = k->fb;
  if (rdat(0, b, 512) || (b[0] != 0xEB && b[0] != 0xE9 && b[0] != 0) || W(b + 11) != 512) goto no;
  k->spc = b[13]; rs = W(b + 14); k->rootn = W(b + 17); tot = W(b + 19); sf = W(b + 22);
  if (!tot) tot = W(b + 32) | (u32)W(b + 34) << 16;
  if (!k->spc || k->spc & (k->spc - 1) || !rs || b[16] - 1 > 1 || !k->rootn || !sf || b[21] < 0xF0) goto no;
  k->fat0 = (u32)rs * 512; k->root0 = k->fat0 + (u32)sf * b[16] * 512; k->data0 = k->root0 + ((u32)(k->rootn + 15) >> 4) * 512;
  tot -= k->data0 >> 9; if (tot & 0x80000000ul) goto no;
  tot /= k->spc; if (tot > 65520u) goto no;
  k->f16 = tot > 4084; k->nclu = (u16)tot + 2; k->fo = 0xFFFFFFF0ul; k->deep = 1; k->clu[0] = 0; k->ix[0] = 0; k->pl[0] = 0;
  return 0;
no:
  shut(); fs_err = 0;
  return 1;
}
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
  Dsk *k = k_; u32 left = k->fsz, cl = (u32)k->spc * 512, o, len; u16 c = k->fclu, x, n, bz = 512, f = heap_free(); char *b; u8 r = 0;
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
