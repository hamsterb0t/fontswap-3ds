[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

# FontSwap voor Nintendo 3DS

Een 3DS kent alleen de letters van zijn eigen regio goed. Spellen uit andere regio's kunnen lege vakjes tonen in plaats van tekst. FontSwap geeft elk spel vanzelf een lettertype met de juiste letters en zet daarna het lettertype van het systeem terug.

**[Stap-voor-staphandleiding](../tutorial/nl.md)**: installatie en gebruik, met afbeeldingen.

| Eerste keer: tik op **Lettertypebestanden maken** | Daarna: niets meer te doen |
|---|---|
| ![First start](../images/make-nl.png) | ![Ready](../images/ready-nl.png) |

Koreaanse tekst met het lettertype van een Amerikaans systeem. Dit is een klein testprogramma in een emulator, geen spel:

| Zonder FontSwap | Met FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## Functies

- Leest de regio van een spel bij het starten en verwisselt het gedeelde lettertype in het geheugen
- Per spel hoef je niets in te stellen. Wil je dat wel, dan zijn er geavanceerde instellingen
- De lettertypebestanden worden **op je eigen systeem** gemaakt met de lettertypen die er al in zitten. Je hebt geen pc nodig
- Er wordt niets in het systeemgeheugen (NAND) geschreven. Na een herstart is alles weer zoals het was. Ontbreekt er een lettertype dat de app nodig heeft, dan vraagt de app het eerst en installeert daarna het originele van Nintendo's updateserver (wifi nodig). Alleen dan schrijft de app in het systeemgeheugen. Een lettertype dat er al is, wordt alleen vervangen als je dat kiest: is het Koreaanse lettertype van het systeem niet het origineel (bijvoorbeeld een gecombineerd Koreaans en Japans lettertype), dan vraagt de app of je het **originele lettertype wilt herstellen** of het **huidige lettertype wilt behouden** en daarmee de bestanden wilt maken. Start het systeem na het herstellen opnieuw op.
- App in 12 talen

## Installatie in het kort

1. Je hebt een systeem nodig met [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 of nieuwer.
2. Download de zip bij **Releases** en kopieer `luma` en `3ds` naar de hoofdmap van de SD-kaart.
3. Houd SELECT ingedrukt terwijl je het systeem aanzet, zet **Enable game patching** aan en druk op START.
4. Druk op L + omlaag op het kruis + SELECT, zet **Plugin Loader** op **[Enabled]** en kies **Save settings**.
5. Open **FontSwap** in de Homebrew Launcher. De lettertypebestanden maakt het vanzelf. Tik daarna op **Regiobestanden maken** als die knop er staat.

Heb je al een andere `luma/plugins/default.3gx`, geef die dan eerst een andere naam. Je kunt er maar één gebruiken.

## Geteste systemen

| Systeem | Systeemversie | Luma3DS | Wat er getest is |
|---|---|---|---|
| New 3DS (VS) | 11.17.0-50U | 13.3.3 | automatische stand met Koreaanse en Amerikaanse spellen |
| Oudere 3DS (Korea) | 11.16.0-42K | 13.5 | de knop **Lettertypebestanden maken**. De bestanden waren identiek aan bestanden die op een pc zijn gemaakt. Op dit systeem zijn geen spellen geprobeerd |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | de knop **Lettertypebestanden maken** werkt (melding van een gebruiker) |

De eerste twee regels zijn met versie 1.0 getest. Versie 1.1 verandert hoe de lettertypebestanden worden gemaakt en wat het scherm toont als dat mislukt; dit is alleen in een emulator geprobeerd. De automatische reparatie uit versie 1.2 is alleen op een pc getest, niet op een systeem.

De teksten van de app zijn na deze tests herzien. De nieuwe teksten zijn alleen in een emulator gecontroleerd.

**Verder is er niets op een echt systeem getest.** De knop **Lettertypebestanden maken** op Amerikaanse, Japanse, Chinese en Taiwanese systemen en de instelling ‘Eén lettertype’ zijn alleen in een emulator geprobeerd. Spellen op oudere modellen en op systemen uit andere regio's zijn alleen in een simulatie geprobeerd. Andere versies van het systeem of van Luma3DS zijn niet geprobeerd.

Probeer je het op een ander systeem, laat ons dan in een issue weten hoe het ging.

## Geen bestanden van Nintendo

Deze repository en de download bevatten geen lettertypen. Deel de lettertypebestanden die op je systeem zijn gemaakt niet met anderen, en voeg ze niet toe aan issues.

## Hoe het werkt

Hoe het gedeelde lettertype van de 3DS werkt, hoe de plugin het verwisselt terwijl andere programma's het lezen, en waarom het HOME-menu zijn letters houdt.

**[Lees hoe het werkt](../how-it-works/nl.md)**

## Voor ontwikkelaars

Zie [docs/BUILD.md](../BUILD.md) (in het Engels).

| Map | Inhoud |
|---|---|
| `plugin/` | de plugin die het lettertype verwisselt als een spel start |
| `app/` | de FontSwap-app |
| `src/`, `include/` | de regels om een lettertype te kiezen (door beide gebruikt) |
| `tools/` | dezelfde lettertypen maken op een pc, inpakprogramma's voor de plugin en de download |
| `tests/` | tests die op een pc draaien |

## Licentie

[MIT License](../../LICENSE). Bibliotheken hebben hun eigen licenties: [THIRD_PARTY.md](../../THIRD_PARTY.md).

Dit is een onofficieel fanproject. Het wordt niet gemaakt of ondersteund door Nintendo. Nintendo 3DS is een handelsmerk van Nintendo. Gebruik op eigen risico en maak een back-up.
