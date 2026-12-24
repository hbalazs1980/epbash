# Az EPBASH 1.12.1 újdonságai

**Javítva az 1.12.1-ben:** az EPVI-ben a `:debug` utáni második `:debug` vagy `:run` hibaüzenettel a shellbe tért vissza, nem az EPVI-be.

**Szintaxiskiemelés:** a csomagban az EPVI 1.14 van. A `.bas` és `.asm` fájlokban a kulcsszavak vastagok, a megjegyzések kékek. 256 KB memóriától magától működik.

## Új az 1.12-ben

- **Z80 assembler a gépen: `asm`.** A teljes Z80-készlet, címkék, kifejezések, `include`, `incbin`, fordítási lista. `asm -r hello.asm` lefordítja és rögtön futtatja a programot. Az egyszerű programok kész képernyőt és billentyűzetet kapnak, és `RET`-tel érnek véget.
- **Írás, fordítás, futtatás, hibakeresés egy helyen.** Az EPVI-ben a `:run` lefordítja és futtatja az assembly forrást, és a végén ugyanoda jössz vissza. Hiba esetén a hibás sorra áll, alul az okkal. A `:debug` az **EPZ80** oktató- és hibakereső programban nyitja meg, ahol lépésenként futtathatod.
- **EPZ80 a csomagban.** Leckék az alapoktól, a regiszterek és a memória lépésenként. Az `mc`-ben ENTER egy `.asm` fájlon ezt indítja.
- **Hexa szerkesztő: `hexedit`.** Az `mc`-ben F3, `h`, majd `e`. Bájtok átírása hexában vagy szövegként, keresés, visszavonás. Mentésig semmi sem kerül a lemezre.
- **`diff` és `mcdiff` nagy fájlokra.** 16 000 sorig (eddig kb. 700), és gyorsabb.
- **`check` nagy partíciókon.** Az EXDOS 3.0 32 MB-nál nagyobb FAT16 partícióin is megtalálja a sérült és a közös területre írt fájlokat.
- Új minták: `demo/proba.asm`, `demo/hello.asm`. Új oldalak a gépen: `man asm`, `man hexedit`, `man epz80`.

## Az 1.11.1-ben

- Alapos tesztelés és a FAT-ot védő javítások: amit a shell éppen ír, azt nem lehet közben felülírni, törölni vagy átnevezni.
- Gyorsabb `sort`, új kapcsolók a `sort`, `head`, `grep` és `declare` parancsokhoz.

## Új volt az 1.11-ben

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

Mindezt a bemutató videó (`epbash_1.12.1_bemutato.mp4`) együtt mutatja.

## Frissítés

A `BASH.COM` és a `BASH.MAN` cseréje elég. Ha 1.7-ről vagy régebbiről jössz, a `GAMES.DAT` is kell melléjük. A `:run` és a `:debug` az assembly forrásokhoz a csomagban lévő EPVI 1.14-et (`BIN/EPVI.COM`) és az EPZ80-at (`BIN/EPZ80.COM`, `BIN/EPZ80.DAT`) használja.

## Amit érdemes tudni

- A `check` nem javít. Ha hibát talál, előbb mentsd le a fájljaidat, aztán javíts a PC-n (`fsck.fat`).
- 128 KB-os gépen a `diff` és az `mcdiff` kb. 700 soros fájlokig, az `asm` kb. 350 címkéig működik.
- Az `asm` kb. 20 sort fordít másodpercenként.
- 192 KB memória alatt a képernyővédő és a programokból való visszatérés alapból ki van kapcsolva (`SAVER=5`, `BASHRET=1` bekapcsolja).
- A 32 MB-nál nagyobb partíción a `check` nem hasonlítja össze a FAT két példányát.
- Mindent emulátorban próbáltam ki, 128 KB, 512 KB és 1,6 MB memóriával. Ezt a kiadást valódi gépen még nem.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
