/* text services: escapes, printf, dates, the prompt */
#include "sh.h"
/* ---- text services ------------------------------------------------ */
u8 esc_stop;
char *BANKED(esc_text)(cc *s, u8 mode) {
  Sb b; char c; u8 v, k;
  sb_init(&b);
  while ((c = *s++) != 0) {
    if (c != '\\' || !*s) { sb_c(&b, c); continue; }
    c = *s++;
    switch (c) {
    case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break;
    case 'a': c = 7; break; case 'b': c = 8; break; case 'e': case 'E': c = 27; break;
    case 'f': c = 12; break; case 'v': c = 11; break; case '\\': break;
    case 'c': if (!mode) { esc_stop = 1; return sb_done(&b); } sb_c(&b, '\\'); break;
    case 'x':
      for (v = k = 0; k < 2 && (isdg((u8)*s) || ((*s | 32) >= 'a' && (*s | 32) <= 'f')); k++, s++) v = (v << 4) + (isdg((u8)*s) ? *s - '0' : (*s | 32) - 'a' + 10);
      if (!k) sb_s(&b, "\\x"); else if (v) sb_c(&b, (char)v);
      continue;
    case '"': case '\'': case '?': if (mode) break; /* fall through */
    default:
      if (c >= '0' && c <= '7' && (mode || c == '0')) {
        if (!mode) { v = 0; k = 0; } else { v = c - '0'; k = 1; }
        for (; k < 3 && *s >= '0' && *s <= '7'; k++) v = (v << 3) + (*s++ - '0');
        if (v) sb_c(&b, (char)v);
        continue;
      }
      sb_c(&b, '\\');
    }
    sb_c(&b, c);
  }
  return sb_done(&b);
}
static void numfmt(Sb *b, u32 u, u8 base, u8 upc) {
  char t[12]; u8 i = 0, d;
  do { d = (u8)(u % base); u /= base; t[i++] = d < 10 ? '0' + d : (upc ? 'A' : 'a') + d - 10; } while (u);
  while (i) sb_c(b, t[--i]);
}
char *BANKED(fmt_printf)(cc *f, char **av, i16 n) {
  Sb b, x; cc *p; i16 used, w, pr, l; u8 left, zero, plus, alt, spc; char *t, *a; char c; i32 val; cc *q;
  sb_init(&b); status = 0; esc_stop = 0;
  t = xm(strlen(f) + 1); strcpy(t, f);
  do {
    used = 0;
    for (p = t; *p; p++) {
      if (*p == '\\' && p[1]) {         /* one escape */
        char e[6]; u8 k = 2;
        e[0] = '\\'; e[1] = p[1];
        if (isdg((u8)p[1])) while (k < 4 && p[k] >= '0' && p[k] <= '7') { e[k] = p[k]; k++; }
        else if (p[1] == 'x') while (k < 4 && (isdg((u8)p[k]) || ((p[k] | 32) >= 'a' && (p[k] | 32) <= 'f'))) { e[k] = p[k]; k++; }
        e[k] = 0; a = sdup(e); { char *g = esc_text(a, 1); sb_s(&b, g); xf(g); } xf(a);
        p += k - 1; continue;
      }
      if (*p != '%') { sb_c(&b, *p); continue; }
      if (p[1] == '%') { sb_c(&b, '%'); p++; continue; }
      left = zero = plus = alt = spc = 0; w = 0; pr = -1;
      for (p++; ; p++) { if (*p == '-') left = 1; else if (*p == '0') zero = 1; else if (*p == '+') plus = 1; else if (*p == ' ') spc = 1; else if (*p == '#') alt = 1; else break; }
      if (*p == '*') { p++; used++; w = n ? (i16)atol_(*av++) : 0; if (n) n--; if (w < 0) { left = 1; w = -w; } } else while (isdg((u8)*p)) w = w * 10 + (*p++ - '0');
      if (*p == '.') { p++; pr = 0; if (*p == '*') { p++; used++; pr = n ? (i16)atol_(*av++) : 0; if (n) n--; } else while (isdg((u8)*p)) pr = pr * 10 + (*p++ - '0'); }
      while (*p == 'l' || *p == 'h') p++;
      c = *p;
      a = 0; if (n) { a = *av++; n--; }
      used++;
      sb_init(&x);
      if (c == '(' ) {                  /* %(fmt)T */
        Sb d; sb_init(&d); for (p++; *p && *p != ')'; p++) sb_c(&d, *p);
        if (*p) p++;
        a = sb_done(&d); date_text(a, &x, 0, 0xFFFF); xf(a);
      } else if (c == 's') { q = a ? a : ""; for (l = 0; *q && (pr < 0 || l < pr); l++) sb_c(&x, *q++); }
      else if (c == 'b') { char *g = esc_text(a ? a : "", 0); sb_s(&x, g); xf(g); }
      else if (c == 'q') { q = a ? a : ""; if (!*q) sb_s(&x, "''"); for (; *q; q++) { if (!isid((u8)*q) && !strchr("./-:=+,%@", *q)) sb_c(&x, '\\'); sb_c(&x, *q); } }
      else if (c == 'c') { if (a && *a) sb_c(&x, *a); }
      else if (c && strchr("diuxXo", c)) {
        if (a && (*a == '\'' || *a == '"')) val = (u8)a[1];
        else if (!a || !*a) val = 0;
        else {
          q = a; if (*q == '-' || *q == '+') q++;
          if (*q == '0' && q[1]) { char *g = sdup(a); val = 0; for (l = 0; q[l]; l++) if (!isdg((u8)q[l]) && !isal((u8)q[l])) break; if (!q[l]) val = arith(g); xf(g); }
          else { val = atol_(a); while (isdg((u8)*q)) q++; if (*q) { errs("printf", a, "invalid number"); status = 2; } }
        }
        if ((c == 'd' || c == 'i')) { if (val < 0) { sb_c(&x, '-'); val = -val; } else if (plus) sb_c(&x, '+'); else if (spc) sb_c(&x, ' '); }
        else if (alt && val && c != 'u') { sb_c(&x, '0'); if (c != 'o') sb_c(&x, c); }
        { Sb d; u16 s0 = x.n; sb_init(&d);
          numfmt(&d, (u32)val, c == 'o' ? 8 : (c | 32) == 'x' ? 16 : 10, c == 'X');
          for (l = d.n; l < pr; l++) sb_c(&x, '0');
          if (zero && !left && pr < 0) for (l = d.n + s0; l < w; l++) sb_c(&x, '0');
          a = sb_done(&d); sb_s(&x, a); xf(a); }
      } else { errs("printf", 0, "invalid format character"); status = 2; if (!c) p--; }
      l = x.n; a = sb_done(&x);
      if (!left) for (; l < w; l++) sb_c(&b, ' ');
      sb_s(&b, a); xf(a);
      if (left) for (; l < w; l++) sb_c(&b, ' ');
      if (esc_stop) goto out;
    }
  } while (n > 0 && used);
out:
  xf(t);
  return sb_done(&b);
}
static cc mons[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
static cc days[] = "SunMonTueWedThuFriSat";
static void p2(Sb *b, u8 v) { sb_c(b, '0' + v / 10); sb_c(b, '0' + v % 10); }
static u16 yday(u8 *t) { static const u16 cum[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 }; u16 d = cum[(t[4] - 1) % 12] + t[3]; if (t[4] > 2 && !(t[5] & 3)) d++; return d; }
static u8 wday(u8 *t) { u16 d = yday(t) + (u16)t[5] * 365 + ((t[5] + 3) >> 2); return (d + 1) % 7; }     /* 1980-01-01 = Tuesday */
/* date 0xFFFF: now, else a FAT time stamp */
void BANKED(date_text)(cc *f, Sb *b, u16 time, u16 date) {
  u8 t[6]; u8 i;
  if (date == 0xFFFF) hal_time(t);
  else { t[0] = (time & 31) << 1; t[1] = (time >> 5) & 63; t[2] = time >> 11; t[3] = date & 31; t[4] = (date >> 5) & 15; t[5] = date >> 9; }
  if (!t[4] || t[4] > 12) t[4] = 1; if (!t[3]) t[3] = 1;
  if (!*f) f = "%H:%M:%S";
  for (; *f; f++) {
    if (*f != '%' || !f[1]) { sb_c(b, *f); continue; }
    f++;
    switch (*f) {
    case 'H': p2(b, t[2]); break; case 'M': p2(b, t[1]); break; case 'S': p2(b, t[0]); break;
    case 'd': p2(b, t[3]); break; case 'm': p2(b, t[4]); break; case 'y': p2(b, (t[5] + 80) % 100); break;
    case 'e': if (t[3] < 10) sb_c(b, ' '); sb_n(b, t[3]); break;
    case 'Y': sb_n(b, 1980 + t[5]); break;
    case 'I': i = t[2] % 12; p2(b, i ? i : 12); break;
    case 'p': sb_s(b, t[2] < 12 ? "AM" : "PM"); break;
    case 'F': date_text("%Y-%m-%d", b, time, date); break;
    case 'D': date_text("%m/%d/%y", b, time, date); break;
    case 'T': date_text("%H:%M:%S", b, time, date); break;
    case 'R': date_text("%H:%M", b, time, date); break;
    case 'c': date_text("%a %b %e %H:%M:%S %Y", b, time, date); break;
    case 'b': case 'h': for (i = 0; i < 3; i++) sb_c(b, mons[(t[4] - 1) * 3 + i]); break;
    case 'a': for (i = 0; i < 3; i++) sb_c(b, days[wday(t) * 3 + i]); break;
    case 'u': i = wday(t); sb_n(b, i ? i : 7); break; case 'w': sb_n(b, wday(t)); break;
    case 'j': { u16 d = yday(t); if (d < 100) sb_c(b, '0'); if (d < 10) sb_c(b, '0'); sb_n(b, d); break; }
    case 's': { u16 d = yday(t) - 1 + (u16)t[5] * 365 + ((t[5] + 3) >> 2); sb_n(b, 315532800L + (i32)d * 86400L + t[2] * 3600L + t[1] * 60 + t[0]); break; }
    case 'n': sb_c(b, '\n'); break; case '%': sb_c(b, '%'); break;
    default: sb_c(b, '%'); sb_c(b, *f);
    }
  }
}
char *BANKED(prompt_text)(cc *ps) {
  Sb b; char *e, *t; char c;
  sb_init(&b); t = xm(80);
  while ((c = *ps++) != 0) {
    if (c != '\\' || !*ps) { sb_c(&b, c); continue; }
    c = *ps++;
    switch (c) {
    case 'w': case 'W': {
      u16 l; cc *h = vgets("HOME");
      fs_getcwd(t); l = strlen(h);
      if (c == 'W') sb_s(&b, eq(t, h) ? "~" : basen(t));
      else if (l > 3 && !strncmp(t, h, l) && (!t[l] || t[l] == '/')) { sb_c(&b, '~'); sb_s(&b, t + l); }
      else sb_s(&b, t);
      break; }
    case 'u': e = (char *)vgets("USER"); sb_s(&b, *e ? e : "ep"); break;
    case 'h': case 'H': sb_s(&b, vgets("HOSTNAME")); break;
    case 's': sb_s(&b, "bash"); break;
    case 't': date_text("%T", &b, 0, 0xFFFF); break;
    case 'A': date_text("%R", &b, 0, 0xFFFF); break;
    case 'd': date_text("%a %b %d", &b, 0, 0xFFFF); break;
    case 'v': sb_s(&b, "1.0"); break;
    case '$': sb_c(&b, '$'); break;
    case 'n': sb_c(&b, '\n'); break;
    case 'e': sb_c(&b, 27); break;
    case '[': case ']': break;
    case '\\': sb_c(&b, '\\'); break;
    default: sb_c(&b, '\\'); sb_c(&b, c);
    }
  }
  xf(t);
  t = sb_done(&b);
  e = expand1(t, X_HERE); xf(t);
  return e;
}
