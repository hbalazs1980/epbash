/* heap, strings, vectors */
#include "sh.h"
cc dot[] = ".", sedtmp[] = "sed.tmp";
/* block: u16 size (with header, even); bit 0 = used, bit 15 = permanent */
#ifdef HOST
typedef uint64_t hd; typedef uint32_t hs;
#define HM 16
#define PERM 0x40000000u
static union { char b[HEAPSZ]; uint64_t a; } hp_; static char *hbeg, *hend; static char *rov;
#define H(p) (*(hs *)(p))
#else
typedef u16 hs;
#define HM 2
#define PERM 0x8000u

#define hbeg ((char *)0xC300u)          /* tools/link.py checks that the data ends below */
#define hend ((char *)0xF000u)
static char *rov;
#define H(p) (*(hs *)(p))
#endif
#define SZ(h) ((h) & ~(PERM | 1u))

void heap_init(void) {
#ifdef HOST
  hbeg = hp_.b; hend = hp_.b + HEAPSZ;
#endif
  H(hbeg) = (hs)(hend - hbeg);
  rov = hbeg;
}
void *xm(u16 n) {
  char *p, *q; hs s, need; u8 pass;
  need = (n + HM + HM - 1) & ~(hs)(HM - 1);
#ifndef HOST
  if (need < 4) need = 4;
#endif
  for (pass = 0; pass < 2; pass++) {
    if (pass) rov = hbeg;
    for (p = rov; p < hend; p += SZ(s)) {
      s = H(p);
      if (s & 1) continue;
      while ((q = p + s) < hend && !(H(q) & 1)) s += H(q);     /* join */
      H(p) = s;
      if (s < need) continue;
      if (s - need >= HM * 2) { q = p + need; H(q) = s - need; H(p) = need | 1; rov = q; }
      else { H(p) = s | 1; rov = p + s; if (rov >= hend) rov = hbeg; }
      return p + HM;
    }
  }
  errs("out of memory", 0, 0);
  sh_abort(12);
  return 0;
}
void xf(void *p) {
  if (!p) return;
  p = (char *)p - HM;
  H(p) = SZ(H(p));
  if ((char *)p + H(p) == rov) rov = p; /* (next fit: only the last block is reused at once) */
}
void *xkeep(void *p) { H((char *)p - HM) |= PERM; return p; }
void heap_sweep(void) {
  char *p = hbeg; hs s;
  while (p < hend) { s = H(p); if ((s & 1) && !(s & PERM)) H(p) = SZ(s); p += SZ(s); }
  rov = hbeg;
}
u16 heap_free(void) {
  char *p = hbeg; hs s, t = 0;
  while (p < hend) { s = H(p); if (!(s & 1)) t += s; p += SZ(s); }
  return t;
}
u16 heap_temps(void) {
  char *p = hbeg; hs s; u16 t = 0;
  while (p < hend) { s = H(p); if ((s & 1) && !(s & PERM)) t++; p += SZ(s); }
  return t;
}
char *sdup(cc *s) { u16 n = strlen(s) + 1; char *p = xm(n); memcpy(p, s, n); return p; }
char *kdup(cc *s) { return xkeep(sdup(s)); }

void sb_init(Sb *b) { b->p = 0; b->n = b->cap = 0; }
void sb_c(Sb *b, char c) {
  char *q;
  if (b->n + 1 >= b->cap) {
    b->cap = b->cap ? b->cap + (b->cap >> 1) + 16 : 16;
    q = xm(b->cap);
    if (b->p) { memcpy(q, b->p, b->n); xf(b->p); }
    b->p = q;
  }
  b->p[b->n++] = c;
}
void sb_sn(Sb *b, cc *s, u16 n) {
  char *q;
  if (b->n + n + 1 >= b->cap) {
    b->cap = b->n + n + 16 + (b->n >> 1);
    q = xm(b->cap);
    if (b->p) { memcpy(q, b->p, b->n); xf(b->p); }
    b->p = q;
  }
  memcpy(b->p + b->n, s, n); b->n += n;
}
void sb_s(Sb *b, cc *s) { sb_sn(b, s, strlen(s)); }
void sb_n(Sb *b, i32 v) { char t[12]; ltoa10(v, t); sb_s(b, t); }
char *sb_done(Sb *b) {
  char *r;
  if (!b->p) return sdup("");
  b->p[b->n] = 0;
  r = b->p;
  if (b->cap - b->n > 24) { r = sdup(b->p); xf(b->p); }
  sb_init(b);
  return r;
}
void vec_init(Vec *v) { v->v = 0; v->n = v->cap = 0; }
void vec_add(Vec *v, char *s) {
  char **q;
  if (v->n + 1 >= v->cap) {
    v->cap += (v->cap >> 1) + 6;
    q = xm(v->cap * sizeof(char *));
    if (v->v) { memcpy(q, v->v, v->n * sizeof(char *)); xf(v->v); }
    v->v = q;
  }
  v->v[v->n++] = s; v->v[v->n] = 0;
}
void vec_free(Vec *v) {
  u16 i;
  for (i = 0; i < v->n; i++) xf(v->v[i]);
  xf(v->v); vec_init(v);
}
void vec_sort(Vec *v, u16 from) {
  u16 i, j, g, n = v->n - from; char **a = v->v + from, *t;
  if (v->n <= from) return;
  for (g = n >> 1; g; g >>= 1)
    for (i = g; i < n; i++) {
      t = a[i];
      for (j = i; j >= g && strcmp(a[j - g], t) > 0; j -= g) a[j] = a[j - g];
      a[j] = t;
    }
}
void ltoa10(i32 v, char *buf) {
  char t[11]; u8 i = 0; u32 u; u16 w;
  if (v < 0) { *buf++ = '-'; u = -(u32)v; } else u = v;
  while (u > 0xFFFF) { t[i++] = '0' + (u8)(u % 10); u /= 10; }
  w = (u16)u;
  do { t[i++] = '0' + (u8)(w % 10); w /= 10; } while (w);
  while (i) *buf++ = t[--i];
  *buf = 0;
}
i32 atol_(cc *s) {
  i32 v; u16 w = 0; u8 neg = 0, k = 4;
  while (isws(*s)) s++;
  if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
  while (isdg(*s) && k--) w = w * 10 + (*s++ - '0');
  v = w;
  while (isdg(*s)) v = v * 10 + (*s++ - '0');
  return neg ? -v : v;
}
u8 isnum(cc *s) {
  if (*s == '-' || *s == '+') s++;
  if (!*s) return 0;
  while (*s) if (!isdg(*s++)) return 0;
  return 1;
}
u8 up(u8 c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
u8 lo(u8 c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
u8 isdg(u8 c) { return c >= '0' && c <= '9'; }
u8 isal(u8 c) { c |= 32; return c >= 'a' && c <= 'z'; }
u8 isid(u8 c) { return c == '_' || isal(c) || isdg(c); }
u8 isws(u8 c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
char *joinpath(cc *a, cc *b) {
  Sb s; u16 n = strlen(a);
  sb_init(&s); sb_s(&s, a);
  if (n && a[n - 1] != '/' && a[n - 1] != ':') sb_c(&s, '/');
  sb_s(&s, b);
  return sb_done(&s);
}
cc *basen(cc *p) {
  cc *r = p;
  for (; *p; p++) if ((*p == '/' || *p == ':') && p[1]) r = p + 1;
  return r;
}

char *unesc(char *s) {
  char *p = s, *q = s;
  while (*p) { if (*p == '\\' && p[1]) p++; *q++ = *p++; }
  *q = 0;
  return s;
}

u8 nocase;
/* ---- pattern matching --------------------------------------------- */
static u8 inclass(cc *n, u8 l, u8 c) {
  switch (n[0]) {
  case 'a': if (n[2] == 'n') return isal(c) || isdg(c); return isal(c);
  case 'd': return isdg(c);
  case 'u': return c >= 'A' && c <= 'Z';
  case 'l': return c >= 'a' && c <= 'z';
  case 's': return isws(c) || c == 11 || c == 12;
  case 'b': return c == ' ' || c == '\t';
  case 'x': return isdg(c) || ((c | 32) >= 'a' && (c | 32) <= 'f');
  case 'c': return c < 32 || c == 127;
  case 'p': return c > 32 && c < 127 && (n[1] == 'r' || (!isal(c) && !isdg(c)));
  case 'g': return c > 32 && c < 127;
  }
  (void)l;
  return 0;
}
/* [set]: p is behind the [ ; *end = behind the ] ; also used by the regex */
u8 setmatch(cc *p, u8 c, cc **end) {
  u8 neg = 0, ok = 0, a, b; cc *st, *e;
  if (*p == '!' || *p == '^') { neg = 1; p++; }
  st = p;
  while (*p && (*p != ']' || p == st)) {
    if (*p == '[' && p[1] == ':' && (e = strstr(p + 2, ":]")) != 0) {
      if (inclass(p + 2, (u8)(e - p), c)) ok = 1;
      p = e + 2; continue;
    }
    if (*p == '\\' && p[1] && !(nocase & 2)) p++;
    a = *p++; b = a;
    if (*p == '-' && p[1] && p[1] != ']') { p++; if (*p == '\\' && !(nocase & 2)) p++; b = *p++; }
    if (c >= a && c <= b) ok = 1;
    if ((nocase & 1) && ((up(c) >= a && up(c) <= b) || (lo(c) >= a && lo(c) <= b))) ok = 1;
  }
  if (!*p) { *end = 0; return 0; }
  *end = p + 1;
  return ok != neg;
}
u8 match(cc *p, cc *s) {
  cc *e; char c;
  while ((c = *p++) != 0) {
    if (c == '*') {
      while (*p == '*') p++;
      if (!*p) return 1;
      do if (match(p, s)) return 1; while (*s++);
      return 0;
    }
    if (c == '[') {
      if (*s) { u8 r = setmatch(p, *s, &e); if (e) { if (!r) return 0; p = e; s++; continue; } }
      if (*s != '[') return 0;
      s++; continue;
    }
    if (c == '?') { if (!*s) return 0; s++; continue; }
    if (c == '\\' && *p) c = *p++;
    if (c != *s && !((nocase & 1) && lo(c) == lo(*s))) return 0;
    s++;
  }
  return !*s;
}

