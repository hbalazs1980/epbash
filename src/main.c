/* start-up and the main loop */
#include "sh.h"
static Args pos0;
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
static void dflt(cc *n, cc *v, u8 x) { if (!var_find(n)) { var_set(n, v); if (x) var_find(n)->fl |= VF_X; } }
int main(int argc, char **argv) {
  int i = 1; static char *z[64]; char cwd[80]; u8 leak = 0;
  heap_init(); str_init();
  pos.name = kdup("bash");
  if (setjmp(top)) { int st = status; trap_abort(); con_flush(); return st; }
  fs_getcwd(cwd);
  dflt("HOME", cwd, 1); dflt("PWD", cwd, 1); dflt("PATH", ".", 1);
  dflt("PS1", "$ ", 0); dflt("PS2", "> ", 0); dflt("PS4", "+ ", 0); dflt("IFS", " \t\n", 0); dflt("HOSTTYPE", "z80", 0);
  if (argc > 1 && eq(argv[1], "--leak")) { leak = 1; i++; }
  for (int k = 0; i + k < argc && k < 63; k++) z[k] = argv[i + k];
  if (z[0] && eq(z[0], "-c")) { pos.v = z + 2; for (pos.n = 0; z[1] && z[pos.n + 2]; pos.n++) ; run_string(z[1]); }
  else if (z[0] && eq(z[0], "--pack")) for (int k = 1; z[k]; k++) { run_string(z[k]); heap_sweep(); heap_pack(); }       /* (test) */
  else if (z[0]) { int n = 0; while (z[n + 1]) n++; run_file(z[0], z + 1, n, 0); }
  if (tr_set & 1) { flow = 0; trap_run(0); }
  trap_out(0);
  re_done(0);
  if (leak && heap_temps()) { fd[1] = con; outs("LEAK "); outn(heap_temps()); nl(); }
  con_flush();
  return status;
}
#else
void init_env(void); void ret_back(void);
static Src tt; static u8 started;
void main(void) {
  u8 eof; Node *n; i16 st; Ent *e;
  heap_init(); str_init();
  pos.name = kdup("bash"); pos0 = pos; ptop = &pos0;
  if (setjmp(top)) {                    /* an error or Ctrl-C */
    bank_reset(); ptop = &pos0; ptl = 0;
    st = status; exec_reset(); status = st;
    str_abort(); fs_sweep(); pos = pos0; heap_sweep(); src = 0; arith_reset(); re_done(1); awk_on = 0;
  }
  if (!started) {
    started = 1;
    init_env(); hist_init();
    e = xm(sizeof(Ent)); st = fs_stat("bash.rc", e); xf(e);
    if (!st) run_file("bash.rc", 0, 0, 0);
    ret_back(); flow = 0;
  }
  interactive = 1; src = 0; pos0 = pos;
  src_push(&tt, SRC_TTY, "", 0);
  for (;;) {
    con_flush(); if (con_x) nl();
    n = parse_cmd(&eof);
    if (n) { exec(n); node_free(n); }
    if (flow == FL_EXIT || (eof && !tt.p)) { flow = 0; if (tr_set & 1) trap_run(0); hist_save(); con_flush(); ret_exit(); hal_exit(); }
    flow = 0; pos0 = pos;
    if (re_on) re_done(1); heap_sweep();           /* nothing temporary lives here */
    xf(tt.own); tt.own = 0; tt.p = ""; tt.un = -1;
  }
}
#endif
