/* text tools: cat head tail wc sort uniq cut */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
B(c_cat) {
  i16 i = 1, c; u8 num = 0, once = 0, bol = 1, sq = 0, ends = 0, emp = 0; Str *s; u16 ln = 0; char t[8], *p;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'n') num = 1; else if (*p == 'b') num = 2; else if (*p == 's') sq = 1; else if (*p == 'E') ends = 1; else return usage(v, "[-nbsE] [file ...]");
  }
  while ((s = nextin(n, v, &i, &once)) != 0) {
    if (tty(1) && sfill(s) && !s->buf[0]) s = bas_str(s);
    if (!num && !sq && !ends && fd[1]) str_copy(s, fd[1]);
    else while ((c = sgetc(s)) >= 0) {
      if (bol && c == '\n') { if (emp && sq) continue; emp = 1; } else if (bol) emp = 0;
      if (bol && (num == 1 || (num && c != '\n'))) { ltoa10(++ln, t); outpad(t, -6); outc('\t'); }
      bol = c == '\n';
      if (c == '\r' && tty(1)) continue;
      if (bol && ends) outc('$');
      outc((char)c);
    }
    str_close(s);
  }
  return fst;
}
B(c_head) {
  i16 i = 1, c; u8 once = 0, many, first = 1, bytes = 0, less = 0; i32 k = 10, j; Str *s; u16 m, w; char **q, *l;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    if (v[i][1] == 'n' || v[i][1] == 'c') { bytes = v[i][1] == 'c'; l = optarg_(v, n, &i, v[i] + 1); less = *l == '-'; k = atol_(l + less); } else k = atol_(v[i] + 1);
  }
  many = n - i > 1;
  while ((s = nextin(n, v, &i, &once)) != 0) {
    if (many) { if (!first) nl(); first = 0; outs("==> "); outs(fname); outln(" <=="); }
    if (less && k) {                    /* everything but the last k: they wait in a ring */
      m = (u16)k; w = 0; q = xm(bytes ? m : m * sizeof(char *)); if (!bytes) memset(q, 0, m * sizeof(char *));
      if (bytes) for (j = 0; (c = sgetc(s)) >= 0; ) { l = (char *)q + w; if (j < k) j++; else outc(*l); *l = (char)c; if (++w == m) w = 0; }
      else { while ((l = sgets_(s)) != 0) { if (q[w]) { outln(q[w]); xf(q[w]); } q[w] = l; if (++w == m) w = 0; } for (w = 0; w < m; w++) xf(q[w]); }
      xf(q);
    }
    else for (j = less ? 0x7FFFFFFF : k; j > 0 && (m = sfill(s)) != 0; ) {
      if (bytes) { w = m > j ? (u16)j : m; j -= w; } else { w = lfscan(s->buf + s->pos, m); if (w < m) { w++; j--; } }
      if (fd[1]) sputn(fd[1], s->buf + s->pos, w);
      s->pos += w;
    }
    str_close(s);
  }
  return fst;
}
B(c_tail) {
  i16 i = 1; u8 once = 0, from = 0, many, first = 1; u16 k = 10, j, c; u32 sz, bk; Ent *e; Str *s; char **r, *l; char *a; u8 lnl, by = 0;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    by = v[i][1] == 'c'; a = by || v[i][1] == 'n' ? optarg_(v, n, &i, v[i] + 1) : v[i] + 1;
    if (*a == '+') from = 1;
    if (*a == '-') a++;
    k = (u16)atol_(a);
  }
  many = n - i > 1;
  while ((s = nextin(n, v, &i, &once)) != 0) {
    if (many) { if (!first) nl(); first = 0; outs("==> "); outs(fname); outln(" <=="); }
    sz = 0; bk = by ? k : (u32)k * 48 + 256;           /* a file is read from near its end only */
    if (!from && s->type == S_FILE && !s->len) { e = xm(sizeof(Ent)); if (!fs_stat(fname, e)) sz = e->size; xf(e); }
again:
    if (sz) { str_seek(s, sz > bk ? sz - bk : 0); if (sz <= bk) sz = 0; }
    if (by && from) { i16 x; for (j = 1; (x = sgetc(s)) >= 0; ) if (j >= k) outc((char)x); else j++; }
    else if (by) {                      /* the last bytes: a ring */
      i16 x; a = xm(k + 1); j = c = 0;
      while ((x = sgetc(s)) >= 0) if (k) { a[j] = (char)x; if (++j >= k) j = 0; if (c < k) c++; }
      if (c < k) j = 0;
      for (; c; c--) { outc(a[j]); if (++j >= k) j = 0; }
      xf(a);
    }
    else if (from) { for (j = 1; (l = sgets_(s)) != 0; j++) { if (j >= k) { outs(l); if (lastnl) nl(); } xf(l); if (j == 65000u) j--; } }
    else {
      r = xm((k + 1) * sizeof(char *)); memset(r, 0, (k + 1) * sizeof(char *)); j = c = 0; lnl = 1;
      if (sz) xf(sgets_(s));            /* (the rest of a line) */
      while ((l = sgets_(s)) != 0) { lnl = lastnl; if (!k) { xf(l); continue; } xf(r[j]); r[j] = l; if (++j >= k) j = 0; if (c < k) c++; }
      if (c < k && sz) { for (j = 0; j < c; j++) xf(r[j]); xf(r); bk <<= 2; goto again; }     /* long lines: from farther back */
      if (c < k) j = 0;
      for (; c; c--) { outs(r[j]); if (c > 1 || lnl) nl(); xf(r[j]); r[j] = 0; if (++j >= k) j = 0; }
      xf(r);
    }
    str_close(s);
  }
  return fst;
}
static void wcl(u8 f, i32 l, i32 w, i32 c, cc *nm, u8 pad) {
  char t[12]; u8 first = 1; u8 k; i32 x;
  for (k = 1; k < 8; k <<= 1) if (f & k) { x = k == 1 ? l : k == 2 ? w : c; if (!first) outc(' '); first = 0; ltoa10(x, t); outpad(t, pad ? -7 : 0); }
  if (nm) { outc(' '); outs(nm); }
  nl();
}
static u16 nl_, nw; static u8 in_;      /* lines, words of a block; in_: inside a word */
#ifdef HOST
static void wcb(cc *q, u16 k) { u8 ch; do { ch = *q++; if (ch == '\n') nl_++; if (ch == ' ' || (ch < 14 && ch > 8)) in_ = 0; else if (!in_) { in_ = 1; nw++; } } while (--k); }
#else
static void wcb(cc *q, u16 k) __naked {
  (void)q; (void)k;
  __asm
	ld	a, (_in_)
	ld	c, a
1$:	ld	a, (hl)
	inc	hl
	cp	#33
	jr	nc, 3$
	cp	#32
	jr	z, 2$
	cp	#14
	jr	nc, 3$
	cp	#9
	jr	c, 3$
	cp	#10
	jr	nz, 2$
	push	hl
	ld	hl, (_nl_)
	inc	hl
	ld	(_nl_), hl
	pop	hl
2$:	ld	c, #0
	jr	4$
3$:	inc	c
	dec	c
	jr	nz, 4$
	inc	c
	push	hl
	ld	hl, (_nw)
	inc	hl
	ld	(_nw), hl
	pop	hl
4$:	dec	de
	ld	a, d
	or	e
	jr	nz, 1$
	ld	a, c
	ld	(_in_), a
	ret
  __endasm;
}
#endif
B(c_wc) {
  i16 i = 1; u16 k; u8 f = 0, once = 0, many, st; char *p; Str *s; i32 l, w, b, tl = 0, tw = 0, tb = 0;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) f |= *p == 'l' ? 1 : *p == 'w' ? 2 : 4;
  if (!f) f = 7;
  many = n - i > 1; st = i >= n;
  while ((s = nextin(n, v, &i, &once)) != 0) {
    l = w = b = 0; in_ = 0;
    while ((k = sfill(s)) != 0) {
      b += k; nl_ = nw = 0; wcb(s->buf + s->pos, k); s->pos += k;
      l += nl_; w += nw;
    }
    str_close(s);
    wcl(f, l, w, b, st ? 0 : fname, (f & (f - 1)) != 0);
    tl += l; tw += w; tb += b;
  }
  if (many) wcl(f, tl, tw, tb, "total", (f & (f - 1)) != 0);
  return fst;
}
/* ---- sort: runs in the heap, merged when there are more ----------- */
static u8 suniq; static u8 skey; static char ssep;
static u8 skend;
#define DG(c) ((u8)((c) - '0') < 10)
#define WS(c) ((c) == ' ' || (c) == '\t' || (c) == '\r')
static cc *skp(cc *s, u8 k) {
  if (!k) return s;
  while (--k) {
    if (ssep) { while (*s && *s != ssep) s++; if (*s) s++; }
    else { while (WS(*s)) s++; while (*s && !WS(*s)) s++; }
  }
  return s;
}
/* numbers of any length, compared as text (no multiplications: that is slow here) */
static cc *nskip(cc *s, u8 *neg) {
  while (WS(*s)) s++;
  *neg = *s == '-'; if (*neg) s++;
  while (*s == '0') s++;
  return s;
}
static u8 nzero(cc *s) { if (*s == '.') s++; while (*s == '0') s++; return !isdg((u8)*s); }
#ifndef HOST
/* two numbers that begin with 1-9: which one is longer, else the first different digit; 0: the same up to the end of the digits */
static i16 ndig(cc *a, cc *b) __naked {
  (void)a; (void)b;
  __asm
1$:	ld	a, (de)			; HL = a, DE = b
	ld	c, a
	xor	(hl)
	jr	nz, 2$
	ld	a, c
	sub	#48
	cp	#10
	inc	hl
	inc	de
	jr	c, 1$
	ld	de, #0			; the same digits
	ret
2$:	ld	a, c			; different: is one of them at its end?
	sub	#48
	cp	#10
	ld	a, (hl)
	jr	nc, 5$
	sub	#48
	cp	#10
	jr	nc, 7$			; a is shorter
	ld	a, (hl)
	cp	c
	ld	bc, #1
	jr	nc, 3$
	ld	bc, #-1
3$:	inc	hl			; BC = the answer when they are equally long
	inc	de
	ld	a, (hl)
	sub	#48
	cp	#10
	ld	a, (de)
	jr	nc, 4$
	sub	#48
	cp	#10
	jr	c, 3$
	ld	de, #1			; b is shorter
	ret
4$:	sub	#48
	cp	#10
	jr	c, 7$
	ld	d, b
	ld	e, c
	ret
5$:	sub	#48			; b ends here
	cp	#10
	ld	de, #0
	ret	nc
	inc	e
	ret
7$:	ld	de, #-1
	ret
  __endasm;
}
#endif
static i16 ncmp(cc *a, cc *b) {
  u8 na, nb, x, y; i16 d = 0;
#ifndef HOST
  if ((u8)(*a - '1') < 9 && (u8)(*b - '1') < 9 && (d = ndig(a, b)) != 0) return d;
#endif
  a = nskip(a, &na); b = nskip(b, &nb);
  if (na != nb) { if (nzero(a) && nzero(b)) return 0; return na ? -1 : 1; }
  while (DG(*a) && DG(*b)) { if (!d && *a != *b) d = (u8)*a < (u8)*b ? -1 : 1; a++; b++; }
  if (isdg((u8)*a)) d = 1; else if (isdg((u8)*b)) d = -1;
  if (!d) {                             /* the decimals */
    a = *a == '.' ? a + 1 : ""; b = *b == '.' ? b + 1 : "";
    while (!d && (isdg((u8)*a) || isdg((u8)*b))) {
      x = isdg((u8)*a) ? *a++ : '0'; y = isdg((u8)*b) ? *b++ : '0';
      d = (i16)x - (i16)y;
    }
  }
  return na ? -d : d;
}
/* up to 4 keys; one without letters of its own takes the general ones */
enum { SN = 1, SR = 2, SF = 4, SB = 8 };
static u8 nkey, kb[4], ke[4], kf[4], gfl, sst;
static u8 k1, k1f;                      /* one key up to the end of the line (or the whole line) with these letters: its place is kept beside the line */
static cc *kx(cc *a) { a = skp(a, nkey ? kb[0] : 0); if (k1f & (SB | SN)) while (WS(*a)) a++; return a; }
static i16 kcmp(cc *a, cc *x, cc *b, cc *y) {
  i16 r;
  if (k1f & SN) r = ncmp(x, y);
  else if (!(k1f & SF)) r = strcmp(x, y);
  else { while (*x && (*x == *y || up(*x) == up(*y))) x++, y++; r = (i16)up(*x) - (i16)up(*y); }
  if (r) return k1f & SR ? -r : r;
  if (suniq | sst) return 0;
  r = strcmp(a, b); return gfl & SR ? -r : r;
}
static i16 scmp(cc *a, cc *b) {
  i16 r = 0; cc *x, *y, *xe, *ye; u8 k = 0, f;
  if (!nkey && !(gfl & ~SR)) { r = strcmp(a, b); return gfl ? -r : r; }
  if (k1) return kcmp(a, kx(a), b, kx(b));
  do {
    f = nkey && kf[k] ? kf[k] : gfl; skey = nkey ? kb[k] : 0; skend = nkey ? ke[k] : 0;
    x = skp(a, skey); y = skp(b, skey); xe = a + strlen(a); ye = b + strlen(b);
    if (skend) { xe = skp(x, skend - skey + 2); ye = skp(y, skend - skey + 2); if (ssep) { if (xe > x && xe[-1] == ssep) xe--; if (ye > y && ye[-1] == ssep) ye--; } }
    if (f & SB) { while (isws((u8)*x)) x++; while (isws((u8)*y)) y++; }
    if (f & SN) r = ncmp(x, y);
    else if (!skend && !(f & SF)) r = strcmp(x, y);
    else {
      while (x < xe && y < ye && (*x == *y || (f & SF && up(*x) == up(*y)))) x++, y++;
      r = (i16)(x < xe ? (f & SF ? up(*x) : (u8)*x) : 0) - (i16)(y < ye ? (f & SF ? up(*y) : (u8)*y) : 0);
    }
    if (r) return f & SR ? -r : r;
  } while (++k < nkey);
  if (suniq | sst) return 0;
  r = strcmp(a, b);
  return gfl & SR ? -r : r;
}
static u8 sflag(char c) { return c == 'n' || c == 'g' ? SN : c == 'r' ? SR : c == 'f' ? SF : c == 'b' ? SB : 0; }
static void ssort(Vec *l) {             /* shell sort */
  u16 i, j, g, n = l->n, e; char *t, **a = l->v, **q; cc **kv = 0, **w, *kt; u8 plain_ = !nkey && !(gfl & ~SR);
  if (!plain_ && suniq | sst && n > 1) {        /* equal ones keep their order: merging */
    q = xm(n * sizeof(char *));
    for (g = 1; g < n; g <<= 1) for (i = 0; i + g < n; i = e) {
      u16 x = 0, y = i + g, o = i; chkint();
      e = n - y > g ? y + g : n; memcpy(q, a + i, g * sizeof(char *));
      while (x < g) if (y < e && scmp(q[x], a[y]) > 0) a[o++] = a[y++]; else a[o++] = q[x++];
    }
    xf(q); return;
  }
  if (k1 && n > 1) { kv = xm(n * sizeof(cc *)); for (i = 0; i < n; i++) kv[i] = kx(a[i]); }
  for (g = 1; g < n / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) {
    chkint();
    for (i = g; i < n; i++) {
      t = a[i]; j = i; q = a + i;
      if (kv) { kt = kv[i]; w = kv + i; while (j >= g && kcmp(q[-(i16)g], w[-(i16)g], t, kt) > 0) { *q = q[-(i16)g]; q -= g; *w = w[-(i16)g]; w -= g; j -= g; } *w = kt; }
      else
      if (plain_) while (j >= g && strcmp(q[-(i16)g], t) > 0) { *q = q[-(i16)g]; q -= g; j -= g; }
      else while (j >= g && scmp(q[-(i16)g], t) > 0) { *q = q[-(i16)g]; q -= g; j -= g; }
      *q = t;
    }
  }
  if (kv) xf(kv);
  if (plain_ && gfl) for (i = 0, j = n - 1; n && i < j; i++, j--) { t = a[i]; a[i] = a[j]; a[j] = t; }
}
static void wrrun(Vec *l, Str *o) {
  u16 i; char *last = 0;
  for (i = 0; i < l->n; i++) {
    if (suniq && last && !scmp(last, l->v[i])) continue;
    last = l->v[i];
    sputn(o, last, strlen(last));
    sputc(o, '\n');
  }
  vec_free(l);
}
/* merge n runs (they are closed); the result goes to o */
static void merge(Str **run, u8 n, Str *o) {
  char *top_[8], *l, *last = 0; cc *kt[8]; u8 k, b;
  for (k = 0; k < n; k++) { top_[k] = l = sgets_(run[k]); if (k1 && l) kt[k] = kx(l); }
  for (;;) {
    for (b = 255, k = 0; k < n; k++) if (top_[k] && (b == 255 || (k1 ? kcmp(top_[b], kt[b], top_[k], kt[k]) : scmp(top_[b], top_[k])) > 0)) b = k;
    if (b == 255) break;
    l = top_[b]; if ((top_[b] = sgets_(run[b])) != 0 && k1) kt[b] = kx(top_[b]);
    if (!suniq || !last || scmp(last, l)) { sputn(o, l, strlen(l)); sputc(o, '\n'); }
    xf(last); last = l;
  }
  xf(last);
  for (k = 0; k < n; k++) str_close(run[k]);
}
B(c_sort) {
  i16 i = 1; u8 once = 0, nr = 0; char *p, *l, *of = 0; u16 chk = 0, hf; Str *s, *o, *run[8]; Vec x; u8 lev[8], q;
  gfl = nkey = suniq = sst = 0; ssep = 0; fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (sflag(*p)) gfl |= sflag(*p); else if (*p == 'u') suniq = 1; else if (*p == 's') sst = 1;
    else if (*p == 'k') {
      p = optarg_(v, n, &i, p); if (nkey == 4) break;
      kb[nkey] = (u8)atol_(p); { char *q = strchr(p, ','); ke[nkey] = q ? (u8)atol_(q + 1) : 0; }
      for (kf[nkey] = 0; *p; p++) kf[nkey] |= sflag(*p);
      nkey++; break;
    }
    else if (*p == 't') { ssep = *optarg_(v, n, &i, p); break; }
    else if (*p == 'o') { of = optarg_(v, n, &i, p); break; }
    else return usage(v, "[-rnfubs] [-k from[,to][nrfb]]... [-t sep] [-o file] [file ...]");
  }
  for (chk = i; (i16)chk + 1 < n; chk++) if (eq(v[chk], "-o")) { of = v[chk + 1]; for (n -= 2; (i16)chk < n; chk++) v[chk] = v[chk + 2]; }       /* sort file -o file */
  chk = 0; vec_init(&x); k1f = nkey && kf[0] ? kf[0] : gfl; k1 = nkey < 2 && !(nkey && ke[0]) && (nkey || gfl & ~SR);
  while ((s = nextin(n, v, &i, &once)) != 0) {
    while ((l = sgets_(s)) != 0) {
      vec_add(&x, l);
      hf = strlen(l) + 6 + 2 * sizeof(char *);
      if (chk > hf) { chk -= hf; continue; }           /* (heap_free() looks at every line) */
      if ((hf = heap_free()) > 3600 + x.n * sizeof(char *)) chk = (hf - 3500 - x.n * sizeof(char *)) >> 1;
      else {
        chk = 0;
        ssort(&x); run[nr] = str_mem(); wrrun(&x, run[nr]); str_rewind(run[nr]); lev[nr++] = 0;
        while ((q = nr > 3 && lev[nr - 4] == lev[nr - 1] ? 4 : nr == 6 ? 3 : 0) != 0) {      /* four of a kind become one bigger run */
          nr -= q; o = str_mem(); merge(run + nr, q, o); str_rewind(o); run[nr] = o; lev[nr++]++;
        }
      }
    }
    str_close(s);
  }
  ssort(&x);
  if (of) { o = str_open(of, 1); if (!o) { errfs("sort", of); vec_free(&x); while (nr) str_close(run[--nr]); return 2; } } else o = fd[1];
  if (!nr) wrrun(&x, o);
  else {
    run[nr] = str_mem(); wrrun(&x, run[nr]); str_rewind(run[nr]); nr++;
    merge(run, nr, o);
  }
  if (of) str_close(o);
  return fst;
}
B(c_uniq) {
  i16 i = 1; u8 once = 0, cnt = 0, dup = 0, uq = 0, ic = 0, same; char *p, *l, *last = 0, t[8]; u16 c = 0; Str *s;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) if (*p == 'c') cnt = 1; else if (*p == 'd') dup = 1; else if (*p == 'u') uq = 1; else if (*p == 'i') ic = 1;
  s = nextin(n, v, &i, &once); if (!s) return 1;
  do {
    l = sgets_(s); same = 0;
    if (l && last) { char *x = l, *y = last; while (*x && (*x == *y || (ic && lo(*x) == lo(*y)))) x++, y++; same = *x == *y; }
    if (same) { c++; xf(l); continue; }
    if (last && !(dup && c < 2) && !(uq && c > 1)) { if (cnt) { ltoa10(c, t); outpad(t, -7); outc(' '); } outln(last); }
    xf(last); last = l; c = 1;
  } while (last);
  str_close(s);
  return fst;
}
#define CMX 1024
static char *cm;                        /* cm[k]: is k in the list? */
static u8 inlist(cc *l, u16 k) {        /* 1,3-5,7- */
  u16 a, b;
  while (*l) {
    a = *l == '-' ? 1 : (u16)atol_(l); while (isdg((u8)*l)) l++;
    b = a; if (*l == '-') { l++; b = isdg((u8)*l) ? (u16)atol_(l) : 0xFFFF; while (isdg((u8)*l)) l++; }
    if (!k) { if (a < CMX && b >= a) memset(cm + a, 1, (b < CMX ? b : CMX - 1) - a + 1); }     /* 0: the whole list -> cm */
    else if (k >= a && k <= b) return 1;
    if (*l == ',') l++; else if (*l) return 0;
  }
  return 0;
}
B(c_cut) {
  i16 i = 1; u8 once = 0, md = 0, sup = 0, f; char d = '\t', *p, *l, *lst = "", *q, *od = 0; Str *s; u16 k;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'd') { d = *optarg_(v, n, &i, p); break; }
    if (*p == 'f' || *p == 'c' || *p == 'b') { md = *p; lst = optarg_(v, n, &i, p); break; }
    if (*p == 's') sup = 1;
  }
  (void)od;
  if (!md) return usage(v, "-c list | -f list [-d char] [file ...]");
  cm = xm(CMX); memset(cm, 0, CMX); inlist(lst, 0);
  while ((s = nextin(n, v, &i, &once)) != 0) {
    for (;;) {
      if (md != 'f') {                  /* a line that is not in the buffer as a whole may be of any length: character by character */
        if (!(k = sfill(s))) break;
        if (lfscan(s->buf + s->pos, k) == k) {
          i16 c, r = 0;
          for (k = 1; (c = sgetc(s)) >= 0 && c != '\n'; k++) { if (r) outc('\r'); r = 0; if (k < CMX ? cm[k] : inlist(lst, k)) { if (c == '\r') r = 1; else outc((char)c); } }
          nl(); continue;
        }
      }
      if (!(l = sgets_(s))) break;
      if (md != 'f') { for (k = 1, p = l; *p; p++, k++) if (k < CMX ? cm[k] : inlist(lst, k)) outc(*p); nl(); }
      else if (!strchr(l, d)) { if (!sup) outln(l); }
      else {
        f = 1;
        for (k = 1, p = l; ; k++) {
          q = strchr(p, d); if (q) *q = 0;
          if (k < CMX ? cm[k] : inlist(lst, k)) { if (!f) outc(d); f = 0; outs(p); }
          if (!q) break;
          p = q + 1;
        }
        nl();
      }
      xf(l);
    }
    str_close(s);
  }
  xf(cm);
  return fst;
}
B(c_tee) {
  i16 i = 1; u8 ap = 1, k = 0, j; Str *s[6]; u16 m;
  if (i < n && eq(v[i], "-a")) { ap = 2; i++; }
  for (; i < n && k < 6; i++) { s[k] = str_open(v[i], ap); if (s[k]) k++; else errfs("tee", v[i]); }
  while (fd[0] && (m = sfill(fd[0])) != 0) {
    char *p = fd[0]->buf + fd[0]->pos;
    if (fd[1]) sputn(fd[1], p, m);
    for (j = 0; j < k; j++) sputn(s[j], p, m);
    fd[0]->pos += m;
  }
  while (k) str_close(s[--k]);
  return 0;
}
B(c_seq) {
  i16 i = 1; i32 a = 1, st = 1, b; char *sep = "\n", *f = 0; u8 w = 0, first = 1; char t[12]; u8 wd = 0;
  for (; i < n && v[i][0] == '-' && isal((u8)v[i][1]); i++) { if (v[i][1] == 's') sep = optarg_(v, n, &i, v[i] + 1); else if (v[i][1] == 'w') w = 1; }
  (void)f;
  if (n - i < 1) return usage(v, "[-w] [-s sep] [first [step]] last");
  b = atol_(v[n - 1]); if (n - i > 1) a = atol_(v[i]); if (n - i > 2) st = atol_(v[i + 1]);
  if (!st) return usage(v, "step 0");
  if (w) { ltoa10(a, t); wd = strlen(t); ltoa10(b, t); if (strlen(t) > wd) wd = strlen(t); }
  for (; st > 0 ? a <= b : a >= b; a += st) {
    if (!first) outs(sep);
    first = 0; ltoa10(a, t);
    if (w) { u8 l = strlen(t); for (; l < wd; l++) outc('0'); }
    outs(t);
  }
  if (!first) nl();
  return 0;
}
B(c_xargs) {
  i16 i = 1, st = 0, c; u16 per = 0, base; Vec a; char *rep = 0; Sb b; Str *in; u8 q = 0, any = 0, end = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) { if (v[i][1] == 'n') per = (u16)atol_(optarg_(v, n, &i, v[i] + 1)); else if (v[i][1] == 'I') { rep = optarg_(v, n, &i, v[i] + 1); } }
  in = fd[0]; if (!in) return 1;
  if (!per) per = 60;
  vec_init(&a);
  if (rep) {
    char *l, *p, *z; i16 k;
    while ((l = sgets_(in)) != 0) {
      for (k = i; k < n; k++) {
        sb_init(&b);
        for (p = v[k]; (z = strstr(p, rep)) != 0; p = z + strlen(rep)) { while (p < z) sb_c(&b, *p++); sb_s(&b, l); }
        sb_s(&b, p); vec_add(&a, sb_done(&b));
      }
      xf(l); fd[0] = 0;
      if (a.n && run_argv(a.v, a.n)) st = 123;
      fd[0] = in; vec_free(&a);
      if (flow) break;
    }
    return st;
  }
  while (!end) {
    if (i < n) { i16 k; for (k = i; k < n; k++) vec_add(&a, sdup(v[k])); } else vec_add(&a, sdup("echo"));
    base = a.n;
    while (a.n - base < per && !end) {
      sb_init(&b); q = 0;
      do c = sgetc(in); while (c >= 0 && isws((u8)c));
      for (; c >= 0 && (q || !isws((u8)c)); c = sgetc(in)) {
        if (q ? c == q : (c == '\'' || c == '"')) { q = q ? 0 : (u8)c; if (!b.p) { sb_c(&b, 'x'); b.n = 0; } continue; }
        if (c == '\\' && !q) c = sgetc(in);
        if (c >= 0) sb_c(&b, (char)c);
      }
      if (b.p) vec_add(&a, sb_done(&b));
      if (c < 0) end = 1;
    }
    if (a.n > base || !any) { any = 1; fd[0] = 0; if (run_argv(a.v, a.n)) st = 123; fd[0] = in; }
    vec_free(&a);
    if (flow) break;
  }
  return st;
}
/* two rare tests of [ and [[ (regex.c): -v, and -nt -ot -ef */
u8 BANKED(t_isset)(char *s) {
  Var *v; u8 r;
    char *b = strchr(s, '['), *t; i16 ix;
    if (!b) { v = var_find(s); return v && (v->val || (v->el && (v->fl & VF_ASSOC ? var_get(s) != 0 : arr_get(v, 0) != 0))); }
    *b = 0; v = var_find(s); *b++ = '['; t = sdup(b); if (*t) t[strlen(t) - 1] = 0;
    if (!v) { xf(t); return 0; }
    if (eq(t, "@") || eq(t, "*")) r = v->el != 0; else { ix = arr_ix(v, t); r = arr_get(v, ix) != 0; }
    xf(t); return r;
}
u8 BANKED(t_newer)(u8 k, char *a, char *b) {
  Ent *e, *f; u8 r = 0;
  e = xm(sizeof(Ent)); f = xm(sizeof(Ent));
  if (k == 14) { char *t = a; a = b; b = t; }
  if (!fs_stat(a, e)) { if (fs_stat(b, f)) r = k != 15; else r = k == 15 ? eq(a, b) : e->date > f->date || (e->date == f->date && e->time > f->time); }
  xf(e); xf(f);
  return r;
}
