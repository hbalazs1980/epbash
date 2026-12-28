/* the table of the built-in commands (in the bank of expand.c, which is always in the memory) */
#include "sh.h"
#ifdef HOST
#define X(n, f, b) { n, f, b },
#else
#define X(n, f, b) { n, b_##f, b },
#endif
#define P(f) extern i16 BANKED(f)(i16, char **);
#include "table.h"
#undef P
#define P(f)
#undef TBL
#define TBL
typedef struct { cc *name; Bfn fn; u8 bank; } Bi;     /* bank + 128: errors in it end only this command */
static const Bi bis[] = {
#include "table.h"
  { 0, 0, 0 } };
#ifndef HOST
extern struct { u32 off; u16 size; } banktab[];
#endif
#ifdef HOST
Bfn bc_fn;                              /* (crt.s) */
#endif
/* the bank of a command, 0 = there is no such command; its function in bc_fn */
u8 BANKED(bi_find)(cc *name) {
  u8 a = 0, z = (u8)(sizeof(bis) / sizeof(bis[0]) - 1), m; i16 r;     /* the table is sorted (build_host.sh checks it) */
  while (a < z) {
    m = a + ((u8)(z - a) >> 1); r = strcmp(bis[m].name, name);
    if (!r) {
#ifndef HOST
      if (!banktab[bis[m].bank & 0x7F].size) return 0;  /* (a part that was left out: tools/cut720.py) */
#endif
      bc_fn = bis[m].fn; return bis[m].bank;
    }
    if (r < 0) a = m + 1; else z = m;
  }
  return 0;
}
u8 BANKED(bi_name)(u8 i, char *t) {     /* the name of the i-th command (t: 12 bytes), 0: no more */
  if (!bis[i].name) return 0;
  strcpy(t, bis[i].name); return 1;
}
