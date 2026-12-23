# Az EPBASH 1.7 újdonságai

## Új funkciók

- **Játékindító (`games`).** Végignézi a kártya `GAME` kezdetű partícióit (vagy a megadott könyvtárakat), és egy listába gyűjti a programokat (első alkalommal ez eltart egy ideig).
  A játékok kezdőbetű szerinti csoportokban vannak, ezek lecsukhatók és kinyithatók, így sok száz játék is áttekinthető.
  A név elejét begépelve odaugrik, ENTER indítja, kilépés után a lista jön vissza. F5: új keresés.
- **Partíciók egy helyen.** A `df` kiírja mindegyik partíció nevét, méretét és szabad helyét. Az `mc`-ben a CTRL+L ugyanebből a listából választ.
- **ZIP készítése.** `zip mentes.zip konyvtar`, vagy az `mc`-ben F2, majd `5`. PC-n is kibontható.
- **Ékezetes betűk írása.** ALT + magánhangzó a parancssorban, az `mc`-ben és a beépített szerkesztőben; ismételt lenyomásra a következő változat jön (ó, ö, ő).
- **Kuka.** `trash fajl` töröl, `trash -l` listáz, `trash -r 1` visszahoz, `trash -e` ürít. Az `mc`-ben az F8 is felajánlja.
- **Másolás közben látszik, hol tart** (`mc` F5, `cp -v`).
- **Színes `ls`:** a tömörített fájlok is külön színt kaptak.

## Bővült parancsok

- `expr`; `grep -A -B -C -m`; `sort` több kulccsal; `cat -b -s -E`; `paste -s`; `nl -ba`; `sed` `l` és új címzések.
- `set -o pipefail`, `PIPESTATUS`, `;&` és `;;&` a `case`-ben, `${v@U}`.
- Kétszer akkora szöveg fér egy változóba.

## Javítások

Alapos teszt után több mint 60 hiba javítva. A legfontosabbak:

- `sed -i` és üres meghajtóra írás közben fájl veszhetett el.
- Elfogyott memória vagy STOP után lefagyhatott a gép.
- Lemezművelet után megállt az óra, és nem működött a STOP.
- Egyetlen hiba az egész parancsfájlt leállította; most csak az a sor marad abba.
- Tele lemeznél a kiírás hibaüzenet nélkül elveszett.

A részletes lista a [README](README.md) 10. fejezetében van.
