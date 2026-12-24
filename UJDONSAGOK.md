# Az EPBASH 1.10 újdonságai

## Új az 1.10-ben

- **Lemezképek írása.** Az `mc`-ben a megnyitott `.dsk` vagy `.img` fájlba F5-tel másolhatsz, F7 új könyvtárat készít, F8 töröl. Parancssorból: `dsk new jatek.dsk 720`, `dsk add jatek.dsk hami.com`.
- **Floppyk mentése.** `dsk read a: regi.dsk` képfájlt készít a lemezről, `dsk write regi.dsk a:` visszaírja. Az `mc`-ben F2, majd `i` vagy `o`.
- **Színes zenelejátszó.** A `play` közben a **V** gomb nézetet vált: színes oszlopok vagy felfelé futó hangok, mint a régi MIDI-lejátszókban. `play -v` rögtön így indul.
- **Új zeneformátumok.** A `.pt3` és a `.psg` mellett `.ym`, `.vtx`, `.stc` és `.ay`.
- **Hangfelvételek, MP3-ból is.** A `.wav` közvetlenül szól. MP3-ból Linuxon a `tools/hang.py dal.mp3` készít `.epa` fájlt, percenként kb. 330 KB.
- **Tömeges átnevezés.** `ren "nyar##.*" *.pic`, vagy az `mc`-ben kijelölés, F6 és `nyar##.*`. Előbb mindent ellenőriz, meglévő fájlt nem ír felül.
- **Fájltípusok az `mc`-ben.** Az `mc.ext` fájlban megadhatod, melyik kiterjesztést mi nyissa meg ENTER-re és F3-ra.
- **Teendők.** `todo add fri mentés`, `todo`, `todo done 1`. A `todo -t` a `bash.rc`-ben bekapcsoláskor kiírja a mai dolgokat.
- Három új oldal a kézikönyvben: `man dsk`, `man ren`, `man todo`.

## Az 1.7, az 1.8 és az 1.9 óta benne van

- `games` játékindító: csukható csoportok, cím, év, kiadó, kedvencek, a játék képe (F7).
- Lemezképek megnyitása, BASIC programok listája (F3), `locate` keresés az egész kártyán, `bc`, `cal`, lejátszási listák.
- `pic` képnézegető, `sync` mentés, `trash` kuka, `zip`, `diff -u -r`, `split`, `join`, `comm`, `fold`.
- Partíciók listája névvel és szabad hellyel (`df`, az `mc`-ben CTRL+L), ékezetes betűk ALT + magánhangzóval.

Mindezt a bemutató videó (`epbash_1.10_bemutato.mp4`) együtt mutatja.

## Frissítés

A `BASH.COM` és a `BASH.MAN` cseréje elég. Ha 1.7-ről vagy régebbiről jössz, a `GAMES.DAT` is kell melléjük. Az új minták a csomag `DEMO` könyvtárában vannak, az `MC.EXT` minta a gyökerében.

## Amit érdemes tudni

- A `dsk write` a floppy teljes tartalmát felülírja, ezért előtte rákérdez. Valódi floppyval még nem próbáltam, csak emulátorban.
- A `.ym`, `.vtx` és `.stc` legalább 192 KB, az `.ay` 256 KB memóriát kér.
- Hangfelvétel közben a gép mással nem foglalkozik: ESC a vége, a nyilak léptetnek.
- A zenéket saját készítésű fájlokkal próbáltam ki, letöltöttekkel nem.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
