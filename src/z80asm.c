/* Z80 assembler core, see z80asm.h. SDCC 4.2-4.6 and gcc. */
#include "z80asm.h"
u8 as_pass, as_out[AS_MAX], as_n, as_kind, as_fill, as_filen, as_und;
u16 as_pc, as_at, as_val, as_scope;
char *as_file, *as_ep;
#define up as_up
#define idc as_idc
static char *p;                         /* where we are in the line */
static u8 err; static char c0, c1;      /* c0, c1: the first two letters of the word that wlen() has looked at */
#define undef as_und

/* operands */
enum { T_NO, T_R, T_RR, T_BCDE, T_SP, T_C, T_MEM, T_IMM, T_I, T_RF, T_AFX, T_F };
typedef struct { u8 t, r, pf; u16 v; } Opd;     /* T_R: r = 0-7, 6 = (HL) or with pf (IX+d), v = d; T_RR: 0-3 BC DE HL SP, 4 AF */
static Opd a, b;

static u8 fail(u8 e) { if (!err) { err = e; as_ep = p; } return 0; }
#ifdef __SDCC_z80
char up(char c) __naked { (void)c; __asm
	cp	#0x61
	ret	c
	cp	#0x7B
	ret	nc
	sub	a, #32
	ret
__endasm; }
#else
char up(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
#endif
/* the small ones that are called for every character */
#ifdef __SDCC_z80
static void sp(void) __naked { __asm            ; (HL = p, A = its character afterwards)
	ld	hl, (_p)
	jr	2$
1$:	inc	hl
2$:	ld	a, (hl)
	cp	#32
	jr	z, 1$
	cp	#9
	jr	z, 1$
	ld	(_p), hl
	ret
__endasm; }
static u8 eol(void) __naked { __asm
	call	_sp
	or	a
	jr	z, 1$
	cp	#0x3B
	jr	z, 1$
	cp	#13
	jr	z, 1$
	cp	#10
	ld	a, #0
	ret	nz
1$:	ld	a, #1
	ret
__endasm; }
static u8 dig(char c) __naked { (void)c; __asm
	sub	a, #0x30
	jr	c, 1$
	cp	#10
	ret	c
	and	a, #0xDF
	cp	#17
	jr	c, 1$
	cp	#43
	jr	nc, 1$
	sub	a, #7
	ret
1$:	ld	a, #99
	ret
__endasm; }
u8 idc(char c) __naked { (void)c; __asm
	call	idcc
	sbc	a, a
	ret
idcc:	cp	#0x30                   ; carry = it can be in a name
	jr	c, 1$
	cp	#0x3A
	ret	c
	cp	#0x3F
	ccf
	ret	nc
	cp	#0x5B
	ret	c
	cp	#0x5F
	scf
	ret	z
	cp	#0x61
	ccf
	ret	nc
	cp	#0x7B
	ret	c
	cp	#0x80
	ccf
	ret
1$:	cp	#0x2E
	scf
	ret	z
	or	a
	ret
__endasm; }
static u8 wlen(void) __naked { __asm            ; the length of the word at p
	ld	hl, (_p)
	ld	a, (hl)
	call	_as_up
	ld	(_c0), a
	inc	hl
	ld	a, (hl)
	call	_as_up
	ld	(_c1), a
	dec	hl
	ld	c, #0xFF
1$:	inc	c
	ld	a, (hl)
	inc	hl
	call	idcc
	jr	c, 1$
	ld	a, c
	ret
__endasm; }
#else
static void sp(void) { while (*p == ' ' || *p == '\t') p++; }
static u8 eol(void) { sp(); return !*p || *p == ';' || *p == '\r' || *p == '\n'; }
static u8 dig(char c) { u8 u = c; if (u < '0') return 99; u -= '0'; if (u < 10) return u; u &= 0xDF; return u < 17 || u > 42 ? 99 : u - 7; }
u8 idc(char c) { u8 u = c; if (u >= 'a' && u <= 'z') return 1; if (u < '0') return u == '.'; if (u <= '9') return 1; if (u < '?') return 0; return u <= 'Z' || u == '_' || u > 127; }
static u8 wlen(void) { char *q = p; u8 n = 0; c0 = up(q[0]); c1 = c0 ? up(q[1]) : 0; while (idc(*q)) { q++; n++; } return n; }
#endif
#ifdef __SDCC_z80
static void toolong(void) { fail(AE_LONG); }
static void emit(u8 c) __naked { (void)c; __asm
	ld	c, a
	ld	a, (_as_n)
	cp	#AS_MAX
	jp	nc, _toolong
	ld	e, a
	ld	d, #0
	inc	a
	ld	(_as_n), a
	ld	hl, #_as_out
	add	hl, de
	ld	(hl), c
	ret
__endasm; }
#else
static void emit(u8 c) { if (as_n < AS_MAX) as_out[as_n++] = c; else fail(AE_LONG); }
#endif
static void em16(u16 v) { emit((u8)v); emit((u8)(v >> 8)); }

/* ---- expressions ---- */
static u16 expr(u8 pri);
static u16 digs(u8 base) {              /* the digits at p */
  u16 v = 0; u8 d, k = base == 16 ? 4 : base == 8 ? 3 : 1;
  while ((d = dig(*p)) < base) { if (base == 10) { v += v; v += v << 2; } else v <<= k; v += d; p++; }
  return v;
}
static u16 based(u8 base) {             /* digits of a base after a prefix */
  u16 v;
  if (dig(*p) >= base) return fail(AE_SYNTAX);
  v = digs(base); if (idc(*p)) fail(AE_SYNTAX);
  return v;
}
static u16 number(void) {
  char *q = p, l; u8 base = 10; u16 v;
  if (*p == '0' && up(p[1]) == 'X' && dig(p[2]) < 16) { p += 2; return based(16); }
  while (dig(*q) < 36) q++;
  l = up(q[-1]);
  if (l == 'H') base = 16; else if (l == 'B') base = 2; else if (l == 'O' || l == 'Q') base = 8;
  if (base != 10) q--;
  v = digs(base);
  if (p < q) return fail(AE_SYNTAX);
  if (base != 10) p++;
  if (idc(*p)) fail(AE_SYNTAX);
  return v;
}
static u16 prim(void) {
  u16 v; char c, *q; u8 n;
  sp(); c = *p;
  if (c == '-') { p++; return -prim(); }
  if (c == '+') { p++; return prim(); }
  if (c == '~') { p++; return ~prim(); }
  if (c == '(') {
    p++; v = expr(0); sp();
    if (*p != ')') return fail(AE_SYNTAX);
    p++; return v;
  }
  if (c == '\'' || c == '"') {          /* 'A' or "A", two characters make a word: the first is the high byte */
    p++; v = 0;
    while (*p != c || p[1] == c) {
      if (!*p || *p == '\r' || *p == '\n') return fail(AE_STR);
      if (*p == c) p++;
      v = v << 8 | (u8)*p++;
    }
    p++; return v;
  }
  if (c == '$') { p++; if (dig(*p) < 16) return based(16); return as_at; }
  if (c == '#') { p++; return based(16); }
  if (c == '%') { p++; return based(2); }
  if (dig(c) < 10) return number();
  if (idc(c)) {
    q = p; n = wlen(); p += n;
    if (sym_get(q, n, &v)) return v;
    undef = 1;
    if (as_pass == 2) { p = q; fail(AE_UNDEF); p += n; }
    return 0;
  }
  return fail(AE_SYNTAX);
}
/* | ^ & shifts + - * / % : from the weakest */
static u16 expr(u8 pri) {
  u16 v = prim(), w; char c; u8 k;
  for (;;) {
    sp(); c = *p;
    if (!c || c == ',' || c == ')' || c == ';') return v;
    if (c == '|') k = 1; else if (c == '^') k = 2; else if (c == '&') k = 3;
    else if ((c == '<' || c == '>') && p[1] == c) k = 4;
    else if (c == '+' || c == '-') k = 5; else if (c == '*' || c == '/' || c == '%') k = 6; else return v;
    if (k <= pri || err) return v;
    p++; if (k == 4) p++;
    w = expr(k);
    if (c == '|') v |= w; else if (c == '^') v ^= w; else if (c == '&') v &= w;
    else if (c == '<') v = w > 15 ? 0 : v << w; else if (c == '>') v = w > 15 ? 0 : v >> w;
    else if (c == '+') v += w; else if (c == '-') v -= w; else if (c == '*') v *= w;
    else if (!w) { if (undef) v = 0; else return fail(AE_DIV); }
    else if (c == '/') v /= w; else v %= w;
  }
}
static u16 must(void) { u8 o = undef; u16 v; undef = 0; v = expr(0); if (undef) fail(AE_UNDEF); undef = o; return v; }  /* has to be known in the first pass */
static u8 is8(u16 v) { if (v > 255 && v < 0xFF80 && !undef) fail(AE_RANGE8); return (u8)v; }

/* ---- operands ---- */
/* is the word at p this name? then it is taken */
static u8 word(const char *w) {
  char *q = p;
  while (*w) if (up(*q++) != *w++) return 0;
  if (idc(*q)) return 0;
  p = q; return 1;
}
static const char r8[] = "BCDEHLMA", rr[] = "BCDEHLSPAFIXIY";
static u8 pair(u8 n) {                  /* after wlen(): 0-6 BC DE HL SP AF IX IY, 9 = no register pair */
  u8 i; const char *q = rr;
  if (n == 2) for (i = 0; i < 7; i++) { if (c0 == *q++) { if (c1 == *q) return i; } q++; }
  return 9;
}
static u8 closed(void) {                /* p at "(": does its pair end the operand? */
  char *q = p, qu; u8 n = 0;
  for (; *q; q++) {
    if (*q == '\'' || *q == '"') { qu = *q++; while (*q && *q != qu) q++; if (!*q) return 0; continue; }
    if (*q == '(') n++;
    if (*q == ')' && !--n) { q++; while (*q == ' ' || *q == '\t') q++; return !*q || *q == ',' || *q == ';' || *q == '\r' || *q == '\n'; }
  }
  return 0;
}
static u8 close(void) { sp(); if (*p != ')') return fail(AE_SYNTAX); p++; return 1; }
static void opd(Opd *o) {
  u8 i, n; char x, y, *q;
  o->pf = 0; o->v = 0; o->r = 0; sp();
  if (*p == '(' && closed()) {
    p++; sp(); n = wlen(); i = pair(n);
    if (i == 9 || i == 4) {
      if (n == 1 && c0 == 'C') { p++; o->t = T_C; } else { o->t = T_MEM; o->v = expr(0); }
      close(); return;
    }
    p += 2;
    if (i < 2) { o->t = T_BCDE; o->r = i; close(); return; }
    if (i == 3) { o->t = T_SP; close(); return; }
    o->t = T_R; o->r = 6;
    if (i > 4) {
      o->pf = i == 5 ? 0xDD : 0xFD; sp();
      if (*p == '+' || *p == '-') { q = p; o->v = expr(0); if ((u16)(o->v + 128) > 255 && !undef) { p = q; fail(AE_DISP); } }
    }
    close(); return;
  }
  n = wlen();
  if (n == 1) {
    o->t = T_R;
    for (i = 0; i < 8; i++) if (c0 == r8[i]) { if (c0 == 'M') break; o->r = i; p++; return; }
    if (c0 == 'I') { p++; o->t = T_I; return; }
    if (c0 == 'R') { p++; o->t = T_RF; return; }
    if (c0 == 'F') { p++; o->t = T_F; return; }
  } else if (n == 2 || (n == 3 && c0 == 'I')) {
    i = pair(n);
    if (i < 9) {
      p += 2; o->t = T_RR; o->r = i;
      if (i > 4) { o->pf = i == 5 ? 0xDD : 0xFD; o->r = 2; }
      if (i == 4 && *p == '\'') { p++; o->t = T_AFX; }
      return;
    }
    if (n == 3) { x = c1; y = up(p[2]); } else if (c1 == 'X' || c1 == 'Y') { x = c1; y = c0; } else { x = c0; y = c1; }       /* IXH, HX, XH */
    if ((x == 'X' || x == 'Y') && (y == 'H' || y == 'L')) { o->t = T_R; o->r = y == 'H' ? 4 : 5; o->pf = x == 'X' ? 0xDD : 0xFD; p += n; return; }
  }
  o->t = T_IMM; o->v = expr(0);
}
static u8 comma(void) { sp(); if (*p != ',') return 0; p++; return 1; }
static const char cct[] = "NZ\0Z\0\0NC\0C\0\0PO\0PE\0P\0\0M\0";
static u8 cond(void) {                  /* a condition: 0-7, or 8 */
  u8 i, n; const char *q = cct;
  sp(); n = wlen(); if (n == 1) c1 = 0;
  if (n && n < 3) for (i = 0; i < 8; i++, q += 3) if (c0 == *q && c1 == q[1]) { p += n; return i; }
  return 8;
}
/* an 8 bit register operand: the prefix, then the opcode (o->r is put at bit s), then d */
static void opr(Opd *o, u8 op, u8 s) {
  if (o->pf) emit(o->pf);
  emit(op | o->r << s);
  if (o->pf && o->r == 6) emit((u8)o->v);
}
static void bad(void) { fail(AE_OPER); }

/* ---- the instructions ---- */
enum { C_IMP, C_ED, C_ALU, C_INC, C_ROT, C_BIT, C_LD, C_PP, C_EX, C_JP, C_JR, C_DJ, C_CALL, C_RET, C_RST, C_IN, C_OUT, C_IM, C_EXOS,
  C_ORG, C_EQU, C_DB, C_DW, C_DS, C_END };
static const struct { char n[4]; u8 c, o; } mn[] = {
  {"LD", C_LD, 0}, {"JP", C_JP, 0}, {"JR", C_JR, 0}, {"DJNZ", C_DJ, 0}, {"CALL", C_CALL, 0}, {"RET", C_RET, 0}, {"RST", C_RST, 0},
  {"INC", C_INC, 0}, {"DEC", C_INC, 1}, {"PUSH", C_PP, 0xC5}, {"POP", C_PP, 0xC1}, {"EX", C_EX, 0},
  {"ADD", C_ALU, 0}, {"ADC", C_ALU, 1}, {"SUB", C_ALU, 2}, {"SBC", C_ALU, 3}, {"AND", C_ALU, 4}, {"XOR", C_ALU, 5}, {"OR", C_ALU, 6}, {"CP", C_ALU, 7},
  {"NOP", C_IMP, 0}, {"HALT", C_IMP, 0x76}, {"DI", C_IMP, 0xF3}, {"EI", C_IMP, 0xFB}, {"EXX", C_IMP, 0xD9}, {"CCF", C_IMP, 0x3F}, {"SCF", C_IMP, 0x37},
  {"CPL", C_IMP, 0x2F}, {"DAA", C_IMP, 0x27}, {"RLCA", C_IMP, 7}, {"RRCA", C_IMP, 15}, {"RLA", C_IMP, 0x17}, {"RRA", C_IMP, 0x1F},
  {"NEG", C_ED, 0x44}, {"RETN", C_ED, 0x45}, {"RETI", C_ED, 0x4D}, {"RRD", C_ED, 0x67}, {"RLD", C_ED, 0x6F},
  {"LDI", C_ED, 0xA0}, {"CPI", C_ED, 0xA1}, {"INI", C_ED, 0xA2}, {"OUTI", C_ED, 0xA3}, {"LDD", C_ED, 0xA8}, {"CPD", C_ED, 0xA9}, {"IND", C_ED, 0xAA}, {"OUTD", C_ED, 0xAB},
  {"LDIR", C_ED, 0xB0}, {"CPIR", C_ED, 0xB1}, {"INIR", C_ED, 0xB2}, {"OTIR", C_ED, 0xB3}, {"LDDR", C_ED, 0xB8}, {"CPDR", C_ED, 0xB9}, {"INDR", C_ED, 0xBA}, {"OTDR", C_ED, 0xBB},
  {"RLC", C_ROT, 0}, {"RRC", C_ROT, 8}, {"RL", C_ROT, 16}, {"RR", C_ROT, 24}, {"SLA", C_ROT, 32}, {"SRA", C_ROT, 40}, {"SLL", C_ROT, 48}, {"SRL", C_ROT, 56},
  {"BIT", C_BIT, 0x40}, {"RES", C_BIT, 0x80}, {"SET", C_BIT, 0xC0}, {"IN", C_IN, 0}, {"OUT", C_OUT, 0}, {"IM", C_IM, 0}, {"EXOS", C_EXOS, 0},
  {"ORG", C_ORG, 0}, {"EQU", C_EQU, 0}, {"DB", C_DB, 0}, {"DEFB", C_DB, 0}, {"DM", C_DB, 0}, {"DEFM", C_DB, 0}, {"DW", C_DW, 0}, {"DEFW", C_DW, 0},
  {"DS", C_DS, 0}, {"DEFS", C_DS, 0}, {"END", C_END, 0} };
#define NMN (sizeof mn / sizeof mn[0])
#define HSH(a, b) ((u8)((u8)(a) + (u8)(b) * 2) & 31)
static u8 fst[32], nxt[NMN], idx, wn;   /* the instructions by their first two letters (number + 1): looking at all of them was half of the time */
static u8 find(void) {                  /* the word at p: its number, or 255. Not taken; wn = its length */
  const char *m; u8 i, k;
  if (!idx) for (idx = 1, i = NMN; i--; ) { k = HSH(mn[i].n[0], mn[i].n[1]); nxt[i] = fst[k]; fst[k] = i + 1; }
  wn = wlen(); if (wn < 2 || wn > 4) return 255;
  for (i = fst[HSH(c0, c1)]; i; i = nxt[i]) {
    i--; m = mn[i].n;
    if (*m++ != c0 || *m++ != c1) continue;
    if (wn == 2) { if (!*m) return i; continue; }
    if (*m++ != up(p[2])) continue;
    if (wn == 3 ? !*m : *m == up(p[3])) return i;
  }
  return 255;
}
/* the words that are not in the table above. p = one of them: its kind, then it is taken; dk: IFDEF 64, IFNDEF 128 more */
static u8 dk;
static const struct { char n[8]; u8 k; } dr[] = { {"INCLUDE", AS_INCLUDE}, {"INCBIN", AS_INCBIN}, {"IF", AS_IF}, {"IFDEF", AS_IF | 64}, {"IFNDEF", AS_IF | 128},
  {"ELSE", AS_ELSE}, {"ENDIF", AS_ENDIF}, {"MACRO", AS_MACRO}, {"REPT", AS_REPT}, {"ENDM", AS_ENDM}, {"ENDR", AS_ENDM}, {"DEFL", AS_DEFL} };
static u8 dir(void) {
  u8 i; char c = up(*p);
  if (c == 'I' || c == 'E' || c == 'M' || c == 'R' || c == 'D') for (i = 0; i < sizeof dr / sizeof dr[0]; i++) if (dr[i].n[0] == c && word(dr[i].n)) { dk = dr[i].k; return dk & 63; }
  return 0;
}
u8 as_dir(char *s) {
  u8 k; p = s; sp(); k = dir();
  if (!k && idc(*p)) { while (idc(*p)) p++; if (*p == ':') p++; sp(); k = dir(); }
  return k;
}
static void alu(u8 k) {
  if (a.t == T_R) opr(&a, 0x80 | k << 3, 0);
  else if (a.t == T_IMM) { emit(0xC6 | k << 3); emit(is8(a.v)); }
  else bad();
}
static u8 same(void) {                  /* H, L together with IXH, (IX+d)...: which prefix, 1 = impossible */
  if (a.pf && b.pf) return a.pf != b.pf || a.r == 6 || b.r == 6;
  if (a.pf) return a.r != 6 && (b.r == 4 || b.r == 5 || b.r == 6);
  if (b.pf) return b.r != 6 && (a.r == 4 || a.r == 5 || a.r == 6);
  return 0;
}
static void ld(void) {
  Opd *m, *q; u8 k;
  if (a.t == T_R && b.t == T_R) {
    if ((a.r == 6 && b.r == 6) || same()) { bad(); return; }
    if (a.pf || b.pf) emit(a.pf ? a.pf : b.pf);
    emit(0x40 | a.r << 3 | b.r);
    if (a.pf && a.r == 6) emit((u8)a.v); else if (b.pf && b.r == 6) emit((u8)b.v);
    return;
  }
  if (a.t == T_R && b.t == T_IMM) { opr(&a, 6, 3); emit(is8(b.v)); return; }
  if (a.t == T_RR && b.t == T_IMM && a.r < 4) { if (a.pf) emit(a.pf); emit(1 | a.r << 4); em16(b.v); return; }
  if (a.t == T_RR && a.r == 3 && b.t == T_RR && b.r == 2) { if (b.pf) emit(b.pf); emit(0xF9); return; }
  if (a.t == T_R && a.r == 7 && b.t == T_I) { emit(0xED); emit(0x57); return; }
  if (a.t == T_R && a.r == 7 && b.t == T_RF) { emit(0xED); emit(0x5F); return; }
  if (b.t == T_R && b.r == 7 && a.t == T_I) { emit(0xED); emit(0x47); return; }
  if (b.t == T_R && b.r == 7 && a.t == T_RF) { emit(0xED); emit(0x4F); return; }
  /* memory with A or a register pair; k = 8 when it is read */
  if (b.t == T_MEM || b.t == T_BCDE) { m = &b; q = &a; k = 8; } else { m = &a; q = &b; k = 0; }
  if (m->t == T_BCDE && q->t == T_R && q->r == 7) { emit(2 | k | m->r << 4); return; }
  if (m->t == T_MEM) {
    if (q->t == T_R && q->r == 7) { emit(0x32 | k); em16(m->v); return; }
    if (q->t == T_RR && q->r < 4) {
      if (q->pf) emit(q->pf);
      if (q->r == 2) emit(0x22 | k); else { emit(0xED); emit(0x43 | k | q->r << 4); }
      em16(m->v); return;
    }
  }
  bad();
}
static void add16(u8 k) {               /* ADD/ADC/SBC HL,rr */
  if (a.r != 2 || b.r > 3 || (k && a.pf)) { bad(); return; }
  if (b.r == 2 ? a.pf != b.pf : b.pf) { bad(); return; }
  if (!k) { if (a.pf) emit(a.pf); emit(9 | b.r << 4); return; }
  if (k == 2) { bad(); return; }
  emit(0xED); emit((k == 1 ? 0x4A : 0x42) | b.r << 4);
}
static void rel(u8 op) {
  u16 v = expr(0), d = v - as_at - 2;
  emit(op);
  if ((u16)(d + 128) > 255 && !undef) { if (as_pass == 2) fail(AE_JR); else undef = 1; }       /* (the first pass goes on to the other errors) */
  emit((u8)d);
}
static void op1(void) { opd(&a); }
static void op2(void) { opd(&a); if (!comma()) { fail(AE_OPER); return; } opd(&b); }
static void data(u8 w) {
  char q; u16 v; char *s;
  do {
    sp(); q = *p; s = p;
    if (q == '"' || q == '\'') {        /* a text, if nothing is calculated with it */
      p++; while (*p && (*p != q || p[1] == q)) { if (*p == q) p++; p++; }
      if (*p) p++;
      sp();
      if (!w && (eol() || *p == ',')) {
        p = s + 1;
        while (*p != q || p[1] == q) { if (!*p || *p == '\r' || *p == '\n') { fail(AE_STR); return; } if (*p == q) p++; emit(*p++); }
        p++; continue;
      }
      p = s;
    }
    v = expr(0);
    if (w) em16(v); else emit(is8(v));
  } while (!err && comma());
}
static void fname(u8 k) {
  char q; sp(); q = *p; as_kind = k;
  if (q == '"' || q == '\'') p++; else q = 0;
  as_file = p; as_filen = 0;
  while (*p && *p != '\r' && *p != '\n' && (q ? *p != q : *p != ' ' && *p != ';')) { p++; as_filen++; }
  if (q) { if (*p == q) p++; else fail(AE_STR); }
  if (!as_filen) fail(AE_SYNTAX);
}
static void instr(u8 i) {
  u8 c = mn[i].c, o = mn[i].o, k;
  u16 v;
  as_kind = c >= C_ORG ? AS_DATA : AS_CODE;
  switch (c) {
  case C_ED: emit(0xED);
  case C_IMP: emit(o); break;
  case C_ALU:
    op1();
    if (comma()) {
      if (a.t == T_RR) { opd(&b); if (b.t != T_RR) bad(); else add16(o); break; }
      if (a.t != T_R || a.r != 7) { bad(); break; }
      op1();
    }
    alu(o); break;
  case C_INC:
    op1();
    if (a.t == T_R) opr(&a, 4 | o, 3);
    else if (a.t == T_RR && a.r < 4) { if (a.pf) emit(a.pf); emit(3 | o << 3 | a.r << 4); }
    else bad();
    break;
  case C_BIT:
    v = expr(0); if (v > 7 && !undef) { fail(AE_BIT); break; }
    o |= (u8)v << 3;
    if (!comma()) { bad(); break; }
  case C_ROT:
    op1(); if (a.t != T_R || (a.pf && a.r != 6)) { bad(); break; }
    if (a.pf) { emit(a.pf); emit(0xCB); emit((u8)a.v); emit(o | 6); } else { emit(0xCB); emit(o | a.r); }
    break;
  case C_LD: op2(); if (!err) ld(); break;
  case C_PP:
    op1(); if (a.t != T_RR || a.r == 3) { bad(); break; }
    if (a.pf) emit(a.pf); emit(o | (a.r == 4 ? 3 : a.r) << 4); break;
  case C_EX:
    op2(); if (err) break;
    if (a.t == T_RR && a.r == 4 && b.t == T_AFX) emit(8);
    else if (a.t == T_RR && b.t == T_RR && a.r + b.r == 3 && a.r && b.r && !a.pf && !b.pf) emit(0xEB);
    else if (a.t == T_SP && b.t == T_RR && b.r == 2) { if (b.pf) emit(b.pf); emit(0xE3); }
    else bad();
    break;
  case C_JP:
    k = cond();
    if (k < 8) { if (!comma()) { bad(); break; } emit(0xC2 | k << 3); em16(expr(0)); break; }
    op1();
    if (a.t == T_IMM || a.t == T_MEM) { if (a.t == T_MEM) { bad(); break; } emit(0xC3); em16(a.v); }
    else if ((a.t == T_R && a.r == 6 && !a.v) || (a.t == T_RR && a.r == 2)) { if (a.pf) emit(a.pf); emit(0xE9); }
    else bad();
    break;
  case C_JR:
    k = cond();
    if (k > 3 && k < 8) { bad(); break; }
    if (k < 8) { if (!comma()) { bad(); break; } rel(0x20 | k << 3); } else rel(0x18);
    break;
  case C_DJ: rel(0x10); break;
  case C_CALL:
    k = cond();
    if (k < 8) { if (!comma()) { bad(); break; } emit(0xC4 | k << 3); } else emit(0xCD);
    em16(expr(0)); break;
  case C_RET: k = eol() ? 8 : cond(); if (k < 8) emit(0xC0 | k << 3); else emit(0xC9); break;
  case C_RST:
    v = expr(0); if (v > 0 && v < 8) v <<= 3;
    if ((v & ~0x38) && !undef) { bad(); break; }
    emit(0xC7 | (u8)v); break;
  case C_IN:
    op1();
    if (!comma()) { if (a.t == T_C) { emit(0xED); emit(0x70); } else bad(); break; }
    opd(&b);
    if (b.t == T_C && !a.pf && (a.t == T_F || (a.t == T_R && a.r != 6))) { emit(0xED); emit(0x40 | (a.t == T_F ? 6 : a.r) << 3); }
    else if (a.t == T_R && a.r == 7 && b.t == T_MEM) { emit(0xDB); emit(is8(b.v)); }
    else bad();
    break;
  case C_OUT:
    op2(); if (err) break;
    if (a.t == T_C && !b.pf && ((b.t == T_R && b.r != 6) || (b.t == T_IMM && !b.v))) { emit(0xED); emit(0x41 | (b.t == T_IMM ? 6 : b.r) << 3); }
    else if (a.t == T_MEM && b.t == T_R && b.r == 7) { emit(0xD3); emit(is8(a.v)); }
    else bad();
    break;
  case C_IM: v = expr(0); if (v > 2) { bad(); break; } emit(0xED); emit(v ? 0x4E + ((u8)v << 3) : 0x46); break;
  case C_EXOS: emit(0xF7); emit(is8(expr(0))); break;
  case C_DB: data(0); break;
  case C_DW: data(1); break;
  case C_ORG: as_kind = AS_ORG; as_val = must(); break;
  case C_DS: as_kind = AS_SPACE; as_val = must(); if (comma()) as_fill = is8(expr(0)); break;
  case C_END: as_kind = AS_END; if (!eol()) as_val = expr(0); break;
  }
}
u8 asm_line(char *s) {
  char *l = 0; u8 n = 0, i, k; char *q;
  p = s; err = undef = 0; as_n = 0; as_kind = AS_NONE; as_at = as_pc; as_val = 0; as_fill = 0; as_ep = s;
  if (eol()) return 0;
  i = p == s ? 255 : find();
  if (p == s) {                         /* first column: a label, unless it is an instruction without ":" */
    i = find();
    if (i != 255) { q = p; while (idc(*q)) q++; if (*q == ':') i = 255; else if (mn[i].c == C_EQU) { return fail(AE_NOLAB), err; } }
    if (i == 255) { q = p; k = dir(); if (*p == ':') k = 0; p = q; if (k) i = 254; }
  } else if (i == 255) { q = p; while (idc(*q)) q++; if (*q == ':' && q != p) i = 253; }
  if (i == 253 || (i == 255 && p == s)) {
    l = p; while (idc(*p)) { p++; n++; if (n > 60) return fail(AE_LABEL), err; }
    if (!n || dig(*l) < 10) { p = l; return fail(n ? AE_LABEL : AE_SYNTAX), err; }
    if (*p == ':') p++;
    if (*l != '.') as_scope++;
    if (!eol()) {
      if (*p == '=') { p++; k = AS_EQU; goto equ; }
      i = find();
      if (i == 255) {
        q = p; k = dir();
        if (k == AS_DEFL) goto equ;
        if (k == AS_MACRO) { if (*l != '.') as_scope--; as_file = l; as_filen = n; goto mac; }
        p = q;
      }
    } else i = 252;
  }
  if (i < NMN) {
    p += wn;
    if (mn[i].c == C_EQU) {
      if (!l) return fail(AE_NOLAB), err;
      k = AS_EQU;
equ:  as_kind = k; as_val = must(); if (k == AS_DEFL && *l != '.') as_scope--;
      if (!err && !eol()) fail(AE_EXTRA);
      if (!err) { i = sym_set(l, n, as_val); if (i) { p = l; fail(i); } }
      return err;
    }
  }
  if (l) { q = p; i = i < NMN ? i : i == 252 ? 252 : 255; n = sym_set(l, n, as_at); if (n) { p = l; fail(n); return err; } p = q; }
  if (i < NMN) instr(i);
  else if (i != 252) {
    k = dir();
    if (k == AS_INCLUDE || k == AS_INCBIN) fname(k);
    else if (!k) { sp(); fail(AE_MNEM); }
    else {
      as_kind = k;
      if (k == AS_DEFL) fail(AE_NOLAB);
      else if (k == AS_REPT || (k == AS_IF && dk < 64)) as_val = must();
      else if (k == AS_IF || k == AS_MACRO) {
        sp(); q = as_file = p; as_filen = 0; while (idc(*p)) { p++; as_filen++; }
        if (!as_filen || dig(*q) < 10 || as_filen > 60) { p = q; fail(AE_LABEL); return err; }
        if (k == AS_IF) as_val = (dk < 128) == (sym_get(q, as_filen, &as_val) != 0);
        else { sp(); if (*p == ',') p++;
mac:      as_kind = AS_MACRO; as_ep = p; return 0; }
      }
    }
  }
  if (!err && !eol()) fail(AE_EXTRA);
  if (err) return err;
  if (as_kind == AS_ORG) as_pc = as_val; else if (as_kind == AS_SPACE) as_pc += as_val; else as_pc += as_n;
  return 0;
}
