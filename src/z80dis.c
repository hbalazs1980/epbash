/* Z80 disassembler, see z80dis.h. dis() is the one of EPZ80 (exp.c there): keep both the same */
#include "sh.h"
#include "z80dis.h"
char dt[40]; char n_[6], o1[14], o2[14]; static u8 px, dsp, bt[4], L;
static cc r_[] = "BCDEHL.A", rp_[] = "BC\0DE\0HL\0SP\0AF", cc_[] = "NZ\0Z\0\0NC\0C\0\0PO\0PE\0P\0\0M\0";
static cc alu[] = "ADD\0ADC\0SUB\0SBC\0AND\0XOR\0OR\0\0CP\0", rot[] = "RLC\0RRC\0RL\0\0RR\0\0SLA\0SRA\0SLL\0SRL\0", im1[] = "RLCA\0RRCA\0RLA\0\0RRA\0\0DAA\0\0CPL\0\0SCF\0\0CCF\0", blk[] = "LDI\0\0CPI\0\0INI\0\0OUTI\0LDD\0\0CPD\0\0IND\0\0OUTD\0LDIR\0CPIR\0INIR\0OTIR\0LDDR\0CPDR\0INDR\0OTDR";
static char *hx(char *p, u16 v, u8 n) { u8 d; while (n--) { d = (u8)(v >> (n * 4)) & 15; *p++ = d < 10 ? d + 48 : d + 55; } *p = 0; return p; }
static void num8(char *o, u8 v) { o = hx(o, v, 2); *o++ = 'h'; *o = 0; }
static void n16(char *o, u16 v) { o = hx(o, v, 4); *o++ = 'h'; *o = 0; }
static void paren(char *o) { u8 n = strlen(o); o[n + 1] = 0; for (; n; n--) o[n] = o[n - 1]; o[0] = '('; strcat(o, ")"); }
static u8 nx(void) { return bt[L++]; }
static u16 nw(void) { u8 l = nx(); return l | (u16)nx() << 8; }
static void ixn(char *o) { o[0] = 'I'; o[1] = px == 0xDD ? 'X' : 'Y'; o[2] = 0; }
static void reg(char *o, u8 r, u8 mix) {        /* mix: there is an (IX+d) in the instruction: H, L stay */
  if (r == 6) {
    if (!px) { strcpy(o, "(HL)"); return; }
    ixn(o); o[2] = dsp & 128 ? '-' : '+'; num8(o + 3, dsp & 128 ? -dsp : dsp); paren(o); return;
  }
  o[0] = r_[r]; o[1] = 0;
  if (px && !mix && (r == 4 || r == 5)) { ixn(o); o[2] = r_[r]; o[3] = 0; }
}
static void rp(char *o, u8 p) { if (p == 2 && px) ixn(o); else strcpy(o, rp_ + 3 * p); }
static void nm(cc *s) { strcpy(n_, s); }
u8 dis(u16 pc) {
  u8 op, x, y, z, p, q, i; px = 0; L = 0; o1[0] = o2[0] = 0;
  for (i = 0; i < 4; i++) bt[i] = v_rd(pc + i);
  op = nx();
  if (op == 0xDD || op == 0xFD) { px = op; op = nx(); if (op == 0xDD || op == 0xFD || op == 0xED) { nm("NOP"); L = 1; goto end; } }
  if (op == 0xCB) {
    if (px) dsp = nx();
    op = nx(); y = op >> 3 & 7; x = op >> 6;
    if (!x) { nm(rot + 4 * y); reg(o1, px ? 6 : op & 7, 0); } else { nm(x == 1 ? "BIT" : x == 2 ? "RES" : "SET"); o1[0] = 48 + y; o1[1] = 0; reg(o2, px ? 6 : op & 7, 0); }
    goto end;
  }
  if (op == 0xED) {
    op = nx(); x = op >> 6; y = op >> 3 & 7; z = op & 7; p = y >> 1;
    if (x == 1) switch (z) {
      case 0: nm("IN"); reg(o1, y, 0); if (y == 6) strcpy(o1, "F"); strcpy(o2, "(C)"); break;
      case 1: nm("OUT"); strcpy(o1, "(C)"); reg(o2, y, 0); if (y == 6) strcpy(o2, "0"); break;
      case 2: nm(y & 1 ? "ADC" : "SBC"); strcpy(o1, "HL"); rp(o2, p); break;
      case 3: { char *a = y & 1 ? o1 : o2, *b = y & 1 ? o2 : o1; nm("LD"); rp(a, p); n16(b, nw()); paren(b); break; }
      case 4: nm("NEG"); break;
      case 5: nm(y == 1 ? "RETI" : "RETN"); break;
      case 6: nm("IM"); strcpy(o1, y < 2 ? "0" : y == 2 ? "1" : "2"); break;
      case 7: if (y > 5) nm("NOP"); else if (y > 3) nm(y == 4 ? "RRD" : "RLD"); else { nm("LD"); strcpy(y < 2 ? o1 : o2, y & 1 ? "R" : "I"); strcpy(y < 2 ? o2 : o1, "A"); }
    }
    else if (x == 2 && z < 4 && y > 3) nm(blk + 5 * ((y - 4) * 4 + z)); else nm("NOP");
    goto end;
  }
  x = op >> 6; y = op >> 3 & 7; z = op & 7; p = y >> 1; q = y & 1;
  if (px && ((x == 1 && (y == 6 || z == 6) && op != 0x76) || (x == 2 && z == 6) || (!x && y == 6 && z > 3 && z < 7))) dsp = nx();
  if (!x) switch (z) {
    case 0:
      if (!y) nm("NOP"); else if (y == 1) { nm("EX"); strcpy(o1, "AF"); strcpy(o2, "AF'"); }
      else { nm(y == 2 ? "DJNZ" : "JR"); i = nx(); n16(y > 3 ? o2 : o1, pc + L + (signed char)i); if (y > 3) strcpy(o1, cc_ + 3 * (y - 4)); }
      break;
    case 1: if (q) { nm("ADD"); rp(o1, 2); rp(o2, p); } else { nm("LD"); rp(o1, p); n16(o2, nw()); } break;
    case 2: { char *a = q ? o1 : o2, *b = q ? o2 : o1; nm("LD"); if (p < 2) { strcpy(a, "A"); rp(b, p); } else { if (p == 2) rp(a, 2); else strcpy(a, "A"); n16(b, nw()); } paren(b); break; }
    case 3: nm(q ? "DEC" : "INC"); rp(o1, p); break;
    case 4: case 5: nm(z == 4 ? "INC" : "DEC"); reg(o1, y, 0); break;
    case 6: nm("LD"); reg(o1, y, 0); num8(o2, nx()); break;
    case 7: nm(im1 + 5 * y);
  } else if (x == 1) {
    if (op == 0x76) nm("HALT"); else { i = y == 6 || z == 6; nm("LD"); reg(o1, y, i); reg(o2, z, i); }
  } else if (x == 2) {
    nm(alu + 4 * y); if (y < 2 || y == 3) { strcpy(o1, "A"); reg(o2, z, 0); } else reg(o1, z, 0);
  } else switch (z) {
    case 0: nm("RET"); strcpy(o1, cc_ + 3 * y); break;
    case 1: if (!q) { nm("POP"); rp(o1, p == 3 ? 4 : p); } else if (!p) nm("RET"); else if (p == 1) nm("EXX"); else if (p == 2) { nm("JP"); rp(o1, 2); paren(o1); } else { nm("LD"); strcpy(o1, "SP"); rp(o2, 2); } break;
    case 2: nm("JP"); strcpy(o1, cc_ + 3 * y); n16(o2, nw()); break;
    case 3: switch (y) {
      case 0: nm("JP"); n16(o1, nw()); break;
      case 2: nm("OUT"); num8(o1, nx()); paren(o1); strcpy(o2, "A"); break;
      case 3: nm("IN"); strcpy(o1, "A"); num8(o2, nx()); paren(o2); break;
      case 4: nm("EX"); strcpy(o1, "(SP)"); rp(o2, 2); break;
      case 5: nm("EX"); strcpy(o1, "DE"); strcpy(o2, "HL"); break;
      default: nm(y == 6 ? "DI" : "EI");
    } break;
    case 4: nm("CALL"); strcpy(o1, cc_ + 3 * y); n16(o2, nw()); break;
    case 5: if (!q) { nm("PUSH"); rp(o1, p == 3 ? 4 : p); } else { nm("CALL"); n16(o1, nw()); } break;
    case 6: i = nx(); nm(alu + 4 * y); if (y < 2 || y == 3) { strcpy(o1, "A"); num8(o2, i); } else num8(o1, i); break;
    case 7: if (y == 6) { nm("EXOS"); num8(o1, nx()); } else { nm("RST"); num8(o1, y << 3); }
  }
end:
  strcpy(dt, n_); if (o1[0]) { for (i = strlen(dt); i < 5; i++) dt[i] = ' '; dt[5] = 0; strcat(dt, o1); if (o2[0]) { strcat(dt, ","); strcat(dt, o2); } }
  return L;
}
/* what the assembler would write with other bytes: undocumented twins, prefixes without effect */
u8 dis_ok(u8 *b, u8 n) {
  u8 op = b[0], x = b[1];
  if (op == 0xDD || op == 0xFD) {
    if (n < 2) return 0;
    if (x == 0xCB) return (b[3] & 7) == 6;
    return strchr(o1, 'I') || strchr(o2, 'I');
  }
  if (op != 0xED) return 1;
  if (n_[0] == 'N') return x == 0x44;   /* NEG, NOP */
  if (n_[0] == 'R' && n_[1] == 'E') return x == 0x45 || x == 0x4D;
  if (n_[0] == 'I' && n_[1] == 'M') return x == 0x46 || x == 0x56 || x == 0x5E;
  return x != 0x63 && x != 0x6B;
}
