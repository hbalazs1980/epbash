/* $(( )): 32-bit integer expressions */
#include "sh.h"
static cc *ap, *astart; static u8 noev, adep;
static i32 expr(u8 lvl);
static void aerr(cc *m) { errs(astart, 0, m); sh_abort(1); }
static void sp(void) { while (isws((u8)*ap)) ap++; }
/* operators by level: 1 , 2 = 3 ?: 4 || 5 && 6 | 7 ^ 8 & 9 ==!= 10 <> 11 shift 12 +- 13 star/% 14 ** */
static cc *const ops[] = { "\4||", "\5&&", "\12<=", "\12>=", "\11==", "\11!=", "\13<<", "\13>>", "\16**",
  "\6|", "\7^", "\10&", "\12<", "\12>", "\14+", "\14-", "\15*", "\15/", "\15%", 0 };
static u8 opl;                          /* length of the operator found */
static cc *getop(u8 lvl) {
  cc *const *o; u8 n;
  sp();
  for (o = ops; *o; o++) {
    n = strlen(*o) - 1;
    if (*ap == (*o)[1] && !strncmp(ap, *o + 1, n)) {
      /* an assignment operator is not for us */
      if (ap[n] == '=' && (n == 1 ? !(*ap == '<' || *ap == '>') : ap[1] == ap[0] && (*ap == '<' || *ap == '>'))) return 0;
      if (**o < lvl) return 0;
      opl = n; return *o;
    }
  }
  return 0;
}
static i32 apow(i32 a, i32 b) { i32 r = 1; if (b < 0) aerr("exponent less than 0"); while (b--) r *= a; return r; }
static i32 number(void) {
  i32 v = 0; u8 base = 10, d, c;
  if (*ap == '0' && (ap[1] | 32) == 'x') { base = 16; ap += 2; }
  else if (*ap == '0' && isdg((u8)ap[1])) base = 8;
  for (;; ap++) {
    c = *ap;
    if (isdg(c)) d = c - '0';
    else if (isal(c)) { d = lo(c) - 'a' + 10; if (base > 36 && c < 'a') d += 26; }
    else if (c == '#' && base == 10 && v > 1 && v < 63) { base = (u8)v; v = 0; continue; }
    else break;
    if (d >= base) aerr("value too great for base");
    v = v * base + d;
  }
  return v;
}
static i32 value(cc *s) {               /* the value of a variable is an expression too */
  cc *a, *b; i32 v; char *t;
  if (!s || !*s) return 0;
  if (isnum(s) && !(*s == '0' && s[1])) return atol_(s);
  if (++adep > 8) aerr("expression recursion level exceeded");
  a = ap; b = astart; t = sdup(s);
  ap = astart = t; v = expr(1); sp(); if (*ap) aerr("syntax error");
  ap = a; astart = b; xf(t); adep--;
  return v;
}
static i32 prim(void) {
  char c; i32 v, o; cc *b; char *n, *key; u8 pre = 0, arr = 0; i16 ix = 0; u16 l; Var *vr; char op; cc *s; char *t;
  sp(); c = *ap;
  if (c == '(') { ap++; v = expr(1); sp(); if (*ap != ')') aerr("missing `)'"); ap++; return v; }
  if (c == '!' ) { ap++; return !prim(); }
  if (c == '~') { ap++; return ~prim(); }
  if ((c == '+' || c == '-') && ap[1] == c) { pre = c; ap += 2; sp(); c = *ap; }
  else if (c == '-') { ap++; return -prim(); }
  else if (c == '+') { ap++; return prim(); }
  if (isdg((u8)c)) return number();
  if (!isid((u8)c)) aerr(c ? "syntax error: operand expected" : "operand expected");
  for (b = ap; isid((u8)*ap); ap++) ;
  l = ap - b; n = xm(l + 1); memcpy(n, b, l); n[l] = 0;
  vr = 0; t = 0;
  if (*ap == '[') {
    ap++; arr = 1; vr = var_find(n);
    if (vr && vr->fl & VF_ASSOC) {      /* the text is the key */
      for (b = ap; *ap && *ap != ']'; ap++) ;
      if ((*b == '"' || *b == '\'') && ap > b + 1 && ap[-1] == *b) b++;
      l = ap - b; if (l && (b[-1] == '"' || b[-1] == '\'')) l--;
      t = xm(l + 1); memcpy(t, b, l); t[l] = 0; ix = arr_ix(vr, t);
    } else { ix = (i16)expr(1); sp(); }
    if (*ap != ']') aerr("bad array subscript"); ap++;
  }
  key = t;
  s = arr ? (vr ? arr_get(vr, ix) : 0) : var_get(n);
  sp(); op = 0;
  if (*ap == '=' && ap[1] != '=') { ap++; op = '='; v = 0; }
  else {
    v = noev ? 0 : value(s);
    if ((*ap == '+' || *ap == '-') && ap[1] == *ap && !pre) {
      o = *ap == '+' ? v + 1 : v - 1; ap += 2; op = 1;
    } else if (*ap && ap[1] == '=' && strchr("+-*/%&|^", *ap)) { op = *ap; ap += 2; }
    else if ((*ap == '<' || *ap == '>') && ap[1] == *ap && ap[2] == '=') { op = *ap; ap += 3; }
  }
  if (pre) { v = pre == '+' ? v + 1 : v - 1; o = v; op = 1; }
  if (op) {
    if (op != 1) {
      o = expr(2);
      if ((op == '/' || op == '%') && !o) { if (noev) o = 1; else aerr("division by 0"); }
      switch (op) {
      case '+': o = v + o; break; case '-': o = v - o; break; case '*': o = v * o; break;
      case '/': o = v / o; break; case '%': o = v % o; break; case '&': o = v & o; break;
      case '|': o = v | o; break; case '^': o = v ^ o; break; case '<': o = v << (u8)o; break; case '>': o = v >> (u8)o; break;
      }
      v = o;
    }
    if (!noev) { t = xm(12); ltoa10(o, t); if (arr) { if (key) ix = arr_ix(vr, key); var_seti(n, ix, t); } else var_set(n, t); xf(t); }
  }
  xf(n); xf(key);
  return v;
}
static i32 bin(u8 lvl) {
  i32 a = prim(), b; cc *o; u8 l; u8 save;
  while ((o = getop(lvl)) != 0) {
    l = *o; o++; ap += opl;
    save = noev;
    if ((l == 4 && a) || (l == 5 && !a)) noev = 1;
    b = bin(l == 14 ? l : l + 1);
    noev = save;
    switch (*o) {
    case '|': a = l == 4 ? (a || b) : (a | b); break;
    case '&': a = l == 5 ? (a && b) : (a & b); break;
    case '^': a ^= b; break;
    case '=': a = a == b; break;
    case '!': a = a != b; break;
    case '<': a = l == 11 ? a << (u8)b : o[1] == '=' ? a <= b : a < b; break;
    case '>': a = l == 11 ? a >> (u8)b : o[1] == '=' ? a >= b : a > b; break;
    case '+': a += b; break;
    case '-': a -= b; break;
    case '*': a = l == 14 ? apow(a, b) : a * b; break;
    case '/': case '%':
      if (!b) { if (noev) b = 1; else aerr("division by 0"); }
      a = *o == '/' ? a / b : a % b; break;
    }
  }
  return a;
}
static i32 expr(u8 lvl) {
  i32 a, b; u8 save;
  a = bin(4); sp();
  if (*ap == '?') {
    ap++; save = noev;
    if (!a) noev = 1;
    b = expr(1); noev = save; sp();
    if (*ap != ':') aerr("`:' expected");
    ap++; if (a) noev = 1;
    { i32 c = expr(2); noev = save; a = a ? b : c; }
    sp();
  }
  while (lvl == 1 && *ap == ',') { ap++; a = expr(2); sp(); }
  return a;
}
i32 BANKED(arith)(cc *s) {
  i32 v; cc *a = ap, *b = astart; u8 n = noev;
  ap = astart = s; noev = 0;
  if (!adep) adep = 0;
  sp(); if (!*ap) v = 0;
  else { v = expr(1); sp(); if (*ap) aerr("syntax error"); }
  ap = a; astart = b; noev = n;
  return v;
}
/* called with 0 after an abort is not needed: adep is reset here */
void BANKED(arith_reset)(void) { adep = noev = 0; }
