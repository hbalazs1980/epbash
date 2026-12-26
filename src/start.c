/* what the shell does once: at its start and at its end */
#include "sh.h"
#ifndef HOST
void init_env(void); void ret_back(void);
void BANKED(once)(u8 end) {
  Ent *e; char *t; i16 st;
  if (end) { flow = 0; if (tr_set & 1) trap_run(0); hist_save(); con_flush(); ret_exit(); hal_exit(); }
  init_env(); hist_init();
  t = sdup("bash.rc"); e = xm(sizeof(Ent)); st = fs_stat(t, e); xf(e);
  if (!st) run_file(t, 0, 0, 0);
  xf(t); ret_back(); flow = 0;
}
#endif
