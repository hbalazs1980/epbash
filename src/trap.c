/* trap and select */
#include "sh.h"
typedef struct TrS { struct TrS *up; char *t[3]; u8 set; } TrS;
static char *tr[3]; static TrS *trs;    /* the commands; those of the outer shells */
static cc *const names[] = { "EXIT", "INT", "ERR", "HUP", "QUIT", "TERM", "TSTP", "USR1", "USR2", "PIPE", "CHLD", "RETURN", "DEBUG", 0 };
static cc *const nums[] = { "0", "2", "", "1", "3", "15", "20", "10", "12", "13", "17", "", "", 0 };
static i8 sig(cc *s) {
  u8 i;
  if (!strncmp(s, "SIG", 3)) s += 3;
  for (i = 0; names[i]; i++) if (eq(names[i], s) || (*s && eq(nums[i], s))) return i;
  errs("trap", s, "invalid signal specification");
  return -1;
}
static void show(u8 i) {
  cc *s;
  if (i > 2 || !tr[i]) return;
  outs("trap -- '"); for (s = tr[i]; *s; s++) if (*s == '\'') outs("'\\''"); else outc(*s);
  outs("' "); if (i == 1) outs("SIG"); outln(names[i]);
}
i16 BANKED(c_trap)(i16 n, char **v) {
  i16 i = 1, st = 0; i8 k; u8 p = 0; char *c;
  if (n > 1 && eq(v[1], "-l")) { for (k = 0; k < 3; k++) outln(names[k]); return 0; }
  if (n > 1 && eq(v[1], "-p")) { p = 1; i++; } else if (n > 1 && eq(v[1], "--")) i++;
  if (i >= n) { for (k = 0; k < 3; k++) show(k); return 0; }
  if (p) { for (; i < n; i++) { k = sig(v[i]); if (k < 0) st = 1; else show(k); } return st; }
  c = v[i];
  if (i + 1 == n) c = "-"; else i++;    /* one argument: a signal to be reset */
  for (; i < n; i++) {
    k = sig(v[i]);
    if (k < 0) { st = 1; continue; }
    if (k > 2) continue;                /* (nobody sends those here) */
    xf(tr[k]); tr[k] = 0; tr_set &= ~(1 << k);
    if (!eq(c, "-")) { tr[k] = kdup(c); tr_set |= 1 << k; }
  }
  return st;
}
void BANKED(trap_run)(u8 k) {
  char *t; i16 st = status; u8 f = flow, b = 1 << k;
  if (!tr[k]) { tr_set &= ~b; return; }
  if (!*tr[k]) return;
  t = sdup(tr[k]); tr_set &= ~b;        /* not again inside */
  if (!k) { xf(tr[0]); tr[0] = 0; }
  flow = 0;
  run_string(t); xf(t);
  if (tr[k]) tr_set |= b;
  if (!flow) { status = st; flow = f; } else if (!k) flow = f;
}
void *BANKED(trap_in)(void) {           /* an ignored signal stays ignored, the rest is not inherited */
  TrS *s = xkeep(xm(sizeof(TrS)));
  memcpy(s->t, tr, sizeof(tr)); s->set = tr_set; s->up = trs; trs = s;
  tr[0] = tr[2] = 0; tr_set &= 2;
  if (tr[1]) { if (*tr[1]) { tr[1] = 0; tr_set = 0; } else tr[1] = kdup(tr[1]); }
  return s;
}
static void drop(void) { u8 i; for (i = 0; i < 3; i++) { xf(tr[i]); tr[i] = 0; } tr_set = 0; }
void BANKED(trap_out)(void *p) {
  TrS *s = p;
  drop();
  if (s) { memcpy(tr, s->t, sizeof(tr)); tr_set = s->set; trs = s->up; xf(s); }
}
void BANKED(trap_abort)(void) {         /* Ctrl-C or a fatal error: the EXIT commands of the scripts still run */
  TrS *s;
  tr_pend = 0;
  if (interactive && !trs) { tr_set = 0; { u8 i; for (i = 0; i < 3; i++) if (tr[i]) tr_set |= 1 << i; } return; }
  while ((s = trs) != 0 || (tr[0] && !interactive)) {
    fd[0] = fd[1] = fd[2] = con;
    if (tr[0]) { tr_set = 1; trap_run(0); }
    flow = 0;
    if (!s) break;
    trap_out(s);
  }
}
/* select name in words; do ...; done */
static void menu(Vec *v) {
  u16 i, r, w = 0, l, rows, cols; char t[12]; Str *o = fd[1];
  fd[1] = fd[2];
  for (i = 0; i < v->n; i++) { l = strlen(v->v[i]); if (l > w) w = l; }
  ltoa10(v->n, t); l = strlen(t);
  w += l + 4; cols = 78 / w; if (!cols) cols = 1;
  rows = (v->n + cols - 1) / cols; if (rows == 1) rows = v->n;
  for (r = 0; r < rows; r++) {
    for (i = r; i < v->n; i += rows) {
      ltoa10(i + 1, t); outpad(t, -(i16)l); outs(") ");
      if (i + rows < v->n) outpad(v->v[i], w - l - 2); else outs(v->v[i]);
    }
    nl();
  }
  fd[1] = o;
}
void BANKED(select_)(Node *n) {
  Vec v; Word *w; u16 j; char *l, *ps; i32 k; u8 m = 1;
  vec_init(&v); status = 0;
  if (n->fl & 1) for (w = n->w->next; w; w = w->next) expand(w->s, X_FULL, &v);
  else for (j = 0; j < pos.n; j++) vec_add(&v, sdup(pos.v[j]));
  while (v.n) {
    if (m) menu(&v);
    m = 0;
    ps = sdup(var_get("PS3") ? vgets("PS3") : "#? ");
    con_flush();
    if (tty(0)) l = readline_(ps, 0);
    else { Str *o = fd[1]; fd[1] = fd[2]; outs(ps); fd[1] = o; l = fd[0] ? sgets_(fd[0]) : 0; }
    xf(ps);
    if (!l) { if (!tr_pend) nl(); status = 1; break; }
    ps = sdup("REPLY"); var_set(ps, l); xf(ps);
    if (!*l) { xf(l); m = 1; continue; }
    k = isnum(l) ? atol_(l) : 0; xf(l);
    ps = sdup(k > 0 && k <= (i32)v.n ? v.v[(u16)k - 1] : ""); var_set(n->w->s, ps); xf(ps);
    exec(n->a);
    if (loopend()) break;
  }
  vec_free(&v);
}
