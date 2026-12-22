# EPBASH developer notes
- C (SDCC 4.2, sdcccall 1) + `src/crt.s`. `tools/link.py` compiles, makes the bank thunks, writes the bank table and appends the banks to BASH.COM.
- Memory: page 0-1 core (0x100-0x7FFF, nearly full: about 100 bytes left; new code goes to a bank), page 2 = code bank (0x8000), page 3 = data, heap HEAP0..HEAP1, stack.
  Fixed buffers for EXDOS (FCBs, paths) must be in page 0 (`crt.s`).
- `BANKED(x)` defines a function which others call through a thunk. A string literal of a bank must NOT be passed to a function of another bank
  (use the heap or a core literal like `dot`, `sedtmp`). Core functions are fine.
- Banks are loaded on demand from BASH.COM and dropped when memory is full (128 KB: 3 slots).
- EXDOS file calls: `fish()` (function numbers in hal.c). Transfers only work through page 1, hence `fseg`.
- Must compile with SDCC 4.2 to 4.6 (Balázs has 4.6.0 on Manjaro). 4.6.0 dies with an internal error (validateLink, SDCCicode.c) on `e->name + k - 4` when name is an array in a struct: write `&e->name[k - 4]`.
- mc draws straight into the video memory (`src/scrn.c`, bank 10; same bank as the editor): EXOS needs 2 ms per character. `scr_find` prints a
  letter in every line through EXOS and looks for them in the bitmap (EXOS scrolling rotates the lines); if one is missing everything goes through EXOS as before.
  The character set (segment FFh, 3480h, 9 * 128 bytes) is copied to BB80h of bank 10, so that bank must end before it. Colour = bits 0 and 7 of every byte.
- The inline strchr of SDCC 4.2 is broken: sh.h maps it to `schr`.
- Heap: next fit; blocks without `xkeep` are swept at every prompt and after an abort (`sh_abort` = longjmp to main).
- Tests: `build_host.sh`, `python3 test/diff.py test/cases/*.txt`; emulator: `python3 test/epdiff.py 128|1600 test/cases/lang.txt 1 24` (EPHX = runner built
  from test/ephx.cpp against the ep128emu libraries, ROMS = its ROM directory). Expected differences: lang #51 (/etc), tools #22 (xxd), #24 (clock), #27 ($0 name), #28 (too slow).
- Coming back from programs: `src/ret.s` = relocatable EXOS system extension (module type 7) appended to BASH.COM by link.py (relocatable words
  are stored low byte first in the bit stream), `src/ret.c` (bank 8) installs, arms and fills it. The store holds: armed, back, EXDOS commands (CD, drive, LOAD),
  then shell text (declare -p, alias, cd, `mc -R ...`). Action code 2 "BASIC" / 1 = come back; code 8 (program start) sets RST_ADDR to a stub at 0x60 for RESET.
- README.md must keep the full feature list; the start line shows build number + git id. Release: commit, build.sh, mkdisk.sh, tests, bundle.
