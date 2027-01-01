/* backtracking regular expressions (BRE and ERE) and [[ ]] , test */
#include "sh.h"
u8 re_on;                               /* there is a compiled program */
u16 re_so[10], re_eo[10];
/* nodes: 3-byte records in a heap block */
enum { O_CHR = 1, O_ANY, O_SET, O_BOL, O_EOL, O_GRP, O_END, O_REF, O_WB, O_NWB };
typedef struct At { u8 op; u8 c; u8 min, max; struct Alt *alt; cc *set; u8 *bm; struct At *next; cc *nf; } At;  /* max 255 = no limit */
typedef struct Alt { struct Alt *next; At *first; } Alt;
typedef struct Cont { struct Cont *up; At *grp; u8 cnt; cc *st; u16 oso; } Cont;
static cc *rp;                          /* the pattern while it is read; then: the places that led to nothing (memo), 0 = not needed yet */
static cc *subj; static u8 ere, ic, ng, nbol; static u16 steps;
/* ng: the number of the groups while a pattern is read (steps: the other two bits), then 1 it has groups, 2 it has .* , 4 a back reference.
   nf (of a .* outside groups, when there is no 4): what comes after it fits nowhere from here on, in this line */
static u8 fs[10], fn;                    /* the characters a match can begin with; fn: how many (0 = not known, 255 = only at the beginning) */
static Alt *ralt(u8 d);
static u8 spec(char c) {                /* the special character at rp, \( style normalized; 0 = none */
  if (ere) { if (*rp == c) { rp++; return 1; } return 0; }
  if (*rp == '\\' && rp[1] == c) { rp += 2; return 1; }
  return 0;
}
static u8 isspec(char c) { cc *s = rp; u8 r = spec(c); rp = s; return r; }
static void rerr(void) { errs("regex", 0, "invalid pattern"); sh_abort(2); }
static At *ratom(At *prev) {
  At *a = xm(sizeof(At)); char c;
  a->min = a->max = 1; a->next = 0; a->alt = 0; a->set = 0; a->bm = 0; a->c = 0; a->nf = 0;
  if (spec('(')) {
    a->op = O_GRP; a->c = ++ng; a->alt = ralt(1);
    if (!spec(')')) rerr();
  } else {
    c = *rp++;
    if (c == '.') a->op = O_ANY;
    else if (c == '[') { cc *e; a->op = O_SET; a->set = rp; nocase = 2; setmatch(rp, 'a', &e); nocase = 0; if (!e) rerr(); rp = e; }
    else if (c == '^' && (ere || !prev)) a->op = O_BOL;
    else if (c == '$' && (ere || !*rp || (*rp == '\\' && (rp[1] == ')' || rp[1] == '|')))) a->op = O_EOL;
    else {
      a->op = O_CHR;
      if (c == '\\') {
        c = *rp; if (!c) rerr();
        rp++;
        if (c >= '1' && c <= '9') { a->op = O_REF; c -= '0'; steps |= 4; }
        else if (c == 'n') c = '\n';
        else if (c == 't') c = '\t';
        else if (c == 'b' || c == '<' || c == '>') a->op = O_WB;
        else if (c == 'w') { a->op = O_SET; a->set = "[:alnum:]_]"; }
        else if (c == 'W') { a->op = O_SET; a->set = "^[:alnum:]_]"; }
        else if (c == 's') { a->op = O_SET; a->set = "[:space:]]"; }
        else if (c == 'S') { a->op = O_SET; a->set = "^[:space:]]"; }
      }
      a->c = c;
    }
  }
  for (;;) {                            /* repeats */
    if (*rp == '*' && (ere || prev || a->op != O_BOL)) { rp++; a->min = 0; a->max = 255; }
    else if (isspec('+')) { spec('+'); a->max = 255; }
    else if (isspec('?')) { spec('?'); a->min = 0; }
    else if (isspec('{')) {
      cc *s = rp; spec('{');
      if (!isdg((u8)*rp) && *rp != ',') { rp = s; break; }
      a->min = (u8)atol_(rp); while (isdg((u8)*rp)) rp++;
      a->max = a->min;
      if (*rp == ',') { rp++; a->max = isdg((u8)*rp) ? (u8)atol_(rp) : 255; while (isdg((u8)*rp)) rp++; }
      if (!spec('}')) rerr();
    } else break;
  }
  if (a->op == O_ANY && a->max == 255) steps |= 2;
  return a;
}
static Alt *ralt(u8 d) {
  Alt *f = 0, **q = &f; At **p, *prev;
  for (;;) {
    *q = xm(sizeof(Alt)); (*q)->next = 0; (*q)->first = 0; p = &(*q)->first; prev = 0;
    if (!ere && *rp == '*') { *p = prev = xm(sizeof(At)); memset(prev, 0, sizeof(At)); prev->op = O_CHR; prev->c = '*'; prev->min = prev->max = 1; p = &prev->next; rp++; }
    while (*rp && !isspec('|') && !(d && isspec(')'))) { *p = prev = ratom(prev); p = &prev->next; }
    *p = xm(sizeof(At)); memset(*p, 0, sizeof(At)); (*p)->op = O_END;
    q = &(*q)->next;
    if (!spec('|')) return f;
  }
}
static void afree(Alt *a) {
  Alt *n; At *t, *m;
  for (; a; a = n) { n = a->next; for (t = a->first; t; t = m) { m = t->next; if (t->alt) afree(t->alt); xf(t->bm); xf(t); } xf(a); }
}
/* Hard regular expressions, as (a*)*b: the same way is tried again and again, and the time doubles with every character. Once a search has made 4096 steps, the places
   that led to nothing are kept: the part of the pattern, the place in the line and the rounds of the groups around it. The table forgets: that only costs time.
   a 0: makes it. cnt + 128: put it down; else 1 = it is there. cnt 127: a is not a group. With \\1 in the pattern regex.c does not ask */
typedef struct { At *a; cc *s; u8 c[4]; } Mem;
static u8 norm_(At *g, u8 n) { return g->max == 255 && n > g->min ? g->min : n; }
static u8 memo(At *a, cc *s, Cont *k, u8 cnt) {
  Mem *m, x; u16 h, z; u8 i = 0;
  if (!a) {
    z = heap_big(); if (z < 3500) return 0;
    z = z > 9000 ? 512 : 256; rp = xm(z * sizeof(Mem) + sizeof(Mem)); memset((void *)rp, 0, z * sizeof(Mem) + sizeof(Mem)); *(u16 *)rp = z - 1; return 0;
  }
  x.c[0] = x.c[1] = x.c[2] = 0; x.c[3] = 0; x.a = a; x.s = s;
  if ((cnt & 127) == 126 && (a->max != 255 || a->min > 125)) return 0;
  if ((cnt & 127) != 127) x.c[i++] = norm_(a, cnt & 127);
  for (; k; k = k->up) if (k->grp->min > 1 || k->grp->max != 255 && k->grp->max != 1) {
    if (i > 3 || k->cnt > 126) return 0;
    x.c[i++] = norm_(k->grp, k->cnt) | (k->st == s ? 128 : 0);
  }
  h = (u16)((char *)a - (char *)0) >> 1; h += (u16)((char *)s - (char *)0) * 7 + x.c[0] * 13 + x.c[1] * 29 + x.c[2] * 53;
  m = (Mem *)rp + 1 + (h & *(u16 *)rp);
  if (cnt & 128) { *m = x; return 0; }
  return !memcmp(m, &x, sizeof(Mem));
}
static cc *mseq(At *a, cc *s, Cont *k);
static const u8 bits[] = { 1, 2, 4, 8, 16, 32, 64, 128 };
static u8 one(At *a, cc *s) {
  cc *e; u8 r, c, m, *p;
  if (!*s) return 0;
  switch (a->op) {
  case O_CHR: return *s == (char)a->c || (ic && lo(*s) == lo(a->c));
  case O_ANY: return 1;
  case O_SET:                           /* what is known about a character is kept: 32 bytes of known ones, 32 bytes of answers */
    if (!a->bm) { a->bm = xm(64); memset(a->bm, 0, 64); }
    c = (u8)*s; p = a->bm + (c >> 3); m = bits[c & 7];
    if (*p & m) return p[32] & m;
    *p |= m; nocase = 2 | ic; r = setmatch(a->set, *s, &e); nocase = 0; if (r) p[32] |= m; return r;
  }
  return 0;
}
static u8 wch(cc *s) { return s >= subj && isid((u8)*s); }
/* one more round of a group, or what follows it */
static cc *mgrp(At *a, cc *s, Cont *k, u8 cnt) {
  Alt *l; Cont c; cc *r; u16 so, eo; cc *ls = k ? k->st : 0;
  (void)ls;
  if (rp && memo(a, s, k, cnt > 126 ? 126 : cnt)) return 0;
  if (cnt < a->max) {
    c.up = k; c.grp = a; c.cnt = cnt + 1; c.st = s;
    so = re_so[a->c < 10 ? a->c : 0]; eo = re_eo[a->c < 10 ? a->c : 0];
    c.oso = so;
    for (l = a->alt; l; l = l->next) if ((r = mseq(l->first, s, &c)) != 0) return r;
    if (a->c < 10) { re_so[a->c] = so; re_eo[a->c] = eo; }
  }
  r = cnt >= a->min ? mseq(a->next, s, k) : 0;
  if (!r && rp) memo(a, s, k, (cnt > 126 ? 126 : cnt) | 128);
  return r;
}
#ifdef HOST
static u16 rfind(cc *s, u16 n, u8 c) { for (;; n--) { if ((u8)s[n] == c) return n; if (!n) return 0xFFFF; } }
#else
static u16 rfind(cc *s, u16 n, u8 c) __naked {  /* the last c in s[0] ... s[n]; FFFFh: none */
  (void)s; (void)n; (void)c;
  __asm
	add	hl, de
	ld	b, d
	ld	c, e
	inc	bc
	pop	de
	dec	sp
	pop	af			; (a: c)
	push	de
	cpdr
	ld	d, b
	ld	e, c
	ret	z
	ld	de, #0xFFFF
	ret
  __endasm;
}
#endif
static cc *mseq(At *a, cc *s, Cont *k) {
  cc *r, *p; u16 n, so, eo; u8 g, q;
  for (;; a = a->next) {
    if (a->op == O_CHR && a->max == 1 && a->min && !ic) { if (*s != (char)a->c) return 0; s++; continue; }     /* (most of the time) */
    if (!(++steps & 255)) { chkint(); if (steps == 4096 && !rp && !(ng & 4)) memo(0, 0, 0, 0); }        /* (a hard one) */
    switch (a->op) {
    case O_END:
      if (!k) return s;
      g = k->grp->c;
      if (g < 10) { so = re_so[g]; eo = re_eo[g]; re_so[g] = k->st - subj; re_eo[g] = s - subj; }
      if (s == k->st) r = mseq(k->grp->next, s, k->up);   /* an empty round: go on */
      else r = mgrp(k->grp, s, k->up, k->cnt);
      if (!r && g < 10) { re_so[g] = so; re_eo[g] = eo; }
      return r;
    case O_BOL: if (s != subj || nbol) return 0; continue;
    case O_EOL: if (*s) return 0; continue;
    case O_WB: g = wch(s); n = wch(s - 1);
      if (g == n || (a->c == '<' && !g) || (a->c == '>' && g)) return 0;
      continue;
    case O_GRP: return mgrp(a, s, k, 0);
    case O_REF:
      if (re_so[a->c] == 0xFFFF) return 0;
      n = re_eo[a->c] - re_so[a->c];
      if (strncmp(s, subj + re_so[a->c], n)) return 0;
      s += n; continue;
    }
    if (a->min == 1 && a->max == 1) { if (!one(a, s)) return 0; s++; continue; }
    if (rp && memo(a, s, k, 127)) return 0;
    q = 0;                              /* 1: only the places of one character are tried */
    if (a->op == O_ANY && a->max == 255) {
      n = strlen(s);
      if (a->nf) { if (s >= a->nf) return 0; if (s + n >= a->nf) n = a->nf - s - 1; }
      if (a->next->op == O_CHR && !ic && a->next->min && (q = 1, (n = rfind(s, n, a->next->c)) == 0xFFFF)) goto fail;
      p = s + n;
    }
    else for (p = s, n = 0; (a->max == 255 || n < a->max) && one(a, p); p++) n++;
    for (;; p--, n--) {
      if (n < a->min) goto fail;
      if (a->next->op != O_CHR || *p == (char)a->next->c || ic || a->next->min == 0)
        if ((r = mseq(a->next, p, k)) != 0) return r;
      if (!n) goto fail;
      if (q) { if ((n = rfind(s, n - 1, a->next->c)) == 0xFFFF) goto fail; p = s + ++n; }
    }
  fail:
    if (rp) memo(a, s, k, 255);
    if (!k && (ng & 6) == 2 && a->op == O_ANY && a->max == 255) a->nf = s + a->min;
    return 0;
  }
}
/* fs, fn: a line without these characters is not looked at any more */
static void fone(u8 c) { u8 i; for (i = 0; i < fn; i++) if (fs[i] == c) return; fs[fn++] = c; }
static u8 fadd(Alt *l) {                /* 0: anything can be the first */
  At *a;
  for (; l; l = l->next) {
    a = l->first;
    if (!a->min || fn > 8) return 0;
    if (a->op == O_GRP) { if (!fadd(a->alt)) return 0; }
    else if (a->op != O_CHR) return 0;
    else if (ic) { fone(up(a->c)); fone(lo(a->c)); }
    else fone(a->c);
  }
  return 1;
}
#ifdef HOST
static cc *schar(cc *s, u8 c) { while (*s && (u8)*s != c) s++; return s; }
#else
static cc *schar(cc *s, u8 c) __naked { /* the next c, or the end */
  (void)s; (void)c;
  __asm
	pop	de
	dec	sp
	pop	bc			; (b: c)
	push	de
1$:	ld	a, (hl)
	or	a
	jr	z, 2$
	cp	b
	jr	z, 2$
	inc	hl
	jr	1$
2$:	ex	de, hl
	ret
  __endasm;
}
#endif
static Alt *cprog; static char *cpat; static u8 cfl;
/* re_so[0], re_eo[0] = the match; the last pattern is kept compiled */
static u8 srch(cc *pat, cc *s, u16 from, u8 fl) {
  cc *p, *r; u8 i; Alt *a;
  if (!cprog || !cpat || cfl != (fl & 3) || !eq(cpat, pat)) {
    if (cprog) { afree(cprog); cprog = 0; }
    xf(cpat); cpat = 0;
    cpat = sdup(pat); cfl = fl & 3;
    rp = cpat; ere = fl & 1; ng = 0; steps = 0;
    cprog = ralt(0); re_on = 1;
    if (*rp) rerr();
    ng = (ng != 0) | (u8)steps;
    ic = (fl >> 1) & 1; fn = 0; if (!fadd(cprog)) fn = 0;
    for (a = cprog; a && a->first->op == O_BOL; a = a->next) ;
    if (!a) fn = 255;
  }
  rp = 0; steps = 0;
  ere = fl & 1; ic = (fl >> 1) & 1; nbol = fl >> 2 & 1; subj = s;
  if (fn == 255 && (from || nbol)) return 0;
  memset(re_so, 255, sizeof re_so); memset(re_eo, 255, sizeof re_eo);
  if (ng & 2) { At *t; for (a = cprog; a; a = a->next) for (t = a->first; t; t = t->next) t->nf = 0; }
  for (p = s + from; ; p++) {
    if (fn == 1) { p = schar(p, fs[0]); if (!*p) return 0; }
    else if (fn && fn != 255) { for (; *p; p++) { for (i = 0; i < fn && fs[i] != (u8)*p; i++) ; if (i < fn) break; } if (!*p) return 0; }
    if (ng & 1 && p != s + from) { memset(re_so, 255, sizeof re_so); memset(re_eo, 255, sizeof re_eo); }
    for (a = cprog; a; a = a->next) {
      r = mseq(a->first, p, 0);
      if (r) { re_so[0] = p - s; re_eo[0] = r - s; return 1; }
    }
    if (!*p || fn == 255) return 0;
  }
}
u8 BANKED(re_search)(cc *pat, cc *s, u16 from, u8 fl) { fl = srch(pat, s, from, fl); if (rp) { xf((void *)rp); rp = 0; } return fl; }
void BANKED(re_done)(u8 lost) {         /* free the program (lost: the heap was swept) */
  if (!lost) { afree(cprog); xf(cpat); }
  cprog = 0; cpat = 0; re_on = 0;
}

/* ---- test, [ and [[ ----------------------------------------------- */
static char **tv; static i16 tn, ti; static u8 dbl;     /* dbl: [[ ]], the words are raw */
static u8 tor(void);
static char *opnd(u8 fl) {
  char *s;
  if (ti >= tn) { errs("test", 0, "argument expected"); if (dbl) sh_abort(2); status = 2; return sdup(""); }
  s = tv[ti++];
  return dbl ? expand1(s, fl) : sdup(s);
}
static u8 is(cc *s) { return ti < tn && eq(tv[ti], s); }
static cc *const bops[] = { "=", "==", "!=", "=~", "<", ">", "-eq", "-ne", "-lt", "-le", "-gt", "-ge", "-nt", "-ot", "-ef", 0 };
static u8 bop(i16 i) { u8 k, c; if (i >= tn) return 0; c = tv[i][0]; if (c == '=' || c == '!' || c == '-' || c == '<' || c == '>') for (k = 0; bops[k]; k++) if (*bops[k] == c && eq(bops[k], tv[i])) return k + 1; return 0; }
static i32 tnum(char *s) {
  cc *p = s;
  if (dbl) return arith(s);
  while (isws((u8)*p)) p++;
  if (!isnum(p)) { errs("test", s, "integer expression expected"); status = 2; return 0; }
  return atol_(p);
}
static u8 unary(char op, char *s) {
  Ent *e; u8 r;
  if (op == 'z') return !*s;
  if (op == 'n') return *s != 0;
  if (op == 'v') return t_isset(s);
  if (op == 't') return tty((u8)atol_(s));
  if (op == 'o') return 0;
  e = xm(sizeof(Ent));
  r = !fs_stat(s, e);
  if (r) switch (op) {
    case 'f': r = !(e->attr & A_DIR); break;
    case 'd': r = (e->attr & A_DIR) != 0; break;
    case 's': r = e->size != 0 || (e->attr & A_DIR); break;
    case 'w': r = !(e->attr & A_RO); break;
    case 'h': case 'L': r = 0; break;
  }
  xf(e);
  return r;
}
static u8 binary(u8 k, char *a, char *b) {
  i32 x, y;
  switch (k) {
  case 1: case 2: return dbl ? match(b, a) : eq(a, b);
  case 3: return !(dbl ? match(b, a) : eq(a, b));
  case 4:
    x = re_search(b, a, 0, 1); var_unset("BASH_REMATCH");
    if ((u8)x) {
      for (k = 0; k < 10; k++) if (re_so[k] != 0xFFFF) {
        char c = a[re_eo[k]]; char *t; a[re_eo[k]] = 0; t = sdup(a + re_so[k]); a[re_eo[k]] = c;
        var_seti("BASH_REMATCH", k, t); xf(t);
      }
      return 1;
    }
    return 0;
  case 5: return strcmp(a, b) < 0;
  case 6: return strcmp(a, b) > 0;
  case 13: case 14: case 15:
    return t_newer(k, a, b);
  }
  x = tnum(a); y = tnum(b);
  switch (k) {
  case 7: return x == y; case 8: return x != y; case 9: return x < y;
  case 10: return x <= y; case 11: return x > y; case 12: return x >= y;
  }
  return 0;
}
static u8 tprim(void) {
  char *a, *b; u8 r, k; i16 left = tn - ti;
  if (is("!") && !(left > 2 && bop(ti + 1) && left == 3 && !dbl) && left > 1) { ti++; return !tprim(); }
  k = bop(ti + 1);
  if (is("(") && !(k && left == 3) && left > 1) { ti++; r = tor(); if (!is(")")) { errs("test", 0, "`)' expected"); status = 2; if (dbl) sh_abort(2); } ti++; return r; }
  if (k && left >= 3) {
    a = opnd(0); ti++; b = opnd(k <= 3 && dbl ? X_PAT : k == 4 ? X_PAT | X_RE : 0);
    r = binary(k, a, b); xf(a); xf(b);
    return r;
  }
  if (left > 1 && tv[ti][0] == '-' && tv[ti][1] && !tv[ti][2] && strchr("zndfesrwxvthLo", tv[ti][1]) && !((is("-o")) && !dbl)) {
    k = tv[ti][1]; ti++; a = opnd(0); r = unary(k, a); xf(a); return r;
  }
  a = opnd(0); r = *a != 0; xf(a);
  return r;
}
static u8 tand(void) {
  u8 r = tprim(), q;
  while (is(dbl ? "&&" : "-a")) { ti++; q = r; r = 0; if (q || !dbl) { r = tprim(); r = q && r; } else { u8 d = 0; for (; ti < tn; ti++) { if (is("(")) d++; else if (is(")")) { if (!d) break; d--; } else if (!d && (is("&&") || is("||"))) break; } } }
  return r;
}
static u8 tor(void) {
  u8 r = tand(), q;
  while (is(dbl ? "||" : "-o")) { ti++; q = r; if (!q || !dbl) { r = tand(); r = q || r; } else { u8 d = 0; for (; ti < tn; ti++) { if (is("(")) d++; else if (is(")")) { if (!d) break; d--; } else if (!d && is("||")) break; } } }
  return r;
}
static i16 run(char **v, i16 n, u8 d) {
  char **ov = tv; i16 on = tn, oi = ti, r; u8 od = dbl;
  tv = v; tn = n; ti = 0; dbl = d; status = 0;
  if (!n) r = 1;
  else if (n == 3 && !d && (r = bop(1)) != 0) { r = !binary((u8)r, tv[0], tv[2]); if (status == 2) r = 2; }     /* the most common one, without copies */
  else {
    r = !tor();
    if (status != 2 && ti < tn) { errs(d ? "[[" : "test", 0, "too many arguments"); status = 2; }
    if (status == 2) r = 2;
  }
  tv = ov; tn = on; ti = oi; dbl = od;
  return r;
}
i16 BANKED(dbracket)(Word *w) {
  Vec v; i16 r;
  vec_init(&v);
  for (; w; w = w->next) vec_add(&v, w->s);
  r = run(v.v, v.n, 1);
  xf(v.v);
  return r;
}
i16 BANKED(c_test)(i16 n, char **v) {
  if (eq(v[0], "[")) { if (!eq(v[n - 1], "]")) { errs("[", 0, "missing `]'"); return 2; } n--; }
  return run(v + 1, n - 1, 0);
}
