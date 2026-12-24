/* macros, REPT, IF: see z80mac.h. SDCC 4.2-4.6 and gcc. */
#include "z80mac.h"
#include <string.h>
#define lb mac_lb                       /* the line, and the place where the next one is made of a stored one */
#define tb mac_tb
typedef struct { u16 hdr, body, at, scope, ln, cnt, tot; u8 args, ifs, rept, first; } Frame;
static Frame mf[MAC_DEEP]; static char pool[MAC_ARGS]; static u8 po;     /* name 0 value 0 name 0 value 0 ... */
static u8 rec, rk, skip, els, ifs, nmac; static u16 top, keep, rhdr, rcnt, rln, nscope;
u8 mac_dep, mac_open, mac_in; u16 mac_back;

static char up(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static u8 idc(char c) { return (c >= '0' && c <= '9') || (up(c) >= 'A' && up(c) <= 'Z') || c == '_' || c == '.' || c == '?' || c == '@' || (u8)c > 127; }
void mac_start(void) { mac_dep = mac_open = mac_in = rec = skip = ifs = nmac = po = 0; mac_back = 0; top = keep = nscope = 0; }
u8 mac_end(void) { return mac_open ? AE_OPEN : 0; }
u16 mac_scope(u8 i) { return mf[i].scope; }
static void scope(void) { nscope += 16; as_scope = 0x8000u | nscope; }     /* (up to 15 labels without a dot in it) */
static u8 get(u16 at) {                 /* a stored line -> tb; its length, 255 = the end */
  u8 n; mac_get(at, tb, (u8)(MAC_LEN + 1));
  if (!tb[0]) return 255;
  for (n = 0; tb[n] != '\n'; n++) ; tb[n] = 0; return n;
}
u16 mac_where(void) { Frame *f = &mf[mac_dep - 1]; u8 i; get(f->hdr); for (i = 0; idc(tb[i]); i++) ; tb[i] = 0; return f->ln; }
static u8 put(char *s, u8 n) { u8 r; s[n] = '\n'; r = mac_put(top, s, n + 1); s[n] = 0; top += n + 1; return r ? 0 : AE_ROOM; }
static u8 frame(u16 h, u16 b, u16 cnt, u8 args) {
  Frame *f; if (mac_dep == MAC_DEEP) return AE_DEEP;
  f = &mf[mac_dep++]; f->hdr = h; f->body = f->at = b; f->cnt = cnt; f->args = args; f->ifs = ifs; f->scope = as_scope; f->ln = 0; f->rept = rk; f->tot = rln; f->first = 1;
  scope(); return 0;
}
static u8 name(char *n) {               /* the macro with this name: "!name" in tb, the length of it. 0 = it cannot be one */
  u8 l = 0; tb[0] = '!'; while (idc(n[l])) { if (l == 61) return 0; tb[l + 1] = n[l]; l++; } return l ? l + 1 : 0;
}
static char *addp(char *s, u8 n) { while (n--) { if (po >= MAC_ARGS - 2) return 0; pool[po++] = *s++; } pool[po++] = 0; return s; }
static u8 call(char *a, u16 h) {        /* a = the values, in lb. h = the macro */
  char *q, *p, c; u8 n = get(h), k, d, a0 = po;
  for (p = tb; idc(*p); p++) ;
  for (;;) {
    while (*p == ' ' || *p == ',') p++;
    if (!*p) break;
    for (q = p; idc(*p); p++) *p = up(*p);
    if (q == p) return AE_SYNTAX; if (!addp(q, p - q)) return AE_ROOM;
    while (*a == ' ') a++;
    for (q = a, d = 0; (c = *a) != 0; a++) {
      if (c == '"' || (c == '\'' && (a == q || !idc(a[-1])))) { a++; while (*a && *a != c) a++; if (!*a) { as_ep = q; return AE_STR; } continue; }
      if (c == '(') d++; else if (c == ')') d--; if ((c == ',' && !d) || c == ';') break;
    }
    for (k = a - q; k && q[k - 1] == ' '; k--) ;
    if (!addp(q, k)) return AE_ROOM;
    if (*a == ',') a++;
  }
  while (*a == ' ') a++; if (*a && *a != ';') { as_ep = a; return AE_EXTRA; }
  rk = 0; return frame(h, h + n + 1, 1, a0);
}
static u8 expand(Frame *f) {            /* tb -> lb with the values of the parameters */
  char *p = tb, *q, *s; u8 n = 0, k, l; char c;
  while ((c = *p) != 0) {
    if (c == ';') break;
    q = p;
    if (idc(c)) {
      while (idc(*p)) p++; l = p - q;
      if (*p == '\'') p++;              /* AF' */
      else if (!f->rept) for (s = pool + f->args; s < pool + po; ) {
        for (k = 0; k < l && s[k] == up(q[k]); k++) ;
        c = k == l && !s[k]; while (*s++) ;
        if (c) { while (*s) { if (n == MAC_LEN) return AE_LONG; lb[n++] = *s++; } q = p; break; }
        while (*s++) ;
      }
    } else if (c == '"' || c == '\'') { p++; while (*p && *p != c) p++; if (*p) p++; }
    else p++;
    for (; q < p; ) { if (n == MAC_LEN) return AE_LONG; lb[n++] = *q++; }
  }
  lb[n] = 0; return 0;
}
static u8 one(void) {                   /* the line in lb */
  u8 e, k, n; u16 v;
  as_kind = AS_NONE;
  if (rec) {
    k = as_dir(lb);
    if (k == AS_MACRO || k == AS_REPT) rec++;
    else if (k == AS_ENDM && !--rec) {
      tb[0] = 0; if (!mac_put(top, tb, 1)) return AE_ROOM; top++;
      if (!rk) keep = top;
      return rk && rcnt ? frame(rhdr, rhdr + 5, rcnt, po) : 0;
    }
    rln++; for (n = 0; lb[n]; n++) ; return put(lb, n);
  }
  if (skip) {
    k = as_dir(lb);
    if (k == AS_IF) skip++; else if (k == AS_ENDIF) skip--; else if (k == AS_ELSE && skip == 1) { if (els) return AE_PAIR; skip = 0; ifs++; }
    return 0;
  }
  if (nmac && idc(lb[0]) && (n = name(lb)) != 0 && lb[n - 1] != ':' && sym_get(tb, n, &v) && !as_dir(lb)) { for (k = MAC_LEN; k; k--) lb[k] = lb[k - 1]; lb[0] = ' '; }      /* a call in the first column */
  e = mac_do();
  if (e == AE_MNEM && nmac && (n = name(as_ep)) != 0 && sym_get(tb, n, &v)) return call(as_ep + n - 1, v);
  if (e) return e;
  n = mac_dep ? mf[mac_dep - 1].ifs : 0;
  switch (as_kind) {
  case AS_IF: if (as_val) ifs++; else { skip = 1; els = 0; } break;
  case AS_ELSE: if (ifs == n) return AE_PAIR; ifs--; skip = els = 1; break;
  case AS_ENDIF: if (ifs == n) return AE_PAIR; ifs--; break;
  case AS_ENDM: return AE_PAIR;
  case AS_MACRO:
    { char *p = as_ep; n = as_filen; memcpy(tb + 1, as_file, n); tb[0] = '!'; as_ep = as_file; e = sym_set(tb, n + 1, top); if (e) return e;
      n++; tb[n++] = ' '; while (*p && *p != ';' && n < MAC_LEN) tb[n++] = *p++; rec = nmac = 1; rk = 0; return put(tb + 1, n - 1); }
  case AS_REPT:
    if (as_val > 4096) return AE_OPER;
    rk = rec = 1; rcnt = as_val; rhdr = top; rln = 0; strcpy(tb, "REPT"); return put(tb, 4);
  }
  return 0;
}
u8 mac_feed(void) {
  u8 e, n; Frame *f;
  mac_back = 0; mac_in = 0; e = one();
  while (!e && mac_dep && as_kind != AS_END) {
    f = &mf[mac_dep - 1]; n = get(f->at);
    if (n == 255) {
      if (ifs != f->ifs || skip || rec) { e = AE_OPEN; break; }
      f->first = 0; as_scope = f->scope;
      if (--f->cnt) { f->at = f->body; f->ln = 0; scope(); continue; }
      po = f->args; mac_dep--; if (f->rept && f->hdr >= keep) top = f->hdr; continue;
    }
    f->at += n + 1; f->ln++;
    n = mf[0].rept; mac_back = !n ? 0 : mf[0].first ? mf[0].tot - mf[0].ln + 1 : 0xFFFF; mac_in = !n || mac_dep > 1;
    e = expand(f); if (!e) e = one();
  }
  if (as_kind == AS_END) { if (mac_dep) as_scope = mf[0].scope; mac_dep = 0; }
  mac_open = rec || skip || ifs; return e;
}
