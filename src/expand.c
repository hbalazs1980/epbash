/* word expansion: ~ $ ` $( ) $(( )) quotes, fields, braces, file names */
#include "sh.h"
static Vec *xo;                         /* the fields go here */
static Sb cur;                          /* the field being built, \ = literal next */
static u8 have;                         /* the field exists (even if empty) */
static u8 xfl;
static u8 wild;                         /* bit 0: an active * ? or [ ] in cur, bit 1: a [ */
static cc *ifs;

static void endfield(void) {
  char *s;
  if (!have && !cur.n) return;
  s = sb_done(&cur);
  if (wild & 1 && (xfl & X_GLOB) && !opt_f) glob(s, xo);
  else { if (!(xfl & X_PAT)) unesc(s); vec_add(xo, s); }
  have = wild = 0;
}
static void lit(char c) {               /* a quoted character */
  if (c == '\\' || c == '*' || c == '?' || c == '[' || c == ']' || (xfl & X_RE && strchr(".^$+(){}|", c))) sb_c(&cur, '\\');
  sb_c(&cur, c); have = 1;
}
static void act(char c) {               /* an unquoted one */
  if (c == '\\' && !(xfl & X_RE)) { lit(c); return; }
  if (c == '*' || c == '?' || (c == ']' && wild)) wild |= 1; else if (c == '[') wild |= 2;
  sb_c(&cur, c); have = 1;
}
static void value(cc *s, u8 q) {        /* the value of an expansion */
  char c; u16 n; u8 m = q ? C_VAL : !(xfl & X_SPLIT) ? C_SP | C_RB : C_SP | C_RB | C_WS;
  if (!(xfl & X_RE) && (q || !(xfl & X_SPLIT) || !strcmp(ifs, " \t\n"))) {       /* (the usual case in pieces) */
    if (*s && !s[n = span(s, m)]) { sb_sn(&cur, s, n); have = 1; return; }
  }
  while ((c = *s++) != 0) {
    if (q) lit(c);
    else if ((xfl & X_SPLIT) && strchr(ifs, c)) {
      if (isws((u8)c)) { endfield(); }
      else {
        have = 1; endfield();
        while (isws((u8)*s) && strchr(ifs, *s)) s++;
      }
    } else act(c);
  }
}

/* ---- file names --------------------------------------------------- */
static u8 haswild(cc *p, cc *e) {
  for (; p < e; p++) { if (*p == '\\') p++; else if (*p == '*' || *p == '?') return 1; else if (*p == '[') { cc *q; for (q = p; q < e; q++) if (*q == ']') return 1; } }
  return 0;
}
static void globr(char *base, char *pat, Vec *out) {
  char *e = pat, *n, *q, sv; Dir *d; Ent *en; Vec v; u16 i; u8 last;
  /* the parts without wildcards */
  for (;;) {
    for (e = pat; *e && *e != '/'; e++) if (*e == '\\' && e[1]) e++;
    last = !*e;
    if (haswild(pat, e)) break;
    sv = *e; if (!last) e++;
    sv = *e; *e = 0;
    n = xm(strlen(base) + strlen(pat) + 1);
    strcpy(n, base); q = sdup(pat); strcat(n, unesc(q)); xf(q);
    *e = sv; xf(base); base = n;
    if (last || !*e) {
      en = xm(sizeof(Ent));
      if (!fs_stat(base, en)) vec_add(out, base); else xf(base);
      xf(en);
      return;
    }
    pat = e;
  }
  sv = *e; *e = 0;
  vec_init(&v);
  d = xm(sizeof(Dir)); en = xm(sizeof(Ent));
  nocase = 1;
  if (!fs_opendir(d, base)) while (fs_readdir(d, en)) {
    if (en->name[0] == '.' && *pat != '.') continue;
    if (!last && !(en->attr & A_DIR)) continue;
    if (en->attr & (A_HID | A_SYS)) continue;
    if (match(pat, en->name)) {
      n = xm(strlen(base) + strlen(en->name) + 2);
      strcpy(n, base); strcat(n, en->name); if (!last) strcat(n, "/");
      vec_add(&v, n);
    }
  }
  nocase = 0;
  xf(d); xf(en); xf(base); *e = sv;
  vec_sort(&v, 0);
  for (i = 0; i < v.n; i++) if (last) vec_add(out, v.v[i]); else globr(v.v[i], e + 1, out);
  xf(v.v);
}
void glob(char *pat, Vec *out) {
  u16 n = out->n; char *q = sdup(pat);
  globr(sdup(""), q, out);
  xf(q);
  if (out->n == n) vec_add(out, unesc(pat)); else xf(pat);
}

/* ---- $ expansions ------------------------------------------------- */
static cc *scan(cc *p, u8 q);
typedef struct { Vec *o; Sb c; u8 have, fl, wild; cc *ifs; } Xs;
static void xsave(Xs *x) { x->o = xo; x->c = cur; x->have = have; x->fl = xfl; x->wild = wild; x->ifs = ifs; }
static void xrest(Xs *x) { xo = x->o; cur = x->c; have = x->have; xfl = x->fl; wild = x->wild; ifs = x->ifs; }

/* the end of a balanced part; p is behind the opening character */
static cc *skipbal(cc *p, char op, char cl) {
  u8 d = 1; cc *b = p; u8 cs = 0;
  for (; *(p += span(p, C_BAL)); p++) {
    if (*p == '\\' && p[1]) p++;
    else if (*p == '\'' && op != 1) { p++; while (*p && *p != '\'') p++; }
    else if (*p == '"') { for (p++; *p && *p != '"'; p++) { if (*p == '\\' && p[1]) p++; else if (*p == '$' && p[1] == '(') p = skipbal(p + 2, '(', ')') - 1; else if (*p == '$' && p[1] == '{') p = skipbal(p + 2, '{', '}') - 1; } }
    else if (*p == 'c' && cl == ')' && (p == b || !isid((u8)p[-1])) && !isid((u8)p[4]) && !strncmp(p, "case", 4)) cs++;
    else if (*p == 'e' && cl == ')' && cs && (p == b || !isid((u8)p[-1])) && !isid((u8)p[4]) && !strncmp(p, "esac", 4)) cs--;
    else if (*p == cl) { if (cs && d == 1) continue; if (!--d) return p + 1; }
    else if (*p == op || (op == 1 && *p == '{' && p > b && p[-1] == '$')) d++;
    if (!*p) break;
  }
  return p;
}
static char *cut(cc *a, u16 n) { char *t = xm(n + 1); memcpy(t, a, n); t[n] = 0; return t; }

static void joined(char **v, u16 n, char sep, u8 q) {
  u16 i; char t[2];
  t[0] = sep; t[1] = 0;
  for (i = 0; i < n; i++) { if (i && sep) value(t, q); value(v[i], q); }
}
/* "$@" $* a list */
static void list(char **v, u16 n, char kind, u8 q) {
  u16 i;
  if (q && (kind == '*' || !(xfl & X_SPLIT))) { joined(v, n, kind == '*' ? *ifs : ' ', 1); have = 1; return; }
  if (!(xfl & X_SPLIT)) { joined(v, n, ' ', q); return; }
  for (i = 0; i < n; i++) {
    if (i) { if (!q && *ifs && !isws((u8)*ifs)) have = 1; endfield(); }      /* (as if joined by it) */
    value(v[i], q);
    if (q) have = 1;
  }
}
/* the elements of an array (or the positional ones) as a vector of borrowed strings */
static char **elems(cc *name, u16 *n, u8 keys) {
  Var *v; Elem *e; char **r; u16 i = 0; char t[8];
  if (!*name) { *n = pos.n; r = xm((pos.n + 1) * sizeof(char *)); if (pos.n) memcpy(r, pos.v, pos.n * sizeof(char *)); return r; }
  v = var_find(name);
  if (!v) { *n = 0; return xm(2); }
  if (!(v->fl & VF_ARR)) { *n = v->val ? 1 : 0; r = xm(sizeof(char *)); r[0] = keys ? "0" : v->val; return r; }
  for (e = v->el; e; e = e->next) i++;
  r = xm((i + 1) * sizeof(char *)); *n = i; i = 0;
  for (e = v->el; e; e = e->next) { if (keys) { ltoa10(e->i, t); r[i++] = sdup(e->k ? e->k : t); } else r[i++] = e->v; }
  return r;
}

/* ${v#p} ${v%p} ${v/p/r} : returns a new string */
static char *trim(cc *v, char *pat, u8 op) {
  u16 n = strlen(v), i; char *t; u8 r;
  if (op == 1 || op == 2) {             /* # ## */
    t = sdup(v);
    for (i = op == 1 ? 0 : n; ; op == 1 ? i++ : i--) {
      t[i] = 0; r = match(pat, t); t[i] = v[i];
      if (r) { xf(t); return sdup(v + i); }
      if (i == (op == 1 ? n : 0)) break;
    }
    return t;
  }
  for (i = op == 3 ? n : 0; ; op == 3 ? i-- : i++) {
    if (match(pat, v + i)) return cut(v, i);
    if (i == (op == 3 ? 0 : n)) break;
  }
  return sdup(v);
}
static char *subst(cc *v, char *pat, cc *rep, u8 mode) { /* 0 first, 1 all, 2 at start, 3 at end */
  Sb b; u16 n = strlen(v), i = 0, j; char *t = sdup(v); u8 r = 0, done = 0;
  sb_init(&b);
  while (i <= n && *pat) {
    if (!done && !(mode == 2 && i) && (i < n || !n)) {
      for (j = n; ; j--) {
        if (mode != 3 || j == n) {
          t[j] = 0; r = match(pat, t + i); t[j] = v[j];
          if (r && (j > i || !n)) { sb_s(&b, rep); if (mode != 1) done = 1; i = j; if (!n) i = 1; break; }
        }
        if (j == i) { r = 0; break; }
      }
      if (r) { if (i >= n) break; continue; }
    }
    if (i < n) sb_c(&b, v[i]);
    i++;
  }
  if (!*pat) { if (mode == 2) sb_s(&b, rep); sb_s(&b, v); if (mode == 3) sb_s(&b, rep); }
  xf(t);
  return sb_done(&b);
}
static char *caseconv(cc *v, u8 m) {    /* 1 ^  2 ^^  3 ,  4 ,, */
  char *t = sdup(v), *p;
  for (p = t; *p; p++) { *p = m < 3 ? up(*p) : lo(*p); if (m & 1) break; }
  return t;
}

static void pst_make(void) {            /* PIPESTATUS exists only when somebody asks for it */
  u8 i = 0, n = npst; char b[8];
  var_unset("PIPESTATUS");
  do { ltoa10(n ? pst[i] : status, b); var_seti("PIPESTATUS", i, b); } while (++i < n);
}
/* the part behind ${ up to the } ; text = without the braces */
static void param(char *t, u8 q) {
  char *p = t, *name, *arg = 0, *a2, *res = 0, *sub = 0, *idx; char kind = 0; u8 len = 0, ind = 0, op = 0, col = 0, set, dbl = 0;
  cc *val; Var *v; i16 ix = 0; u16 n, i; char **el; i32 off, cnt; char c;
  if (*p == '#' && p[1] && p[1] != '}' && !(strchr("#%:-=+?/", p[1]) && (p[2] || p[1] != '?' ))) { len = 1; p++; }
  else if (*p == '!' && p[1]) { ind = 1; p++; }
  name = p;
  if (isdg((u8)*p)) while (isdg((u8)*p)) p++;
  else if (isid((u8)*p)) while (isid((u8)*p)) p++;
  else if (*p) p++;
  if (p == name) { errs("${", t, "bad substitution"); sh_abort(1); }
  if (p - name == 10 && !strncmp(name, "PIPESTATUS", 10)) pst_make();
  if (*p == '[') {
    char *e = (char *)skipbal(p + 1, '[', ']');
    c = *e; *e = 0; idx = sdup(p + 1); idx[strlen(idx) - 1] = 0; *e = c; *p = 0; p = e;
    sub = idx;
    if ((*sub == '@' || *sub == '*') && !sub[1]) kind = *sub;
    else { a2 = expand1(sub, 0); ix = arr_ix(var_find(name), a2); xf(a2); }
    c = *p;
  } else { c = *p; if ((*name == '@' || *name == '*') && p == name + 1) kind = *name; }
  name = cut(name, p - name);           /* (a [ was cut off with a 0) */
  op = c;
  if (kind && !sub) *name = 0;
  if (ind) {                            /* ${!v} ${!a[@]} */
    if (kind) { el = elems(name, &n, 1); list(el, n, kind, q); for (i = 0; i < n; i++) if (el[i][0] != '0' || el[i][1] || var_find(name)->fl & VF_ARR) xf(el[i]); xf(el); goto out; }
    if ((op == '*' || op == '@') && !p[1]) {    /* ${!pre*}: the names */
      Vec w; vec_init(&w);
      for (v = vars; v; v = v->next) if ((v->val || v->el) && !strncmp(v->name, name, strlen(name))) vec_add(&w, sdup(v->name));
      vec_sort(&w, 0); list(w.v, w.n, op, q); vec_free(&w); goto out;
    }
    val = vgets(name); xf(name); name = sdup(val);
  }
  if (kind && len) { el = elems(name, &n, 0); xf(el); ltoa10(n, t); value(t, q); goto out; }
  if (kind) { val = 0; el = elems(name, &n, 0); }
  else {
    el = 0;
    v = sub ? var_find(name) : 0;
    val = sub ? (v ? arr_get(v, ix) : 0) : var_get(name);
  }
  if (len) { a2 = xm(12); ltoa10(strlen(val ? val : ""), a2); value(a2, q); xf(a2); goto out; }
  if (op) p++;
  if (op == ':' && *p && strchr("-=+?", *p)) { col = 1; op = *p++; }
  if (op && op == *p && strchr("#%/^,", op)) { dbl = 1; p++; }
  if (op == '@' && *p && strchr("UuL", *p)) { op = *p == 'L' ? ',' : '^'; dbl = *p != 'u'; *p = 0; }    /* ${v@U} */
  if (op == '-' || op == '=' || op == '+' || op == '?') {
    set = kind ? n > 0 : (val != 0 && !(col && !*val));
    if (kind && n == 1 && col && !*el[0]) set = 0;
    if (op == '+') { if (set) { arg = p; } else { goto out2; } }
    else if (set) { op = 0; }
    else if (op == '-') arg = p;
    else if (op == '=') { a2 = expand1(p, 0); if (sub) var_seti(name, ix, a2); else var_set(name, a2); value(a2, q); if (q) have = 1; xf(a2); goto out2; }
    else { a2 = expand1(*p ? p : "parameter null or not set", 0); errs(name, 0, a2); if (!interactive) flow = FL_EXIT; sh_abort(127); }
    if (arg) { scan(arg, q ? 1 : 2); if (q) have = 1; goto out2; }
  } else if (op == '#' || op == '%') {
    arg = expand1(p, X_PAT);
    i = (op == '#' ? 1 : 3) + dbl;
    if (kind) for (; ix < (i16)n; ix++) el[ix] = trim(el[ix], arg, (u8)i);
    else if (val) res = trim(val, arg, (u8)i);
  } else if (op == '/') {
    u8 m = dbl; char *e;
    if (!dbl) { if (*p == '#') { m = 2; p++; } else if (*p == '%') { m = 3; p++; } }
    for (e = p; *e && *e != '/'; e++) {
      if (*e == '\\' && e[1]) e++;
      else if (*e == '\'') { for (e++; *e && *e != '\''; e++) ; }
      else if (*e == '"') { for (e++; *e && *e != '"'; e++) if (*e == '\\' && e[1]) e++; }
      else if (*e == '$' && e[1] == '{') e = (char *)skipbal(e + 2, '{', '}') - 1;
      else if (*e == '$' && e[1] == '(') e = (char *)skipbal(e + 2, '(', ')') - 1;
      else if (*e == '[' && strchr(e + 2, ']')) e = strchr(e + 2, ']');
    }
    c = *e; *e = 0;
    arg = expand1(p, X_PAT); a2 = expand1(c ? e + 1 : "", 0);
    if (kind) for (ix = 0; ix < (i16)n; ix++) el[ix] = subst(el[ix], arg, a2, m);
    else if (val) res = subst(val, arg, a2, m);
    xf(a2);
  } else if (op == '^' || op == ',') {
    i = (op == '^' ? 1 : 3) + dbl;
    if (kind) for (ix = 0; ix < (i16)n; ix++) el[ix] = caseconv(el[ix], (u8)i);
    else if (val) res = caseconv(val, (u8)i);
  } else if (op == ':') {               /* ${v:off:len} */
    char *e; u8 d = 0, far_;
    for (e = p; *e && (*e != ':' || d); e++) { if (*e == '(') d++; else if (*e == ')') d--; else if (*e == '?') d++; else if (*e == ':') d--; }
    c = *e; *e = 0;
    a2 = expand1(p, 0); off = arith(a2); xf(a2);
    if (kind) cnt = n; else cnt = val ? strlen(val) : 0;
    if (kind && !sub) {                 /* ${@:1:2} counts from 1 */
      if (off > 0) off--; else if (off == 0) {
        char **e2 = xm((n + 2) * sizeof(char *)); e2[0] = pos.name; memcpy(e2 + 1, el, n * sizeof(char *)); xf(el); el = e2; n++; cnt++;
      }
    }
    if (off < 0) { off += cnt; if (off < 0) off = cnt; }
    else if (sub && kind) {             /* an array: by index */
      Elem *z; i16 q0 = (i16)off; off = 0; v = var_find(name);
      for (z = v ? v->el : 0; z && z->i < q0; z = z->next) off++;
    }
    far_ = off > cnt; if (far_) off = cnt;
    cnt -= off;
    if (c) {
      i32 l; a2 = expand1(e + 1, 0); l = arith(a2); xf(a2);
      if (l < 0) { l += cnt; if (far_) l = 0; }
      if (l < 0) { errs(e + 1, 0, "substring expression < 0"); sh_abort(1); }
      if (l < cnt) cnt = l;
    }
    if (kind) { list(el + (u16)off, (u16)cnt, kind, q); goto out2; }
    if (val) res = cut(val + (u16)off, (u16)cnt);
  } else if (op) { errs("${", t, "bad substitution"); sh_abort(1); }
  if (kind) {
    list(el, n, kind, q);
    if (op == '#' || op == '%' || op == '/' || op == '^' || op == ',') for (i = 0; i < n; i++) xf(el[i]);
  } else if (res) { value(res, q); }
  else if (val) value(val, q);
  else if (opt_u && !op) { errs(name, 0, "unbound variable"); if (!interactive) flow = FL_EXIT; sh_abort(1); }
out2:
  if (arg && (op == '#' || op == '%' || op == '/')) xf(arg);
  xf(res); xf(el);
out:
  xf(name); xf(sub);
}
/* p is behind the $ ; returns the next one */
static cc *dollar(cc *p, u8 q) {
  cc *e; char *t, *r; Xs x; char b[12];
  if (*p == '(') {
    e = skipbal(p + 1, '(', ')');
    xsave(&x);
    if (p[1] == '(' && e[-2] == ')' && skipbal(p + 2, '(', ')') == e - 1) {
      r = cut(p + 2, e - p - 4);
      t = expand1(r, X_HERE); xf(r);
      sb_init(&cur); ltoa10(arith(t), b); xf(t);
      xrest(&x);
      value(b, q);
    } else {
      t = cut(p + 1, e - p - 2);
      sb_init(&cur);
      r = cmdsub(t); xf(t);
      xrest(&x);
      value(r, q); xf(r);
    }
    return e;
  }
  if (*p == '{') {
    e = skipbal(p + 1, q ? 1 : '{', '}');
    t = xm(e - p + 12); memcpy(t, p + 1, e - p - 2); t[e - p - 2] = 0;
    param(t, q); xf(t);
    return e;
  }
  e = p;
  if (isdg((u8)*e)) e++;
  else if (isid((u8)*e)) while (isid((u8)*e)) e++;
  else if (*e && strchr("@*#?$!-", *e)) e++;
  else { if (xfl & X_RE && !q) act('$'); else lit('$'); return p; }
  t = xm(e - p + 12); memcpy(t, p, e - p); t[e - p] = 0;
  if (*p != '@' && *p != '*' && !(e - p == 10 && eq(t, "PIPESTATUS")) && (r = (char *)var_get(t)) != 0) value(r, q);
  else param(t, q);
  xf(t);
  return e;
}
/* `command`: p is behind the ` (apart from scan, which needs little of the stack so) */
static cc *btick(cc *p, u8 q) {
  char *t, *r; Xs x; Sb b;
  sb_init(&b);
  for (; *p && *p != '`'; p++) { if (*p == '\\' && p[1] && strchr("\\`$\"", p[1])) p++; sb_c(&b, *p); }
  if (*p) p++;
  t = sb_done(&b); xsave(&x); sb_init(&cur); r = cmdsub(t); xrest(&x);
  xf(t); value(r, q); xf(r);
  return p;
}
/* mode: 0 a whole word, 1 inside "..." or a here-document, 2 the word of ${v:-word} */
static cc *scan(cc *p, u8 q) {
  char c; char *t, *r; cc *e; u16 n; u8 m = q == 1 ? (xfl & X_RE ? 0 : C_SP | C_VAL) : q == 2 && xfl & X_SPLIT && strcmp(ifs, " \t\n") ? 0 : C_SP | C_RB | C_WS;
  while ((c = *p) != 0) {
    if (m && (n = span(p, m)) != 0) { sb_sn(&cur, p, n); have = 1; p += n; continue; }
    p++;
    if (c == '$' && *p == '\'' && q != 1) {
      for (e = ++p; *e && *e != '\''; e++) if (*e == '\\' && e[1]) e++;
      r = cut(p, e - p); t = esc_text(r, 1); xf(r);
      have = 1; value(t, 1); xf(t);
      p = *e ? e + 1 : e;
    }
    else if (c == '$') p = dollar(p, q == 1);
    else if (c == '`') p = btick(p, q == 1);
    else if (c == '\\') {
      if (!*p) { lit('\\'); break; }
      if (*p == '\n') { p++; continue; }
      if (q == 1 && !strchr(xfl & X_HERE ? "\\$`" : "\\$`\"", *p) && !(*p == '}' && !(xfl & X_HERE))) lit('\\');
      lit(*p++);
    }
    else if (q == 1) {
      if (c == '"' && !(xfl & X_HERE)) {   /* "${v:-"x"}" */
        continue;
      }
      lit(c);
    }
    else if (c == '\'') { have = 1; while (*p && *p != '\'') lit(*p++); if (*p) p++; }
    else if (c == '"') {
      if (!(xfl & X_RE) && p[n = span(p, C_SP | C_VAL)] == '"') { sb_sn(&cur, p, n); have = 1; p += n + 1; continue; }
      e = p;
      for (; *e && *e != '"'; e++) {
        if (*e == '\\' && e[1]) e++;
        else if (*e == '$' && e[1] == '(') e = skipbal(e + 2, '(', ')') - 1;
        else if (*e == '$' && e[1] == '{') e = skipbal(e + 2, 1, '}') - 1;
        else if (*e == '`') { for (e++; *e && *e != '`'; e++) if (*e == '\\' && e[1]) e++; }
      }
      if (*p != '$' || !(p[1] == '@' || (p[1] == '{' && (p[2] == '@' || (strstr(p, "[@]") && strstr(p, "[@]") < e))))) have = 1;
      t = cut(p, e - p); scan(t, 1); xf(t);
      p = *e ? e + 1 : e;
    }
    else if (q == 2 && (xfl & X_SPLIT) && strchr(ifs, c)) { if (!isws((u8)c)) have = 1; endfield(); }
    else act(c);
  }
  return p;
}

/* ---- braces ------------------------------------------------------- */
static void one(cc *w);
static cc *qskip(cc *p) {               /* over a quoted part or one character */
  if (*p == '\\' && p[1]) return p + 2;
  if (*p == '\'') { p++; while (*p && *p != '\'') p++; return *p ? p + 1 : p; }
  if (*p == '"') { for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++; return *p ? p + 1 : p; }
  if (*p == '`') { p++; while (*p && *p != '`') p++; return *p ? p + 1 : p; }
  if (*p == '$' && p[1] == '(') return skipbal(p + 2, '(', ')');
  if (*p == '$' && p[1] == '{') return skipbal(p + 2, '{', '}');
  return p + 1;
}
static void piece(cc *w, u16 pre, cc *a, u16 n, cc *post) {
  Sb b; u16 i; char *t;
  sb_init(&b);
  for (i = 0; i < pre; i++) sb_c(&b, w[i]);
  for (i = 0; i < n; i++) sb_c(&b, a[i]);
  sb_s(&b, post);
  t = sb_done(&b); one(t); xf(t);
}
static void word1(cc *p) {              /* a word without braces to work on */
  cc *e; char *nm;
  if (*p == '~' && !(xfl & (X_HERE))) {
    for (e = p + 1; *e && *e != '/' && *e != ':'; e++) ;
    if (e == p + 1) { nm = sdup(vgets("HOME")); value(nm, 1); xf(nm); p = e; }
  }
  scan(p, xfl & X_HERE ? 1 : 0);
  endfield();
}
static void one(cc *w) {
  cc *p, *b, *e, *s; u8 d, comma; char *t, *m, *m2; i32 x, y, st; char nb[12]; u8 ch, wd = 0;
  for (b = w; *b; b = qskip(b)) {
    if (*b != '{') continue;
    d = 0; comma = 0;
    for (e = b + 1; *e; e = qskip(e)) {
      if (*e == '{') d++;
      else if (*e == '}') { if (!d) break; d--; }
      else if (*e == ',' && !d) comma = 1;
    }
    if (!*e) continue;
    if (comma) {
      d = 0;
      for (s = p = b + 1; ; p = qskip(p)) {
        if (*p == '{') d++;
        else if ((*p == ',' && !d) || p == e) { piece(w, b - w, s, p - s, e + 1); s = p + 1; if (p == e) return; }
        else if (*p == '}') d--;
      }
    }
    t = cut(b + 1, e - b - 1);          /* {a..b..step} */
    m = strstr(t, "..");
    if (m && m > t && m[2]) {
      *m = 0; m += 2; m2 = strstr(m, ".."); st = 0;
      if (m2) { *m2 = 0; st = atol_(m2 + 2); if (st < 0) st = -st; }
      if (!st) st = 1;
      ch = !t[1] && !m[1] && isal((u8)*t) && isal((u8)*m);
      if (ch || (isnum(t) && isnum(m))) {
        if (ch) { x = *t; y = *m; } else {
          x = atol_(t); y = atol_(m);
          if ((*t == '0' && t[1]) || (*m == '0' && m[1])) { wd = strlen(t); if (strlen(m) > wd) wd = strlen(m); }
        }
        xf(t);
        comma = x <= y;
        for (;;) {
          chkint();
          if (ch) { nb[0] = (char)x; nb[1] = 0; } else ltoa10(x, nb);
          while (strlen(nb) < wd && wd < 12) { memmove(nb + 1, nb, strlen(nb) + 1); nb[0] = '0'; }
          piece(w, b - w, nb, strlen(nb), e + 1);
          if (comma) { x += st; if (x > y) return; } else { x -= st; if (x < y) return; }
        }
      }
    }
    xf(t);
  }
  word1(w);
}
/* the words that loops are full of, without the long way: $name, "$name", $((sum)). 0: it is something else (or an empty value) */
static char *quick(cc *raw, u8 fl) {
  cc *s = raw, *v; char nm[18], *t; u8 q = 0, i, d; Var *f;
  if (*s == '"') { q = 1; s++; }
  if (*s++ != '$') return 0;
  if (*s == '(' && s[1] == '(' && !q) {
    for (s += 2, v = s, d = 0; (i = (u8)*s) != 0; s++) {
      if (i == '(') d++; else if (i == ')') { if (!d) break; d--; } else if (strchr("$`\"'\\{", i)) return 0;
    }
    if (*s != ')' || s[1] != ')' || s[2] || s == v) return 0;
    i = 0; t = xm(s - v + 1); memcpy(t, v, s - v); t[s - v] = 0; ltoa10(arith(t), nm); xf(t); v = nm;
  } else {
    if (!isal((u8)*s)) return 0;
    for (i = 0; isid((u8)*s); s++) { nm[i] = *s; if (++i == 17) return 0; }
    if (q && *s++ != '"') return 0;
    if (*s) return 0; nm[i] = 0; if (eq(nm, "PIPESTATUS") || !(v = (char *)var_get(nm))) return 0;
    if (q) return sdup(v);
    if (!*v || v[span(v, fl & X_SPLIT ? C_SP | C_RB | C_WS : C_SP | C_RB)]) return 0;
  }
  if (fl & X_SPLIT && (f = var_find("IFS")) != 0 && (!f->val || strcmp(f->val, " \t\n"))) return 0;
  return sdup(v);
}
void BANKED(expand)(cc *raw, u8 fl, Vec *out) {
  Xs x; Var *v; u16 i = span(raw, C_SP | C_BR);
  if (!raw[i]) { if (i || !(fl & X_SPLIT)) vec_add(out, sdup(raw)); return; }     /* nothing to do in it */
  if (!(fl & (X_PAT | X_HERE | X_RE))) { char *t = quick(raw, fl); if (t) { vec_add(out, t); return; } }
  xsave(&x);
  xo = out; sb_init(&cur); have = wild = 0; xfl = fl;
  v = var_find("IFS"); ifs = v ? (v->val ? v->val : "") : " \t\n";
  if (fl & X_BRACE) { if (strchr(raw, '{')) one(raw); else word1(raw); }
  else {
    u16 n = out->n;
    if (*raw == '~' && !(fl & X_HERE) && (!raw[1] || raw[1] == '/')) { value(vgets("HOME"), 1); raw++; }
    scan(raw, fl & X_HERE ? 1 : 0);
    endfield();
    if (out->n == n && !(fl & X_SPLIT)) vec_add(out, sdup(""));
  }
  xrest(&x);
}
char *BANKED(expand1)(cc *raw, u8 fl) {
  Vec v; char *r; u8 f = fl & ~(X_SPLIT | X_GLOB | X_BRACE);
  if (!raw[span(raw, C_SP | C_BR)]) return sdup(raw);
  if (!(f & (X_PAT | X_HERE | X_RE)) && (r = quick(raw, f)) != 0) return r;
  vec_init(&v);
  expand(raw, f, &v);
  r = v.v[0]; xf(v.v);
  return r;
}
