/* asm: the assembler of the shell. One line -> bytes is the common core z80asm.c, macros and conditions are z80mac.c (both also in the tutor
   EPZ80); here are the labels, the output, the listing. The files, the messages and the command itself are in asmo.c, in another bank.
   The variables of these three files are in this bank (--dataseg in tools/link.py): the bank must stay in the memory while asm works (banklk),
   and nothing here may be given to far_rd/far_wr or to another bank. */
#include "asmi.h"
#ifndef HOST
#include "hal.h"
extern u8 banklk;
#endif
#define HAVE_U8
#include "z80mac.h"
#define NMAX 31
static AsmC *C;
static u8 full, beg, own, l7; static u16 end; /* own: the program opens a channel itself (EXOS 1) */
static Str *hs, *ho; static u8 lst;     /* (C->hs, ho, there is a listing) */
#define ntb hs->nseg
#define tb_ hs->segs
static u16 *hsh, stp, room, mroom, sd; static char *tmem, *rec, *mm;     /* sd: the last label that this pass has made; mm: the macros without a segment */
static u16 fp, org0; static u8 hh;
char mac_lb[MAC_LEN + 2], mac_tb[MAC_LEN + 2];
static char *cur;                       /* the line of the source, until it is in the listing */

/* ---- the labels: in RAM segments, or on the heap when there is none */
static void tio(u16 a, u8 n, u8 w) {
  char *m;
  if (ntb) { u8 g = tb_[a >> 14]; a &= 0x3FFF; if (w) far_wr(g, a, rec, n); else far_rd(g, a, rec, n); return; }
  m = tmem + a; if (w) memcpy(m, rec, n); else memcpy(rec, m, n);
}
#define trd(a, n) tio(a, n, 0)
#define twr(a, n) tio(a, n, 1)
static u16 look(char *n, u8 l, u16 sc) {       /* the address + 1, its record in rec; 0 = none */
  u8 h = l, i; u16 a;
  if (*n != '.') sc = 0;
  h += (u8)(sc >> 4) + (u8)sc;
  for (i = 0; i < l; i++) h = (u8)(h << 1 | h >> 7) ^ up(n[i]);
  *(u16 *)(rec + 2) = sc; hh = h;
  for (a = hsh[h]; a; a = *(u16 *)rec) {
    trd(a - 1, SHEAD);
    if ((u8)rec[6] != l || *(u16 *)(rec + 2) != sc) continue;
    trd(a - 1, SHEAD + l);
    for (i = 0; i < l; i++) if (up(rec[SHEAD + i]) != up(n[i])) break;
    if (i == l) return a;
  }
  return 0;
}
u8 sym_get(char *n, u8 l, u16 *v) {
  u16 a = look(n, l, as_scope); u8 d;
  if (*n == '.') for (d = mac_dep; !a && d; ) a = look(n, l, mac_scope(--d));
  if (!a || (as_kind == AS_IF && as_pass == 2 && a > sd)) return 0;
  *v = *(u16 *)(rec + 4); return 1;
}
u8 sym_set(char *n, u8 l, u16 v) {
  u16 a = look(n, l, as_scope);
  if (a) {
    if (as_pass == 1 && as_kind != AS_DEFL) return AE_DUP;
    if (a > sd) sd = a;
    if (*(u16 *)(rec + 4) != v) { *(u16 *)(rec + 4) = v; twr(a - 1, SHEAD); }
    return AE_OK;
  }
  if (l > NMAX) return AE_LABEL;
#ifndef HOST
  if (ntb) {
    if ((stp & 0x3FFF) + SHEAD + NMAX > 0x4000) {
      if ((stp & 0x3FFF) + SHEAD <= 0x4000) { memset(rec, 0, SHEAD); twr(stp, SHEAD); }
      if (ntb == NTS || !(tb_[ntb] = (u8)seg_get())) return AE_FULL;
      stp = (u16)ntb++ << 14;
    }
  } else
#endif
  if (stp + SHEAD + l > room) return AE_FULL;
  *(u16 *)rec = hsh[hh]; *(u16 *)(rec + 2) = *n == '.' ? as_scope : 0; *(u16 *)(rec + 4) = v; rec[6] = l; memcpy(rec + SHEAD, n, l);
  twr(stp, SHEAD + l); sd = hsh[hh] = stp + 1; stp += SHEAD + l; if (*n != '!') C->nsym++;
  return AE_OK;
}
/* ---- the texts of the macros: in one segment, or on the heap */
static u8 mseg;
u8 mac_put(u16 at, char *s, u8 n) {
  if (!C->hm) { mroom = asm_room(C); mm = C->mm; if (C->hm->nseg) mseg = C->hm->segs[0]; }
  if (at + n > mroom) return 0;
  if (mm) memcpy(mm + at, s, n); else { memcpy(rec, s, n); far_wr(mseg, at, rec, n); }
  return 1;
}
void mac_get(u16 at, char *to, u8 n) {
  if (at + n > mroom) n = (u8)(mroom - at);
  if (mm) memcpy(to, mm + at, n); else { far_rd(mseg, at, rec, n); memcpy(to, rec, n); }
}
/* ---- output */
static void pw(cc *p, u16 n);
static u8 put(u16 n) {                  /* n bytes are coming for as_at: the place in the file */
  if (!n) return 0;
  if (!beg) { beg = 1; if (as_at < 0x100 && !C->raw) return 43; org0 = fp = C->raw ? as_at : 0x100; }
  if (as_at < fp || full) return 42;
  if ((u16)(as_at + n - 1) < as_at) return 44;
  for (; fp != as_at; fp++) if (as_pass == 2) pw("", 1);
  fp += n; if (!fp) full = 1;           /* (exactly up to FFFFh) */
  return 0;
}
#define STUB 142                        /* (sync.c) */
static u8 pre, wn; static char sv[3];
static void pw(cc *p, u16 n) {          /* to the program */
  for (; n && pre && wn < 3; n--) { sv[wn] = *p++; sputc(ho, wn ? (u8)(end >> (wn == 1 ? 0 : 8)) : 0xC3); wn++; }
  if (n) sputn(ho, p, n);
}
static void list(cc *t) {               /* (the text and the bytes go over on the heap) */
  AsmC *c = C; u8 k = as_kind;
  if (!lst || as_pass == 1) return;
  c->lk = k == AS_NONE ? 0 : k == AS_EQU || k == AS_DEFL ? 2 : k == AS_ORG ? 3 : 1; c->la = c->lk > 1 ? as_val : as_at; c->ln = as_n; c->lm = t != cur;
  memcpy(c->lb, as_out, as_n); asm_list(c, sdup(t));
}
static void lcur(void) { u8 k = as_kind, n = as_n; if (!cur) return; as_kind = AS_NONE; as_n = 0; list(cur); cur = 0; as_kind = k; as_n = n; }     /* a line that makes nothing itself */
static u8 incbin(void) {
  char *q = xm(as_filen + 1); Str *s; u8 r; u16 k;
  memcpy(q, as_file, as_filen); q[as_filen] = 0;
  r = asm_inc(C, q, as_pass); if (r) return r;
  r = put(C->la); s = C->fs;
  if (!r) { as_pc += C->la; if (s) while ((k = sfill(s)) != 0) { pw(s->buf + s->pos, k); s->pos += k; } }
  str_close(s); return r;
}
static u8 work(char *t) {               /* one line without macros */
  u8 e = asm_line(t); u16 k;
  if (e) return e;
  switch (as_kind) {
  case AS_CODE: case AS_DATA:
    if (as_n > 1 && as_out[0] == 0xF7 && as_out[1] == 1 && as_kind == AS_CODE || l7 && as_out[0] == 1) own = 1;
    l7 = as_out[as_n - 1] == 0xF7;
    e = put(as_n); if (!e && as_pass == 2) pw((char *)as_out, as_n); break;
  case AS_SPACE: e = put(as_val); if (!e && as_pass == 2) { char c = (char)as_fill; for (k = as_val; k; k--) pw(&c, 1); } break;
  case AS_INCBIN: e = incbin(); break;
  case AS_INCLUDE: if (mac_dep) return 45;
  }
  if (e) return e;
  if (mac_dep) { lcur(); list(t); } else { list(cur); cur = 0; }
  return 0;
}
u8 mac_do(void) { return intr ? 46 : work(mac_lb); }
void BANKED(asm_init)(AsmC *c) {
  C = c;
#ifndef HOST
  banklk = B32;
#endif
  hsh = c->hsh; rec = c->rec; tmem = c->tmem; hs = c->hs; room = c->room; stp = 0; mm = 0; end = 0; lst = 0;
}
void BANKED(asm_pass)(AsmC *c, u8 n) {
  as_pass = n; as_pc = 0x100; as_scope = 0; sd = 0; mac_start();
  pre = wn = 0;
  if (n == 1) own = l7 = 0;
  else {
    end = fp; ho = c->o; lst = c->ls != 0;
    if (!c->raw && !own && !c->np && c->len < 0x3C00) { pre = 1; if (end < 0x103) end = 0x103; }
    c->pre = pre; c->len = end - org0;
  }
  full = beg = 0; org0 = fp = 0x100;
}
u8 BANKED(asm_feed)(AsmC *c, char *t, u8 n) {     /* n: without the comment when the line is a long one; 255 = still too long */
  u8 e = 0; char *p = t;
  cur = t; c->kind = 0; c->stop = 0; mac_back = 0; mac_in = 0;
  if (n <= MAC_LEN) { memcpy(mac_lb, t, n); mac_lb[n] = 0; e = mac_feed(); p = mac_lb; }
  else if (mac_open || as_dir(t)) e = AE_LONG;
  else { e = work(t); if (e == AE_MNEM) e = AE_LONG; }           /* (past the macros) */
  if (e) {
    as_n = 0; as_kind = AS_NONE;
    c->tx = sdup(p); c->back = mac_back; c->mn = 0; c->stop = mac_dep || e == 46;
    if (mac_in && mac_dep) { c->ml = mac_where(); c->mn = sdup(mac_tb); }
  } else if (as_kind == AS_END) c->kind = 1;
  else if (as_kind == AS_INCLUDE) { c->kind = 2; c->fn = xm(as_filen + 1); memcpy(c->fn, as_file, as_filen); c->fn[as_filen] = 0; }
  lcur(); { u16 z = fp; z -= org0; c->len = z; }          /* (SDCC 4.6.0 makes wrong code of c->len = fp - org0) */
  return e;
}
u8 BANKED(asm_open)(void) { return mac_end(); }
void BANKED(asm_done)(AsmC *c, u8 ok) {
  if (ok && pre && !werr) { while (wn < 3) pw("", 1); asm_stub(ho, end, (u8)sv[0] | (u16)(u8)sv[1] << 8, sv[2]); }
  c->stp = stp;
#ifndef HOST
  banklk = 0;
#endif
}
