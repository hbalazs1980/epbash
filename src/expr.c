/* expr: arguments are the numbers and operators */
#include "sh.h"
char **ev; i16 en, ei; static u8 bad_;                  /* ev, en, ei: exprw.c too */
static u8 is(cc *s) { return ei < en && eq(ev[ei], s); }
static char *ex(u8 l);
static u8 num(cc *s) { if (*s == '-') s++; if (!*s) return 0; for (; *s; s++) if (!isdg((u8)*s)) return 0; return 1; }
static u8 null_(cc *s) { return !*s || eq(s, "0"); }

static char *ret(i32 v) { char *t = xm(12); ltoa10(v, t); return t; }
static char *prim(void) {
  char *r;
  if (ei >= en) { bad_ = 1; return sdup(""); }
  if (is("(")) { ei++; r = ex(0); if (is(")")) ei++; else bad_ = 1; return r; }
  if (strchr("lis", ev[ei][0]) && (r = ex_word()) != 0) return r;
  return sdup(ev[ei++]);
}
char *BANKED(ex_prim)(void) { return prim(); }
/* 0 |  1 &  2 = < ...  3 + -  4 * / %  5 : */
static char *ex(u8 l) {
  char *a, *b, *r; cc *o; char c; i32 x, y; i16 k; u8 n;
  if (l == 6) return prim();
  a = ex(l + 1);
  for (;;) {
    if (bad_ || ei >= en) return a;
    o = ev[ei]; c = *o;
    if (o[1] && !(l == 2 && o[1] == '=' && !o[2])) return a;
    if (!strchr(l == 0 ? "|" : l == 1 ? "&" : l == 2 ? "=<>!" : l == 3 ? "+-" : l == 4 ? "*/%" : ":", c) || !c) return a;
    ei++; b = ex(l + 1);
    if (l == 0) { if (null_(a)) { r = a; a = b; b = r; } if (null_(a)) { xf(a); a = sdup("0"); } xf(b); continue; }
    if (l == 1) { if (null_(a) || null_(b)) { xf(a); a = sdup("0"); } xf(b); continue; }
    n = num(a) && num(b); x = atol_(a); y = atol_(b);
    if (l == 5) {
      r = xm(strlen(b) + 2); *r = '^'; strcpy(r + 1, *b == '^' ? b + 1 : b);
      k = re_search(r, a, 0, 0); xf(r);
      if (strstr(b, "\\(")) { u16 s = 0, e = 0; if (k && re_so[1] != 0xFFFF) { s = re_so[1]; e = re_eo[1]; } a[e] = 0; r = sdup(a + s); }
      else r = ret(k ? re_eo[0] : 0);
    } else if (l == 2) {
      if (n) k = x < y ? -1 : x > y; else k = strcmp(a, b);
      r = ret(c == '=' ? !k : c == '!' ? k != 0 : c == '<' ? (o[1] ? k <= 0 : k < 0) : (o[1] ? k >= 0 : k > 0));
    } else {
      if (!n) { errs("expr", 0, "non-integer argument"); bad_ = 2; xf(b); return a; }
      if (l == 4 && c != '*' && !y) { errs("expr", 0, "division by zero"); bad_ = 2; xf(b); return a; }
      r = ret(c == '+' ? x + y : c == '-' ? x - y : c == '*' ? x * y : c == '/' ? x / y : x % y);
    }
    xf(a); xf(b); a = r;
  }
}
i16 BANKED(c_expr)(i16 n, char **v) {
  char *r; i16 st;
  ev = v; en = n; ei = 1; bad_ = 0;
  if (n < 2) { errs("usage", v[0], "number + - * / % = < > number | text : pattern | length text | index text chars | substr text from length"); return 2; }
  r = ex(0);
  if (!bad_ && ei < n) bad_ = 1;
  if (bad_) { if (bad_ == 1) errs("expr", 0, "syntax error"); xf(r); return 2; }
  outln(r); st = null_(r); xf(r);
  return st;
}
