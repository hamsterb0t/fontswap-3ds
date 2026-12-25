# Come funziona FontSwap

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Questa pagina spiega che cosa fa FontSwap dentro la console. Non ti serve per usare l'app. Per quello c'è la [guida](../tutorial/it.md).

## 1. Il problema

Un 3DS ha un solo **carattere (font) condiviso**. All'accensione della console, un modulo di sistema (NS) estrae il carattere della regione della console dalla memoria interna (NAND) e lo mette in un blocco fisso della RAM. Il menu HOME e quasi tutti i giochi disegnano i testi con quest'unica copia.

Di questi caratteri ce ne sono quattro:

| Nome breve | Regione | Lettere principali |
|---|---|---|
| `std` | Giappone, USA, Europa, Australia | latine, kana, kanji giapponesi |
| `kr` | Corea | latine, hangul |
| `cn` | Cina | latine, cinese semplificato |
| `tw` | Taiwan | latine, cinese tradizionale |

Un gioco coreano su una console americana chiede l'hangul, il carattere `std` non ce l'ha e il gioco mostra quadratini.

FontSwap mette il carattere giusto in questo blocco di RAM subito prima che il gioco si avvii, e rimette quello della console per il menu HOME. La NAND viene solo letta. Dopo un riavvio NS riempie di nuovo il blocco, quindi della modifica non resta nulla.

## 2. Le parti

| Parte | Dove | Che cosa fa |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | viene eseguito all'avvio di ogni gioco, sceglie il carattere e lo scrive |
| App | `3ds/fontswap.3dsx` | crea una volta i file dei caratteri, crea i file di regione, contiene le impostazioni |
| File dei caratteri | `3ds/fontswap/fonts/` | creati sulla tua console dai suoi stessi caratteri |

Il plugin usa il Plugin Loader di [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS carica `default.3gx` in ogni gioco e lo esegue **prima** della prima istruzione del gioco. Quando il plugin ha finito, il gioco si avvia e trova il carattere giusto, come se fosse sempre stato lì.

## 3. Com'è fatto un file di carattere

```
intestazione  altezza di una riga e posizione delle altre parti
fogli         immagini con tutte le lettere in celle uguali, 16 tonalità di grigio
CWDH          la larghezza della lettera in ogni cella
CMAP          quale lettera si trova in quale cella
```

Per disegnare "A", un programma cerca in CMAP la cella di "A" e in CWDH la sua larghezza, poi copia la cella dal foglio. Nella RAM le parti sono collegate da indirizzi, e il blocco ha spazio per 3.350.400 byte di carattere. Due caratteri completi non ci stanno.

## 4. Che cosa succede quando si avvia un gioco

1. Il plugin chiede a Luma3DS il title ID del programma in cui si trova. Prosegue solo per giochi e demo.
2. Cerca il blocco e controlla che contenga davvero un carattere. Se qualcosa non torna, non scrive nulla.
3. Legge la regione della console dal blocco stesso (un numero al suo interno dice quale dei quattro caratteri è stato caricato all'accensione). Non la chiede al sistema, perché Luma3DS potrebbe rispondere con la regione del gioco (vedi la sezione 8).
4. Legge la regione del gioco dal file dell'icona del gioco, che contiene un elenco delle regioni consentite.
5. Sceglie il carattere. Vale la prima regola adatta:
   1. un carattere che hai scelto per questo gioco
   2. una preimpostazione che indica questo gioco
   3. un carattere che hai scelto per la regione del gioco
   4. una preimpostazione per la regione del gioco
   5. la regione nel file di regione del gioco, `locale.txt`
   6. la regione nell'icona del gioco
   7. il carattere della console
6. Se quel carattere è già nel blocco, non viene scritto nulla. Per saperlo, FontSwap lascia una piccola nota (`FSWP` e il nome del carattere) in un punto inutilizzato del blocco.
7. Altrimenti scrive il carattere, e il gioco si avvia.

I giochi che funzionano in tutte le regioni usano il carattere della console. Le decisioni prese vengono scritte in `3ds/fontswap/plugin.log`.

## 5. Un carattere per due programmi

Il menu HOME continua a funzionare dietro al gioco e usa lo stesso blocco. Per questo un semplice scambio di caratteri è problematico: il menu HOME ricorda il testo che ha già impaginato come **posizioni di celle**, non come lettere. Se si mette un altro carattere, le stesse celle contengono altre lettere e il menu HOME mostra quelle sbagliate.

Perciò, per i giochi coreani su console giapponesi, americane ed europee, l'app crea un carattere speciale, `dual_std_kr.bcfnt`:

- All'inizio è una copia esatta del carattere `std`. Ogni lettera che rimane conserva la sua cella, quindi il testo già impaginato dal menu HOME resta giusto.
- Le lettere coreane vanno nelle celle vuote e in quelle di kanji rari. L'ordine è fisso: prima i kanji che non sono nell'elenco standard giapponese di quelli comuni (JIS livello 1), e quelli comuni solo se non basta. Kana, lettere greche e lettere russe sono in comune.
- Ha **due elenchi** (CMAP) per le stesse immagini. L'elenco HOME ha le lettere `std` e anche l'hangul. L'elenco del gioco ha le lettere e le larghezze del carattere coreano, quindi il testo del gioco ha la larghezza prevista da chi l'ha creato.

```
                  ┌─ elenco HOME ──────→ lettere std + hangul
le stesse celle ──┤
                  └─ elenco del gioco ─→ lettere e larghezze del carattere coreano
```

Per passare dal menu HOME al gioco e viceversa basta quindi cambiare due numeri nell'intestazione, invece di scrivere 3 MB. Se dopo un gioco coreano si avvia un gioco americano o europeo, il carattere può restare, perché quei giochi non usano i kanji rari.

Per tutte le altre combinazioni, come un gioco cinese su una console americana, il plugin scrive il carattere completo della regione del gioco, e di nuovo quello della console quando si apre il menu HOME o il gioco termina.

**Carattere unificato** (un'impostazione) usa `uni_std_kr.bcfnt`. Contiene le lettere `std` e l'hangul con un solo elenco e conserva più kanji. Viene scritto una volta dopo l'accensione della console e poi non viene più cambiato.

## 6. Scrivere mentre altri leggono

Il menu HOME può cercare una lettera in qualsiasi momento, anche nel mezzo della scrittura. Se seguisse un indirizzo scritto a metà, andrebbe in crash. È successo davvero su un New 3DS con una delle prime versioni. Ora il plugin lavora in quest'ordine:

1. Lasciare nel blocco la nota "non finito". Se in quel momento si spegne la console o il gioco viene chiuso a forza, l'esecuzione successiva sa che deve riscrivere.
2. Scrivere le nuove tabelle (CWDH e CMAP) in un punto che nessuno legge e completarne gli indirizzi.
3. Cambiare l'intestazione in modo che punti alle nuove tabelle, in un colpo solo.
4. Aspettare 60 ms, più di quanto duri qualsiasi ricerca, prima di sovrascrivere le vecchie tabelle.
5. Scrivere le immagini. Nel peggiore dei casi una lettera appare sbagliata per un attimo, ma nulla può andare in crash.
6. Sostituire la nota con il nome del carattere.

Se la lettura del file del carattere si interrompe a metà, viene rimesso il carattere della console.

**Come il plugin raggiunge il blocco.** Per i giochi il blocco è di sola lettura. Luma3DS apre ai plugin una finestra sulla memoria fisica, e il blocco si trova sempre all'inizio della parte riservata al sistema. Il plugin scrive attraverso questa finestra. Lo spazio di indirizzamento del gioco resta esattamente com'era, e questo è importante: con una delle prime versioni, che lo modificava, un gioco si è fermato subito all'avvio.

## 7. Ritorno al carattere della console

Luma3DS avvisa il plugin quando si apre il menu HOME, quando il gioco riprende e quando termina. Un secondo piccolo thread aspetta questi messaggi e ogni volta cambia il carattere. Luma3DS li ricava dalle chiamate del gioco stesso, quindi il messaggio "il gioco riprende" può arrivare un po' in anticipo. Con il carattere della sezione 5 non ci sono conseguenze. Con uno scambio completo il menu HOME può mostrare per un attimo lettere sbagliate.

## 8. File di regione

Alcuni giochi all'avvio chiedono alla console la sua regione e si fermano se non è la loro. Luma3DS può dare una risposta diversa a un singolo gioco, se esiste un file `luma/titles/<title ID>/locale.txt` che contiene, per esempio, `KOR KO`. **Crea i file di regione** scrive questo file per i giochi installati di un'altra regione. Usa la lingua della tua console, se i giochi di quella regione la prevedono. I file già presenti non vengono mai modificati. Luma3DS li legge solo se **Enable game patching** è attivo.

## 9. Perché i caratteri vengono creati sulla tua console

I caratteri appartengono a Nintendo, quindi nel download non ce n'è nessuno. Ma una console conserva nella sua NAND anche caratteri di altre regioni, come normali dati di sistema che un'app può aprire. Se un carattere non c'è, viene tralasciato. **Crea i file dei caratteri** li estrae, crea i caratteri speciali e salva tutto sulla scheda SD. Ogni file riceve il suo nome solo quando è completo, quindi un file scritto a metà non viene mai usato. Se nella console manca un carattere necessario, l'app chiede prima conferma e poi installa quello originale dal server di aggiornamento di Nintendo (serve il Wi-Fi). È l'unico caso in cui scrive nella memoria della console. Un carattere già presente viene sostituito solo se lo scegli tu: se il carattere coreano della console non è quello originale (per esempio un carattere coreano e giapponese combinato), l'app chiede se vuoi che **ripristini il carattere originale** o **mantenga il carattere attuale** e crei i file con quello. Dopo il ripristino riavvia la console.

Lo stesso codice esiste anche per PC (`tools/inplace.py`). I test confrontano le due versioni, e su una console coreana i file erano identici, byte per byte.

## 10. Limiti

- Viene scambiato solo il carattere condiviso. Un gioco che ha un proprio carattere non ne ha bisogno, e per un gioco che si aspetta lettere che nessun carattere contiene non si può fare nulla.
- Luma3DS esegue un solo plugin per gioco. Se un gioco ha il suo in `luma/plugins/<title ID>/`, lì FontSwap non viene eseguito.
- Gli emulatori non hanno una finestra sulla memoria fisica. Lì il plugin mappa il blocco in un altro modo, e i messaggi sul menu HOME non esistono.
- Che cosa è stato provato su una console vera, e che cosa no, è scritto nel [README](../../README.md#what-has-been-tested).

## Dove trovarlo nel codice sorgente

| Argomento | File |
|---|---|
| avvio di un gioco, scrittura, menu HOME | `plugin/source/main.c` |
| scelta del carattere | `src/fontrule.c`, `src/fontrule_ex.c` |
| creazione dei caratteri | `app/source/fontmake.c`, lo stesso per PC in `tools/inplace.py` |
| file di regione | `app/source/main.c` |
