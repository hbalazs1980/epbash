/* the colours of source texts in less, mc and mcdiff: comments are light blue, the words of the language bold (as in EPVI) */
#include "sh.h"
#include "hlw.inc"
u8 BANKED(hlang)(cc *f) {               /* the language of a file by its name: 0 none, 1 BASIC, 2 assembler, 3 shell */
  static cc *const e[] = { ".bas", ".asm", ".z80", ".s", ".inc", ".sh", "bash.rc" }; static const u8 l[] = { 1, 2, 2, 2, 2, 3, 3 }; u8 i;
  for (i = 0; i < 7; i++) if (i == 6 ? extis(f, ".rc") : extis(f, e[i])) return l[i];
  return 0;
}
#ifdef HOST
u8 rtrim(char *q) { u8 n = 80; while (n && q[n - 1] == ' ') n--; return n; }
#else
u8 rtrim(char *q) __naked {             /* 80 characters: how many without the blanks at the end */
  (void)q; __asm
	ld	de, #79
	add	hl, de
	ld	a, #32
	ld	b, #80
1$:	cp	(hl)
	jr	nz, 2$
	dec	hl
	djnz	1$
2$:	ld	a, b
	ret
  __endasm;
}
#endif
/* one line of the screen, q[n], has the ink 1 where something is to be done: 5 for a comment, 41h for a word. st: 0 at the beginning of a
   line of the text, else what this function gave for the part before it: 1 nothing special, 2 comment, a quote = inside of a string */
u8 BANKED(hline)(char *q, u8 *in, u8 n, u8 k, u8 st) {
  u8 i, j, m; char c, p = st ? 'x' : ' '; cc *w;
  for (i = 0; i < n; i++) {
    c = q[i];
    if (st < 2) ;
    else if (st == 2) { for (; i < n; i++) if (in[i] == 1) in[i] = 5; break; }
    else { if (c == '\\' && k == 3 && st == '"') i++; else if (c == (char)st) st = 1; p = 'x'; continue; }
    if (c == ' ') { p = c; continue; }
    if (k == 1 ? c == '!' : k == 2 ? c == ';' : c == '#' && (p == ' ' || p == ';')) { st = 2; i--; continue; }
    if (c == '"' || (c == '\'' && k > 1 && (k == 3 || (i + 2 < n && q[i + 2] == '\'')))) { st = c; p = c; continue; }
    if (k == 3 && c == '\\') { i++; p = 'x'; continue; }
    if (isal((u8)c) || c == '_') {
      for (j = i + 1; j < n && isid((u8)q[j]); j++) ;
      m = up((u8)c) - 'A';
      if (m < 26 && (k != 3 || (u8)c >= 'a') && (w = (k == 1 ? w_bas : k == 2 ? w_asm : w_sh)[m]) != 0 && !(k == 3 ? p != ' ' && p != ';' && p != '|' && p != '&' && p != '(' && p != '`' : p == '.' || p == '$' || p == '_') && !(j < n && (q[j] == '$' || (k == 3 && (q[j] == '=' || q[j] == '.' || q[j] == '-'))))) {
        while (*w) {
          for (m = i + 1; m < j && *w == (k == 3 ? q[m] : up((u8)q[m])); m++) w++;
          if (m == j && *w == '\n') {
            if (k == 1 && j - i == 3 && up((u8)c) == 'R' && up((u8)q[i + 1]) == 'E' && up((u8)q[i + 2]) == 'M') st = 2;
            for (m = i; m < j; m++) if (in[m] == 1) in[m] = 0x41;
            break;
          }
          while (*w++ != '\n') ;
        }
      }
      i = j - 1; p = 'x'; continue;
    }
    p = c; if (isdg(c)) { while (i + 1 < n && isid((u8)q[i + 1])) i++; p = 'x'; }
  }
  return st ? st : 1;
}
