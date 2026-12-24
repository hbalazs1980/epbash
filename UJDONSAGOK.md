# Az EPBASH 1.11.1 újdonságai

## Javítva az 1.11.1-ben

Az 1.11.1 egy alapos tesztelés eredménye: új program nincs benne, de **a frissítés ajánlott**, mert a FAT-ot és a fájlokat védő javítások vannak benne.

- **A FAT védelme.** Amit a shell éppen ír, azt nem lehet közben felülírni, törölni vagy átnevezni („The file is open”). Programindítás, `basic` és `exit` előtt minden nyitott fájl a lemezre kerül. A futó `BASH.COM` csak akkor írható felül, ha minden része befér a memóriába.
- **128 KB-os gépen** két nagy cső egyszerre elronthatta a FAT-ot, a `zip` pedig megállíthatta az `mc`-t. Mindkettő jó.
- **EXDOS 3.0 és FAT16:** az emulátorban 100 és 300 MB-os partícióval kipróbálva.
- **Új BASIC-program az EPVI-ben:** a `:run` és a `basic fájl` az üresen kezdett, most írt programot is futtatja (eddig üres programot kapott a BASIC).
- **Gyorsabb `sort`** (nagy fájlon kb. háromszor), új `sort -s`, `head -n -5`, `grep -f fájl`, több `grep -e`, `fgrep`, `declare -u` és `-l`.
- Apróbb javítások a `sed`-ben, a tömböknél, a `mapfile`-ban és a `getopts`-ban. A teljes lista a README 10. fejezetében van.

## Új az 1.11-ben

- **Két fájl egymás mellett.** Az `mc`-ben jelölj ki két fájlt, és nyomj **CTRL+V**-t, vagy a parancssorban `mcdiff regi.txt uj.txt`. Az eltérések színesek; F5 a bal oldalit veszi át jobbra, F6 a jobb oldalit balra, `u` visszavonja, F2 ment.
- **Kártyaellenőrző.** A `check` megnézi a FAT hibáit, megkeresi a kétszer meglévő fájlokat, és megmutatja, mi foglalja a helyet. `check -a -f`: a kártya összes partíciója. Lemezképre is jó. Csak olvas, semmit nem ír. Az `mc`-ben F2, majd `k`.
- **Képernyővédő.** Hat kép: nagy óra, mutatós óra, csillagok, hóesés, vonalak, hulló betűk. 5 perc után magától indul, vagy `saver clock`. Beállítás: `SAVER=10`, `SAVER="5 snow"`, `SAVER=0`.
- **Új kép a zenelejátszó alján.** A színes nézetekben a zongorabillentyűk helyett vízfelszín van: tükröződik benne a kép, és fodrozódik, ahol új hang szólal meg.
- **BASIC-program futtatása az EPVI-ből.** Az EPVI-ben a `:run` elmenti és rögtön futtatja a szerkesztett programot. A BASIC-ből az `:epvi` visszavisz a szövegbe, ugyanahhoz a sorhoz.
- **BASIC és shell oda-vissza.** A shellből `basic` vagy `:basic`, a BASIC-ből `:bash`. A `:bash` az `exit` után is visszahozza a shellt.
- **Részletes kézikönyv PDF-ben**, képernyőképekkel: `EPBASH_kezikonyv.pdf`. A gépen három új oldal: `man mcdiff`, `man check`, `man saver`.

## Az 1.7, 1.8, 1.9 és 1.10 óta benne van

- `games` játékindító: csukható csoportok, cím, év, kiadó, kedvencek, a játék képe (F7).
- Lemezképek megnyitása és írása, floppyk mentése képfájlba (`dsk`).
- Zene: `.pt3 .psg .ym .vtx .stc .ay`, színes nézetekkel; hangfelvételek MP3-ból (`tools/hang.py`), lejátszási listák.
- BASIC programok listája (F3), képnézegető (`pic`), `locate` keresés az egész kártyán.
- Tömeges átnevezés (`ren`), teendők (`todo`), `bc`, `cal`, `sync` mentés, `trash` kuka, `zip`, `split`, `diff -u -r`.
- Fájltípusok az `mc`-ben (`mc.ext`), partíciók listája (CTRL+L), ékezetes betűk ALT + magánhangzóval.

Mindezt a bemutató videó (`epbash_1.11_bemutato.mp4`) együtt mutatja.

## Frissítés

A `BASH.COM` és a `BASH.MAN` cseréje elég. Ha 1.7-ről vagy régebbiről jössz, a `GAMES.DAT` is kell melléjük. A `:run` parancshoz a csomagban lévő EPVI (1.12 vagy újabb) kell (`BIN/EPVI.COM`).

## Amit érdemes tudni

- A `check` nem javít. Ha hibát talál, előbb mentsd le a fájljaidat, aztán javíts a PC-n (`fsck.fat`).
- Az `mcdiff` és a `diff` kb. 700 soros fájlokig működik, 128 KB-os gépen kb. 500 sorig.
- 192 KB memória alatt a képernyővédő és a programokból való visszatérés alapból ki van kapcsolva (`SAVER=5`, `BASHRET=1` bekapcsolja).
- A `check` a FAT-ot legfeljebb 32 MB-os partíción ellenőrzi. Nagyobb FAT16 partíción csak a kétszer meglévő fájlokat és a helyfoglalást mutatja.
- Mindent emulátorban próbáltam ki, 128 KB, 512 KB és 1,6 MB memóriával. Valódi gépen még nem.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
