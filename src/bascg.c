/* basc: SET, graphics and sound (see basc.h). The variable of this file is in the bank, see bg() */
#include "basc.h"
#ifndef HOST
extern u8 banklk;
#endif
static Bc *b;
#include "basci.h"
typedef struct { cc *n; u8 v; } Ph;
static const Ph vars_[] = { { "BORDER", 27 }, { "VIDEO MODE", 22 }, { "VIDEO COLOR", 23 }, { "VIDEO COLOUR", 23 }, { "VIDEO X", 24 }, { "VIDEO Y", 25 }, { "SPEAKER", 14 }, { "KEY CLICK", 7 },
  { "KEY DELAY", 11 }, { "KEY RATE", 10 }, { "STATUS", 26 }, { "EDITOR VIDEO", 29 }, { "EDITOR KEY", 30 }, { "EDITOR BUFFER", 31 }, { "INTERRUPT STOP", 8 }, { "INTERRUPT KEY", 9 },
  { "INTERRUPT NET", 19 }, { "INTERRUPT CODE", 2 }, { "SOUND BUFFER", 15 }, { "TAPE SOUND", 12 }, { "TAPE LEVEL", 35 }, { "REM1", 36 }, { "REM2", 37 }, { "TIMER", 5 }, { "BIAS", 28 },
  { "FAST SAVE", 33 }, { "NET NUMBER", 18 }, { "NET MACHINE", 21 }, { "SERIAL BAUD", 16 }, { "SERIAL FORMAT", 17 }, { "DEFAULT CHANNEL", 4 } };
static u8 exvar(void) {                 /* the number of an EXOS variable by its name, 0 = none */
  u8 i;
  for (i = 0; i < sizeof(vars_) / sizeof(Ph); i++) if (phr(vars_[i].n)) return vars_[i].v;
  return 0;
}
static void setc(u8 g, u8 c) { if (!g) chc(c); }
static void list(u8 n, u8 fill) {       /* n numbers as bytes; the missing ones: 0 */
  while (n) { obyte(); n--; if (!skip(',')) break; }
  if (n) { if (!fill) er(X_ARGS); by(0x3E); by(n); call(R_oze); }
}
static u8 scroll(u8 g) {
  u8 c = phr("SCROLL UP") ? 'U' : phr("SCROLL DOWN") ? 'D' : 0;
  if (!c) return 0;
  setc(g, 102); esc(c); obyte(); sepa(); obyte(); return 1;
}
static const Ph esc1[] = { { "INK", 'I' | 128 }, { "PAPER", 'P' | 128 }, { "LINE STYLE", '.' | 128 }, { "LINE MODE", 'M' | 128 }, { "BEAM ON", 'S' }, { "BEAM OFF", 's' },   /* on the channel 101 */
  { "CURSOR CHARACTER", '.' | 128 }, { "CURSOR COLOR", 'M' | 128 }, { "CURSOR COLOUR", 'M' | 128 }, { "CURSOR ON", 'S' }, { "CURSOR OFF", 's' } };    /* 102 */
#define ESC2 6
static void set(void) {
  u8 v, g = b->tk == '#';
  if (g) chan(0);
  if (!g && (v = exvar()) != 0) { onoff(); by(0x0E); by(v); call(R_vset); return; }
  if (scroll(g)) return;
  for (v = 0; v < sizeof(esc1) / sizeof(Ph); v++) if (phr(esc1[v].n)) {
    setc(g, v < ESC2 ? 101 : 102); esc(esc1[v].v & 127); if (esc1[v].v & 128) obyte(); return;
  }
  if (kw("PALETTE")) { setc(g, 101); esc('C'); list(8, 1); }
  else if (kw("COLOR") || kw("COLOUR")) { setc(g, 101); esc('c'); list(2, 0); }
  else if (kw("CHARACTER")) { setc(g, 102); esc('K'); list(10, 1); }
  else if (kw("FKEY")) { npush(); skip(','); str(); call(R_fkey); }
  else if (g || b->tk == T_END) er(X_STAT);
  else { num(); call(R_tobc); by(0xC5); need(','); onoff(); by(0xC1); call(R_vset); }
}
/* ---- graphics, sound */
static void plot(void) {
  u8 sp = 0, pa = 0;
  chan(101);
  if (fini()) { esc('s'); return; }
  while (!fini()) {
    if (b->tk == ';' || b->tk == ',') { sp = b->tk == ';' ? 'S' : 's'; esc(sp); next(); continue; }
    sp = pa = 0;
    if (kw("PAINT")) { esc('F'); pa = 1; }
    else if (kw("ELLIPSE")) { two(); call(R_plel); }
    else if (kwc("FORWARD", R_plfw)) ;
    else if (kwc("BACK", R_plba)) ;
    else if (kwc("LEFT", R_plle)) ;
    else if (kwc("RIGHT", R_plri)) ;
    else if (kwc("ANGLE", R_plan)) ;
    else { two(); call(R_plxy); }
    if (b->err) return;
  }
  if (sp) esc(sp); else { if (!pa) esc('S'); esc('s'); }
}
static const Ph snd[] = { { "PITCH", 1 }, { "DURATION", 2 }, { "ENVELOPE", 3 }, { "LEFT", 5 }, { "RIGHT", 6 }, { "STYLE", 7 }, { "SOURCE", 8 }, { "SYNC", 9 }, { "INTERRUPT", 10 } };
static void sound(void) {
  u8 i, v;
  call(R_sndb);
  while (!fini()) {
    for (i = 0; i < 9; i++) if (kw(snd[i].n)) break;
    if (i == 9) { er(X_SYN); return; }
    v = snd[i].v;
    if (v == 10) call(R_sndi);
    else {
      num();
      if (v == 1) call(R_sndp); else if (v == 2) call(R_sndd); else if (v == 9) call(R_sndc); else { by(0x0E); by(v == 3 ? 2 : v); call(R_sndy); }
    }
    if (!skip(',')) break;
  }
  call(R_snds);
}
static void envel(void) {
  u8 i;
  kw("NUMBER"); ncall(R_envb);
  while (skip(';')) {
    if (kw("RELEASE")) { call(R_envr); continue; }
    for (i = 0; i < 4; i++) { num(); if (i < 3) { push(); need(','); } }
    call(R_envp);
  }
  call(R_envs);
}
static void clear(void) {
  if (kw("SCREEN") || fini()) { call(R_cls); return; }
  if (kw("FONT")) { call(R_cfont); return; }
  if (kw("TEXT")) chc(0); else if (kw("GRAPHICS")) chc(101); else if (kw("SOUND")) chc(103);
  else if (kw("ENVELOPE")) { chc(103); lint(0x18); call(R_oby); return; } else { er(X_STAT); return; }
  lint(0x1A); call(R_oby);
}
static void displ(void) {
  if (kw("GRAPHICS")) { call(R_dsgr); return; }
  if (kw("TEXT")) { lint(40); call(R_text); return; }
  {
    need('#'); npush(); need(':'); if (!kw("AT")) er(X_SYN); npush(); if (!kw("FROM")) er(X_SYN); npush(); if (!kw("TO")) er(X_SYN); num();
  }
  call(R_dspl);
}
static void graph(void) {
  u8 m = 1;
  if (kw("HIRES")) ; else if (kw("LORES")) m = 5; else if (kw("ATTRIBUTE")) m = 15;
  if (fini()) lint(4); else num();
  by(0x0E); by(m); call(R_gfx);
}
/* the pointer comes back: the bank of the caller may have been loaded again meanwhile */
Bc *BANKED(bg)(Bc *c, u8 k) {
#ifndef HOST
  banklk = B51;
#endif
  b = c;
  switch (k) {
  case BG_VAR: b->var = exvar(); break;
  case BG_SET: set(); break;
  case BG_PLOT: plot(); break;
  case BG_SOUND: sound(); break;
  case BG_ENV: envel(); break;
  case BG_CLEAR: clear(); break;
  case BG_DISP: displ(); break;
  case BG_GRAPH: graph(); break;
  case BG_SCROLL: if (!scroll(0)) er(X_SYN);
  }
#ifndef HOST
  banklk = B53;
#endif
  return b;
}
