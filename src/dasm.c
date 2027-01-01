/* dasm: a program back to a source text for asm, byte for byte the same. It follows the jumps from the beginning; what it never reaches is data.
   Like asm, the variables are in this bank (--dataseg in tools/link.py): it stays in the memory while dasm works (banklk), and nothing in it
   may be given to far_rd/far_wr or to another bank. */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern u8 banklk, fs_seg;
#endif
#include "z80dis.h"
extern char n_[6];
#define CB 128                          /* bytes of a map in the memory */
#define PB 256
enum { M_C, M_J, M_L };                 /* the maps, a bit for every byte: an instruction begins; a jump goes there (later: inside an instruction); a label */
static struct { u8 *b; u16 at; u8 dirty; } mc_[3];
static Str *hs, *in, *o;                /* hs: the segments hang on it, an abort frees them */
#define sg hs->segs
#define nsg hs->nseg
static u8 *pbf, mp, ps;                  /* mp: the segment of the maps in sg, ps: the first one of the program (0: it is read from the file) */
static u16 pbo, org, size, msz; static u8 *heapm;
static volatile u16 low;                /* (without volatile SDCC 4.6.0 thinks that trace() leaves it at FFFFh) */
static char l[90]; static u8 ln, hdr, lst; static u16 nlab, nins;

/* ---- the program: offsets from org */
static u8 ov, ovb[3];                   /* the first three bytes are these: the start part of asm or EPZ80 has them */
static u8 pg(u16 a) {
  u16 b = a & ~(PB - 1);
  if (a >= size) return 0;
  if (ov && a < 3) return ovb[(u8)a];
  if (b != pbo) {
    pbo = b;
#ifndef HOST
    if (ps) far_rd(sg[ps - 1 + (b >> 14)], b & 0x3FFF, pbf, PB); else
#endif
    { fs_seek(in->h, (u32)b + hdr); fs_read(in->h, pbf, PB); }
    con_brk(); chkint();
  }
  return pbf[(u8)a];
}
static u8 *one_; static u16 onea;         /* dis_row: these four bytes */
u8 v_rd(u16 a) { if (one_) return one_[(u8)(a - onea)]; return pg(a - org); }
/* ---- the maps */
static void mio(u8 m, u16 at, u8 *b, u16 n, u8 wr) {
  u32 a = (u32)m * msz + at;
#ifndef HOST
  if (!heapm) { u8 s = sg[mp]; if (a >= 16384 || (m == M_L && msz > 5461)) { s = sg[mp + 1]; a = at; } if (wr) far_wr(s, (u16)a, b, n); else far_rd(s, (u16)a, b, n); return; }
#endif
  if (wr) memcpy(heapm + a, b, n); else memcpy(b, heapm + a, n);
}
static u8 mby(u8 m, u16 k) {            /* a byte of the map, its block comes into the memory */
  u16 b = k & ~(CB - 1);
  if (b != mc_[m].at) { if (mc_[m].dirty) mio(m, mc_[m].at, mc_[m].b, CB, 1); mc_[m].dirty = 0; mc_[m].at = b; mio(m, b, mc_[m].b, CB, 0); }
  return mc_[m].b[(u8)k & (CB - 1)];
}
static u8 *one;                         /* (heap) */
static const u8 bit[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
static u8 get(u8 m, u16 a) { return mby(m, a >> 3) & bit[(u8)a & 7]; }
static u8 peek(u8 m, u16 a) {           /* the same for a far place: the block stays */
  u16 k = a >> 3;
  if ((k & ~(CB - 1)) == mc_[m].at) return mc_[m].b[(u8)k & (CB - 1)] & bit[(u8)a & 7];
  mio(m, k, one, 1, 0); return *one & bit[(u8)a & 7];
}
static void set(u8 m, u16 a, u8 v) {
  u16 k = a >> 3; u8 b = bit[(u8)a & 7], *p;
  if ((k & ~(CB - 1)) == mc_[m].at) { p = mc_[m].b + ((u8)k & (CB - 1)); mc_[m].dirty = 1; if (v) *p |= b; else *p &= ~b; return; }
  mio(m, k, one, 1, 0); if (v) *one |= b; else *one &= ~b; mio(m, k, one, 1, 1);
}
static void clr(u8 m) { u16 k; mc_[m].at = 0; mc_[m].dirty = 0; memset(mc_[m].b, 0, CB); for (k = 0; k < msz; k += CB) mio(m, k, mc_[m].b, CB, 1); }
/* ---- instructions */
static u8 ilen(u16 a) {                 /* the length, much faster than dis() */
  u8 op = pg(a), n = 1, x;
  if (op == 0xDD || op == 0xFD) {
    op = pg(a + 1); if (op == 0xDD || op == 0xFD || op == 0xED) return 1;
    if (op == 0xCB) return 4;
    n = 2; x = op >> 6;
    if (op != 0x76 && ((x == 1 && ((op & 7) == 6 || (op & 0x38) == 0x30)) || (x == 2 && (op & 7) == 6) || (op >= 0x34 && op <= 0x36))) n = 3;
  }
  if (op == 0xCB) return 2;
  if (op == 0xED) return (pg(a + 1) & 0xC7) == 0x43 ? 4 : 2;
  if (op < 0x40) {
    x = op & 7; if (x == 6) return n + 1;
    if (!x) return op < 0x10 ? n : n + 1;
    if ((op & 15) == 1 || op == 0x22 || op == 0x2A || op == 0x32 || op == 0x3A) return n + 2;
    return n;
  }
  if (op < 0xC0) return n;
  x = op & 7;
  if (x == 2 || x == 4 || op == 0xC3 || op == 0xCD) return n + 2;
  if (x == 6 || op == 0xD3 || op == 0xDB || op == 0xF7) return n + 1;
  return n;
}
static u16 w2(u16 a) { return pg(a) | (u16)pg(a + 1) << 8; }
static u8 ref; static u16 rv;           /* of an instruction: 0 none, 1 jump, 2 call, 3 (nn), 4 a number that may be an address; +8: it does not go on. rv: where (offset) */
static u8 look(u16 a) {                 /* fills them. 1: this is no instruction */
  u8 op = pg(a), x; u16 t;
  ref = 0;
  if (op == 0xDD || op == 0xFD) {
    a++; op = pg(a);
    if (op == 0xDD || op == 0xFD || op == 0xED) return 1;
  } else if (op == 0xED) {
    x = pg(a + 1);
    if ((x & 0xC7) == 0x43) { ref = 3; rv = w2(a + 2) - org; } else if ((x & 0xC7) == 0x45) ref = 8;
    return x < 0x40 || x >= 0xC0 || (x >= 0x80 && (x < 0xA0 || (x & 7) > 3)) || (x & 0xF7) == 0x77;
  }
  t = w2(a + 1); x = op & 0xC7;
  if (op == 0xC3) ref = 9; else if (x == 0xC2) ref = 1; else if (x == 0xC4 || op == 0xCD) ref = 2;
  else if (op == 0x18 || op == 0x10 || (op & 0xE7) == 0x20) { ref = op == 0x18 ? 9 : 1; rv = a + 2 + (i16)(i8)(u8)t; return 0; }
  else if (op == 0x22 || op == 0x2A || op == 0x32 || op == 0x3A) ref = 3; else if (op == 0x21 || op == 0x11) ref = 4;
  else if (op == 0xC9 || op == 0xE9 || (op == 0xF7 && !(u8)t)) ref = 8;
  rv = t - org; return 0;
}
static void jump(u16 a) {               /* the code goes on at a, too */
  if (a >= size || peek(M_J, a)) return;
  set(M_J, a, 1); set(M_L, a, 1); if (a < low) low = a;
}
static void trace(void) {
  u16 k, a, n; u8 j, i;
  for (;;) {
    k = low >> 3; low = 0xFFFF; n = 0;
    for (; k <= (size - 1) >> 3; k++) while ((j = mby(M_J, k) & ~mby(M_C, k)) != 0) {
      for (i = 0; !(j & 1); j >>= 1) i++;
      a = (k << 3) + i; n = 1;
      if (look(a)) { set(M_J, a, 0); continue; }
      while (a < size && !get(M_C, a)) {
        if (look(a)) break;
        set(M_C, a, 1); nins++;
        if ((ref & 7) - 1 < 2u) jump(rv); else if (ref == 3 && rv < size) set(M_L, rv, 1);
        if (ref & 8) break;
        a += ilen(a);
      }
    }
    if (low == 0xFFFF) return;
    if (!n) return;
  }
}
/* the maps for the listing: M_J is now what is inside of an instruction; no instruction begins inside of another one */
static void order(void) {
  u16 a, n; u8 k, p;
  clr(M_J);
  for (a = 0; a < size; ) {
    if (!(a & 7) && !mby(M_C, a >> 3)) { a += 8; continue; }
    if (!get(M_C, a)) { a++; continue; }
    n = ilen(a); if (n > size - a) { set(M_C, a, 0); a++; continue; }
    for (k = 1; k < n; k++) { set(M_J, a + k, 1); if (get(M_C, a + k)) set(M_C, a + k, 0); }
    a += n;
  }
  for (a = 0, p = 0; p < 1; p++) for (; a < size; ) {
    if (!(a & 7) && !mby(M_C, a >> 3)) { a += 8; continue; }
    if (!get(M_C, a)) { a++; continue; }
    look(a); if (ref == 4 && rv < size && !peek(M_J, rv)) set(M_L, rv, 1);
    a += ilen(a);
  }
}
/* asm puts a start part behind a program without channels: it is left out, asm makes it again. That of EPZ80 stays, only the way through it is found. 1: left out */
static u8 stub(void) {
  u16 t = w2(1) - org, b; u8 i, r = 0; Str *m; char *q;
  if (hdr != 16 || pg(0) != 0xC3 || t >= size) return 0;
  if (t + 142 == size && (pg(t) == 0xF3 || pg(t) == 0x21)) {       /* (21h: made before 1.33.3) */
    m = str_mem(); asm_stub(m, t + org, w2(t + 18), (char)pg(t + 24)); str_rewind(m); q = xm(142); r = 1;
    for (i = 0; i < 142; i++) if ((q[i] = (char)sgetc(m)) != (char)pg(t + i) && i > 13) r = 0;
    str_close(m); if (r) { ovb[0] = q[18]; ovb[1] = q[19]; ovb[2] = q[24]; size = t; ov = 1; }
    xf(q); return r;
  }
  if (pg(t) == 0x31 && w2(t + 7) == org && w2(t + 12) == 0xB0ED && (b = w2(t + 4) - org) < size) for (i = 0; i < 3; i++) { ovb[i] = pg(b + i); ov = 2; }
  return 0;
}
/* ---- the text */
static void ch(char c) { if (ln < sizeof(l) - 1) l[ln++] = c; }
static void hx(u16 v, u8 n) { u8 d; while (n--) { d = (u8)(v >> (n * 4)) & 15; ch(d < 10 ? d + 48 : d + 55); } }
static void st(cc *s) { while (*s) ch(*s++); }
static void end_(u16 a, u16 n) {        /* -l: the address and the bytes behind the line */
  u8 i;
  if (lst) { do ch(' '); while (ln < 40); st("; "); hx(org + a, 4); for (i = 0; i < 4 && i < n; i++) { ch(' '); hx(pg(a + i), 2); } }
  ch('\n'); sputn(o, l, ln); ln = 0;
}
static void h8(u8 v) { if (v > 0x9F) ch('0'); hx(v, 2); ch('h'); }
static void lab(u16 a) { ch('L'); hx(org + a, 4); }
static void ins(u8 names) {             /* the text of dis(): a hexadecimal number gets a 0 in front, or it becomes a label */
  char *p = dt, *q; u16 v; u8 n, d;
  while (*p) {
    for (q = p, v = 0, n = 0; (*q >= '0' && *q <= '9') || (*q >= 'A' && *q <= 'F'); q++, n++) { d = *q <= '9' ? *q - '0' : *q - 55; v = v << 4 | d; }
    if (*q == 'h' && (n == 2 || n == 4)) {
      v -= org;
      if (names && n == 4 && v < size && peek(M_L, v)) lab(v); else { if (*p > '9') ch('0'); while (p <= q) ch(*p++); }
      p = q + 1;
    } else if (n) while (p < q) ch(*p++); else ch(*p++);
  }
}
static u8 txt(u8 c) { return c >= 32 && c < 127 && c != '"'; }
static u8 stop(u16 a) { return a >= size || get(M_C, a) || get(M_L, a); }
static void list(void) {
  u16 a, b; u8 n, i, c, x[4];
  for (a = 0; a < size; ) {
    ln = 0; if (get(M_L, a)) { lab(a); ch(':'); nlab++; }
    while (ln < 8) ch(' ');
    if (get(M_C, a)) {
      n = dis(org + a); for (i = 0; i < n; i++) x[i] = pg(a + i);
      if (dis_ok(x, n)) ins(x[0] != 1 && x[0] != 0x31);
      else { st("DB   "); for (i = 0; i < n; i++) { if (i) ch(','); h8(x[i]); } st("    ; "); st(dt); }
      end_(a, n);
      for (i = 1; i < n; i++) if (get(M_L, a + i)) { lab(a + i); st("   EQU  $-"); ch('0' + n - i); end_(a + i, 0); nlab++; }
      a += n; continue;
    }
    for (b = a, n = 0; n < 40 && b < size && txt(pg(b)); b++, n++) if (n && stop(b)) break;
    if (n > 3) { st("DB   \""); for (b = a; n--; ) ch(pg(b++)); ch('"'); end_(a, b - a); a = b; continue; }
    c = pg(a); for (b = a + 1; !stop(b) && pg(b) == c; b++) ;
    if (b - a > (c ? 15 : 7)) { st("DS   0"); hx(b - a, 4); ch('h'); if (c) { ch(','); h8(c); } end_(a, b - a); a = b; continue; }
    st("DB   "); b = a; n = 0; do { if (n) ch(','); h8(pg(b++)); } while (++n < 8 && !stop(b));
    end_(a, n); a = b;
  }
}
static u16 hexn(char **p) { u16 v = 0; char c; u8 d; for (; (c = lo((u8)**p)) != 0; ++*p) { if (isdg(c)) d = c - '0'; else if (c >= 'a' && c <= 'f') d = c - 87; else if (c == 'x') { v = 0; continue; } else break; v = v << 4 | d; } if (**p == 'h' || **p == 'H') ++*p; return v; }
/* for less and mc: the instruction b[4] at pc as text (t: 40 bytes; b, t: heap); its length */
u8 BANKED(dis_row)(u8 *b, u16 pc, char *t) { u8 n; one_ = b; onea = pc; n = dis(pc); one_ = 0; org = 0; ln = 0; ins(0); l[ln] = 0; strcpy(t, l); ln = 0; return n; }
i16 BANKED(c_dasm)(i16 n, char **v) {
  i16 i; char *p, *of = 0, *cp = 0, *t; u8 raw = 0, force = 0, aset = 0, r = 1, k, s_ = 0; Ent *e; u32 z; u8 *b;
  hs = in = o = 0; org = 0x100; hdr = 16; lst = 0; heapm = 0; nlab = nins = 0; ps = 0; ov = 0;
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'b') raw = 1; else if (*p == 'f') force = 1; else if (*p == 'l') lst = 1;
    else if ((*p == 'o' || *p == 'a' || *p == 'c') && !p[1] && i + 1 < n) { i++; if (*p == 'o') of = v[i]; else if (*p == 'c') cp = v[i]; else { t = v[i]; org = hexn(&t); aset = raw = 1; } break; }
    else { errs(v[0], v[i], "invalid option"); return 2; }
  }
  if (i != n - 1) { outln("usage: dasm [-o out.asm] [-f overwrite] [-l bytes] [-c more,code] [-b no header] [-a address] program.com"); return 2; }
  if (of && newdir(of, 0)) return 1;
  t = xm(strlen(v[i]) + 5); strcpy(t, v[i]); if (!strchr(basen(t), '.')) strcat(t, ".com");
  e = xm(sizeof(Ent)); b = xm(16); k = 0;
  if (fs_stat(t, e) || !(in = str_open(t, 0))) { errfs(v[0], t); goto out; }
  z = e->size; memset(b, 0, 16); fs_read(in->h, b, 16);
  if (!raw) {
    if (!b[0] && b[1] == 5) { z = b[2] | (u16)b[3] << 8; if (z > e->size - 16) z = e->size - 16; }
    else if (!b[0] && b[1] && b[1] < 12) { errs(v[0], t, b[1] == 3 || b[1] == 4 ? "a BASIC program (baslist shows it)" : "not a program for 0100h (dasm -b -a address: as it is)"); goto out; }
    else raw = 1;                       /* a .com of the IS-DOS: no header */
  }
  if (raw) { hdr = 0; if (!aset && !extis(t, ".com")) org = 0; }
  if (!z || z + org > 0x10000ul) { errs(v[0], t, z ? "too long" : "empty file"); goto out; }
  size = (u16)z; if (z == 0x10000ul) size = 0xFFFF;
  if (of) {
    p = fs_abs(of); cp = cp ? cp : ""; { char *q = fs_abs(t); k = eq(p, q); xf(q); } xf(p);
    if (k) { errs(v[0], of, "the source and the target are the same"); goto out; }
    if (!force && !fs_stat(of, e)) { errs(v[0], of, "exists already (-f overwrites it)"); goto out; }
  }
  /* the memory */
  hs = str_mem(); sg = xm(8); one = xm(1); pbf = xm(PB); pbo = 1; for (k = 0; k < 3; k++) mc_[k].b = xm(CB);
  msz = ((size + 7) >> 3) + CB & ~(CB - 1);
#ifndef HOST
  banklk = B34; mp = 0;
  for (k = msz > 5461 ? 2 : 1; k; k--) if ((sg[nsg] = (u8)seg_get()) != 0) nsg++; else break;
  if (k) { while (nsg) seg_put(sg[--nsg]);
    if (heap_big() < msz * 3 + 1500) { errs(v[0], t, "not enough memory for a program of this size"); goto out; }
    heapm = xm(msz * 3); }
  else {                                /* the program into the memory, too, when there is enough */
    u8 a = nsg, m = (u8)((size - 1) >> 14) + 1;
    while (m && (sg[nsg] = (u8)seg_get()) != 0) { nsg++; m--; }
    if (m) while (nsg > a) seg_put(sg[--nsg]);
    else { fs_seek(in->h, hdr); for (k = a; k < nsg; k++) { fs_seg = sg[k]; fs_read(in->h, (void *)0x4000, 16384); fs_seg = 0; } ps = a + 1; }
  }
#else
  heapm = xm((u32)msz * 3 > 0xFFFF ? 0xFFFF : msz * 3);
#endif
  s_ = stub();
  clr(M_C); clr(M_J); clr(M_L);
  low = 0; set(M_J, 0, 1);
  for (p = cp; p && *p; ) { u16 a = hexn(&p) - org; if (a < size) { set(M_J, a, 1); set(M_L, a, 1); } if (*p) p++; }
  trace();
  if (ov == 2) { ov = 0; set(M_C, 0, 0); set(M_C, 1, 0); set(M_C, 2, 0); low = 0; trace(); }        /* the jump to the start part */
  order();
  if (of) { if (!(o = str_open(of, 1))) { errfs(v[0], of); goto out; } } else o = fd[1];
  werr = 0; ln = 0;
  st(s_ ? "; dasm " : ";dasm "); { cc *q = basen(t); while (*q && ln < 60) ch(up((u8)*q++)); } ch('\n'); st(raw ? "; asm -b makes it again" : "; asm makes it again"); ch('\n'); sputn(o, l, ln); ln = 0;
  st("        ORG  "); if (org > 0x9FFF) ch('0'); hx(org, org > 0xFFF ? 4 : 3); ch('h'); end_(0, 0);
  list(); r = 0;
  if (of) { str_close(o); if (werr) r = 1; else { outs(of); outs(": "); outn(size); outs(" bytes, "); outn(nins); outs(" instructions, "); outn(nlab); outln(" labels"); } }
out:
#ifndef HOST
  banklk = 0;
#endif
  if (hs) { str_close(hs); xf(one); xf(pbf); for (k = 0; k < 3; k++) xf(mc_[k].b); xf(heapm); }
  if (in) str_close(in); xf(t); xf(e); xf(b);
  return r;
}
