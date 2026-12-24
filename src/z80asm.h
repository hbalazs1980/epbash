/* Z80 assembler core: one line in, bytes out. No heap, no files, no big tables.
   The caller owns the two passes, the files (INCLUDE, INCBIN), the listing and the symbol table. Used by EPZ80 and EPBASH. */
#ifndef Z80ASM_H
#define Z80ASM_H
#ifndef HAVE_U8
typedef unsigned char u8; typedef unsigned short u16;
#endif
#ifndef AS_MAX
#define AS_MAX 132                      /* bytes of one line, 255 at most */
#endif
/* what the line was: as_kind */
enum { AS_NONE, AS_CODE, AS_DATA, AS_SPACE, AS_ORG, AS_EQU, AS_END, AS_INCLUDE, AS_INCBIN,
  AS_DEFL, AS_IF, AS_ELSE, AS_ENDIF, AS_MACRO, AS_REPT, AS_ENDM };      /* the caller does these (z80mac.c): IF, IFDEF, IFNDEF, REPT: as_val; MACRO: the name in as_file, the parameters at as_ep */
/* errors: 0 = good */
enum { AE_OK, AE_MNEM, AE_OPER, AE_SYNTAX, AE_UNDEF, AE_DUP, AE_RANGE8, AE_JR, AE_DISP, AE_BIT, AE_LABEL, AE_LONG, AE_STR, AE_DIV, AE_FULL, AE_NOLAB, AE_EXTRA, AE_PAIR, AE_OPEN, AE_DEEP, AE_ROOM, AE_COUNT };
extern u8 as_pass;                      /* in: 1 or 2 */
extern u16 as_pc;                       /* in: the address of the line; out: of the next one (ORG and DS are done) */
extern u16 as_at;                       /* out: the address of this line (the label's value too, except for EQU) */
extern u8 as_out[AS_MAX], as_n;         /* out: the bytes */
extern u8 as_kind;
extern u16 as_val;                      /* DS: how many bytes, ORG, EQU: the value, END: the start address or 0 */
extern u8 as_fill;                      /* DS n,byte */
extern char *as_file; extern u8 as_filen;       /* INCLUDE, INCBIN: the name in the line */
extern u16 as_scope;                    /* grows with every label that has no dot in front: ".x" labels belong to it. The caller sets 0 before a pass */
extern u8 as_und;                       /* out: 1 = the bytes are not final: a label in the line is defined only later (first pass) */
extern char *as_ep;                     /* after an error: about where it is */
u8 as_dir(char *s);                     /* AS_INCLUDE ... AS_ENDM if the line is one of these (for lines that are only skipped or stored), otherwise 0 */
u8 asm_line(char *s);                   /* s ends with 0, CR or LF; is not changed. Returns AE_... */
char as_up(char c); u8 as_idc(char c);   /* for z80mac.c: upper case; can it be in a name? */
/* from the caller. name is not ended with 0, it is in the case of the source */
u8 sym_get(char *name, u8 len, u16 *v);  /* 0 = unknown. as_kind == AS_IF (IFDEF): in the second pass 0 for what is defined only later too */
u8 sym_set(char *name, u8 len, u16 v);   /* AE_OK, AE_DUP, AE_FULL (called in both passes). as_kind == AS_DEFL: a new value is no AE_DUP */
#endif
