/* Macros, REPT and conditional lines around asm_line() of z80asm.c. The caller reads the source (an INCLUDE too) line by line,
   twice; every line goes through mac_feed(). Used by EPZ80, free for EPBASH. */
#ifndef Z80MAC_H
#define Z80MAC_H
#include "z80asm.h"
#ifndef MAC_LEN
#define MAC_LEN 128                     /* the longest line; the buffers are two bytes more */
#endif
#define MAC_DEEP 6                      /* macros in each other */
#define MAC_ARGS 160                    /* the names and values of their parameters, all together */
void mac_start(void);                   /* before both passes */
u8 mac_feed(void);                      /* the next line of the source is in mac_lb. Returns AE_...; as_kind is that of the last line */
u8 mac_end(void);                       /* at the end of a pass: AE_OPEN if something is not closed */
extern u8 mac_dep;                      /* 0 = the line in mac_lb comes from the source, otherwise from a macro or a REPT */
extern u8 mac_open;                     /* an IF, MACRO or REPT is not closed yet */
extern u16 mac_back; extern u8 mac_in;  /* the line in work: that many lines before the last one of the source (the first round of a REPT), FFFF = nowhere;
                                           mac_in = 1: it is inside of the macro that is called there */
u16 mac_where(void);                    /* after an error: the name of the macro is in mac_tb, returns the line in it */
u16 mac_scope(u8 i);                    /* i < mac_dep: the as_scope outside. sym_get() looks for a ".x" there too, from the inside out */
/* from the caller */
extern char mac_lb[MAC_LEN + 2], mac_tb[MAC_LEN + 2];
u8 mac_do(void);                        /* asm_line(mac_lb), and what the caller does with the bytes. Returns AE_... */
u8 mac_put(u16 at, char *s, u8 n);      /* keeps n bytes of the texts of the macros. 0 = no room */
void mac_get(u16 at, char *to, u8 n);   /* gives them back */
#endif
