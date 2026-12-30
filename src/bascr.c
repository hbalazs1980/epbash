/* basc: the runtime library (rt/basrt.s, made by tools/mkrt.py), it fills this bank nearly alone */
#include "basc.h"
#ifdef HOST
static const u8 rtl[RT_SIZE] = {
#include "../build/basrt.inc"
};
#else
extern const u8 rtl[];
static void blob(void) __naked {        /* (as an array the compiler would need minutes for it) */
  __asm
_rtl::	.incbin "build/basrt.bin"
  __endasm;
}
#endif
void BANKED(rt_get)(u16 o, char *h) { memcpy(h, rtl + o, RT_SIZE - o > 128 ? 128 : RT_SIZE - o); }
