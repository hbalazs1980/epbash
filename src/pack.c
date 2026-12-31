/* moves the small permanent blocks (variables, aliases) down on the heap, so that the free memory is one piece again */
#include "sh.h"
#include "heap.h"
extern char *rov;
/* is there a hole for n bytes before e? (not heap_big(): at 128 KB a call of another bank for every block takes 16 s, the banks come from the disk) */
static u8 fits(u16 n, char *e) {
  char *p = hbeg; hs s, r = 0;
  while (p < e) { s = H(p); if (s & 1) r = 0; else if ((r += s) >= n) return 1; p += SZ(s); }
  return 0;
}
static void *mv(void *o) {              /* the block o goes to the first hole before it that is big enough */
  char *p = o, *q; u16 n;
  if (!p || !(H(p - HM) & PERM)) return o;
  n = SZ(H(p - HM)) - HM; if (!fits(n + HM + HM, p)) return o; rov = hbeg; q = xm(n);
  if (q > p) { xf(q); return o; }
  memcpy(q, p, n); H(q - HM) |= PERM; xf(p);
  return q;
}
static void fn(Func **f) {
  for (; *f; f = &(*f)->next) { *f = mv(*f); (*f)->name = mv((*f)->name); }
}
/* all: only while no command runs. Else (between the lines of a script) functions and aliases stay, a running one points to them;
   the caller sees to it that no expansion is in the middle of a variable */
void BANKED(heap_pack)(u8 all) {
  Var **v, *x; Elem **e; Func *f; u8 k;
  for (k = 0; k < 2; k++)               /* (a big block that goes down leaves a hole for those that were looked at before it) */
  for (v = &vars; *v; v = &(*v)->next) {
    x = *v = mv(*v); x->name = mv(x->name); x->val = mv(x->val);
    for (e = &x->el; *e; e = &(*e)->next) { *e = mv(*e); (*e)->k = mv((*e)->k); (*e)->v = mv((*e)->v); }
  }
  if (all) {
    fn(&aliases); for (f = aliases; f; f = f->next) f->body = mv(f->body);
    fn(&funcs);
  }
  rov = hbeg;
}
/* before every line of the prompt: what is temporary goes */
extern Str *strs;
void BANKED(heap_sweep)(void) {
  char *p = hbeg; hs s, t, b, r; Str *f;
  for (f = strs; f; f = f->next) { xkeep(f); if (f->buf) xkeep(f->buf); if (f->segs) xkeep(f->segs); }      /* exec 3>file: it stays open */
  while (p < hend) { s = H(p); if ((s & 1) && !(s & PERM)) H(p) = SZ(s); p += SZ(s); }
  rov = hbeg;
  for (p = hbeg, t = b = r = 0; p < hend; p += SZ(s)) { s = H(p); if (s & 1) r = 0; else { t += s; r += s; if (r > b) b = r; } }
  if (t - b > 1500) heap_pack(1);       /* (the free memory is in pieces; at the prompt nothing else points to a variable) */
}
