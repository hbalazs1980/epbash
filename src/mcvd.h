/* output and dialogs of mcview (mcv2.c) and sheet (sheetu.c): each has its own copy, in its bank */
#define ob mc_ob
extern u8 banklk;
extern u8 ofn; static Mv *w; static u8 on, li;
static void of(void) { u8 k = on + 16; if (on) scr_put(ob, on); on = 0; ofn += k; if (ofn < k) con_brk(); }        /* (as in mceds.c) */
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static void op(cc *s, u8 n) { for (; n && *s; n--) oc(*s++); for (; n; n--) oc(' '); }
static void pal(cc *c) { u8 i; of(); oc(27); oc('C'); for (i = 0; i < 8; i++) oc(c[i]); of(); }
static i16 key(void) { i16 c; of(); if (intr) { intr = 0; return 0xFA; } ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 0xFA; } return c; }

/* ---- dialogs: a line to type in, choices, buttons --------------------- */
static u8 bx, by_, bw, sv;
static void bar(u8 y, char a, char b) { at(y, bx); ik(5); oc(a); rep(B_H, bw - 2); oc(b); }
static void box(u8 wd, u8 h, cc *t) {
  u8 i, n = strlen(t); bw = wd; bx = (80 - wd) >> 1; by_ = ((24 - h) >> 1) - 1; sv = w->ss && !scr_sav(w->ss, 0) ? 1 : 0; li = 0;
  bar(by_, B_TL, B_TR); at(by_, bx + ((wd - n - 2) >> 1)); oc(' '); os(t); oc(' ');
  for (i = 1; i < h - 1; i++) { at(by_ + i, bx); oc(B_V); rep(' ', wd - 2); oc(B_V); }
  bar(by_ + h - 1, B_BL, B_BR); of();
}
static void shut(void) { of(); if (sv) scr_sav(w->ss, 1); else w->all = 1; li = 0; con_brk(); }
static void btns(cc *b, u8 y, u8 f) { cc *p; u8 n = 0, i = 0; for (p = b; *p; p += strlen(p) + 1) n += strlen(p) + 5; at(by_ + y, bx + ((bw + 1 - n) >> 1)); for (p = b; *p; p += strlen(p) + 1, i++) { ik(i == f ? 1 : 5); os(!i ? "[< " : "[ "); os(p); os(!i ? " >]" : " ]"); ik(5); oc(' '); } }
static u8 say(cc *t, cc *a, cc *b) {    /* the number of the button, 255: ESC */
  u8 n = strlen(a) + 4, f = 0, k = 0; cc *p; i16 c; if (n < 30) n = 30;
  for (p = b; *p; p += strlen(p) + 1) k++;
  box(n, 5, t); at(by_ + 1, bx + ((n - strlen(a)) >> 1)); os(a); bar(by_ + 2, B_L, B_R);
  for (;;) {
    btns(b, 3, f); c = key();
    if (c == 27 || c == 0xFA) { f = 255; break; } if (c == 13) break;
    if (c == 9 || c == 0xBC || c == 0xB4) f = f + 1 < k ? f + 1 : 0; else if (c == 0xB8 || c == 0xB0) f = f ? f - 1 : k - 1;
    else for (k = 0, p = b; *p; p += strlen(p) + 1, k++) if (up((u8)c) == (u8)*p) { f = k; shut(); return f; }
  }
  shut(); return f;
}
static cc dis[] = "Dismiss\0", okc[] = "OK\0Cancel\0", ync[] = "Yes\0No\0Cancel\0", yn[] = "Yes\0No\0";
static void oops(void) { char *t = xm(66); fs_errstr(fs_err, t); t[60] = 0; say("Error", t, dis); xf(t); }
