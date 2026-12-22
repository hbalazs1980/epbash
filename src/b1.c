/* the built-in commands of the shell itself */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
static i16 usage(char **v, cc *u) { errs("usage", v[0], u); return 2; }
B(c_true) { (void)n; (void)v; return 0; }
B(c_false) { (void)n; (void)v; return 1; }
B(c_echo) {
  i16 i = 1; u8 e = 0, nn = 0; char *p, *t;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    for (p = v[i] + 1; *p == 'n' || *p == 'e' || *p == 'E'; p++) ;
    if (*p) break;
    for (p = v[i] + 1; *p; p++) { if (*p == 'n') nn = 1; else e = *p == 'e'; }
  }
  esc_stop = 0;
  for (; i < n; i++) {
    if (e) { t = esc_text(v[i], 0); outs(t); xf(t); if (esc_stop) return 0; } else outs(v[i]);
    if (i + 1 < n) outc(' ');
  }
  if (!nn) nl();
  return 0;
}
B(c_cd) {
  cc *d = n > 1 ? v[1] : vgets("HOME"); char *t = xm(80); u8 pr = 0;
  if (eq(d, "-")) { d = vgets("OLDPWD"); pr = 1; if (!*d) { xf(t); errs("cd", 0, "OLDPWD not set"); return 1; } }
  fs_getcwd(t);
  if (*d && fs_chdir(d)) { xf(t); errfs("cd", d); return 1; }
  var_set("OLDPWD", t); fs_getcwd(t); var_set("PWD", t);
  if (pr) outln(t);
  xf(t);
  return 0;
}
B(c_pwd) { char *t = xm(80); (void)n; (void)v; fs_getcwd(t); outln(t); xf(t); return 0; }
B(c_exit) { status = n > 1 ? (u8)atol_(v[1]) : status; flow = FL_EXIT; return status; }
B(c_return) { status = n > 1 ? (u8)atol_(v[1]) : status; flow = FL_RET; return status; }
B(c_break) { flow = v[0][0] == 'b' ? FL_BRK : FL_CONT; flown = n > 1 ? (i16)atol_(v[1]) : 1; return 0; }
B(c_shift) {
  u16 k = n > 1 ? (u16)atol_(v[1]) : 1, i;
  if (k > pos.n) return 1;
  for (i = 0; i < k; i++) if (pos.own) xf(pos.v[i]);
  for (i = k; i <= pos.n; i++) pos.v[i - k] = pos.v[i];
  pos.n -= k;
  return 0;
}
static void quoted(cc *s) { outc('\''); for (; *s; s++) if (*s == '\'') outs("'\\''"); else outc(*s); outc('\''); }
static void dquoted(cc *s) { outc('"'); for (; *s; s++) { if (strchr("\"$`\\", *s)) outc('\\'); outc(*s); } outc('"'); }
static void showvar(Var *x, u8 d) {
  Elem *e; u8 f = 1;
  if (d) {
    outs("declare -");
    if (x->fl & VF_ARR) outc('a'); if (x->fl & VF_INT) outc('i'); if (x->fl & VF_RO) outc('r'); if (x->fl & VF_X) outc('x');
    if (!(x->fl & 15)) outc('-');
    outc(' ');
  }
  outs(x->name);
  if (x->fl & VF_ARR) {
    outs("=(");
    for (e = x->el; e; e = e->next) { if (!f) outc(' '); f = 0; outc('['); outn(e->i); outs("]="); dquoted(e->v); }
    outc(')');
  } else if (x->val) { outc('='); if (d) dquoted(x->val); else quoted(x->val); }
  nl();
}
static void showall(u8 mask, u8 d) {
  Vec l; Var *x; u16 i;
  vec_init(&l);
  for (x = vars; x; x = x->next) if (!mask || (x->fl & mask)) vec_add(&l, x->name);
  vec_sort(&l, 0);
  for (i = 0; i < l.n; i++) showvar(var_find(l.v[i]), d);
  xf(l.v);
}
B(c_set) {
  i16 i = 1, k; char *p; u8 on;
  if (n == 1) { showall(0, 0); return 0; }
  for (; i < n && (v[i][0] == '-' || v[i][0] == '+') && v[i][1]; i++) {
    if (eq(v[i], "--")) { i++; goto args; }
    on = v[i][0] == '-';
    if (eq(v[i], "--")) { i++; break; }
    for (p = v[i] + 1; *p; p++) switch (*p) {
      case 'e': opt_e = on; break; case 'x': opt_x = on; break;
      case 'u': opt_u = on; break; case 'f': opt_f = on; break;
      case 'o': if (i + 1 < n) { i++; if (eq(v[i], "errexit")) opt_e = on; else if (eq(v[i], "xtrace")) opt_x = on; else if (eq(v[i], "nounset")) opt_u = on; else if (eq(v[i], "noglob")) opt_f = on; } p = "o"; break;
      default: errs("set", v[i], "invalid option"); return 2;
    }
  }
  if (i >= n) return 0;
args:
  { char **nv = xkeep(xm((n - i + 1) * sizeof(char *)));
    for (k = i; k < n; k++) nv[k - i] = kdup(v[k]);
    nv[n - i] = 0;
    if (pos.own) pos_free(); else xf(pos.v);
    pos.v = nv; pos.n = n - i; pos.own = 1; }
  return 0;
}
B(c_declare) {                          /* declare typeset local export readonly */
  i16 i = 1; char *p, *t; u8 on = 0, off = 0, c = v[0][0], g = c == 'e' || c == 'r', prt = 0, *m; Var *x; i16 a; i16 st = 0; Func *f;
  if (c == 'e') on = VF_X; if (c == 'r') on = VF_RO;
  if (c == 'l' && !scope_lvl) { errs("local", 0, "can only be used in a function"); return 1; }
  for (; i < n && (v[i][0] == '-' || v[i][0] == '+') && v[i][1]; i++) {
    m = v[i][0] == '-' ? &on : &off;
    if (eq(v[i], "--")) { i++; break; }
    for (p = v[i] + 1; *p; p++) switch (*p) {
      case 'x': *m |= VF_X; break; case 'r': *m |= VF_RO; break; case 'i': *m |= VF_INT; break;
      case 'a': *m |= VF_ARR; break; case 'g': g = 1; break; case 'p': prt = 1; break;
      case 'n': if (c == 'e') { off = VF_X; on = 0; } break;
      case 'F': case 'f': for (f = funcs; f; f = f->next) { outs("declare -f "); outln(f->name); } return 0;
      default: errs(v[0], v[i], "invalid option"); return 2;
    }
  }
  if (i >= n) { showall(on, 1); return 0; }
  for (; i < n; i++) {
    a = is_assign(v[i]);
    t = sdup(v[i]); if (a) t[a] = 0;
    if (!isid((u8)*t) || isdg((u8)*t)) { errs(v[0], v[i], "not a valid identifier"); st = 1; xf(t); continue; }
    if (prt) { x = var_find(t); if (x) showvar(x, 1); else { errs(v[0], t, "not found"); st = 1; } xf(t); continue; }
    if (!g && scope_lvl) var_local(t);
    x = var_make(t);
    if (on & VF_ARR && !(x->fl & VF_ARR)) { if (x->val) var_seti(t, 0, x->val); else x->fl |= VF_ARR; }
    x->fl |= on & (VF_X | VF_INT);
    x->fl &= ~off;
    if (a) assign_text(v[i]);
    x = var_make(t); x->fl |= on & VF_RO;
    xf(t);
  }
  return st;
}
B(c_unset) {
  i16 i = 1; Func *f; char *b; u8 fn = 0; Var *x; Elem **q, *e;
  if (n > 1 && v[1][0] == '-') { fn = v[1][1] == 'f'; i++; }
  for (; i < n; i++) {
    b = strchr(v[i], '[');
    if (b) {
      i16 ix; char *t = sdup(b + 1); *b = 0; t[strlen(t) - 1] = 0; ix = (i16)arith(t); xf(t);
      if (var_find(v[i])) { x = var_make(v[i]); for (q = &x->el; (e = *q) != 0; q = &e->next) if (e->i == ix) { *q = e->next; xf(e->v); xf(e); break; } }
      continue;
    }
    x = var_find(v[i]);
    if (!fn && x) { if (x->fl & VF_RO) { errs("unset", v[i], "cannot unset: readonly variable"); return 1; } var_unset(v[i]); }
    else if ((f = func_find(funcs, v[i])) != 0) drop_func(f);
  }
  return 0;
}
B(c_eval) {
  Sb b; i16 i; char *t;
  sb_init(&b);
  for (i = 1; i < n; i++) { if (i > 1) sb_c(&b, ' '); sb_s(&b, v[i]); }
  t = sb_done(&b); status = 0; run_string(t); xf(t);
  return status;
}
B(c_source) {
  char *p;
  if (n < 2) return usage(v, "file [arguments]");
  p = find_cmd(v[1]);
  if (!p) p = sdup(v[1]);
  run_file(p, v + 2, n - 2, 0); xf(p);
  return status;
}
B(c_bash) {                             /* bash script args / bash -c 'commands' args */
  if (n < 2) return usage(v, "script [arguments] | -c commands");
  if (eq(v[1], "-c") && n > 2) { Args o; i16 r;
    o = pos; pos.v = v + (n > 3 ? 4 : 3); pos.n = n > 4 ? n - 4 : 0; pos.own = 0; scope_push(1);
    { char *t = sdup(v[2]); run_string(t); xf(t); } r = status; flow = 0; scope_pop(); pos = o; return r; }
  return run_file(v[1], v + 2, n - 2, 1);
}
#ifdef HOST
#define NR(x)
#else
extern u8 noret;
#define NR(x) noret = x;
#endif
B(c_exec) { if (n > 1) { NR(1) run_argv(v + 1, n - 1); NR(0) flow = FL_EXIT; } return n > 1 ? status : 0; }
B(c_command) {                          /* command [-v] name ...   builtin name ... */
  i16 i = 1; const Bi *b; char *p;
  if (n > 1 && v[1][0] == '-' && (v[1][1] | 32) == 'v') {
    if (n < 3) return 1;
    if (func_find(funcs, v[2]) || bi_find(v[2])) { outln(v[2]); return 0; }
    p = find_cmd(v[2]); if (!p) return 1;
    outln(p); xf(p); return 0;
  }
  if (n < 2) return 0;
  (void)i; (void)b;
  { Func *f = funcs; i16 r; funcs = 0; r = run_argv(v + 1, n - 1); if (!funcs) funcs = f; return r; }
}
B(c_type) {
  i16 i = 1, st = 0; Func *f; char *p;
  if (n > 1 && eq(v[1], "-t")) {
    for (i = 2; i < n; i++) {
      if (func_find(funcs, v[i])) outln("function"); else if (bi_find(v[i])) outln("builtin");
      else if ((p = find_cmd(v[i])) != 0) { outln("file"); xf(p); } else st = 1;
    }
    return st;
  }
  for (; i < n; i++) {
    if ((f = func_find(aliases, v[i])) != 0 && interactive) { outs(v[i]); outs(" is aliased to `"); outs((char *)f->body); outln("'"); }
    else if (func_find(funcs, v[i])) { outs(v[i]); outln(" is a function"); }
    else if (bi_find(v[i])) { outs(v[i]); outln(" is a shell builtin"); }
    else if ((p = find_cmd(v[i])) != 0) { outs(v[i]); outs(" is "); outln(p); xf(p); }
    else { errs("type", v[i], "not found"); st = 1; }
  }
  return st;
}
B(c_alias) {
  i16 i; Func *f; char *p;
  if (n == 1) for (f = aliases; f; f = f->next) { outs("alias "); outs(f->name); outc('='); quoted((char *)f->body); nl(); }
  for (i = 1; i < n; i++) {
    p = strchr(v[i], '=');
    if (p) { *p = 0; alias_set(v[i], p + 1); }
    else if ((f = func_find(aliases, v[i])) != 0) { outs("alias "); outs(f->name); outc('='); quoted((char *)f->body); nl(); }
    else { errs("alias", v[i], "not found"); return 1; }
  }
  return 0;
}
B(c_unalias) { i16 i; for (i = 1; i < n; i++) { if (eq(v[i], "-a")) while (aliases) alias_del(aliases->name); else alias_del(v[i]); } return 0; }
B(c_let) { i16 i; i32 r = 0; for (i = 1; i < n; i++) r = arith(v[i]); return r == 0; }
B(c_read) {
  i16 i = 1, c, max = -1; u8 raw = 0, sil = 0, w; char *pr = 0, *arr = 0, *s, *p, *e; Sb b; i16 k = 0; cc *ifs; char *q; char delim = '\n'; u8 esc;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++)
    for (p = v[i] + 1; *p; p++) {
      if (*p == 'r') raw = 1; else if (*p == 's') sil = 1;
      else if (strchr("panudt", *p)) {
        char o = *p; char *a = p[1] ? p + 1 : i + 1 < n ? v[++i] : "";
        if (o == 'p') pr = a; else if (o == 'a') arr = a; else if (o == 'n') max = (i16)atol_(a); else if (o == 'd') delim = *a;
        break;
      } else { errs("read", v[i], "invalid option"); return 2; }
    }
  sb_init(&b);
  if (tty(0) && max < 0) {
    con_flush();
    s = readline_(pr, sil ? 2 : 0);
    if (!s) return 1;
    sb_s(&b, s); xf(s); c = '\n';
  } else {
    if (tty(0)) { if (pr) { Str *o = fd[1]; fd[1] = con; outs(pr); fd[1] = o; } con_flush(); }
    for (;;) {
      if (tty(0)) { c = con_key(); if (c == 13) c = '\n'; if (c != '\n' && !sil) { sputc(con, (char)c); con_flush(); } }
      else c = sgetc(fd[0]);
      if (c < 0 || c == (u8)delim) break;
      if (c == '\r' && delim == '\n') continue;
      if (c == '\\' && !raw) { c = tty(0) ? con_key() : sgetc(fd[0]); if (c == '\n') continue; if (c < 0) break; sb_c(&b, 1); }
      sb_c(&b, (char)c);
      if (max > 0 && !--max) break;
    }
  }
  s = sb_done(&b);
  { Var *x = var_find("IFS"); ifs = x && x->val ? x->val : " \t\n"; }
  p = s;
  if (i >= n && !arr) { for (p = q = s; *p; p++) if (*p != 1) *q++ = *p; *q = 0; var_set("REPLY", s); }
  else {
    if (arr) { Var *x = var_make(arr); var_clear(x); x->fl |= VF_ARR; }
    while (*p && isws((u8)*p) && strchr(ifs, *p)) p++;
    for (; arr ? *p != 0 : i < n; i++) {
      w = arr || i + 1 < n;             /* a single word, or the rest */
      e = p;
      if (w) { esc = 0; while (*e && (esc || !strchr(ifs, *e))) { esc = *e == 1; e++; } }
      else {
        cc *z; e = p + strlen(p);
        while (e > p && isws((u8)e[-1]) && strchr(ifs, e[-1])) e--;
        /* one trailing separator goes too */
        for (z = p; z < e && !strchr(ifs, *z); z++) ;
        if (z + 1 == e && !isws((u8)*z)) e--;
      }
      { char sv = *e; char *t, *g; cc *y; *e = 0; t = sdup(p); *e = sv;
        for (y = g = t; *y; y++) if (*y != 1) *g++ = *y;
        *g = 0;
        if (arr) var_seti(arr, k++, t); else var_set(v[i], t);
        xf(t); }
      p = e;
      if (w && *p) {
        while (*p && isws((u8)*p) && strchr(ifs, *p)) p++;
        if (*p && !isws((u8)*p) && strchr(ifs, *p)) { p++; while (*p && isws((u8)*p) && strchr(ifs, *p)) p++; }
      }
    }
  }
  xf(s);
  return c < 0;
}
B(c_mapfile) {
  i16 i = 1, k = 0; u8 t = 0; char *l; Var *x; char *nm;
  if (n > 1 && eq(v[1], "-t")) { t = 1; i++; }
  nm = i < n ? v[i] : "MAPFILE";
  x = var_make(nm); var_clear(x); x->fl |= VF_ARR;
  while ((l = sgets_(fd[0])) != 0) {
    if (!t) { Sb b; sb_init(&b); sb_s(&b, l); sb_c(&b, '\n'); xf(l); l = sb_done(&b); }
    var_seti(nm, k++, l); xf(l);
  }
  return 0;
}
B(c_printf) {
  char *t; i16 i = 1, k = 0;
  if (n > 2 && eq(v[1], "-v")) { i = 3; k = 2; }
  if (i >= n) return usage(v, "[-v var] format [arguments]");
  t = fmt_printf(v[i], v + i + 1, n - i - 1);
  if (k) var_set(v[2], t); else outs(t);
  xf(t);
  return status == 2 ? 1 : 0;
}
B(c_getopts) {
  static u8 sub; i16 oi = (i16)atol_(vgets("OPTIND")); char *a, *o; char t[2]; char **av = pos.v; i16 an = pos.n;
  if (n < 3) return usage(v, "optstring name");
  if (n > 3) { av = v + 3; an = n - 3; }
  if (oi < 1) { oi = 1; } if (oi == 1 && !*vgets("OPTIND")) sub = 0;
  t[1] = 0;
  if (oi > an || (a = av[oi - 1])[0] != '-' || !a[1]) { var_set(v[2], "?"); sub = 0; return 1; }
  if (eq(a, "--")) { a = xm(8); ltoa10(oi + 1, a); var_set("OPTIND", a); xf(a); var_set(v[2], "?"); return 1; }
  if (!sub || sub >= strlen(a)) sub = 1;
  t[0] = a[sub++];
  o = t[0] == ':' ? 0 : strchr(v[1], t[0]);
  if (!o) { if (v[1][0] != ':') errs(pos.name, "illegal option --", t); else var_set("OPTARG", t); var_set(v[2], "?"); }
  else {
    if (o[1] == ':') {
      if (a[sub]) { var_set("OPTARG", a + sub); }
      else if (oi < an) { var_set("OPTARG", av[oi++]); }
      else { if (v[1][0] == ':') { var_set("OPTARG", t); t[0] = ':'; } else { errs(pos.name, "option requires an argument --", t); t[0] = '?'; } }
      sub = strlen(a);
    }
    var_set(v[2], t);
  }
  if (!a[sub]) { sub = 0; oi++; }
  a = xm(8); ltoa10(oi, a); var_set("OPTIND", a); xf(a);
  return 0;
}
B(c_env) {
  Var *x; (void)n; (void)v;
  for (x = vars; x; x = x->next) if ((x->fl & VF_X) && x->val) { outs(x->name); outc('='); outln(x->val); }
  return 0;
}

