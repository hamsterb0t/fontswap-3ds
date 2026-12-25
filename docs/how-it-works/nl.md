# Hoe FontSwap werkt

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

Deze pagina legt uit wat FontSwap in het systeem doet. Om de app te gebruiken hoef je dit niet te weten. Daarvoor is er de [handleiding](../tutorial/nl.md).

## 1. Het probleem

Een 3DS heeft één **gedeeld lettertype**. Bij het aanzetten pakt een systeemmodule (NS) het lettertype van de regio van het systeem uit, vanuit het systeemgeheugen (NAND) naar een vast blok in het werkgeheugen (RAM). Het HOME-menu en bijna alle spellen tekenen hun tekst met deze ene kopie.

Er zijn vier van zulke lettertypen:

| Korte naam | Regio | Belangrijkste letters |
|---|---|---|
| `std` | Japan, VS, Europa, Australië | Latijnse letters, kana, Japanse kanji |
| `kr` | Korea | Latijnse letters, hangul |
| `cn` | China | Latijnse letters, vereenvoudigd Chinees |
| `tw` | Taiwan | Latijnse letters, traditioneel Chinees |

Een Koreaans spel op een Amerikaans systeem vraagt om hangul, het lettertype `std` heeft dat niet, en het spel toont vakjes.

FontSwap zet het juiste lettertype in dit blok RAM vlak voordat het spel start, en zet voor het HOME-menu het eigen lettertype van het systeem terug. De NAND wordt alleen gelezen. Na een herstart vult NS het blok opnieuw, dus van de wijziging blijft niets over.

## 2. De onderdelen

| Onderdeel | Waar | Wat het doet |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | draait bij het starten van elk spel, kiest het lettertype en schrijft het |
| App | `3ds/fontswap.3dsx` | maakt één keer de lettertypebestanden, maakt regiobestanden, beheert de instellingen |
| Lettertypebestanden | `3ds/fontswap/fonts/` | op je systeem gemaakt met de lettertypen van het systeem zelf |

De plugin gebruikt de Plugin Loader van [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS laadt `default.3gx` in elk spel en voert het uit **vóór** de eerste instructie van het spel. Is de plugin klaar, dan start het spel en staat het juiste lettertype klaar, alsof het er altijd al was.

## 3. Hoe een lettertypebestand eruitziet

```
kop         hoogte van een regel, en waar de andere delen staan
vellen      afbeeldingen met alle letters in gelijke vakjes, 16 grijstinten
CWDH        de breedte van de letter in elk vakje
CMAP        welk teken in welk vakje staat
```

Om een "A" te tekenen zoekt een programma in CMAP het vakje van "A" op en in CWDH de breedte. Daarna kopieert het dat vakje van het vel. In het RAM zijn de delen met adressen aan elkaar gekoppeld, en het blok heeft ruimte voor 3.350.400 bytes aan lettertype. Twee complete lettertypen passen er niet in.

## 4. Wat er gebeurt als een spel start

1. De plugin vraagt Luma3DS om de titel-ID van het programma waarin hij draait. Hij gaat alleen verder bij spellen en demo's.
2. Hij zoekt het blok en controleert of er echt een lettertype in staat. Ziet er iets verkeerd uit, dan schrijft hij niets.
3. Hij leest de regio van het systeem uit het blok zelf (een getal daarin zegt welk van de vier lettertypen bij het aanzetten is geladen). Hij vraagt het niet aan het besturingssysteem, omdat Luma3DS dan met de regio van het spel kan antwoorden (zie deel 8).
4. Hij leest de regio van het spel uit het pictogrambestand van het spel zelf. Daarin staat een lijst met toegestane regio's.
5. Hij kiest het lettertype. De eerste regel die past, geldt:
   1. een lettertype dat jij voor dit spel hebt gekozen
   2. een profiel waarin dit spel staat
   3. een lettertype dat jij voor de regio van het spel hebt gekozen
   4. een profiel voor de regio van het spel
   5. de regio in het regiobestand van het spel, `locale.txt`
   6. de regio in het pictogram van het spel
   7. het eigen lettertype van het systeem
6. Staat dat lettertype al in het blok, dan wordt er niets geschreven. Om dit te kunnen weten, laat FontSwap op een ongebruikte plek in het blok een kleine notitie achter (`FSWP` en de naam van het lettertype).
7. Anders schrijft hij het lettertype, en het spel start.

Spellen die in elke regio draaien, krijgen het eigen lettertype van het systeem. Wat er is besloten, staat in `3ds/fontswap/plugin.log`.

## 5. Eén lettertype voor twee programma's

Het HOME-menu blijft achter het spel draaien en gebruikt hetzelfde blok. Daardoor is het lastig om lettertypen simpelweg te verwisselen: tekst die het HOME-menu al heeft ingedeeld, onthoudt het als **plaatsen van vakjes**, niet als tekens. Komt er een ander lettertype in, dan staan er in dezelfde vakjes andere letters en toont het HOME-menu verkeerde letters.

Daarom maakt de app voor Koreaanse spellen op Japanse, Amerikaanse en Europese systemen een speciaal lettertype, `dual_std_kr.bcfnt`:

- Het begint als een exacte kopie van het lettertype `std`. Elke letter die blijft, houdt zijn vakje, dus tekst die het HOME-menu al heeft ingedeeld, blijft kloppen.
- De Koreaanse letters komen in lege vakjes en in de vakjes van zeldzame kanji. De volgorde ligt vast: eerst kanji die niet in de Japanse standaardlijst met gangbare kanji staan (JIS-niveau 1), en gangbare alleen als dat niet genoeg is. Kana, Griekse en Russische letters worden gedeeld.
- Het heeft **twee lijsten** (CMAP) voor dezelfde afbeeldingen. De HOME-lijst heeft de letters van `std` en ook hangul. De spellijst heeft de letters en breedtes van het Koreaanse lettertype, zodat de tekst van het spel de breedte heeft die de makers hebben bedoeld.

```
                ┌─ HOME-lijst ─→ letters van std + hangul
één set vakjes ─┤
                └─ spellijst ──→ letters en breedtes van het Koreaanse lettertype
```

Wisselen tussen het HOME-menu en het spel betekent dan dat er twee getallen in de kop veranderen, niet dat er 3 MB wordt geschreven. Komt er na een Koreaans spel een Amerikaans of Europees spel, dan mag het lettertype blijven staan, omdat zulke spellen de zeldzame kanji niet gebruiken.

Bij alle andere combinaties, zoals een Chinees spel op een Amerikaans systeem, schrijft de plugin het complete lettertype van de regio van het spel. Gaat het HOME-menu open of eindigt het spel, dan schrijft hij weer het eigen lettertype van het systeem.

**Eén lettertype** (een instelling) gebruikt `uni_std_kr.bcfnt`. Dat heeft de letters van `std` en hangul met maar één lijst en houdt meer van de kanji. Het wordt één keer geschreven nadat het systeem is aangezet en daarna nooit meer veranderd.

## 6. Schrijven terwijl anderen lezen

Het HOME-menu kan op elk moment een letter opzoeken, ook midden in het schrijven. Zou het een half geschreven adres volgen, dan zou het crashen. Dat is met een vroege versie op een New 3DS echt gebeurd. Nu werkt de plugin in deze volgorde:

1. De notitie "niet klaar" in het blok achterlaten. Wordt het systeem nu uitgezet of het spel afgebroken, dan weet de plugin de volgende keer dat hij opnieuw moet schrijven.
2. De nieuwe tabellen (CWDH en CMAP) op een plek schrijven die niemand leest, en hun adressen compleet maken.
3. De kop in één keer naar de nieuwe tabellen laten wijzen.
4. 60 ms wachten, langer dan het opzoeken van een letter ooit duurt, voordat de oude tabellen worden overschreven.
5. De afbeeldingen schrijven. In het ergste geval ziet een letter er even verkeerd uit, maar er kan niets crashen.
6. De notitie veranderen in de naam van het lettertype.

Mislukt het lezen van het lettertypebestand halverwege, dan wordt het eigen lettertype van het systeem teruggezet.

**Hoe de plugin bij het blok komt.** Spellen kunnen het blok alleen lezen. Luma3DS opent voor plugins een venster naar het fysieke geheugen, en het blok staat altijd aan het begin van het deel dat van het besturingssysteem is. De plugin schrijft via dit venster. De adresruimte van het spel blijft precies zoals die was. Dat is belangrijk: met een vroege versie die de adresruimte wel veranderde, liep een spel meteen bij het starten vast.

## 7. Terug naar het lettertype van het systeem

Luma3DS meldt het aan de plugin als het HOME-menu opengaat, als het spel verdergaat en als het eindigt. Een kleine tweede thread wacht op deze meldingen en wisselt telkens het lettertype. Luma3DS leidt ze af uit de aanroepen van het spel zelf, dus de melding "het spel gaat verder" kan iets te vroeg komen. Met het lettertype uit deel 5 kan dat geen kwaad. Bij een volledige wissel kan het HOME-menu heel even verkeerde letters tonen.

## 8. Regiobestanden

Sommige spellen vragen het systeem bij het starten naar de regio en stoppen als het niet hun eigen regio is. Luma3DS kan één spel een ander antwoord geven, als er een bestand `luma/titles/<titel-ID>/locale.txt` is met bijvoorbeeld `KOR KO` erin. **Regiobestanden maken** schrijft dit bestand voor geïnstalleerde spellen uit een andere regio. Daarbij wordt de taal van je systeem gebruikt als spellen uit die regio die taal hebben. Bestanden die er al staan, worden nooit veranderd. Luma3DS leest ze alleen als **Enable game patching** aan staat.

## 9. Waarom de lettertypen op je systeem worden gemaakt

De lettertypen zijn van Nintendo, dus in de download zitten er geen. Maar een systeem heeft in zijn NAND ook lettertypen van andere regio's, als gewone systeemgegevens die een app mag openen. Een lettertype dat er niet is, wordt overgeslagen. **Lettertypebestanden maken** pakt ze uit, maakt de speciale lettertypen en slaat alles op de SD-kaart op. Elk bestand krijgt zijn naam pas als het compleet is, dus een half geschreven bestand wordt nooit gebruikt. Ontbreekt er een lettertype dat de app nodig heeft, dan vraagt de app het eerst en installeert daarna het originele van Nintendo's updateserver (wifi nodig). Alleen dan schrijft de app in het systeemgeheugen. Een lettertype dat er al is, wordt alleen vervangen als je dat kiest: is het Koreaanse lettertype van het systeem niet het origineel (bijvoorbeeld een gecombineerd Koreaans en Japans lettertype), dan vraagt de app of je het **originele lettertype wilt herstellen** of het **huidige lettertype wilt behouden** en daarmee de bestanden wilt maken. Start het systeem na het herstellen opnieuw op.

Dezelfde programmacode bestaat ook voor de pc (`tools/inplace.py`). De tests vergelijken beide, en op een Koreaans systeem waren de bestanden byte voor byte gelijk.

## 10. Beperkingen

- Alleen het gedeelde lettertype wordt gewisseld. Een spel dat zijn eigen lettertype meebrengt, heeft dit niet nodig. Een spel dat letters verwacht die in geen enkel lettertype zitten, is niet te helpen.
- Luma3DS draait maar één plugin in een spel. Heeft een spel een eigen plugin in `luma/plugins/<titel-ID>/`, dan draait FontSwap daar niet.
- Emulators hebben geen venster naar het fysieke geheugen. Daar krijgt de plugin op een andere manier toegang tot het blok, en de meldingen over het HOME-menu bestaan er niet.
- Wat op een echt systeem is getest en wat niet, staat in de [README](../../README.md#what-has-been-tested).

## Waar je het vindt in de broncode

| Onderwerp | Bestand |
|---|---|
| starten van een spel, schrijven, HOME-menu | `plugin/source/main.c` |
| kiezen van het lettertype | `src/fontrule.c`, `src/fontrule_ex.c` |
| maken van de lettertypen | `app/source/fontmake.c`, hetzelfde voor de pc in `tools/inplace.py` |
| regiobestanden | `app/source/main.c` |
