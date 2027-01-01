# Az EPBASH 1.33.4 újdonságai

- **Harmadik, célzott próba** az előző két körben átírt részeken, főleg 128 KB-on, több ezer véletlen parancssorral az igazi `bash`-hez hasonlítva. Csak javítások vannak benne, a legtöbb hiba régi volt:
- **Függvények és aliasok:** a külön indított parancsfájlban (`sh fájl`), a `( ... )` és a `$( ... )` belsejében megadott függvény megmaradt a hívó shellben is, és felülírhatta vagy törölhette az ottani azonos nevűt. Most a végén minden visszaáll.
- **`command` és `builtin`:** ha a velük indított parancs függvényt adott meg (például `command . fájl`), vagy hibával állt le, a shell összes többi függvénye elveszett. Kijavítva.
- **`sed`:** az `s/mit/mire/12` a tizenkettedik helyett a második előfordulást cserélte; az `/a/,+2` és az `5,9` alakú tartomány eggyel több vagy kevesebb sorra vonatkozott, ha közben az `n` vagy az `N` sort lépett.
- **`printf` és `echo -e`:** a `\0` és a `\x00` bájt kimaradt a kimenetből, így bináris fájlt nem lehetett velük írni. Most kiírják.
- **`[ a -ef b ]`** ugyanazt a fájlt más úton megadva (`f` és `./f`) nem ismerte fel.
- **Előzmények:** ha a `bash.his` végéről hiányzott a sorvége, 256 KB-tól az utolsó sor összeragadt a következő paranccsal (az 1.33.2 óta).
- **Apróságok:** a `BASH_REMATCH` sikertelen `=~` után üres; a `getopts` a végén törli az `OPTARG` változót; a `${tömb[@]: -2}` hézagos tömbnél is a `bash` szerint számol; az `uniq` ismeretlen kapcsolóra a használatát írja ki, nem hagyja figyelmen kívül.

## Az 1.33.3 újdonságai

- **`asm` és az EPVI `:run` parancsa:** az `asm`-mal készült program indulásakor egy rossz pillanatban érkező megszakítás elronthatta a program végén a visszatérést: a gomb megnyomása után fekete maradt a képernyő. Ritka hiba volt, az 1.30.1 óta. Kijavítva; a korábban lefordított programokat fordítsd újra.

## Az 1.33.2 újdonságai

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

## Az 1.33.1 újdonságai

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

## Az 1.33 újdonságai

- **`epsuite --all-versions` csak szöveget ír ki:** a telepített programok verziója és helye rögtön a prompt alatt jelenik meg, az EPSUITE felülete nem indul el. A shell minden partíciót végignéz, és minden megtalált példányhoz ír egy sort. A kimenet fájlba vagy csőbe is irányítható. Ez is addig működik, amíg az `epsuite` mappa a kártyán van.

## Az 1.32.2 újdonságai

- Javítás: EXOS 2.0-s gépen (az első gépek ROM-ja) a shell az IS-BASIC-ből vagy az `EXDOS.INI`-ből indítva kiírta a promptot, de nem fogadott billentyűt. A hibát az indulás 1.30.3-ban bekerült védelme okozta. EXOS 2.1-től minden jól működött, ott nincs változás.

## Az 1.32.1 újdonságai

- **Indulási próba az EPSUITE-hoz:** az EPSUITE telepítője a telepítés után meg tudja nézni, hogy a shell elindul-e. A próba alatt a shell elindul, kiszámol valamit, jelzi, hogy minden rendben, és magától visszaadja a vezérlést a telepítőnek. A kártyára nem ír semmit, és a `bash.rc` parancsai (például egy `mc` sor) ilyenkor nem futnak le.

## Az 1.32 újdonságai

- **Verziószám `-v` és `--version` kapcsolóval:** az `epvi -v`, `epz80 -v`, `epba -v`, `epdiag -v`, `epsuite -v` és `bash -v` (vagy `epbash -v`) egy sorban kiírja a verziószámot, és rögtön a prompt következik. A shell a számot a program fájljából olvassa ki, magát a programot nem indítja el. Ezért 128 KB-on, csőben és `$(epvi -v)` alakban is működik, a már telepített régebbi verziókkal is.
- **`epsuite --all-versions`** a neve annak, ami az 1.31-ben `epsuite ver` volt: kiírja, melyik programból milyen verzió melyik partíción van (EPSUITE 1.14-től). Más szóra az `epsuite` a rövid használatát írja ki.

## Az 1.31 újdonságai

- **A programok helyét a `bash.rc` adja meg.** A `BIN` könyvtár eddig a shellbe volt építve, most a `bash.rc` `PATH` sora mondja meg, hol keressen: `PATH=".;q:/bin;q:/epsuite"`. A `help` is ezek szerint sorolja fel a telepített programokat.
- **Frissítéskor fontos:** ha a régi `bash.rc`-dben nincs `PATH` sor, az EPSUITE telepítője (1.14-től) beírja. Kézi frissítésnél neked kell, a shell induláskor kiírja a pontos sort.
- Ha egy könyvtár nincs meg a kártyán (például letakarítottad az `epsuite` mappát), a shell kihagyja a `PATH`-ból.
- Az `epsuite ver` átadja a szót az EPSUITE-nak, amely kiírja a telepített verziókat (EPSUITE 1.14 kell hozzá). Az `epsuite` magában a telepítőt indítja.
- Javítás: a 720 KB-os lemezképről az 1.30.4-ben hiányzott a `man` parancs.

## Az 1.30.4 újdonságai

- **`mc`, meghajtóváltás (CTRL+L):** a listában elég leütni a meghajtó betűjelét, például `f`, és a panel azonnal átvált. Eddig a rövid leütés többnyire elveszett, amíg a lista a partíciók szabad helyét számolta. A lista alatt most egy sor is emlékeztet erre.
- Javítás: ha ESC-kel zártad be a listát, a felirata ott maradt a parancssor helyén.

## Az 1.30.3 újdonságai

Hibajavító kiadás.

- **A shell indulása is védett:** amikor az IS-BASIC vagy az `EXDOS.INI` tölti be a `BASH.COM`-ot, ugyanaz a ritka EXOS-hiba lefagyaszthatta a gépet, mint a programok indításakor (1.30.1, 1.30.2). A fájl elején most egy kis rész a betöltés kényes pillanatára leállítja a megszakításokat, aztán kiveszi magát a memóriából. Az emulátorban sűrű megszakításokkal terhelve a régi shell 156 indulásból 12-szer lefagyott, az új egyszer sem. A szabad memória ugyanannyi, mint eddig.

## Az 1.30.2 újdonságai

Hibajavító kiadás.

- **Programok indítása SD-kártyáról 128 KB-os gépen is javítva:** az 1.30.1 javítása csak akkor hatott, ha a shell visszatérő része a memóriában volt. Ha nincs ott (128 KB-os gépen, vagy `BASHRET=0` beállítással), a shell mostantól maga olvassa be a programot, nem az EXOS betöltőjével. Ez nem foglal plusz memóriát, `BASHRET=1` sem kell hozzá. Az emulátorban sűrű megszakításokkal terhelve a régi shell 100 indításból 7-szer lefagyott, az új egyszer sem.
- A programok saját vermet kapnak induláskor. Eddig az EXOS vermével indultak, és ha az első néhány utasítás alatt jött megszakítás, a gép lefagyhatott.
- IS-BASIC-ből indított programoknál és hajlékonylemeznél minden a régi.

## Az 1.30.1 újdonságai

Hibajavító kiadás.

- **Programok indítása SD-kártyáról:** ha a shell egy programot indított, a gép néha fekete képernyővel lefagyott. Hogy milyen gyakran, az azon múlt, hol vannak a fájlok a kártyán: az emulátorban egy ilyen kártyán az EPBA 210 indításából 38 nem sikerült, a javítás után ugyanott 328-ból mind. Az EXOS betöltője rosszul tűri, ha közben megszakítás érkezik; a shell mostantól leállítja a megszakításokat a betöltés idejére, és a program első utasítása előtt engedi vissza. A programokhoz nem kell nyúlni. (A visszatérésnél ugyanezt az 1.28.1 javította.)
- 128 KB memóriával csak akkor hat, ha a shell visszatérő része a memóriában van (`BASHRET=1`). IS-BASIC-ből indított programoknál, hajlékonylemeznél minden a régi.

## Az 1.30 újdonságai

- **A shell bárhonnan indítható, bármelyik partíción van.** Eddig a saját fájljait az induláskor aktuális könyvtárban kereste. Most a `BASH.COM` helyét keresi meg, és minden fájlját mellette olvassa és írja: `BASH.RC`, `BASH.HIS`, `BASH.MAN`, `BASHEN.MAN`, `GAMES.DAT`, `MC.MNU`, `MC.EXT`, `MC.INI`, `TODO.TXT` és a többi. Ha például minden a `Q:` partíción van, az `F:`-en állva a `load "q:\bash.com"` is elindítja, és az aktuális könyvtár az `F:`-en marad.
- A `PATH` és a `HOME` is ehhez igazodik: a `Q:\BIN` programjai (EPVI, EPZ80, EPBA, EPDIAG) minden meghajtóról és könyvtárból a nevükkel indulnak.
- Ha a kártyán több `BASH.COM` van, például egy régi az `F:`-en, a shell csak a saját változatát fogadja el. A régi helyen maradt `BASH.RC` és `MC.MNU` nem zavar.
- Az `EXDOS.INI` helye nem változott: az első partíció gyökere. Elég bele egy sor: `LOAD Q:\BASH.COM`.
- **Hiányzó mappa:** ha a `mcedit`, az `edit`, a `paint`, a `compose`, a `sheet`, illetve az `asm`, a `basc` és a `dasm` `-o` kapcsolója olyan könyvtárba írna, ami nincs, megkérdezi, hogy létrehozza-e. Több szint is lehet, például `mcedit q:/uj/szoveg/a.txt`. Az útvonal nélküli név továbbra is az aktuális könyvtárat jelenti.
- Az `mc.mnu` és az `mc.ext` egy alkönyvtárban most is felülbírálja a közöset, a meghajtók gyökerében lévőt viszont csak akkor olvassa, ha ott van a shell is.

## Az 1.29 újdonságai

- **Angol `man` oldalak:** mind a 113 oldalnak van angol változata is. A `LANG=EN` sor a `bash.rc`-ben az angolra vált, a `LANG=HU` vissza a magyarra; a parancssorba írva is azonnal hat. Alapból minden magyar marad. A parancsok üzenetei (például a `command not found`) az igazi bash-hez hasonlóan angolul vannak, ezt a beállítás nem változtatja meg.
- Az angol oldalak új fájlban vannak: `BASHEN.MAN`, a `BASH.COM` mellett a helye. Ha hiányzik, a magyar oldal jelenik meg. A 720 KB-os lemezképen nem fér el, ott csak a magyar van.
- Az általános témáknak angol nevük is van (`man variables`, `man loops`, `man quoting`), az angol oldalakat a magyar nevükön is meg lehet nyitni.

## Az 1.28.1 újdonságai

Hibajavító kiadás.

- **Visszatérés a shellbe:** ha egy program (például az EPBA) után SD-kártyáról jött vissza a shell, a gép néha fekete képernyővel lefagyott, az EPSUITE-tal telepített kártyán az emulátorban kb. minden huszadik alkalommal. Az EXOS betöltője rosszul tűri, ha közben megszakítás érkezik. A shell mostantól megszakítás nélkül töltődik vissza: a javítás előtt 253 visszatérésből 16, utána 268-ból egy sem fagyott le. Hajlékonylemeznél minden maradt a régiben, mert ott a motorhoz kell a megszakítás.
- A `man top` leírja, hogy a PID a shell egy részének a sorszáma, nem folyamatazonosító.

## Az 1.28 újdonságai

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

## Az 1.27.1 újdonságai

Hibajavító kiadás.

- **A `basc` pontosabban követi az IS-BASIC-et.** Több száz véletlen programot futtattam az eredeti BASIC-ben és lefordítva is, ezek a hibák derültek ki, és mind javítva vannak:
  - `<` és `>` két szöveg között: az IS-BASIC-ben a hosszabb szöveg a nagyobb, és csak az egyforma hosszúak számítanak betűrendben. A lefordított program eddig mindig betűrendben hasonlított. A `SELECT CASE` szöveggel ugyanígy.
  - `HEX$`: több szám vesszővel elválasztva, hibás jegynél hibaüzenet.
  - Egymásba ágyazott `WHEN … USE` blokkok, `EXIT HANDLER`, hiba a hibakezelőben, `GOTO` a blokkból, `STOP` a blokkban, `CONTINUE` a `SELECT CASE` sorában történt hiba után.
  - `EXLINE` és a hibaüzenet ritkán rossz sorszámot adott, ha a változónak még nem volt értéke.
  - `PRINT USING`: a `%` és `*` jeles mezők, a negatív számok kerekítése, és az 1-nél kisebb számok (a .5 helyett 5.5 jelent meg).
- **128 KB memóriánál** az EPVI `:run` parancsa egy `.asm` fájlra az 1.27-ben „out of memory” üzenettel a BASIC-be lépett ki. Most újra működik.
- 128 KB-nál, `BASRUN=basc` mellett a `:run` egy `.bas` fájlra szó nélkül visszatért az EPVI-be. Most kiírja, hogy kevés hozzá a memória.
- **Indulás:** az EXOS egy program indítása közben is enged megszakítást, és ez ritkán megakasztja a gépet, bármelyik programnál. Az EPBASH a rossz állapot egy részét most helyreállítja, így ritkábban áll meg.

## Az 1.27 újdonságai

- **Új parancs: `basc`, BASIC-fordító.** Egy IS-BASIC programból önálló, gyors `.COM` programot készít, amely a BASIC és a shell nélkül is fut. Egész számokkal számoló program 35–40-szer, tizedes számokkal 4–8-szor, szövegekkel kb. 13-szor gyorsabb, mint a BASIC-ben. `basc -r jatek.bas` rögtön el is indítja.
- **Az EPVI-ből is:** ha a `bash.rc`-ben `BASRUN=basc` áll, a `:run` egy `.bas` fájlt lefordítva futtat, hiba esetén a hibás sorra áll. Nem kell hozzá új EPVI.
- Az `mc` F2 menüjében a `p` lefordítja a BASIC-programot. Ha saját `MC.MNU` fájlod van, a sort át kell venned a csomagban lévőből.
- Új minta: `demo/primek.bas`, prímszámok 10 000-ig: a BASIC-ben 164, lefordítva 7–8 másodperc.
- A `basc` 256 KB memóriától működik. A 720 KB-os lemezképen (`epbash720.img`) helyhiány miatt nincs benne.

## Az 1.26 újdonságai

- Gyorsabb `games`: a lista összerakása 1005 programnál 208 helyett 78 másodperc (SD-kártya, 1,6 MB memória). A lista tartalma ugyanaz.
- Gyorsabb másolás sok kis fájlnál: 180 fájl egy könyvtárban 180 helyett 108 másodperc, az `mc`-ben (F5) is. A nagy fájlok ideje nem változott. Az EXDOS továbbra is minden kiírt szektort ellenőriz.
- Gyorsabb parancsok: `cut -c1` 800 soron 17 helyett 3,3 másodperc, `sort -n -k2` 800 soron 23 helyett 19, `grep "a.*b.*c.*z$"` 95 KB szövegen 31 helyett 21.
- Javítás: ha a `cp -r` egy könyvtárat lemezhiba miatt nem tud végigolvasni, hibát jelez. Eddig szó nélkül abbahagyta, és egy másik meghajtóra szóló `mv` ezután törölhette az eredetit.
- A 720 KB-os lemezképről (`epbash720.img`) helyhiány miatt a `compose` is lekerült.

## Az 1.25.1 újdonságai

- **`epdiag gepem.txt`:** minden mérés, teszt és adat egy paranccsal a fájlba, a felület nélkül. EPDIAG 1.2 kell hozzá.

## Az 1.25 újdonságai

- **CTRL+O az `mc`-ben: parancssor az aktuális könyvtárban**, mint Linuxon. Akárhány parancsot futtathatsz, az újabb CTRL+O (vagy `exit`) visszahozza a paneleket. Ha `cd`-vel továbbléptél, a panel is oda lép.
- **Az EPINFO új neve EPDIAG.** Indítása: `epdiag`. A `help` és a kézikönyv is így ismeri.
- **Javítás: mindig visszajön az `mc`.** Eddig csak az első program után jött vissza, ha az az EPVI, az EPZ80 vagy az EPBA volt; a következőből kilépve a parancssor fogadott.

## Az 1.24.1 újdonságai

- **Javítás: a külső botkormány irányai a helyükre kerültek.** Eddig a fel jobbra, a le balra, a balra le, a jobbra fel irányt adott. Az `mc`-ben, a `games` listájában, a szerkesztőkben és a `keytest`-ben is jó.

## Az 1.24 újdonságai

- **A `help` a telepített programokat is mutatja.** A shell parancsai alatt, külön blokkban látszik, mi indítható a `/bin` könyvtárból. Az EPVI, az EPZ80, az EPBA és az EPDIAG mellett rövid leírás is áll. Csak az jelenik meg, ami tényleg fent van a kártyán.
- **Nincs többé verzióellenőrzés induláskor**, és a `verziok.txt` is kikerült. Hogy melyik programból van frissebb, azt az EPSUITE telepítője mutatja meg.
- **Nincs többé `kiadas/` mappa.** A `./release.sh` mindent a `build/` mappába készít el: `BASH.COM`, `BASH.MAN`, a két lemezkép, a kézikönyv és az `epbash_sdkartya.zip`. A csomagban csak az EPBASH saját fájljai vannak; mind az öt program együtt az EPSUITE csomagban van.

## Az 1.23 újdonságai

- **EPINFO 1.0:** teljes képernyős diagnosztika. A gép adatai, memóriatérkép, EXOS, meghajtók, chipek és bővítőkártyák, sebességmérés, tesztek az F1–F8 nézetekben, mentés szövegfájlba. Indítása: `epinfo`.

## Az 1.22 újdonságai

- **A gépen mindenhol £.** A £ és a `#` a fájlban ugyanaz a jel. Az Enterprise 128-on minden program £-nak mutatja, és a SHIFT+3 írja be, a `bash.rc` megjegyzéseinél is. Linuxon ugyanez `#`.

## Az 1.20.2 újdonságai

- **EPZ80 1.9 a csomagban:** az első lecke rajzokkal mutatja be a gépet, a memóriát, a processzort, az órajelet és a megszakítást, még a regiszterek előtt. Az F7 a leckéknél nyolc háttérfejezetet nyit a Z80 működéséről.
- **Működik a külső botkormány** a parancssorban, az `mc`-ben, a `games` listájában, a menükben, a nézőkben és a szerkesztőkben. Az irányok a nyilak, a tűzgomb az ENTER. Tűzgomb + fel, le: lapozás (az `mc`-ben kijelölés); + balra: ESC; + jobbra: TAB; nyomva tartva: menü. Kikapcsolás: `JOY=0`.
- **`games`:** 1000 játék felett is látszik az alsó sor. A felső sor kiírja a lapozást (SHIFT + fel, le) és az ugrást a lista elejére, végére (CTRL + fel, le).

## Az 1.20.1 újdonságai

- **Javítás a képernyővédőben:** a nagy óra (`saver clock`) mozgás közben szabálytalan videojelet adott, emiatt egy érzékeny monitor elveszíthette a képet. Most a jel végig szabályos.
- **EPBA 1.3.1 a csomagban:** a leckék billentyűjének neve SHIFT+F1.

## Az 1.20 újdonságai

- **Nincs többé F9 és F10.** A gépen nyolc funkcióbillentyű van, ezért az alsó sorok, a menük és a súgók a valódi billentyűket írják: SHIFT+F1 a menü, SHIFT+F2 a kilépés (`mc`, `mcedit`, `mcview`, `sheet`, `compose`).
- **`top`:** élő kép a memóriáról és a processzorról. Megmutatja, a shell mely részei vannak betöltve, mennyi a szabad memória, és mennyit visznek el a megszakítások. A `k` kidob egy részt a memóriából.
- **`sysinfo`:** a gép adatai egy képernyőn: processzor, memória, EXOS, a ROM-ok a verziójukkal, a meghajtók szabad hellyel.
- **`memtest`:** végignézi a teljes memóriát, a használt részeket is, adatvesztés nélkül. Hibánál kiírja a szegmenst, a címet és a rossz biteket. 1,6 MB kb. egy perc.
- **`bench`:** megméri a processzort, a memóriamásolást, a képernyőt és a lemezolvasást.
- **`keytest`:** a képernyőn a gép billentyűzete, a lenyomott gombok világítanak. A két külső botkormányt is mutatja.
- **Javítás:** az óra beállítása (`date -s`) után a futási idő nem ugrik el.

## Az 1.19.5 újdonságai

- **Gyorsabban indul az EPVI, az EPBA és az EPZ80 a shellből.** Floppyról, 512 KB memóriával: `epvi kod.bas` 8,3 helyett 6,2 másodperc, a `:debug` az EPBA-ba 12,4 helyett 8,3, `epz80 hello.asm` 9,7 helyett 5,7, vissza a shellbe 5,3 helyett 4,5. SD-kártyáról ugyanezek: 5,5 helyett 4,2, 8,3 helyett 5,6, 6,1 helyett 3,5, és 3,4 helyett 2,6.
- **EPVI 1.20.4, EPZ80 1.8.4 és EPBA 1.3 a csomagban.** Mindhárom gyorsabban indul. Az EPZ80 és az EPBA leckéi ott folytatódnak, ahol abbahagytad. 128 KB-os gépen az EPZ80 súgója után már nem fagy le a gép.
- **Emulátorban:** a bal ALT+W kikapcsolja a sebességkorlátot, a bal ALT+E visszaállítja.

## Az 1.19.4 újdonságai

- **Látszik a kurzor az `mcedit`-ben.** Sárga téglalap mutatja, hova írsz. Eddig csak a felső sor számaiból derült ki.
- **Emulátorban:** az F10 az ep128emu szünete, ezért kilépni SHIFT+F2-vel (vagy ESC, majd `0`) lehet. Ez a leírásba is bekerült.

## Az 1.19.3 újdonságai

- **Gyorsabb programok a csomagban:** EPVI 1.20.3, EPZ80 1.8.1, EPBA 1.1.1. Az EPVI-ben a `:s` akkor sem veszít szöveget, ha közben elfogy a memória. Az EPBA egy 300 soros programot 63 helyett 17 másodperc alatt nyit meg.

## Az 1.19.2 újdonságai

- **Gyorsabb `mcdiff`.** A soronkénti görgetés 1,7 helyett 0,1 másodperc. Két 171 soros, 31 helyen eltérő fájl összevetése 21 helyett 9 másodperc, a `diff` parancs ugyanennyit gyorsult.
- **Gyorsabb `edit`, `sheet` és `less`.** Az ENTER és a sortörlés az `edit`-ben 0,5 helyett 0,15 másodperc, a `sheet` lapozása 1,8 helyett 1,2, a `less` lapozása 1,05 helyett 0,85.
- **Gyorsabb szövegkiírás mindenhol.** A `cat`, az `ls -l`, a `sort` és az `mcview` 5–10 százalékot gyorsult.
- **Javítás:** a jobbra görgetett `mcdiff` bal oldaláról szövegrészek hiányoztak.

## Az 1.19.1 újdonságai

- **Gyorsabb `mcedit`.** Csak azok a sorok rajzolódnak újra, amelyek tényleg változtak. Az F3 kijelölés 1,2 helyett 0,2 másodperc, az F5 másolás 1,4 helyett 0,5, a CTRL+U 1,2 helyett 0,3–0,5, a keresés 1,6 helyett 0,4, a menük és az ablakok kb. kétszer gyorsabbak, a lapozás 1,2 helyett 0,8.
- **EPZ80 1.7.3 a csomagban.** A tudása ugyanaz, a forrása könnyebben lefordul más gépeken.

## Az 1.19 újdonságai

- **EPBA 1.0 a csomagban: IS-BASIC oktató és debugger.** 33 lecke az első PRINT-től a saját játékig, 41 feladat, és egy debugger, ami soronként előre és vissza is léptet, közben magyarul elmondja, mi történik. Indítás: `epba` a leckékhez, `epba demo/szorzo.bas` egy programhoz.
- **`:debug` a BASIC-hez is.** Az EPVI-ben egy `.bas` fájlban a `:debug` az EPBA-ban nyitja meg a programot, ugyanannál a sornál. Az **E** gomb visszahoz a szöveghez, a következő `:debug` onnan folytatja, ahol abbahagytad.
- **BASIC és gépi kód együtt.** Ha a sor `CODE` vagy `USR`, az EPZ80 jön be a program valódi állapotával; végigléptetheted a gépi kódot, és az eredménnyel a BASIC folytatódik. Minta: `demo/kod.bas`.
- **Gyorsabb váltás a programok között.** 128 KB-on 58 helyett 8 másodperc az EPVI-től a következő programig, nagyobb memóriával kb. 2 másodperccel rövidebb minden váltás.
- **EPZ80 1.7.2 a csomagban:** 128 KB-on is elindul a `:debug`-gal.
- **Az `mc` menüjében (F2) új pont, a `d`:** léptetés, a `.bas` az EPBA-ban, az `.asm` az EPZ80-ban.
- **Javítások:** tele lemeznél is elindulnak a programok; a hibátlan `asm` törli a régi `ERRORS.ERR` fájlt.

## Az 1.18 újdonságai

- **Új fájlnéző: `mcview`.** A linuxos `mcview` mintájára készült, saját megvalósítás. Az `mc`-ben az F3 nyitja meg. F4 a hexa nézet, ahol F2 után át is írhatod a bájtokat; F7 keres (szöveg, reguláris kifejezés, hexa, `*` `?`), F5 ugrik, számmal és `m` betűvel könyvjelzőt tesz.
- **Te választasz nézőt.** Az EPBASH korábbi nézője, a `less` megmaradt. F9, Options alatt válthatsz, vagy a `bash.rc`-ben: `VIEWER=less`, `VIEWER=epvi`, vagy bármilyen parancs.
- **Táblázatkezelő: `sheet`.** `.csv` fájlok cellákkal, képletekkel (`=SUM(D2:D9)`, `IF`, `ROUND` és társaik), rendezéssel, kitöltéssel. Az `mc`-ben ENTER a fájlon. A PC táblázatkezelőivel közös formátum, a képletek is megmaradnak. Minta: `demo/bolt.csv`. 256 KB memória kell hozzá.
- **Foltok: `patch`.** Amit a `diff -u` kiír, azt a `patch` alkalmazza egy másik példányra, `-R` pedig visszacsinálja.
- **Színes fájlok az `mc`-ben.** Külön színe van a programoknak, szövegeknek, forrásoknak, zenéknek, képeknek, csomagoknak. Az `mc.col` fájlban átírhatod.
- **Találatok a panelben.** A keresés listájában a `p` gomb, vagy CTRL+X `!` és egy parancs után a panel a talált fájlokat mutatja, akkor is, ha szétszórva vannak. Együtt másolhatod vagy törölheted őket.
- **Gyorsabb parancsfájlok.** A ciklusok, függvényhívások és a `read` 16-21 százalékkal gyorsabbak.
- **Gyors kezdés a kézikönyvben.** Az új fejezet képekkel vezet végig az első lépéseken.
- **EPZ80 1.7.1 a csomagban.** Hangszerkesztő a Dave chiphez, profilozó, ami megmutatja, mi viszi el a program idejét, és 16 kihívás bájtra és órajelre. Új minták: `demo/hangok.asm` és `sounds.asm`.
- **Javítás:** a `printf -- "..."` már nem írja ki a `--` jelet.

A 720 KB-os lemezképre az `mcview`, a `patch` és a `sheet` nem fért rá.

## Az 1.17 újdonságai

- **Új szerkesztő: `mcedit`.** A linuxos `mcedit` mintájára készült, saját megvalósítás. Kék képernyő, állapotsor, F1 ... F10 gombsor, legördülő menük (F9), ugyanazok a billentyűk; az ALT helyett ESC, majd a betű.
- **Blokkok:** F3 vagy SHIFT + nyilak kijelöl, F5 másol, F6 mozgat, F8 töröl. Oszlopos blokk is van (ESC, majd nyilak), és vágólap a fájlok között.
- **Keresés és csere:** egyszerű, reguláris kifejezés, hexa és `*` `?` minta, blokkon belül is, találatonkénti kérdezéssel.
- **Visszavonás és újra** (CTRL+U, ESC `r`), színes `.sh`, `.bas` és `.asm` forrás, sorszámok, könyvjelzők, makrók, szókiegészítés, ugrás a deklarációhoz, bekezdések tördelése, egy parancs kimenete a szövegbe, saját menü (`mcedit.mnu`).
- **Az `mc` F4 gombjához** írd a `bash.rc`-be: `EDITOR=mcedit`. Az `edit` és az EPVI megmaradt.
- 256 KB memória kell hozzá, egy szöveg 65 000 bájtig terjedhet (256 KB-os gépen 32 KB).
- **Javítás az `mc`-ben:** ha egy onnan indított parancs hibával megáll, vagy CTRL+C-vel megszakítod, az `mc` már nem lép ki, a panelek visszajönnek.
- **Javítás:** a `zip -r` sok fájlos könyvtárnál (kb. 180 fájl) memóriahiánnyal megállhatott.

## Az 1.16.1 újdonságai

- **Német Enterprise 128.** A `[ ] { } \ | ~ @` jelek a német gépen is a saját alakjukkal látszanak, nem umlautos betűként. A README és a kézikönyv táblázata megmutatja, melyik billentyűn vannak. A `compose` zongorája a német kiosztást követi.
- **Javítás:** a német gépen a `basic` parancs után lefagyott az IS-BASIC, most oda és vissza is működik.
- **EPVI 1.19.2 és EPZ80 1.6.1 a csomagban**, a német géphez igazítva.

## Az 1.16 újdonságai

- **Az `mc` olyan, mint Linuxon.** Menüsor és legördülő menük (F9), gombos ablakok, és az ismert billentyűk: ESC (ALT helyett) és CTRL+X után egy betű. CTRL+O megmutatja a parancsok képernyőjét, CTRL+\ a kedvenc könyvtáraidat, ESC `h` a korábbi parancsokat. Szűrő, hatféle rendezés, rejtett fájlok, attribútumok, könyvtárméretek.
- **Másolásnál több választás.** Ha már van ilyen nevű fájl, látod mindkettő méretét és dátumát, és dönthetsz: mind, csak az újabb, egyik sem, vagy megáll.
- **Könyvtárfa és színek.** CTRL+K fa alakban mutatja a meghajtót, F9, Options, Appearance kilenc színtémát ad.
- **Rajzprogram: `paint`.** 2, 4 vagy 16 színű képek, nagyítóval, alakzatokkal, kitöltéssel, szöveggel, kivágással és visszavonással.
- **Zeneszerkesztő: `compose`.** Három szólam a Dave hangján, a billentyűzet a zongora. A kész `.pt3` zenét a `play` és más gépek is lejátsszák.
- **Törölt fájl visszahozása: `undelete`.** Megmutatja, mi hozható még vissza, és kimenti. A törölt területet csak olvassa.
- **Gyorsabb parancsok.** 95 KB-os szövegen: `grep` 152 mp helyett 13, `tr` 140 helyett 14, `sed` 172 helyett 26, `cmp` 52 helyett 8, `wc` 13 helyett 5,4 mp. A `tail` azonnal kész, a `sort -n`, az `ls` és az `awk` harmadával gyorsabb.
- **Az `mc`-ben F4 egy képet a `paint`, egy `.pt3` zenét a `compose` programmal nyit meg.**
- **Javítás:** hibával megálló parancsfájlban a `parancs > fájl 2>&1` sor fájlja üres maradhatott; betelt lemeznél ugyanez a sor lefagyaszthatta a gépet; 512 KB-on a `diff` sok parancs után memóriahiányt jelezhetett.
- **1,44 MB-os lemezkép.** Az `epbash.img` nagyobb lett, valódi 720 KB-os hajlékonylemezre az `epbash720.img` való, EPVI nélkül.
- **EPVI 1.19 és EPZ80 1.6 a csomagban.** Mindkettő gyorsabb: az EPVI-ben a gépelés, a kurzormozgás és a lapozás kb. kétszer.

Megváltozott billentyűk az `mc`-ben: rendezés ESC `t` (F9 helyett), két fájl egymás mellett CTRL+X CTRL+D (CTRL+V helyett), a fájl neve a parancssorba ESC ENTER vagy ALT+ENTER (CTRL+P helyett), lapozás balra és jobbra (SHIFT + fel, le helyett, az most kijelöl).

## Az 1.15 újdonságai

- **Több fájlból álló programok.** Írj a források mellé egy `PROJECT.PRJ` fájlt, amely felsorolja őket. Az `asm` a teljes programot fordítja, az EPVI-ben a `:run` és a `:debug` a projekt bármelyik fájljából működik, és hibánál a hibás fájl nyílik meg. Minta: `DEMO/PROJEKT`.
- **Gyorsabb assembler.** Egy 685 soros program 16,4 mp helyett 7,2 mp alatt fordul le.
- **ZIP bővítése.** A `zip` egy meglévő ZIP-hez is hozzáad fájlokat, az azonos nevűeket kicseréli, a `zip -d` töröl belőle. Az `mc`-ben F5-tel másolhatsz a ZIP-be, F8-cal törölhetsz belőle. A régi ZIP megmarad, amíg az új teljesen el nem készül.
- **Gyors `mc` kevesebb memóriával is.** 256 KB-os gépen egy parancs után 5,2 mp helyett 0,5 mp múlva használható, és bővített gépen sok különböző parancs után is gyors marad.
- **Jobb memóriakezelés.** Hosszú, egysoros parancsoknál ritkábban fogy el a memória.
- **EPVI 1.18 a csomagban.** `K` súgó a kurzor alatt: Z80 utasítás, EXOS hívás, port. `:tree` fájlfa panel a bal oldalon: egy ENTER kinyitja a könyvtárat vagy megnyitja a fájlt. 63 KB-nál nagyobb fájlok részekben (`:part`), `gf` megnyitja a kurzor alatti fájlt, a `:cn` és a `:cp` a projekt többi fájljába is átlép.
- **EPZ80 1.5 a csomagban.** Gyakorlás véletlen feladatokkal (F6 a leckék listájában), új leckék a lapozásról, a ROM-ról és a gép indulásáról. Projektek és egymásba ágyazott `INCLUDE` a debuggerben is. A szerkesztője színesen mutatja az utasításokat, regisztereket, számokat és megjegyzéseket.

## Az 1.14.1 újdonsága

- **Gyorsabb `mc`.** A könyvtárak hamarabb megnyílnak, a parancsok és az F3 után a panelek azonnal visszajönnek, a menü rögtön eltűnik, a másolás is gyorsabb. Lenyomva tartott nyílnál a lista az elengedéskor megáll.

## Az 1.14 újdonságai

- **Makrók az assemblerben.** Az `asm` ismeri a `MACRO`, `REPT`, `IF`, `ELSE`, `ENDIF`, `IFDEF`, `IFNDEF` és `DEFL` szavakat. A makrós program az EPVI-ből `:run`-nal és `:debug`-gal is működik. Hiba esetén a hívás sora, a makró neve és a benne lévő sor is látszik.
- **EPZ80 1.2 a csomagban.** Memóriatérkép és keresés, beszúrható kész rutinok, makrók, és a léptetett program fájlt is olvashat. Új minta: `demo/rajz.asm`.
- **EPVI 1.15 a csomagban.** Lépkedés a fordítási hibák között (`:cn`, `:cp`), ugrás a címkéhez (`gd`), BASIC-sorok átszámozása (`:renum`), automatikus sorszámozás, színes C- és shell-forrás.

## Új volt az 1.13-ban

- **Visszafejtő: `dasm`.** Egy `.com` programból olvasható assembly forrást készít, címkékkel. Átírhatod, és az `asm` újra lefordítja; változtatás nélkül bájtra ugyanaz a program jön vissza. Az `mc`-ben F2, majd `a` elkészíti és megnyitja a kurzor alatti program forrását.
- **Utasítások a nézőben.** A `less`-ben és az `mc` F3 nézőjében a `d` gomb a fájl bájtjait rögtön Z80 utasításként mutatja.
- **Gyorsnézet az `mc`-ben: CTRL+Q.** A másik panel azt mutatja, ami a kurzor alatt van: a szöveg elejét, a ZIP vagy a lemezkép tartalmát, a játék címét, évét, kiadóját, a zene szerzőjét, a kép méretét.
- **Színes forráskód.** A `.bas`, `.asm` és `.sh` fájlokban a kulcsszavak vastagok, a megjegyzések kékek a `less`-ben, az F3-nál és a gyorsnézetben. Az `mcdiff`-ben a kulcsszavak vastagok.
- **EPZ80 1.1 a csomagban.** Öt lecke egy kígyó játék megírásáról (a kész játék: `demo/kigyo.com` és `kigyo.asm`), 24 feladvány, futtatás valódi sebességgel.
- Fordítási hibák fájlban is: a `:run` után a forrás melletti `ERRORS.ERR` az összes kiírt hibát tartalmazza.
- Védelem az EXDOS egy hibája ellen, amelytől floppynál néha lefagyhatott a gép.

## Új volt az 1.12-ben

- **Z80 assembler a gépen: `asm`.** A teljes Z80-készlet, címkék, kifejezések, `include`, `incbin`, fordítási lista. `asm -r hello.asm` lefordítja és rögtön futtatja a programot. Az egyszerű programok kész képernyőt és billentyűzetet kapnak, és `RET`-tel érnek véget.
- **Írás, fordítás, futtatás, hibakeresés egy helyen.** Az EPVI-ben a `:run` lefordítja és futtatja az assembly forrást, és a végén ugyanoda jössz vissza. Hiba esetén a hibás sorra áll, alul az okkal. A `:debug` az **EPZ80** oktató- és debuggerprogramban nyitja meg, ahol lépésenként futtathatod.
- **EPZ80 a csomagban.** Leckék az alapoktól, a regiszterek és a memória lépésenként. Az `mc`-ben ENTER egy `.asm` fájlon ezt indítja.
- **Hexa szerkesztő: `hexedit`.** Az `mc`-ben F3, `h`, majd `e`. Bájtok átírása hexában vagy szövegként, keresés, visszavonás. Mentésig semmi sem kerül a lemezre.
- **`diff` és `mcdiff` nagy fájlokra.** 16 000 sorig (eddig kb. 700), és gyorsabb.
- **`check` nagy partíciókon.** Az EXDOS 3.0 32 MB-nál nagyobb FAT16 partícióin is megtalálja a sérült és a közös területre írt fájlokat.
- Új minták: `demo/proba.asm`, `demo/hello.asm`. Új oldalak a gépen: `man asm`, `man hexedit`, `man epz80`.

- **1.12.1:** az EPVI-ben többször egymás után is működik a `:debug` és a `:run`. Az EPVI-ben színes a BASIC- és az assembly-forrás.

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

Mindezt a bemutató videó (`epbash_1.15_bemutato.mp4`) együtt mutatja.

## Frissítés

A `BASH.COM` és a `BASH.MAN` cseréje elég. Ha 1.7-ről vagy régebbiről jössz, a `GAMES.DAT` is kell melléjük. A `:run` és a `:debug` az assembly forrásokhoz a csomagban lévő EPVI-t (`BIN/EPVI.COM`) és az EPZ80-at használja. Az EPZ80-hoz öt fájl kell a `BIN`-be: `EPZ80.COM`, `EPZ80.DAT`, `EPZ80.CFG`, `JATEK.INC`, `GAME.INC`.

## Amit érdemes tudni

- A `check` nem javít. Ha hibát talál, előbb mentsd le a fájljaidat, aztán javíts a PC-n (`fsck.fat`).
- 128 KB-os gépen a `diff` és az `mcdiff` kb. 700 soros fájlokig, az `asm` kb. 350 címkéig működik.
- Az `asm` kb. 100 sort fordít másodpercenként.
- ZIP módosításához a lemezen a ZIP méretének megfelelő szabad hely kell. Az `mc`-ben a ZIP-en belül új könyvtár nem készíthető.
- 128 KB-os gépen a `zip` sok alkönyvtárral kifuthat a memóriából. Ilyenkor üzenetet ír, a régi ZIP érintetlen marad.
- A `dasm` egy 28 KB-os játékból kb. másfél perc alatt készít forrást. Amit csak ugrótáblából indít a program, az `DB` sor marad, amíg a címét meg nem adod (`-c`).
- 192 KB memória alatt a képernyővédő és a programokból való visszatérés alapból ki van kapcsolva (`SAVER=5`, `BASHRET=1` bekapcsolja).
- A 32 MB-nál nagyobb partíción a `check` nem hasonlítja össze a FAT két példányát.
- Mindent emulátorban próbáltam ki, 128 KB, 512 KB és 1,6 MB memóriával. Ezt a kiadást valódi gépen még nem.

A részletes lista a [README](README.md) 10. fejezetében van. A játékadatok forrása a [ZXDB](https://github.com/zxdb/ZXDB) (ODbL 1.0).
