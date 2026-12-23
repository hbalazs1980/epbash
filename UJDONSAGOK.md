# Az EPBASH 1.8 újdonságai

## Új funkciók

- **A `games` ismeri a játékokat.** A fájlnév helyett a játék címe, éve és kiadója látszik, 3900 játékot ismerő adatbázisból (`GAMES.DAT`). Az F4 minden adatot megmutat, az irányítást is; ott át is írhatod, és jegyzetet fűzhetsz hozzá.
- **Kedvencek és utoljára indítottak.** F6-tal lesz egy játék kedvenc. A két csoport a lista elején áll.
- **Képnézegető.** `pic kep.pic`, vagy az `mc`-ben ENTER. Vetítés: `pic -t 5 *.pic`. EP128-as (IVIEW, VLOAD) és Spectrum (`.scr`) képeket ismer.
- **Képek PC-ről.** `tools/kep.py foto.jpg` Linuxon EP128-as képet készít egy fotóból.
- **Zenelejátszó.** `play zene.pt3`, vagy az `mc`-ben ENTER. ProTracker 3 és `.psg` zenék a Dave hangján. Egy próbazene a `demo/sail.pt3`.
- **Mentés.** `sync f:/ i:/mentes` csak az új és a megváltozott fájlokat másolja; `-n` előbb megmutatja, mit tenne. Az `mc`-ben F2, majd `8`.

## Bővült parancsok

- `diff -u` és `diff -r`: egyesített alak és teljes könyvtárak összehasonlítása, színesen.
- `split` nagy fájlt darabol (például lemezekre), `join` és `comm` rendezett fájlokat vet össze, `fold` hosszú sorokat tördel.
- A TAB az új parancsoknál is csak azt ajánlja, ami odaillik.
- Hét új oldal a kézikönyvben (`man pic`, `man play`, `man sync` ...).
- A mellékelt EPVI 1.11-es.

## Frissítés 1.7-ről

A `BASH.COM` és a `BASH.MAN` cseréje után másold melléjük a `GAMES.DAT`-ot is. A `games` az első indításkor új listát készít.

## Amit érdemes tudni

- A játékadatok a Spectrum-eredetiről szólnak, és a fájlnév alapján keresi őket. Ami hibás, F4-gyel javítható.
- A Dave-nek nincs burkológenerátora, ezért néhány basszus másképp szól, mint Spectrumon.
- 128 KB-os gépen a nagy váltottsoros képekhez nincs elég videomemória.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
