/* shared by bc.c (the language) and bcn.c (the numbers) */
#include "sh.h"
typedef struct { u16 l, s; u8 n; u8 d[1]; } N;          /* l digits before the point, s behind it, n: negative; one digit in a byte */
#define tp bc_p
#define er bc_er
#define quiet bc_quiet
#define sc bc_sc
#define ib bc_ib
#define obase bc_ob
#define col bc_col
extern cc *tp; extern char bc_nul[4]; extern u8 quiet, er, col; extern u16 sc, ib, obase;       /* p: the text (heap); nul: its end after a mistake (some look ahead) */
N *bn_op(char o, N *a, N *b); N *bn_sqrt(N *a); N *bn_const(void); void bn_out(N *a); i8 bn_cmp(N *a, N *b);
#ifdef HOST
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
static void err(cc *t) { if (er) return; er = 1; tp = bc_nul; if (!quiet) { con_flush(); errs("bc", 0, t); } }
static N *new_(u16 l, u16 s) { N *a; if (l + s < l || l + s > 20000) { err("the number is too long"); l = s = 0; } a = xm(sizeof(N) + l + s); a->l = l; a->s = s; a->n = 0; memset(a->d, 0, l + s + 1); return a; }
static N *norm(N *a) {                  /* without zeros in front, no -0 */
  u16 i = 0, n = a->l + a->s;
  while (i < a->l && !a->d[i]) i++;
  if (i) { a->l -= i; n -= i; memmove(a->d, a->d + i, n); }
  if (a->n) { for (i = 0; i < n && !a->d[i]; i++) ; if (i == n) a->n = 0; }
  return a;
}
static N *cpy(N *a) { u16 n = sizeof(N) + a->l + a->s; N *b = xm(n); memcpy(b, a, n); return b; }
static N *inum(u16 v) { N *a = new_(5, 0); u8 i = 5; while (i) { a->d[--i] = v % 10; v /= 10; } return norm(a); }
static u8 zero(N *a) { u16 i, n = a->l + a->s; for (i = 0; i < n; i++) if (a->d[i]) return 0; return 1; }
static u16 toint(N *a) { u16 v = 0, i; if (a->l > 5) return 0xFFFF; for (i = 0; i < a->l; i++) { if (v > 6553) return 0xFFFF; v = v * 10 + a->d[i]; if (v < a->d[i]) return 0xFFFF; } return v; }
