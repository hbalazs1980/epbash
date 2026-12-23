# Az EPBASH 1.9 újdonságai

## Új az 1.9-ben

- **Lemezképek megnyitása.** Az `mc`-ben ENTER egy `.img` vagy `.dsk` fájlon: úgy nyílik meg, mint egy könyvtár. F3 megnézi, F5 kimásolja a fájlokat. Parancssorból: `unzip lemez.img`.
- **BASIC programok listája.** F3 egy `.bas` fájlon olvasható programlistát mutat, ahogy a BASIC `LIST`-je. A `grep -n GOSUB *.bas` a programok szövegében keres. Fájlba: `baslist jatek.bas > lista.txt`.
- **Keresés az egész kártyán.** `locate dizzy` minden partíción megtalálja, listából, gyorsan. Az `mc`-ben CTRL+W. Új fájlok után: `locate -u`.
- **Képek a játékokhoz.** A `games`-ben F7 a játék képét mutatja. A kép a játék mellé vagy a `pics` könyvtárba kerüljön, a játék nevével (`dizzy.pic` vagy `dizzy.scr`).
- **Számológép.** `echo "scale=20; 22/7" | bc`: tetszőleges pontosság, saját függvények, `bc -l` a szinuszhoz és társaihoz.
- **Naptár.** `cal`, `cal -3`, `cal 2027`.
- **Lejátszási lista.** `play lista.m3u`, véletlen sorrendben `play -z`, ismételve `play -l`.
- Négy új oldal a kézikönyvben (`man bc`, `man locate` ...).

## Az 1.8-ban és az 1.7-ben jött

- `games` játékindító: kezdőbetűk szerint csukható csoportok, cím, év, kiadó, irányítás, kedvencek, saját jegyzet.
- `pic` képnézegető, `play` zenelejátszó, `sync` mentés, `trash` kuka, `zip`.
- Partíciók listája névvel és szabad hellyel (`df`, az `mc`-ben CTRL+L).
- Ékezetes betűk írása ALT + magánhangzóval.
- `diff -u -r`, `split`, `join`, `comm`, `fold`, `expr`.

Mindezt a bemutató videó (`epbash_1.9_bemutato.mp4`) együtt mutatja.

## Frissítés

A `BASH.COM` és a `BASH.MAN` cseréje elég. Ha 1.7-ről vagy régebbiről jössz, a `GAMES.DAT` is kell melléjük. A mintaképekhez másold fel a `PICS` könyvtárat is.

## Amit érdemes tudni

- A `locate` abból a listából dolgozik, amelyet az első használatkor vagy a `locate -u`-val készített. Az azóta felmásolt fájlokat csak frissítés után látja.
- Lemezképbe írni nem lehet, csak kimásolni belőle.
- 128 KB-os gépen a nagy váltottsoros képekhez nincs elég videomemória.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
