/* games.dat: the data of the known games */
#include "sh.h"
#ifndef HOST
#include "games.h"
#define NOREC 0xFFFF
/* ---- the data of the games ---------------------------------------- */
/* games.dat: "EPGAMEDB", records, records in a block, blocks, 0 (u16); the first key of every block; 64-byte records sorted by the key (tools/mkgames.py) */
#define DR 64
static i16 dh; static u16 dnr, dbl_, dbs; static u32 dst; static char *dix, *dbf; static u16 dcur;
/* behind the keys in dix: where the first 128 blocks are kept (0: nowhere, else the number of the place + 1), then the places in use and the first segment for them in gs (0: none are kept) */
#define DMAP ((u8 *)dix + dbs * 8)
#define DB 2048
typedef struct { char k[8], ti[30], pu[18]; u16 yr; u8 ki, pl, rk, ct, z[2]; } Dbr;
static u8 dopen(cc *t) {
  char b[16];
  dh = fs_open(t, 0); if (dh < 0) return 1;
  if (fs_read((u8)dh, b, 16) != 16 || memcmp(b, "EPGAMEDB", 8)) { fs_close((u8)dh); return 1; }
  dnr = *(u16 *)(b + 8); dbl_ = *(u16 *)(b + 10); dbs = *(u16 *)(b + 12);
  dix = xm(dbs * 8 + 133); fs_read((u8)dh, dix, dbs * 8); memset(DMAP, 0, 133); dbf = xm((dbl_ + 2) * DR); dcur = NOREC;
  dst = (16 + (u32)dbs * 8 + DR - 1) & ~(u32)(DR - 1);
  return 0;
}
#define dsg DMAP[130]                   /* the block dcur is in this segment (0: in dbf), */
#define dof (*(u16 *)(DMAP + 131))      /* at this place */
static u8 dget(u16 b) {                 /* the block b; the number of its records */
  u16 n = b + 1 < dbs ? dbl_ : dnr - b * dbl_; u8 *m = DMAP, k, s;
  if (b == dcur) return (u8)n;
  dcur = b; dsg = 0;
  if (b < 128 && m[b]) { k = m[b] - 1; dsg = gs[m[129] + (k >> 3)]; dof = (u16)(k & 7) * DB; return (u8)n; }
  fs_seek((u8)dh, dst + (u32)b * (dbl_ * DR)); fs_read((u8)dh, dbf, n * DR);
  if (b < 128 && m[129] && dbl_ == DB / DR) {
    k = m[128]; s = m[129] + (k >> 3);
    if (s == ng && ng < GSEG && (gs[ng] = (u8)seg_get()) != 0) ng++;
    if (s < ng) { far_wr(gs[s], (u16)(k & 7) * DB, dbf, n * DR); m[b] = ++m[128]; }
  }
  return (u8)n;
}
static Dbr *drec(u8 i) { char *t; if (!dsg) return (Dbr *)(dbf + i * DR); t = dbf + (dbl_ + 1) * DR; far_rd(dsg, dof + i * DR, t, DR); return (Dbr *)t; }
static u8 dkey(cc *s, char *k) {        /* the letters and digits of a name before its dot */
  u8 n = 0;
  memset(k, 0, 9);
  for (; *s && *s != '.' && n < 8; s++) if (isal((u8)*s) || isdg(*s)) k[n++] = lo((u8)*s);
  return n;
}
static Dbr *dfind(cc *name) {           /* the same key, or the best known game whose key begins with a name of 5 letters or more */
  Dbr *best = (Dbr *)(dbf + dbl_ * DR); char k[9]; u8 n = dkey(name, k), i, m, j, any = 0; u16 a = 0, z = dbs, c; Dbr *r; i16 q;
  if (n < 3) return 0;
  while (a < z) { c = (a + z) >> 1; if (memcmp(dix + c * 8, k, 8) <= 0) a = c + 1; else z = c; }
  if (a) a--;
  for (; a < dbs; a++) {
    m = dget(a);
    for (i = 0, j = m; i < j; ) { c = (i + j) >> 1; if (memcmp(drec((u8)c)->k, k, n) < 0) i = (u8)c + 1; else j = (u8)c; }
    for (; i < m; i++) {
      r = drec(i); q = memcmp(r->k, k, n);
      if (q > 0) goto end;
      if (n == 8 || !r->k[n]) return r;
      if (n >= 5 && (!any || r->rk > best->rk)) { memcpy(best, r, DR); any = 1; }
    }
  }
end:
  return any ? best : 0;
}
/* names which say nothing: then the name of the directory */
static u8 dull(cc *s) {
  static cc *const w[] = { "start", "main", "game", "run", "load", "loader", "intro", "boot", "menu", "index", "demo", "test", "autoexec", "setup", "play" }; u8 i; char k[9];
  dkey(s, k); for (i = 0; i < 15; i++) if (eq(k, w[i])) return 1;
  return 0;
}
static u8 gdat(Rec *r) {
  cc *dn_ = basen(r->dir); Dbr *d = dull(r->nm) ? 0 : dfind(r->nm);
  if (!d && *dn_ && !dull(dn_)) d = dfind(dn_);
  if (d) { memcpy(r->ti, d->ti, 30 + 18 + 4); r->ct = d->ct; r->fl = 1; }
  return d != 0;
}
/* GD_OPEN: r = the path of the file, 1 = there is none; GD_KEEP: blocks may be kept in segments (gs, from ng on); GD_REC: the data for r, 1 = found */
u8 BANKED(gd)(u8 op, void *r) {
  switch (op) {
  case GD_OPEN: return dopen((cc *)r);
  case GD_KEEP: DMAP[129] = ng; break;
  case GD_REC: return gdat((Rec *)r);
  case GD_CLOSE: xf(dix); xf(dbf); fs_close((u8)dh);
  }
  return 0;
}
#endif
