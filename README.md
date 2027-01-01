# EPBASH: bash-szerű parancsértelmező Enterprise 128-ra

Az EPBASH az Enterprise 128-on fut, EXDOS alatt. Ugyanazt a nyelvet érti, mint a Linuxon megszokott bash: változók, csövek,
átirányítás, ciklusok, függvények, tömbök, asszociatív tömbök, `trap`, `select`, reguláris kifejezések. Nem a GNU bash átirata, hanem új program, amelyet az igazi bash-hez
hasonlítva teszteltem. Ugyanígy a beépített parancsok (`grep`, `sed`, `awk`, `less`, `diff`, `zip` és a többi) és az `mc` is saját megvalósítások: a nevük és
a használatuk a megszokott, de nem az eredeti programok átiratai, és nem minden kapcsolójukat ismerik.

## Mit tud? (1.33.4)

- **Bash nyelv:** változók, tömbök, függvények, ciklusok, `if` és `case`, csövek, átirányítás, `$(...)`, `trap`, `select`, `.sh` parancsfájlok.
- **Több mint 120 beépített parancs**, köztük `ls cp mv rm find grep sed awk sort uniq cut tr head tail diff split join comm fold xargs expr`.
- **Midnight Commander-szerű fájlkezelő (`mc`), saját fejlesztés, a linuxos `mc` kezelését követi:** két panel, menüsor legördülő menükkel (SHIFT+F1), gombos ablakok, az ismert ESC és CTRL+X billentyűk, gyorslista, CTRL+O, szűrő, rendezés, könyvtárfa, kilenc színtéma, a fájlok típus szerint színezve, keresés vagy egy parancs találatai a panelben, másolás, mozgatás, törlés, keresés, könyvtárak összehasonlítása, saját menü. A **ZIP és a lemezkép (`.img`, `.dsk`) könyvtárként nyílik meg**, és mindkettőbe **írni is lehet**.
  Beállítható, melyik kiterjesztést mi nyissa meg (`mc.ext`).
- **Szövegszerkesztő a linuxos `mcedit` mintájára (`mcedit`):** ugyanaz a kék képernyő, menüsor és billentyűzet. Blokkok és oszlopos blokkok, keresés és csere reguláris kifejezéssel is, visszavonás és újra, színes `.sh`, `.bas` és `.asm` forrás, több fájl egyszerre, makrók, könyvjelzők, saját menü. 65 000 bájtos szövegekig, 256 KB memóriától.
- **Fájlnéző a linuxos `mcview` mintájára (`mcview`, az `mc`-ben F3):** szöveg és szerkeszthető hexa nézet, keresés reguláris kifejezéssel is, ugrás, könyvjelzők. Az EPBASH saját nézője, a `less` is megmaradt; a `VIEWER` változóval választhatsz, az EPVI vagy bármilyen parancs is lehet.
- **Táblázatkezelő (`sheet`, az `mc`-ben ENTER a `.csv` fájlon):** cellák, képletek (`SUM`, `AVG`, `IF`, `ROUND` és társaik), rendezés, sorok és oszlopok beszúrása, a PC-vel közös `.csv` formátum.
- **Foltok (`patch`):** a `diff` kimenetét alkalmazza a fájlokra, elcsúszott soroknál is, visszafelé is.
- **A gép vizsgálata:** `sysinfo` (a gép adatai: ROM-ok, memória, meghajtók), `top` (élő kép a memóriáról és a processzorról), `memtest` (hibás memória keresése), `bench` (sebességmérés), `keytest` (billentyűk és botkormányok próbája).
- **Lemezképek és floppyk (`dsk`):** új lemezkép készítése, fájlok bele, floppy mentése képfájlba és vissza.
- **Két fájl egymás mellett (`mcdiff`, az `mc`-ben CTRL+X CTRL+D):** színes eltérések, amelyeket egyenként átvehetsz bármelyik oldalra, visszavonással és mentéssel. 16 000 soros fájlokig.
- **Z80 assembler (`asm`):** teljes utasításkészlet, címkék, kifejezések, `include`, `incbin`, fordítási lista. `asm -r` rögtön futtatja a programot.
- **BASIC-fordító (`basc`):** egy IS-BASIC programból önálló, 4–40-szer gyorsabb `.COM` programot készít. A shell és a BASIC nélkül is fut, a képernyőre is gyorsan ír, és `CHAIN`-nel több program is egymásba fűzhető. `basc -r` rögtön indítja; az EPVI-ben a `:run!`, az EPBA-ban a SHIFT+F5.
- **Több fájlból álló program (projekt):** a `PROJECT.PRJ` felsorolja a forrásokat; az `asm`, a `:run` és a `:debug` bármelyik fájlból a teljes programot fordítja, hiba esetén a hibás fájl nyílik meg.
- **Programírás egy helyen:** az EPVI-ben a `:run` lefordítja és futtatja az assembly forrást, hiba esetén a hibás sorra áll; a `:debug` az **EPZ80** oktató- és debuggerprogramban nyitja meg.
- **BASIC tanulás és hibakeresés:** az **EPBA** leckékkel tanítja az IS-BASIC-et, és soronként előre-hátra léptet egy `.bas` programot (`epba jatek.bas`, az EPVI-ben `:debug`). A benne lévő gépi kódot az EPZ80 mutatja, az eredmény visszakerül a BASIC-be.
- **Visszafejtő (`dasm`):** egy `.com` programból olvasható assembly forrást készít címkékkel, amelyet átírhatsz, és az `asm` újra lefordít. A nézőben a `d` gomb azonnal utasításként mutatja a bájtokat.
- **Gyorsnézet az `mc`-ben (CTRL+Q):** a másik panel mindig azt mutatja, amin a kurzor áll: szöveg eleje, ZIP tartalma, játék címe és éve, zene szerzője, kép mérete.
- **Színes forráskód a nézőben:** a `.bas`, `.asm` és `.sh` fájlokban a kulcsszavak vastagok, a megjegyzések kékek (`less`, gyorsnézet).
- **Hexa szerkesztő (`hexedit`, az `mc` nézőjéből `e`):** bájtok átírása hexában vagy szövegként, keresés, visszavonás.
- **Kártyaellenőrző (`check`):** megnézi a FAT hibáit, megkeresi a kétszer meglévő fájlokat, és megmutatja, mi foglalja a helyet. Partícióra, floppyra és lemezképre is jó.
- **Tömeges átnevezés (`ren`, az `mc`-ben F6):** minta szerint, sorszámmal, cserével. Előre ellenőriz, meglévő fájlt nem ír felül.
- **Külső botkormány:** a parancssor, az `mc`, a `games` és a többi beépített program joystickkal is kezelhető.
- **Játékindító (`games`):** összegyűjti a kártya játékait, kezdőbetű szerint lecsukható csoportokba; a név elejét begépelve megtalálod, ENTER indítja, kilépés után ide jön vissza.
  Kiírja a játékok **címét, évét, kiadóját és irányítását** egy 3900 játékot ismerő adatbázisból, elöl a **kedvencek** és az utoljára indítottak. F7-re **a játék képe** is megjelenik.
- **Keresés az egész kártyán (`locate`):** listából, szinte azonnal, az összes partíción.
- **BASIC programok listája:** az F3, a `less` és a `cat` az elmentett IS-BASIC programot olvasható listaként mutatja, a `grep` is keres benne.
- **Rajzprogram (`paint`):** `.pic` képek készítése és javítása 2, 4 és 16 színben, nagyítóval, alakzatokkal, kitöltéssel, szöveggel, kivágással, soronként átkeverhető színekkel.
- **Zeneszerkesztő (`compose`):** háromszólamú zene a Dave hangjára, a billentyűzet a zongora; szabványos ProTracker 3 (`.pt3`) fájlt ment.
- **Képnézegető (`pic`):** EP128-as képek (IVIEW, VLOAD) és Spectrum képernyők, vetítés is. A `tools/kep.py` a PC-n fotóból készít EP128-as képet.
- **Zenelejátszó (`play`):** Spectrumos és Atari ST-s zenék (`.pt3 .stc .psg .ym .vtx .ay`) a Dave hangján, **színes oszlopokkal vagy vízből felszálló, tükröződő hangokkal**, lejátszási listával (`.m3u`) és véletlen sorrendben is.
- **Hangfájlok:** `.wav`, és a Linuxon futó `tools/hang.py`-vel **MP3-ból** készített `.epa`.
- **Számológép, naptár, teendők:** `bc` tetszőleges pontossággal (a GNU `bc` nyelve), `cal`, `todo` dátummal és ismétlődő napokkal.
- **Biztonsági mentés (`sync`):** csak az új és megváltozott fájlokat másolja át egy másik könyvtárba vagy partícióra.
- **Diagnosztika teljes képernyőn (EPDIAG, `epdiag`):** a gép minden adata F1–F8 nézetekben, memóriatérkép, meghajtók, chipek, sebességmérés, tesztek, mentés szövegfájlba.
- **A `help` a telepített programokat is mutatja:** a shell parancsai alatt külön blokkban ott van, ami a `PATH` könyvtáraiból indítható (`epvi`, `epz80`, `epba`, `epdiag` és a többi).
- **Verziószám egy sorban:** `epvi -v`, `epz80 -v`, `epba -v`, `epdiag -v`, `epsuite -v`, `bash -v` (a `--version` is jó); az összes telepített program verziója: `epsuite --all-versions`.
- **SD-kártya, sok partíció:** a `df` kiírja a partíciók nevét és szabad helyét, az `mc`-ben a CTRL+L listájában a meghajtó betűje azonnal odavisz.
- **Tömörítés:** `zip` (az `mc`-ből is; meglévő ZIP-hez hozzáad, cserél, töröl belőle), `unzip`, `tar` (`.tar` és `.tgz`), `gunzip`, `zcat`. A hosszú neveket 8+3 karakteresre alakítja.
- **Védett lemez:** amit a shell éppen ír, azt nem lehet közben felülírni vagy törölni, és programindítás vagy kilépés előtt minden nyitott fájl a lemezre kerül. Külön tesztek ellenőrzik, hogy a FAT ép marad-e.
- **EXDOS 3.0 és FAT16:** 32 MB-nál nagyobb partíciókkal is működik, a `check` ezeket is ellenőrzi (az emulátorban kipróbálva).
- **Végleg törölt fájl visszahozása (`undelete`):** megmutatja, mi hozható még vissza, és kimenti. A törölt helyhez nem nyúl, csak olvas.
- **Kuka (`trash`):** a törölt fájl visszahozható, az `mc` F8 is felajánlja.
- **Angol és német gépen is** ugyanúgy működik, a `[ ] { } \ | ~ @` jelek a német gépen is olvashatók.
- **Ékezetes betűk írása** a parancssorban, az `mc`-ben és a beépített szerkesztőben: ALT + magánhangzó.
- **Képernyővédő (`saver`):** nagy óra, mutatós óra, csillagok, hóesés, vonalak, hulló betűk; magától is elindul.
- **Saját fájlnéző (`less`):** lapozás előre és hátra, keresés, hexa nézet. A fájl méretét nem korlátozza a memória.
- **Kézikönyv a gépen (`man`), magyarul és angolul:** 113 oldal, példákkal; a `bash.rc`-ben `LANG=EN` vagy `LANG=HU` választ. **Ékezetes magyar betűk** a képernyőn (UTF-8 szövegekből).
- **Kényelmes parancssor:** előzmények, visszakeresés, és TAB, amely tudja, mi illik a parancshoz (a `cd` után csak könyvtárak); a listából nyilakkal is lehet választani.
- **Programindítás:** `.com` és `.bas` programok a shellből és az `mc`-ből, kilépés után a legtöbb visszatér a shellbe. Az EPVI rögtön a megadott fájllal indul.
- **BASIC, oda és vissza:** a `basic` az IS-BASIC-be visz, a `:bash` a shellbe. Az EPVI-ben a `:run` futtatja a szerkesztett BASIC-programot, onnan az `:epvi` a szövegbe visz vissza.
- **Három szerkesztő:** a kis `edit` a shellben, az `mcedit`, és külön programként az EPVI (vim).
- **Gépigény:** Enterprise 128 EXDOS-szal; 128 KB is elég, a bővített memóriát (1,6 MB-tal kipróbálva) kihasználja.

![Shell](kepek/shell.png)
![Az mc, a Midnight Commander-szerű fájlkezelő](kepek/mc.png)
![Az mcedit, színes assembly forrással](kepek/mcedit.png)
![awk, select, trap](kepek/awk.png)
![A kézikönyv](kepek/man.png)
![ZIP az mc-ben](kepek/mc_zip.png)
![Játékindító](kepek/games.png)
![Képnézegető](kepek/pic.png)
![Partíciók](kepek/drives.png)

## Kész csomag, fordítás nélkül

A kiadás mellett ezek a kész fájlok tölthetők le. A forrásból a `./release.sh` készíti el őket a `build/` mappába; a git repóban nincsenek benne.

| Fájl | Mire való |
|---|---|
| `epbash_1.33.4_sdkartya.zip` | **az SD-kártyára**: a shell, a kézikönyv, az automatikus indítás és a minták |
| `epbash.img` | 1,44 MB-os indító lemezkép emulátorhoz |
| `epbash720.img` | 720 KB-os indító lemezkép valódi hajlékonylemezre, az `mcedit`, az `mcview`, a `patch`, a `sheet`, a `top`, a `basc` és a `compose` nélkül, kevesebb mintával |
| `EPBASH_kezikonyv.pdf` | részletes kézikönyv képernyőképekkel |
| `BASH.COM`, `BASH.MAN`, `BASHEN.MAN`, `GAMES.DAT` | csak a shell, a magyar és az angol kézikönyve és a játékok adatai, például frissítéshez |

**Ajánlott telepítés: az EPSUITE csomaggal.** Az EPBASH, az EPVI, az EPZ80, az EPBA és az EPDIAG együtt van benne, és a gépen futó telepítő teszi fel azt, amelyiket kijelölöd:

1. Másold az `EPSUITE_<verzió>.zip` `EPSUITE` mappáját a kártya valamelyik partíciójának gyökerébe.
2. Az IS-BASIC-ben: `LOAD "\EPSUITE\EPSUITE.COM"`.
3. SPACE-szel jelöld ki az EPBASH-t, és ha kell, az indítását bekapcsoláskor, majd ENTER.

Frissíteni is így a legegyszerűbb, a beállításaid megmaradnak. Az EPBASH a többi program nélkül is teljes.

**Kézi telepítés SD-kártyára:**

1. Dugd a kártyát a PC-be, és nyisd meg az első partícióját (Linuxon `lsblk` mutatja, melyik az).
2. Ha van rajta `EXDOS.INI`, `BASH.RC`, `MC.MNU` vagy `MC.EXT`, mentsd el, mert a csomag ezeket felülírja.
3. Csomagold ki a ZIP-et a partíció gyökerébe: `unzip epbash_1.33.4_sdkartya.zip -d /a/kartya/partíciója`
4. Válaszd le a kártyát (`sync`, majd `umount`), és tedd vissza az Enterprise-ba.
5. Bekapcsolás után nyomj egy billentyűt az ENTERPRISE feliratnál, és a shell elindul. Ha a BASIC jelenik meg: `load "bash.com"`.

**Kézi frissítés:** elég a `BASH.COM`-ot, a `BASH.MAN`-t és a `BASHEN.MAN`-t lecserélni, és 1.7 után a `GAMES.DAT`-ot melléjük másolni, így a beállításaid megmaradnak. A fájlok mindig ugyanabból a kiadásból legyenek.

**Emulátorban:** a repó mappájában `./epbash.sh`; a mellette lévő vagy a `build/` mappában készült `epbash.img`-et indítja.

**Részletes kézikönyv PDF-ben, képernyőképekkel:** `EPBASH_kezikonyv.pdf` (a `./docs.sh` készíti el).
Az újdonságok használattal együtt: [UJDONSAGOK.md](UJDONSAGOK.md), bemutató videó az 1.6 és az 1.18 közötti újdonságokkal: `epbash_1.18_bemutato.mp4` (a kiadás mellett, nem a repóban).

## 1. Mi kell hozzá, hogyan indul

- Enterprise 128 **EXDOS**-szal (lemezvezérlő vagy SD kártyás illesztő). EXDOS nélkül hibaüzenettel leáll.
- 128 KB memória elég. Ami e fölött van, azt is használja: a program részei bent maradnak a memóriában, a csövek a szabad
  memóriát használják, az előzménylista és az `mc` fájllistája külön 16 KB-os szegmenst kap.
- A `BASH.COM` bármelyik meghajtó vagy partíció gyökerében vagy `\BIN` könyvtárában lehet. Futás közben is tölt belőle, ezért magától megkeresi. A többi fájlja (`BASH.MAN`, `BASHEN.MAN`, `GAMES.DAT`, `BASH.RC`, `MC.MNU` ...) mellette legyen, akárhonnan indítod.

Indítás BASIC-ből: `load "bash.com"`, vagy EXDOS-parancsként: `:load bash.com`. IS-DOS-ból ne indítsd: a `BASH.COM` EXOS-program, nem IS-DOS-os.
Másik partícióról is indul, például `load "q:\bash.com"`; az aktuális könyvtár közben nem változik. Ha a shell másik alkönyvtárban van (nem a gyökérben és nem a `BIN`-ben), előbb lépj oda a `:cd` paranccsal.

### Automatikus indítás bekapcsoláskor

1. Másold a `BASH.COM`-ot a kártya vagy a lemez gyökerébe.
2. Hozz létre ugyanott egy `EXDOS.INI` nevű szövegfájlt ezzel az egy sorral:

       LOAD BASH.COM

   Ezt a shellből is megteheted: `echo "LOAD BASH.COM" > /exdos.ini`. **Ez felülírja a meglévő fájlt.**
   Ha már van `EXDOS.INI`-d, a végére írd a sort: `echo "LOAD BASH.COM" >> /exdos.ini`.
   PC-n is elkészítheted, egyetlen sornál a Linuxos és a Windowsos sorvége is jó.
3. Kapcsold ki, majd be a gépet. A bejelentkező képernyőn nyomj meg egy billentyűt, és a shell indul.

- Ha a `BASH.COM` a `BIN` könyvtárban van, a sor ez legyen: `LOAD \BIN\BASH.COM`.
- **Rögtön az `mc` induljon:** tegyél a gyökérbe egy `BASH.RC` nevű fájlt, benne egy `mc` sorral: `echo mc >> /bash.rc`.
- **SD-kártyán** az első partíció gyökerébe kerüljön a `BASH.COM` és az egysoros `EXDOS.INI` is. A kártyakezelő (SDEXT) emulált gépén ez az `F:`, és ez az induló meghajtó; ott így magától indult.
- **Ha a shell nem az induló meghajtón van**, az `EXDOS.INI` az induló meghajtóra kerüljön, ezzel az egy sorral: `LOAD G:\BASH.COM`. Ha azt szeretnéd, hogy a shell rögtön a saját meghajtóján álljon, két sorral. Az induló meghajtó az, amelyiket bekapcsolás után a BASIC-ben a `:dir` kilistázza.

  ```
  G:
  LOAD BASH.COM
  ```

  Kétsoros fájlnál **Windowsos sorvég (CR LF) kell**, különben a gép a BASIC-ben marad. Linuxon: `printf 'G:\r\nLOAD BASH.COM\r\n' > EXDOS.INI`.
- **Kikapcsolás:** töröld az `EXDOS.INI`-ből a `LOAD BASH.COM` sort. Egyszeri kilépés a BASIC-be: `exit`.
- Ha a shellben állva nyomsz RESET-et, a BASIC indul, nem a shell. Onnan `load "bash.com"` hozza vissza.
- A shell valódi gépen, SD-kártyáról is működik. Az automatikus indítást emulátorban próbáltam, lemezről és SD-kártyáról: ha a gépeden nem indul el magától, az `EXDOS.INI`-t valószínűleg más meghajtón keresi.

A mellékelt lemezképen (`epbash.img`, 1,44 MB) az automatikus indítás már be van állítva; rajta van néhány mintaparancsfájl (`/demo`) és az EPVI (`/bin`) is. A `csendes.ym` karácsonyi ének, a `zene.m3u` lista és az EPZ80 csak az SD-csomagban van. A shell az 1.16-ban már akkora, hogy 720 KB-ba az EPVI nem fér mellé, ezért lett nagyobb a lemezkép; valódi lemezre az `epbash720.img` való, azon az EPVI és az `mcedit` nincs rajta.

Ha van `bash.rc` az indulási könyvtárban, az induláskor lefut. Ide kerülhetnek az aliasok és a beállítások (`PATH`, `PS1`).

### Futtatás emulátorban (ep128emu)

A shellnek EXDOS-os gép és lemez kell, ezért a `FILE:` eszközről (az `ep128 mappa` indítóval) nem indul.

Előfeltétel: az emulátor az `ep128emu_telepito.sh`-val telepített ep128emu legyen (`~/ep128emu`). Más helyen lévő emulátorhoz: `EP128EMU=/hol/van bash epbash.sh`.
1. Tedd az `epbash.img` és az `epbash.sh` fájlt egy mappába, például ide: `~/ep128emu/games/epbash/`.
2. Indítás: `bash ~/ep128emu/games/epbash/epbash.sh`
3. Várd meg a memóriatesztet (512 KB-nál kb. 25 másodperc), majd az ENTERPRISE feliratnál nyomj SPACE-t. A shell magától indul.

- Ha magad fordítottad, nem kell másolni semmit: a forrás mappájában `./epbash.sh` a `build/epbash.img`-et indítja.
- 1,6 MB memóriával: `EP_RAM=1600 bash epbash.sh`, 128 KB-tal: `EP_RAM=128 bash epbash.sh`. Amerikai PC-billentyűzet: `EP_KBD=US`.
- Saját programok a meglévő lemezképre: `bash epbash.sh JATEK.COM JATEK.DAT`, vagy egy egész mappa: `bash epbash.sh ~/ep128emu/games/hami`.
  A fájlok a `/bin` könyvtárba, a mappák a gyökérbe kerülnek (kell hozzá az `mtools` csomag). A letöltött lemezképen kb. 620 KB szabad.
- Második lemez a B: meghajtóba: `EP_B=masik.img bash epbash.sh`. A shellben `b:` vált át rá, az `mc`-ben a CTRL+L.
- Új, üres lemezkép (1,44 MB), a shellben `dsk new masik.img 1440`, Linuxon: `dd if=/dev/zero of=masik.img bs=1024 count=1440 && mformat -i masik.img -f 1440 -c 4 ::`
- A neveket 8+3 karakteresre válaszd, a hosszabbakat az EXDOS lerövidítve mutatja.
- A lemezre írt fájlok megmaradnak az `epbash.img`-ben. Új verzió letöltése előtt mentsd el a régi képet, ha kell belőle valami.
- Az indító nélkül: File > Configuration > Load from ASCII file (`~/ep128emu/share/ep128emu/config/ep128uk/EP_128k_EXDOS.cfg`), Options > Disk > Configure (az A: meghajtóba az `epbash.img`), majd CTRL+F11.
- **A RESET gomb az emulátorban az F11.**
- **Lassú a betöltés?** Az ep128emu a lemez sebességét is valósághűen utánozza. A bal ALT+W kikapcsolja a sebességkorlátot, a bal ALT+E visszaállítja a rendes sebességet.
- **Az F9 és az F10 az emulátoré.** Az ep128emuban az F10 a szünet: a gép megáll, mintha lefagyott volna, és még egy F10-re folytatja. Az F9 a megjelenítés módját váltja, az F11 a RESET, az F12 képernyőképet ment. Az Enterprise 128-on csak F1–F8 van, ezért az `mc`, az `mcedit`, az `mcview` és a `sheet` menüje a **SHIFT+F1** (vagy ESC `9`), a kilépés a **SHIFT+F2** (vagy ESC `0`).

## 2. A legfontosabb tudnivalók

- **Meghajtóváltás:** `f:` vagy `cd f:/`. Több partíciós SD-kártyán minden partíció külön meghajtó; a `df` kiírja mindegyik nevét, méretét és szabad helyét (`df g:` csak egyet), az `mc`-ben a CTRL+L listájában elég a meghajtó betűjelét leütni.
- **Programindítás:** a program neve elég (`epvi` vagy `epvi.com`). A keresés a `PATH` könyvtáraiban történik, az elválasztó itt `;`
  (a `bash.rc`-ben add meg, például `PATH=".;q:/bin;q:/epsuite"`; idézőjel kell; ami nincs meg a kártyán, azt a shell kihagyja). Ha a program kilép, **visszatérsz a shellbe** (lásd a következő fejezetet).
- **BASIC:** a `basic` (vagy `:basic`) átvisz az IS-BASIC-be, a `jatek.bas` vagy a `basic jatek.bas` be is tölti és elindítja a programot. A BASIC-ből a **`:bash`** hoz vissza (lásd lejjebb).
- **Szerkesztés EPVI-vel:** `epvi level.txt` rögtön a fájllal indul.
- **Parancsfájl:** `./hello.sh`, `hello`, `sh hello.sh a b`, vagy `. hello.sh` (az aktuális környezetben).
- **EXOS- és EXDOS-parancsok** kettősponttal: `:dir`, `:format b:`, `:help`.
- **Útvonalak:** `/` és `\` is jó a könyvtárak közé, meghajtó: `b:/dir/fajl.txt`. A nevek 8+3 karakteresek, a kis- és nagybetű mindegy.
- A STOP billentyű (vagy CTRL+C) megszakítja a futó parancsot.
- **Lemezhibák:** ha megtelt a lemez, nincs lemez a meghajtóban, írásvédett a lemez vagy a fájl, a parancs hibát ír ki (`Disk full`, `Not ready`, `Write protected disk`, `Read only file`), és a `$?` értéke 1 lesz.
- **Hiba a parancsfájlban** (például osztás nullával vagy elfogyott memória): csak az aktuális sor marad abba, a parancsfájl a következő sorral folytatódik. Szintaktikai hibánál és STOP-nál az egész leáll. Ha minden hibánál álljon meg: `set -e`.
- Az első sor mutatja a build számát és a git azonosítót.

### Visszatérés a programokból (1.1-től)

Az első program indításakor a shell egy kis része (egy EXOS rendszerbővítő) a memóriában marad. Amikor a program kilép a BASIC-be,
ez visszatölti a shellt. Megmarad a könyvtár, a változók, az aliasok, az előzmények, és az `mc` két panelje a kijelölt fájllal együtt.

- **RESET:** ha a programból nem lehet kilépni, nyomd meg egyszer a RESET gombot, ez is a shellbe visz vissza. Kétszer gyorsan
  megnyomva a gép a szokásos módon újraindul. Ha a program elrontotta a rendszer memóriáját vagy saját RESET-címet állít be, a RESET egyszerre is
  újraindíthatja a gépet, illetve a programot.
- **BASIC-ből indított program** a BASIC-be lép vissza, nem a shellbe. Az `exit` után a shell sem jön vissza magától, de a BASIC-ben a `:bash` újraindítja (192 KB-tól; `BASHRET=0` esetén nem).
- `exec program`: visszatérés nélkül indít, a program a BASIC-be lép ki.
- `BASHRET=0` kikapcsolja a visszatérést (tedd a `bash.rc`-be, ha mindig így kell). A rezidens rész 16 KB-ot foglal a gép kikapcsolásáig vagy a teljes újraindításig.
- **192 KB-nál kisebb gépen** (pl. 128 KB) a visszatérés alapból ki van kapcsolva, mert a 16 KB hiányozhat a programnak (a THE DEEP például nem indul el így).
  Bekapcsolás: `BASHRET=1`. Az EPVI így 128 KB-on is működik, de a visszatérés hajlékonylemezről kb. fél percig tart (bővített memóriával kb. 6 másodperc).
- **Kipróbálva** (emulátorban, 1,6 MB-tal): EPVI, THE DEEP, HAMI. Mások játékaival nem próbáltam.
- **EPVI fájllal:** `epvi fajl.txt` (vagy `vi fajl.txt`) megnyitja a fájlt, `:q` után a shellben vagy az `mc`-ben vagy. Az EPVI-hez nem kellett
  hozzányúlni: a shell begépeli neki az `:e fajl.txt` parancsot. Egy fájlt lehet megadni. Más programnak nem tud paramétert átadni.
  128 KB-os gépen ilyenkor a visszatérés is bekapcsol (kivéve `BASHRET=0` esetén).
- Ami elvész: a futó parancsfájl hátralévő része, a kézzel megadott függvények és a `set` beállításai. A `bash.rc` visszatéréskor is lefut, ezért
  a függvényeket oda érdemes tenni. A benne lévő `mc` és programindítás ilyenkor kimarad.
- **BASIC-programok:** a `.bas` fájl (tömör vagy szöveges; a szöveges soroknak CR LF a vége, a shellben: `printf '10 PRINT "HELLO"\r\n' > h.bas`) az IS-BASIC-ben indul el, az `mc`-ből ENTER-rel is. A program végén a BASIC-ben maradsz, hogy lásd
  az eredményt; a **`:bash`** parancs hoz vissza a shellbe vagy az `mc`-be, ugyanoda, ahonnan indítottad. A `basic` fájlnév nélkül csak a BASIC-et
  nyitja meg, onnan is `:bash` a visszaút. A `:bash` akkor működik, ha bekapcsolás óta már futott a shell. Itt a RESET a BASIC-et indítja újra (a BASIC-program megmarad), utána is jó a `:bash`.
  Kipróbálva IS-BASIC 2.0 és 2.1, EXOS 2.0, 2.1 és 2.4 alatt, 128 KB-tal is.
- **BASIC-program futtatása az EPVI-ből (EPVI 1.12):** nyisd meg vagy írd meg a sorszámozott programot az EPVI-ben, és add ki a `:run` parancsot. A szöveget elmenti, és az IS-BASIC rögtön futtatja.
  A BASIC-ből az **`:epvi`** visszavisz a szövegbe, ugyanahhoz a sorhoz, a **`:bash`** pedig a shellbe. Ehhez az EPVI-t a shellből vagy az `mc`-ből kell indítani.

  | Hol vagy | Mit írj be | Hova jutsz |
  |---|---|---|
  | shell | `basic` vagy `:basic` | IS-BASIC |
  | shell, `mc` | `epvi prog.bas` (az `mc`-ben F4) | EPVI |
  | EPVI | `:run` | IS-BASIC, a program fut |
  | EPVI | `:q` | vissza a shellbe vagy az `mc`-be |
  | IS-BASIC | `:epvi` | vissza a szövegbe |
  | IS-BASIC | `:bash` | a shellbe vagy az `mc`-be |

- **Assembly program írása és futtatása (EPVI 1.13-tól):** ugyanez `.asm`, `.z80` és `.s` fájllal. Lásd az 5. fejezetben: Z80 assembler.

- A `BASH.COM` maradjon a lemezen ott, ahonnan indítottad, vagy legyen a gyökérben vagy a `/bin` könyvtárban.

## 3. Sorszerkesztő

| Billentyű | Hatás |
|---|---|
| botkormány balra, jobbra | mozgás; CTRL-lal szavanként, SHIFT-tel a sor elejére vagy végére |
| botkormány fel, le (CTRL+P, CTRL+N) | előzmények |
| CTRL+R | keresés az előzményekben (még egy CTRL+R: a következő találat) |
| TAB | kiegészítés: parancs, fájlnév, `$változó`; ha több lehetőség van, kilistázza (`epvi demo/` és TAB: a könyvtár fájljai) |
| **TAB még egyszer** (vagy le) | **választás a listából:** nyilak vagy TAB lépnek, ENTER vagy szóköz beírja, ESC visszalép, más billentyűvel folytathatod a gépelést |
| ERASE, DEL | törlés balra, jobbra |
| CTRL+A, CTRL+E | a sor eleje, vége |
| CTRL+U, CTRL+K, CTRL+W | törlés a sor elejéig, végéig, egy szó balra |
| CTRL+Y | az utoljára törölt rész vissza |
| CTRL+T | két betű cseréje |
| CTRL+L | képernyőtörlés |
| **SHIFT+3** | **a £**; ugyanez a jel Linuxon `#`, tehát a megjegyzés is ezzel kezdődik |
| ESC | a sor törlése |
| CTRL+D | üres sorban: kilépés |
| **ALT + magánhangzó** | **ékezetes betű**; ugyanazt többször nyomva a következő: `a` → á; `e` → é; `i` → í; `o` → ó, ö, ő; `u` → ú, ü, ű; utánuk ugyanezek nagybetűvel |

**A TAB figyeli a parancsot.** `cd`, `rmdir`, `mkdir` után csak könyvtárakat ajánl; `epvi`, `edit`, `cat`, `less`, `grep` és a többi szöveges parancs után
kihagyja a programokat, képeket és tömörített fájlokat; `play` után a zenéket, `check` és `dsk` után a lemezképeket, `unzip` után a ZIP-eket, `tar` után a `.tar` és `.tgz`, `basic` után a `.bas` fájlokat, `man` után a parancsok nevét mutatja.
Könyvtárat mindig felajánl. Ha semmi sem illik, minden fájlt felsorol. Aliasokkal is működik (`epvim`). Egyszerre legfeljebb 100 nevet mutat.

![TAB](kepek/tab.png)

Az előzmények a `bash.his` fájlban maradnak meg. Az `epvi`, az `epz80` és az `epba` indulása előtt a shell nem ír a lemezre, mert úgy gyorsabb: a legújabb sorok ilyenkor a memóriában várnak, és csak a kikapcsolás viszi el őket, ha a programból már nem térsz vissza. A mentés kikapcsolása: `HISTFILE=` a `bash.rc`-ben.

## 4. A nyelv

- **Vezérlés:** `if elif else fi`, `for x in ...`, `for ((i=0;i<9;i++))`, `while`, `until`, `case ... esac`,
  `select x in ...` (menü), `{ ...; }`, `( ... )` alshell, `break n`, `continue n`, `&&`, `||`, `!`, `;`, `time`.
- **Függvények:** `f() { ...; }`, `function f { ...; }`, `local`, `return`, `$1..$9`, `${10}`, `$#`, `$@`, `$*`, `shift`.
- **Átirányítás:** `<`, `>`, `>>`, `2>`, `2>&1`, `&>`, `&>>`, `<<VEGE`, `<<-`, `<<<szöveg`, `n>fájl`, `/dev/null`, `/dev/tty`.
- **Csövek:** `a | b | c`, `|&`. A tagok eredménye a `PIPESTATUS` tömbben van.
- **Kifejtés:** `$v`, `${v}`, `${v:-alap}`, `:=`, `:?`, `:+`, `${#v}`, `${v#minta}`, `##`, `%`, `%%`, `${v/mit/mire}`, `//`, `/#`, `/%`,
  `${v:honnan:hossz}`, `${v^}`, `^^`, `,`, `,,`, `${v@U}`, `@u`, `@L`, `${!v}`, `${!kezdet*}`, `$(parancs)`, `` `parancs` ``, `$(<fájl)`, `$((számítás))`,
  `~`, `{a,b}`, `{1..10}`, `{1..9..2}`, `{a..e}`, `'...'`, `"..."`, `$'...\n'`.
- **Fájlnévminták:** `*`, `?`, `[a-z]`, `[!x]`.
- **Tömbök:** `a=(1 2 3)`, `a[5]=x`, `a+=(4)`, `${a[@]}`, `${#a[@]}`, `${!a[@]}`, `${a[@]:1:2}`.
- **Asszociatív tömbök** (szöveges index): `declare -A a`, `a[alma]=1`, `a=([alma]=1 ["két szó"]=2)`, `a+=([x]=3)`, `${a[alma]}`, `${a[$k]}`,
  `${!a[@]}` (a kulcsok), `${#a[@]}`, `unset 'a[alma]'`, `((a[$k]++))`, `[[ -v a[k] ]]`, `local -A`, `declare -p a`, `declare -u v` és `-l v` (mindig nagy- vagy kisbetűs). A kulcsok a felvétel sorrendjében jönnek. A listában a szóközös kulcsot
  tedd idézőjelbe: `["két szó"]=2`.
- **`select`:** `select x in egy kettő; do ...; done` számozott menüt ír ki, a választ a `REPLY`, a kiválasztott szót az `x` kapja. A kérdés szövege a
  `PS3`. Üres ENTER újra kiírja a menüt, `break` lép ki.
- **`trap`:** `trap 'parancs' EXIT` a parancsfájl, alshell vagy a shell végén fut le (STOP után is), `trap 'parancs' INT` a STOP (CTRL+C) megnyomásakor
  (utána a parancsfájl folytatódik; ha ki kell lépni, legyen benne `exit`), `trap 'parancs' ERR` minden sikertelen parancs után. `trap '' INT` letiltja a STOP-ot,
  `trap - INT` visszaállítja, `trap` vagy `trap -p` kiírja. Számmal is megy (0, 2). Más jelzések nevét elfogadja, de azok itt sosem érkeznek.
- **Számolás:** 32 bites egészek; `+ - * / % ** << >> & | ^ ~ ! && || ?: , = += ++ --`, összehasonlítások, `0x1F`, `017`, `2#101`; `((...))`, `let`.
- **Feltételek:** `[ ... ]`, `test`, `[[ ... ]]` mintával (`==`) és reguláris kifejezéssel (`=~`, `BASH_REMATCH`).
- **Különleges változók:** `$?`, `$$`, `$0`, `RANDOM`, `SECONDS`, `LINENO`, `PWD`, `OLDPWD`, `HOME`, `PATH`, `IFS`, `REPLY`, `PS1`, `PS2`, `PS3`, `PS4`.
- **Prompt (`PS1`):** `\w \W \u \h \s \t \A \d \v \n \$ \e \[ \]`. Színek: az ANSI-kódok közül 31 sárga, 32 zöld, 36 kék, 0 fehér.
- **`set`:** `-e -u -x -f` (vagy `-o errexit` stb.), `set -o pipefail` (a cső eredménye az utolsó hibás parancsé).

## 5. Beépített parancsok

**Shell:** `. source : alias unalias awk basic bash sh break continue builtin command cd pwd declare typeset local export readonly echo env eval exec
exit expr logout false true getopts help man history let mapfile readarray printf read return set shift test [ trap type unset`

**Fájlok**

| Parancs | Kapcsolók |
|---|---|
| `ls` | `-a -l -1 -r -t -S -h -d -p -R` |
| `cp`, `mv` | `-r` (könyvtár is), `-i` kérdez, `-v` kiírja, és nagy fájlnál mutatja, hol tart |
| `rm` | `-r -f -i -v`, végleges törlés |
| `trash` | törlés a kukába, `-l` lista, `-r` vissza, `-e` ürítés; lásd lejjebb |
| `games` | játékindító, lásd lejjebb |
| `ren` | több fájl átnevezése minta szerint, lásd lejjebb |
| `dsk` | lemezkép készítése és írása, floppy másolása, lásd lejjebb |
| `check` | kártya, lemez, lemezkép ellenőrzése, kétszer meglévő fájlok, helyfoglalás, lásd lejjebb |
| `sync` | mentés másik könyvtárba vagy partícióra, lásd lejjebb |
| `split` | nagy fájl darabolása: `-b 700k`, `-l sorok`, `-d`, `-a`; összerakni a `cat` tudja |
| `mkdir`, `rmdir`, `touch` | `mkdir -p` |
| `chmod` | `+w -w` írható, `+h` rejtett, `+s` rendszer, `+a` archív |
| `locate` | keresés az egész kártyán, listából: `-u` új lista, `-c` darabszám, `-n` legfeljebb ennyi; lásd lejjebb |
| `find` | `-name -iname -type f/d -size +10k -maxdepth -print -delete -exec ... {} ;` |
| `df` | az összes meghajtó, vagy csak a megadott (`df g:`) |
| `du`, `free`, `file`, `which`, `basename`, `dirname` | |

Az `ls` színei a képernyőn: könyvtár kék, program zöld, tömörített fájl sárga.

**Külső botkormány**

Az 1-es és a 2-es csatlakozóba dugott botkormány ugyanúgy működik, mint a gépbe épített: a parancssorban, az `mc`-ben, a `games` listájában, a menükben, a nézőkben és a szerkesztőkben.

| Joystick | Billentyű | Hatás |
|---|---|---|
| fel, le, balra, jobbra | nyilak | mozgás, nyomva tartva ismétel |
| tűzgomb röviden | ENTER | kiválasztás, indítás (a gomb elengedésekor) |
| tűzgomb + fel, le | SHIFT + fel, le | lapozás; az `mc`-ben és az `mcedit`-ben kijelölés |
| tűzgomb + balra | ESC | vissza, kilépés |
| tűzgomb + jobbra | TAB | a másik panel az `mc`-ben |
| tűzgomb nyomva tartva (kb. 1 másodperc) | SHIFT+F1 | a menü; a `games` listájában ugrás az elejére, onnan a végére |
| 2. és 3. gomb, ha van | ESC és TAB | |

Kikapcsolás: `JOY=0` (tartósan a `bash.rc`-be írva). Akkor kellhet, ha egér vagy más eszköz van a csatlakozóban, és magától mozog a kurzor. A botkormányt a `keytest` próbálja ki. A külön programok (EPVI, EPZ80, EPBA, játékok) maguk kezelik a botkormányt.

**Játékindító (`games`)**

Az első indításkor végignézi azokat a partíciókat, amelyeknek a neve `GAME`-mel kezdődik (ha nincs ilyen, az egész kártyát, SD-kártya nélkül az aktuális meghajtót), és összegyűjti a `.com` és `.bas` programokat.
A lista a `games.lst` fájlban marad, legközelebb azonnal megjelenik.

A játékok **kezdőbetű szerinti csoportokban** vannak. Hosszú listánál a csoportok csukva indulnak, és mindegyik mutatja, hány játék van benne, melyiktől melyikig; a számmal kezdődők a `0-9` csoportba kerülnek.
Kilépve egy játékból annak a csoportja nyitva marad. Ha minden játék elfér egy képernyőn, minden csoport nyitva van.

![Játékindító](kepek/games.png)

| Billentyű | Hatás |
|---|---|
| betűk | keresés a cím vagy a fájlnév elejére, a csoportot is kinyitja; ESC törli |
| fel, le; SHIFT + fel, le | mozgás; lapozás |
| jobbra, balra | a csoport kinyitása, becsukása |
| F3 | minden csoport kinyitása, becsukása |
| ENTER | csoporton: nyitás, zárás; játékon: indítás; kilépés után ugyanide jössz vissza (128 KB-os gépen a BASIC-be) |
| F2 | indítás a shell visszatérése nélkül, olyan játékhoz, amelyik különben nem indul el |
| F4 | a játék adatai: cím, év, kiadó, játékosok, irányítás, jegyzet; itt át is írhatod |
| F6 vagy INS | kedvenc be vagy ki |
| F7 | a játék képe |
| CTRL + fel, le | a lista eleje, vége |
| F5 | új lista, ha játékokat másoltál a kártyára (ugyanez: `games -r`) |
| ESC | kilépés |

![A játék adatai, F4](kepek/games_f4.png)

Elöl két külön csoport áll: a **Kedvencek** és az **utoljára indítottak**.

A címek, évek, kiadók és az irányítás a `GAMES.DAT` fájlból jönnek (3900 játék), amelynek a `BASH.COM` mellett kell lennie. A játékot a **fájlneve** alapján keresi meg, ezért másnak a kártyáján is működik,
a felismerhetetlen nevűeknél viszont csak a fájlnév látszik. Az adatok a Spectrum-eredetiről szólnak, az EP128-as átirat ettől eltérhet. Ami hibás vagy hiányzik, azt az F4-gyel írhatod át:
a saját adataid a `games.usr` fájlba kerülnek, ezt a frissítés nem írja felül, és másnak is odaadhatod.
A `GAMES.DAT` a [ZXDB](https://github.com/zxdb/ZXDB) nyílt adatbázisból készült (ODbL 1.0 licenc), a `tools/mkgames.py`-vel.

**Képek a játékokhoz (F7).** A kép neve a játéké, `.pic` vagy `.scr` végződéssel: a `dizzy.com` képe `dizzy.pic` vagy `dizzy.scr`. Két helyen keresi: a játék mellett, és a `BASH.COM` melletti `pics` könyvtárban.
A Spectrum `.scr` képernyők átalakítás nélkül jók. Más képből (például emulátorban készült képernyőképből) a PC-n készíthetsz: `tools/kep.py -o /a/kartya/pics DIZZY.png`.
A csomagban három minta van: THE DEEP, HAMI és ÁRADÁS.

![A játék képe, F7](kepek/games_f7.png)

Más helyről: `games g:/ h:/arcade`. A játékot a saját könyvtárából indítja, hogy megtalálja az adatfájljait.

**Kuka (`trash`)**

    trash regi.txt kepek     a kukába (a meghajtó /trash könyvtárába) teszi, könyvtárat is
    trash -l                 mi van benne, sorszámmal
    trash -r 2               a 2. visszakerül oda, ahonnan törölted (névvel is lehet)
    trash -e                 végleg kiüríti (kérdez)

Minden meghajtónak saját kukája van (`trash -l g:`). Az `rm` és az `mc` F8 „Delete” gombja végleg töröl. Ha mindig a kukát szeretnéd: `alias rm=trash` a `bash.rc`-be.

**Végleg törölt fájl visszahozása (`undelete`)**

| Parancs | Hatás |
|---|---|
| `undelete` | mi hozható még vissza ebben a könyvtárban (`-a`: azt is mutatja, ami már nem) |
| `undelete -i` | kérdez, és kihozza a kiválasztottat (az `mc`-ben SHIFT+F1, Command, Undelete files) |
| `undelete -o e: level.txt` | másik meghajtóra hozza ki; ez a biztosabb |

Törléskor az EXDOS csak a név első betűjét írja át, a tartalom addig marad meg, amíg más nem kerül a helyére. A lista megmondja: `good` jó eséllyel ép, `doubtful` darabokban lehetett (nézd meg), `overwritten` elveszett.
Az `undelete` a törölt helyet csak olvassa, és közönséges új fájlt ír. Amíg nem végeztél vele, ne írj arra a partícióra. Lemezképen is működik.

**Mentés (`sync`)**

    sync -n f:/ i:/mentes    csak megmutatja, mit másolna
    sync f:/ i:/mentes       átmásolja az új és a megváltozott fájlokat, alkönyvtárakkal együtt

Alapból semmit nem töröl. A `-d` a másolatból is törli, ami az eredetiben már nincs, a `-t` ugyanezt a kukába teszi. A méretet és a dátumot nézi, `-c`-vel a tartalmat is.
Ha a gép órája nincs beállítva, magától a tartalmat hasonlítja. Az `mc`-ben F2, majd `8`: az aktuális panelről a másikra ment.

**Kártya és lemez ellenőrzése (`check`)**

    check                    az aktuális meghajtó: hibák, kétszer meglévő fájlok, helyfoglalás
    check -f g:              csak a FAT hibái
    check -a -f              ugyanez az SD-kártya összes partícióján
    check -d g:/zene         kétszer meglévő fájlok egy könyvtárban
    check -s                 a legnagyobb könyvtárak, fájlok és fájlfajták
    check -r                 minden fájlt végigolvas
    check regi.dsk           lemezkép

A FAT-ban megtalálja az elveszett területeket, a több fájlhoz is tartozó részeket, a megszakadt vagy rossz hosszúságú fájlokat és a két FAT eltérését. **Csak olvas, semmit nem javít.** Ha hibát talál, a `$?` értéke 1;
javítani a PC-n érdemes, mentés után (`fsck.fat`). A kétszer meglévő fájloknál a tartalmat is összehasonlítja. Az `mc`-ben F2, majd `k`.
EXDOS 3.0-val 32 MB-nál nagyobb (FAT16) partíció is lehet. Ott az EXDOS a FAT-ot nem engedi közvetlenül olvasni, ezért a `check` minden fájlt végigkövet a kártyán: megtalálja a sérült, a hiányos és a közös területre
írt fájlokat, és kiírja, mennyi hely nem tartozik fájlhoz. A FAT két példányát itt nem hasonlítja össze. 60 MB-nyi fájlhoz kb. 2 perc kell.

![check](kepek/check.png)

**Tömeges átnevezés (`ren`)**

    ren "nyar##.*" *.pic     nyar01.pic, nyar02.pic ... (-s 10: 10-től)
    ren "*.bak" *.txt        más kiterjesztés
    ren "s/kep/foto/" kep*   csere a névben
    ren -n "mai_*" *.txt     csak megmutatja, mit tenne

A `*` a régi név, a pont után a régi kiterjesztés, a `#` jelek a sorszám jegyei, a `?` a régi név ugyanott álló betűje. Előbb mindent ellenőriz: ha két fájl kapná ugyanazt a nevet, ha már van ilyen fájl,
vagy a név nem fér 8+3 karakterbe, semmit nem nevez át. A mintát tedd idézőjelbe. A `#` a gép képernyőjén £, a SHIFT+3 írja. Az `mc`-ben jelöld ki a fájlokat, és az F6-nál a névbe írj `*` vagy `#` jelet.

![Átnevezés](kepek/ren.png)

**Lemezképek és floppyk (`dsk`)**

    dsk new jatek.dsk 720            új, üres lemezkép (360, 720 vagy 1440 KB)
    dsk add jatek.dsk hami.com kepek fájlok és könyvtárak bele; -d jatekok: abba a könyvtárba
    dsk rm jatek.dsk hami.com        törlés; dsk mkdir: új könyvtár; dsk free: szabad hely
    dsk read a: regi.dsk             a floppyról képfájl
    dsk write regi.dsk a:            a képfájl a floppyra

A `dsk write` **a floppy teljes tartalmát felülírja**, ezért előtte kérdez (`-y`: nem kérdez). A floppy legyen megformázva (`:format a:`), és ugyanakkora, mint a kép. Csak floppyra ír, a kártya partícióira nem.
Kibontani az `unzip lemez.dsk` tudja. A FAT12 és FAT16 képeket kezeli. Az emulátorban próbáltam ki, valódi floppyval még nem.

![Lemezkép](kepek/dsk.png)

**Keresés az egész kártyán (`locate`)**

    locate dizzy             minden, aminek a nevében benne van
    locate "*.pt3"           minta szerint
    locate -u                a lista újra, ha új fájlok kerültek a kártyára

Az első használatkor végigolvassa az összes partíciót, és a neveket a `BASH.COM` mellé, a `locate.db` fájlba írja. Utána a keresés már nem olvassa a könyvtárakat, ezért gyors.
Ha a mintában `/` van, a teljes névre illeszti (`locate "g:/*.bas"`). `locate -u g:/ h:/` csak ezeket veszi fel a listába. Az `mc`-ben **CTRL+W**.

![locate](kepek/locate.png)

**BASIC programok listája**

    less jatek.bas           lapozva; az mc-ben F3 (mcview)
    baslist jatek.bas        a képernyőre vagy fájlba
    grep -n GOSUB *.bas      a listájukban keres

Az IS-BASIC `SAVE` és `SAVE ALL` fájljait olyan alakban írja ki, mint a BASIC `LIST` parancsa. A `cat` csak a képernyőre ír listát, fájlba és csőbe az eredeti bájtokat adja.

![BASIC lista](kepek/baslist.png)

**Számológép és naptár (`bc`, `cal`)**

    echo "scale=10; 22/7" | bc          3.1428571428
    echo "2^200" | bc                   minden jegy pontos
    echo "obase=16; 255" | bc           FF
    bc -l                               szinusz s(x), koszinusz c(x), a(x), l(x), e(x)
    cal; cal -3; cal 12 2026; cal 2027  a hét hétfővel kezdődik, -s: vasárnappal

A `bc` a GNU `bc` nyelvét érti: `if while for`, saját függvények (`define`), tömbök, `sqrt length scale last read print`. Kilépés: `quit`.
A hosszú eredményt 69 karakterenként, sor végi `\` jellel töri, ahogy a GNU `bc`.

![bc és cal](kepek/bc.png)

**Teendők (`todo`)**

    todo add 2026-12-31 mentés       egyszeri; 12-24: minden évben; fri: minden pénteken
    todo add tomorrow elem a távirányítóba     today, tomorrow, +3 is jó
    todo                             a lista; todo -t: csak a mai és a lejárt
    todo done 2                      kész; todo rm 2: törlés; todo clean: az elkészültek ki

A lista a `todo.txt`, a `BASH.COM` mellett. Ha bekapcsoláskor látni szeretnéd a mai teendőket, tegyél egy `todo -t` sort a `bash.rc`-be. A dátumhoz a gép órája legyen beállítva (`date -s`).

![todo](kepek/todo.png)

**Képek (`pic`)**

![Képnézegető](kepek/pic.png)

    pic hajo.pic             egy kép
    pic -t 5 kepek/*.pic     vetítés, 5 másodpercenként lép

Ismeri az IVIEW tömörítetlen `.pic` képeit (2, 4 és 16 színű, váltottsoros is), a VLOAD képeit és a Spectrum `.scr` képernyőit. Bármelyik gomb a következő képre lép, a balra nyíl az előzőre, az ESC kilép.
Az `mc`-ben az ENTER és az F3 is ezt indítja, több kijelölt képet sorban mutat. 128 KB-os gépen a nagy váltottsoros képekhez nincs elég videomemória, erről üzenetet ír ki.

PC-s képből (jpg, png, gif) Linuxon készíthetsz EP128-as képet (Manjaro: `sudo pacman -S python-pillow python-numpy`):

    tools/kep.py foto.jpg                 foto.pic: 16 szín soronként, 160 x 240; fotókhoz
    tools/kep.py -m 4 rajz.png            4 szín soronként, 320 x 240; rajzhoz, szöveghez
    tools/kep.py -f -o /a/kartya/kepek *.jpg

A `-f` kitölti a képernyőt (a széleket levághatja), a `-s 368x288` nagyobb képet kér, a `-p` egy PC-n is megnézhető előnézetet is készít.

**Rajzolás (`paint`)**

![paint](kepek/paint.png)

`paint kep.pic` megnyitja vagy elkezdi a képet. Üzemmódok: `-16` 160×200, 16 szín (ez az alap), `-4` 320×200, 4 szín, `-2` 320×200, 2 szín, `-8` 320×200, 16 szín, de 8 pontonként csak kettő. Méret: `-s 80x64`.

| Billentyű | Hatás |
|---|---|
| nyilak, SHIFT+nyilak | mozgás, nyolcasával; nyomva tartva gyorsul |
| SPACE | rajzol; alakzatnál a két végpont |
| `d` `l` `r` `c` | rajz, vonal, téglalap, kör; SHIFT+R, SHIFT+C teli |
| `f` `s` `t` | kitöltés, festékszóró, szöveg |
| `1`–`8`; `,` `.`; `i` | ecset; szín; a kurzor alatti szín felvétele |
| `k`, SHIFT+K | a szín keverése az egész képen, vagy csak attól a sortól, ahol a kurzor áll |
| `g`, SPACE, `v`; `x` `y` | kivágás, lerakás, újra; tükrözés |
| `u`, `n` | visszavonás; teljes törlés |
| F1, F2, F3, ESC | súgó, mentés, mentés más néven, kilépés |

A kész képet a `pic` is megmutatja. A visszavonáshoz 256 KB kell. Az `mc`-ben F4 egy `.pic` fájlon ezt nyitja meg.

**Zeneszerkesztés (`compose`)**

![compose](kepek/compose.png)

`compose dal.pt3`. A `z x c v b n m` sor egy oktáv, felette a félhangok; a `q w e r t y u` sor a következő oktáv. `i` hangszer, `o` akkord, `k` hangerő, `,` és `.` oktáv, `a` csend, DEL törlés.
SPACE a mintát, ENTER a zenét játssza, közben a `V` a `play` színes nézete. A zene mintákból áll (16–64 sor); `f` új hely új mintával, `p` másik minta ide, `8`, `9` másolás és lerakás, `+`, `-` hangolás, F8 visszavonás.
Szabványos ProTracker 3 fájl készül. Visszatölteni csak az ezzel készült zenét lehet. 128 KB-nál 10 minta fér el, különben 24.

**Zene (`play`)**

    play demo/sail.pt3       lejátszás
    play -l zene/*.pt3       több szám, ismételve
    ls zene/*.pt3 > jo.m3u   lejátszási lista készítése
    play -z jo.m3u           a lista véletlen sorrendben

| Fájl | Mi ez | Memória |
|---|---|---|
| `.pt3`, `.psg` | ProTracker 3 és Vortex Tracker; a hangchip felvett regiszterei | 128 KB |
| `.ym`, `.vtx`, `.stc` | Atari ST és Spectrum zenék; Sound Tracker | 192 KB |
| `.ay` | Spectrum játékok zenéi, a saját lejátszóprogramjukkal; fájlonként az első dal | 256 KB |
| `.wav` | hangfelvétel, 8 vagy 16 bites PCM, mono vagy sztereó | 128 KB |
| `.epa` | MP3-ból készített hangfelvétel (lásd lejjebb) | 128 KB |

SPACE szünet, jobbra és balra a következő és az előző szám, ESC vége. Az `mc`-ben az ENTER indítja.

**Nézetek:** a **V** gomb lép a szöveges kijelzés, a **színes oszlopok** (hangmagasság szerint, mint a régi MIDI-lejátszókban) és a **vízből felszálló hangok** között. Mindkét képen alul vízfelszín van: visszatükrözi a képet, és ahol új hang szólal meg, felvillan és fodrozódik. A `play -v` rögtön a színes nézettel indul. Hangfelvételnél nincs nézet.

![Színes oszlopok](kepek/play_savok.png)
![Vízből felszálló hangok](kepek/play_hangjegyek.png)

**MP3 az Enterprise-on.** MP3-at a gép nem tud lejátszani, ahhoz túl lassú. Linuxon viszont átalakíthatod (Manjaro: `sudo pacman -S ffmpeg python`):

    tools/hang.py dal.mp3                 dal.epa, 11 kHz, percenként kb. 330 KB
    tools/hang.py -r 8000 dal.mp3         kisebb és tompább, percenként 240 KB
    tools/hang.py -s 60 -t 30 dal.mp3     30 másodperc, az első perc után
    tools/hang.py -w elo.wav dal.mp3      meghallgatható a PC-n, mielőtt felmásolod

A hang mono, kb. telefonnál valamivel jobb minőségű. 1,6 MB memóriával 4 perc fér be egyszerre; ami hosszabb, azt részletekben játssza, közte rövid szünettel. Az ffmpeg más formátumait (ogg, flac, m4a) is elfogadja.
Hangfelvétel közben a gép csak a hanggal foglalkozik: ESC a vége, a nyilak léptetnek, szünet nincs. A gép órája ilyenkor késhet.
A lista (`.m3u`) szövegfájl: soronként egy fájlnév, a lista könyvtárához képest; a `#` kezdetű sor megjegyzés.
A Spectrum AY hangchipje és a Dave nem egyforma: a Dave-nek nincs burkológenerátora, ezért a burkolóval játszott basszusok másképp szólnak. Mindent saját készítésű dalokkal próbáltam ki; ha egy letöltött zene rosszul szól, küldd el.

**Tömörített fájlok**

| Parancs | Kapcsolók |
|---|---|
| `unzip fájl.zip [név ...] [-d könyvtár]` | `-l` lista, `-t` ellenőrzés, `-o` kérdés nélkül felülír, `-n` ami megvan, azt kihagyja, `-j` könyvtárak nélkül, `-p` a kimenetre, `-q` csendben |
| `unzip lemez.img`, `lemez.dsk` | lemezkép kibontása, ugyanezekkel a kapcsolókkal (FAT12, FAT16) |
| `zip fájl.zip név ...` | könyvtárakat is becsomagol. Ha a ZIP már megvan, hozzáadja a fájlokat, az azonos nevűeket kicseréli. `-p könyvtár` a ZIP-en belül ebbe a könyvtárba, `-j` könyvtárnevek nélkül, `-f` mindig új ZIP-et kezd, `-q` csendben |
| `zip -d fájl.zip név ...` | töröl a ZIP-ből: fájl, könyvtár vagy minta (`'*.bak'`) |
| `tar tf`, `tar xf`, `tar cf` | `v` kiírja a neveket, `-C könyvtár`, `O` a kimenetre; a `.tgz`-t magától felismeri |
| `gunzip`, `zcat` | `-c` a kimenetre, `-k` a `.gz` is megmarad |

- A hosszú nevekből 8+3 karakteres lesz (`Olvass el.txt` helyett `olvassel.txt`). Ha kettő egyforma lenne, a másodikból `nev~2` lesz. Az `unzip -l` az eredeti nevet is kiírja.
- Kibontáskor ellenőrzi az adatok épségét (CRC), és megtartja a dátumot.
- Sebesség az emulátorban, 512 KB-tal: kb. 3 KB másodpercenként, lemezről olvasva.
- A `zip` kb. 2,5 KB-ot tömörít másodpercenként (egy 33 KB-os szöveg 13,5 másodperc), 8 KB-onként kiír egy pontot. A szövegek kb. harmadával lesznek kisebbek; a PC-s `zip` jobban tömörít, cserébe ez elfér a gépen.
  Az eredményt PC-n is ki lehet bontani.
- **Meglévő ZIP módosítása:** az új ZIP a régi mellett készül el (`zip0.tmp`), és csak akkor lép a helyére, amikor teljesen kész. Ha közben betelik a lemez vagy STOP-ot nyomsz, a régi ZIP érintetlen marad. Ehhez a ZIP méretének megfelelő szabad hely kell. A megmaradó fájlokat nem tömöríti újra, csak átmásolja.
- Ami nincs: jelszavas ZIP, a nagyon régi ZIP-ek más eljárásai (shrink, implode), tömörített `tar` készítése.
- 128 KB-on a nagyobb fájlokhoz átmeneti fájlt használ (`bash0.tmp`, `bash1.tmp`), ezért legyen hely a lemezen. Utána törli őket.
- Minta: `demo/minta.zip`.

**Szöveg**

| Parancs | Kapcsolók |
|---|---|
| `cat` | `-n` sorszám, `-b` csak a nem üres sorokhoz, `-s` az üres sorokból egy, `-E` `$` a sorok végén |
| `head`, `tail` | `-n szám`, `-c szám`, `tail -n +5`, `head -n -5` (minden, az utolsó 5 nélkül) |
| `less`, `more` | fájlnéző, részletesen lejjebb; a `more` csak előre lapoz |
| `grep`, `egrep`, `fgrep` | `-v -n -c -l -i -q -o -E -F -h -r -w -x`, `-e minta` (több is lehet), `-f fájl` (minták fájlból), `-A n`, `-B n`, `-C n` (környező sorok), `-m n` (ennyi találatig) |
| `sed` | `-n -E -i -e -f`; `s y p d D a i c q n N g G h H x r w l = b t { }`, címek számmal, `$`-ral, mintával, `2~3`, `/x/,+2` |
| `awk` | `-F elválasztó -v név=érték -f program`, részletesen lejjebb |
| `sort` | `-r -n -f -u -b -s -t: -o fájl`, `-k 2,2n -k 1,1r` (legfeljebb 4 kulcs) |
| `uniq`, `wc`, `cut`, `tr`, `paste`, `tee`, `rev`, `tac`, `nl`, `seq`, `xargs` | a szokásos kapcsolókkal |
| `diff` | `-u`, `-U n` egyesített alak, `-r` könyvtárak, `-N -q -i -b -w`; a képernyőn színes |
| `mcdiff` | két fájl egymás mellett, átvétellel, lásd lejjebb |
| `hexedit` | fájl bájtjainak átírása, lásd lejjebb |
| `asm`, `dasm` | Z80 assembler makrókkal, és visszafejtő, lásd lejjebb |
| `basc` | BASIC-fordító: `.bas` programból `.com`, lásd lejjebb |
| `comm`, `join` | két rendezett fájl közös sorai (`-1 -2 -3`), összekapcsolás közös mező szerint (`-t -1 -2 -a -v -i`) |
| `fold` | hosszú sorok tördelése, `-w szélesség`, `-s` szóköznél |
| `cmp`, `xxd`, `expr` | |

**Fájlnéző, mint a linuxos: `mcview fájl`, `parancs | mcview`, az `mc`-ben F3**

![mcview](kepek/mcview.png)
![Hexa nézet](kepek/mcview_hex.png)

A linuxos `mcview` mintájára készült, saját megvalósítás. A fájl mérete nincs korlátozva. `mcview +120 fájl` a 120. sorra áll.

| Billentyű | Hatás |
|---|---|
| fel, le (`k` `j`); SPACE, `b`; `d`, `u`; `g`, `G` | egy sor; lap előre, vissza; fél lap; eleje, vége |
| F2; F4; F8; SHIFT+F1 | sortörés; **hexa nézet**; nyers vagy értelmezett (BASIC-lista); vastag és aláhúzott szöveg |
| F5 | ugrás sorra, százalékra, helyre |
| F7, `/`, `?`; `n`, `N` | keresés előre, vissza (szöveg, reguláris kifejezés, hexa, `*` `?`); a következő, a másik irányba |
| szám `m`, szám `r`; ESC `r` | könyvjelző, vissza oda; vonalzó |
| CTRL+F, CTRL+B | a könyvtár következő, előző fájlja |
| F3, SHIFT+F2, `q`, ESC ESC | kilépés |

Hexában az F2 után átírhatod a bájtokat, az F6 menti őket.

**Melyik nézőt nyissa meg az F3?** Az `mc`-ben SHIFT+F1, Options, `F3 opens mcview, not less` vált a kettő között. Induláskor a `bash.rc` dönt: `VIEWER=less`, `VIEWER=mcview` vagy bármilyen parancs, például `VIEWER=epvi`.
A ZIP-ben és a lemezképben lévő fájlt mindig a beépített nézők egyike mutatja.

**Az EPBASH saját nézője (`less fájl`, `parancs | less`)**

| Billentyű | Hatás |
|---|---|
| SPACE, `f`, jobbra; `b`, balra | lapozás előre, hátra |
| fel, le (`k`, `j`, ENTER) | egy sor |
| `g`, `G` (CTRL + fel, le) | az eleje, a vége |
| `1` ... `9` | ugrás a 10, ... 90 százalékhoz |
| `/` (F7), `n`, `N` | keresés, következő, előző találat; a kis- és nagybetű mindegy, és ékezet nélkül is megtalálja (`memoria` = `memória`) |
| `h` (F4) | váltás szöveg és hexa nézet között |
| `d` | a bájtok Z80 utasításként, és vissza (lásd a `dasm`-nál) |
| `e` (F2) | hexa nézetben: a bájtok szerkesztése (`hexedit`) |
| `q`, ESC, F3 | kilépés |

Fájlból csak azt olvassa be, ami a képernyőn látszik. A hosszú sorokat szóhatáron töri. A bináris fájlt az `mc` rögtön hexában mutatja, a BASIC programot listaként (`h`: hexa).
A `.bas`, `.asm` (`.z80`, `.s`, `.inc`) és `.sh` fájlokban a kulcsszavak vastagok, a megjegyzések kékek; az `mcdiff`-ben a kulcsszavak vastagok.

![Színes forráskód](kepek/less_asm.png)

**Két fájl egymás mellett (`mcdiff bal jobb`, az `mc`-ben CTRL+X CTRL+D)**

![mcdiff](kepek/mcdiff.png)

| Billentyű | Hatás |
|---|---|
| `n` vagy TAB, `p` | a következő, az előző eltérés |
| `>` vagy F5 | az eltérés bal oldali szövege kerül a jobb oldalra is |
| `<` vagy F6 | a jobb oldali szöveg kerül a bal oldalra is |
| `]`, `[` | az összes eltérés átvétele jobbra, balra |
| `u` vagy F8, `U` | ennek az eltérésnek a visszaállítása, mindegyiké |
| `s` vagy F2 | mentés |
| fel, le; SHIFT + fel, le; CTRL + fel, le | görgetés, lapozás, eleje és vége |
| jobbra, balra | a hosszú sorok vége, eleje |
| ESC, `q` | kilépés; ha van mentetlen változás, megkérdezi |

Egy-egy fájl 16 000 soros lehet, 128 KB-os gépen kb. 700 (a `diff`-nél is); a sorok bármilyen hosszúak lehetnek. Két 3000 soros (100 KB-os) fájl összehasonlítása floppyról kb. 70 másodperc. Az `mc`-ben a CTRL+X CTRL+D a két kijelölt fájlt nyitja meg, kijelölés nélkül az aktuálisat a másik panel ugyanilyen nevű fájljával (ha nincs, az ott aktuálissal).
Csőbe vagy fájlba írva a `diff` kimenetét adja.

**Hexa szerkesztő (`hexedit fájl`, az `mc`-ben F3, `h`, majd `e`)**

![hexedit](kepek/hexedit.png)

| Billentyű | Hatás |
|---|---|
| nyilak; SHIFT + fel, le; CTRL + fel, le | mozgás, lapozás, eleje és vége |
| `0`-`9`, `a`-`f` | a bájt új értéke, két jegy |
| TAB | váltás a hexa és a szöveges oldal között; a szöveges oldalon a leírt betű kerül a fájlba |
| F5 | ugrás egy címre: hexában, vagy `=5000` alakban tízesben |
| F7, `n` | keresés bájtokra (`3E 05 C9`) vagy szövegre (`"Hello`), a következő találat |
| F8 | visszavonás, lépésenként |
| F2 | mentés |
| ESC | kilépés; ha van mentetlen változás, megkérdezi |

A módosított bájtok sárgák. A fájl hossza nem változik, és mentésig semmi sem kerül a lemezre. Mentés előtt a program ellenőrzi, hogy a fájl közben nem változott-e meg.

**Z80 assembler (`asm`)**

    asm hello.asm               elkészíti a hello.com programot
    asm -r hello.asm            fordítás után rögtön futtatja
    asm -l hello.lst hello.asm  fordítási lista: címek, bájtok, címkék
    asm -o jatek.com fo.asm     más néven
    asm -b adat.asm             fejléc nélkül (.bin)
    asm -n fo.asm               előkészítő rész nélkül, lásd lejjebb
    asm                         a projektet fordítja (PROJECT.PRJ), lásd lejjebb

![asm](kepek/asm.png)

- **Egy sor:** `címke:  utasítás operandusok ; megjegyzés`. A címke az első oszlopban kezdődik, vagy kettőspont van utána. A `.név` címke a legutóbbi rendes címkéhez tartozik, ezért `.loop` több rutinban is lehet. A kis- és nagybetű mindegy.
- **Utasítások:** a teljes Z80-készlet Zilog-jelöléssel, a nem dokumentáltak közül az `IXH IXL IYH IYL`, az `SLL`, az `IN F,(C)` és az `OUT (C),0` is.
- **Számok:** `10`, `0FFh`, `$FF`, `0xFF`, `#FF`, `%1010`, `1010b`, `'A'`; a `$` magában az aktuális cím. **Műveletek:** `+ - * / % & | ^ ~ << >>` és zárójel.
- **A fordítónak szól:** `org`, `equ` (vagy `=`), `db`, `dw`, `ds`, `include "fájl"`, `incbin "fájl"`, `end`. Az `exos 5` egy EXOS-hívás (`RST 30h` és a szám).
- **Makrók:** a `MACRO` és az `ENDM` közötti sorokat a makró nevével hívod, a paraméterek helyére a megadott értékek kerülnek. A `REPT n` és az `ENDM` közötti sorok n-szer fordulnak le (legfeljebb 4096-szor). A `.címke` minden hívásban és minden körben külön él. A paraméter neve ne legyen regiszteré (`a`, `hl`), mert a makró soraiban mindenhol kicserélődik. Legfeljebb 6 makró lehet egymásban, és makróban nincs `include`.

      ADDK  MACRO rr,k          ; rr = rr + k
            push de
            ld   de,k
            add  rr,de
            pop  de
            ENDM
            ADDK hl,40          ; hívás

- **Feltételes fordítás:** `IF kifejezés` (nem nulla: igaz), `ELSE`, `ENDIF`, `IFDEF név`, `IFNDEF név`. A `név DEFL érték` olyan állandó, amely később új értéket kaphat, például `REPT` közben számlálónak.
- **Hiba makróban:** a hívás sora látszik, mellette a makró neve és a benne lévő sor: `hello.asm:6: does not fit in 8 bits (macro ADDK, line 2)`. Az első ilyen hibánál a fordítás megáll. A fordítási listában a makróból lett sorokat `+` jelzi.
- **A program** 0100h-n kezdődik, EXOS-fejléccel. Ha nem nyit saját csatornát, az `asm` a végére tesz egy rövid előkészítő részt (142 bájt), ezért kész géppel indul: az 1-es csatorna egy 40x24-es képernyő, a 2-es a billentyűzet, van verem, és a `RET` a program vége. Utána egy gombnyomással oda térsz vissza, ahonnan indítottad (minta: `demo/proba.asm`). Az `asm -n` ezt elhagyja.
- **Saját csatornákkal** (`exos 1`) a program mindent maga intéz. Úgy lép ki, hogy visszajöjjön a shell: `exos 0` (C = 60h), majd a `BASIC` meghívása (`exos 26`). A minta, a `demo/hello.asm` ezt mutatja.
- **Hiba esetén** a fájl, a sor száma és az ok látszik (legfeljebb 10), és nem készül program: `hello.asm:12: undefined label`.
- **Sebesség:** kb. 100 sor másodpercenként; egy 685 soros program 7 másodperc (SD-kártyáról, 1,6 MB memóriával). 128 KB-os gépen kb. 350 címke fér el, bővített gépen több ezer.

**Több fájlból álló program: a projekt**

Tedd a forrásokat egy könyvtárba, és írj melléjük egy `PROJECT.PRJ` szövegfájlt:

    ; a jatek
    out=jatek.com
    main.asm
    rajz.asm
    adat/palyak.asm

    asm                 a projekt könyvtárában: lefordítja az egészet
    asm -r              le is futtatja
    asm -r -p rajz.asm  a rajz.asm projektjét fordítja és futtatja

- A fordítás úgy olvassa a fájlokat, mintha egyetlen forrás lennének, ebben a sorrendben. A címkék és a makrók közösek, az `INCLUDE` és az `INCBIN` most is használható.
- `out=` a kész program neve (nélküle az első fájlé, `.com` végződéssel), `list=` fordítási lista. A `;` és a `#` kezdetű sor megjegyzés. Legfeljebb 40 fájl, soronként 80 karakter.
- **Az EPVI-ben a `:run` és a `:debug` a projekt bármelyik fájljából a teljes programot fordítja**, `.inc` fájlból is. A `PROJECT.PRJ` fájlt a forrás könyvtárában keresi, és ha ott nincs, eggyel feljebb. Hiba esetén az a fájl nyílik meg, amelyikben a hiba van; a `:cn` és a `:cp` a többi hibára lép, akkor is, ha az másik fájlban van.
- Az `asm fo.asm` most is csak azt az egy fájlt fordítja, akkor is, ha van mellette projekt.
- Minta: a `DEMO/PROJEKT` könyvtár a csomagban.

![A :cn átlépett a projekt egy másik fájljába](kepek/prj_hiba.png)

**BASIC-fordító (`basc`)**

    basc jatek.bas              # elkészíti a jatek.com programot
    basc -r jatek.bas           # fordítás után rögtön futtatja
    basc -o uj.com jatek.bas    # más néven
    basc -q jatek.bas           # csak a hibákat írja ki

![basc](kepek/basc.png)
![A lefordított prímszámkereső](kepek/basc_prim.png)

A kész `.COM` önálló: a shell és a BASIC nélkül is fut, 128 KB memóriával is. A fordításhoz 256 KB kell. A forrás elmentett BASIC-program vagy sorszámozott szöveg.

| Mi fut? | Hányszor gyorsabb a lefordított program? |
|---|---|
| egész számok, `IF`, `FOR` | 37-szer |
| tömbök | 40-szer |
| `GOSUB` | 35-ször |
| szövegek | 13-szor |
| `SQR` | 8-szor |
| saját függvény (`DEF`) | 7-szer |
| tizedes számok | 4–5-ször |
| kiírás a képernyőre | 19–54-szer |

- **Az EPVI-ből** a `:run!`, az **EPBA** szerkesztőjéből a SHIFT+F5 fordít és futtat. `BASRUN=basc` a `bash.rc`-ben: a sima `:run` is lefordítva futtatja a `.bas` fájlt; hiba esetén a hibás sorra áll. Az `mc`-ben: F2, `p`.
- **Megérti** a számokat, szövegeket, tömböket, a vezérlést (`SELECT CASE`, `DEF`, `WHEN EXCEPTION` is), a képernyőt, a rajzot, a hangot, a fájlokat és a gépi kódot.
- **Több részből álló program:** `CHAIN "JATEK"(1,N$)` a `jatek.com` programot indítja, értékekkel (`PROGRAM "JATEK"(P,N$)`), a képernyő megmarad. A `RUN "JATEK"(1,N$)` ugyanez.
- **Kimarad**, és a sor számával hibát jelez: `MERGE`, `TRACE` és a szerkesztő parancsok (`LIST`, `RENUMBER` stb.).
- **Eltérések:** a `WAIT DELAY` a tört másodpercet is kivárja (az eredeti elhagyja); az `RND` más számsort ad; a 10. számjegy ritkán eltérhet. Az üres `FOR`–`NEXT` ciklusos várakozás lefordítva túl rövid, használj `WAIT DELAY`-t.
- **Méret:** a legkisebb program kb. 15 KB (a számokat, szövegeket kezelő közös rész), egy program kb. 1000 sor lehet.

**Visszafejtő (`dasm`)**

    dasm jatek.com | less             a program forrása a képernyőn
    dasm -o jatek.asm jatek.com       fájlba; a meglévőt csak -f-fel írja felül
    dasm -l -o jatek.asm jatek.com    minden sor végén a cím és a bájtok
    dasm -c 1200,15A0 jatek.com       ezek a címek (hexában) is utasítások
    dasm -b -a C000 rom.bin           fejléc nélküli fájl, a C000h címre való

![dasm](kepek/dasm.png)

A 0100h címtől követi az ugrásokat és a hívásokat. Amit így nem ér el, az adat lesz: szöveg, `DB` vagy `DS`. A címkék neve az eredeti cím (`L0123`).
**Az `asm` a forrásból bájtra pontosan ugyanazt a programot fordítja vissza**, ezért bátran átírható. Az `asm` előkészítő részét felismeri és kihagyja, mert azt a fordítás újra hozzáteszi.
Ha egy programrész `DB` maradt, mert csak ugrótáblából indul, a címét a `-c` után add meg. Egy 28 KB-os játék kb. másfél perc.

Az `mc`-ben **F2, majd `a`** elkészíti a kurzor alatti program forrását, és megnyitja a szerkesztőben (a már meglévő forrást nem írja felül).
Gyors ránézéshez nem kell fájlt készíteni: a `less`-ben a **`d`** gomb azonnal utasításként mutatja a bájtokat.

![A néző utasításként](kepek/less_dasm.png)

**Írás, fordítás, futtatás, hibakeresés egy helyen (EPVI 1.13-tól)**

| Az EPVI-ben | Mi történik |
|---|---|
| `:run` | menti a forrást, lefordítja és futtatja. A program végén ugyanoda jössz vissza. Hiba esetén a hibás sorra áll, alul a hiba szövegével |
| `:debug` | menti a forrást, és megnyitja az **EPZ80** oktató- és debuggerprogramban, ahol lépésenként futtathatod, és látod a regisztereket és a memóriát. Kilépés után visszajössz a szövegbe |

Az EPZ80 külön program (`EPZ80.COM`, `EPZ80.DAT`), saját kézikönyvvel; a kártyán a `BIN` könyvtárban a helye. Az `epz80 prog.asm` parancs és az `mc`-ben az ENTER egy `.asm` fájlon szintén ezt indítja; ha nincs a kártyán, az EPVI nyílik meg.

**BASIC programok (`.bas`):** a `:run` az IS-BASIC-ben futtatja (onnan `:epvi` hoz vissza), a `:debug` pedig az **EPBA** oktató- és debuggerprogramban nyitja meg, ugyanannál a sornál. Az EPBA az `epba` paranccsal is indul: név nélkül a leckékkel, névvel a debuggerrel (TAB a `.bas` neveket kínálja). Az `mc`-ben F2, majd `d`. Ha a kurzor gépi kódos soron áll (`CODE`, `USR`), a `:debug` az EPZ80-at hozza be a program valódi állapotával; onnan az **E** az EPVI-be visz, a következő `:debug` pedig az EPBA-ban folytatja. Az EPBA is külön program (`EPBA.COM`, `EPBA.DAT`), saját kézikönyvvel.

**Táblázatkezelő: `sheet fájl.csv`, az `mc`-ben ENTER a `.csv` fájlon**

![sheet](kepek/sheet.png)

    sheet bolt.csv           megnyitja (minta: demo/bolt.csv); új név új táblázat
    sheet -v bolt.csv        csak kiírja, a képletek eredményével
    sheet -s ';' adat.txt    más elválasztójel; különben magától felismeri

Mozgás a nyilakkal, CTRL-lal lapoz, ALT-tal a szélére ugrik. Gépelésre új tartalom kerül a cellába, F4 javítja, F8 üríti. SHIFT + nyilak kijelöl, F5 másol, F6 beilleszt vagy kitölt, F7 keres, F2 ment,
SHIFT+F1 a menü: rendezés, sor és oszlop beszúrása, törlése, szélesség, ugrás, mentés más néven, csak az értékek mentése.

- Képletek: `=B2*C2`, `=(A1+3)/2^4`, `=B2*27%`, `=A1&" Ft"`, `=SUM(D2:D9)`, `AVG MIN MAX COUNT`, `=IF(B2>100;1;0)`, `ROUND ABS INT`. Másoláskor a hivatkozások vele mozdulnak, a `$A$1` nem.
- A fájlban a képlet marad meg, így a PC táblázatkezelőjében is számol. Pontosvesszős fájlban a tizedesvessző is jó.
- 256 KB memória kell hozzá. Legfeljebb 64 oszlop, 1024 sor, 600 képlet. Ha egy fájl nem fér be, csak nézni engedi, így nem vész el belőle semmi.

**Foltok: `patch fájl <folt`**

    diff -u regi.asm uj.asm >valt.dif     a folt elkészítése
    patch regi.asm <valt.dif              alkalmazása; -R: visszafelé, --dry-run: csak próba

Érti a `diff` szokásos, `-u` és `-c` formáját, és megtalálja a helyet akkor is, ha a sorok elcsúsztak. Ami nem illik, `.rej` fájlba kerül, és a régi fájl `.org` néven megmarad (`-b`: mindig).
További kapcsolók: `-pN`, `-N`, `-F N`, `-o fájl`, `-i folt`. A régi fájl csak akkor cserélődik le, ha az új teljesen elkészült.

**Képernyővédő és nagy óra (`saver`)**

![saver](kepek/saver.png)

    saver                    véletlenül választott kép
    saver clock              nagy óra dátummal; analog: mutatós óra
    saver snow               hóesés; stars: csillagok, lines: vonalak, letters: hulló betűk
    SAVER=10                 10 perc tétlenség után magától indul; SAVER=0: soha
    SAVER="5 snow"           mindig a hóesés

Alapból 5 perc után indul a parancssorban, az `mc`-ben, a nézőkben és a szerkesztőben. Bármelyik billentyűre visszajön az előző kép, és az a billentyű nem számít beírt betűnek.
A tartós beállítást a `bash.rc`-be írd. 192 KB memória alatt alapból ki van kapcsolva. Az elindított programokban, a BASIC-ben és futó parancs közben nem indul el. Az óra a gép óráját mutatja (`date -s`).

**Német Enterprise 128**

Az EPBASH a német gépen (EXOS 2.1, 2.3 vagy 2.4 a BRD bővítővel) ugyanúgy működik, mint az angolon. A német betűkészletben a `[ ] { } \ | ~ @` jelek helyén umlautos betűk vannak,
ezért a shell ezeket a saját alakjukkal rajzolja: a parancsok és az útvonalak ugyanúgy néznek ki, mint az angol gépen. Begépelni azokkal a billentyűkkel lehet, amelyekre a német gép a jel helyén álló betűt tette:

| Jel | Német billentyű | Jel | Német billentyű |
|---|---|---|---|
| `{` | ä | `[` | SHIFT + ä |
| `}` | ü | `]` | SHIFT + ü |
| `\|` | ö | `\` | SHIFT + ö |
| `~` | ß | `@` | SHIFT + 3 (§) |

A többi jel ott van, ahová a német billentyűzeten írták. A Z és az Y a feliratuk szerint működik; a `compose` zongorája viszont a billentyűk helyét nézi, ezért ott az alsó sor `y x c v b n m`.
Az `mc` gyorslistája (CTRL+\) a német gépen CTRL és a `<` billentyű, vagy ESC után `\`.

Bővebben, az összes jel helyével: a PDF kézikönyv 19. fejezete, „Német Enterprise 128”.

**A kézikönyv (`man`)**

`man grep` vagy `help grep` egy parancs leírása példákkal, `man` az összes téma, `man -k rendez` keresés. Általános témák is vannak: `man bash`, `valtozok`, `idezojel`,
`atiranyitas`, `ciklus`, `felteteles`, `fuggveny`, `tomb`, `szamolas`, `mintak`, `regkif`, `sorszerkeszto`, `programok`, `lemez`, `memoria`, `ekezet`, `mc`, `edit`, `epvi`.

**Magyarul vagy angolul?** Alapból magyarul. A `bash.rc`-be írt `LANG=EN` sor az angol oldalakat választja, a `LANG=HU` a magyarokat; a parancssorba írva is azonnal hat.
A parancsok üzenetei mindig angolul vannak, mert az igazi bash üzeneteit követik.

A magyar szöveg a `BASH.MAN`, az angol a `BASHEN.MAN` fájlban van (egyenként kb. 68 KB), a `BASH.COM` mellett. Ha a választott nyelv fájlja hiányzik, a másik jelenik meg. A 720 KB-os lemezképen csak a magyar van.
A forrásuk a `man/` és a `man/en/` mappa két-két szövegfájlja, a `build.sh` ezekből készíti el.

**Ékezetes betűk.** Az UTF-8 kódolású szövegekben (ilyet ment a Linux) a magyar ékezetes betűk ékezettel látszanak a `cat`, a `less`, a `man` és a többi parancs kiírásában.
Beírni az **ALT + magánhangzóval** lehet a parancssorban, az `mc` parancssorában és az `edit`-ben (3. fejezet); a fájlba UTF-8-ként kerülnek. Az emulátorban az ALT a jobb oldali Alt (AltGr).
Az EPVI és a fájlnevek nem kezelik őket.

**Az `awk`**

    awk '{print $1, $3}' fajl.txt                          az 1. és a 3. oszlop
    awk -F: '$2 > 10 {n++} END {print n}' fajl.txt         hány sorban nagyobb a 2. mező 10-nél
    awk '{s[$1] += $2} END {for (k in s) print k, s[k]}'   összeg csoportonként
    ls -l | awk '{o += $2} END {printf "%.1f KB\n", o/1024}'

- Minták: `BEGIN`, `END`, feltétel, `/regkif/`, tartomány (`NR==2,NR==5`), `~`, `!~`, `&&`, `||`, `!`.
- Utasítások: `if else while do for`, `for (k in tömb)`, `break continue next exit return delete`, `print`, `printf`, saját függvények (`function f(a, b) {...}`).
- Változók: `$0 $1 ... NF NR FNR FS OFS RS ORS FILENAME SUBSEP RSTART RLENGTH CONVFMT OFMT ENVIRON ARGC ARGV`; `RS=""` bekezdésenként olvas.
- Függvények: `length substr index split sub gsub match sprintf tolower toupper int sqrt exp log sin cos atan2 rand srand system close fflush`.
- Ki- és bemenet: `print > "fájl"`, `>>`, `print | "parancs"`, `getline`, `getline x < "fájl"`, `"parancs" | getline x`.
- Műveletek: `+ - * / % ^ ++ -- += -= *= /= %= ^= ?: in`, szövegek egymás mellé írva összefűződnek.
- A számok tízes alapúak, 9-10 értékes jeggyel (a 0.1+0.2 pontosan 0.3); az egészek 2147483647-ig pontosak. 0-val osztani hiba.
- Ami nincs: `gensub`, `strftime`, `RS` reguláris kifejezésként, `awk` futtatása az `awk`-on belül. A saját függvények kb. 30 szint mélyen hívhatják egymást.
- Példák: `demo/awk.sh` és `demo/chart.awk`.
- Számoló ciklusban kb. kilencszer gyorsabb, mint a shell saját ciklusa.

**Gép:** `date` (kiírás formátummal, `date -s` beállítás), `sleep`, `clear`, `uname`, `exos szám [érték]` (EXOS-változó olvasása, írása), `edit`, `mc`.

**A gép vizsgálata** (egyik sem ír a lemezre):

![top](kepek/top.png)

| Parancs | Mit csinál |
|---|---|
| `epdiag` | önálló program: minden adat teljes képernyőn, F1–F8 nézetek, tesztek, mentés szövegfájlba |
| `sysinfo` | processzor, memória, óra, EXOS, ROM-ok a verziójukkal, meghajtók szabad hellyel egy képernyőn |
| `top [-b] [-n ennyiszer] [-d másodperc]` | a shell betöltött részei, szabad memória, a processzor terhelése, élőben. `q` kilépés, `s` rendezés, `k` egy rész eldobása, `d` a frissítés ideje. |
| `memtest [-n ennyiszer]` | a teljes memória ellenőrzése, a használt részeké is, adatvesztés nélkül. 512 KB kb. 20 másodperc, 1,6 MB egy perc. |
| `bench [fájl]` | a processzor, a memóriamásolás, a képernyő és a lemezolvasás sebessége |
| `keytest` | a 73 billentyű és a két külső botkormány próbája; kilépés: ESC nyomva tartása |

A parancsok többsége a nevével és rossz kapcsolóval kiírja a rövid használatát; `help` a teljes listát adja, alatta külön blokkban a `PATH` könyvtárainak programjait, a `man` a részletes leírást.

## 6. Az `mc`, a Midnight Commander-szerű fájlkezelő

Indítás: `mc`, vagy `mc bal_könyvtár jobb_könyvtár`.

A kezelése a linuxos `mc`-ét követi. Az ALT szerepét az **ESC** veszi át: előbb az ESC, aztán a betű. A táblázatban az `ESC h` ezt jelenti. A CTRL+X után is külön jön a következő billentyű.

| Billentyű | Hatás |
|---|---|
| **ENTER** | **programot (.COM, .BAS) elindít**, `.sh` parancsfájlt lefuttat, könyvtárba, **ZIP-be és lemezképbe belép**, képet megmutat, zenét és hangfájlt lejátszik, `.csv` fájlt a táblázatkezelőben nyit meg, más fájlt megnéz |
| fel, le (CTRL+P, CTRL+N); balra, jobbra (ESC `v`, CTRL+V) | mozgás; lapozás |
| CTRL + fel, le (ESC `<`, ESC `>`); ESC `g` `r` `j` | első, utolsó fájl; a képernyő teteje, közepe, alja |
| TAB | váltás a két panel között |
| INS, CTRL+T, szóköz, SHIFT + fel, le | kijelölés; `+` mintával jelöl, `-` vagy `\` megszüntet, `*` megfordít |
| F1, F2 | súgó; **a saját menüd** és a külön funkciók |
| F3, F4 | megnézés (`mcview`, másik is választható, 5. fejezet); szerkesztés (képnél `paint`, `.pt3` zenénél `compose`); SHIFT+F4 új fájl |
| F5, F6 | másolás; mozgatás vagy átnevezés, a célt átírhatod. SHIFT+F5, SHIFT+F6 ugyanabban a könyvtárban |
| F7, F8 | új könyvtár; törlés: `Trash` a kukába (visszahozható), `Delete` végleg |
| **SHIFT+F1** | **legördülő menük**: Left, File, Command, Options, Right |
| SHIFT+F2 | kilépés a shellbe (ugyanez az `exit` beírva) |
| ESC, majd számjegy | ugyanaz, mint a funkcióbillentyű (ESC `5` = F5, ESC `9` = SHIFT+F1, ESC `0` = SHIFT+F2) |
| CTRL+S | gyorsugrás: gépeld a név elejét; CTRL+S a következő találat, ENTER megnyitja, ESC kilép |
| **CTRL+O** | parancssor az aktuális könyvtárban, a parancsok képernyőjén; újabb CTRL+O (vagy `exit`) visszahozza a paneleket |
| **CTRL+\**, CTRL+X `h` | gyorslista a kedvenc könyvtáraidból (DEL kiveszi); ezt a könyvtárat felveszi |
| ESC `c`, ESC `y` | ugrás beírt könyvtárba; vissza az előzőbe |
| ESC `?` (CTRL+F), CTRL+W | fájlkeresés név és tartalom szerint; keresés az egész kártyán (`locate`) |
| **CTRL+X `!`** | egy parancs által kiírt fájlok listája a panelben |
| ESC `t`; ESC `.`; ESC `,` | rendezés (név, kiterjesztés, méret, dátum, rendezetlen, fordítva); rejtett fájlok; menüsor ki és be |
| ESC `i` (CTRL+E); ESC `o` | a másik panel is ezt a könyvtárat mutatja; a kurzor alatti könyvtár nyílik ott |
| CTRL+U, CTRL+R, CTRL+L, CTRL+K | panelcsere; újraolvasás; meghajtók; könyvtárfa |
| CTRL+X `d` | a két könyvtár összehasonlítása (üres parancssornál CTRL+D is) |
| **CTRL+X CTRL+D** | két fájl egymás mellett, az eltérések átvételével (`mcdiff`, 5. fejezet) |
| **CTRL+X `q`** (CTRL+Q); CTRL+X `i` | gyorsnézet; adatok a fájlról és a meghajtóról a másik panelen |
| CTRL+X `c`; ESC szóköz | attribútumok; a könyvtárak mérete |
| betűk, ENTER | parancssor: a beírt parancs lefut |
| ESC ENTER, **ALT+ENTER**, CTRL+ENTER | a fájl neve a parancssorba; CTRL+X `t` az összes kijelölté, ESC `a` az útvonal |
| ESC `p`, ESC `n`, ESC `h` | az előző, a következő parancs; a korábbi parancsok listája |
| CTRL+A, CTRL+E, CTRL+K, CTRL+W, ESC ESC | a parancssorban: eleje, vége, törlés a végéig, egy szó törlése, az egész törlése |

![Legördülő menü](kepek/mc_pull.png)
![Másolás](kepek/mc_copy.png)

**Ablakok.** A TAB vagy a nyilak lépnek a gombok között, az ENTER megnyomja, ESC elhagyja az ablakot; a gomb nagybetűje is jó. Ha a célnál már van ilyen nevű fájl, látod mindkettő méretét és dátumát, és választhatsz:
`Yes`, `No`, `All` (mindet), `Update` (csak amelyik újabb), `nOne` (egyiket sem), `aBort` (megáll). Nem üres könyvtár törlésénél külön is rákérdez.

**Beállítások (SHIFT+F1, Options).** Menüsor, rejtett fájlok, várjon-e egy gombra a parancsok után, az F3 nézője, a fájlok színe, és kilenc színtéma. Az `mc.ini` fájlba kerül a `BASH.COM` mellé, a gyorslista az `mc.hot` fájlba.
A szűrő (SHIFT+F1, Left vagy Right, Filter) csak a mintának megfelelő fájlokat mutatja; a panel fejlécében látszik.

**A fájlok színe** a típusukat mutatja. SHIFT+F1, Options, `File colours` kikapcsolja, `Edit the file colours` elkészíti és megnyitja az `mc.col` fájlt, ahol átírhatod: `txt doc : brown` vagy `bas : #F80`. Világos témában csak az `mc.col` megléte esetén színez.

![Fájlszínek](kepek/mc_colours.png)

**Találatok a panelben.** A fájlkeresés (ESC `?`) találatainál a `p` gomb, vagy a CTRL+X `!` és egy parancs (`grep -l jatek *.txt`) után a panel a talált fájlok listáját mutatja, akkor is, ha több könyvtárban vannak.
Együtt nézheted, másolhatod, törölheted őket; a `..` visszavisz a könyvtárba.

![Találatok](kepek/mc_panelize.png)

A programot a saját könyvtárából indítja, így megtalálja az adatfájljait.

![A menü](kepek/mc_menu.png)

**Gyorsnézet (CTRL+Q vagy CTRL+X `q`).** A másik panel azt mutatja, ami a kurzor alatt van, és mozgás közben követi. Szövegnél és BASIC programnál az elejét, könyvtárnál, ZIP-nél és lemezképnél a tartalmát,
programnál a játék címét, évét és kiadóját (ha a `GAMES.DAT` ismeri), zenénél a címet és a szerzőt, képnél a méretet és a színeket, minden másnál a bájtokat.
A TAB átvált a másik könyvtárra, a CTRL+Q újra kikapcsolja. Az F5 közben is a másik panel könyvtárába másol.

![Gyorsnézet](kepek/mc_qv.png)

A **CTRL+X `i`** ugyanide a fájl adatait írja (méret, dátum, attribútumok), alatta a meghajtó méretét és szabad helyét.

![Adatok](kepek/mc_info.png)

**Könyvtárfa (CTRL+K).** Az aktív panelen a meghajtó könyvtárai látszanak fa alakban. A jobbra nyíl kinyitja, a balra nyíl becsukja az ágat, az ENTER vált, a TAB odaviszi a panelt. Az F3–F8 a fában is működik.

![Könyvtárfa](kepek/mc_tree.png)

**ZIP mint könyvtár.** Az ENTER belép a ZIP-be, a `..` kilép belőle. Az F3 vagy ENTER megmutatja a fájlt, az F5 kimásolja az aktuális vagy a kijelölt fájlokat és könyvtárakat
a másik panelre. **A ZIP-be írni is lehet:** a másik panelről az F5 belemásolja a kijelölt fájlokat és könyvtárakat (az azonos nevűeket kicseréli), belül az F8 törli őket. Új könyvtárat csinálni és programot indítani benne nem lehet: a programot előbb másold ki. A parancssor ilyenkor abban a könyvtárban dolgozik, ahol a ZIP van.

![ZIP az mc-ben](kepek/mc_zip.png)

**Lemezkép mint könyvtár.** Az `.img`, `.dsk` és `.ima` fájlokkal ugyanez működik: az emulátorhoz készült lemezképről így közvetlenül a kártyára másolhatsz.
**A lemezképbe írni is lehet:** a másik panelről az F5 belemásolja a fájlokat és könyvtárakat, benne állva az F7 új könyvtárat készít, az F8 töröl (végleg, kuka nélkül). Programot belőle indítani és benne szerkeszteni nem lehet.
Az F2 menüben az `i` egy floppyból készít képfájlt, az `o` a képfájlt írja a floppyra.

![Lemezkép az mc-ben](kepek/mc_img.png)

**ZIP készítése.** Jelöld ki a fájlokat vagy könyvtárakat, majd F2 és `5`. A ZIP a másik panel könyvtárába kerül, a nevét átírhatod.
Ugyanebben a menüben van a játékindító (`6`), a kuka tartalma (`7`), a mentés a másik panelre (`8`, `sync`), a keresés az egész kártyán (`9`), a kereső lista frissítése (`0`), két fájl egymás mellett (`d`), a gyorsnézet (`q`), egy program assembly forrása (`a`, `dasm`) és a meghajtó ellenőrzése (`k`, `check`).

![Partíciók](kepek/drives.png)

**Fájlkeresés (CTRL+F).** Az aktuális könyvtártól lefelé keres. Az első kérdés a név vagy minta (`*.txt`; a `level` ugyanaz, mint a `*level*`), a második egy szöveg,
amelynek benne kell lennie (üresen hagyva bármi jó; a kis- és nagybetű mindegy, a `.com` programokban nem keres). A találati listában az ENTER a fájlra ugrik. A STOP megállítja, és az addigi
találatokat mutatja. Legfeljebb 200 találat és 8 szint mély könyvtár.

**Összehasonlítás (CTRL+X `d`).** Kijelöli mindkét panelen azokat a fájlokat, amelyek a másikon hiányoznak vagy eltérnek. Kérésre a tartalmukat is összeveti, különben csak a méretet nézi.
Utána az F5 átmásolja a kijelölteket. A könyvtárakat nem nézi.

**Saját menü (F2).** A menü az `mc.mnu` fájl: először az aktuális könyvtárban keresi (ha az nem egy meghajtó gyökere), aztán a `BASH.COM` mellett. A formátum a linuxos `mc`-é: a sor elején egy betű és a cím, alatta behúzva a parancsok.

    w  Sorok, szavak szama
    	wc %s
    b  Biztonsagi masolat a masik panelre
    	cp -v %s %D

| Jel | Jelentés |
|---|---|
| `%f`, `%F` | az aktuális fájl itt, illetve a másik panelen |
| `%d`, `%D` | ez a könyvtár, illetve a másik panelé |
| `%s` | a kijelölt fájlok, vagy ha nincs ilyen, az aktuális |
| `%t` | csak a kijelölt fájlok |
| `%%` | egy `%` jel |

A nevek idézőjelben kerülnek a parancsba. A lemezképen van egy minta (`/mc.mnu`): EPVI, BASIC, hexa nézet, szövegkeresés, `.bak` másolat és méretösszeg.

**Melyik fájlt mi nyissa meg (`mc.ext`).** Szövegfájl, először az aktuális könyvtárban keresi (ha az nem egy meghajtó gyökere), aztán a `BASH.COM` mellett. Egy sor: kiterjesztések, kettőspont, parancs.

    txt doc : edit %f
    pas : epvi %f
    F3 com ext sys rom : xxd %f | less

Az első két sor az ENTER-re szól, az `F3` kezdetű az F3 gombra. A `-` a kiterjesztés nélküli fájl. A `%` jelek ugyanazok, mint a saját menüben. Az itt megadott parancs erősebb a beépítettnél. Minta: `/mc.ext`.

**Szerkesztő (F4).** Ha az EPVI rajta van a lemezen (`/bin/epvi.com`), az F4 abban nyitja meg a fájlt, kilépés után visszajön az `mc`. Különben, és 192 KB memória alatt, a beépített szerkesztő nyílik meg.
Mást a `bash.rc`-ben állíthatsz be: `EDITOR=mcedit` az `mcedit`-et nyitja meg, `EDITOR=edit` mindig a kis beépítettet.

## 7. Szövegszerkesztők (`mcedit`, `edit`)

### `mcedit fájl`

![Az mcedit](kepek/mcedit.png)
![Legördülő menü](kepek/mcedit_menu.png)
![Csere](kepek/mcedit_csere.png)

A linuxos `mcedit` mintájára készült, saját megvalósítás: a képernyője, a menüi és a billentyűi azt követik. Az ALT helyett itt is ESC, majd a betű. `mcedit +20 fájl` vagy `mcedit fájl:20` a 20. sorra áll, több fájl is megadható.

| Billentyű | Hatás |
|---|---|
| F2; ESC F2 | mentés; mentés másként |
| SHIFT+F1; SHIFT+F2, ESC ESC; F1 | menük; kilépés; súgó |
| F3, SHIFT + nyilak; SHIFT+F3, ESC + nyilak | kijelölés; oszlopos kijelölés |
| F5, F6, F8 | a blokk másolása, mozgatása, törlése |
| CTRL+INS, SHIFT+DEL, SHIFT+INS | vágólap (az `mcedit.clp` fájl) |
| F7, SHIFT+F7; F4 | keresés, tovább; csere: egyszerű, reguláris, hexa vagy `*` `?` |
| CTRL+U; ESC `r` | visszavonás; újra |
| CTRL+F; SHIFT+F5; ESC `u` | blokk fájlba; fájl beszúrása; parancs kimenete a szövegbe |
| ESC `l`, ESC `n`, ESC `b` | ugrás sorra; sorszámok; a zárójel párja |
| ESC `k`, `j`, `i`, `o` | könyvjelző; következő; előző; mind törlése |
| ESC TAB; ESC ENTER | szó kiegészítése; a szó deklarációja |
| ESC `p`, ESC `t` | bekezdés tördelése; blokk rendezése |
| CTRL+R, CTRL+Q, CTRL+O | makró; jel a kódjával; a shell képernyője |
| CTRL+N, ESC `w`; SHIFT+F8 | új fájl, a következő nyitott; saját menü (`mcedit.mnu`) |

- **Sebesség:** gépelés és kurzormozgás kb. 0,15 másodperc, egy képernyőnyi lapozás 0,8. Az 1.19.1 óta a többi is gyorsabb: F3 1,2 helyett 0,2, F5 1,4 helyett 0,5, F8 1,2 helyett 0,5, CTRL+U 1,2 helyett 0,3–0,5, keresés 1,6 helyett 0,4, menü nyitása 0,6 helyett 0,3 másodperc. Emulátorban mérve, 4 MHz-en, színes assembly forrással.
- **Memória:** 256 KB kell hozzá. Egy szöveg legfeljebb 65 000 bájt, 256 KB-os gépen 32 KB. Nagyobb fájlhoz az EPVI való.
- **Mentés:** alapból előbb ideiglenes fájlba ír, és csak a kész fájllal cseréli ki a régit. Betelt lemeznél a régi fájl marad meg.
- A beállítások (SHIFT+F1, Options, Save setup) az `mcedit.ini`-be, a makrók az `mcedit.mac`-ba kerülnek a `BASH.COM` mellé.
- Amíg nyitva van, `.com` program nem indítható belőle, a shell saját parancsai igen.
- A 720 KB-os lemezképről (`epbash720.img`) helyhiány miatt kimaradt, ugyanígy az `mcview`, a `patch`, a `sheet`, a `top`, a `basc` és a `compose`.
- Ami nincs meg: levélküldés, helyesírás-ellenőrzés, kódlapválasztás, átméretezhető ablakok.

### `edit fájl`

![edit](kepek/edit.png)

Rövid parancsfájlokhoz és jegyzetekhez való (kb. 7 KB-ig, 250 karakteres sorokig). Nagyobb fájlhoz az EPVI ajánlott.
CTRL+S (F2) mentés, CTRL+X (ESC) kilépés, CTRL+F (F7) keresés, CTRL+G a következő találat, CTRL+K (F8) sor kivágása, CTRL+Y beillesztés,
CTRL+D sor megkettőzése; SHIFT + fel, le lapoz, CTRL + fel, le a szöveg eleje, vége.

## 8. Eltérések az igazi bash-től

- Nincs párhuzamos futás: a cső tagjai egymás után futnak, a `&` végén álló parancs előtérben fut. A cső utolsó tagja az aktuális shellben fut
  (mint `shopt -s lastpipe` esetén).
- A shell változói és függvényei kb. 10 KB-ban férnek el, ezért nagy fájlt ne tölts változóba (`x=$(cat nagy.txt)`), csővel viszont bármekkora mehet.
- Egy sor vagy változó legfeljebb kb. 2,5 KB lehet (`x+=...` módon növelve kb. 4,5 KB), 128 KB-os gépen kb. 2 KB; más nagy változók mellett kevesebb. Ha elfogy a memória, a parancs `out of memory` hibával leáll, a shell fut tovább.
- A függvények legfeljebb 20 szint mélyen hívhatják egymást.
- Nincs folyamatkezelés (`jobs`, `fg`) és `<(parancs)`.
- `trap` mellett a STOP a futó beépített parancsot csak a következő sor vagy adatblokk olvasásakor állítja meg. A `DEBUG` és `RETURN` nem működik.
- Programból visszatérve a `trap` beállításai elvesznek, a változók és tömbök megmaradnak.
- **128 KB-os gépen** minden parancs működik, de a program részeit menet közben a lemezről tölti, ezért a `BASH.COM` lemeze maradjon a meghajtóban. A `man` és az `unzip` is lassabban indul. A `zip` itt `out of memory` hibával megállhat, ha a shell már visszatért egy külső programból: indítsd újra a gépet, és tömöríts először.
  Az elindított programból alapból nem tér vissza (2. fejezet, `BASHRET`), nagy fájlok rendezése (`sort`) pedig nem fér el.
- 4 MHz-en egy ciklus egy köre kb. 0,1 másodperc, 2000 sor rendezése kb. egy perc.

## 9. Fordítás és teszt

### A lemezkép (`epbash.img`) elkészítése a forráskódból

1. A szükséges csomagok:
   - Manjaro: `sudo pacman -S --needed sdcc gcc python git mtools`
   - Debian/Ubuntu: `sudo apt install sdcc gcc python3 git mtools`

   Az `sdcc` 4.6-os legyen. Egyes Linuxok (a Manjaro is) olyan SDCC-t adnak, amely hosszabb kódot készít, és a program nem fér be (`TOO BIG`).
   Ilyenkor a `build.sh` magától letölti a hivatalos 4.6.0-t a `.sdcc` mappába (`./sdcc.sh`, 21 MB), és azzal fordít újra.
2. A forrás kicsomagolása a git bundle-ből, majd fordítás:

       git clone epbash.bundle epbash
       cd epbash
       ./build.sh                    # elkészül: build/BASH.COM, build/BASH.MAN és build/BASHEN.MAN
       ./mkdisk.sh                   # elkészül: build/epbash.img

3. Ha mást is szeretnél a lemezre, add meg a `mkdisk.sh` után, akármennyit. A fájlok a `/bin` könyvtárba kerülnek, egy **mappa**
   mindennel együtt a lemez gyökerébe:

       ./mkdisk.sh ~/letoltes/EPVI.COM ~/ep128emu/games/hami ~/ep128emu/games/thedeep

   Az emulátor mappájába másolva, például az EPVI-vel és a HAMI-val:

       SIZE=1440 ./mkdisk.sh ../epvi/build/epvi.com ../hami/build/HAMI.COM ../hami/build/HAMI.DAT
       cp ./epbash.sh ~/ep128emu/games/epbash/
       cp ./build/epbash.img ~/ep128emu/games/epbash/

   Az adatfájlos játékot (mint a HAMI) a saját könyvtárából indítsd: `cd /bin`, majd `hami`. Mappaként feltéve a `games` listájában is ott van.

   Az EPVI, az EPZ80 és az EPBA együtt nem fér el 1,44 MB-on. Az emulátorhoz készülhet 2,88 MB-os lemezkép is, valódi meghajtóba ez nem való:

       SIZE=2880 ./mkdisk.sh ../epvi/build/epvi.com ../epz80/build/EPZ80.{COM,DAT,CFG} ../epba/build/EPBA.{COM,DAT,CFG}

   A lemezkép alapból 1,44 MB-os. Valódi hajlékonylemezhez 720 KB-os készül így (`build/epbash720.img`):

       SIZE=720 ./mkdisk.sh

4. Futtatás emulátorban, ugyanebből a mappából: `./epbash.sh` (részletek az 1. fejezetben).

- A `mkdisk.sh` minden alkalommal **új, üres lemezképet** készít, a régi `build/epbash.img` tartalma elvész.
- A lemezre a `BASH.COM`, a `BASH.MAN`, az automatikus indításhoz az `EXDOS.INI`, valamint a `demo/` mappából a `BASH.RC` és a minták kerülnek.
- Új verzió meglévő lemezképre, a többi fájl megtartásával: `mcopy -o -i epbash.img build/BASH.COM build/BASH.MAN build/BASHEN.MAN ::`
- Ha már van meg klónod, a frissítés: `git pull /ut/az/uj/epbash.bundle main`

### Új kiadás

    git commit ...                # előbb a forrás, mert a program ennek az azonosítóját írja ki
    ./release.sh                  # minden a build/ mappába kerül (kell hozzá a zip)

Elkészül a `build/BASH.COM`, a `build/BASH.MAN`, a `build/BASHEN.MAN`, a két lemezkép, a PDF-kézikönyv és a `build/epbash_sdkartya.zip`. A zip tartalma lépésenként: a PDF-kézikönyv 3. fejezete.

### A PDF-kézikönyv

    ./docs.sh                     # elkészül: build/docs/EPBASH_kezikonyv.pdf

Python 3 és Google Chrome vagy Chromium kell hozzá (Manjaro: `sudo pacman -S chromium`); más böngésző: `BROWSER=... ./docs.sh`.
A szöveg forrása a `docs/kezikonyv.md`, a parancsok leírása a `man/` mappából kerül bele, így a kettő mindig egyezik.

### Teszt

A `./build_host.sh` ugyanazt a forrást Linuxra fordítja, a `test/diff.py` az igazi bash-sel hasonlítja össze; a `test/epdiff.py`
ugyanezeket a teszteket az emulált Enterprise-on futtatja. A `test/fuzz.py` véletlen programokat hasonlít össze a bash-sel, a `test/oom.py` minden parancsot kifogyó memóriával próbál ki. A felépítést a `CLAUDE.md` írja le.

## 10. Változások

**1.33.4** (2027-01-01)

- **Harmadik, célzott próba** az előző két körben átírt részeken, főleg 128 KB-on, több ezer véletlen parancssorral az igazi `bash`-hez hasonlítva. Csak javítások vannak benne, a legtöbb hiba régi volt:
- **Függvények és aliasok:** a külön indított parancsfájlban (`sh fájl`), a `( ... )` és a `$( ... )` belsejében megadott függvény megmaradt a hívó shellben is, és felülírhatta vagy törölhette az ottani azonos nevűt. Most a végén minden visszaáll.
- **`command` és `builtin`:** ha a velük indított parancs függvényt adott meg (például `command . fájl`), vagy hibával állt le, a shell összes többi függvénye elveszett. Kijavítva.
- **`sed`:** az `s/mit/mire/12` a tizenkettedik helyett a második előfordulást cserélte; az `/a/,+2` és az `5,9` alakú tartomány eggyel több vagy kevesebb sorra vonatkozott, ha közben az `n` vagy az `N` sort lépett.
- **`printf` és `echo -e`:** a `\0` és a `\x00` bájt kimaradt a kimenetből, így bináris fájlt nem lehetett velük írni. Most kiírják.
- **`[ a -ef b ]`** ugyanazt a fájlt más úton megadva (`f` és `./f`) nem ismerte fel.
- **Előzmények:** ha a `bash.his` végéről hiányzott a sorvége, 256 KB-tól az utolsó sor összeragadt a következő paranccsal (az 1.33.2 óta).
- **Apróságok:** a `BASH_REMATCH` sikertelen `=~` után üres; a `getopts` a végén törli az `OPTARG` változót; a `${tömb[@]: -2}` hézagos tömbnél is a `bash` szerint számol; az `uniq` ismeretlen kapcsolóra a használatát írja ki, nem hagyja figyelmen kívül.

**1.33.3** (2027-01-01)

- **`asm` és az EPVI `:run` parancsa:** az `asm`-mal készült program indulásakor egy rossz pillanatban érkező megszakítás elronthatta a program végén a visszatérést: a gomb megnyomása után fekete maradt a képernyő. Ritka hiba volt, az 1.30.1 óta. Kijavítva; a korábban lefordított programokat fordítsd újra.

**1.33.2** (2026-12-31)

- **Második, célzott próba** az 1.33.1-ben átírt részeken, írásvédett lemezzel, a kézikönyv példáival és hosszú, vegyes munkamenetekkel. Csak javítások vannak benne:
- **Eltűnő prompt, leálló shell:** az 1.33.1-ben a memória rendezése néha egy használatban lévő változót is felszabadított. Főleg az `mc` többszöri megnyitása és a parancssora után fordult elő: eltűnt a prompt, majd a shell nem válaszolt. Fájl nem sérült. Kijavítva.
- **Írásvédett lemez:** az `rm`, az `mv`, az `rmdir`, a `touch`, a `chmod` és az `unzip` hibaüzenet nélkül, sikert jelezve ért véget, pedig a lemezen semmi sem változott. Most kiírják, hogy `Write protected disk`, és a `$?` értéke 1.
- **128 KB, írásvédett lemez:** egy ilyen sikertelen írás után a shell `BASH.COM ?` kérdéssel megállhatott. Már nem áll meg.
- **Olvasási hiba:** ha egy fájlt a lemezről nem lehetett végigolvasni, a `cat` és a többi szövegkezelő parancs úgy tett, mintha ott volna vége. Most `read error` üzenetet ír.
- **Lassú visszatérés:** a `bash.his` előzményfájl csak nőtt, és a shell minden program után végigolvasta. 40 KB-nál ez 20 másodperc volt. Most csak a fájl vége kell (a legújabb 14 KB), és a következő mentés a hosszú fájlt meg is rövidíti. A `history` is gyorsabb.
- **`grep`:** nagyon hosszú soroknál (képek, zenék, programok, például `grep -r szó /demo`) `out of memory` hibával megállt. Most végigmegy, és a linuxoshoz hasonlóan csak annyit ír: `Binary file ... matches`.
- **Nehéz keresőminták:** 128 KB-on 3-5-ször gyorsabbak, és nagyon sok ilyen sor után sem fogy el a memória.
- **`tr`:** a nulla kódú bájtot is cseréli és törli (`tr '\0' '\n'`).
- **`cmp`:** egyetlen fájlnévvel a bemenettel hasonlít össze (`... | cmp fajl`), mint Linuxon.
- **`du` és `find`** könyvtár megadása nélkül: a `du` nem írta ki a `.` nevet.
- A man oldalakon két rossz példa javítva (függvények, `xxd`).

**1.33.1** (2026-12-31)

- **Alapos végigpróbálás a kiadás előtt.** Az összes parancs, a programindítások és a FAT-tesztek újra lefutottak angol és német gépen, EXOS 2.0-val is, 128 KB-tól 1,6 MB-ig. Ezek a hibák derültek ki, és mind javítva vannak:
- **EXOS 2.0-s gép:** a shell nem ismerte fel a képernyő helyét, ezért minden kiírás többszörösen lassú volt, és az `mc`-ben nem látszottak a fájlok színei. Most ugyanolyan gyors és színes, mint a többi gépen.
- **Német gép:** két szint mély könyvtárban a prompt és a `pwd` rossz útvonalat írt (`q:/a'b`), a `cd ..` és az `ls ..` pedig rossz helyre mutatott.
- **128 KB, `mc`:** egy program után gyorsan gépelve az `mc` parancssora betűket hagyott ki.
- **128 KB, `epz80`:** ha előtte már futott olyan program, amelyből a shell visszatért, az `epz80` paraméter nélkül szó nélkül kilépett. A leckéi ilyenkor nem férnek el; a shell most ezt kiírja, és azt is, mit tegyél.
- **`exec`:** ha a program nem indítható el, a shell megmarad, nem a BASIC jön.
- **A `--` jelölés** (itt vége a kapcsolóknak) minden parancsnál használható, így a kötőjellel kezdődő nevű fájl is kezelhető: `rm -- -a`. A fájl neve ilyenkor `./-a` alakban jelenik meg.
- **Nagyon összetett keresőminták** (például `(a*)*b`) a `grep`-ben, a `sed`-ben, az `awk`-ban és a `[[ =~ ]]`-ben: egy hosszabb sornál gyakorlatilag sosem lettek készen, most azonnal.
- **`patch`:** már alkalmazott résznél, egymáshoz közeli módosításoknál és újsor nélkül végződő fájlnál is ugyanazt adja, mint a linuxos (4800 véletlen esetben összevetve).
- **`tr`:** a `\-` magát a kötőjelet jelenti, nem tartományt.
- **`printf`:** több ezer karakter széles mezőhöz is elég a memória.
- **Nagyon hosszú, pontosvesszőkkel tagolt sor** egy szkriptben (akár `zip`-pel a közepén) nem áll meg `out of memory` üzenettel, 128 KB-on sem.
- **`cut -c`:** bármilyen hosszú sorral elbánik, eddig kb. 4000 karakter fölött elfogyott a memória.
- **Nagy változók:** hosszabb szkript közben a szabad memória szétdarabolódhatott, és egy 2 KB-os változó kiírása `out of memory` hibával állt meg. A shell a parancsok között rendbe teszi a memóriát.
- A kézikönyv nyolc elavult mondata is javítva lett, főleg a méretek és a programok helye.

**1.33** (2026-12-31)

- **`epsuite --all-versions` csak szöveget ír ki:** a telepített programok verziója és helye rögtön a prompt alatt jelenik meg, az EPSUITE felülete nem indul el. A shell minden partíciót végignéz, és minden megtalált példányhoz ír egy sort. A kimenet fájlba vagy csőbe is irányítható. Ez is addig működik, amíg az `epsuite` mappa a kártyán van.

**1.32.2** (2026-12-31)

- Javítás: EXOS 2.0-s gépen (az első gépek ROM-ja) a shell az IS-BASIC-ből vagy az `EXDOS.INI`-ből indítva kiírta a promptot, de nem fogadott billentyűt. A hibát az indulás 1.30.3-ban bekerült védelme okozta. EXOS 2.1-től minden jól működött, ott nincs változás.

**1.32.1** (2026-12-31)

- **Indulási próba az EPSUITE-hoz:** az EPSUITE telepítője a telepítés után meg tudja nézni, hogy a shell elindul-e. A próba alatt a shell elindul, kiszámol valamit, jelzi, hogy minden rendben, és magától visszaadja a vezérlést a telepítőnek. A kártyára nem ír semmit, és a `bash.rc` parancsai (például egy `mc` sor) ilyenkor nem futnak le.

**1.32** (2026-12-31)

- **Verziószám `-v` és `--version` kapcsolóval:** az `epvi -v`, `epz80 -v`, `epba -v`, `epdiag -v`, `epsuite -v` és `bash -v` (vagy `epbash -v`) egy sorban kiírja a verziószámot, és rögtön a prompt következik. A shell a számot a program fájljából olvassa ki, magát a programot nem indítja el. Ezért 128 KB-on, csőben és `$(epvi -v)` alakban is működik, a már telepített régebbi verziókkal is.
- **`epsuite --all-versions`** a neve annak, ami az 1.31-ben `epsuite ver` volt: kiírja, melyik programból milyen verzió melyik partíción van (EPSUITE 1.14-től). Más szóra az `epsuite` a rövid használatát írja ki.

**1.31** (2026-12-31)

- **A programok helyét a `bash.rc` adja meg.** A `BIN` könyvtár eddig a shellbe volt építve, most a `bash.rc` `PATH` sora mondja meg, hol keressen: `PATH=".;q:/bin;q:/epsuite"`. A `help` is ezek szerint sorolja fel a telepített programokat.
- **Frissítéskor fontos:** ha a régi `bash.rc`-dben nincs `PATH` sor, az EPSUITE telepítője (1.14-től) beírja. Kézi frissítésnél neked kell, a shell induláskor kiírja a pontos sort.
- Ha egy könyvtár nincs meg a kártyán (például letakarítottad az `epsuite` mappát), a shell kihagyja a `PATH`-ból.
- Az `epsuite ver` átadja a szót az EPSUITE-nak, amely kiírja a telepített verziókat (EPSUITE 1.14 kell hozzá). Az `epsuite` magában a telepítőt indítja.
- Javítás: a 720 KB-os lemezképről az 1.30.4-ben hiányzott a `man` parancs.

**1.30.4** (2026-12-31)

- **`mc`, meghajtóváltás (CTRL+L):** a listában elég leütni a meghajtó betűjelét, például `f`, és a panel azonnal átvált. Eddig a rövid leütés többnyire elveszett, amíg a lista a partíciók szabad helyét számolta. A lista alatt most egy sor is emlékeztet erre.
- Javítás: ha ESC-kel zártad be a listát, a felirata ott maradt a parancssor helyén.

**1.30.3** (2026-12-31)

Hibajavító kiadás.

- **A shell indulása is védett:** amikor az IS-BASIC vagy az `EXDOS.INI` tölti be a `BASH.COM`-ot, ugyanaz a ritka EXOS-hiba lefagyaszthatta a gépet, mint a programok indításakor (1.30.1, 1.30.2). A fájl elején most egy kis rész a betöltés kényes pillanatára leállítja a megszakításokat, aztán kiveszi magát a memóriából. Az emulátorban sűrű megszakításokkal terhelve a régi shell 156 indulásból 12-szer lefagyott, az új egyszer sem. A szabad memória ugyanannyi, mint eddig.

**1.30.2** (2026-12-31)

Hibajavító kiadás.

- **Programok indítása SD-kártyáról 128 KB-os gépen is javítva:** az 1.30.1 javítása csak akkor hatott, ha a shell visszatérő része a memóriában volt. Ha nincs ott (128 KB-os gépen, vagy `BASHRET=0` beállítással), a shell mostantól maga olvassa be a programot, nem az EXOS betöltőjével. Ez nem foglal plusz memóriát, `BASHRET=1` sem kell hozzá. Az emulátorban sűrű megszakításokkal terhelve a régi shell 100 indításból 7-szer lefagyott, az új egyszer sem.
- A programok saját vermet kapnak induláskor. Eddig az EXOS vermével indultak, és ha az első néhány utasítás alatt jött megszakítás, a gép lefagyhatott.
- IS-BASIC-ből indított programoknál és hajlékonylemeznél minden a régi.

**1.30.1** (2026-12-31)

Hibajavító kiadás.

- **Programok indítása SD-kártyáról:** ha a shell egy programot indított, a gép néha fekete képernyővel lefagyott. Hogy milyen gyakran, az azon múlt, hol vannak a fájlok a kártyán: az emulátorban egy ilyen kártyán az EPBA 210 indításából 38 nem sikerült, a javítás után ugyanott 328-ból mind. Az EXOS betöltője rosszul tűri, ha közben megszakítás érkezik; a shell mostantól leállítja a megszakításokat a betöltés idejére, és a program első utasítása előtt engedi vissza. A programokhoz nem kell nyúlni. (A visszatérésnél ugyanezt az 1.28.1 javította.)
- 128 KB memóriával csak akkor hat, ha a shell visszatérő része a memóriában van (`BASHRET=1`). IS-BASIC-ből indított programoknál, hajlékonylemeznél minden a régi.

**1.30** (2026-12-31)

- **A shell bárhonnan indítható, bármelyik partíción van.** Eddig a saját fájljait az induláskor aktuális könyvtárban kereste. Most a `BASH.COM` helyét keresi meg, és minden fájlját mellette olvassa és írja: `BASH.RC`, `BASH.HIS`, `BASH.MAN`, `BASHEN.MAN`, `GAMES.DAT`, `MC.MNU`, `MC.EXT`, `MC.INI`, `TODO.TXT` és a többi. Ha például minden a `Q:` partíción van, az `F:`-en állva a `load "q:\bash.com"` is elindítja, és az aktuális könyvtár az `F:`-en marad.
- A `PATH` és a `HOME` is ehhez igazodik: a `Q:\BIN` programjai (EPVI, EPZ80, EPBA, EPDIAG) minden meghajtóról és könyvtárból a nevükkel indulnak.
- Ha a kártyán több `BASH.COM` van, például egy régi az `F:`-en, a shell csak a saját változatát fogadja el. A régi helyen maradt `BASH.RC` és `MC.MNU` nem zavar.
- Az `EXDOS.INI` helye nem változott: az első partíció gyökere. Elég bele egy sor: `LOAD Q:\BASH.COM`.
- **Hiányzó mappa:** ha a `mcedit`, az `edit`, a `paint`, a `compose`, a `sheet`, illetve az `asm`, a `basc` és a `dasm` `-o` kapcsolója olyan könyvtárba írna, ami nincs, megkérdezi, hogy létrehozza-e. Több szint is lehet, például `mcedit q:/uj/szoveg/a.txt`. Az útvonal nélküli név továbbra is az aktuális könyvtárat jelenti.
- Az `mc.mnu` és az `mc.ext` egy alkönyvtárban most is felülbírálja a közöset, a meghajtók gyökerében lévőt viszont csak akkor olvassa, ha ott van a shell is.

**1.29** (2026-12-30)

- **Angol `man` oldalak:** mind a 113 oldalnak van angol változata is. A `LANG=EN` sor a `bash.rc`-ben az angolra vált, a `LANG=HU` vissza a magyarra; a parancssorba írva is azonnal hat. Alapból minden magyar marad. A parancsok üzenetei (például a `command not found`) az igazi bash-hez hasonlóan angolul vannak, ezt a beállítás nem változtatja meg.
- Az angol oldalak új fájlban vannak: `BASHEN.MAN`, a `BASH.COM` mellett a helye. Ha hiányzik, a magyar oldal jelenik meg. A 720 KB-os lemezképen nem fér el, ott csak a magyar van.
- Az általános témáknak angol nevük is van (`man variables`, `man loops`, `man quoting`), az angol oldalakat a magyar nevükön is meg lehet nyitni.

**1.28.1** (2026-12-30)

- **Visszatérés a shellbe:** ha egy program (például az EPBA) után SD-kártyáról jött vissza a shell, a gép néha fekete képernyővel lefagyott, az EPSUITE-tal telepített kártyán az emulátorban kb. minden huszadik alkalommal. Az EXOS betöltője rosszul tűri, ha közben megszakítás érkezik. A shell mostantól megszakítás nélkül töltődik vissza: a javítás előtt 253 visszatérésből 16, utána 268-ból egy sem fagyott le. Hajlékonylemeznél minden maradt a régiben, mert ott a motorhoz kell a megszakítás.
- A `man top` leírja, hogy a PID a shell egy részének a sorszáma, nem folyamatazonosító.

**1.28** (2026-12-30)

- **A lefordított BASIC-programok sokkal gyorsabban írnak a képernyőre.** A `basc` programjai a szöveget közvetlenül a képernyőmemóriába teszik, nem az EXOS szerkesztőjén át. Az emulátorban mérve:

| Mit csinál a program? | IS-BASIC | 1.27 | 1.28 |
|---|---|---|---|
| 2000 `PRINT AT` egy-egy karakterrel | 113 mp | 21 mp | 3,5 mp |
| 1000 lépés egy játékban | 176 mp | 69 mp | 4,6 mp |
| 20 teli képernyő | 70 mp | 35 mp | 1,3 mp |
| 500 sor görgetéssel | 80 mp | 49 mp | 4,3 mp |

- **`CHAIN` a fordítóban:** a `CHAIN "JATEK"(1,N$)` a `jatek.com` programot indítja, az értékek a `PROGRAM "JATEK"(P,N$)` sor változóiba kerülnek, a képernyő megmarad. A `RUN "JATEK"(1,N$)` ugyanezt teszi. Mindkét programot le kell fordítani.
- **Fordítás egy gombbal:** az EPVI-ben (1.22-től) a `:run!`, az EPBA szerkesztőjében (1.6-tól) a SHIFT+F5 lefordítja és futtatja a programot, utána visszatérsz a szerkesztőbe.
- **Javítás:** ha egy lefordított programot az IS-BASIC-ből indítottál (`LOAD`), az `INPUT` a saját kérdőjelét is a válasz részének vette, és számnál hibával megállt. A shellből indítva ez nem fordult elő.
- A legkisebb lefordított program 12 helyett kb. 15 KB. A régi `.COM` programjaid továbbra is működnek; a gyorsabb kiíráshoz fordítsd le őket újra.
- A kézikönyv új címlapot kapott: a verziószám az alcím helyén, alul az Enterprise One Two Eight logó.

**1.27.1** (2026-12-30)

- **A `basc` pontosabban követi az IS-BASIC-et.** Több száz véletlen programot futtattam az eredeti BASIC-ben és lefordítva is, ezek a hibák derültek ki, és mind javítva vannak:
  - `<` és `>` két szöveg között: az IS-BASIC-ben a hosszabb szöveg a nagyobb, és csak az egyforma hosszúak számítanak betűrendben. A lefordított program eddig mindig betűrendben hasonlított. A `SELECT CASE` szöveggel ugyanígy.
  - `HEX$`: több szám vesszővel elválasztva, hibás jegynél hibaüzenet.
  - Egymásba ágyazott `WHEN … USE` blokkok, `EXIT HANDLER`, hiba a hibakezelőben, `GOTO` a blokkból, `STOP` a blokkban, `CONTINUE` a `SELECT CASE` sorában történt hiba után.
  - `EXLINE` és a hibaüzenet ritkán rossz sorszámot adott, ha a változónak még nem volt értéke.
  - `PRINT USING`: a `%` és `*` jeles mezők, a negatív számok kerekítése, és az 1-nél kisebb számok (a .5 helyett 5.5 jelent meg).
- **128 KB memóriánál** az EPVI `:run` parancsa egy `.asm` fájlra az 1.27-ben „out of memory” üzenettel a BASIC-be lépett ki. Most újra működik.
- 128 KB-nál, `BASRUN=basc` mellett a `:run` egy `.bas` fájlra szó nélkül visszatért az EPVI-be. Most kiírja, hogy kevés hozzá a memória.
- **Indulás:** az EXOS egy program indítása közben is enged megszakítást, és ez ritkán megakasztja a gépet, bármelyik programnál. Az EPBASH a rossz állapot egy részét most helyreállítja, így ritkábban áll meg.

**1.27** (2026-12-30)

- **Új parancs: `basc`, BASIC-fordító.** Egy IS-BASIC programból önálló, gyors `.COM` programot készít, amely a BASIC és a shell nélkül is fut. Egész számokkal számoló program 35–40-szer, tizedes számokkal 4–8-szor, szövegekkel kb. 13-szor gyorsabb, mint a BASIC-ben. `basc -r jatek.bas` rögtön el is indítja.
- **Az EPVI-ből is:** ha a `bash.rc`-ben `BASRUN=basc` áll, a `:run` egy `.bas` fájlt lefordítva futtat, hiba esetén a hibás sorra áll. Nem kell hozzá új EPVI.
- Az `mc` F2 menüjében a `p` lefordítja a BASIC-programot. Ha saját `MC.MNU` fájlod van, a sort át kell venned a csomagban lévőből.
- Új minta: `demo/primek.bas`, prímszámok 10 000-ig: a BASIC-ben 164, lefordítva 7–8 másodperc.
- A `basc` 256 KB memóriától működik. A 720 KB-os lemezképen (`epbash720.img`) helyhiány miatt nincs benne.

**1.26** (2026-12-30)

- Gyorsabb `games`: a lista összerakása 1005 programnál 208 helyett 78 másodperc (SD-kártya, 1,6 MB memória). A lista tartalma ugyanaz.
- Gyorsabb másolás sok kis fájlnál: 180 fájl egy könyvtárban 180 helyett 108 másodperc, az `mc`-ben (F5) is. A nagy fájlok ideje nem változott. Az EXDOS továbbra is minden kiírt szektort ellenőriz.
- Gyorsabb parancsok: `cut -c1` 800 soron 17 helyett 3,3 másodperc, `sort -n -k2` 800 soron 23 helyett 19, `grep "a.*b.*c.*z$"` 95 KB szövegen 31 helyett 21.
- Javítás: ha a `cp -r` egy könyvtárat lemezhiba miatt nem tud végigolvasni, hibát jelez. Eddig szó nélkül abbahagyta, és egy másik meghajtóra szóló `mv` ezután törölhette az eredetit.
- A 720 KB-os lemezképről (`epbash720.img`) helyhiány miatt a `compose` is lekerült.

**1.25.1** (2026-12-30)

- Új: az `epdiag gepem.txt` parancs a felület nélkül lefuttat minden mérést és tesztet, és az összes adattal a fájlba írja (EPDIAG 1.2 kell hozzá). A shell adja át a fájlnevet.

**1.25** (2026-12-29)

- Az EPINFO új neve **EPDIAG** (`epdiag`). A `help` és a kézikönyv is így ismeri. A régi `EPINFO.COM` és `EPINFO.CFG` törölhető a kártyáról, ha az új már fent van.
- Új: a **CTRL+O** az `mc`-ben parancssort ad az aktuális könyvtárban, mint a linuxos `mc`-ben. Akárhány parancs futtatható, az újabb CTRL+O visszahozza a paneleket. A `cd` a panelt is átviszi, az innen indított program ide tér vissza. Az `mcedit` CTRL+O képernyőjéből is CTRL+O hoz vissza.
- Javítás: ha az `mc`-ből egymás után több programot indítottál (EPVI, EPZ80, EPBA, majd bármi), a másodikból kilépve a parancssor jött be az `mc` helyett. Most mindig az `mc` jön vissza.

**1.24.1** (2026-12-29)

- Javítás: a külső botkormány irányai felcserélve működtek (fel: jobbra, le: balra, balra: le, jobbra: fel). Most mindkét csatlakozón minden irány a helyén van, a tűzgombbal együtt is, és a `keytest` is jól mutatja.

**1.24** (2026-12-29)

- Új: a `help` a shell parancsai alatt külön blokkban kiírja a `/bin` könyvtárban lévő programokat. Az EPVI, az EPZ80, az EPBA és az EPINFO mellett az is ott áll, mire való. Csak az látszik, ami fent van a kártyán. A teljes lista elfér egy képernyőn.
- Kikerült az induláskori verzióellenőrzés és a `verziok.txt`. A frissebb programokat az EPSUITE telepítője mutatja meg.
- Kikerült a `kiadas/` mappa. A `./release.sh` mindent a `build/` mappába készít, a csomagban csak az EPBASH saját fájljai vannak. A `./release.sh csomag` megszűnt.
- Javítás: ha a `sheet` mentésénél olyan nevet adtál meg, amit a lemez nem fogad el (például `+` jellel), egy `SHEET0.TMP` ott maradt a lemezen.

**1.23** (2026-12-29)

- Új a csomagban: **EPINFO 1.0, diagnosztikai program.** Az `epinfo` parancs indítja, az ESC hoz vissza. F1–F8: a gép adatai, memóriatérkép, EXOS, meghajtók, chipek és bővítőkártyák, sebességmérés, tesztek, mentés szövegfájlba. Az 1,44 MB-os lemezképen is rajta van.
- Az induláskori verzióellenőrzés és a `verziok.txt` az EPINFO-t is ismeri.

**1.22** (2026-12-29)

- A £ és a `#` a fájlban ugyanaz a jel, ezért a gépen mindenhol £ látszik, és a SHIFT+3 írja be, a megjegyzéseknél is. Linuxon ugyanez `#`. A CTRL+3 megszűnt.
- `verziok.txt`: ebben áll az EPVI, az EPZ80 és az EPBA legfrissebb verziója, a fordítás innen olvassa. Ha újabb program kerül a `kiadas/` mappába, a sora magától frissül.
- A csomagban EPVI 1.20.5, EPZ80 1.9.1 és EPBA 1.3.2.

**1.21** (2026-12-29)

- Induláskor megnézi a `/bin` könyvtárban az EPVI, az EPZ80 és az EPBA verzióját, és szól, ha van frissebb. A shell azokat a verziókat ismeri, amelyekkel megjelent.
- A £ és a `#` két külön jel: a SHIFT+3 a £, a CTRL+3 a `#`. A `bash.rc`-ben és a parancsfájlokban `#` látszik.
- A `.bas` fájlokban az `edit`, az `mcedit`, a `less` és az `mcview` £-ot mutat és ír, ahogy az IS-BASIC. A fájlban a BASIC saját jele van.

**1.20.3** (2026-12-29)

- A `#` a shell képernyőjén valódi `#`, eddig a gép betűkészlete miatt £ látszott. A gomb ugyanaz: a £ feliratú (SHIFT+3). Az EPVI, az EPZ80 és az EPBA már eddig is `#`-ot mutatott, az IS-BASIC-ben ez a jel továbbra is £.

**1.20.2** (2026-12-28)

- EPZ80 1.9 a csomagban: az első lecke rajzokkal mutatja be a gépet, a memóriát, a processzort, az órajelet és a megszakítást; az F7 a leckéknél nyolc háttérfejezetet nyit a Z80 működéséről.
- **Külső botkormány:** az 1-es és a 2-es csatlakozóban lévő joystick is működik mindenhol, ahol a beépített. Tűzgomb: ENTER; a gomb és egy irány együtt: lapozás vagy kijelölés, ESC, TAB; nyomva tartva: menü. Kikapcsolás: `JOY=0`.
- Javítás: a `games` alsó sora (`type: search ...`) 1000 játék felett eltűnt.
- A `games` felső sorában látszik, hogyan lehet lapozni (SHIFT + fel, le) és az elejére, végére ugrani (CTRL + fel, le).

**1.20.1** (2026-12-28)

- Javítás: a `saver clock` (nagy óra) mozgatása közben a videojel sok képnél egy sorral rövidebb vagy hosszabb lett (311 vagy 313 sor 312 helyett). Emiatt egy érzékeny monitor elveszíthette a képet. Most minden kép 312 soros.
- EPBA 1.3.1 a csomagban: a leckék billentyűjének neve SHIFT+F1.

**1.20** (2026-12-28)
- **Nincs többé F9 és F10.** Az Enterprise 128-on nyolc funkcióbillentyű van, ezért az `mc`, az `mcedit`, az `mcview`, a `sheet` és a `compose` alsó sora, menüi és súgója a valódi billentyűket írja: SHIFT+F1 a menü, SHIFT+F2 a kilépés. A billentyűk maguk ugyanazok, mint eddig.
- Új: `top`, `sysinfo`, `memtest`, `bench`, `keytest`, a gép vizsgálatára (5. fejezet, a kézikönyvben a 20. fejezet).
- Javítás: a `date -s` után a shell futási ideje (`SECONDS`, `time`) nem ugrik el.

**1.19.5** (2026-12-28)
- Gyorsabban indul az `epvi`, az `epz80` és az `epba`, és gyorsabb a visszatérés is (512 KB memóriával, emulátorban mérve):

  | | floppyról eddig | most | SD-kártyáról eddig | most |
  |---|---|---|---|---|
  | `epvi kod.bas` | 8,3 mp | 6,2 mp | 5,5 mp | 4,2 mp |
  | `:debug` az EPVI-ből az EPBA-ba | 12,4 mp | 8,3 mp | 8,3 mp | 5,6 mp |
  | `epz80 hello.asm` | 9,7 mp | 5,7 mp | 6,1 mp | 3,5 mp |
  | az EPVI-ből vissza a shellbe | 5,3 mp | 4,5 mp | 3,4 mp | 2,6 mp |

- A shell ezek előtt nem írja ki az előzményeket a lemezre (a memóriában viszi át őket), nem dobja el feleslegesen a memóriában lévő részeit, és nem törli többször a képernyőt.
- EPVI 1.20.4, EPZ80 1.8.4 és EPBA 1.3 a csomagban, mindhárom gyorsabban indul. Az EPZ80 és az EPBA leckéi ott folytatódnak, ahol abbahagytad.
- Javítás az EPZ80-ban: 128 KB-os gépen az `epz80 fájl.asm` után az F1 (súgó) felülírta a shell memóriáját, és kilépéskor lefagyott a gép.
- A leírásban: hogyan kapcsolható ki az emulátor sebességkorlátja.

**1.19.4** (2026-12-28)
- Javítás: az `mcedit` szövegében nem látszott, hol áll a kurzor. Most sárga téglalap mutatja.
- A leírásban: mit tesz az F9 és az F10 az emulátorban, és mi van helyettük.

**1.19.3** (2026-12-28)
- Új, gyorsabb programok a csomagban, a shell nem változott:
  - EPVI 1.20.3: nagy fájlokban gyorsabb a `:s`, a `:g`, a `:>` és a keresés; ha a `:s` közben elfogy a memória, nem vész el szöveg, és nem fagy le.
  - EPZ80 1.8.1: szerkesztés után gyorsabban indul az F5, a szerkesztő is gyorsabb.
  - EPBA 1.1.1: egy 300 soros program 63 helyett 17 másodperc alatt nyílik meg, az indulás 256 KB-tól 2,8 helyett 1,5 másodperc.
- A `mkdisk.sh` 2,88 MB-os lemezképet is készít az emulátorhoz (`SIZE=2880`), ezen az EPVI, az EPZ80, az EPBA és egy játék együtt is elfér.
- Az 1.19.2 második csomagjában lévő EPBA 1.1 és EPZ80 1.8 hibás volt (az EPBA szerkesztőjében sor tűnhetett el, az EPZ80 nem nyitotta meg a több fájlból álló projekteket). Aki azt tette fel, cserélje le.

**1.19.2** (2026-12-28)
- **A többi program is gyorsabb.** Emulátorban mérve, 4 MHz-en, 1,6 MB memóriával:

| Művelet | Az 1.19.1-ben | Most |
|---|---|---|
| `mcdiff`: egy sorral lejjebb | 1,6–1,8 mp | 0,1 mp |
| `mcdiff`: két 171 soros fájl összevetése, 31 eltérés | 21 mp | 9 mp |
| `mcdiff`: lapozás | 1,5–1,9 mp | 1,4–1,6 mp |
| `edit`: ENTER, sor törlése | 0,5 mp | 0,15 mp |
| `sheet`: lapozás | 1,8 mp | 1,2 mp |
| `less`: lapozás | 1,05 mp | 0,85 mp |
| `mcview`: hexa lapozás | 1,25 mp | 1,1 mp |
| `mcview`: lapozás | 1,05 mp | 1 mp |
| `cat`, 200 sor | 2,4 mp | 2,2 mp |

- A gyorsulás oka: a szövegkirajzolás legbelső része gyorsabb lett, ezt minden program használja. Az `mcdiff` és az `edit` a képet mozgatja, és csak az új sort rajzolja ki. A `diff` és az `mcdiff` legtöbbet futó része assembly.
- Javítás: a jobbra görgetett `mcdiff` bal oldaláról szövegrészek hiányoztak.

**1.19.1** (2026-12-27)
- **Gyorsabb `mcedit`.** A kijelölés, a másolás, a törlés, a visszavonás és a keresés eddig az egész képernyőt újrarajzolta, most csak azok a sorok rajzolódnak újra, amelyek tényleg változtak. A menük, az ablakok és a lapozás is gyorsabb. A mért időket az `mcedit` leírása mutatja.
- A mellékelt EPZ80 1.7.3-as. A tudása ugyanaz, a forrása könnyebben lefordul más gépeken.

**1.19** (2026-12-27)
- Új a csomagban: **EPBA 1.0, IS-BASIC oktató- és debuggerprogram.** Az `epba` parancs indítja, az EPVI-ben a `:debug` egy `.bas` fájlban ezt nyitja meg, az `mc`-ben F2, majd `d`. A BASIC programba épített gépi kódot az EPZ80 lépteti, az eredménnyel a BASIC folytatódik.
- **Gyorsabb váltás a programok között.** 128 KB-on az EPVI `:debug` parancsától a következő program indulásáig 58 helyett 8 másodperc telik el, nagyobb memóriával minden váltás kb. 2 másodperccel rövidebb. A csak megjegyzésekből, `NÉV=érték` és `alias` sorokból álló `bash.rc` is gyorsabban lefut.
- Javítás: 640 KB alatt, tele lemeznél a programok nem indultak el (`pipe: Disk full`).
- Javítás: a hibátlan `asm` mindig törli a régi `ERRORS.ERR` fájlt, nem csak a `:run`.
- A mellékelt EPZ80 1.7.2-es: 128 KB-on a `:debug` és az `epz80 fájl` már nem lép ki szó nélkül.
- Ha a telepített SDCC-vel nem fér be a program (`TOO BIG`, például Manjarón), a `build.sh` magától letölti a hivatalos fordítót, és mindent újrafordít vele. Eddig a `./sdcc.sh` után a régi fordító részei megmaradhattak.
- Új minták: `demo/kod.bas`, `szorzo.bas`, `hiba.bas`, `fakt.bas`, `jatek.bas`, `game.bas`.

**1.18** (2026-12-26)
- Új: **`mcview`, fájlnéző a linuxos `mcview` mintájára**, szerkeszthető hexa nézettel. Mostantól az `mc` F3 ezt nyitja meg. A `less` megmaradt: F9, Options, vagy `VIEWER=less` a `bash.rc`-ben; `VIEWER=epvi` és bármilyen más parancs is lehet.
- Új: **`sheet`, táblázatkezelő** `.csv` fájlokhoz, képletekkel. Minta: `demo/bolt.csv`.
- Új: **`patch`**, a `diff` kimenetét alkalmazza. Véletlen fájlokon a GNU `patch`-csel összevetve.
- Új az `mc`-ben: **típus szerint színes fájlok** (`mc.col`), **találatok a panelben** (a keresésből `p`, vagy CTRL+X `!`).
- **Gyorsabb parancsfájlok:** egy 500 körös számláló ciklus 23,2 helyett 18,4 másodperc, 300 függvényhívás 23,6 helyett 19,4, 300 sor `read`-del 14,4 helyett 12,1.
- **Változás:** a `mc.ext` mintában a `.csv` sora kimaradt, mert ezeket most a `sheet` nyitja meg. Ha a saját `mc.ext` fájlodban benne van a `csv : sort %f | less` sor, töröld ki.
- A 720 KB-os lemezképről helyhiány miatt az `mcview`, a `patch` és a `sheet` is kimaradt, ott az F3 a `less`.
- Javítás: a `printf -- "..."` a `--` jelet írta ki.
- Javítás: a `release.sh` a kisbetűs néven a `kiadas/` mappába másolt programot (`epz80.com`) nem vette észre, és a régit csomagolta. Most az új kerül a régi helyére.
- Új: `./release.sh csomag`, a csomag fordítás nélkül; `./sdcc.sh`, a hivatalos fordító letöltése, ha a telepítettel nem fér el a program.
- A mellékelt EPZ80 1.7.1-es: hangszerkesztő, profilozó, kihívások; új mintaprogramja a `demo/hangok.asm`.

**1.17** (2026-12-26)
- Új: **`mcedit`, szövegszerkesztő a linuxos `mcedit` mintájára.** A képernyő, a menük, a billentyűk és a működés azt követi; véletlen billentyűsorozatokkal, lépésenként hasonlítottam az igazihoz. Az `edit` és az EPVI megmaradt, az `mc` F4 gombjához: `EDITOR=mcedit`. 256 KB memória kell hozzá.
- Új minta: `MCEDIT.MNU`, az `mcedit` saját menüje.
- A 720 KB-os lemezképről helyhiány miatt az `mcedit` is kimaradt, minden más rajta van.
- Javítás: ha az `mc`-ből indított parancs hibával vagy memóriahiány miatt állt meg, vagy CTRL+C-vel szakítottad meg, az `mc` is kilépett. Most kiírja a hibát, és egy billentyű után visszajönnek a panelek.
- Javítás: a `zip -r` egy sok fájlos könyvtárnál kifogyhatott a memóriából (512 KB-on kb. 180 fájlnál, az `mc`-ből is). Most a fájlok száma nem számít.

**1.16.1** (2026-12-26)
- **Német Enterprise 128:** a `[ ] { } \ | ~ @` jelek a német gépen is a saját alakjukkal látszanak (eddig Ä Ü ä ü Ö ö ß § volt a helyükön), a `compose` zongorája követi a német kiosztást.
- Javítás: a német gépen a `basic` parancs után lefagyott az IS-BASIC. Most ott is működik oda és a `:bash`-sel vissza is.
- A mellékelt EPVI 1.19.2-es, az EPZ80 1.6.1-es; ezek is a német gépre készült javításokat hozzák.

**1.16** (2026-12-25)
- A lemezkép (`epbash.img`) 1,44 MB-os lett, mert a shell és az EPVI együtt már nem fér el 720 KB-on. Valódi hajlékonylemezre az új `epbash720.img` való, EPVI nélkül.
- **Az `mc` kezelése a linuxos `mc`-ét követi.** Menüsor és legördülő menük (F9), gombos ablakok, az ESC-es (ALT helyett) és a CTRL+X-es billentyűk, CTRL+O, gyorslista (CTRL+\), gyors cd, szűrő, hatféle rendezés, rejtett fájlok, attribútumok, könyvtárméretek, adatpanel, szerkeszthető parancssor előzményekkel, `Dec 25 17:00` alakú dátum, a kijelöltek összege.
- **Változás a billentyűkben:** az F9 a menüt nyitja (a rendezés: ESC `t`), a CTRL+V lapoz (két fájl egymás mellett: CTRL+X CTRL+D), a CTRL+P fel lép (a fájl neve a parancssorba: ESC ENTER vagy ALT+ENTER), a SHIFT + fel, le kijelöl (lapozás: balra, jobbra).
- Új: `paint`, rajzprogram.
- Új: `compose`, zeneszerkesztő.
- Új: `undelete`, végleg törölt fájlok visszahozása.
- Új az `mc`-ben: könyvtárfa (CTRL+K), kilenc színtéma, F4 a képen a `paint`-et, a `.pt3` zenén a `compose`-t nyitja meg.
- **Gyorsabb parancsok.** 95 KB-os szövegfájlon, SD-kártyán mérve, az 1.15 és az 1.16 ideje:

| Parancs | 1.15 | 1.16 |
|---|---:|---:|
| `grep szó` | 152 mp | 13 mp |
| `grep` mintával (`a.*b.*c.*z$`) | 180 mp | 32 mp |
| `sed s/ab/XY/g` | 172 mp | 26 mp |
| `tr a-z A-Z` | 140 mp | 14 mp |
| `cmp` (két egyforma fájl) | 52 mp | 8 mp |
| `wc` | 13 mp | 5,4 mp |
| `tail -5` | 11 mp | 0,2 mp |
| `awk` (egy oszlop összege) | 67 mp | 46 mp |
| `cat` a képernyőre | 52 mp | 42 mp |
| `sort -n -k2` (800 sor) | 40 mp | 24 mp |
| `ls` (180 fájl) | 5,3 mp | 3,7 mp |

- A gyorsulás fő oka: a fájlokat 4 KB-os darabokban olvassa és írja (256 KB memóriától), a keresés átugorja azokat a helyeket, ahol a minta nem kezdődhet, a legtöbbet futó részek pedig assemblyben vannak. A parancsfájlok ciklusai csak pár százalékkal gyorsabbak.
- 512 KB-os gépen sok különböző parancs után is működik a `diff` és az `mcdiff` nagy fájlokon, és az `asm` hosszú programokon (eddig "too many lines for the memory" üzenettel megállhatott).
- Javítás: betelt lemeznél a `parancs > fájl 2>&1` lefagyaszthatta a gépet, mert a hibaüzenet is a tele lévő fájlba került volna. Most a képernyőre írja.
- Javítás: ha egy parancsfájl `parancs > fájl 2>&1` alakú sora hibával állt meg, a fájl üres maradt, és a helye elveszett a lemezen.
- A mellékelt EPVI 1.19-es (gépelés, kurzormozgás, lapozás kb. kétszer gyorsabb), az EPZ80 1.6-os (gyorsabb). Az `asm` a sok címkét tartalmazó forrásokat gyorsabban fordítja.

**1.15** (2026-12-24)
- Új: több fájlból álló programok. A `PROJECT.PRJ` felsorolja a forrásokat, az `asm` fájlnév nélkül az egészet fordítja; az EPVI-ben a `:run` és a `:debug` a projekt bármelyik fájljából működik.
- Az `asm` több mint kétszer olyan gyors: egy 685 soros program 16,4 mp helyett 7,2 mp.
- A `zip` meglévő ZIP-hez is hozzáad, kicseréli az azonos nevű fájlokat, és a `-d` töröl belőle. **Változás:** eddig a meglévő ZIP-nél hibát írt, a `-f` továbbra is újat kezd. A régi ZIP a munka végéig megmarad.
- Az `mc`-ben a ZIP-be F5-tel lehet másolni, F8-cal belőle törölni.
- Az `mc` 256 KB-os gépen is megtartja a paneleket: egy parancs után 5,2 mp helyett 0,5 mp múlva használható. Bővített gépen akkor is gyors marad, ha előtte sok különböző parancs futott.
- Javítás: hosszú, egysoros parancsoknál a memória sok apró darabra esett szét, ezért a `zip` és más nagyobb parancsok „out of memory” hibával állhattak le.
- A mellékelt EPVI 1.18-as: `K` súgó a kurzor alatti Z80 utasításról, EXOS hívásról vagy portról, `:tree` fájlfa panel a bal oldalon, 63 KB-nál nagyobb fájlok részekben (`:part`), `gf` a kurzor alatti fájl megnyitása, a fordítási hibák között fájlokon át is lépked. A mellékelt EPZ80 1.5-ös: gyakorlás véletlen feladatokkal (F6), új leckék a lapozásról és a ROM-ról, projektek, egymásba ágyazott `INCLUDE`, színes forrás a szerkesztőben.

**1.14.1** (2026-12-24)
- Az `mc` gyorsabb. SD-kártyán, 180 fájlos könyvtárral mérve: a megnyitás 4 mp helyett 2,4 mp, az `mc` indulása 8,4 mp helyett 3,6 mp, 200 KB másolása F5-tel 17 mp helyett 10 mp.
- Egy parancs vagy az F3 után az `mc` csak akkor olvassa újra a paneleket, ha közben változott valami a lemezen (hajlékonylemeznél mindig, mert azt ki is cserélhették). Így 180 fájlnál 8 mp helyett 0,6 mp múlva használható. A CTRL+R most is mindent újraolvas.
- Az F2 menü és a kérdések ablaka azonnal eltűnik.
- Lenyomva tartott nyílnál a lista nem gördül tovább másodpercekig az elengedés után.
- A `cp` is gyorsabb a 4 KB-nál nagyobb fájloknál (256 KB memóriától).

**1.14** (2026-12-24)
- Az `asm` makrókat is ismer: `MACRO`, `REPT`, `IF`, `ELSE`, `ENDIF`, `IFDEF`, `IFNDEF`, `DEFL`. Ugyanazok, mint az EPZ80 1.2-ben, ezért a makrós program a `:run`-nal és a `:debug`-gal is működik.
- A mellékelt EPZ80 1.2-es (memóriatérkép és keresés, rutinkönyvtár, makrók, fájlkezelés a debuggerben), új mintaprogramja a `demo/rajz.asm`.
- A mellékelt EPVI 1.15.1-es (256 KB-tól): a fordítási hibák között `:cn` és `:cp` lép, `gd` a címkéhez ugrik, a BASIC sorokat `:renum` számozza át.

**1.13** (2026-12-24)
- Új: `dasm`, visszafejtő. Kész programból assembly forrást készít, amelyet az `asm` bájtra pontosan visszafordít. A `less`-ben és az F3-nál a `d` gomb utasításként mutatja a bájtokat; az `mc`-ben F2, majd `a` a program forrását nyitja meg.
- Új: gyorsnézet az `mc`-ben (CTRL+Q, vagy F2 és `q`): a másik panel mutatja, mi van a kurzor alatti fájlban.
- Új: színes forráskód a `less`-ben, az F3-nál, a gyorsnézetben; az `mcdiff`-ben vastag kulcsszavak.
- Az `asm -e` (az EPVI `:run` parancsa) az összes kiírt hibát a forrás melletti `ERRORS.ERR` fájlba is leírja; sikeres fordítás törli.
- A mellékelt EPZ80 1.1-es: játékírás öt leckében (a kész kígyó játék a `DEMO` könyvtárban: `KIGYO.ASM`), 24 feladvány, valódi sebességű futtatás.
- Fordításhoz SDCC 4.6 kell; a régebbi 4.2-vel a program már nem fér el.
- Védelem az EXDOS egy hibája ellen: floppynál néha lefagyhatott a gép, ha az EXDOS éppen a lemez figyelése közben állította le a motort. A shell lemezműveletei közben ez már nem történhet meg. SD-kártyán ilyen nem volt.

**1.12.1** (2026-12-24)
- Javítva: az EPVI-ben a `:debug` utáni második `:debug` vagy `:run` hibaüzenettel a shellbe tért vissza, nem az EPVI-be.
- A mellékelt EPVI 1.14-es: a BASIC- és assembly-forrásokban a kulcsszavak vastagok, a megjegyzések kékek (256 KB memóriától).
- A mellékelt EPZ80 1.0-s, 24 leckével.

**1.12** (2026-12-24)
- Új: `asm`, Z80 assembler. Az EPVI-ben a `:run` az assembly forrást is lefordítja és futtatja, hiba esetén a hibás sorra áll; a `:debug` az EPZ80 oktató- és debuggerprogramban nyitja meg (EPVI 1.13).
- Új: `hexedit`, hexa szerkesztő; az `mc` nézőjéből az `e` gomb.
- `diff` és `mcdiff`: 16 000 soros fájlokig (eddig kb. 700), és gyorsabb.
- `check`: a 32 MB feletti FAT16 partíciókat is ellenőrzi (EXDOS 3.0).
- `epz80 prog.asm`: a program rögtön a fájllal indul. Az `mc`-ben ENTER egy `.asm` fájlon.
- Új minta: `demo/hello.asm`. A gépen olvasható kézikönyv 96 oldalas.
- A mellékelt EPVI 1.19-es (gépelés, kurzormozgás, lapozás kb. kétszer gyorsabb), az EPZ80 1.6-os (gyorsabb). Az `asm` a sok címkét tartalmazó forrásokat gyorsabban fordítja. Az EPZ80 az SD-csomag `BIN` könyvtárában van, a lemezképeken nincs rajta.
- Az egyszerű assembly programok kész képernyőt és billentyűzetet kapnak, és `RET`-tel érnek véget.

**1.11.1** (2026-12-24): javítások egy alapos tesztelés után, új program nincs benne
- **A FAT védelme.** Négy olyan helyzetet javítottam, amelyben a lemez FAT-ja vagy egy fájl megsérülhetett:
  - 128 KB-on két nagy adat egyszerre csőben (például `sort nagy | tee x | wc`): a két ideiglenes fájl ugyanazt a nevet kapta.
  - Egy éppen írt fájl felülírása, törlése, átnevezése ugyanabból a parancsból. Most „The file is open” a válasz. A `>>` egy már nyitott fájlhoz rendben hozzáír.
  - A parancssorban `exec 3>fájl`-lal nyitva hagyott fájl: a következő sorban már hibás volt, programindításkor, `basic` vagy `exit` után pedig elveszett a tartalma.
  - A futó `BASH.COM` felülírása vagy törlése. Ha minden része a memóriában van, vagy befér (1,6 MB-on igen), működik; ha nem fér be, a shell nem engedi.
- `zip` 128 KB-on: rosszul tömöríthető nagy fájlnál a memóriába írt túl, és az `mc` megállt.
- STOP vagy hiba után a már kiírt sorok a fájlban maradnak.
- EXDOS 3.0 és FAT16 partíciók: kipróbálva az emulátorban, 100 és 300 MB-os partícióval. A `check` továbbra is legfeljebb 32 MB-os partíció FAT-ját ellenőrzi.
- BASIC-program szövegként: az `edit`-tel, `echo`-val vagy új fájlként az EPVI-ben írt program üresen indult a BASIC-ben, mert az csak a CR-es sorvéget ismeri. A shell most indítás előtt átalakítja a sorvégeket.
- `sort`: kb. háromszor gyorsabb nagy fájlon, új `-s`, a `sort fájl -o fájl` is jó, a `-u -k` az első sort tartja meg.
- `head -n -5` és `head -c -5`: az utolsó 5 nélkül.
- `sed`: `2,$c`, és tartomány `N` után; `grep`: több `-e`, `-f fájl`, új `fgrep`.
- `declare -u` és `-l` (nagybetűs, kisbetűs változó); `bash -c 'parancs' név paraméterek`; a `mapfile` utolsó, sorvég nélküli sora; üres elemek `IFS`-sel; `type if`, `unalias` hibakódja, `getopts` után az `OPTARG`.
- A mellékelt EPVI 1.12.1-es.

**1.11** (2026-12-24)
- Új: `mcdiff`, két fájl egymás mellett, az eltérések egyenkénti átvételével, visszavonással (az `mc`-ben CTRL+V, vagy F2 és `d`).
- Új: `check`, a kártya, a lemez és a lemezkép ellenőrzése, kétszer meglévő fájlok, helyfoglalás (az `mc`-ben F2 és `k`).
- Új: `saver`, képernyővédő hat képpel, magától is elindul (`SAVER`).
- `play`: a színes nézetek alján a zongorabillentyűk helyett vízfelszín van, amelyben tükröződik a kép.
- BASIC-program futtatása az EPVI-ből (`:run`, EPVI 1.12); a BASIC-ből `:epvi` visz vissza a szövegbe, `:bash` a shellbe. A `:bash` az `exit` után is visszahozza a shellt.
- A `:basic` ugyanaz, mint a `basic`.
- Részletes PDF-kézikönyv, a `./docs.sh` készíti. A gépen olvasható kézikönyv 93 oldalas.
- A mellékelt EPVI 1.12-es.

**1.10** (2026-12-24)
- Új: `dsk` (lemezkép készítése, írása, floppy mentése és visszaírása); az `mc`-ben F5, F7, F8 a lemezképen belül is.
- `play`: színes nézetek (V), új formátumok (`.ym .vtx .stc .ay .wav .epa`), Linuxon `tools/hang.py` MP3-átalakító.
- Új: `ren` tömeges átnevezés (az `mc`-ben F6 mintával), `todo` teendőlista.
- `mc.ext`: megadható, melyik kiterjesztést mi nyissa meg az `mc`-ben.
- A THE DEEP képe az EP128-as játékból való. A `tools/kep.py -m 8` 8 színű módot is tud.
- A kézikönyv 90 oldalas.

**1.9** (2026-12-24)
- Lemezképek (`.img`, `.dsk`, `.ima`) megnyitása az `mc`-ben, mint a ZIP; az `unzip` is kibontja őket.
- Elmentett BASIC programok listája: `baslist`, és magától a `less`, az `mc` F3, a `cat` és a `grep`.
- Új: `locate` (az `mc`-ben CTRL+W), `bc`, `cal`.
- `games`: F7 a játék képe.
- `play`: `.m3u` lejátszási listák, `-z` véletlen sorrend.
- A kézikönyv 87 oldalas.
- Hibajavítás: ha egy frissen létrehozott fájl írása közben a shell a meghajtókat nézte végig, az üres meghajtó miatt a fájl bejegyzése elveszhetett.
- Hibajavítás: egy játékból visszatérve a szabad memória több darabban volt, ezért a `zip` és néhány más parancs „out of memory” hibával állhatott le.

**1.8** (2026-12-24)
- `games`: cím, év, kiadó, irányítás a `GAMES.DAT` adatbázisból, saját adatok és jegyzet (F4), kedvencek (F6), utoljára indított játékok.
- Új: `pic` képnézegető és hozzá PC-n a `tools/kep.py` képátalakító; `play` zenelejátszó; `sync` mentés; `split`, `join`, `comm`, `fold`.
- `diff -u -U -r -N -q -i -b -w`, színes kiírással.
- Az `mc`-ben az ENTER és az F3 képet mutat és zenét játszik, F2 és `8`: mentés a másik panelre.
- A TAB ismeri az új parancsokat (a `pic` után csak képeket ajánl, a `play` után zenéket). A kézikönyv 83 oldalas.
- A `sort` 512 KB-os gépen gyorsabb. A mellékelt EPVI 1.11-es.
- Az alapos tesztben talált hibák, még kiadás előtt javítva: a `sync -d` olvasási hiba után törölhetett volna a másolatból, a `diff` bizonyos fájloknál rossz eltérést írt ki.

**1.7** (2026-12-23)
- Új: `games` játékindító, kezdőbetű szerint lecsukható listával, `trash` kuka, `zip`, `expr`.
- `df` az összes partíciót kiírja névvel és szabad hellyel; az `mc` CTRL+L ugyanebből a listából választ.
- Ékezetes betűk írása ALT + magánhangzóval a parancssorban, az `mc`-ben és az `edit`-ben.
- Az `mc` és a `cp -v` másolás közben mutatja, hol tart. Az `mc` F8 a kukát is felajánlja, F2 és `5` ZIP-et készít.
- `grep -A -B -C -m`, `sort` több kulccsal, `cat -b -s -E`, `paste -s`, `nl -ba`, `sed` `l` és új címek, `set -o pipefail`, `PIPESTATUS`, `;&` és `;;&`, `${v@U}`.
- Alapos teszt után kijavított hibák, a fontosabbak:
  - Lemezművelet után hosszú számolás közben megállt az óra, és nem működött a STOP.
  - Ha egy parancsfájl üres meghajtóra próbált írni, a másik meghajtón éppen készülő fájl tartalma elveszhetett.
  - `sed -i` másik meghajtón lévő fájlnál, vagy tele lemezen elveszíthette a fájlt.
  - STOP után újra indított `awk`, illetve elfogyott memória után a gép lefagyhatott.
  - A gyökérbe áthelyezett könyvtár hibás bejegyzést kapott (az EXDOS hibája, a shell megkerüli).
  - Ciklusban vagy függvényben megadott függvény másodszorra üres volt.
  - Egy hiba (osztás nullával, rossz `sed` parancs) az egész parancsfájlt leállította.
  - Tele lemeznél a kiírás hiba nélkül elveszett.
  - Hosszú szövegek összefűzésekor túl korán fogyott el a memória; most kétszer akkora változó is elfér.

**1.6.1** (2026-12-23)
- `mc` F4: az EPVI nyílik meg, ha a lemezen van, különben a beépített szerkesztő. Eddig EPVI nélkül hibát írt ki.
- Több meghajtó (partíció): az `f:` tényleg átvált a meghajtóra, eddig hibát írt ki.
- A `/bin` programjai (például az `epvi`) bármelyik meghajtóról elindulnak. A `PATH` kezdőértéke `.;a:/bin`, az indulási meghajtó betűjével.

**1.6** (2026-12-23)
- Új fájlnéző: a `less` és az `mc` F3 előre és hátra lapoz, keres, és hexában is mutat (5. fejezet).
- `unzip`, `tar`, `gunzip`, `zcat`; az `mc`-ben a ZIP könyvtárként nyílik meg.
- Magyar kézikönyv a gépen: `man parancs`, `man`, `man -k szó`. Új fájl a lemezen: `BASH.MAN`.
- Magyar ékezetes betűk a képernyőn, UTF-8 szövegekből.
- Okosabb TAB: a parancshoz illő neveket ajánl, a listából nyilakkal is lehet választani.
- Gyorsabb parancsfájlok, 512 KB-on, emulátorban mérve: `for ((i=0;i<150;i++)); do x=$((x+i)); done` 14 helyett 5,9 másodperc;
  `while [ $i -lt 100 ]; do i=$((i+1)); done` 14,4 helyett 4,9 másodperc (a `[` eddig feleslegesen a könyvtárat is elolvasta).
- A README elején funkciólista. Új minta: `demo/minta.zip`.

**1.5.1** (2026-12-23)
- `mc`: az ALT+ENTER és a CTRL+ENTER is beírja az aktuális fájl nevét a parancssorba, mint az eredetiben (eddig csak a CTRL+P).
- Hibajavítás: a könyvtárnév utáni TAB (`epvi demo/`) nem listázta ki a könyvtár fájljait.
- A lemezkép `bash.rc` fájljában az `epvim` ugyanaz, mint az `epvi`.

**1.5** (2026-12-23)
- BASIC-programok indítása: `prog.bas`, `basic prog.bas`, vagy az `mc`-ben ENTER. Vissza a `:bash` paranccsal.
- `epvi fajl.txt`: az EPVI rögtön a fájllal indul. `EDITOR=epvi` beállítással az `mc` F4 is ezt használja.
- `mc`: fájlkeresés (CTRL+F), gyorsugrás (CTRL+S), két könyvtár összehasonlítása (CTRL+D), saját menü (F2, `mc.mnu`). A meghajtóváltás az F2-ről a CTRL+L-re került, és a menüben is benne van.
- Új minták: `demo/awk.sh` (öt lépésben mutatja be az `awk`-ot) és `demo/chart.awk` (oszlopdiagram, `awk -f` használattal).
- Hibajavítás: az `mc a b` a második könyvtárat az elsőhöz képest kereste.

**1.4** (2026-12-23)
- Minden kiírás közvetlenül a képernyő-memóriába rajzol: a prompt, a `cat`, a `more`, a `help` és a szerkesztő is. Mért idők (emulátor):

  | | 128 KB: eddig | 128 KB: most | 512 KB: eddig | 512 KB: most |
  |---|---|---|---|---|
  | 60 soros fájl `cat`-tal | 12,8 s | 3,1 s | 10,6 s | 1,7 s |
  | `help` | 5,7 s | 1,7 s | 3,9 s | 0,6 s |
  | `ls -l` | 3,9 s | 1,7 s | 1,1 s | 0,3 s |
  | `edit` megnyitása | 5,9 s | 2,7 s | 4,7 s | 2,4 s |
  | `echo a` után az új prompt | 2,1 s | azonnal | azonnal | azonnal |

- Új: `awk` (5. fejezet), asszociatív tömbök, `select`, `trap` (4. fejezet). Példa mindegyikre: `demo/menu.sh`.
- Hibajavítás: a `tail -c` eddig sorokat számolt bájtok helyett.

**1.3.1** (2026-12-22)
- Hibajavítás: az `mc`-ben beírt `exit` mindig a shellbe lép vissza. Eddig a BASIC-be vitt, ha az `mc`-t a promptból indítottad.

**1.3** (2026-12-22)
- Az `mc` sokkal gyorsabb: a képet közvetlenül a képernyő-memóriába rajzolja, nem az EXOS betűnkénti kiírásával.
  Mért idők (512 KB, emulátor): lapozás 1,5 helyett 0,34 s, mozgás a listában 0,24 helyett 0,06 s, ablak nyitása 0,76 helyett 0,14 s,
  TAB 0,8 helyett 0,1-0,2 s, könyvtárba lépés 1,8 helyett 0,6 s, az `mc` indulása (60 fájlos könyvtárral) 5,6 helyett 3 s.
- A súgóból (F1) és, ha van elég memória, a nézőből (F3) visszatérve nem olvassa újra a könyvtárakat.

**1.2** (2026-12-22)
- Hibajavítás: ha az `mc` egy program után tért vissza, az F5 (másolás) kilépett a shellbe, mert elfogyott a memória.
- Hibajavítás: ha az F5 célja ugyanaz a könyvtár volt, a fájl önmagára másolódott és megsérült. Most figyelmeztet, és nem nyúl a fájlhoz.
  Ugyanez a védelem van a `cp` és az `mv` parancsban, a másképp írt útvonalaknál is (`cp a.txt ./a.txt`).
- Másolás közben a STOP csak a másolást szakítja meg, az `mc`-ből nem lép ki.
- A lemezkép elkészítésének és az emulátoros futtatásnak a leírása.
- A forráskód az SDCC 4.6.0-val is lefordul (BUILD 15-től).

**1.1** (BUILD 8, 2026-12-22)
- A shellből indított program kilépéskor visszahoz a shellbe vagy az `mc`-be, a RESET gomb is (2. fejezet). Új beállítás: `BASHRET`.
- Hibajavítás: a 7 betűs fájlnevek két ponttal jelentek meg, ezért például a `THEDEEP.COM` nem indult el az `mc`-ből.
- A `declare --` alakot is elfogadja.
- Az `mc` egy parancs vagy program után a kijelölt fájlra áll vissza.

**1.0** (BUILD 6, 2026-12-22)
- Első kiadás: parancsértelmező, beépített parancsok, `mc`, `edit`.
