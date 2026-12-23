/* the table of the built-in commands */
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
const Bi bis[] = {
#include "table.h"
  { 0, 0, 0 } };
const u8 nbis = sizeof(bis) / sizeof(bis[0]) - 1;
