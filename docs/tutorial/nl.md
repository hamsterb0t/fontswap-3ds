# FontSwap voor Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

Een 3DS kent alleen de letters van zijn eigen regio goed. Een Koreaans spel op een Amerikaans systeem kan bijvoorbeeld lege vakjes tonen in plaats van tekst. FontSwap zet het juiste lettertype klaar als je een spel start, en zet het lettertype van het systeem terug als je het spel afsluit.

- Werkt vanzelf bij elk spel
- Leest de regio van elk spel, dus je hoeft niets in te stellen
- Verandert alleen het lettertype in het werkgeheugen. Er wordt niets in het systeemgeheugen (NAND) geschreven, en na een herstart is alles weer zoals het was
- De lettertypebestanden worden op je eigen systeem gemaakt met de lettertypen die er al in zitten

## 1. Wat je nodig hebt

- Een systeem met **Luma3DS 13 of nieuwer** (custom firmware). Heb je dat nog niet, volg dan eerst [3ds.hacks.guide](https://3ds.hacks.guide/)
- Ongeveer 20 MB vrije ruimte op de SD-kaart

## 2. Kopieer de bestanden

1. Download `fontswap-3ds-v1.3.zip` van de pagina Releases en pak het uit.
2. Zet het systeem uit en plaats de SD-kaart in je pc.
3. Staat `luma/plugins/default.3gx` al op de SD-kaart, hernoem dat bestand dan eerst. Er kan maar één zo'n plugin tegelijk worden gebruikt.
4. Kopieer de mappen `luma` en `3ds` uit de zip naar de hoofdmap van de SD-kaart. Voeg de mappen samen als daarom wordt gevraagd.
5. Plaats de SD-kaart weer in het systeem. **Houd SELECT ingedrukt** terwijl je het systeem aanzet.
6. Zet in het Luma3DS-menu **Enable game patching** aan en druk op START om op te slaan.

## 3. Zet de Plugin Loader aan

1. Druk tegelijk op **L + omlaag op het kruis + SELECT**. Het Rosalina-menu opent.
2. Zet **Plugin Loader** op **[Enabled]**.
3. Kies **Save settings** als jouw versie van Luma3DS die optie heeft, zodat de Plugin Loader na een herstart aan blijft.
4. Druk op B om het menu te verlaten.

## 4. Maak de lettertypebestanden (één keer)

De lettertypen zijn van Nintendo en zitten daarom niet in de download. De app maakt de bestanden met de lettertypen van je eigen systeem. Je hebt geen pc nodig.

1. Open de Homebrew Launcher en start **FontSwap**.
2. FontSwap maakt de lettertypebestanden vanzelf. Wacht tot er **Lettertypebestanden gemaakt** staat. Zet het systeem niet uit. Ontbreekt er een lettertype op het systeem, dan vraagt de app of je het wilt installeren: tik op **Installeren**.
3. Zie je de knop **Regiobestanden maken**, tik daar dan ook op. Spellen uit andere regio's hebben deze kleine bestanden nodig om goed te starten.
4. Staat er op het bovenste scherm **Alles is klaar. Je hoeft niets meer te doen.**, druk dan op START om af te sluiten.

![Lettertypebestanden maken](../images/make-nl.png) ![Alles is klaar. Je hoeft niets meer te doen.](../images/ready-nl.png)

## 5. Spelen

Start een spel. Meer hoef je niet te doen. Heb je nieuwe spellen uit andere regio's geïnstalleerd, open FontSwap dan nog eens en tik op **Regiobestanden maken** als die knop er staat.

- **Automatisch (aanbevolen)**: elk spel krijgt de letters van zijn eigen regio
- **Eén lettertype (altijd hetzelfde)**: altijd hetzelfde Koreaans-Japanse lettertype. Zeldzame Japanse tekens kunnen ontbreken. Nog niet op een echt systeem getest en alleen voor Japanse, Amerikaanse en Europese systemen

## 6. Uitzetten of verwijderen

Zet Plugin Loader in het Rosalina-menu op [Disabled] of verwijder `luma/plugins/default.3gx`, en start het systeem daarna opnieuw. De map `3ds/fontswap` mag je ook verwijderen.

## 7. Als er iets misgaat

**De tekst in het spel ontbreekt nog steeds**  
Controleer of Plugin Loader op [Enabled] staat en of FontSwap "Alles is klaar. Je hoeft niets meer te doen." toont.

**Een spel loopt vast bij het starten**  
Open FontSwap en tik op Regiobestanden maken. Loopt het nog steeds vast, zet Plugin Loader dan voor dat spel op [Disabled]. Controleer ook of Enable game patching aan staat (houd SELECT ingedrukt bij het aanzetten).

**"Outdated plugin loader" verschijnt**  
Werk Luma3DS bij naar de nieuwste versie.

**Het maken van de lettertypebestanden mislukt**  
Controleer of de SD-kaart genoeg ruimte heeft en niet tegen schrijven is beveiligd, en probeer het opnieuw. Ontbreekt er een lettertype dat de app nodig heeft, dan vraagt de app het eerst en installeert daarna het originele van Nintendo's updateserver (wifi nodig). Alleen dan schrijft de app in het systeemgeheugen. Een lettertype dat er al is, wordt alleen vervangen als je dat kiest: is het Koreaanse lettertype van het systeem niet het origineel (bijvoorbeeld een gecombineerd Koreaans en Japans lettertype), dan vraagt de app of je het **originele lettertype wilt herstellen** of het **huidige lettertype wilt behouden** en daarmee de bestanden wilt maken. Start het systeem na het herstellen opnieuw op.

**Sommige menu's tonen verkeerde letters**  
Start het systeem opnieuw. Het originele lettertype wordt weer geladen.

## 8. Geteste systemen

Op echte systemen is alleen hiermee getest:

| Systeem | Systeemversie | Luma3DS | Wat er getest is |
|---|---|---|---|
| New 3DS (VS) | 11.17.0-50U | 13.3.3 | Koreaanse en Amerikaanse spellen in de automatische stand. |
| Oudere 3DS (Korea) | 11.16.0-42K | 13.5 | De lettertypebestanden maken met de knop in de app (alleen op dit systeem). Op dit systeem zijn geen spellen geprobeerd |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | de knop Lettertypebestanden maken werkt (melding van een gebruiker) |

De eerste twee regels zijn met versie 1.0 getest. Versie 1.1 verandert hoe de lettertypebestanden worden gemaakt en wat het scherm toont als dat mislukt; dit is alleen in een emulator geprobeerd. De automatische reparatie uit versie 1.2 is alleen op een pc getest, niet op een systeem.

**Verder is er niets op een echt systeem getest.** Andere regio's, modellen en versies zijn hooguit in een emulator of simulatie geprobeerd. Maak eerst een back-up van de SD-kaart en laat ons in een issue weten hoe het ging.
