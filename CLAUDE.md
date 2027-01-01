# EPBASH developer notes
- C (SDCC 4.2, sdcccall 1) + `src/crt.s`. `tools/link.py` compiles, makes the bank thunks, writes the bank table and appends the banks to BASH.COM.
- Memory: page 0-1 core (0x100-0x7FFF, 80 bytes left with SDCC 4.2, 2 KB with 4.6; new code goes to a bank), page 2 = code bank (0x8000), page 3 = data, heap HEAP0..HEAP1, stack.
  Fixed buffers for EXDOS (FCBs, paths) must be in page 0 (`crt.s`).
- `BANKED(x)` defines a function which others call through a thunk. A string literal of a bank must NOT be passed to a function of another bank
  (use the heap or a core literal like `dot`, `sedtmp`). Core functions are fine. `python3 test/bankstr.py` finds such calls: run it after moving a function.
- Banks are loaded on demand from BASH.COM and dropped when memory is full (128 KB: 3 slots, bank 10 = screen, line editor and everyday built-ins is never dropped;
  so a prompt + echo needs only 1, 2, 10 and no disk). A new bank: BANK in link.py, NBK in hal.h, `_banktab/_bankseg/_bankuse` in crt.s, Bn in sh.h.
- longjmp inside a bank must restore `bsp` too (awk.c), and what is used after setjmp must be static.
- EXDOS file calls: `fish()` (function numbers in hal.c). Transfers only work through page 1, hence `fseg`.
- Must compile with SDCC 4.2 to 4.6 (Balázs has 4.6.0 on Manjaro). 4.6.0 dies with an internal error (validateLink, SDCCicode.c) on `e->name + k - 4` when name is an array in a struct: write `&e->name[k - 4]`.
- All console output is drawn into the video memory by `src/scrn.c` (bank 10): EXOS needs 2 ms per character. The core only collects text (`cb` in stream.c) and calls
  `scr_out` (ANSI text) ; mc and edit use `scr_put` (EXOS codes). Lines are found in the LPT (segment FFh, 3910h, 16 bytes per line, address at +4); scrolling rotates those
  addresses. EXOS has its own table of the lines (24 words behind bitmap + 24*80 characters) and cursor (+117 bytes): `scr_sync(1)` puts both right before EXOS prints
  (`:command`), `scr_sync(2)` after it. If any of these is not as expected at the start, everything goes through EXOS (`fast` = 0).
  The character set (segment FFh, 3480h, 9 * 128 bytes) is copied to BB80h of bank 10, so that bank must end before it. Colour = bits 0 and 7 of every byte.
- awk: `awkp.c` parser (bank 3), `awk.c` interpreter (11), `awkn.c` numbers, printf, functions (12, nearly full). Shared names in awk.h. Numbers are decimal {i32, exponent}.
  Tree in an arena, freed at the end. Only one awk at a time (`awk_on`).
- trap.c (bank 7): `tr_set` bits are tested in the core; Ctrl-C with a trap sets `tr_pend`, run at the next command. Associative arrays: `Elem.k` = key, `Elem.i` = order; `arr_ix`
  (assign.c) turns a subscript into an index, a new key waits in `arr_key`.
- The inline strchr of SDCC 4.2 is broken: sh.h maps it to `schr`.
- Heap: next fit; blocks without `xkeep` are swept at every prompt and after an abort (`sh_abort` = longjmp to main).
- v16 cases in the emulator: at most 4 in one run (the archives fill the 720K disk).
- Bank dropping (`bank_load`) needs up to two rounds over all banks; speed: crt.s has heap, Sb, Vec, var_find, span (chtab classes) in assembly, `expand` copies plain words at once.
- Tests: `build_host.sh`, `python3 test/diff.py test/cases/*.txt`; emulator: `python3 test/epdiff.py 128|1600 test/cases/lang.txt 1 24` (also tools, awk, v14, v16; `awk` on the PC = mawk) (EPHX = runner built
  from test/ephx.cpp against the ep128emu libraries, ROMS = its ROM directory). Expected differences: v17 #21 at 128 KB (memory), lang #51 (/etc), tools #22 (xxd), #24 (clock), #27 ($0 name), #28 (too slow before 1.16).
- Coming back from programs: `src/ret.s` = relocatable EXOS system extension (module type 7) appended to BASH.COM by link.py (relocatable words
  are stored low byte first in the bit stream), `src/ret.c` (bank 8) installs, arms and fills it. The store holds: armed, back, EXDOS commands (CD, drive, LOAD),
  then a length, the directory, variables and aliases as bytes (snap_put/snap_get in start.c, no parser: at 128 KB `declare -p` as text took 40 s) and shell text (`mc -R ...`). A bash.rc of only comments, `NAME=value`, `alias n='text'` is done by rcfast() there, too. Action code 2 "BASIC" / 1 = come back; code 8 (program start) sets RST_ADDR to a stub at 0x60 for RESET.
- Typing for a program: `run_prog` (ret.c) puts keys into `feed` of the resident part. At EXOS action code 8 `hookin` redirects the EXOS entry (rst 30h; 28h-37h of page 0; the way back runs below the stack pointer, because the BASIC of a German machine writes 5-6), and `hook`
  answers functions 5 and 9 on channel `fch` until the keys are used up, then restores the entry. IS-BASIC reads channel 0 (`RUN "x"`), EPVI channel 2 (`:e x`). `:bash` in the BASIC = command string BASH.
  Memory reserved with .ds in ret.s is NOT zero after loading.
- Start of EPVI/EPZ80/EPBA (1.19.5): no write of bash.his before them; hist_tail (ed.c) puts the unsaved lines (`hdirty` = their number) behind the state as \001line, ret_back adds them again.
  An LF must stand before them: EPVI takes the text behind "#e " up to the next LF or 0 for its own path. install() throws the banks out only with less than 3 free segments.
  Tried and dropped: code banks that stay in the memory while a program runs. EXOS 24 in a system extension still gives USER segments (only a device gets its own ones, BF79h), so the next program is given the same segments.
- mc: `mc.h`, mc.c (bank 9, 120 bytes left), mc2.c (bank 13: lists, help, F2 menu, find, compare). After a call into mc2 set `li = 0` (the ink is not known).
- view.c (bank 14): `viewer(stream, size, title, hex)`, `viewf(file, hex)`; reads 512-byte blocks of a file or of a S_MEM stream; `row()` = one screen line (word wrap, UTF-8, ANSI inks).
- zip.c (15): inflate. The window is 1 or 2 RAM segments mapped into page 1 (`zcodes`, `crc_` in assembly, self-modifying), a full segment is written straight to the file (`fs_seg`).
  With one segment (128 KB: `seg_force` takes it from a code bank) older parts are read back from the output file (`zcreate` = mode 3 + `fs_keep`) or from bash1.tmp. ZIP directory iterator `znext`
  (short names: `short_`, `uniq_`), `zip_dir` / `zip_get` for mc. tar.c (16): tar, gunzip through `gz`. HOST has a C version of the inner loop.
- mc and ZIP: `Pane.zl` = length of the ZIP's name in `path` (0 = real directory); the current directory is then the directory of the ZIP.
- man.c (16): BASH.MAN = index (names|offset|length|title), empty line, pages; BASHEN.MAN = the same in English, chosen by LANG=EN (the other file if one is missing); made by tools/mkman.py from man/*.txt and man/en/*.txt, which must have the same pages and Hungarian names (`@ names`, first line = title, `#` heading, `  $ ` example). Every built-in needs a page in both. Error messages stay English in both languages (his decision).
- TAB: tab.c (13) collects the names (`kind()` = what a command takes), ed.c inserts, lists and runs the arrow menu.
- Accents: scrn.c puts 18 letters over characters 0-17 of its own copy of the font; scr_out decodes UTF-8 (C3, C5), scr_put takes them as 80h-91h.
- Feature video: test/video (ephv.patch = runner with `rec`, rec.py plays demo.txt, make.py cuts it with captions; demo17.txt = 1.7 from an SD card, needs ephvs = ephv.patch + -DENABLE_SDEXT; EXDOS sees partitions up to 31.7 MB only; paths are for /root/w/vid).
- 1.7: drv.c (17) = drives, df, games, accents; zipw.c (18) = zip (deflate, fixed codes; the output buffer and the code tables are in RAM segment `zos`); trash.c (18); recov.c (14); expr.c (4); u4.c (6).
- xm: blocks of 256 bytes and more are searched from HEAP0 and `rov` goes back there after them, so nothing small lands behind them and they can grow.
- HEAP0 (C640h) is in sh.h, crt.s and tools/link.py: raise all three when link.py says DATA TOO BIG. heap.h = block macros. Strings grow in place (`resize` in util.c). `xm` must set `rov` when it starts again at HEAP0.
- Errors: `sh_abort` in a script ends only the line (`run_top`, recov.c: restores the state, closes files, `sweep` frees what the line left), in commands flagged `| 128` in table.h only the command (`leaf`).
  `sh_die` = everything (Ctrl-C, syntax error). After an error static heap pointers are stale: never free them at the next start (ak_free(1), re_done(1)). `pos_top` after every change of $1 ... outside of functions.
- EXDOS: FISH calls return with DI (crt.s does `ei`, so an asm function must not let SP rise above its arguments). Disk errors come through the hook at IY-3Ah (`erh`). A failed create on an empty drive throws away the
  unwritten FAT of the other drives: `parse` flushes `wdrv` first. FLUSH with B=FFh stops at the first bad drive. Moving a directory to the root writes nonsense into its `..` entry (`toroot` in hal2.c).
- SD card in the emulator: test/mksd.py makes an image with partitions (`mksd.py out.img UTIL:32:dir GAMES-1:32:dir`), EP_SD = image, runner with the SDEXT patch (test/ephx.cpp). A-D floppies, E RAM disk, F: the first partition.
  test/sdrun.py runs a script there and prints its output.
- More tests: fuzz.py (random programs against bash; fuzzmin.py shortens one), leak.py and oom.py with oom_cmds.txt (every command, memory runs out at the n-th allocation, build with oom_build.sh). Their paths are for /tmp/lk and /tmp/fz.
- SDCC 4.6.0 dies in gen.c:1278 on some functions with many live 16/32-bit values: make one static or cut the function (chunk, sizes in zipw.c). Always build a release with 4.6.0 too.
- README.md must keep a short feature list at the top (Balázs: always, current for every release), and the full feature list; the start line shows build number + git id. Release: commit, build.sh, mkdisk.sh, tests, bundle.
- games (games.c): games.lst = header records, then records of 128 bytes (sig EPGAMES3); groups 0 favourites, 1 last started, 2 digits, 3-28 letters; `rowat`/`rowof` turn rows of the screen into records.
  games.usr = own data (F4), games.fav, games.rec; GAMES.DAT = tools/mkgames.py from the ZXDB dump.
- Since 1.24 no binaries in git (his wish: kiadas/ out): commit the sources, ./release.sh makes everything in build/, with only our own files in build/epbash_sdkartya.zip (EPSUITE takes it). adat/ = GAMES.DAT, OLVASS.TXT. UJDONSAGOK.md = what is new in this version, rewrite it for every release.
- 1.8 banks: 2 expand + command table, 16 tar + man + drv, 17 games, 18 zipw + trash + u5 (split join comm fold), 19 pic + play, 20 diff + sync. link.py must not print TOO BIG.
- pic.c: LP_POINTER (FFh:3FF4) is a page 2 address, OR it with C000h for the Nick. The Nick finishes the old LPT first: wait 3 interrupts before freeing it. Interlaced pictures need 3 video segments: FEh is lent (saved, restored).
- play.c: state at a fixed address (BE00h of bank 19, limit 3E00h in link.py), interrupt counter `_icnt` through USR_ISR keeps the tempo when a frame takes too long; at 128 KB `slow()` moves the bank out of the video memory.
  Checked with an own tune only (tools/mktune.py).
- sync must never delete after a read error of the source (fs_readdir: d->first = 3).
- Emulator test disks are 1440 KB. Video of everything since 1.6: test/video/demo112.txt.
- 1.9: banks 21 dsk + bas + loc, 22 bc + cal, 23 bcn (the numbers of bc) + gpic. NBK is 24 (hal.h, the three tables in crt.s), HEAP0 is C6C0h (sh.h, crt.s, tools/link.py): change them together.
- SDCC 4.2 makes wrong code for `pointer + a - b` as an argument with 16-bit a, b (it loses the high byte): compute the offset in a u16 first. The host build does not show it: run test/bcep.py output on the emulator after changes in bcn.c.
- dsk.c reads FAT12/16 images (a boot sector at the beginning, see dk_open for what else) and gives entries to zip.c (flag dk), so mc and unzip work with both.
- bas.c: the saved IS-BASIC format. Header 00 04 length (SAVE) or 00 03 + several (SAVE ALL); lines: length, number, indent, tokens, 0. 60h+n statement, 20h|n name, 40h|n string name, 80h n string, A2h line, C2h integer, C6h BCD number, 02h-1Bh operators.
- locate.db is next to BASH.COM: "EPLOCAT1", then 01h + directory, names. drives() and every probing of a drive must flush `wdrv` first: an empty drive makes EXDOS forget unwritten directory entries.
- bc runs straight from the text (bc_p); after an error bc_p points to a NUL. Compared with the GNU bc: test/bcfuzz.py (host), test/bcep.py (makes a script for the emulator). Difference on purpose: none known except 1&&0.00.
- The clock may be 0 (month 0, day 0) before it is set: clamp what hal_time gives.
- pics/ = pictures for games (F7), go into the SD card package. demo/SAIL.PT3 and HARBOUR.PT3: tools/mktune.py.
- Size a big block by heap_big() (the longest free piece), not by heap_free(): after coming back from a program the free memory is in pieces.
- heap_pack (pack.c) moves variables and aliases down after coming back from a program (ret_back). Only at a point where nothing else points to them. Host test: ./hostbash --pack 'line' 'line' ...; a map of the heap on the emulator: test/heap.py.
- 1.10: NBK is 28 and all banks are used: 24 dskc (writing images, floppy <-> image) + loc, 25 mc3 (mc.ext, F6 with a pattern) + ren (ren, todo), 26 mus (.ym .vtx .stc -> registers of one frame), 27 ayz (.ay) + wav (.wav .epa).
  State of the music banks is at fixed addresses behind the code (BC00h of 26, BE00h of 19, BF40h/BF80h of 27): the limits are in link.py. The data segment is full: no new statics, use the heap.
- far_rd/far_wr map the far segment into page 2, over the bank: their buffer must be on the heap or in the core data, never `__at` in a bank.
- play: viz.c (19) = the graphic views. While one is on nothing may be printed: viz_off() first. After mx_open or wav_play bank 19 may have been loaded again: viz_init().
- .ay code runs natively in its own 64 KB (4 segments), OUT (C),r is patched to RST 8. A sound recording is played with interrupts off, in a loop of counted T states (wav.c); keyboard matrix = port B5h (B6h is the joystick).
- tools/hang.py makes .epa (header of 64 bytes, 4-bit ADPCM); its STEPS/ADJ tables must be the same as in wav.c. hang/MALTA.EPA only goes into the SD card package (too big for the floppy). tools/mkym.py = demo/CSENDES.YM.
- test/mkmus.py DIR makes tunes of every register format with the expected registers; `./hostbash -c 'play FILE'` prints the registers for each frame. Formats were only tested with own tunes.
- 1.11: NBK is 32 (hal.h, the tables in crt.s, sh.h B28..B31, link.py), HEAP0 is C700h (sh.h, crt.s, link.py, test/heap.py), 53 bytes are left for statics, the core ends at 7DE0h. New banks: 28 check, 29 fatc (the FAT), 30 vdiff (mcdiff), 31 saver (its state is at BA00h behind the code, limit in link.py).
- saver.c: while the video segment is in page 1 no core function (nor any helper of the compiler) may be called. con_key counts the idle minutes (SAVER). hal_time and far_rd must get a buffer on the stack or heap, never one inside a bank.
- check only reads. FAT12 with up to 12 FAT sectors in memory; its work segments hang on a Str (hs->segs), so an abort frees them. Tests: test/checkfuzz.py seed..., mcdiff: test/vdfuzz.py seed...
- mcdiff writes both results to mcdiff0.tmp/mcdiff1.tmp first and swaps them then.
- EPVI 1.12 :run: EPVI asks the store of the extension (BASHR) and writes 0,"RUNB",name,0,"<line>G",0 at +4; ret.c (ret_back) keeps the way: `#e` = path of EPVI, `#v` = the line that :epvi runs. ret_exit() leaves the resident part so that :bash works after exit. ret.s answers :bash and :epvi.
- The PDF manual: ./docs.sh (tools/mkdoc.py: docs/kezikonyv.md + the pages of man/ -> HTML -> Chrome). Update docs/kezikonyv.md and the pictures with every release.
- 1.11.1, the disk must never be damaged: EXDOS lets a file be created again, deleted or renamed while an FCB still writes it, and the clusters then belong to two files. So fs_open/unlink/rename/move ask busy() (error FE_OPEN), scratch files try bash0.tmp ... bash9.tmp, fs_sync() (hal2.c) writes and closes everything before a program, BASIC, an EXOS command and the end. A close sets the position in the FCB back to 0: save it. gone() + the check in bank_load(): BASH.COM itself, from which the code banks are read.
- heap_sweep() after every line of the prompt keeps the streams of `exec 3>file` (they are not PERM when they are made).
- The FCB of EXDOS 3.0 has the number of the entry at 22h (1.x: 20h); compare names and the sector (1Dh) only. FISH 18 is refused on partitions over 32 MB (only sector 0), so check follows the files through EXDOS there (fatc.c, `bchain`: FISH 23h, cluster in the FCB).
- FAT tests: test/fatcheck.py (strict checker), test/fatfuzz.py SEED N RAM [stop|full|sd|sd3], test/fatmc.py SEED N RAM (random keys in mc), test/fatscen.py RAM /path/of/EPVI.COM (open files and programs, BASIC, exit, STOP, dsk, trash, BASH.COM itself). sd3 needs a ROM with EXDOS 3.0 + SD card (EP_FLASH of the runner test/ephx.cpp; not in the repo).
- More cases: test/cases/v112.txt (against bash), v112h.txt (REF=host). The core has 9 bytes left with SDCC 4.2 (2 KB with 4.6; since 1.13 only 4.6 is supported).
- 1.12: NBK is 34. 32 asm + z80asm (z80asm.c/.h is the common core with EPZ80: keep it the same there), 33 hexe (hexedit) + edit; sync is in 31. Bank 32 has its variables in the bank (`--dataseg` in link.py):
  `banklk` keeps it in memory while asm works, and nothing in it may be given to far_rd/far_wr or another bank. With banklk and the resident part at 128 KB even bank 10 may be dropped (bank_load).
- asm: labels are in RAM segments. A program without EXOS 1 gets the start part (tools/stub.asm, bytes in sync.c): made with `asm -b tools/stub.asm`, 128 bytes at most, it runs at 0080h.
  `asm -e` sets ASMERR (file, line, message), `asm -E` goes back to the editor with it. EPVI/EPZ80 write "RUNB", "DBUG", "EDIT" into the store (want() in ret.c). At 128 KB EPZ80 (1.7.2 on) uses 0000h-23FFh of the segment of the resident part: that must stay at the top of the segment, with 9 KB free below (link.py checks the size).
- diff.c: a line = 4 bytes (hash) in RAM segments, linear-space Myers with a cost limit. Tests: test/asmtest.py [RAM], test/hexed.py [RAM], test/diffbig.py SEED N [hostbash] [big].
- hexedit opens files with mode 4 (read and write, the length stays) and compares the old bytes before it writes.
- 1.13: the compiler of the releases is SDCC 4.6.0 (4.2 has no room). NBK is 35: bank 34 = dasm + z80dis (variables in the bank, like asm); hl.c (colours of .bas/.asm/.sh, bank 14, word lists hlw.inc from tools/mkhl.py), qv.c (quick view of mc, bank 28, nearly full), bank 9 is full.
- SDCC 4.6.0 may think that a `static` variable keeps its first value although a called function changes it, and drop the end of a loop ("unreachable code", warning 126, shown by link.py): make the variable volatile (dasm.c `low`). The host build does not show it: always compare the machine with the PC (test/dasmep.py).
- dasm: z80dis.c comes from EPZ80 (exp.c). The first line `;dasm NAME` tells asm to add no start part; `; dasm` (with a space) = the start part of asm was left out. A label inside an instruction is `EQU $-n`.
- `asm -e` also writes all shown errors to errors.err beside the source (for :cn/:cp of EPVI), a good translation deletes it.
- Tests: test/distest.c (every instruction there and back), test/dasmfuzz.py HOSTBASH N [files], test/dasmep.py RAM file.com... (on the emulator), test/cases/v113h.txt (REF=host).
- EXDOS 1.0-1.4 race (floppy only): the motor-off countdown at IY-5Fh (6Eh ticks). When its interrupt reaches 0 it runs command 0 and changes the command byte IY-17h; if a disk-change check (command 7) is just running, EXDOS then writes over its own code at FF:A65x and the machine crashes. crt.s `_fish` starts the countdown again before each call.
- Starting a program (LOAD): the loader of EXOS runs in the system segment (BF45..) with its stack at B20B, where the interrupt routine of EXOS puts its own (from B217 down). An interrupt between two of its EXOS calls crashes the machine: in the emulator with a floppy and 128 KB about 1 start of 50, the same frame always (e.g. boot wait=2500 or 2600), before any of our code has run. Emu.boot(sym=...) in test/ep.py starts again then.
- 1.14: macros in asm. z80asm.c/.h and z80mac.c/.h are the same files as in EPZ80 (take them over unchanged). Bank 32 = asm.c (labels, output) + the two cores, 2 bytes to spare: new code goes to asmo.c (bank 35: the command, files, messages, listing); they share AsmC on the heap (asmi.h). A line goes asm_feed -> mac_feed -> mac_do -> work. The text of the macros is in one segment, or on the heap at 128 KB. Tests: test/mactest.py (PC), test/asmtest.py RAM (macros too).
- A command that moves to another bank: change its Bn in table.h too, otherwise it silently does nothing.
- SDCC 4.6.0 makes wrong code of `p->x = a - b` with static a, b (HL is spoiled between the two bytes): link.py looks for the pattern and stops.
- 1.14.1, mc is quicker: `dwr` is set by _fish (functions 6-11, 16, DISKIO) and hal_ext; when it is still 0 after a command, mc keeps its lists (mc_park / mc_back: the order goes behind the files in the segment of the panel; floppies A-D are always read again). `scr_sav` keeps the picture (22 lines) in sg[2]; box/undlg, F2, F3 and commands bring it back; set `late = 1` before leave() when something else is drawn on the panels. Sorting by name: ixsort in the core (tag byte + name as one text). A held key: move() only draws when no more keys wait. Copying: 16 KB at once. Test: test/mcsame.py (picture = picture after CTRL+R).
- 1.15, asm in one pass (asm.c, `one`): pass 1 writes the program into a memory stream (C->im) and notes the lines with labels that come later (`as_und`) in C->rw; asm_re() makes only these again. The normal second pass still runs with a listing, DEFL, errors, a program that is too long or without RAM segments. Sources are read 16 KB at once into a segment (asmo.c). Both ways must give the same: test/asmfuzz.py OLD_HOSTBASH NEW_HOSTBASH SEED N.
- Projects: PROJECT.PRJ = one source per line, like INCLUDEs in this order (asmo.c prjl, prjfind; the format is common with EPVI and EPZ80). RUNB looks for it itself, ERRORS.ERR is then beside PROJECT.PRJ with full paths.
- zip changes a ZIP through zip0.tmp ... zip9.tmp beside it (zo_* in zip.c copy the old entries raw); the old one is deleted and the new one renamed only when everything is written. Everything that stays on the heap is taken before the buffers which go away. Tests: test/zipfuzz.py SEED..., ZIPS=1 test/fatfuzz.py ...
- seg_mc() (hal.c): the lists and the picture of mc may push a code bank out, from 256 KB up. After an abort static segments (zws, zos) are used again.
- xf() moves the place of the search (rov) back to a block that is less than 256 bytes before it; without this the words of a long line leave 18-byte holes, and big blocks do not fit any more.
- build.sh compares times: if the clock of the machine jumps back, touch the changed files (a build with old objects looks good).
- 1.16: NBK is 40. 36 undel.c (undelete: only reads the FAT raw; the file is written by ordinary calls), 37 paint.c + 38 paint2.c (paint.h; the drawing and the keys / files, screen, colours, blocks; points go
  over 32 rows at a time with p_hls, because at 128 KB the two banks may push each other out), 39 comp.c (compose: patterns in one RAM segment, the PT3 in another, at 128 KB both in one; hears it through
  ply_on/ply_tick/ply_off/ply_view of play.c, at 128 KB ply_run). tree.c (Ctrl-K, colours of mc: mc.ini, themes made by tools/themes.py) is in bank 27. HEAP0 is C7A0h (sh.h, crt.s, link.py, test/heap.py).
- paint: while a video segment is at 4000h (MAP ... UNMAP) no function of the core may be called, not even one of the compiler. In attribute mode every line of a bar takes new points but the same colours.
- run_top puts the reference counts of the streams back after an error, else a file that was used by `2>&1` in the failed line was never closed (its end was lost).
- Tests: test/fatundel.py SEED N RAM [sd], test/comptest.py SEED RAM (keys against a model, the PT3 is read by its own parser), test/paintest.py RAM.
- SDCC 4.6.0 makes wrong code of `a - (17 - b) + 1` (constants folded with the wrong sign, without a warning): never write a macro like that. ROWS of mc is the variable mcro.
- German machine (brd.rom), since 1.16.1: getfont() in scrn.c draws `@ [ \ ] { | } ~` and the backtick from its own table (not while mc has its frame characters there) and sets `de`; other banks get glyphs from
  fontc() and keys by place from pkey() (compose). brd.rom calls the EXOS (rst 30h) from its interrupt with the program's page 0: the hook of ret.s runs with DI and lets these pass (page 2 = FFh and BF79h not 0; EPVI has FFh there in its own calls, too). The German
  IS-BASIC writes 5-6 of page 0. Test: test/ephx.cpp with EP_EXOS=exos21.rom EP_BRD=4 (as they were sold), exos232uk.rom 4 or exos24brd.rom 43, always EP_EXDOS=exdos14isdos10uk-brd.rom; start programs at many moments, one of eight failed before.
- mc since 1.16: bank 40 = mcw.c (dialogs `dlg` with buttons, F5/F6/F8 = mc_each, pull-down menus mc_pull, ESC and Ctrl-X keys mc_pfx, the editing of the command line mc_led, the other functions mc_do). They return A_* and mc.c (bank 9) does it; mc.c keeps the drawing, the key loop and the saved pictures (sg[2] below a dialog, sg[3] what the commands wrote, for C-o). Options: mcop in mc.ini ("options N"), hotlist mc.hot, both beside BASH.COM. The information panel is mc_inf (text) + qv.c. Any dialog changes the ink: li = 0 after it. An ESC lives for 3 seconds.
- Speed since 1.16: Str has a second buffer. From the third 256-byte block a file is read or written 4 KB at a time through a RAM segment (`sg, rk, rb, re`, big() in stream.c; without a free segment it stays 256 bytes). Never move the file pointer of an open Str yourself: str_seek(s, o). str_abort drops, str_flush clears `pos` before it reports an error, and a write error goes to the console when stderr is that very file (else endless recursion).
- sgetc, sputc, outc are assembly in crt.s (C only for HOST; sputc_ is the console part), as are ent (hal.c), wcb (u1.c), xlat (u4.c), schar (regex.c). regex.c: `fs` is the set of characters a match can begin with; a pattern that can be empty has none. `bm` keeps the bitmaps of the sets.
- Measuring: EPHX=... IMG=card.img python3 test/bench.py RAM [name...]; test/prof.py RAM FRAMES 'command' gives the time by function; test/cmp.py SEED N compares random grep, sed, tr, ... calls with GNU on the PC. About 25% of the time is the EXOS interrupt itself: left alone, the keyboard and the clock need it.
- test/cases/v116.txt: sizes around the block borders, read and append mixed. Files of a few thousand lines do not fit in the memory of tac.
- mkdisk.sh: 1.44 MB, SIZE=720 with cut720.py; release.sh makes both.
- seg_get takes the big buffer of a file back when there is no free segment (str_yield: the writer is flushed, the reader's file pointer goes back). seg_mc may also push out a code bank: for work that cannot go on without memory (mc, diff, long asm sources, paint). Test: test/cases/v116m.txt (REF=host, 512 KB and up; at 256 KB 1.15 and 1.16 both run out of memory in #1, #2, #4, #5).

- Speed since 1.19.2: draw8() in scrn.c (runs of 8 characters and more) reads the text with SP, DI for one row of points, and patches its own operands. mfwd()/mbwd() in diff.c are the inner loops of middle(), they stop where C has to look (same byte of the hash, or the two ways may meet); the arrays are filled with -1 / 32767 for that. HOST uses the C loops. vdiff.c moves the picture with scr_roll when `sh` (the first row on the screen) is one line away; `sh` = FFFFh: draw all.
- SDCC loses the cast in `p + (u8)(k + (u8)x)`: go through a u8 variable (mcdiff showed gaps for this).
- c_read lives in b1.c (bank 3): bank 10 must stay below 3B80h.

## mcedit (1.17, banks 41-45, 256 KB up)
- mced.c (41): text in up to 4 segments with a gap, undo log, moving, typing: `me_op(O_...)`. mceds.c (44): screen, key loop, columns, brackets: `me_scr(S_...)`. mced2.c (42): dialogs and menus. mced3.c (43): files, clip file, shell commands, `c_mced`. mced4.c (45): search, replace, declaration, paragraph, macros, options.
- mced.h: `Win` is the state of a text; the hot part up to `us` is copied into the banks 41 and 44 when their code begins (`in`) and back (`out`). A bank's own statics last only while its code runs; everything that must last is in `*me`.
- The cursor of the text is EXOS-like (scr_cur) and only on inside key() of mceds.c (`ESC O` .. `ESC o`); test/mced/cmp.py checks that it is on the screen. The dialogs draw their own.
- `dr` says what to draw: 1 the cursor's line, 2 the lines da..db, 3 (and 4, 5) the whole text. Since 1.19.1 "whole" goes through `plan()` (mced2.c): ins/del keep `lo_`, `sf` (the first and last bytes that are the same since the last picture), `Pic` has everything else that row() depends on (block, found text, options). A row that looks the same is not drawn, or only its address in the LPT moves. Whoever spoils the screen sets `me->stl = 0xFFFF`. A new thing that changes how a row looks belongs into `Pic` and `other()`.
- Tests of that: test/mced/pix.py SEED N old|new [RAM], pictures after random keys against an older shell.
- of() looks for keys (con_brk) after about 200 characters: rarer looks lose keys that are typed while a dialog is drawn.
- scr_put draws the characters 80h-99h (accents, frames) in one piece with the plain ones; it changes them in the caller's buffer for that time.
- The behaviour was taken from the real mcedit 4.8.30: test/mced/cmp.py SEED N sends the same random keys to both (tmux + emulator) and compares the screens after each. The real one has a drawing fault when the top line of the screen is joined to the one above (seeds 40, 64, 71), columns against the diagonal and the redo differ on purpose. und.py SEED N [RAM]: undo and redo of random changes. f1.py, f2.py, f4.py K N: the functions one by one. The paths in them are /tmp/me.
- Keys get lost when nobody asks for longer than about 0.1 s: long loops call con_brk().
- `run_prog` refuses while `me` is set. HEAP0 is C7A0h since then (crt.s, sh.h, link.py, test/heap.py).
- A 720 KB floppy has no room for these banks: tools/cut720.py takes them out (mkdisk.sh does it).
- run_safe (recov.c): mc runs its commands through it, an error or Ctrl-C comes back there and not to the main loop (test/mced/mcabort.py). `ron` = 2 while mc or mcedit runs in a script: the script's run_top is under it, but errors must not go to its rj.
- The clock of the container can jump back: then link.py takes old objects for new. Remove build/ and build again.
- 1.18: NBK is 51, HEAP0 C7C0h, the core has about 30 bytes left. Banks: 29 fatc + mcx (file colours, panelize, viewer choice; full), 30 vdiff + start (start and end work of main.c) + mcinf, 46 mcv, 47 mcv2, 48 patch, 49 sheet, 50 sheetu. tools/cut720.py takes 41-50 out for a 720 KB floppy (mc asks banktab / bi_find before it uses them).
- mcvd.h holds the screen and dialog primitives; mcv2.c and sheetu.c include it as source. `mc_scr(3)` = the screen of mc without the replaced glyphs, frames are the characters 92h-99h.
- File colours: every line of the screen has its own palette in the LPT (3910h, 16 bytes a line, palette at +8); `lc` in mcx.c must have room for all 24 lines (with 18 it broke the heap when more than 15 files were shown).
- quick() in expand.c is the fast way for `$name`, `"$name"`, `$((sum))`: not for PIPESTATUS and not with an unusual IFS.
- sheet keeps its variables in its bank (banklk): nothing in it may be given to far_rd/far_wr or to another bank. The first segments come from seg_mc(), so that 256 KB is enough.
- sgets_ drops the CR at the end of a line: patch writes CR LF again when the file has it.
- Tests of 1.18: test/epsame.py RAM SEED N (sheet and patch, EP against ./hostbash), test/monkey.py RAM SEED N sheet|mcview (random keys, FULL=1: full disk), test/patchfuzz.py, test/sheet/fuzz.py, test/sheet/ops.py, test/mcv/cmp.py (needs the real mcview and tmux), test/cases/v118.txt, v118h.txt (REF=host).
- bench.py and prof.py need `IMG=/path/card.img EPHX=<runner with SD card>`.
- A wrong clock of the container makes git signing and TLS fail; the date is in the header of http://pypi.org/.
- 1.20, diagnostics: top.c (47), bench.c (36), memt.c (18) keep their variables in their banks (banklk = ME while they run); sysi.c (26), keyt.c (21). spin.h measures the processor with a loop of 51 cycles between two pictures of the Nick; loops run from the heap when the bank lies in the video memory (FCh ... FFh). icnt also counts the clock's interrupt once in a second: take the best of several short measurements, and compare it with "reached", never with "equal".
- memtest: the segments in use are tested without interrupts byte by byte (value, inverse, value back); free ones come from EXOS 24 and are given back at the end. Never probe segments that EXOS did not give or that are not ours: the SD card adapter has its registers in 07h from 3C00h on. fver() of sysi.c only reads there up to 3BFFh.
- runner: test/ephx.cpp takes EP_EXOS=exos21.rom; codes 70h-77h and 78h-7Fh are the two external joysticks: right, left, down, up, button 1-3 (dave.hpp). On port B6 the rows are the other way round: 0 button, 1 up, 2 down, 3 left, 4 right (1.20.2 to 1.24 had this wrong, and the test had the same mistake).
- The Enterprise has F1 ... F8 only (Balázs, 2026-12-28): no program and no text may name F9 or F10. SHIFT+F1 and SHIFT+F2 give the codes F9h, FAh; the bars show them as S-F1, S-F2.
- Video signal: every picture must have 312 lines. Two heights in a line table that belong together are changed in one go, in the vertical blank (clock() in saver.c polls bit 4 of B4h); hal_wait() may also return in the middle of a picture (1 Hz interrupt). Measured by counting the lines between two vsyncs in the runner (`hist`).
- Joystick (1.20.2): joy() in scrn.c (bank 10, always loaded when somebody waits), called as scr_cur(2) by con_key in every frame and scr_cur(3) by con_poll; its state is in the core (crt.s: _jst ...), so that a bank thrown out does not repeat a press. scr_cur(2) also counts the minutes of SAVER. Lines of 80 characters: a full line and then eol() clears it (games had that from 1000 games up).
- £ and # (1.22, Balázs's decision): both are 23h, and every program on the machine shows what the ROM font has there: a £ (a # on a German machine). SHIFT+3 types it, comments begin with it, no CTRL+3, no rule by file type. The £ of Linux (C2 A3) is kept in a file and drawn from 1Ah of FNT (9Ah in the one-byte texts).
- help.c (1.24, bank 30): the names of the table in cells of 8, then /bin of the drive of the shell (.com, .sh) in an own block, known names with a description (kn[]). All must fit in 24 lines. The version check of 1.21 to 1.23 is gone (EPSUITE does it); keep "version  build N  git" in the first 32 KB of BASH.COM, EPSUITE reads it. mcinf.c is in bank 34.
- C-o in mc (1.25): screen() in mc.c is a loop of readline_ (fl 4: C-o returns 0, STOP gives an empty line) and run_safe on the picture in sg[3] (sg3 = the line of the cursor + 1); mc_on = 2 meanwhile, and `mc -R` gets it as +2 in its first argument, so a program comes back into this shell. con_getpos asks EXOS, whose cursor is stale: con_y is the real line.
- Coming back to mc (1.25): ret_arm takes mc_state() while mc is on; `aft` (the rest of the old text) only for the lines before mc. Test always TWO programs one after the other from mc.
- 1.26, speed: fs_open(p, 5) opens the file whose entry fs_readdir or fs_stat has put into mf and kf in the call just before, without a search; fs_setattr(0, ...) does the same after fs_close. Nothing that calls EXDOS may come between (a con_flush to a file, too). cp walks the source directory with d->kfcb while it copies: never use that where the directory itself is written.
- games: records of 48 bytes in segments, each segment sorted by ixsort (nm filled up with 1, so nm and dir are one text), then merged into games.lst. gdat.c (bank 16) finds the data in games.dat; its blocks stay in segments behind the list (gs, ng).
- regex.c: `nf` of a .* outside groups remembers where the rest of the pattern does not fit any more; off with back references.
- To see the sectors that EXDOS reads and writes: LD_PRELOAD a library around the runner that logs read() and write() of 512 bytes.
- basc (1.27), the IS-BASIC compiler: basc.c (bank 52: command, messages, two passes, writes the .com), bascx.c (52: tokens, names, expressions, code), bascs.c (53: statements), bascg.c (43, its data in the bank too: SET, graphics, sound), bascr.c (51: the library as a blob), rt/basrt.s (the library itself, linked at 0100h, in front of every compiled program). tools/mkrt.py assembles it and writes build/rt.inc and basrt.inc. The banks talk through dispatchers bx(), bs(), bg(): each bank has its own static `b`, set at every entry; strings of a bank must not be passed to another. No code of the BASIC ROM is in the library: its behaviour was only measured from outside.
- Test of basc: the same .com byte for byte from ./hostbash and from the machine: test/bascep.py RAM DIR first last (DIR with .bas files). A change of the library needs a comparison with the genuine IS-BASIC in the emulator.
- :run of EPVI on a .bas: want() in ret.c starts `basc -er` when BASRUN=basc, or when the request is "RUNC" in place of "RUNB" (EPVI 1.22: `:run!`); "RUNA" is the same for EPBA (SHIFT+F5), the return goes to epba.
- basc against the genuine IS-BASIC: test/bascgen.py A B OUT writes random structured programs (WHEN, SELECT, DEF, USING ...); run them in the genuine BASIC and compiled, and compare what they print to £1. Measured there: texts compare by length first, then letter by letter; HEX$ takes numbers between commas; the handlers wait on a stack (hstk in basrt.s, 9 entries of 14 bytes).
- The start of the shell (`first` in crt.s) lies in the lowest part of the stack for EXDOS calls (bstke): it is overwritten later, so nothing that is needed again may go there. The EXOS lets interrupts in while it starts a .COM; about 1 start in 100 hangs before our first instruction, with any program. PAD in tools/link.py makes the file longer if a build is unlucky at one RAM size.
- bank_load() must be able to take bank 10 (the screen) in its last two rounds, else :run at 128 KB ends with "out of memory" (that was the fault in 1.27).
- basc 1.28, the text page (rt/basrt.s, "the text page, drawn straight into the video memory"): the EDITOR takes 2 ms for a character, 40 ms for a line, so PRINT writes into the page of channel 102 itself and follows the rules of the EDITOR (margin cols-2, word wrap with inserted soft lines, ink bits, the 80 column page has points and a shadow page). Characters that only the EDITOR knows (18h, 19h, A0h-BFh, F0h-FFh) go to `toslow`: the page is saved, the EDITOR opened. Accepted difference: the EDITOR keeps rows that were pushed below row 24 and shows them again when scrolling. Tests: test/bascscr.py (random screens, old compiler against new).
- CHAIN "name"(...) and RUN "name"(...) load name.com over the program with the loader in lbuf; magic CMAG at 5Ch, values from 5Eh; raise CMAG when the variables that stay (RV+182..249) change. In the genuine BASIC RUN "file"(...) loads from the disk, CHAIN starts a program that is in the memory.
- The EXOS start hang depends on the length of the .com: 2 of 40 lengths hang at every start in one set-up, with any program; not a fault of the library.
- The way back to the shell from an SD card (1.28.1): `fire` in ret.s sets IRQ_ENABLE (EXOS variable 0) to 0 before "LOAD", `first` in crt.s puts 14h back, `fire` too when the LOAD failed. A floppy has "load" in small letters (LOADC in ret.c) and keeps the interrupts for its motor. Without it 6 % of the returns hung on a card with an unlucky place of BASH.COM (hr.py of the EPSUITE thread: many returns at random moments).

## 1.30: the shell finds its own place
- hal_init tries BASH.COM (only the same build counts: _buildid) in the current directory, \ and \BIN of this drive, then F: to Z:, A: to E: (root, \BIN). _selfn / _selfp in crt.s keep the text that worked; where() in hal2.c makes sdir from it: the directory of BASH.COM (BASH.COM in \BIN without a BASH.MAN: the root). HOME, PATH, bash.rc and every own file use sdir, never the current directory.
- mc.mnu, mc.ext: the current directory first, but not a root (left-overs of an older installation), see own2 in mc3.c.
- newdir(path, how) in help.c: the question about a missing directory of a new file. Relative names stay relative to the current directory (as on Linux). Bank 39 (compose) is full now.

## 1.30.1: programs are loaded without interrupts

- `quiet` in ret.c (run_prog, only a file of type 5 on drive E: or above, only when the resident part of this version is in the memory: A5h before `noi`)
  sets IRQ_ENABLE to 0 and `noi` to 1 after fs_sync. The EXOS calls the extension with code 8 when the program is in the memory: `stubin` in ret.s copies
  `stub` to 90h, the first three bytes at 100h become a jump to it. The stub puts them back, IRQ_ENABLE = 14h, all registers as they were, jp 100h. Not in `init`
  itself: between that and the first instruction an interrupt can still hang the EXOS.
- Not loaded: code 1 puts 14h back, and `_hal_go` in crt.s too.
- `crlf` moved to bas.c (bank 8 was full). Test: hr.py of EPSUITE with a card on which the old shell hangs; look at the old one first.

## 1.30.2: the shell loads a program itself when the resident part is not there

- The cause of the hang (found by the EPBA thread): the EXOS starts an application through C167 -> 0042h with the interrupts on; an interrupt between C41C and C436
  hangs it. And the program begins with SP=B217h, the stack of the EXOS: an interrupt before its own LD SP does the same. So `stub` leaves SP=100h.
- `direct` in direct.c (bank 22): no resident part, SD card, type 5 up to BF00h bytes. EXOS 0 (60h), open, EXOS 24 for pages 1 and 2, one block read, close,
  USR_P1-2, B2 = FFh, B3 = 0, page 0 cleared, jp 100h. Stage 1 runs at 2000h, stage 2 at 60h, the last steps at B180h. When something fails before the read: LOAD as before.
- A file may begin with a small extension (00 07) if bytes 14-15 of its header tell the offset of the 00 05 header (EPBA from 1.8.2).
- Test: a runner that gives an interrupt after every M-th instruction with the interrupts on (z80.cpp: executeInterrupt), M = 100-370: the old shell hangs in 7 %.

## 1.30.3: the guard before BASH.COM

- src/guard.s (from EPBA, the same file): a type 7 module of 155 bytes at the beginning of BASH.COM, bytes 14-15 = the offset of the 00 05 header. It stops the
  interrupts for the bad place in the EXOS and takes itself out of the memory. All file offsets (banktab, cut720.py) contain its length.
- The storm test (test/storm.py, test/stormstart.py) must give interrupts only while port B4h has one enabled, or it "hangs" the guarded start, too.

## 1.30.4: keys in the list of the drives

- EXDOS call 21 (free space) counts a whole partition without looking at the keyboard, a press under ~0.2 s is lost. drv.c dfree() counts the FAT itself, a sector
  at a time, and stops at a key; EXDOS counts when the FAT is not a plain one or the partition is above 32 MB. Test: test/drvkey.py. man.c is in bank 45 now.

## 1.31: PATH only from bash.rc

- His decision: \BIN is not built in. The first PATH is ".", bash.rc has PATH=".;f:/bin;f:/epsuite" (EPSUITE's installer writes the letter; mkdisk.sh a:/bin).
  epsu.c (bank 13): epath() leaves out the missing directories of card drives after bash.rc and after a return (snap_get brings the old PATH back), and tells when there
  is no PATH line. progver(): `epsuite --all-versions` is typed as ":e WORD" only for EPSUITE 1.14+, older installers take the keys as orders (R = restart, ENTER = install).
- Banks 39 and 41-53 are not on the 720 KB image: never move a part that is needed there (man was in 45 in 1.30.4). Bank 31 may only be 3A00h long.
- Test: test/path.py (needs an unpacked EPSUITE card in /tmp/esc/k). Test cards need a BASH.RC with PATH, or the programs in \BIN are not found.

## 1.32: -v and --version

- His wish: every program answers -v / --version with its number alone and the prompt comes back. progver() in epsu.c, called by run_prog, reads "1.14  build 123  git" from the
  first 32 KB of the .COM and does not start it (any .com with this text); without the text the word goes to the program as before. `bash -v` is in c_bash; `epbash` = `bash` in table.h (help leaves it out).
- `epsuite ver` became `epsuite --all-versions` (his wish); other words print the usage. Test: test/path.py.

## 1.32.1: :eptest

- EPSUITE's installer starts every program for a check (its proba/eptest.md): ":eptest" CR typed on channel 42, the program sends EXOS 26 "EPTEST" when it is all right and ends.
  `first` in crt.s reads the typed keys while SP is still in page 0: the hook of ret.s puts its segment into page 3, where our stack is later, so any EXOS call after that would hang
  while something is left to read. once() sets noret (ret_init leaves the store of an older resident part alone), does only the simple lines of bash.rc, no history, nothing written.
- Test: test/eptest.py (needs an outer shell that types it: in ret.c channel 42 for keys beginning with ":ep", and `n && v[0][0] == ':'` typed as it is).

## 1.32.2: EXOS 2.0

- guard.s of EPDIAG (171 bytes): the head of the extension list is at BFC4h there, not BFC0h. EXOS 2.0 does not write port B4h when variable 0 is set, so whoever puts 14h back
  (first and _hal_go in crt.s, stub and irqen in ret.s) also writes the port. Test: EP_EXOS=exos20.rom W=2500 test/exos20.py IMG TAG RAM (W: the memory test at the start is slow).
- EPVI 1.23 started from the shell takes no key there from 256 KB up: its own fault (USER_ISR at BFEDh), its thread knows.

## 1.33: epsuite --all-versions is plain text

- His wish: no screen of the installer. allver() in epsu.c looks at \ and \BIN of every partition and prints name, version, path; EPSUITE.COM is only found through PATH, never started
  with a word any more. "not installed" for a missing one. About 7 s with 12 partitions. Bank 13 is nearly full. Test: test/version.py.

## 1.33.1: the deep test before the final release

- vfast (scrn.c): 0, or the high byte of EXOS's line parameter table: 39h, with EXOS 2.0 3Bh. LPT in sh.h; the font is 200h higher there as well. Never write 3910h/3914h again.
- cwd_ (b0.c): the German EXDOS gives the current directory with ' between the parts. No EXDOS allows ' in a name.
- rare.c (bank 35): dashes() takes `--` out before a command starts (run_argv looks for it; lists nW, nN, nE say which commands are different), memo() keeps the hopeless
  places of a hard regular expression (from 4096 steps on; re.h has the structures). Strings of a bank cannot be handed to a command in another bank: sdup first (the host build does not show it).
- 128 KB: only one bank is in the memory, every call into another one loads it from the disk (0.2 s SD card, more from a floppy). So nothing that runs for every block, word or line
  may call another bank: heap_pack() with heap_big() for every variable made the return after a program 16 s slower (found by the EPSUITE thread, repaired in build 310). Measure with
  test/ret128.py and `time sh script` at 128 KB, against the version before. To see the loads: write b into a ring at 80h in bank_load().
- heap_pack(): pack() in recov.c (run_line_, run_top: the outermost script, only variables) and heap_sweep() in pack.c (the prompt). Nothing else may hold a pointer to a variable at that
  point: that is why scripts in $(...) and in functions (depth) do not do it. run_line_ cuts a line only behind commands that may make a big variable (grows). Test: test/packfuzz.py.
- parse_cmd (scripts and strings, not the prompt) gives back a part of a line at a ; when less than 7700 bytes of the heap are free and the line has taken 300, so a very long line runs in pieces.
- patch.c: only the changed lines are written, the context stays with the file (the next hunk may need it); a line with and one without LF are different; "already applied" is looked for at every fuzz.
- Tests: test/matrix.py (a user's way through all six programs), test/kor.py, test/patchfuzz.py keeps c.txt of a bad case.

## 1.33.2: the second test round
- memo() (hard patterns) lives in regex.c, so bank 4 is alone while a pattern is searched (128 KB); the words of expr went to exprw.c (bank 38), paste to u4r.c (22).
- FISH 8, 9, 7, 10, 11 change only the sector buffer: a write protected disk tells it at the flush (FISH 14). fldrv/flush return that error, every caller uses it. If the error comes at the load of a bank
  instead (128 KB), bank_load keeps it in `lost` and loads again, fldrv tells it. Test: test/wprot.py (root, chattr +i makes the image read only).
- sfill: an error of the reading is told (`read error`), it is not the end of the file.
- bash.his: hist_init (ed.c) reads only the end in blocks, histf.c (bank 11) writes it and does `history`. hdirty = 255 when the file was too long: the next writing cuts it.
- grep reads with gnext(): a line that does not fit comes in pieces that overlap by 80 characters (`gmore`), the hit is printed as "Binary file".
- `static char *x[] = {...}` in a bank is never initialised (nobody runs _GSINIT): use `static cc *const`.
- main(): xf(tt.own) must come BEFORE heap_sweep(): the sweep frees the typed line and heap_pack may put a variable to its place, the late xf() then freed that variable (prompt gone, shell dead after a few mc with command lines; 1.33.1 only).
  RULE: after heap_sweep() no pointer from before it may be freed. test/mixed.py (needs the tree of EPSUITE and its card in /tmp/vg/k) looks at the heap after every step: every block of a variable must be used and permanent.
- Known, as in 1.33: `expr length + X` (GNU: + quotes the next word) is a syntax error; zip at 128 KB says "out of memory" beside the resident part.
- Mixed sessions: vegyes.py of the EPSUITE thread (/mnt/project-files/epsuite/hiba/) with the card of the package; in mc a "(press a key)" takes one key.

## 1.33.3: the start part of asm
- asm_stub (sync.c): ret.s and direct.c start a program with SP = 100h, and the start part of asm is copied to 80h-FFh: an interrupt between the end of its LDIR and its `ld sp` wrote into the text "BASIC" at FAh-FFh, so nobody took
  the program's end ("BASIC" to the EXOS) and the screen stayed black. Now it begins with DI; the first EXOS call lets the interrupts come again. dasm knows both forms (byte 0 is F3h or 21h).
- RULE: code of ours that writes to 80h-FFh at its start sets its stack (or DI) first. Found with a runner that forks itself from one state and puts ONE interrupt after the n-th instruction of the program (test/irqs/).

## 1.33.4: the third, narrow round
- Functions and aliases in a subshell: Func.lvl = sub_lvl where it was made. fn_off() (fn.c) hides one of the outside on the `old` chain of the mark of the subshell (Save, mark | 2), scope_pop() calls fn_back(): the own ones go,
  the hidden ones come back. fn_def() is in parse.c, because bank 1 is in the memory then. run_argv(v, n | 0x8000): do not look for a function (command, builtin, and the second call of dashes()).
- esc_text mode 2 (echo -e, %b): a \0 goes out at once (nul()), a text cannot hold it. printf -v and $'..' drop it, as bash does.
- sed smatch(): a running range with a number at its end is over when the line is behind it; with +N it takes that line too; a jumped start counts only if the end is not behind us. test/round3/rng.py compares with the real sed.
- far_wr/far_rd map the segment at 8000h, where the bank of the caller is: NEVER give them a constant of a bank ("" in hist_init wrote a random byte).
- Tests: test/round3/: gen.py, gen2.py SEED N (cases for epdiff.py; hd.py, hd2.py run them with hostbash), rx.py (regular expressions, memo() from the first step on), rng.py (sed), hist.py RAM SIZE... (bash.his). test/cases/v1334.txt.
  Known differences there: names with - at the beginning are shown as ./-x after `--`; not known: $[ ], expand, sort -k1.2, uniq -f, sed q3 and Q; at 128 KB a variable or a line of more than about 2 KB.
