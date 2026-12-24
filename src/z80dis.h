/* Z80 disassembler: one instruction as text, in the spelling of the assembler (z80asm.c). The core dis() is common with EPZ80 */
#ifndef Z80DIS_H
#define Z80DIS_H
extern char dt[40];                     /* "LD   A,(0123h)": a hexadecimal number has 2 or 4 digits and an h, without a 0 in front */
u8 dis(u16 pc);                         /* the length; the bytes come from v_rd() */
u8 v_rd(u16 a);
u8 dis_ok(u8 *b, u8 n);                 /* does the assembler make the same bytes of the text? b: the bytes, n: what dis() gave */
#endif
