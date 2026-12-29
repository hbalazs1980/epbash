/* edit: a small full-screen editor for scripts and notes (the text is in the heap) */
#include "sh.h"
#ifndef HOST
extern u8 ed_on;
#define H 23
#define LM 250
static char **tx; static u16 nl_, cap, cy, tp, left; static u8 cx, ln, dirty, chg; static char *lb, *clip; static char ob[90]; static u8 on; static char *name_, *msg; static char pat[24];
u8 ofn;       /* counts what was put out (mcvd.h too) */
static void of(void) { u8 k = on + 16; if (on) scr_put(ob, on); on = 0; ofn += k; if (ofn < k) con_brk(); }        /* (as in mceds.c) */
static void oc(char c) { if (on >= 88) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 80) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (on > 80) of(); oc(27); oc('I'); oc(n); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 3; } return c; }
static void row(u16 l) {                /* draws a line of the text */
  cc *s; u16 i, n;
  if (l < tp || l >= tp + H) return;
  at(l - tp, 0);
  if (l >= nl_) { ik(5); oc('~'); ik(1); oc(25); of(); return; }
  if (l == cy) { s = lb; n = ln; } else { s = tx[l]; n = strlen(s); }
  for (i = left; i < n && i < left + 79; i++) oc((u8)s[i] < 32 ? ' ' : s[i]);
  if (i < n) { ik(7); oc('>'); ik(1); } else if (i - left < 80) oc(25);
  of();
}
static u8 raw, la;                       /* raw: the file is not text, its bytes are not changed; the last key was ALT and this vowel */
static u8 hint;                         /* the right half of the status line is up to date */
static void bar(void) {
  char t[12]; u8 n = strlen(name_);
  con_brk(); if (keysw) return;           /* more keys are waiting */
  if (n > 14) n = 14;
  at(H, 0); ik(5); os(name_ + strlen(name_) - n); os(dirty || chg ? " * " : "   ");
  ltoa10(cy + 1, t); n += strlen(t); os(t); oc(':'); ltoa10(cx + 1, t); n += strlen(t); os(t); oc('/'); ltoa10(nl_, t); n += strlen(t); os(t);
  for (; n < 26; n++) oc(' ');
  if (msg) { ik(7); os(msg); ik(1); oc(25); msg = 0; hint = 0; }
  else if (!hint) { ik(1); os("^S save ^X quit ^F find ^K cut ^Y paste ^D dup"); oc(25); hint = 1; }
  ik(1);
}
static void shft(u16 y, u8 up) {        /* the lines from y on moved by one: the line y went away (up) or is new */
  u16 o;
  of(); if (y >= tp + H) return;
  if (y < tp || scr_roll((u8)(y - tp), H - 1, up)) for (o = y; o < tp + H; o++) row(o); else row(up ? tp + H - 1 : y);
}
static void draw(void) { u16 i; for (i = 0; i < H; i++) row(tp + i); }
static void fetch(void) { ln = strlen(tx[cy]); memcpy(lb, tx[cy], ln + 1); chg = 0; if (cx > ln) cx = ln; }
static u16 hmax(void) {                 /* the biggest free block of the heap (see util.c) */
  u16 p = HEAP0, m = 0, r = 0, h;
  while (p < HEAP1) { h = *(u16 *)p; if (h & 1) r = 0; else { r += h; if (r > m) m = r; } p += h & 0x7FFE; }
  return m;
}
static u8 room(u16 n) { if (hmax() > 700 + n) return 1; msg = "out of memory"; return 0; }
static void store(void) {               /* the edited line goes back */
  if (!chg) return;
  xf(tx[cy]); lb[ln] = 0; tx[cy] = sdup(lb); chg = 0; dirty = 1;
}
static u8 insl(u16 y, cc *s) {          /* a new line before y */
  char **t; u16 i;
  if (!room(strlen(s))) return 0;
  if (nl_ + 1 >= cap) {
    if (!room(cap * 2 + 200)) return 0;
    t = xm((cap + 64) * 2); memcpy(t, tx, nl_ * 2); xf(tx); tx = t; cap += 64;
  }
  for (i = nl_; i > y; i--) tx[i] = tx[i - 1];
  tx[y] = sdup(s); nl_++;
  return 1;
}
static void dell(u16 y) { xf(tx[y]); nl_--; for (; y < nl_; y++) tx[y] = tx[y + 1]; dirty = 1; }
static void sync(void) {                /* the cursor must be visible */
  u16 l = left, t = tp;
  if (cy < tp) tp = cy + 1 == tp ? (cy > H / 2 ? cy - H / 2 : 0) : cy;
  if (cy >= tp + H) tp = cy - H / 2;
  if (cx < left || cx >= left + 78) left = cx < 60 ? 0 : cx - 40;
  if (l != left || t != tp) draw();
}
static void go(u16 y) { if (y >= nl_) y = nl_ - 1; store(); cy = y; fetch(); }
static u8 save(void) {
  Str *s; u16 i;
  store();
  s = str_open(name_, 1);
  if (!s) { msg = "cannot write the file"; return 0; }
  for (i = 0; i < nl_; i++) { { char *t = raw ? tx[i] : utfout(tx[i]); sputn(s, t, strlen(t)); if (!raw) xf(t); } if (i + 1 < nl_ || *tx[i]) sputc(s, '\n'); }
  str_close(s); dirty = 0; msg = "saved";
  return 1;
}
static void find(u8 again) {
  u8 n = strlen(pat), k; i16 c; u16 y; char *p;
  if (!again) {
    for (n = 0;;) {
      pat[n] = 0; hint = 0; at(H, 0); ik(7); os("Find: "); os(pat); ik(1); oc(25);
      c = key();
      if (c == 13) break; if (c == 27 || c == 3) return;
      if (c == 0xA4 || c == 8) { if (n) n--; } else if (c >= 32 && c < 127 && n < 23) pat[n++] = (char)c;
      else if (c > 0x80 && c < 0xA0) { u8 o = la == (u8)c && n, a = acckey((u8)c, o ? (u8)pat[n - 1] : 0); if (a && (o || n < 23)) { pat[n - o] = (char)a; if (!o) n++; } la = (u8)c; continue; }
      la = 0;
    }
  }
  if (!n) return;
  store();
  for (y = 0, k = cx + 1; y <= nl_; y++, k = 0) {
    u16 z = cy + y; if (z >= nl_) z -= nl_;
    if (k > strlen(tx[z])) continue;
    p = strstr(tx[z] + k, pat);
    if (p) { cx = p - tx[z]; go(z); return; }
  }
  msg = "not found";
}
i16 BANKED(c_edit)(i16 n, char **v) {
  Str *s; char *l; i16 c; u8 i; u16 o;
  if (n < 2) { errs("usage", v[0], "file"); return 2; }
  if (!tty(0) || !tty(1)) return 1;
  raw = la = 0; name_ = v[1]; cap = 64; tx = xm(cap * 2); nl_ = cy = tp = left = 0; cx = dirty = chg = 0; clip = 0; msg = 0;
  s = str_open(name_, 0);
  if (!s && fs_err != 0xCF) { xf(tx); errfs("edit", name_); return 1; }
  if (s) {
    while ((l = sgets_(s)) != 0) {
      if (!raw) { char *t = sdup(l); if (utfin(l)) { raw = 1; strcpy(l, t); for (o = 0; o < nl_; o++) { char *q = utfout(tx[o]); xf(tx[o]); tx[o] = q; } } xf(t); }
      if (strlen(l) >= LM || !insl(nl_, l)) {
        errs("edit", name_, strlen(l) >= LM ? "a line is too long" : "the file is too big, use epvi");
        str_close(s); xf(l); while (nl_) xf(tx[--nl_]); xf(tx); return 1;
      }
      xf(l);
    }
    str_close(s);
  } else msg = "new file";
  basg = extis(name_, ".bas"); if (!nl_) insl(0, "");
  lb = xm(LM + 4); fetch(); on = hint = 0;
  os("\033s\033O"); oc(26); draw();
  for (;;) {
    sync(); bar(); at(cy - tp, cx - left);
    c = key(); o = cy;
    if (c > 0x80 && c < 0xA0) {         /* ALT and a vowel; again: the next one of its letters */
      u8 a;
      if (raw) continue;
      if (la == (u8)c && cx) { a = acckey(la, (u8)lb[cx - 1]); lb[cx - 1] = (char)a; chg = 1; row(cy); continue; }
      a = acckey((u8)c, 0); if (!a) continue;
      la = (u8)c; c = a; goto put;
    }
    la = 0;
    switch (c) {
    case 0xB0: if (cy) go(cy - 1); break;
    case 0xB4: if (cy + 1 < nl_) go(cy + 1); break;
    case 0xB8: if (cx) cx--; else if (cy) { cx = LM; go(cy - 1); } break;
    case 0xBC: if (cx < ln) cx++; else if (cy + 1 < nl_) { cx = 0; go(cy + 1); } break;
    case 0xB1: go(cy > H - 1 ? cy - (H - 1) : 0); break;
    case 0xB5: go(cy + H - 1); break;
    case 0xB2: go(0); break;
    case 0xB6: go(nl_ - 1); break;
    case 0xB9: case 1: cx = 0; break;
    case 0xBD: case 5: cx = ln; break;
    case 0xBA: while (cx && lb[cx - 1] == ' ') cx--; while (cx && lb[cx - 1] != ' ') cx--; break;
    case 0xBE: while (cx < ln && lb[cx] != ' ') cx++; while (cx < ln && lb[cx] == ' ') cx++; break;
    case 13:
      lb[ln] = 0;
      if (!insl(cy + 1, lb + cx)) break;
      for (i = 0; i < cx && lb[i] == ' '; i++) ;                /* (keeps the indentation) */
      ln = cx; chg = 1; store();
      cy++; fetch();
      if (i && i + ln < LM) { memmove(lb + i, lb, ln + 1); memset(lb, ' ', i); ln += i; chg = 1; } else i = 0;
      cx = i; o = cy; dirty = 1;
      row(cy - 1); shft(cy, 0);
      break;
    case 0xA4: case 8:
      if (cx) { cx--; goto del; }
      if (!cy) break;
      o = strlen(tx[cy - 1]);
      if (o + ln >= LM) { msg = "the line would be too long"; break; }
      store(); l = sdup(tx[cy]); dell(cy); cy--; cx = (u8)o; fetch();
      memcpy(lb + ln, l, strlen(l) + 1); ln += strlen(l); xf(l); chg = 1;
      row(cy); if (cy >= tp) shft(cy + 1, 1);
      break;
    case 0xA0: case 4:
      if (c == 4) { store(); insl(cy + 1, tx[cy]); dirty = 1; shft(cy + 1, 0); break; }
      if (cx >= ln) { if (cy + 1 >= nl_) break; if (ln + strlen(tx[cy + 1]) >= LM) break; l = sdup(tx[cy + 1]); dell(cy + 1); memcpy(lb + ln, l, strlen(l) + 1); ln += strlen(l); xf(l); chg = 1; row(cy); shft(cy + 1, 1); break; }
    del:
      for (i = cx; i < ln; i++) lb[i] = lb[i + 1];
      ln--; chg = 1; row(cy); break;
    case 11: case 0xF8:
      store(); xf(clip); clip = sdup(tx[cy]); if (nl_ > 1) { dell(cy); if (cy < nl_) { cx = 0; fetch(); shft(cy, 1); break; } cy--; } else { xf(tx[0]); tx[0] = sdup(""); dirty = 1; }
      cx = 0; fetch(); for (o = cy; o < tp + H; o++) row(o); break;
    case 25: if (clip) { store(); if (insl(cy, clip)) { dirty = 1; cx = 0; fetch(); shft(cy, 0); } } break;
    case 6: case 0xF7: find(0); break;
    case 7: find(1); break;
    case 12: draw(); break;
    case 19: case 0xF2: save(); break;
    case 24: case 27: case 0xFA: case 3:
      if (dirty || chg) {
        hint = 0; at(H, 0); ik(7); os("Save the changes? (y/n, ESC = back)"); ik(1); oc(25); c = lo((u8)key());
        if (c == 'y' || c == 'i') { if (!save()) break; } else if (c != 'n') break;
      }
      goto out;
    default:
      if (c == 9) { c = 2 - (cx & 1); while (c-- && ln < LM - 1) { for (i = ln; i > cx; i--) lb[i] = lb[i - 1]; lb[cx++] = ' '; ln++; } chg = 1; row(cy); break; }
      if (c < 32 || c > 126) break;
    put:
      if (ln >= LM - 1) { msg = "the line is full"; break; }
      if (!chg && !room(LM)) break;
      for (i = ln; i > cx; i--) lb[i] = lb[i - 1];
      lb[cx++] = (char)c; ln++; chg = 1;
      if (cx == ln && cx < left + 79) { at(cy - tp, cx - 1 - left); oc((char)c); of(); } else row(cy);
    }
  }
out:
  xf(lb); xf(clip); while (nl_) xf(tx[--nl_]); xf(tx);
  ik(1); os("\033S\033O"); of(); outs("\033[J"); basg = 0;
  return 0;
}
#endif
