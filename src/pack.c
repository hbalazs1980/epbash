/* moves the small permanent blocks (variables, aliases) down on the heap, so that the free memory is one piece again */
#include "sh.h"
#include "heap.h"
extern char *rov;
static void *mv(void *o) {              /* the block o goes to the first hole before it that is big enough */
  char *p = o, *q; u16 n;
  if (!p || !(H(p - HM) & PERM)) return o;
  n = SZ(H(p - HM)) - HM; if (heap_big() < n + HM) return o; rov = hbeg; q = xm(n);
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
  Var **v, *x; Elem **e; Func *f;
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
