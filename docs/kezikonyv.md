# EPBASH

@VER@

Bash-szerű parancsértelmező beépített, Midnight Commander-szerű fájlkezelővel, játékindítóval, kép- és zenelejátszóval, több mint 130 paranccsal.

![Az mc, a Midnight Commander-szerű fájlkezelő](kepek/mc.png)

---

# Mi az EPBASH?

Az EPBASH egy shell, vagyis parancsértelmező az Enterprise 128-ra. Beírsz egy parancsot, a gép végrehajtja, és várja a következőt. A nyelve ugyanaz, mint a Linuxon megszokott `bash` nyelve: változók, csövek, ciklusok, függvények, parancsfájlok. Nem a GNU bash átirata, hanem új program, amelyet az igazi bash-hez hasonlítva teszteltem. Ugyanígy a beépített parancsok (`grep`, `sed`, `awk`, `less`, `diff`, `zip` és a többi) és az `mc` is saját megvalósítások: a nevük és a használatuk a megszokott, de nem az eredeti programok átiratai, és nem minden kapcsolójukat ismerik.

Aki nem szeret parancsokat gépelni, az az `mc` kétpaneles fájlkezelőből és a `games` játékindítóból mindent elérhet nyilakkal és ENTER-rel.

## Mit tud?

- **Fájlkezelés:** másolás, mozgatás, törlés, kuka, keresés, tömeges átnevezés, mentés, parancssorból és a kétpaneles `mc`-ből.
- **SD-kártya:** az összes partíció külön meghajtóként, névvel és szabad hellyel; keresés az egész kártyán; a kártya ellenőrzése.
- **Rajzolás és zeneszerzés:** `paint` a képekhez, `compose` a háromszólamú zenéhez.
- **Törölt fájlok visszahozása:** `undelete`.
- **Játékindító:** a kártya játékai címmel, évvel, kiadóval, képpel, kedvencekkel.
- **Programok:** `.com` és BASIC-programok indítása, kilépés után a shell visszajön.
- **Szövegszerkesztő, mint a linuxos `mcedit`:** menük, blokkok, csere, visszavonás, színes forráskód, makrók.
- **Táblázatkezelő:** `.csv` fájlok cellákkal, képletekkel, rendezéssel (`sheet`).
- **Szöveg:** két fájlnéző (`mcview`, `less`), `grep`, `sed`, `awk`, `sort`, két fájl összehasonlítása egymás mellett, foltok (`diff`, `patch`).
- **Képek, zene, hang:** EP128-as és Spectrum képek, Spectrum és Atari ST zenék színes nézettel, MP3-ból készített hangfelvételek.
- **Tömörítés és lemezképek:** ZIP, TAR, GZ, valamint `.img` és `.dsk` lemezképek olvasása és írása.
- **A gép vizsgálata:** adatlap, élő memóriakép, memóriateszt, sebességmérés, billentyűzetpróba (`sysinfo`, `top`, `memtest`, `bench`, `keytest`), és az EPDIAG, a teljes képernyős diagnosztikai program.
- **Segédek:** számológép, naptár, teendőlista, képernyővédő nagy órával.
- **Programozás:** teljes parancsfájlnyelv tömbökkel, függvényekkel, reguláris kifejezésekkel.
- **Programírás:** Z80 assembler makrókkal (`asm`), az EPVI-vel és az EPZ80 oktató- és debuggerprogrammal együtt.
- **BASIC-fordító:** egy IS-BASIC programból önálló, 4–40-szer gyorsabb `.COM` program (`basc`).
- **BASIC:** az EPBA leckékkel tanítja az IS-BASIC-et, és soronként lépteti a programjaidat.
- **Visszafejtés:** kész programból újrafordítható assembly forrás (`dasm`), és a néző utasításként is mutatja a bájtokat.
- **Gyorsnézet és színes forráskód:** az `mc` másik panelje mutatja, mi van a kurzor alatti fájlban; a `.bas`, `.asm` és `.sh` fájlok színesek.
- **Hexa szerkesztő:** bármilyen fájl bájtjainak átírása (`hexedit`).
- **Kézikönyv a gépen is, magyarul és angolul:** `man parancs`.

## Mi kell hozzá?

| | |
|---|---|
| Gép | Enterprise 128 **EXDOS**-szal: lemezvezérlő vagy SD-kártyás illesztő |
| Memória | 128 KB is elég; 192 KB-tól visszatér a programokból is; 256 KB-tól van `mcedit` és `sheet`; 512 KB-tól a legkényelmesebb |
| Hely | kb. 1,5 MB a teljes csomagnak, a `BASH.COM` maga kb. 830 KB |
| Emulátor | ep128emu, a mellékelt `epbash.img` lemezképpel |

Ami a memóriából 128 KB fölött van, azt a shell magától kihasználja: a program részei bent maradnak, a csövek és a fájllisták is ott férnek el. 1,6 MB-tal is kipróbáltam.

## Jelölések ebben a könyvben

A szürke dobozban lévő sorokat kell beírni, a sor végén ENTER-rel. A `#` utáni rész magyarázat, azt nem kell. A `CTRL+L` azt jelenti: a CTRL-t nyomva tartva az L. A botkormány irányait nyilaknak vagy fel, le, balra, jobbra iránynak írom. A STOP billentyű mindenhol megszakítja a futó parancsot.

**A `#` a gépen £.** Ahol ez a könyv `#`-ot ír, ott az Enterprise 128 képernyőjén £ látszik, és a £ feliratú gombbal (SHIFT+3) kell beírni (5. fejezet, „A £ és a #”).

# Telepítés

Kétféleképpen telepíthetsz:

- **Ajánlott: az EPSUITE telepítőjével.** A gépen futó telepítő mindent a helyére tesz, frissíteni is ezzel a legegyszerűbb, és a beállításaid megmaradnak.
- **Kézzel:** az EPBASH saját csomagját te másolod a kártyára vagy a lemezre. Akkor való, ha csak a shell kell, vagy ha emulátorban próbálod ki.

A shell mindkét esetben ugyanaz, és a többi program nélkül is teljes: van saját szerkesztője (`mcedit`) és fordítója (`asm`).

## Az EPSUITE telepítővel (ajánlott)

Az EPSUITE csomagban a shell mellett az EPVI szerkesztő, az EPZ80 (Z80) és az EPBA (IS-BASIC) oktató- és debuggerprogram meg az EPDIAG diagnosztikai program is benne van. Te választod ki, melyik kerüljön fel.

1. Csomagold ki a PC-n az `EPSUITE_<verzió>.zip` fájlt, és másold a benne lévő `EPSUITE` mappát az SD-kártya valamelyik partíciójának gyökerébe.
2. Tedd vissza a kártyát az Enterprise-ba, és az IS-BASIC-ben indítsd el a telepítőt. Ha a mappa másik partíción van, a betűjét is írd elé, például `"G:\EPSUITE\EPSUITE.COM"`.

```
LOAD "\EPSUITE\EPSUITE.COM"
```

3. A nyilakkal állj az EPBASH sorára, és SPACE-szel jelöld ki. Ugyanígy a többi programot, ha kellenek.
4. Ha azt szeretnéd, hogy a shell a gép bekapcsolásakor magától elinduljon, jelöld ki a lista alatti sort is: „Az EPBASH induljon bekapcsoláskor”. Ez írja meg az `EXDOS.INI` fájlt.
5. A képernyő tetején látszik, melyik partícióra telepít. Ha máshova szeretnéd, nyomj **M**-et, majd a partíció betűjét. A kijelölést a váltás után ellenőrizd.
6. **ENTER** indítja a telepítést. Ha a shell most kerül először a kártyára, egy képernyőn megkérdezi a beállításait: a nyelvet, az `mc` F3 nézőjét és F4 szerkesztőjét meg a képernyővédőt. Az ajánlott értékek már be vannak állítva, ENTER elfogadja őket.
7. A végén **ENTER** újraindítja a gépet.

**Frissítés:** ugyanez az új csomaggal. A telepítő magától kijelöli, amiből frissebb van, és a beállításaidat nem írja felül. Ha a shellben vagy, onnan így indul, a mappa partíciójának betűjével: `g:/epsuite/epsuite`.

A telepítő többi funkcióját (mentés, eltávolítás, takarítás) az EPSUITE kézikönyve írja le.

## Kézi telepítés: a fájlok

| Fájl | Mire való |
|---|---|
| `epbash_sdkartya.zip` | SD-kártyára: a shell, a kézikönyv, az automatikus indítás és a minták |
| `epbash.img` | 1,44 MB-os indító lemezkép emulátorhoz |
| `epbash720.img` | 720 KB-os indító lemezkép valódi hajlékonylemezre, az `mcedit`, az `mcview`, a `patch`, a `sheet`, a `top`, a `basc` és a `compose` nélkül |
| `BASH.COM`, `BASH.MAN`, `BASHEN.MAN`, `GAMES.DAT` | csak a shell és az adatfájljai, frissítéshez |

A fájlok a kiadás mellett tölthetők le. A forrásból a `./release.sh` készíti el őket a `build/` mappába; a git tárolóban nincsenek benne.

## Kézi telepítés SD-kártyára

A letölthető csomag neve `epbash_@VER@_sdkartya.zip`, a magad készítetté `build/epbash_sdkartya.zip`. A kettő tartalma ugyanaz.

1. Dugd a kártyát a PC-be, és nyisd meg az **első** partícióját. Linuxon az `lsblk` mutatja meg, melyik az.
2. Ha már van rajta `EXDOS.INI`, `BASH.RC`, `MC.MNU`, `MC.EXT` vagy `MCEDIT.MNU`, mentsd el, mert a csomag ezeket felülírja.
3. Csomagold ki a ZIP-et a partíció gyökerébe:

```
unzip epbash_@VER@_sdkartya.zip -d /a/kartya/partíciója
```

4. Ha nem az `F:` partícióra telepítesz, írd át a betűt a `BASH.RC` `PATH` sorában, például `PATH=".;q:/bin;q:/epsuite"`.
5. Válaszd le a kártyát (`sync`, majd `umount`), és tedd vissza az Enterprise-ba.
6. Kapcsold be a gépet, és az ENTERPRISE feliratnál nyomj meg egy billentyűt. A shell magától elindul.

A kicsomagolás után ez van a kártyán:

| Fájl vagy könyvtár | Mire való |
|---|---|
| `BASH.COM` | a shell |
| `BASH.MAN`, `BASHEN.MAN` | a gépen olvasható kézikönyv (`man`) magyarul és angolul |
| `GAMES.DAT` | 3900 játék címe, éve, kiadója (`games`) |
| `EXDOS.INI` | az automatikus indítás |
| `BASH.RC` | induláskor lefutó beállítások |
| `MC.MNU`, `MC.EXT` | az `mc` saját menüje, és hogy melyik fájlt mi nyissa meg |
| `MCEDIT.MNU` | az `mcedit` saját menüje |
| `BIN` | ide jönnek a programok, például az EPVI, az EPZ80, az EPBA és az EPDIAG; a csomagban üres |
| `DEMO` | minta parancsfájlok, BASIC- és assembly programok, képek, zenék |
| `PICS` | játékok képei a `games`-hez |

## Kézi telepítés hajlékonylemezre

Az `epbash720.img` egy 720 KB-os lemez képe. Az EPVI és az `mcedit` erre már nem fér rá, a kis beépített szerkesztő (`edit`) viszont igen. Valódi lemezre PC-n írhatod ki, vagy egy már működő EPBASH-ból:

```
dsk write epbash720.img a:
```

Ez a floppy teljes tartalmát felülírja, ezért előtte rákérdez.

## Emulátorban

1. Tedd az `epbash.img` és az `epbash.sh` fájlt egy mappába, például ide: `~/ep128emu/games/epbash/`.
2. Indítsd el: `bash epbash.sh`
3. Várd meg a memóriatesztet, majd az ENTERPRISE feliratnál nyomj szóközt.

```
EP_RAM=1600 bash epbash.sh          # 1,6 MB memóriával (EP_RAM=128: 128 KB)
EP_B=masik.img bash epbash.sh       # második lemez a B: meghajtóba
bash epbash.sh JATEK.COM jatekok/   # fájlok és mappák a lemezre
```

A gép ALT billentyűje az emulátorban a jobb oldali Alt (AltGr).

**Lassú a betöltés?** Az ep128emu a lemez sebességét is valósághűen utánozza. A bal ALT+W kikapcsolja a sebességkorlátot, a bal ALT+E visszaállítja a rendes sebességet.

**Az F9 és az F10 az emulátoré.** Az ep128emuban az F10 a szünet: a gép megáll, mintha lefagyott volna, és még egy F10-re folytatja. Az F9 a megjelenítés módját váltja, az F11 a RESET, az F12 képernyőképet ment. Az Enterprise 128-on csak F1–F8 van, ezért az `mc`, az `mcedit`, az `mcview` és a `sheet` menüje a **SHIFT+F1** (vagy ESC `9`), a kilépés a **SHIFT+F2** (vagy ESC `0`).

## Saját programok az emulátor lemezképére

Az emulátor hajlékonylemeze egyetlen fájl, az `epbash.img`. Amit az Enterprise-on használni szeretnél, azt ebbe kell bemásolni. Kétféleképpen teheted; mindkettőhöz az `mtools` csomag kell (Manjaro: `sudo pacman -S mtools`).

**1. Új lemezkép a forrás mappájában, a programjaiddal együtt.** A példa az EPVI-t és a HAMI játékot teszi rá:

```
SIZE=1440 ./mkdisk.sh ../epvi/build/epvi.com ../hami/build/HAMI.COM ../hami/build/HAMI.DAT
cp ./epbash.sh ~/ep128emu/games/epbash/
cp ./build/epbash.img ~/ep128emu/games/epbash/
bash ~/ep128emu/games/epbash/epbash.sh
```

- Az első sor elkészíti a `build/epbash.img` fájlt. Rajta van a shell, az automatikus indítás, a minták és minden, amit felsoroltál. A `SIZE=1440` el is hagyható, ez az alapméret. Az EPVI, az EPZ80 és az EPBA együtt csak 2,88 MB-on fér el, ez a méret az emulátorhoz való: `SIZE=2880 ./mkdisk.sh EPVI.COM EPZ80.* EPBA.*`
- A következő kettő az emulátor mappájába másolja az indítót és a lemezképet, az utolsó elindítja.
- Másolás nélkül is megy: a forrás mappájában a `./epbash.sh` a `build/epbash.img`-et indítja.

| Amit megadsz | Hova kerül |
|---|---|
| fájl, például `HAMI.COM` | a lemez `BIN` könyvtárába |
| mappa, például `~/ep128emu/games/hami` | a gyökérbe, mindennel, ami benne van: `/hami` |

A `BIN` programjai bármelyik könyvtárból elindulnak. Az a játék viszont, amelyiknek adatfájlja is van, ezt az aktuális könyvtárban keresi, ezért előbb be kell lépni oda:

```
cd /bin
hami
```

Játékot ezért kényelmesebb mappaként feltenni: `./mkdisk.sh ../epvi/build/epvi.com ~/ep128emu/games/hami`. Így a `games` listájában is megjelenik, és onnan ENTER-rel indul.

> A `mkdisk.sh` mindig új lemezképet készít, és a `cp` felülírja a régit. Amit az emulátorban a lemezre mentettél (játékállás, saját fájl), az ilyenkor elvész. Ha kell, előbb tedd el a régi `epbash.img` fájlt.

**2. A meglévő lemezkép bővítése.** Ilyenkor minden megmarad, ami a lemezen van. Előbb lépj ki az emulátorból:

```
bash epbash.sh JATEK.COM JATEK.DAT ~/ep128emu/games/hami     # bemásolja, és el is indítja
mcopy -o -i epbash.img build/BASH.COM build/BASH.MAN build/BASHEN.MAN ::      # csak a shell cseréje újabbra
mdir -i epbash.img ::/BIN                                    # mi van a BIN könyvtárban
mcopy -i epbash.img ::/DEMO/HELLO.SH .                       # fájl kimásolása a PC-re
```

A lemezkép 1,44 MB-os, a shell és a minták mellett kb. 390 KB marad a programjaidnak. Az EPZ80 ennél nagyobb, ahhoz 2,88 MB-os lemezkép kell. Ha valami nem fér rá, a `mkdisk.sh` kiírja a nevét, és megáll.

## Kézi frissítés régebbi változatról

Elég a `BASH.COM`, a `BASH.MAN` és a `BASHEN.MAN` cseréje, 1.7-es vagy régebbi változatnál a `GAMES.DAT` is kell. Ezek a fájlok mindig ugyanabból a kiadásból legyen. A beállításaid, a játéklistád és a teendőid megmaradnak.

**1.31-től:** a saját, megtartott `BASH.RC`-be írd be a `PATH` sort is, különben a shell nem találja a `BIN` programjait. Induláskor kiírja, pontosan mit kell beírni. Az EPSUITE telepítője ezt elvégzi helyetted.

## Automatikus indítás

Az EPSUITE telepítője ezt is elvégzi, ha kijelölöd. Kézzel: az automatikus indításhoz az induló meghajtó gyökerében legyen egy `EXDOS.INI` nevű szövegfájl, benne egyetlen sorral:

```
LOAD BASH.COM
```

A shellből így készítheted el. **Ez felülírja a meglévő fájlt**, ha már van, `>` helyett `>>` jelet írj:

```
echo "LOAD BASH.COM" > /exdos.ini
```

- Ha a `BASH.COM` a `BIN` könyvtárban van: `LOAD \BIN\BASH.COM`.
- Ha a shell másik partíción van, például a `Q:`-n: `LOAD Q:\BASH.COM`. Az `EXDOS.INI` ilyenkor is az induló meghajtón, az SD-kártya első partícióján marad.
- Ha a shell rögtön a saját partícióján álljon, két sor kell: `Q:`, majd `LOAD BASH.COM`. Ilyenkor a sorok végén Windowsos sorvég (CR LF) legyen.
- Kikapcsolás: töröld ezt a sort az `EXDOS.INI`-ből.

## Fordítás forráskódból

```
git clone epbash.bundle epbash
cd epbash
./build.sh                     # build/BASH.COM, build/BASH.MAN, build/BASHEN.MAN
./mkdisk.sh                    # build/epbash.img
./docs.sh                      # ez a kézikönyv: build/docs/EPBASH_kezikonyv.pdf
```

Manjaro: `sudo pacman -S --needed sdcc gcc python git mtools`. Debian, Ubuntu: `sudo apt install sdcc gcc python3 git mtools`. Az SDCC 4.6-os legyen.

A program szinte az utolsó bájtig kitölti a helyét a memóriában. Egyes Linuxok SDCC csomagja kicsit hosszabb kódot készít, ilyen a Manjaróé is, és a program nem fér be (`TOO BIG`). Ekkor a `build.sh` magától letölti a hivatalos SDCC 4.6.0-t a forrás `.sdcc` mappájába (21 MB, ezt végzi a `./sdcc.sh`), és azzal fordít újra. Ezután mindig azt használja, a rendszeredre nem kerül semmi.

## Kiadás készítése: release.sh

A `release.sh` egy lépésben elkészít mindent, ami egy kiadáshoz kell. A fordításhoz szükséges programokon kívül a `zip` és az `mtools` is kell hozzá, a kézikönyvhöz pedig Chromium vagy Chrome (Manjaro: `sudo pacman -S zip mtools chromium poppler`).

```
git commit -a -m "..."          # előbb a forrás: a program ennek az azonosítóját írja ki
./release.sh
```

Minden a `build/` mappába kerül, a git tárolóba nem kell utána semmit felvenni:

| Kész fájl | Mi készíti |
|---|---|
| `build/BASH.COM`, `build/BASH.MAN`, `build/BASHEN.MAN` | `build.sh` |
| `build/epbash.img`, `build/epbash720.img` | `mkdisk.sh` |
| `build/docs/EPBASH_kezikonyv.pdf` | `docs.sh`; Chromium nélkül kimarad |
| `build/epbash_sdkartya.zip` | `release.sh`, az alábbiakból |

| Mi kerül a zipbe | Honnan | Hova |
|---|---|---|
| az `epbash.img` teljes tartalma: shell, `BASH.MAN`, beállítások, minták | `build/epbash.img` | gyökér, `DEMO` |
| `OLVASS.TXT`, `GAMES.DAT` | `adat/` | gyökér |
| képek és zenék | `demo/`, `hang/` | `DEMO` |
| a játékok képei | `pics/` | `PICS` |

Az EPVI, az EPZ80, az EPBA és az EPDIAG nincs a csomagban. Az öt programot együtt az EPSUITE csomagolja, az EPBASH-t ebből a zipből veszi át.

# Gyors kezdés

Ez a fejezet végigvezet a legfontosabb dolgokon, lépésről lépésre. Olyan géphez vagy emulátorhoz készült, amelyen a shell már fent van; ha még nincs, az előző fejezet mutatja meg a telepítést. A képeken az SD-kártya az `f:` meghajtó, lemezről indítva `a:` áll a helyén.

## Elindítod, és körülnézel

1. Kapcsold be a gépet. Ha a shell nem indul el magától, írd be IS-BASIC-ben: `:load bash.com`.
2. Megjelenik a prompt, például `f:/$`. Ez mutatja, melyik könyvtárban vagy, utána írhatod a parancsot, a végén ENTER.
3. Írd be sorban:

```
ls                  # mi van itt
cd demo             # belépés a demo könyvtárba
ls *.sh             # csak a .sh végű fájlok
sh hello.sh         # egy parancsfájl futtatása
```

![A négy parancs eredménye](kepek/qs_shell.png) ![cat h, majd kétszer TAB](kepek/qs_tab.png)

4. Neveket nem kell végig beírni: gépeld be, hogy `cat h`, és nyomj TAB-ot. A gép addig egészíti ki, amíg egyértelmű. Még egy TAB felsorolja a lehetőségeket.
5. A fel nyíl visszahozza a korábbi parancsokat, a `clear` törli a képernyőt.

## Fájlokat másolsz az mc-ben

1. Írd be: `mc f:/demo f:/`. Két panel jelenik meg, balra a `demo`, jobbra a kártya gyökere. A két könyvtár nélkül, csak `mc`-vel is indul. TAB vált a panelek között, a nyilak mozognak, ENTER belép a könyvtárba.
2. TAB, hogy a jobb oldalon legyél, majd **F7**, írd be: `sajat`, ENTER. Kész az új könyvtár.
3. Állj a `sajat` sorra, és ENTER-rel lépj be. Gyorsabb, ha CTRL+S után elkezded gépelni a nevet; ESC fejezi be a keresést.
4. TAB vissza a bal oldalra. Állj a `hello.asm` fájlra, és nyomd meg kétszer az **INS** billentyűt: két fájl lesz sárga, vagyis kijelölt.
5. **F5**, majd ENTER: a két fájl átmásolódik a másik panel könyvtárába.

![F7: új könyvtár](kepek/qs_mkdir.png) ![F5: a kijelöltek másolása](kepek/qs_copy.png)

| Gomb | Mit csinál |
|---|---|
| F3, F4 | megnézi, szerkeszti a kurzor alatti fájlt |
| F5, F6, F8 | másol, áthelyez vagy átnevez, töröl |
| SHIFT+F1 | legördülő menü, ezekben minden megtalálható |
| SHIFT+F2 | kilép az `mc`-ből |

![F3: a fájl tartalma, SHIFT+F2 a vége](kepek/qs_view.png) ![SHIFT+F1: menü](kepek/qs_menu.png)

ENTER a fájl fajtája szerint indít: a programot és a parancsfájlt futtatja, a képet megmutatja, a zenét lejátssza, a ZIP-be belép. Próbáld ki a `demo` könyvtárban a `hajo.pic` és a `sail.pt3` fájlon.

## Megírod az első parancsfájlodat

1. Lépj ki az `mc`-ből (SHIFT+F2), és írd be: `mcedit elso.sh`. 256 KB-nál kevesebb memóriával az `edit elso.sh` a megfelelője.
2. Gépeld be:

```
for i in 1 2 3
do
  echo "Szia $i"
done
```

3. **F2**, majd ENTER menti, **SHIFT+F2** kilép.
4. Futtasd: `sh elso.sh`.

![mcedit: mentés](kepek/qs_edit.png) ![Futtatás](kepek/qs_run.png)

## BASIC-programból gyors programot készítesz

1. Írd be: `cd /demo`, majd `basic primek.bas`. Elindul a BASIC, és a program megkeresi a prímszámokat 10 000-ig; ez majdnem 3 perc. A `:bash` hoz vissza a shellbe.
2. Most fordítsd le, és futtasd: `basc -r primek.bas`. Ugyanaz a program kb. 7 másodperc alatt végez. A végén egy billentyű visszavisz a shellbe.
3. A kész `primek.com` ott marad a könyvtárban. Bármikor elindíthatod, a shell és a BASIC nélkül is fut.

![basc -r primek.bas](kepek/basc_prim.png)

A fordításhoz 256 KB memória kell. A részletek a 12. fejezetben vannak.

## Játékot indítasz

1. Írd be: `games`. Első alkalommal végignézi a kártyát, ez eltarthat egy ideig.
2. A játékok kezdőbetű szerint vannak csoportosítva. ENTER kinyit egy csoportot, a játékon pedig elindítja. A nevet be is gépelheted, a lista szűkül.
3. ESC visszavisz a shellbe. A játékból a saját kilépésével vagy egy RESET-tel jössz vissza, ha legalább 192 KB memória van.

![games](kepek/qs_games.png) ![man cp](kepek/qs_man.png)

## Segítséget kérsz, és kilépsz

- `help` felsorolja a shell parancsait, alattuk külön a `BIN` könyvtár programjait, `man cp` magyarul leírja az egyiket, példákkal. A `q` lép ki belőle. Az angol leírásokhoz írd be: `LANG=EN`.
- `exit` visszavisz az IS-BASIC-be, onnan 192 KB-tól a `:bash` hoz vissza.

## Hogyan tovább?

| Ha ezt szeretnéd | Itt olvass róla |
|---|---|
| fájlok, partíciók, keresés, kuka | 6. fejezet |
| az `mc` összes billentyűje | 7. fejezet |
| szövegek nézése, szerkesztése, keresése | 8. fejezet |
| Z80 programot írni és futtatni | 11. és 13. fejezet |
| BASIC-programot fordítani, futtatni | 12. és 14. fejezet |

# Indítás és kilépés

## Indítás

- **Magától:** ha az automatikus indítás be van állítva.
- **BASIC-ből:** `load "bash.com"`, vagy EXDOS-parancsként `:load bash.com`.
- **BASIC-ből, ha a shell már futott:** `:bash`.
- **Másik partícióról:** `load "q:\bash.com"`. Az aktuális könyvtár közben nem változik.

IS-DOS-ból ne indítsd, mert a `BASH.COM` EXOS-program. Az első sorban látod a változatot, a build számát és a git azonosítót; hibajelentéshez ezt érdemes megadni.

![ls, df és cal az SD-kártyán](kepek/indulas.png) ![Parancsfájlok és csövek](kepek/shell.png)

## Hol vannak a shell fájljai?

A shell bármelyik partíción lehet, és bárhonnan elindíthatod. Induláskor megkeresi a saját `BASH.COM` fájlját: az aktuális könyvtárban, ennek a meghajtónak a gyökerében és `BIN` könyvtárában, aztán a többi partíció gyökerében és `BIN` könyvtárában. Csak a saját változatát fogadja el, egy máshol felejtett régi nem zavarja.

- **Minden fájlja a `BASH.COM` mellett van:** a `BASH.RC`, az előzmények, a kézikönyv, a játékok adatai, az `mc` és az `mcedit` beállításai, a teendők. Akkor is ezeket használja, ha közben másik meghajtón állsz.
- **A programok** (`epvi`, `epz80`, `epba`, `epdiag`) helyét a `bash.rc` `PATH` sora adja meg, lásd a következő részt.
- **Csak az `EXDOS.INI` van máshol:** mindig az első partíció gyökerében, mert az EXDOS ott keresi.
- **A `~` és a `cd`** könyvtárnév nélkül a shell könyvtárát jelenti.

**Hová kerül, amit te készítesz?** Oda, ahová a neve mondja. Az útvonal nélküli név az aktuális könyvtárat jelenti, ahogy a Linuxon, a teljes útvonal bármelyik partíción lehet. Ha a szerkesztőkben (`mcedit`, `edit`, `paint`, `compose`, `sheet`) vagy az `asm`, a `basc` és a `dasm` `-o` kapcsolójánál olyan könyvtárat adsz meg, ami még nincs, megkérdezi, hogy létrehozza-e:

```
mcedit q:/leveleim/2027/a.txt
The directory q:/leveleim/2027 does not exist.
Create it (y/n)? y
```

## Hol keresi a programokat: a PATH

A shell a programokat a `PATH` változóban felsorolt könyvtárakban keresi. A `BIN` könyvtár nincs beleépítve a shellbe: a `bash.rc` `PATH` sora mondja meg, hol vannak az EPVI, az EPZ80, az EPBA, az EPDIAG és a saját programjaid. Ha minden a Q: partíción van:

```
PATH=".;q:/bin;q:/epsuite"
```

- A könyvtárakat pontosvessző választja el, a keresés balról jobbra halad. A `.` az aktuális könyvtár.
- Az idézőjel kell, mert nélküle a pontosvessző lezárná a parancsot. A `q:/bin` és a `q:\bin` egyformán jó.
- Írd ki a partíció betűjét is, így a programok bármelyik partícióról és könyvtárból a nevükkel indulnak.
- Az EPSUITE telepítője (1.14-től) ezt a sort magától beírja, és a helyes betűre állítja. Kézi telepítésnél a csomag `bash.rc` fájljában `f:` áll: ha máshová telepítesz, írd át.
- Saját könyvtárat a sor végére írhatsz, például `;g:/jatekok`.
- Ha a kártyán egy felsorolt könyvtár nincs meg, a shell induláskor és egy programból visszatérve kihagyja a `PATH`-ból. A `bash.rc`-t ilyenkor nem módosítja. Ezért ha törlöd az `epsuite` mappát, a `PATH`-ból is kikerül, ha pedig újra felmásolod, a következő induláskor megint benne lesz.
- `echo $PATH` kiírja, most mi van benne. `PATH="$PATH;g:/jatekok"` a következő kikapcsolásig bővíti.

Ha a `bash.rc`-ben nincs `PATH` sor, a shell induláskor szól, és kiírja a beírandó sort.

## Melyik verzió van telepítve?

Mind a hat program megmondja a verzióját a `-v` vagy a `--version` kapcsolóval. Csak a szám jelenik meg, és rögtön a prompt következik:

```
$ epvi -v
1.23
$ epz80 --version
1.14
```

| Parancs | Mit ír ki? |
|---|---|
| `bash -v` vagy `epbash -v` | az EPBASH verziója |
| `epvi -v`, `epz80 -v`, `epba -v`, `epdiag -v` | a program verziója |
| `epsuite -v` | az EPSUITE verziója |
| `epsuite --all-versions` | az összes telepített program: melyikből milyen verzió melyik partíción van |

- A `-v` a programot nem indítja el: a shell a program fájljából olvassa ki a számot (azéból, amelyet a neve alapján elindítana). Parancsfájlban is használható: `V=$(epvi -v)`.
- A két `epsuite` parancs addig működik, amíg az `epsuite` mappa a kártyán és a `PATH`-ban van. Az `epsuite` magában a telepítőt indítja.

Az `epsuite --all-versions` minden partíción megnézi a gyökeret és a `BIN` könyvtárat, és minden megtalált példányhoz egy sort ír. Az EPSUITE felülete ilyenkor nem indul el. Sok partíciós kártyán ez néhány másodperc:

```
$ epsuite --all-versions
EPBASH   1.33.3   q:/bash.com
EPVI     1.24     q:/bin/epvi.com
EPZ80    1.14     q:/bin/epz80.com
EPBA     not installed
EPDIAG   1.2.5    q:/bin/epdiag.com
EPSUITE  1.16     q:/epsuite/epsuite.com
```

A `not installed` azt jelenti, hogy a program nincs a kártyán. A lista fájlba is menthető: `epsuite --all-versions > verziok.txt`.

## Kilépés és visszatérés

Részletesen a 14. fejezetben.

| Hol vagy | Mit írj be | Hova jutsz |
|---|---|---|
| shell | `exit` | IS-BASIC; 192 KB-tól a `:bash` innen is visszahoz |
| shell | `basic` vagy `:basic` | IS-BASIC, visszatéréssel |
| IS-BASIC | `:bash` | vissza a shellbe vagy az `mc`-be |
| `mc` | `exit` beírva, vagy SHIFT+F2 | shell |
| bármelyik program | a program saját kilépése, vagy egy RESET | vissza a shellbe |


# A parancssor

## Billentyűk

| Billentyű | Hatás |
|---|---|
| balra, jobbra | mozgás a sorban; CTRL-lal szavanként, SHIFT-tel a sor elejére, végére |
| fel, le | a korábbi parancsok |
| CTRL+R | keresés a korábbi parancsokban; még egyszer: a következő találat |
| TAB | kiegészítés |
| TAB kétszer | választás a listából: nyilak, ENTER beírja, ESC visszalép |
| ERASE, DEL | törlés balra, jobbra |
| CTRL+A, CTRL+E | a sor eleje, vége |
| CTRL+U, CTRL+K, CTRL+W | törlés a sor elejéig, a végéig, egy szó balra |
| CTRL+Y | az utoljára törölt rész vissza |
| CTRL+T | két betű cseréje |
| CTRL+L | képernyőtörlés |
| SHIFT+3 | a £, amely Linuxon `#` |
| ESC | a beírt sor törlése |
| CTRL+D | üres sorban kilépés |
| STOP, CTRL+C | a futó parancs megszakítása |
| ALT + magánhangzó | ékezetes betű |

## Kiegészítés TAB-bal

![TAB: lehetőségek listája](kepek/tab.png)

A TAB figyeli a parancsot, és csak azt ajánlja, ami illik hozzá:

| Parancs | Mit ajánl |
|---|---|
| a sor első szava | parancsok, függvények, programok |
| `cd`, `mkdir`, `rmdir`, `sync`, `games` | könyvtárak |
| `cat`, `less`, `edit`, `epvi`, `grep`, `mcdiff` és társaik | szöveges fájlok |
| `pic`, `play`, `unzip`, `tar`, `basic`, `dsk`, `check` | a saját fájltípusaik |
| `man`, `help`, `type`, `which` | parancsok nevei |
| `$` kezdetű szó | változók |

Ha semmi nem illik, minden fájlt felsorol. Az aliasokkal is működik.

## Ékezetes betűk

ALT + magánhangzó. Ugyanazt többször nyomva a következő változat jön, a kisbetűk után a nagybetűk:

| | |
|---|---|
| ALT+a | á, Á |
| ALT+e; ALT+i | é, É; í, Í |
| ALT+o | ó, ö, ő, Ó, Ö, Ő |
| ALT+u | ú, ü, ű, Ú, Ü, Ű |

A parancssorban, az `mc` parancssorában és az `edit` szerkesztőben működik. A fájlba UTF-8 kódolással kerül, ahogy a Linux is menti. Az EPVI az 1.21-es verziótól ugyanígy kezeli. A fájlnevekben nincs ékezet.

Német billentyűzeten a jelek helye: 21. fejezet.

## A £ és a #

A £ és a `#` a fájlban ugyanaz a jel, a kódja 23h. Az Enterprise 128 £-nak rajzolja, a Linux `#`-nak.

| Hol | Mit látsz | Mit írsz be |
|---|---|---|
| Enterprise 128 | £ | SHIFT+3, a £ feliratú gomb |
| Linux, PC | `#` | `#` |
| német Enterprise 128 | `#` | a saját `#` gombja |

A gépen tehát a `bash.rc` és a parancsfájlok megjegyzése is £-tal kezdődik. Ha a fájlt átviszed Linuxra, ott ugyanez `#`. Átalakítani nem kell semmit.

![BASIC-program az mcedit-ben](kepek/font.png) ![Ugyanaz az IS-BASIC-ben](kepek/font_basic.png)

- Minden program így mutatja: a shell, az `mc`, a szerkesztők, a nézők, az EPVI, az EPZ80, az EPBA, az EPDIAG és az IS-BASIC.
- A Linuxon írt valódi £ két bájt (UTF-8). A gépen ez is £-nak látszik, de sem megjegyzést nem kezd, sem az IS-BASIC nem érti. A gépen beírt £ mindig a 23h.

## Előzmények

A beírt parancsok a `bash.his` fájlban a kikapcsolás után is megmaradnak. A `history` kilistázza őket. Az `epvi`, az `epz80` és az `epba` előtt a shell a gyorsabb indulás kedvéért nem ír a lemezre: a legújabb sorok a memóriában várják meg a visszatérést, és a visszatérés utáni következő mentéskor kerülnek a fájlba. A fájl legfeljebb kb. 16 KB, a legrégebbi sorok kiesnek belőle. Ha nem kell mentés: `HISTFILE=` a `bash.rc`-ben.

## Segítség

```
help                # a shell parancsai és a BIN programjai
man grep            # részletes leírás példákkal
man                 # minden téma
man -k rendez       # keresés a leírásokban
```

![A help: felül a shell parancsai, alatta a PATH könyvtárainak programjai](kepek/help.png) ![A kézikönyv a gépen](kepek/man.png)

A `help` a shell parancsai alatt külön blokkban sorolja fel a telepített programokat, vagyis azokat a `.com` és `.sh` fájlokat, amelyek a `PATH` könyvtáraiban vannak (az aktuális könyvtár nélkül). Az EPVI, az EPZ80, az EPBA, az EPDIAG és az EPSUITE mellett az is ott áll, mire való. Ha nincs ott program, a blokk kimarad.

Rossz kapcsolónál a parancs kiírja a rövid használatát.

# Meghajtók, könyvtárak, fájlok

## Meghajtók és partíciók

Az SD-kártya minden partíciója külön meghajtó. A `df` kiírja mindegyik nevét, méretét és szabad helyét.

```
df                  # az összes meghajtó
df g:               # csak a G:
g:                  # átváltás a G: meghajtóra
cd f:/              # ugyanígy, könyvtárral
```

A nevek 8+3 karakteresek, a kis- és nagybetű mindegy, a könyvtárak közé `/` és `\` is írható.

## Lista, másolás, mozgatás

| Parancs | Mit csinál |
|---|---|
| `ls`, `ls -l`, `ls -t` | lista; méretekkel és dátummal; a legújabb elöl |
| `cd dir`, `cd ..`, `cd -`, `pwd` | belépés, vissza, az előző könyvtár, hol vagyok |
| `mkdir uj`, `rmdir uj` | könyvtár készítése, üres könyvtár törlése |
| `cp a.txt b:/` | másolás; `cp -r` könyvtárral együtt, `-v` mutatja, hol tart |
| `mv a.txt b.txt` | átnevezés vagy áthelyezés |
| `rm a.txt`, `rm -r dir` | végleges törlés |
| `touch`, `chmod +w` | új üres fájl, az írásvédelem levétele |
| `file nev`, `du dir` | milyen fájl ez, mennyi helyet foglal |

Az `ls` színei: könyvtár kék, program zöld, tömörített fájl sárga. A csillag bármennyi betűt, a kérdőjel egyet helyettesít: `cp *.txt b:/mentes`.

## Kuka

```
trash regi.txt kepek     # a kukába, könyvtár is lehet
trash -l                 # mi van benne, sorszámmal
trash -r 2               # a 2. visszakerül a helyére
trash -e                 # végleges ürítés, kérdez
```

Minden meghajtónak saját kukája van. Ha az `rm` is a kukába tegyen: `alias rm=trash` a `bash.rc`-be.

## Végleg törölt fájl visszahozása

| Parancs | Hatás |
|---|---|
| `undelete` | mi hozható még vissza ebben a könyvtárban (`-a`: azt is mutatja, ami már nem) |
| `undelete -i` | kérdez, és kihozza a kiválasztottat (az `mc`-ben SHIFT+F1, Command, Undelete files) |
| `undelete -o e: level.txt` | másik meghajtóra hozza ki; ez a biztosabb |

Törléskor az EXDOS csak a név első betűjét írja át, a tartalom addig marad meg, amíg más nem kerül a helyére. A lista megmondja: `good` jó eséllyel ép, `doubtful` darabokban lehetett (nézd meg), `overwritten` elveszett.
Az `undelete` a törölt helyet csak olvassa, és közönséges új fájlt ír. Amíg nem végeztél vele, ne írj arra a partícióra. Lemezképen is működik.

## Keresés

```
locate dizzy             # az egész kártyán, listából, szinte azonnal
locate "*.pt3"           # minta szerint
locate -u                # a lista frissítése
find . -name "*.bas"     # innen lefelé, a lemezen
find . -size +50k -exec ls -l {} \;
```

Az első `locate` végigolvassa az összes partíciót, és a neveket a `locate.db` fájlba írja. Új fájlok felmásolása után frissítsd.

![locate](kepek/locate.png)

## Tömeges átnevezés

```
ren "nyar##.*" *.pic     # nyar01.pic, nyar02.pic, ...
ren -s 10 "kep##.*" *.scr   # a sorszám 10-től indul
ren "*.bak" *.txt        # más kiterjesztés
ren "s/kep/foto/" kep*   # csere a névben
ren -n "mai_*" *.txt     # csak megmutatja, mit tenne
```

A `*` a régi név, a `#` a sorszám egy jegye, a `?` a régi név ugyanott álló betűje. Előbb mindent ellenőriz, és ha valamelyik új név foglalt vagy nem fér el, semmit nem nevez át. A mintát tedd idézőjelbe.

![Tömeges átnevezés](kepek/ren.png)

## Biztonsági mentés

```
sync -n f:/ i:/mentes    # csak megmutatja, mit másolna
sync f:/ i:/mentes       # az új és a megváltozott fájlok
sync -d f:/ i:/mentes    # a másolatból törli, ami az eredetiben már nincs
sync -t f:/ i:/mentes    # ugyanez, de a kukába teszi
```

A méretet és a dátumot nézi, `-c`-vel a tartalmat is. A második mentés már csak a változásokat másolja.

## A kártya ellenőrzése

```
check                    # az aktuális meghajtó
check -a -f              # a kártya összes partíciójának FAT-ja
check -d g:/zene         # kétszer meglévő fájlok
check -s                 # mi foglalja a helyet
check -r                 # minden fájlt végigolvas
check regi.dsk           # lemezkép
```

![check: a kártya állapota](kepek/check.png)

- **FAT-hibák:** elveszett területek, több fájlhoz is tartozó részek, megszakadt vagy rossz hosszúságú fájlok, eltérés a két FAT között.
- **Kétszer meglévő fájlok:** az azonos méretűek tartalmát is összehasonlítja, és kiírja, mennyi hely szabadulna fel.
- **Helyfoglalás:** a legnagyobb könyvtárak és fájlok, és melyik fajtából mennyi van.

> A `check` csak olvas, semmit nem ír és nem javít. Ha hibát talál, előbb mentsd le a fájljaidat, aztán javíts a PC-n (Linuxon `fsck.fat`).

Az EXDOS 3.0-val 32 MB-nál nagyobb (FAT16) partíciók is lehetnek. Ezeken a `check` minden fájlt végigkövet: megtalálja a sérült, a hiányos és a közös területre írt fájlokat, és kiírja, mennyi hely nem tartozik fájlhoz. A FAT két példányát itt nem hasonlítja össze, mert az EXDOS nem engedi közvetlenül olvasni. 60 MB-nyi fájlhoz kb. 2 perc kell.

## Lemezhibák

| Üzenet | Mit jelent |
|---|---|
| `Disk full` | tele van a meghajtó |
| `Not ready` | nincs lemez vagy kártya a meghajtóban |
| `Read only file` | írásvédett fájl, `chmod +w nev` leveszi |
| `No such file or directory` | nincs ilyen nevű fájl; nézd meg `ls`-sel |

# Fájlkezelő: az mc

Az `mc` saját fejlesztésű, kétpaneles fájlkezelő, a linuxos Midnight Commander mintájára. Az egyik panel az aktív, a műveletek innen a másikba dolgoznak. Alul parancssor van: ha gépelni kezdesz, oda írsz.

![A két panel](kepek/mc.png) ![Másolás közben](kepek/mc_copy.png)

## Billentyűk

A kezelése a linuxos `mc`-ét követi. Az ALT szerepét az **ESC** veszi át: előbb az ESC, aztán a betű. A táblázatban az `ESC h` ezt jelenti. A CTRL+X után is külön jön a következő billentyű.

| Billentyű | Hatás |
|---|---|
| **ENTER** | **programot (.COM, .BAS) elindít**, `.sh` parancsfájlt lefuttat, könyvtárba, **ZIP-be és lemezképbe belép**, képet megmutat, zenét és hangfájlt lejátszik, `.csv` fájlt a táblázatkezelőben nyit meg, más fájlt megnéz |
| fel, le (CTRL+P, CTRL+N); balra, jobbra (ESC `v`, CTRL+V) | mozgás; lapozás |
| CTRL + fel, le (ESC `<`, ESC `>`); ESC `g` `r` `j` | első, utolsó fájl; a képernyő teteje, közepe, alja |
| TAB | váltás a két panel között |
| INS, CTRL+T, szóköz, SHIFT + fel, le | kijelölés; `+` mintával jelöl, `-` vagy `\` megszüntet, `*` megfordít |
| F1, F2 | súgó; **a saját menüd** és a külön funkciók |
| F3, F4 | megnézés (`mcview`, másik is választható, 8. fejezet); szerkesztés (képnél `paint`, `.pt3` zenénél `compose`); SHIFT+F4 új fájl |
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
| **CTRL+X CTRL+D** | két fájl egymás mellett, az eltérések átvételével (`mcdiff`, 8. fejezet) |
| **CTRL+X `q`** (CTRL+Q); CTRL+X `i` | gyorsnézet; adatok a fájlról és a meghajtóról a másik panelen |
| CTRL+X `c`; ESC szóköz | attribútumok; a könyvtárak mérete |
| betűk, ENTER | parancssor: a beírt parancs lefut |
| ESC ENTER, **ALT+ENTER**, CTRL+ENTER | a fájl neve a parancssorba; CTRL+X `t` az összes kijelölté, ESC `a` az útvonal |
| ESC `p`, ESC `n`, ESC `h` | az előző, a következő parancs; a korábbi parancsok listája |
| CTRL+A, CTRL+E, CTRL+K, CTRL+W, ESC ESC | a parancssorban: eleje, vége, törlés a végéig, egy szó törlése, az egész törlése |

**Parancssor a panelek alatt: CTRL+O.** A panelek eltűnnek, és ott a megszokott parancssor, az aktív panel könyvtárában: előzményekkel, TAB-kiegészítéssel, akárhány parancsra. Az újabb CTRL+O visszahozza a paneleket. A korábbi parancsok kimenete a következő CTRL+O után is ott van (128 KB memóriával üres képernyővel kezd). Ha közben `cd`-vel másik könyvtárba léptél, a panel is oda lép. Az innen indított program, például az EPZ80, ide hoz vissza.

![CTRL+O: parancssor az mc alatt](kepek/mc_ctrlo.png)

![Legördülő menü](kepek/mc_pull.png)


### Ablakok

A TAB vagy a nyilak lépnek a gombok között, az ENTER megnyomja, ESC elhagyja az ablakot; a gomb nagybetűje is jó. Ha a célnál már van ilyen nevű fájl, látod mindkettő méretét és dátumát, és választhatsz:
`Yes`, `No`, `All` (mindet), `Update` (csak amelyik újabb), `nOne` (egyiket sem), `aBort` (megáll). Nem üres könyvtár törlésénél külön is rákérdez.


### Beállítások: SHIFT+F1, Options

Menüsor, rejtett fájlok, várjon-e egy gombra a parancsok után, az F3 nézője (`F3 opens mcview, not less`), a fájlok színe, és a témák (kilenc van). Az `mc.ini` fájlba kerül a `BASH.COM` mellé, a gyorslista az `mc.hot` fájlba.
A szűrő (SHIFT+F1, Left vagy Right, Filter) csak a mintának megfelelő fájlokat mutatja; a panel fejlécében látszik.

## Találatok a panelben

Néha több könyvtárban szétszórt fájlokkal kell ugyanazt csinálnod. Ilyenkor a panel nem egy könyvtárat mutat, hanem egy listát, és a fájlokat onnan együtt nézheted, másolhatod, mozgathatod vagy törölheted.

- **Keresésből:** ESC `?`, írd be a nevet vagy a keresett szöveget, és a találatok listájában nyomj `p`-t.
- **Parancsból:** **CTRL+X**, majd `!`, és egy parancs, amely fájlneveket ír ki, például `grep -l jatek *.txt` vagy `find . -name "*.bak"`.

![A keresés találatai a bal panelben](kepek/mc_panelize.png)

A fejlécben `List:` áll. A CTRL+R újra megnézi, megvannak-e még a fájlok; a `..` soron az ENTER visszavisz a könyvtárba. A listából törölt vagy elmozgatott fájl a listából is eltűnik.

## Meghajtóváltás

![CTRL+L: a partíciók névvel és szabad hellyel](kepek/drives.png)

A **CTRL+L** listájában elég leütni a meghajtó betűjelét, például `f`: a panel azonnal átvált rá, ENTER nem kell. A fel és le nyíl meg az ENTER is választ, az ESC bezárja a listát. A szabad helyet közben számolja ki, nem kell megvárni.

## Az F2 menü

![Az F2 menü](kepek/mc_menu.png)

| Betű | Mit csinál |
|---|---|
| 5 | ZIP készítése a kijelöltekből, a másik panelre |
| 6 | játékindító |
| 7 | a kuka tartalma |
| 8 | mentés a másik panelre (`sync`) |
| 9, 0 | keresés az egész kártyán; a lista frissítése |
| i, o | floppyból képfájl; képfájl a floppyra |
| d | két fájl egymás mellett |
| q | gyorsnézet a másik panelen |
| a | a kurzor alatti program assembly forrása (`dasm`), megnyitva az EPVI-ben |
| k | a meghajtó ellenőrzése |

Fölötte a saját parancsaid állnak, ezeket az `mc.mnu` fájl tartalmazza (19. fejezet).

## Gyorsnézet

**CTRL+Q** (vagy F2, `q`) után a másik panel azt mutatja, amin a kurzor áll, és mozgás közben követi. Nem kell megnyitnod a fájlt ahhoz, hogy lásd, mi van benne.

![CTRL+Q: jobbra a kurzor alatti forrás](kepek/mc_qv.png) ![Játék címe, éve, kiadója](kepek/mc_qv2.png)

| A kurzor alatt | A másik panelen |
|---|---|
| szöveg, forráskód, BASIC-program | az első sorok, a forrás színesen |
| könyvtár, ZIP, lemezkép | a benne lévő nevek, a számuk és az összes méret |
| játék, program | cím, év, kiadó, műfaj a `GAMES.DAT`-ból, a program mérete és az első bájtok |
| zene, hangfelvétel | cím, szerző; WAV-nál a hossz is |
| kép | méret és színek |
| más fájl | az első bájtok hexában |

Gyors mozgásnál nem kell megvárnod, amíg kirajzolja: a következő billentyű félbeszakítja. A TAB a másik könyvtárra vált, az F5 most is oda másol. ZIP-en belül a fájlt az F3 mutatja meg.

## Adatok a fájlról és a meghajtóról

**CTRL+X**, majd `i`: a másik panel a fájl méretét, dátumát, attribútumait, a meghajtó méretét és szabad helyét mutatja. Még egyszer: kikapcsol.

![CTRL+X i](kepek/mc_info.png)

## Könyvtárfa

A **CTRL+K** az aktív panelen fa alakban mutatja a meghajtó könyvtárait. A jobbra nyíl kinyit, a balra nyíl becsuk, a TAB odaviszi a panelt, az F3–F8 itt is működik.

![CTRL+K](kepek/mc_tree.png)

## Színek

A fájlok színe a típusukat mutatja: külön színe van a programoknak, a szövegeknek, a forrásoknak, a tömörített fájloknak, a zenéknek, a képeknek, a táblázatoknak és az ideiglenes fájloknak.

![Fájltípusok színesen](kepek/mc_colours.png)

A színeket az `mc.col` fájl írja le a `BASH.COM` mellett. SHIFT+F1, Options, `Edit the file colours` elkészíti és megnyitja:

```
<dir>:white
<exe>:brightgreen
txt doc me man:brown
bas:#F80
```

A kettőspont előtt a kiterjesztések állnak, utána a szín neve vagy `#RGB` hexában. A nevek: `black gray lightgray white red brightred green brightgreen brown yellow blue brightblue magenta brightmagenta cyan brightcyan`. Aki nem kér belőle, SHIFT+F1, Options, `File colours` alatt kikapcsolja. Világos hátterű témában csak akkor látszanak, ha van `mc.col`.

**Témák.** SHIFT+F1, Options, Appearance: kilenc téma. A nyilakkal lépkedve a képernyő rögtön mutatja, az ENTER megtartja.

![Színtémák](kepek/mc_theme.png)

## ZIP és lemezkép mint könyvtár

![ZIP belül](kepek/mc_zip.png) ![Lemezkép belül](kepek/mc_img.png)

Az ENTER belép, a `..` kilép. F3 megmutatja a fájlt, F5 kimásolja a kijelölteket a másik panelre. A lemezképbe (`.img`, `.dsk`, `.ima`) írni is lehet: a másik panelről F5 belemásol, belül az F7 új könyvtárat készít, az F8 véglegesen töröl. A ZIP ugyanígy bővíthető: F5 belemásolja a kijelölteket (az azonos nevűt kicseréli), belül az F8 töröl. Új ZIP készítése: F2, 5.

![F5 a ZIP-be](kepek/mc_zipadd.png)

Programot egyikből sem lehet közvetlenül indítani, előbb másold ki.

## Két fájl egymás mellett

Jelölj ki két fájlt, vagy állj egy fájlra, amelynek a párja a másik panelen van, és nyomj **CTRL+X**-et, majd **CTRL+D**-t. Az eltérések színesek, és egyenként átvehetők. A billentyűk a 8. fejezetben vannak.

![CTRL+X CTRL+D: az eltérések egymás mellett](kepek/mcdiff.png)

## Két könyvtár egyeztetése

1. Nyisd meg a két könyvtárat a két panelen, és nyomj **CTRL+X**-et, majd `d`-t. Kijelöli, ami a másikon hiányzik vagy eltér.
2. Az F5 átmásolja a kijelölteket.
3. Ha egész könyvtárfát akarsz frissíteni, F2 és `8`.

# Szöveg: nézés, szerkesztés, keresés

## Fájlnéző, mint a linuxos: `mcview`

Az `mc` F3 gombja ezt nyitja meg. A linuxos `mcview` mintájára készült, saját megvalósítás: a képernyője, a billentyűi és a működése azt követi. A parancssorból `mcview fajl`, egy sorra ugorva `mcview +120 fajl`, vagy `parancs | mcview`. A fájl mérete nincs korlátozva, 128 KB-os gépen is működik.

![Szöveg, egy megtalált szóval](kepek/mcview.png) ![Hexa nézet (F4)](kepek/mcview_hex.png)

| Billentyű | Hatás |
|---|---|
| fel, le (`k`, `j`) | egy sor |
| SPACE, `f`, CTRL+V, CTRL + le; `b`, CTRL + fel | egy lap előre; vissza |
| `d`, `u` | fél lap előre, vissza |
| `g`, `G` (ESC `<`, ESC `>`) | az eleje, a vége |
| F2 | a hosszú sorok törése ki, be. Törés nélkül a balra, jobbra nyíl oldalra görget, CTRL-lal nagyobbat |
| **F4** | **szöveg és hexa nézet** |
| F5 | ugrás: sorszám, százalék, vagy hely bájtban (tízes vagy hexa) |
| **F7**, `/`; `?` | keresés előre; visszafelé. Egyszerű szöveg, reguláris kifejezés, hexa bájtok vagy `*` `?` minta |
| `n`, `N`; CTRL+S, CTRL+R | a következő találat, a másik irányba; előre, vissza |
| F8 | nyersen, vagy értelmezve (a BASIC-program listája) |
| SHIFT+F1 | a `man` oldalak vastag és aláhúzott szövege |
| számjegy, `m`; számjegy, `r` | könyvjelző (0 ... 9); vissza oda |
| ESC `r` | vonalzó fent, lent, kikapcsolva |
| CTRL+F, CTRL+B | a könyvtár következő, előző fájlja |
| F1 | súgó |
| F3, SHIFT+F2, `q`, ESC ESC | kilépés |

**Szerkesztés hexában.** Hexa nézetben a nyilak a kurzort mozgatják, a TAB a szöveges oldalra visz át. F2 után a beírt jegyek átírják a bájtot, a megváltozott bájtok színesek, az F6 menti őket. Mentés nélkül kilépve kérdez.

![Keresés (F7)](kepek/mcview_search.png)

### Melyik nézőt nyissa meg az F3?

Kettő van: a linuxos mintájú `mcview` és az EPBASH korábbi saját nézője, a `less`. Mindkettő a parancssorból is elindítható. Az `mc`-ben így választhatsz:

- SHIFT+F1, Options, `F3 opens mcview, not less`: ki- és bekapcsolva megjegyzi.
- A `bash.rc`-ben a `VIEWER` változó: `VIEWER=less`, `VIEWER=mcview`, vagy **bármilyen parancs**, például `VIEWER=epvi`. Induláskor ez erősebb a menüben beállítottnál. Külön programból kilépve az `mc` visszajön.

A ZIP-ben és a lemezképben lévő fájlokat mindig a beépített nézők egyike mutatja. A `less` színezi a forráskódot, és a `d` gombra Z80 utasításként mutatja a bájtokat; ezt az `mcview` a linuxoshoz hasonlóan nem tudja.

## Az EPBASH saját nézője: `less`

`less fajl` vagy `parancs | less`. Bármekkora fájlt megnyit, mert csak a látható részt olvassa be. A BASIC-programokat listaként mutatja, a bináris fájlokat hexában.

![Szöveg](kepek/less.png) ![Hexa nézet (h)](kepek/hexa.png)

| Billentyű | Hatás |
|---|---|
| SPACE vagy jobbra, `b` vagy balra | lapozás előre, hátra |
| fel, le | egy sor |
| `g`, `G` | az eleje, a vége |
| `1` ... `9` | ugrás 10, ... 90 százalékhoz |
| `/`, `n`, `N` | keresés, következő, előző találat; ékezet nélkül is talál |
| `h` | szöveg és hexa nézet váltása |
| `d` | a bájtok Z80 utasításként, és vissza |
| `e` | hexa nézetben: a bájtok szerkesztése, lásd a hexa szerkesztőnél |
| `q`, ESC | kilépés |

**Színes forráskód.** A `.bas`, az `.asm` (`.z80`, `.s`, `.inc`) és az `.sh` fájlokban a kulcsszavak vastagok, a megjegyzések kékek. A BASIC-programok listája is ilyen. Az `mcdiff`-ben a kulcsszavak vastagok, mert ott a színek az eltéréseket jelölik.

![Assembly forrás](kepek/less_asm.png) ![Ugyanaz lefordítva, a `d` gomb után](kepek/less_dasm.png)

## A beépített szerkesztő: `edit`

![edit](kepek/edit.png)

Rövid parancsfájlokhoz és jegyzetekhez, kb. 7 KB-ig. CTRL+S mentés, CTRL+X vagy ESC kilépés, CTRL+F keresés, CTRL+G a következő találat, CTRL+K sor kivágása, CTRL+Y beillesztés, CTRL+D sor megkettőzése.

## Szerkesztő, mint a linuxos: `mcedit`

Az `mcedit` a linuxos Midnight Commander szerkesztőjének mintájára készült, saját megvalósítás: a képernyője, a menüi, a billentyűi és a működése azt követi. Az `edit` és az EPVI mellett van, mindhárom megmaradt.

- **Indítás:** `mcedit fajl.txt`, egy sorra ugorva `mcedit +20 fajl.asm` vagy `mcedit fajl.asm:20`. Több fájlt is megadhatsz.
- **Az `mc` F4 gombja** alapból az EPVI-t nyitja meg. Ha az `mcedit`-et szeretnéd, írd a `bash.rc`-be: `EDITOR=mcedit`.
- **Memória:** 256 KB kell hozzá, 128 KB-os gépen az `edit` használható. Egy szöveg legfeljebb 65 000 bájt lehet, 256 KB-os gépen 32 KB. Nagyobb fájlhoz az EPVI való.

![Kijelölt blokk egy assembly forrásban](kepek/mcedit.png) ![A legördülő menük (SHIFT+F1)](kepek/mcedit_menu.png)

A sárga téglalap a kurzor. A felső sorban a fájl neve, a blokk (`B`), a módosítás (`M`), a makrófelvétel (`R`) és a felülíró mód (`O`) jele, az oszlop, a képernyő első sora + a sor a képernyőn, a sor és a sorok száma, a hely bájtban, végül a kurzor alatti jel kódja áll. A tabulátorok és a sorvégi szóközök láthatók, a kijelzésüket az ESC `_` kapcsolja.

### Billentyűk

Az ALT szerepét az **ESC** veszi át: előbb az ESC, aztán a betű.

| Billentyű | Hatás |
|---|---|
| **F2**; ESC F2 | mentés; mentés más néven, más sorvéggel (LF, CR LF, CR) |
| F1, SHIFT+F1, SHIFT+F2, ESC ESC | súgó; menük; kilépés |
| **F3**; SHIFT + nyilak | a kijelölés eleje, vége; kijelölés mozgás közben |
| SHIFT+F3; ESC, majd nyilak | **oszlopos** (téglalap alakú) kijelölés |
| **F5, F6, F8** | a blokk másolása, mozgatása a kurzorhoz, törlése |
| CTRL+INS, SHIFT+DEL, SHIFT+INS | másolás, kivágás, beillesztés; a fájlok között is, és az `mcedit` következő indításakor is megvan |
| CTRL+F; SHIFT+F5 | a blokk fájlba; fájl beszúrása |
| **F7**, SHIFT+F7; **F4** | keresés, a következő találat; csere |
| **CTRL+U**; ESC `r` | visszavonás; újra |
| CTRL+Y; CTRL+K; ESC `d`, ESC ERASE | a sor törlése; a sor végéig; egy szó előre, vissza |
| ALT + fel, le; ALT + balra, jobbra | lapozás; a sor eleje, vége |
| CTRL + balra, jobbra; CTRL + fel, le | szavanként; a képernyő görgetése |
| ESC `<`, ESC `>`; ESC `l` | a szöveg eleje, vége; ugrás egy sorra |
| ESC `n`; CTRL+S | sorszámok; színezés ki és be |
| ESC `k`; ESC `j`, ESC `i`; ESC `o` | könyvjelző; a következő, az előző; mind törlése |
| ESC `b` | a zárójel párja (a pár magától is kiemelve látszik) |
| ESC TAB | a szó kiegészítése a szöveg szavaiból |
| ESC ENTER; ESC `-`, ESC `+` | a szó deklarációja (címke, függvény) itt vagy a könyvtár hasonló fájljaiban; vissza, előre |
| ESC `p`; ESC `t`; ESC `u` | a bekezdés tördelése; a blokk rendezése; **egy parancs kimenete a szövegbe** |
| CTRL+R; CTRL+Q | makró felvétele; egy jel beírása a kódjával |
| CTRL+N; ESC `w`; ESC `E` | új fájl; a következő nyitott fájl; a legutóbbi fájlok |
| CTRL+O | a shell képernyője; újabb CTRL+O vagy üres sor hoz vissza |

Az ESC, majd számjegy itt is a funkcióbillentyűt jelenti (ESC `7` = F7).

### Kilépés

Az Enterprise 128-on nincs F9 és F10 billentyű, az emulátorban pedig ezek az emulátoré. Helyettük:

| Mit szeretnél | Így | Vagy így |
|---|---|---|
| **kilépni** | **SHIFT+F2** | ESC, engedd el, majd `0`; vagy kétszer ESC |
| a menüt megnyitni | **SHIFT+F1** | ESC, engedd el, majd `9` |

Ha a szöveg nincs elmentve, az `mcedit` rákérdez: `Yes` = ment és kilép, `No` = mentés nélkül kilép, `Cancel` = marad a szövegben. A gombok között a TAB vagy a nyilak váltanak, az ENTER választ.

![SHIFT+F2 mentetlen szöveggel](kepek/mcedit_kilepes.png)

**Ha az emulátorban F10-et nyomtál, és minden megállt:** nem fagyott le, az ep128emu szünetel. Még egy F10-re folytatja, és utána a SHIFT+F2 kilép.

### Keresés és csere

![F4: csere](kepek/mcedit_csere.png) ![Találatonként kérdez](kepek/mcedit_kerdes.png)

A keresés módja lehet egyszerű, reguláris kifejezés (a cserében `\1` ... `\9` a zárójeles részek), hexa bájtsor (`41 42 "szoveg"`) vagy helyettesítő jeles (`*`, `?`). A jelölőnégyzetek: kis- és nagybetű számít, visszafelé, csak a blokkban, csak egész szó. A `Find all` minden találat sorára könyvjelzőt tesz. A cserénél a `Replace` egyet cserél, az `All` az összes továbbit, a `Skip` kihagyja.

### Oszlopok, sorszámok, könyvjelzők

![Oszlopos kijelölés, sorszámok, két könyvjelző](kepek/mcedit_oszlop.png)

Az oszlopos blokkot ugyanazok a gombok másolják, mozgatják, törlik, és a vágólap is megőrzi az alakját.

### Makrók

CTRL+R, a billentyűk, majd újra CTRL+R, és egy gomb, amelyik ezután lejátssza. Az `mcedit.mac` fájlban megmarad. A `Record/Repeat actions` (Command menü) megadott számú ismétlésre való.

### Beállítások

![SHIFT+F1, Options, General](kepek/mcedit_opts.png) ![SHIFT+F8: a saját menüd](kepek/mcedit_mnu.png)

Itt van a sortörés, a tabulátorok, az automatikus behúzás. A `Save mode` alatt választható a biztonságos mentés (ez az alap: előbb ideiglenes fájl készül, csak utána cseréli ki a régit), a gyors, vagy a régi fájl megőrzése `.bak` névvel. Az Options menü `Save setup` pontja írja az `mcedit.ini`-be.

**Saját menü (SHIFT+F8).** Az `mcedit.mnu` fájlban egy sor elején egy betű és a cím áll, alatta behúzva a parancsok. A `%b` a kijelölt blokk fájlja, a `%f` a szerkesztett fájl. Amit a parancs a `%b`-be ír, az a blokk helyére kerül:

```
s   A blokk rendezve
	sort %b >x.tmp
	mv -f x.tmp %b
```

Amíg az `mcedit` nyitva van, `.com` program nem indítható belőle, mert felülírná a szöveget; a shell saját parancsai igen.

**Milyen gyors?** Az 1.19.1 óta az `mcedit` egy művelet után csak azokat a sorokat rajzolja újra, amelyek tényleg változtak. Emulátorban mérve, 4 MHz-en, 1,6 MB memóriával, egy 340 soros, színes assembly forrásban, a billentyű lenyomásától a kész képig:

| Művelet | Korábban | Most |
|---|---|---|
| gépelés, kurzormozgás | 0,1–0,16 mp | 0,1–0,16 mp |
| ALT + le: lapozás | 1,2 mp | 0,8 mp |
| F3: a kijelölés kezdete | 1,2 mp | 0,2 mp |
| F5: a blokk másolása | 1,4 mp | 0,5 mp |
| F8: a blokk törlése | 1,2 mp | 0,5 mp |
| CTRL+U: visszavonás | 1,2 mp | 0,3–0,5 mp |
| SHIFT+F1, ENTER: menü nyitása | 0,6 mp | 0,3 mp |
| lépés a menük között | 0,4–1 mp | 0,2–0,5 mp |
| F7: a keresés ablaka | 1 mp | 0,5 mp |
| keresés | 1,6 mp | 0,4 mp |

Bekapcsolt könyvjelzőkkel, és ha sorszámok mellett a sorok száma is változik, továbbra is az egész képernyő rajzolódik újra, ez kb. 0,8 másodperc. A CTRL+S kikapcsolja a színeket, akkor a lapozás 0,6 másodperc.

**Ami más, mint a linuxosban:** nincs levélküldés, helyesírás-ellenőrzés, kódlapválasztás és átméretezhető ablak; a több megnyitott fájl közül mindig egy látszik. A csupa CR LF végű fájl sorvégeit nem mutatja `^M`-ként, de mentéskor megtartja.

## EPVI

Az EPVI a vim billentyűit ismerő, nagy fájlokat is kezelő szerkesztő, külön program a `BIN` könyvtárban. Az `epvi fajl.txt` rögtön a fájllal nyílik meg, a `:q` után a shellben vagy az `mc`-ben vagy. Az `mc` F4 is ezt használja, ha megtalálja, és van legalább 192 KB memória. A BASIC- és assembly-forrásokban a kulcsszavakat vastagon, a megjegyzéseket kékkel mutatja (256 KB memóriától). A `:tree` parancsra bal oldalt megjelenik a könyvtár fájlfája: a `Ctrl-W Ctrl-W` lép át rá, az ENTER kinyitja a könyvtárat vagy a jobb ablakban megnyitja a fájlt, egy újabb `:tree` bezárja. A `K` egy Z80 utasításon, egy EXOS hívás vagy egy port számán rövid súgót mutat (256 KB-tól). Saját leírása és gyorstalpalója van.

![EPVI a megadott fájllal](kepek/epvi_fajl.png)

## Keresés és átalakítás

A csővel (`|`) az egyik parancs kimenete a másik bemenete lesz. A példákban a `nevek.txt` tartalma:

```
kati 12 szeged
peti 7 pecs
zoli 25 szeged
anna 18 eger
```

| Parancs | Mit ad |
|---|---|
| `grep szeged nevek.txt` | a szegedi sorok |
| `grep -n -i ANNA nevek.txt` | sorszámmal, a kis- és nagybetű mindegy |
| `grep -c szeged nevek.txt` | 2, a találatok száma |
| `sort -k2 -n nevek.txt` | a 2. oszlop szerint, számként rendezve |
| `cut -d' ' -f3 nevek.txt \| sort \| uniq -c` | melyik városból hányan |
| `sed 's/szeged/Szeged/' nevek.txt` | csere |
| `head -n 2`, `tail -n 2` | az első, az utolsó két sor |
| `wc nevek.txt` | sorok, szavak, betűk száma |

A `grep` a BASIC-programok listájában is keres: `grep -n GOSUB *.bas`.

## awk

Az `awk` soronként olvas, és oszlopokra bontja a szöveget. Összegek városonként:

```
awk '{s[$3] += $2} END {for (v in s) print v, s[v]}' nevek.txt
szeged 37
pecs 7
eger 18
```

Oszlopdiagramot is rajzol a `demo/chart.awk` minta. Részletek: `man awk` vagy az A függelék.

![awk](kepek/awk_demo.png)

## Összehasonlítás

```
diff regi.txt uj.txt        # az eltérő sorok
diff -u regi.txt uj.txt     # egyesített alak, színesen
diff -rq f:/ i:/mentes      # két könyvtár
cmp a.com b.com             # bájtonként
mcdiff regi.txt uj.txt      # egymás mellett, átvétellel
```

![diff -u](kepek/diff.png) ![mcdiff](kepek/mcdiff.png)

Az `mcdiff` billentyűi:

| Billentyű | Hatás |
|---|---|
| `n` vagy TAB, `p` | a következő, az előző eltérés |
| `>` vagy F5 | a bal oldali szöveg átvétele a jobb oldalra |
| `<` vagy F6 | a jobb oldali szöveg átvétele a bal oldalra |
| `]`, `[` | mindegyik átvétele jobbra, balra |
| `u` vagy F8, `U` | ennek a visszavonása, mindegyiké |
| `s` vagy F2 | mentés |
| nyilak, jobbra, balra | görgetés, a hosszú sorok többi része |
| ESC, `q` | kilépés; mentetlen változásnál kérdez |

Egy-egy fájl 16 000 soros lehet, 128 KB-os gépen kb. 700, a `diff`-nél is. Nagyobbnál üzenetet ír, hogy nem fér a memóriába. Két 3000 soros (100 KB-os) fájl összehasonlítása floppyról kb. 70 másodperc.

**Milyen gyors?** Egy sorral lejjebb 0,1 másodperc, egy képernyőnyi lapozás kb. 1,5. Az összevetés ideje az eltérések számától függ: két 171 soros, 31 helyen eltérő fájlnál 9 másodperc, 342 soros, szinte teljesen különböző fájloknál 15. (Emulátorban mérve, 4 MHz-en, 1,6 MB memóriával.)

> Az EPVI-ben is van kétpaneles összehasonlítás (`:diffsplit fájl`), ott közben szerkesztheted is a szöveget. Az `mcdiff` nagyobb fájlokkal is működik, és az eltéréseket egyenként veszi át.

## Foltok: `patch`

A `diff` kiírja, mi változott két fájl között. A `patch` ezt a leírást, a foltot, alkalmazza egy fájlra. Így egy nagy forrásból elég a változást átadni valakinek, vagy a saját változtatásodat átvinni egy újabb változatra.

```
diff -u regi.asm uj.asm >valt.dif    # a folt elkészítése
patch regi.asm <valt.dif             # regi.asm most olyan, mint uj.asm
patch -R regi.asm <valt.dif          # vissza az eredetire
patch --dry-run regi.asm <valt.dif   # csak megmutatja, mi lenne
```

![patch](kepek/patch.png)

| Kapcsoló | Hatás |
|---|---|
| `-R` | visszafelé alkalmazza |
| `-N` | ami már benne van a fájlban, azt kihagyja |
| `-b` | a régi fájl `.org` néven megmarad |
| `-p0`, `-p1` | a foltban lévő útvonal teljesen, vagy az első könyvtár nélkül számít. Nélküle csak a fájl neve |
| `-F 0` | csak pontosan egyező környezetben |
| `-o fájl`, `-i folt` | máshová írja az eredményt; a folt fájlja |

- A linuxos `diff` szokásos, `-u` és `-c` formájú foltjait is érti, egy foltban több fájl is lehet.
- Akkor is megtalálja a helyet, ha a sorok közben elcsúsztak, és kiírja, mennyivel (`offset`).
- Ami nem illeszkedik, az a fájl neve mellé `.rej` végződéssel kerül, és ilyenkor a régi fájl `.org` néven megmarad.
- Az új szöveg előbb a `patch0.tmp` fájlba kerül. A régi fájl csak akkor cserélődik le, ha az teljesen elkészült, így betelt lemeznél sem veszik el semmi.

## Hexa szerkesztő: `hexedit`

`hexedit fajl`, vagy az `mc`-ben F3, `h`, majd `e`. Bármilyen fájl bájtjait átírhatod vele: programét, képét, mentett játékállásét.

![hexedit: a módosított bájtok sárgák](kepek/hexedit.png)

| Billentyű | Hatás |
|---|---|
| nyilak | mozgás |
| SHIFT + fel, le | lapozás |
| CTRL + fel, le | a fájl eleje, vége |
| `0` ... `9`, `a` ... `f` | a bájt új értéke, két számjegy |
| TAB | váltás a hexa és a szöveges oldal között; a szöveges oldalon a leírt betű kerül a fájlba |
| F5 | ugrás egy címre: hexában (`1A00`), vagy tízesben (`=5000`) |
| F7, `n` | keresés bájtokra (`3E 05 C9`) vagy szövegre (`"Hello`), a következő találat |
| F8 | visszavonás, lépésenként |
| F2 | mentés |
| ESC | kilépés; mentetlen változásnál kérdez |

A fájl hossza nem változik. Mentésig semmi sem kerül a lemezre. Mentés előtt a program megnézi, hogy a régi bájtok még ugyanazok-e a fájlban; ha nem, nem ír.

# Külső botkormány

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

# Játékindító

A `games` összegyűjti a kártya játékait, és egy listából indítja őket. Az első alkalommal végignézi azokat a partíciókat, amelyeknek a neve `GAME`-mel kezdődik; ha nincs ilyen, az egész kártyát.

![Csoportok kezdőbetű szerint](kepek/games.png) ![F4: a játék adatai](kepek/games_f4.png)

| Billentyű | Hatás |
|---|---|
| betűk | keresés a cím vagy a fájlnév elejére |
| jobbra, balra | csoport kinyitása, becsukása; F3: mind |
| SHIFT + fel, le | lapozás |
| CTRL + fel, le | a lista eleje, vége |
| ENTER | indítás; kilépés után ugyanide jössz vissza |
| F2 | indítás visszatérés nélkül, ha egy játék másképp nem megy |
| F4 | cím, év, kiadó, irányítás, jegyzet; át is írhatod |
| F6 vagy INS | kedvenc be, ki |
| F7 | a játék képe |
| F5 | új lista, ha játékokat másoltál fel (1000 programnál kb. 80 másodperc) |
| ESC | kilépés |

A címek a `GAMES.DAT` adatbázisból jönnek, a fájlnév alapján. Az adatok a Spectrum-eredetiről szólnak. A saját javításaid a `games.usr` fájlba kerülnek, frissítés után is megmaradnak.

**Kép egy játékhoz:** tegyél a játék mellé vagy a `pics` könyvtárba egy ugyanolyan nevű `.pic` vagy `.scr` fájlt. A `dizzy.com` képe `dizzy.pic`.

![F7: a játék képe](kepek/games_f7.png)

Más helyről: `games g:/ h:/arcade`. Új lista: `games -r`.

# Z80 assembler

Az `asm` a gépen fordít Z80 assembly forrásból futtatható programot. PC nem kell hozzá.

```
asm hello.asm               # elkészíti a hello.com programot
asm -r hello.asm            # fordítás után rögtön futtatja
asm -l hello.lst hello.asm  # fordítási lista is készül
asm -o jatek.com fo.asm     # más néven
asm                         # a projekt (PROJECT.PRJ) fordítása
```

![asm: hiba, majd sikeres fordítás](kepek/asm.png)

| Kapcsoló | Hatás |
|---|---|
| `-r` | siker után futtatja a programot |
| `-o fájl` | a kész program neve; e nélkül a forrásé, `.com` végződéssel |
| `-l fájl` | fordítási lista: cím, bájtok, forrássor, a végén a címkék |
| `-b` | fejléc nélküli bájtok (`.bin`), bármilyen címre |
| `-n` | nem teszi hozzá a képernyőt előkészítő részt, lásd: A kész program |
| `-q` | siker esetén nem ír ki semmit |
| `-p` | a megadott fájl projektjét fordítja, nem csak azt az egy fájlt |

Több fájlból álló programhoz a következő fejezetben van minden (Több fájlból álló program: a projekt). A forrás végződése elhagyható, ha `.asm`. Hiba esetén nem marad félkész program a lemezen.

## Egy sor felépítése

```
; ez a sor csak megjegyzés
kezdet: LD   A,5        ; címke, utasítás, operandusok, megjegyzés
.ujra:  DEC  A          ; helyi címke
        JR   NZ,.ujra
```

- **A címke** az első oszlopban kezdődik, vagy kettőspont van utána. Legfeljebb 31 karakter: betű, számjegy, `_`. A kis- és nagybetű mindegy.
- **A helyi címke** ponttal kezdődik, és a legutóbbi rendes címkéhez tartozik. A `.ujra` így több rutinban is szerepelhet.
- **Az utasítás** előtt legalább egy szóköz vagy TAB kell.

## Számok és kifejezések

| Írásmód | Jelentés |
|---|---|
| `10` | tízes számrendszer |
| `0FFh`, `$FF`, `0xFF`, `#FF` | hexa; a `h` végű alak számjeggyel kezdődik |
| `%1010`, `1010b` | kettes számrendszer |
| `'A'`, `"A"` | a betű kódja |
| `$` | az aktuális cím |
| `+ - * / %` | alapműveletek, maradék |
| `& \| ^ ~ << >>` | bitműveletek, léptetés |
| `( )` | zárójelezés |

Címkét a meghatározása előtt is használhatsz, mert a fordító kétszer olvassa végig a forrást.

## Utasítások a fordítónak

| Utasítás | Hatás |
|---|---|
| `ORG 100h` | a program címe; `.com` esetén 0100h, és e nélkül is ez |
| `név EQU 5` vagy `név = 5` | állandó |
| `DB 1,2,"szöveg",13` | bájtok és szövegek |
| `DW 1000,cimke` | kétbájtos számok |
| `DS 10` vagy `DS 10,0FFh` | ennyi bájt hely, megadott értékkel |
| `INCLUDE "masik.asm"` | egy másik forrás beillesztése, legfeljebb 5 szint mélyen |
| `INCBIN "kep.bin"` | egy fájl bájtjai |
| `EXOS 7` | EXOS-hívás: `RST 30h` és a szám |
| `END` | a forrás vége |

## Makrók, ismétlés, feltételek

A **makró** egy névvel ellátott sorozat. A nevével hívod, és a fordító a sorait teszi a helyére. A paraméterek helyére a hívásban megadott értékek kerülnek:

```
SZOVEG  MACRO cim,hossz     ; a makró neve és paraméterei
        LD DE,cim
        LD BC,hossz
        LD A,1
        EXOS 8
        ENDM                ; a makró vége

        SZOVEG hello,14     ; hívás
        SZOVEG szia,6
        RET
hello:  DB "Hello, world!",13
szia:   DB "Szia!",13
```

| Utasítás | Hatás |
|---|---|
| `név MACRO p1,p2` ... `ENDM` | makró meghatározása; a hívása `név 5,hl` |
| `REPT 8` ... `ENDM` | a közbülső sorok nyolcszor fordulnak le (legfeljebb 4096-szor) |
| `IF kifejezés` ... `ELSE` ... `ENDIF` | ha a kifejezés nem nulla, az első, különben a második rész fordul le |
| `IFDEF név`, `IFNDEF név` | attól függ, hogy van-e már ilyen címke vagy állandó |
| `név DEFL érték` | állandó, amelynek később új értéket is adhatsz |

A ponttal kezdődő `.címke` minden hívásban és minden körben külön él, ezért egy makróban lehet ciklus, és többször is hívhatod. A `REPT` és a `DEFL` együtt táblázatot készít:

```
n       DEFL 0
        REPT 16
        DB n*n              ; a négyzetszámok 0-tól 15-ig
n       DEFL n+1
        ENDM
```

A feltételes fordítással egy forrásból több változat készülhet:

```
PROBA   EQU 1               ; 0: a végleges változat
        IF PROBA
        LD A,5
        ELSE
        LD A,99
        ENDIF
```

A paraméter neve ne legyen regiszter vagy utasítás neve (`a`, `hl`), mert a fordító a makró soraiban mindenhol kicseréli. Legfeljebb 6 makró lehet egymásban, és makróban nem lehet `INCLUDE`. Ugyanezeket érti az EPZ80 1.2 is, ezért a makrós program a `:run`-nal és a `:debug`-gal is működik. A `demo/rajz.asm` egy nagyobb minta.

**A fordítási listában** (`asm -l`) `+` jelzi a makróból lett sorokat. **Hiba esetén** a hívás sora látszik, mellette a makró neve és a benne lévő sor. Az első ilyen hibánál a fordítás megáll:

![Hiba egy makróban, és a fordítási lista](kepek/asm_makro.png)

## A Z80 utasításai

A fordító a teljes készletet ismeri a Zilog jelölésével:

| Csoport | Utasítások |
|---|---|
| Adatmozgatás | `LD PUSH POP EX EXX` |
| Tömbök | `LDI LDIR LDD LDDR CPI CPIR CPD CPDR` |
| Számolás | `ADD ADC SUB SBC INC DEC CP NEG DAA` |
| Logika | `AND OR XOR CPL SCF CCF` |
| Léptetés | `RLCA RLA RRCA RRA RLC RL RRC RR SLA SRA SRL RLD RRD` |
| Bitek | `BIT SET RES` |
| Ugrás, hívás | `JP JR DJNZ CALL RET RETI RETN RST` |
| Be- és kivitel | `IN OUT INI INIR IND INDR OUTI OTIR OUTD OTDR` |
| Vezérlés | `NOP HALT DI EI IM` |
| Nem dokumentált | `SLL`, `IN F,(C)`, `OUT (C),0`, és az `IXH IXL IYH IYL` regiszterek |

Az utasítások működését az EPZ80 oktatóprogram tanítja, leckékkel; a leírásuk az `EPZ80` kézikönyvében van.

## A kész program

**Egyszerű program.** Ha a forrás nem nyit saját csatornát (nincs benne `EXOS 1`), és legfeljebb 15 KB, az `asm` a végére tesz egy 142 bájtos előkészítő részt. Ezért a program kész géppel indul:

- az **1-es csatorna** egy 40x24 karakteres képernyő: `LD A,1`, `LD B,"*"`, `EXOS 7` kiír egy betűt;
- a **2-es csatorna** a billentyűzet: `LD A,2`, `EXOS 5` után a betű a `B`-ben van;
- a verem kész, és a `RET` a program vége. A `(key)` felirat után egy gombnyomással oda térsz vissza, ahonnan indítottad.

A `demo/proba.asm` ilyen. A kész `.com` a BASIC-ből is indítható.

**Önálló program.** Ha a forrás maga nyitja a csatornáit, mindent maga intéz. A végén `EXOS 0` (C = 60h), majd a `BASIC` meghívása (`EXOS 26`) adja vissza a gépet; ha a shellből indult, a shell jön vissza. Minta: `demo/hello.asm`.

## Visszafejtés: `dasm`

A `dasm` az `asm` fordítottja: egy kész `.com` programból assembly forrást készít. Megnézheted, hogyan működik, átírhatod, és az `asm` újra lefordítja. Változtatás nélkül **bájtra ugyanazt a programot** kapod vissza.

```
dasm hello.com | less            # a képernyőre
dasm -o uj.asm hello.com         # fájlba
asm uj.asm                       # vissza programmá
```

![dasm: programból forrás](kepek/dasm.png)

| Kapcsoló | Hatás |
|---|---|
| `-o fájl` | ide írja a forrást; meglévő fájlt nem ír felül |
| `-f` | a meglévőt is felülírja |
| `-l` | minden sor végére megjegyzésbe írja a címet és a bájtokat |
| `-c 1200,15A0` | ezeken a címeken (hexában) is program van |
| `-b` | a fájlnak nincs fejléce |
| `-a C000` | a kezdőcím, például egy ROM-nál `-b -a C000` |

**Hogyan dönti el, mi a program?** A 0100h címtől végigkövet minden ugrást és hívást. Amit így elér, abból utasítás lesz, a többi adat: szöveg, `DB` vagy hosszú nullasornál `DS`. Ha egy rutin csak táblázatból indul, `DB` marad; keresd meg a címét, és add meg a `-c` után.

**Mit jelentenek a nevek?** Az `L0123` címke azt a helyet jelöli, ami az eredeti programban a 0123h címen volt. Ha a forrásba új sort írsz, minden más arrébb csúszik, de a címkék miatt a program jó marad. Kivétel, ha a program számként tárol egy címet: azt neked kell átírni.

**Az `asm` előkészítő része.** Ha a programot az `asm` készítette, a képernyőt megnyitó 142 bájtot a `dasm` felismeri és kihagyja, mert a fordítás újra hozzáteszi.

Az `mc`-ben **F2, `a`** a kurzor alatti program forrását készíti el és nyitja meg. Ha már van mellette `.asm`, azt nyitja meg, nem írja felül. Egy 3 KB-os program néhány másodperc, egy 28 KB-os játék kb. másfél perc.

## Projekt: több forrásfájl

A csomag `DEMO/PROJEKT` könyvtárában egy mozgó labda programja van három forrásfájlban. A `PROJECT.PRJ` sorolja fel őket:

![A projekt fájljai](kepek/prj_asm.png) ![asm -r: a kész program](kepek/prj_run.png)

```
cd demo/projekt
asm                  # lefordítja a projektet: LABDA.COM
asm -r               # le is futtatja
asm -p labda.asm     # a labda.asm projektjét fordítja
asm labda.asm        # csak ezt az egy fájlt
```

Az EPVI-ben a `:run` és a `:debug` bármelyik fájlból a teljes projektet fordítja. Ha hiba van, a hibás fájl nyílik meg, a `:cn` pedig a következő hibára ugrik, akkor is, ha az másik fájlban van:

![A :cn átlépett a harmadik fájlba](kepek/prj_hiba.png)

A `PROJECT.PRJ` sorainak leírása a következő fejezetben van.

## Hibaüzenetek

A fájl neve, a sor száma és az ok látszik, utána maga a sor. Legfeljebb 10 hibát ír ki. Az EPVI `:run` parancsánál ugyanezek a forrás melletti (projektnél a `PROJECT.PRJ` melletti) `ERRORS.ERR` fájlba is bekerülnek; a következő sikeres fordítás törli.

| Üzenet | Mit jelent |
|---|---|
| `unknown instruction` | nincs ilyen utasítás, vagy a címke nem az első oszlopban kezdődik |
| `this instruction has no such operand` | az utasítás létezik, de nem ezekkel az operandusokkal |
| `bad number or expression` | hibás szám vagy kifejezés |
| `undefined label` | nincs ilyen címke a forrásban |
| `the label is defined twice` | ugyanaz a címke kétszer szerepel |
| `bad label` | nem jó karakter, vagy 31-nél hosszabb |
| `does not fit in 8 bits` | az érték nem fér egy bájtba |
| `JR/DJNZ is too far (use JP)` | a cél 128 bájtnál messzebb van |
| `the displacement is -128 ... 127` | az `(IX+d)` eltolása túl nagy |
| `the bit is 0 ... 7` | a `BIT`, `SET`, `RES` bitje |
| `too many bytes in the line` | egy sorban legfeljebb 255 bájt lehet, bontsd ketté |
| `the quote is not closed` | hiányzik a záró idézőjel |
| `division by zero` | nullával osztás a kifejezésben |
| `EQU needs a name` | hiányzik az állandó neve |
| `extra text at the end` | a sor végén nem oda való szöveg van |
| `too many labels for the memory` | 128 KB-os gépen kb. 350, bővített gépen több ezer címke fér el |
| `the file cannot be read` | az `INCLUDE` vagy `INCBIN` fájlja nincs meg |
| `INCLUDE is too deep` | ötnél több egymásba ágyazott forrás |
| `ORG goes back` | az új cím kisebb, mint ahol a program tart |
| `ENDM, ELSE or ENDIF without its beginning` | nincs előtte `MACRO`, `REPT` vagy `IF` |
| `ENDM or ENDIF is missing` | a makró, az ismétlés vagy a feltétel nincs lezárva |
| `the macros are too deep in each other` | hatnál több egymásba ágyazott makró, vagy egy makró önmagát hívja |
| `no room for the macros` | elfogyott a makrók szövegének helye |
| `no INCLUDE in a macro or REPT` | makróban nem lehet `INCLUDE` |
| `a .com program begins at 0100h` | más címre a `-b` kapcsolóval fordíts |
| `beyond 0FFFFh` | a program túlnyúlik a memórián |
| `the program would be written over this source` | az `-o` vagy az `out=` egy forrásfájl nevét adja meg |

Ha az EPVI-ből a `:run` paranccsal fordítasz, a szerkesztő az első hibás sorra áll, és alul kiírja az okot:

![Hiba esetén az EPVI a hibás sorra áll](kepek/epvi_hiba.png)

**Sebesség:** kb. 100 sor másodpercenként. Egy 685 soros program SD-kártyáról 7 másodperc alatt fordul le.

# BASIC-fordító: `basc`

A `basc` egy IS-BASIC programból önálló **`.COM`** programot készít. A kész program gépi kód: a shell és a BASIC nélkül is fut, 128 KB memóriával is, és sokkal gyorsabb. Bárkinek odaadhatod, nem kell hozzá az EPBASH.

```
basc jatek.bas              # elkészíti a jatek.com programot
basc -r jatek.bas           # fordítás után rögtön futtatja
basc -o uj.com jatek.bas    # más néven
basc -q jatek.bas           # csak a hibákat írja ki
```

A forrás lehet a BASIC-ben elmentett program (`SAVE`) vagy sorszámozott szöveg az EPVI-ből. A fordításhoz 256 KB memória kell.

![Fordítás: hiba, majd egy jó program](kepek/basc.png) ![A lefordított program fut](kepek/basc_prim.png)

## Próbáld ki

1. `cd /demo`
2. `basic primek.bas`: a program a BASIC-ben megkeresi a prímszámokat 10 000-ig, 164 másodperc. Vissza a shellbe: `:bash`.
3. `basc -r primek.bas`: ugyanez lefordítva 7–8 másodperc. A program végén egy billentyű visszavisz a shellbe.

## Mennyivel gyorsabb?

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

Az emulátorban mért értékek, 128 KB-os gépen.

A lefordított program a szöveget közvetlenül a képernyőmemóriába írja, nem az EXOS szerkesztőjén át. Ezért az 1.28 óta a játékok és a sokat író programok is gyorsak:

| Mit csinál a program? | IS-BASIC | lefordítva, 1.27 | lefordítva, 1.28 |
|---|---|---|---|
| 2000 `PRINT AT` egy-egy karakterrel | 113 mp | 21 mp | 3,5 mp |
| 1000 lépés egy játékban: törlés, rajzolás, pontszám | 176 mp | 69 mp | 4,6 mp |
| 20 teli képernyő | 70 mp | 35 mp | 1,3 mp |
| 500 sor görgetéssel | 80 mp | 49 mp | 4,3 mp |
| 100 `CLEAR SCREEN` | 14 mp | 12 mp | 1,6 mp |

A képernyő közben ugyanúgy néz ki, mint a BASIC-ben: a szavak tördelése, a színek, a 80 oszlopos mód és a `GRAPHICS` alatti négy sor is.

> Ha a program üres `FOR`–`NEXT` ciklussal várakozik, lefordítva túl gyors lesz. Írj helyette `WAIT DELAY` utasítást, az egész másodperceket mindkettőben kivárja.

## Az EPVI-ből és az EPBA-ból, egy gombbal

**EPVI (1.22-től):** a **`:run!`** parancs lefordítja és rögtön futtatja a megnyitott `.bas` fájlt. A program végén visszajutsz a szerkesztőbe.

**EPBA (1.6-tól):** a szerkesztőben a **SHIFT+F5** teszi ugyanezt.

Ha az EPVI-ben a sima `:run` is mindig fordítson, írd a `bash.rc` fájlba: `BASRUN=basc`. Ezután a **`:run`** a `.bas` fájlt lefordítja, és a kész programot futtatja. Hiba esetén a szerkesztő a hibás sorra áll, és alul kiírja az okot. A változó nélkül a `:run` továbbra is az IS-BASIC-et indítja.

Az `mc`-ben az F2 menü **`p`** pontja fordítja le a kurzor alatti programot.

> Hibát keresni a BASIC-ben vagy az EPBA-ban kényelmesebb, ott soronként léptethetsz. Ha a program jó, fordítsd le.

## Több részből álló program: `CHAIN`

Egy program átadhatja a helyét egy másiknak, értékekkel együtt. Így egy nagy játékot több `.COM` fájlra is szét lehet osztani.

```
100 PROGRAM "MENU.BAS"
110 INPUT PROMPT "Neved? ":N$
120 CHAIN "JATEK"(1,N$)
```

```
100 PROGRAM "JATEK.BAS"(PALYA,N$)
110 PRINT "Szia, ";N$;"! Pálya:";PALYA
```

- **Mindkét részt fordítsd le**: `basc menu.bas; basc jatek.bas`. A `CHAIN "JATEK"` a `jatek.com` programot indítja, az aktuális könyvtárból. Útvonalat is megadhatsz, például `CHAIN "\JATEKOK\MASODIK"`. Ha a névnek van kiterjesztése, `.COM` kerül a helyére.
- Az értékek a másik program `PROGRAM` sorának változóiba kerülnek, sorrendben, legfeljebb 15. A hiányzó szám 0, a hiányzó szöveg üres. Ha szám helyett szöveg jön, vagy fordítva, a program hibaüzenettel megáll.
- A képernyő, a rajz és a színek megmaradnak. A többi változó törlődik, a program által megnyitott csatornák bezárulnak.
- A `RUN "JATEK"(1,N$)` ugyanezt teszi. A `RUN` név nélkül elölről kezdi a programot.

> Az IS-BASIC-ben a `RUN "név"` tölti be a másik programot a lemezről, a `CHAIN` pedig egy már a memóriában lévőt indít. Ha azt szeretnéd, hogy a programod a BASIC-ben és lefordítva is működjön, használd a `RUN "JATEK.BAS"(1,N$)` alakot.

## Mit ért meg?

- **Adatok:** számok 10 jeggyel, szövegek, tömbök, `NUMERIC`, `STRING`, `DIM`, `DATA`, `READ`, `RESTORE`, szövegrészek: `A$(2:5)`.
- **Vezérlés:** `IF`, `SELECT CASE`, `FOR`, `DO`–`LOOP`, `GOTO`, `GOSUB`, `ON`, `DEF` egy és több sorban, `REF` paraméterek, `WHEN EXCEPTION`, `HANDLER`.
- **Képernyő és billentyűzet:** `PRINT` (`AT`, `TAB`, `USING`), `INPUT`, `LINE INPUT`, `GET`, `INKEY$`, `JOY`, `LOOK`.
- **Rajz és hang:** `GRAPHICS`, `PLOT`, `SET`, `ASK`, `DISPLAY`, `SOUND`, `ENVELOPE`.
- **Fájlok:** `OPEN`, `CLOSE`, `PRINT #`, `INPUT #`, `GET #`.
- **Gépi kód:** `PEEK`, `POKE`, `SPEEK`, `SPOKE`, `IN`, `OUT`, `CODE`, `USR`, `ALLOCATE`.

## Mi marad ki?

A fordító ezeknél a sor számával együtt hibát jelez, és nem készít programot:

- **a szerkesztő parancsok** (`LIST`, `RENUMBER`, `DELETE`, `AUTO` és társaik) és a **`MERGE`**: a program szövegével dolgoznak, a `.COM`-ban pedig nincs programszöveg;
- **`TRACE`**: hibakeresésre az EPBA való;
- **`CHAIN` sorszámmal**: a `CHAIN 2` a BASIC memóriájában lévő második programot indítaná. Név kell neki.

## Eltérések az IS-BASIC-től

- A `WAIT DELAY` a tört másodpercet is kivárja. Az eredeti elhagyja: a `WAIT DELAY .5` ott nem vár semmit.
- Az `RND` más számsort ad.
- A 10. számjegy ritkán eltérhet, mert az eredeti néhány rejtett jeggyel tovább számol.
- A `POS("aalma","alma")` itt 2, az eredetiben hibásan 0.
- A `PRINT USING` az 1-nél kisebb számokat is jól írja ki. Az eredeti a `.5`-öt a `###.#` mezőben 5.0-nak mutatja.
- Néhány sort elfogad, amit a BASIC visszautasít, például a `FOR`-t és a `NEXT`-et vagy az `IF … THEN … ELSE`-t egy sorban.

Ami elsőre meglepő, de az eredetiben is így van: két szöveg közül a hosszabb a nagyobb, tehát `"b" < "ab"` igaz. Csak az egyforma hosszúak számítanak betűrendben.

## Méretek

- A legkisebb kész program kb. 15 KB: ennyi a közös rész, amely a számokat, a szövegeket, a képernyőt és a hibákat kezeli. Minden programsor kb. 30–40 bájttal növeli.
- Egy program kb. 1000 sor lehet. A kód és az adatok együtt kb. 50 KB-ot foglalhatnak.
- A fordítás ideje rövid programnál 2–3 másodperc, 1000 sornál kb. 40.

## Hibaüzenetek

Legfeljebb 10 hiba látszik, mindegyik a fájl nevével és a sor helyével: `kod.bas:2: a number and a text cannot be mixed`. A kettőspont utáni szám a sor helye a fájlban, alatta a teljes sor látszik a BASIC-sorszámával.

| Üzenet | Mit jelent? |
|---|---|
| `this cannot be understood here` | elírás, hiányzó jel |
| `the compiler does not know this statement` | elírt vagy nem fordítható utasítás |
| `there is no such line` | a `GOTO` vagy a `GOSUB` sora hiányzik |
| `a number and a text cannot be mixed` | számot és szöveget kevertél |
| `array without DIM, or an array without its subscript` | hiányzó `DIM` vagy zárójel |
| `this block has no end` | hiányzik a `NEXT`, a `LOOP`, az `END IF` vagy más záró sor |
| `the line numbers do not go up` | a sorok nem növekvő sorrendben állnak |
| `the program is too long` | nem fér a memóriába; bontsd részekre |

A futás közbeni hibák ugyanazok, mint a BASIC-ben, például `Variable not initialised.`, alatta a sor száma.

# Programírás: EPVI, shell és EPZ80 együtt

Három program dolgozik egymás kezére. Az **EPVI** szerkesztőben írod meg az assembly programot, az **EPBASH** shell lefordítja és elindítja, az **EPZ80** pedig lépésenként megmutatja, mi történik benne. Egyikből a másikba egyetlen paranccsal jutsz át, és mindig ugyanahhoz a sorhoz kerülsz vissza.

| Mit szeretnél? | EPVI-ben | A shellben |
|---|---|---|
| megírni a programot | | `epvi proba.asm` |
| lefordítani és elindítani | `:run` | `asm -r proba.asm` |
| lépésenként végignézni, hibát keresni | `:debug` | `epz80 proba.asm` |
| vissza a kódhoz | | az EPZ80-ban az **E** gomb |

Az `EPVI.COM`, az `EPZ80.COM` és az `EPZ80.DAT` olyan könyvtárban legyen, amely a `PATH`-ban szerepel, például a `BIN`-ben. A shell, a programok és a forrás különböző partíción is lehet. A shellt indítsd el először, abból nyisd meg az EPVI-t: a `:run` és a `:debug` a shellen keresztül működik.

## Egy példa végig

A példaprogram csillagokat rajzol, minden sorba eggyel többet. A shellben írd be:

```
epvi proba.asm
```

Az EPVI-ben az `i` gombbal kezdhetsz írni, az ESC fejezi be. A program:

```
; PROBA.ASM: csillagok, mindig eggyel tobb
        ORG  100h
start:  LD   L,1          ; ennyi csillag az elso sorban
sor:    LD   H,L
csillag:
        LD   B,"*"
        CALL kiir
        DEC  H
        JR   NZ,csillag
        LD   B,13         ; uj sor
        CALL kiir
        LD   B,10
        CALL kiir
        INC  L
        LD   A,L
        CP   6            ; ot sor utan vege
        JR   NZ,sor
        RET
; B kiirasa a kepernyore (az 1-es csatornara)
kiir:   LD   A,1
        EXOS 7
        RET
```

A megjegyzésekbe az EPVI 1.21-től ékezetes betűt is írhatsz (ALT + magánhangzó); régebbi EPVI-vel ékezet nélkül írj.

## Futtatás: `:run`

A `:run` elmenti a programot, lefordítja és elindítja. A végén a `(key)` felirat egy gombnyomásra vár, utána visszakerülsz az EPVI-be, ugyanahhoz a sorhoz. Ha a fordító hibát talál, a hibás sornál állsz meg.

![A program az EPVI-ben](kepek/kor1_epvi.png) ![:run után](kepek/kor2_run.png)

A program elején nem kell képernyőt nyitni: ha a forrás nem nyit csatornát, a gép készen adja az **1-es csatornán a képernyőt**, a **2-esen a billentyűzetet** és egy vermet. A program végét egy `RET` jelenti. Az EPZ80 ugyanígy működik, ezért ugyanaz a program mindkét helyen változtatás nélkül fut.

## Léptetés: `:debug`

A `:debug` ugyanezt a programot az EPZ80 debuggerében nyitja meg, a kurzor annál a sornál áll, ahol az EPVI-ben voltál. A sárga sor a következő utasítás, jobbra a regiszterek, középen magyarul az, hogy mi történik, alul a memória vagy a program képernyője.

![A debuggerben](kepek/kor3_debug.png) ![Az E gomb után újra az EPVI-ben](kepek/kor4_vissza.png)

| Gomb | |
|---|---|
| **F5** | egy utasítás végrehajtása |
| **F4** | egy lépés vissza |
| **F6** | egy lépés, de a CALL és az LDIR egyben |
| **F7** | futás a töréspontig vagy a végéig, ESC megállítja |
| **B** | töréspont a kurzor sorában |
| **TAB** | memória vagy a program képernyője |
| **E** | vissza az EPVI-be, az éppen végrehajtott sorhoz |
| **F1** | súgó |

Ha a debuggerből **E** helyett ESC-pel lépsz ki, akkor is oda kerülsz vissza, ahonnan jöttél.

## Több fájlból álló program: a projekt

Egy nagyobb programot érdemes több forrásfájlba írni: külön a főprogramot, a rajzolást, az adatokat. Tedd őket egy könyvtárba, és írj mellé egy `PROJECT.PRJ` nevű szövegfájlt, amelyik sorban felsorolja őket:

```
; a jatek
out=jatek.com
main.asm
rajz.asm
adat/palyak.asm
```

A fordítás úgy olvassa a fájlokat, mintha egyetlen hosszú forrás lennének, ebben a sorrendben. Ezért a címkék és a makrók közösek: a `main.asm` egyszerűen meghívhatja a `rajz.asm` alprogramjait. A program elején az első fájl áll, tehát az `ORG` és a főprogram oda kerüljön.

| A fájl sorai | |
|---|---|
| `main.asm` | egy forrásfájl, az útvonal a `PROJECT.PRJ` könyvtárához képest értendő |
| `out=jatek.com` | a kész program neve; nélküle az első fájl neve `.com` végződéssel |
| `list=jatek.lst` | fordítási lista is készül |
| `;` vagy `#` a sor elején | megjegyzés |

Legfeljebb 40 fájl lehet, egy sor legfeljebb 80 karakter. A fájlokban lehet `INCLUDE` és `INCBIN` is.

A `:run` és a `:debug` ugyanúgy működik, mint egy fájlnál, és **a projekt bármelyik fájljából** indíthatod: mindig a teljes program fordul le. A `PROJECT.PRJ` fájlt a forrás könyvtárában keresi, és ha ott nincs, eggyel feljebb. Hiba esetén az a fájl nyílik meg, amelyikben a hiba van, a hibás sornál. Ha nincs `PROJECT.PRJ`, minden úgy megy, mint egyetlen fájlnál.

A shellben a projekt könyvtárában elég ennyi:

```
asm          lefordítja a projektet
asm -r       le is futtatja
```

> BASIC-programot ugyanígy léptethetsz, abban az EPBA segít: lásd „BASIC léptetése és tanulása: EPBA” a következő fejezetben.

> A teljes leírás az EPZ80 kézikönyvében van: leckék az alapoktól a Nick és Dave chipig, a debugger minden gombja és a saját `.COM` fájl készítése.

# Programok, BASIC és az EPVI

## Programok indítása

Írd be a program nevét, vagy az `mc`-ben nyomj rajta ENTER-t. A `.com` végződés elhagyható. A shell a `PATH` változó könyvtáraiban keres, ezt a `bash.rc`-ben állíthatod be (Indítás és kilépés fejezet).

Kilépés után a shell magától visszajön: megmarad a könyvtár, a változók, az előzmények és az `mc` két panelje. Ha a programból nem lehet kilépni, nyomd meg **egyszer** a RESET gombot.

- `exec program`: indítás visszatérés nélkül.
- `BASHRET=0`: a visszatérés kikapcsolása. A shell maradó része 16 KB memória.
- 192 KB alatt alapból ki van kapcsolva, mert kellhet a hely a programnak. `BASHRET=1` bekapcsolja.

## BASIC a shellből

```
basic                    # az IS-BASIC (:basic is jó)
basic jatek.bas          # betölti és elindítja; jatek.bas is elég
less jatek.bas           # a program listája, BASIC nélkül
```

A BASIC-ből a **`:bash`** hoz vissza oda, ahonnan indultál. A RESET itt a BASIC-et indítja újra, utána is jó a `:bash`.

![BASIC-program a shellből](kepek/basic.png) ![Programlista](kepek/baslist.png)

## BASIC-program írása és futtatása az EPVI-ben

Az EPVI-ben írt programot közvetlenül futtathatod, nem kell a BASIC-et külön elindítani:

1. A shellben: `epvi prog.bas`
2. Írd meg a programot sorszámokkal, és add ki a **`:run`** parancsot. Az EPVI elmenti, és az IS-BASIC lefuttatja.
3. A BASIC-ben az **`:epvi`** visszavisz a szövegbe, ugyanahhoz a sorhoz. Javíts, és újra `:run`.
4. Ha kész vagy, a BASIC-ből a **`:bash`** visz a shellbe vagy az `mc`-be.

![A program az EPVI-ben](kepek/epvi_run.png) ![:run után az IS-BASIC-ben](kepek/basic_run.png)

> Ehhez az EPVI-t a shellből vagy az `mc`-ből kell indítani, és legalább 1.12-esnek kell lennie. Az EPSUITE csomagban lévő újabb.

Lefordítva is futtathatod, sokkal gyorsabban: lásd a *BASIC-fordító* fejezetet.

## BASIC léptetése és tanulása: EPBA

Az **EPBA** az IS-BASIC oktató- és debuggerprogramja. Leckéi az első PRINT-től a saját játékig vezetnek, a debugger pedig soronként mutatja meg, mit csinál a programod. A gép igazi IS-BASIC-je fut benne.

| Honnan | Hogyan |
|---|---|
| shell, leckék | `epba` |
| shell, egy program | `epba szorzo.bas` (TAB a `.bas` neveket kínálja) |
| EPVI | `:debug` egy `.bas` fájlban, a kurzor soránál |
| `mc` | F2, majd `d` a fájlon |

![Az EPBA debuggere](kepek/epba.png) ![Gépi kód a BASIC-programból, az EPZ80-ban](kepek/epba_kod.png)

Próbáld ki a `demo` könyvtárban:

1. `epvi kod.bas`, majd **`:debug`**: megnyílik az EPBA. Az **F5** egy sort lép, az **F4** vissza, az **F7** futtat, az **F1** a súgó. Jobbra a változók, alul a program képernyője.
2. Az **E** gomb visszavisz az EPVI-be, ugyanahhoz a sorhoz. A következő `:debug` onnan folytatja, ahol abbahagytad.
3. Állj az 50-es, `USR`-t tartalmazó sorra, és add ki újra a `:debug` parancsot. Most az **EPZ80** jön be: a BASIC már lefutott idáig, a gépi kód a program valódi adataival léptethető.
4. A kód végén az **E** az EPVI-be visz, a `:debug` pedig az EPBA-ba, ahol a BASIC a gépi kód eredményével folytatódik.

Ha a programot a shellből indítottad (`epba fájl`), kilépés után a shell jön vissza. 128 KB memória elég, a váltás ilyenkor kb. 10 másodperc.

> Az EPBA minden gombja és a leckék listája az EPBA kézikönyvében van, a három program teljes köre képekkel az EPVI kézikönyvében.

## EXDOS- és EXOS-parancsok

Kettősponttal kezdve az EXDOS és a bővítők parancsai is elérhetők: `:dir`, `:format b:`, `:help`. Az `exos szám` egy EXOS-változót ír ki, `exos szám érték` beállít.

# Képek, zene, hang

## Képek

```
pic hajo.pic             # egy kép
pic -t 5 kepek/*.pic     # vetítés, 5 másodpercenként
```

![Képnézegető](kepek/pic.png)

Ismeri az IVIEW és a VLOAD képeit, 2, 4 és 16 színben, váltottsoros módban is, valamint a Spectrum `.scr` képernyőit. Bármelyik gomb a következő, a balra nyíl az előző kép, az ESC kilép. PC-s képből a `tools/kep.py` készít EP128-as képet (20. fejezet).

## Rajzolás: `paint`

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

## Zene

```
play demo/sail.pt3       # egy szám
play -v zene/*.pt3       # több szám, színes nézettel
play -l jo.m3u           # lista, ismételve; -z: véletlen sorrendben
```

SPACE szünet, jobbra és balra a következő és az előző szám, ESC vége. A **V** gomb nézetet vált:

![Színes oszlopok, alattuk a tükörképük](kepek/play_savok.png) ![Vízből felszálló hangok](kepek/play_hangjegyek.png)

| Fájl | Mi ez | Memória |
|---|---|---|
| `.pt3`, `.psg` | ProTracker 3; a hangchip felvett regiszterei | 128 KB |
| `.ym`, `.vtx`, `.stc` | Atari ST és Spectrum zenék; Sound Tracker | 192 KB |
| `.ay` | Spectrum játékok zenéi | 256 KB |
| `.wav`, `.epa` | hangfelvétel; MP3-ból készített hang | 128 KB |
| `.m3u` | lejátszási lista, soronként egy fájlnév | |

A Spectrum hangchipje és a Dave nem egyforma, ezért néhány basszus másképp szól.

## Zeneszerkesztés: `compose`

![compose](kepek/compose.png)

`compose dal.pt3`. A `z x c v b n m` sor (német gépen `y x c v b n m`) egy oktáv, felette a félhangok; a `q w e r t y u` sor a következő oktáv. `i` hangszer, `o` akkord, `k` hangerő, `,` és `.` oktáv, `a` csend, DEL törlés.
SPACE a mintát, ENTER a zenét játssza, közben a `V` a `play` színes nézete. A zene mintákból áll (16–64 sor); `f` új hely új mintával, `p` másik minta ide, `8`, `9` másolás és lerakás, `+`, `-` hangolás, F8 visszavonás.
Szabványos ProTracker 3 fájl készül. Visszatölteni csak az ezzel készült zenét lehet. 128 KB-nál 10 minta fér el, különben 24.

## Hangfelvétel MP3-ból

MP3-at az Enterprise nem tud lejátszani, ahhoz túl lassú. Linuxon viszont átalakíthatod `.epa` fájllá, és azt a `play` lejátssza (20. fejezet). Hangfelvétel közben a gép mással nem foglalkozik: ESC a vége, a nyilak léptetnek.

# Tömörítés és lemezképek

## ZIP, TAR, GZ

```
unzip -l jatekok.zip     # mi van benne
unzip jatekok.zip -d uj  # kibontás az uj könyvtárba
zip mentes.zip *.txt kepek   # új ZIP, könyvtárral együtt
zip mentes.zip uj.txt        # már van: hozzáadja vagy kicseréli
zip -p doc mentes.zip a.txt  # a ZIP-en belül a doc könyvtárba
zip -d mentes.zip '*.bak'    # töröl a ZIP-ből
zip -f mentes.zip *.txt      # a régi helyett újat kezd
tar tf csomag.tgz        # TAR tartalma; xf: kibontás, cf: készítés
gunzip fajl.gz; zcat fajl.gz
```

A hosszú nevekből 8+3 karakteres lesz, az eredetit az `unzip -l` kiírja. Az itt készült ZIP PC-n is kibontható.

Meglévő ZIP módosításakor az új változat a régi mellett készül el (`zip0.tmp`), és csak a végén lép a helyére. Ha betelik a lemez, vagy STOP-pal megszakítod, a régi ZIP érintetlen marad. Ehhez a ZIP méretének megfelelő szabad hely kell a lemezen.

 Kb. 3 KB-ot bont ki és 2,5 KB-ot tömörít másodpercenként. Jelszavas ZIP-et nem kezel.

## Lemezképek és floppyk

```
dsk new uj.dsk 720           # üres lemezkép: 360, 720 vagy 1440 KB
dsk add uj.dsk hami.com kepek    # fájlok és könyvtárak bele
dsk rm uj.dsk hami.com       # törlés; dsk mkdir: új könyvtár; dsk free: szabad hely
unzip uj.dsk -d ki           # kibontás
dsk read a: regi.dsk         # floppy mentése képfájlba
dsk write regi.dsk a:        # képfájl a floppyra
```

![dsk](kepek/dsk.png)

> A `dsk write` a floppy teljes tartalmát felülírja, ezért kérdez. A floppy legyen megformázva (`:format a:`) és ugyanakkora, mint a kép. Csak floppyra ír, a kártya partícióira nem. Emulátorban próbáltam ki, valódi floppyval még nem.

# Számológép, táblázat, naptár, óra

## Számológép

```
echo $((12*34+5))                  # egész számok, a shellben
echo "scale=10; 22/7" | bc         # 3.1428571428
echo "2^200" | bc                  # minden jegy pontos
bc -l                              # s(x), c(x), a(x), l(x), e(x); quit a vége
```

![bc](kepek/bc.png)

A `bc`-ben saját függvényeket is írhatsz: `define f(n) { if (n<2) return 1; return n*f(n-1) }`

## Táblázatkezelő: `sheet`

A `.csv` egyszerű szöveges táblázat: soronként egy sor, a cellák között vessző, pontosvessző vagy tabulátor. A Linuxos és a windowsos táblázatkezelők is írják és olvassák. A `sheet` ilyen fájlt nyit meg, számol benne és menti. 256 KB memória kell hozzá.

```
sheet bolt.csv         # vagy az mc-ben ENTER a .csv fájlon
sheet uj.csv           # új, üres táblázat
sheet -v bolt.csv      # csak kiírja, a képletek eredményével
```

![A minta: DEMO/BOLT.CSV](kepek/sheet.png) ![Menü (SHIFT+F1)](kepek/sheet_menu.png)

A bal felső sorban a cella neve és eredeti tartalma látszik, a táblázatban az értéke. A képletek eredménye más színű.

| Billentyű | Hatás |
|---|---|
| nyilak; CTRL + nyilak; ALT + nyilak | mozgás; lapozás; a táblázat széléig |
| gépelés | új tartalom a cellába; ENTER után lefelé, TAB után jobbra lép |
| F4 | a cella javítása |
| F8, DEL, ERASE | ürítés |
| SHIFT + nyilak, vagy F3 | kijelölés |
| F5, F6 | másolás; beillesztés. Ha a beillesztés helye ki van jelölve, az egészet kitölti |
| F7 | keresés |
| F2 | mentés |
| **SHIFT+F1** | **menü**: rendezés növekvő és csökkenő sorrendbe, sor és oszlop beszúrása és törlése, oszlopszélesség, ugrás egy cellára, mentés más néven, csak az értékek mentése, elválasztójel |
| F1, SHIFT+F2 | súgó; kilépés, mentetlen változásnál kérdez |

**Képletek.** Ami `=` jellel kezdődik, azt kiszámolja, és minden változás után újraszámolja:

| Példa | Jelentés |
|---|---|
| `=B2*C2`, `=(A1+3)/2^4`, `=B2*27%` | alapműveletek, hatvány, százalék |
| `=SUM(D2:D9)` | összeg; ugyanígy `AVG` átlag, `MIN`, `MAX`, `COUNT` hány szám van |
| `=IF(B2>100;"sok";"kevés")` | feltétel: `=` `<>` `<` `>` `<=` `>=` |
| `=ROUND(D2;2)`, `=ABS(D2)`, `=INT(D2)` | kerekítés, előjel nélkül, egészrész |
| `=A2&" Ft"` | szövegek összefűzése |
| `=B2*$F$1` | a `$` miatt másoláskor ez a hivatkozás nem mozdul el |

Másoláskor, beillesztéskor, valamint sor és oszlop beszúrásakor, törlésekor a hivatkozások vele változnak. A fájlba a képlet kerül, ezért a `=SUM(D2:D9)` a PC táblázatkezelőjében is képlet marad. Ha ott csak számokat szeretnél, SHIFT+F1, `save the Values only`.

- Pontosvesszős fájlban a tizedesvessző is jó: `1,5`.
- Ha egy szám szövegként kell, kezdd aposztróffal: `'0036`.
- Hibák a cellában: `#DIV/0!` nullával osztás, `#VALUE!` szám helyett szöveg, `#CIRC!` a cella önmagától függ, `#REF!` a hivatkozott cellát törölték, `#SYNTAX!` nem érthető képlet.
- Legfeljebb 64 oszlop, 1024 sor, 600 képlet, cellánként 250 karakter. Ha egy fájl nem fér be egészben, megnézni engedi, menteni nem, így nem vész el belőle semmi.

## Naptár és óra

```
cal; cal -3; cal 12 2026; cal 2027
date                               # dátum és idő
date -s 2026-12-24                 # beállítás
date -s 18:30
```

## Teendők

```
todo add 2026-12-31 mentés         # egyszeri
todo add 12-24 ajándék             # minden évben
todo add fri locate -u             # minden pénteken
todo add tomorrow elemet venni     # today, tomorrow, +3 is jó
todo; todo -t                      # a lista; csak a mai és a lejárt
todo done 2; todo rm 1; todo clean # kész; törlés; az elkészültek ki
```

![todo](kepek/todo.png)

Ha bekapcsoláskor látni szeretnéd a mai teendőket, írd a `bash.rc`-be: `todo -t`.

## Képernyővédő és nagy óra

```
saver                              # véletlenül választott kép
saver clock                        # nagy óra dátummal
```

![clock: nagy óra](kepek/saver.png) ![analog: mutatós óra](kepek/saver_analog.png)
![stars: csillagok](kepek/saver_stars.png) ![snow: hóesés, az idővel](kepek/saver_snow.png)
![lines: vonalak](kepek/saver_lines.png) ![letters: hulló betűk](kepek/saver_letters.png)

Magától is elindul, ha 5 percig nem nyomsz meg semmit a parancssorban, az `mc`-ben, a nézőkben vagy a szerkesztőben. Bármelyik billentyűre visszajön az előző képernyő. Beállítás a `SAVER` változóval:

| | |
|---|---|
| `SAVER=10` | 10 perc után, véletlen képpel |
| `SAVER="5 snow"` | 5 perc után, mindig a hóesés |
| `SAVER=0` | soha |

192 KB memória alatt alapból ki van kapcsolva.

# Parancsfájlok írása

A parancsfájl olyan szövegfájl, amelyben egymás után parancsok állnak. Írd meg az `edit hello.sh` vagy az `epvi hello.sh` paranccsal, és futtasd a nevével: `hello`. Minták a `demo` könyvtárban vannak.

## Változók és idézőjelek

```
nev=Anna                      # az = két oldalán nincs szóköz
echo "Szia, $nev!"            # Szia, Anna!
echo 'Szia, $nev!'            # Szia, $nev!   (itt nincs behelyettesítés)
ma=$(date)                    # egy parancs kimenete
echo $((7*6))                 # 42
f=kep01.pic
echo ${f%.pic}.bak ${#f} ${f^^}    # kep01.bak 9 KEP01.PIC
```

A szóközt tartalmazó értéket mindig idézőjelben használd: `rm "$f"`.

| Kifejezés | Eredmény |
|---|---|
| `${v:-alap}` | alap, ha `v` üres |
| `${v:2:3}` | a 3. betűtől három betű |
| `${v#minta}`, `${v%minta}` | az eleje, a vége levágva |
| `${v/mit/mire}`, `${v//mit/mire}` | az első, az összes cseréje |
| `${v^^}`, `${v,,}` | nagybetűs, kisbetűs |
| `$1` ... `$9`, `$#`, `$@` | a parancsfájl paraméterei, a számuk, mind |
| `$?` | az utolsó parancs eredménye, 0 = sikerült |

## Feltételek

```
if [ -f level.txt ]; then
  echo "megvan"
elif [ -d level ]; then
  echo "az egy könyvtár"
else
  echo "nincs ilyen"
fi

[ "$1" = "" ] && echo "adj meg egy nevet"
[[ $f == *.pic ]] && pic $f

case $f in
  *.pic|*.scr) echo "kép" ;;
  *.pt3)       echo "zene" ;;
  *)           echo "más" ;;
esac
```

Fájlvizsgálatok: `-f` fájl, `-d` könyvtár, `-e` létezik, `-s` nem üres. Számok: `-eq -ne -lt -le -gt -ge`, vagy `(( a > b ))`. Szövegek: `=`, `!=`, `-z` üres, `-n` nem üres.

## Ciklusok

```
for f in *.txt; do wc -l $f; done
for i in {1..3}; do echo "$i. sor"; done
for ((i=0; i<10; i++)); do echo $i; done

n=5
while ((n > 0)); do printf '%s ' $n; ((n--)); done    # 5 4 3 2 1

while read -r nev kor varos; do
  echo "$nev $varos városban lakik"
done < nevek.txt
```

A `break` kilép a ciklusból, a `continue` a következő körre ugrik.

## Függvények

```
koszon() {
  local n=${1:-ismeretlen}
  echo "Szia, $n!"
}
koszon Anna                   # Szia, Anna!
koszon                        # Szia, ismeretlen!
```

## Tömbök

```
t=(alma körte szilva)
echo ${t[1]} ${#t[@]}         # körte 3
t+=(barack)

declare -A ar                 # szöveges index
ar[alma]=450; ar[korte]=620
for k in "${!ar[@]}"; do echo "$k: ${ar[$k]} Ft"; done
```

![Tömbök](kepek/tomb.png) ![awk, select, trap](kepek/awk.png)

## Átirányítás és csövek

| Írásmód | Jelentés |
|---|---|
| `parancs > fajl` | a kimenet fájlba, felülírva |
| `parancs >> fajl` | a fájl végére |
| `parancs < fajl` | a bemenet fájlból |
| `parancs 2> hiba.txt` | a hibaüzenetek fájlba |
| `a \| b` | az `a` kimenete a `b` bemenete |
| `cat << VEGE` | a szöveg a `VEGE` sorig |
| `a && b`, `a \|\| b` | `b` csak siker, illetve csak hiba esetén |

## Menü és billentyűk

```
select v in "Játékok" "Fájlok" "Kilépés"; do
  case $REPLY in
    1) games ;;
    2) mc ;;
    3) break ;;
  esac
done

read -r -p "Név: " nev
trap 'echo megszakítva; exit' INT      # a STOP kezelése
```

## Hibakeresés

- `set -x` minden parancsot kiír, mielőtt végrehajtja; `set +x` kikapcsolja.
- `set -e` az első hibánál leáll, `set -u` a be nem állított változót hibának veszi.
- Hiba után a parancsfájl a következő sorral folytatódik, szintaktikai hibánál leáll.

# Beállítások

## bash.rc

A `bash.rc` a `BASH.COM` mellett van, és a shell minden indulásakor lefut. Ide valók az aliasok, függvények és változók. A `#` utáni rész megjegyzés; a gépen ez £, a SHIFT+3 írja. A csomagban lévő `bash.rc`-ben több sor ilyen, ezek akkor lépnek életbe, ha a sor elejéről törlöd a `#`-ot.

![A csomagban lévő bash.rc](kepek/bashrc.png)

Egy másik példa:

```
alias l='ls -l'
alias rm=trash
EDITOR=mcedit            # az mc F4 az mcedit-et nyissa meg
VIEWER=less              # az mc F3 a less-t nyissa meg
LANG=EN                  # a man oldalak angolul
SAVER="10 clock"         # képernyővédő 10 perc után
todo -t                  # a mai teendők
mc                       # rögtön az mc induljon
```

## Változók

| Változó | Jelentés | Alapérték |
|---|---|---|
| `PATH` | hol keresi a programokat, `;` választja el | `.` (a többit a `bash.rc` `PATH` sora adja) |
| `HOME` | a `cd` és a `~` könyvtára | ahol a `BASH.COM` van |
| `PS1` | a prompt; `\w` a könyvtár, `\t` az idő | |
| `EDITOR` | az `mc` F4 szerkesztője | `epvi`, 192 KB alatt `edit` |
| `VIEWER` | az `mc` F3 nézője: `mcview`, `less` vagy bármilyen parancs | `mcview` |
| `LANG` | a `man` oldalak nyelve: `HU` vagy `EN` | nincs beállítva, magyar |
| `SAVER` | a képernyővédő percei és képe | `5`, 192 KB alatt `0` |
| `BASRUN` | `basc`: az EPVI `:run` parancsa lefordítva futtatja a `.bas` fájlt | nincs beállítva |
| `JOY` | `0`: a külső botkormány kikapcsolva | nincs beállítva |
| `BASHRET` | visszatérés a programokból, 0 vagy 1 | a memória szerint |
| `HISTFILE` | az előzmények fájlja, üresen nincs mentés | `bash.his` |
| `TODO` | a teendők fájlja | `todo.txt` a shell mellett |

## Az mc saját menüje: mc.mnu

A sor elején egy betű és a cím, alatta behúzva a parancsok:

```
w  Sorok, szavak száma
	wc %s
b  Másolat a másik panelre
	cp -v %s %D
```

| Jel | Jelentés |
|---|---|
| `%f`, `%F` | az aktuális fájl itt, a másik panelen |
| `%d`, `%D` | ez a könyvtár, a másik panelé |
| `%s` | a kijelöltek, vagy ha nincs, az aktuális |
| `%t` | csak a kijelöltek |
| `%%` | egy `%` jel |

## Melyik fájlt mi nyissa meg: mc.ext

```
txt doc : edit %f
pas : epvi %f
F3 com ext sys rom : xxd %f | less
```

Az első két sor az ENTER-re, az `F3` kezdetű az F3 gombra szól. Ami itt áll, az erősebb a beépítettnél.

## A shell saját fájljai

| Fájl | Mi van benne |
|---|---|
| `bash.his` | előzmények |
| `games.lst`, `games.usr`, `games.fav`, `games.rec` | a játéklista, a saját adataid, a kedvencek, az utoljára indítottak |
| `locate.db` | a kártya fájljainak listája |
| `mcedit.ini`, `mcedit.mac`, `mcedit.pos`, `mcedit.clp` | az `mcedit` beállításai, makrói, a kurzor helye a legutóbbi fájlokban, a vágólap |
| `mc.ini`, `mc.hot`, `mc.col` | az `mc` beállításai, a gyorslista, a fájlok színei |
| `todo.txt` | teendők |
| `/trash` könyvtár | a kuka, meghajtónként |

# Eszközök a PC-n

A forrás `tools` mappájában vannak, Linuxon futnak, Python kell hozzájuk.

## Képek: kep.py

Manjaro: `sudo pacman -S python-pillow python-numpy`

```
tools/kep.py foto.jpg                  # 16 szín soronként, fotókhoz
tools/kep.py -m 4 rajz.png             # 4 szín, kétszer finomabb, rajzhoz
tools/kep.py -f -o /a/kartya/kepek *.jpg   # a képernyőt kitöltve
```

## Hang: hang.py

Manjaro: `sudo pacman -S ffmpeg python`

```
tools/hang.py dal.mp3                  # dal.epa, percenként kb. 330 KB
tools/hang.py -r 8000 dal.mp3          # kisebb és tompább
tools/hang.py -s 60 -t 30 dal.mp3      # 30 másodperc, az első perc után
tools/hang.py -w elo.wav dal.mp3       # előbb a PC-n meghallgatható
```

1,6 MB memóriával kb. 4 perc fér be egyszerre, a hosszabbat részletekben játssza, közte rövid szünettel.

## Lemezkép készítése: mkdisk.sh

```
./mkdisk.sh JATEK.COM ~/jatekok/hami        # fájlok a /bin-be, mappák a gyökérbe
SIZE=720 ./mkdisk.sh                        # 720 KB-os lemez: build/epbash720.img
```

Minden alkalommal új lemezképet készít. Részletesen, emulátoros példával a 2. fejezetben.

# Német Enterprise 128

A német gép abban más, hogy az EXOS mellett egy német bővítő ROM (BRD) is van benne: ez adja a német betűkészletet és a német billentyűzetet. Az EPBASH ugyanaz a program mindkét gépre, nem kell külön változat, és nem kell beállítani semmit. A telepítés is ugyanaz (2. fejezet).

![EPBASH a német gépen: a zárójelek és a csövek a saját alakjukkal](kepek/nemet.png)

## Melyik ROM-okkal próbáltuk

| EXOS | Német ROM | Memória |
|---|---|---|
| 2.1 (az eredeti német gép) | BRD | 128 KB, 256 KB, 1,6 MB |
| 2.3 | BRD | 256 KB, 640 KB |
| 2.4, német változat | BRD | 640 KB, 1,6 MB |

A próbák emulátorban készültek, valódi német gépen még nem. Az 1.16.1-es vagy újabb EPBASH kell hozzá, az EPVI-ből az 1.19.2-es, az EPZ80-ból az 1.6.1-es. A régebbi EPBASH-ban a `basic` parancs után lefagyott a német IS-BASIC.

## Hol vannak a jelek?

A német betűkészletben a `[ ] { } \ | ~ @` jelek kódján Ä, Ü, ä, ü, Ö, ö, ß és § van. Ezek a shellben mindennap kellenek, ezért az EPBASH a saját alakjukkal rajzolja őket. Begépelni azzal a billentyűvel lehet, amelyikre a német betű van írva:

| Jel | Német billentyű | Jel | Német billentyű |
|---|---|---|---|
| `{` | ä | `[` | SHIFT + ä |
| `}` | ü | `]` | SHIFT + ü |
| `\|` | ö | `\` | SHIFT + ö |
| `~` | ß | `@` | SHIFT + 3 (§) |

Példa: a `ls | grep sh` csövéhez az ö-t nyomd meg, az `echo ${nev}` kapcsos zárójeleihez az ä-t és az ü-t.

A többi jel ott van, ahová a billentyűre írták:

| Jel | Német billentyű | Jel | Német billentyű |
|---|---|---|---|
| `/` | SHIFT + 7 | `&` | SHIFT + 6 |
| `"` | SHIFT + 2 | `$` | SHIFT + 4 |
| `(` | SHIFT + 8 | `)` | SHIFT + 9 |
| `=` | SHIFT + 0 | `?` | SHIFT + ß |
| `+` | + | `*` | SHIFT + + |
| `#` | # | `^` | SHIFT + # |
| `>` | < > | `<` | SHIFT + < > |
| `-` | - | `_` | SHIFT + - |
| `;` | SHIFT + , | `:` | SHIFT + . |
| `'` | ´ (a ß mellett) | `` ` `` | SHIFT + ´ |

## Z, Y és a CTRL

- A **Z** és az **Y** a feliratuk szerint működik, CTRL-lel is: a CTRL+Y az Y feliratú billentyű.
- **Az `mc` gyorslistája** (CTRL+\) a német gépen CTRL és a `< >` billentyű együtt. Az ESC, majd `\` (SHIFT + ö) ugyanezt nyitja meg.
- **A `compose` zongorája** a billentyűk helyét nézi, nem a feliratát. Az alsó sor ezért `y x c v b n m`, a felső `q w e r t z u`. A képernyőn is így látszik.

## Ékezetes és német betűk

- Az ALT + magánhangzó a német gépen is a magyar ékezetes betűket adja, köztük az ö-t és az ü-t (5. fejezet). Az ä, ö, ü feliratú billentyűk maguk nem betűt, hanem a fenti jeleket írják.
- Az UTF-8 kódolású szövegben az ä és a ß helyén `?` látszik, az angol gépen is. A fájl tartalma ettől nem változik.
- A német gép saját programjaival írt szövegben az umlautos betűk kódja ugyanaz, mint a zárójeleké, ezért az EPBASH-ban zárójelként látszanak: a `f}r` a német programban „für”. Ezek a fájlok sem változnak meg.

## Az IS-BASIC

A `basic` parancs a német IS-BASIC-et indítja, a `:bash` onnan is visszahoz (14. fejezet). A BASIC-ben a német betűkészlet látszik: amit a shell `\` jelnek mutat, az ott Ö.

# A gép vizsgálata

Öt parancs mutatja meg, mi van a gépben, mennyire gyors, és minden része működik-e. Egyik sem ír a lemezre.

| Parancs | Mire való |
|---|---|
| `sysinfo` | a gép adatai egy képernyőn |
| `top` | élő kép a memóriáról és a processzorról |
| `memtest` | hibás memória keresése |
| `bench` | sebességmérés |
| `keytest` | billentyűk és botkormányok próbája |

## Minden egy helyen: EPDIAG

Az **EPDIAG** önálló, teljes képernyős diagnosztikai program. Nem része a shellnek: az EPSUITE csomag telepíti, vagy másold az `EPDIAG.COM`-ot a `BIN` könyvtárba. Indítása: `epdiag`. Az **ESC** hoz vissza a shellbe, 128 KB memóriánál is.

![EPDIAG: a gép egy pillantásra](kepek/epdiag.png) ![EPDIAG: memóriatérkép](kepek/epdiag_mem.png)

| Gomb | Nézet |
|---|---|
| F1 | a legfontosabb adatok |
| F2 | memóriatérkép; ENTER: a szegmens bájtjai |
| F3 | EXOS: ROM-ok, eszközök, változók; TAB vált |
| F4 | meghajtók; ENTER: megnézi és megméri |
| F5 | chipek és portok; TAB: bővítőkártyák |
| F6 | sebességmérés |
| F7 | RAM-, billentyűzet-, botkormány-, kép- és hangteszt |
| F8 | export szövegfájlba (`EPDIAG.TXT`) |

**Minden egy paranccsal fájlba:** `epdiag gepem.txt` a felület nélkül lefuttatja a méréseket és a teszteket, és az összes adattal együtt a megadott fájlba írja. EPDIAG 1.2 vagy újabb kell hozzá. A név legfeljebb 8 betű, pont és 3 betű.

A nyilak lapoznak a nézetek között, az **L** a nyelvet váltja. Tartósan az `EPDIAG.CFG` állítja: `LANG=HU` vagy `LANG=EN`. Lemezre csak az F8 ír. A részletek az EPDIAG kézikönyvében vannak.

A következő parancsok a shellbe vannak beépítve. Akkor jók, ha gyors válasz kell, vagy ha az eredményt csőbe vagy fájlba küldöd.

## A gép adatai: `sysinfo`

![sysinfo és memtest 1,6 MB memóriával, SD-kártyával](kepek/sysinfo.png)

A **ROM** sorban minden bővítő szerepel, amit az EXOS elindít: elöl a szegmens száma hexában, utána a neve és a verziója, ahogyan a ROM saját magát nevezi. A **Drives** a partíciók nevét, méretét és szabad helyét adja. A floppymeghajtókat csak felsorolja, nem indítja el őket.

Ha segítséget kérsz valakitől, a `sysinfo > gepem.txt` fájlba menti az egészet.

## Mi van a memóriában: `top`

![top az mc-ből indítva](kepek/top.png)

Az Enterprise 128-on egyszerre egy program fut, ezért a lista nem a futó programokat, hanem a shell betöltött részeit mutatja.

> **A PID itt nem folyamatazonosító.** A Linuxon minden futó programnak saját PID-je van. Az EXOS nem kezel folyamatokat, így ilyen szám az Enterprise 128-on nem létezik. A `top` PID oszlopa az EPBASH saját sorszáma: a shell több mint 50 részből áll, ezek a lemezről töltődnek be, amikor kellenek, és a PID azt mondja meg, hányadik rész van a sorban. A 9-es például mindig az `mc` paneljei. Az oszlop csak azért kapta ezt a nevet, hogy a lista a linuxos `top`-ra hasonlítson. Ugyanígy a `k` sem folyamatot állít le, hanem egy részt dob ki a memóriából.

| Sor vagy oszlop | Jelentése |
|---|---|
| `Tasks` | a shell részeiből hány van a memóriában, hány fájl van nyitva, melyik EXOS-csatornák élnek |
| `%Cpu` | mennyit dolgozik a `top`, mennyit visznek el a megszakítások (óra, billentyűzet, képernyő), és mennyi marad szabadon |
| `KB Mem` | a gép teljes, szabad és foglalt memóriája |
| `Heap` | a változóknak, soroknak jutó hely |
| `PID` | a shell részének sorszáma, nem folyamatazonosító |
| `SEG` | melyik memóriaszegmensben van (hexában) |
| `S` | `R` most fut, `S` nemrég kellett, `I` régen kellett, ezt dobja el legelőször, ha kevés a memória |
| `COMMAND` | a rész feladata és a benne lévő parancsok |

| Billentyű | Mit csinál |
|---|---|
| `q`, ESC | kilépés |
| SPACE | azonnali frissítés |
| `s` | rendezés méret vagy szám szerint |
| `d` | hány másodpercenként frissüljön |
| `k` | egy rész eldobása a memóriából: írd be a számát a PID oszlopból. Ha újra kell, a lemezről visszajön. |
| fel, le | görgetés, ha nem fér ki a lista |

Csőben is használható: `top -b | grep free`. A `top -n 5 -d 10` tízmásodpercenként ötször mér.

## Hibás memória keresése: `memtest`

A szabad memóriát mintákkal írja tele, majd visszaolvassa. A használt részeket (a shellt, a képernyőt, az EXOS-t) bájtonként próbálja ki, és mindegyiket azonnal visszaírja, ezért semmi nem vész el. Közben a kép rövid időre megvillanhat.

512 KB kb. 20 másodperc, 1,6 MB kb. egy perc. Ha hibát talál, kiírja a szegmenst, a helyet és a rossz biteket:

```
FAULT  segment A7, offset 12C0, wrong bits 04h
```

A szegmens megmutatja, melyik memóriabővítő hibás, a rossz bit pedig azt, melyik memóriachip vagy adatvezeték. Melegedéstől függő hibához futtasd többször: `memtest -n 20`. A STOP bármikor leállítja.

Az `mc`-ből indítva egy-két szegmens kimaradhat, mert azokat az `mc` tartja fenn. A parancssorból a teljes memóriát végignézi.

## Milyen gyors a gép: `bench`

![bench SD-kártyáról](kepek/bench.png)

| Sor | Jelentése |
|---|---|
| `Z80` | a processzor tényleges sebessége. Régebbi EXOS-szal (2.0, 2.1) 3,6 MHz látszik 4 helyett, mert az EXOS lassabb memóriaelérést állít be. |
| `Sieve` | prímszámok keresése, ismert próbaprogram: minél kevesebb, annál jobb |
| `Taken by the interrupts` | amit az EXOS órája és billentyűzete elvisz |
| `Copying` | másolás a rendes és a lassabb videomemóriában |
| `Text with scrolling` | szövegkiírás görgetéssel |
| `Reading` | olvasás a lemezről, alapból a `BASH.MAN` fájllal |

Másik meghajtót egy rajta lévő fájllal mérhetsz: `bench a:/nagy.zip`. A mérés nagyjából egy percig tart.

## Billentyűk és botkormány: `keytest`

![keytest: sárga, ami már működött](kepek/keytest.png)

Nyomd végig a billentyűket: a lenyomott világít, a már kipróbált sárga marad. Alul a két külső botkormány irányai és gombjai látszanak. A gép beépített botkormánya ugyanaz, mint a nyilak.

A HOLD megállítja a gépet, ezért kétszer kell megnyomni. Kilépéshez tartsd lenyomva az ESC-et kb. 2 másodpercig. Utána kiírja, melyik billentyű maradt ki. Német gépen a feliratok az angol billentyűzetét követik, a helyük azonos.

# Ha baj van

| Jelenség | Mit tegyél |
|---|---|
| Bekapcsoláskor a BASIC jön, nem a shell | Az `EXDOS.INI` valószínűleg nem az induló meghajtón van. Az induló meghajtó az, amelyiket a BASIC-ben a `:dir` kilistázza. Addig: `load "bash.com"`. |
| `command not found` | Elírás, vagy a program nincs a `PATH` könyvtáraiban. Nézd meg: `echo $PATH`, és ha kell, javítsd a `bash.rc` `PATH` sorát. Az aktuális könyvtárból: `./nev`. |
| Egy játék nem indul el | A `games`-ben F2, vagy `exec jatek`: visszatérés nélkül több memória marad. |
| Az emulátorban F10-re megáll minden | Az F10 az ep128emu szünete. Még egy F10-re folytatja. Kilépni az `mc`-ből és az `mcedit`-ből **SHIFT+F2**-vel lehet, vagy ESC, majd `0`. |
| Egy programból nem lehet kilépni | Egy RESET visszahoz a shellbe. Kétszer gyorsan: teljes újraindítás. |
| `:bash` a BASIC-ben ismeretlen parancs | Kikapcsolás óta még nem futott a shell, vagy `BASHRET=0` van beállítva. `load "bash.com"`. |
| `out of memory` | Egy sor vagy változó legfeljebb kb. 2,5 KB lehet, 128 KB-os gépen kb. 2 KB; ha a szkriptben más nagy változók is vannak, kevesebb. Nagy fájlt csővel dolgozz fel, ne változóban. |
| `man` nem talál semmit | A `BASH.MAN` (és az angolhoz a `BASHEN.MAN`) legyen a `BASH.COM` mellett, ugyanabból a kiadásból. |
| Üres a játékok címe | A `GAMES.DAT` hiányzik a `BASH.COM` mellől, vagy a fájlnév nem ismerhető fel. F4-gyel beírhatod. |
| A `locate` nem talál egy új fájlt | `locate -u` frissíti a listát. |
| Rossz a dátum | `date -s 2026-12-24`, majd `date -s 18:30`. |
| Gyanús, hogy a gép hibás | `memtest` a memóriát, `keytest` a billentyűzetet, `check` a kártyát ellenőrzi (22. fejezet). |
| Zavar a képernyővédő | `SAVER=0` a `bash.rc`-ben. |
| „The file is open” | A shell éppen írja ezt a fájlt (például `exec 3>fájl` után), vagy ez a futó `BASH.COM`, és kevés a memória. Zárd le (`exec 3>&-`), vagy cseréld a fájlt a PC-n. |
| Furcsa fájlnevek, elveszett fájlok | `check` megmutatja a kártya hibáit. |

## 128 KB-os gépen

Az `mcedit`, a `sheet` és a `basc` kivételével minden parancs működik, de a program részeit menet közben a lemezről tölti, ezért a `BASH.COM` lemeze maradjon a meghajtóban. A programokból alapból nem tér vissza, nagy fájlt nem tud rendezni, és néhány zenéhez, képhez nincs elég memória; erről üzenetet ír.

Az `epz80` leckéi csak akkor férnek el, ha a bekapcsolás óta még nem volt olyan program, amelyből a shell visszatért (például egy fájllal indított `epvi`). Különben a shell kiírja, hogy előbb kétszer RESET kell. Fájllal (`epz80 program.asm`) mindig elindul.

## Eltérések a Linuxos bash-től

- Nincs párhuzamos futás: a cső tagjai egymás után futnak, a `&` nem küld háttérbe, nincs `jobs` és `fg`.
- A változók és függvények együtt kb. 10 KB-ban férnek el, a függvények legfeljebb 20 szint mélyen hívhatják egymást.
- A számok 32 bitesek.
- A `--` után jövő, kötőjellel kezdődő fájlnév `./-nev` alakban jelenik meg.
- Nincs `<(parancs)`.
- Sebesség: egy ciklus egy köre 4 MHz-en kb. 0,04 másodperc, 2000 sor rendezése kb. egy perc.

# Változások verziónként

A legfrissebb változat van elöl. Az újdonságok használatát a korábbi fejezetek írják le.

@changes

# A. függelék: minden parancs és téma

Ugyanez olvasható a gépen a `man` paranccsal, `LANG=EN` beállítással angolul. Szögletes zárójelben az elhagyható részek állnak.

@man
