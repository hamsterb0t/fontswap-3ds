[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# FontSwap per Nintendo 3DS

Un 3DS sa mostrare bene solo le lettere della propria regione. I giochi di altre regioni possono mostrare quadratini vuoti al posto del testo. FontSwap dà da solo a ogni gioco un carattere con le lettere giuste e poi rimette quello della console.

**[Guida passo passo](../tutorial/it.md)**: installazione e uso, con immagini.

| Primo avvio: tocca **Crea i file dei caratteri** | Dopo: nient'altro da fare |
|---|---|
| ![First start](../images/make-it.png) | ![Ready](../images/ready-it.png) |

Testo coreano con il carattere di una console americana. È un piccolo programma di prova in un emulatore, non un gioco:

| Senza FontSwap | Con FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## Cosa fa

- Legge la regione di un gioco all'avvio e sostituisce il carattere condiviso in memoria
- Niente da impostare per ogni gioco. Se vuoi, ci sono le impostazioni avanzate
- I file dei caratteri vengono creati **sulla tua console**, a partire dai caratteri già presenti al suo interno. Non serve un PC
- Non scrive nulla nella memoria interna della console (NAND). Un riavvio riporta tutto com'era. Se nella console manca un carattere necessario, l'app chiede prima conferma e poi installa quello originale dal server di aggiornamento di Nintendo (serve il Wi-Fi). È l'unico caso in cui scrive nella memoria della console. Un carattere già presente viene sostituito solo se lo scegli tu: se il carattere coreano della console non è quello originale (per esempio un carattere coreano e giapponese combinato), l'app chiede se vuoi che **ripristini il carattere originale** o **mantenga il carattere attuale** e crei i file con quello. Dopo il ripristino riavvia la console.
- App in 12 lingue

## Installazione in breve

1. Serve una console con [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 o successivo.
2. Scarica lo zip da **Releases** e copia `luma` e `3ds` nella cartella principale della scheda SD.
3. Accendi la console tenendo premuto SELECT, attiva **Enable game patching** e premi START.
4. Premi L + Giù sulla croce direzionale + SELECT, imposta **Plugin Loader** su **[Enabled]** e scegli **Save settings**.
5. Apri **FontSwap** dall'Homebrew Launcher: crea da solo i file dei caratteri. Poi tocca **Crea i file di regione**, se appare.

Se hai già un altro `luma/plugins/default.3gx`, prima rinominalo. Se ne può usare solo uno.

## Console provate

| Console | Versione del sistema | Luma3DS | Cosa è stato provato |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | modalità automatica con giochi coreani e americani |
| 3DS vecchio modello (Corea) | 11.16.0-42K | 13.5 | il pulsante **Crea i file dei caratteri**. I file erano identici a quelli creati su un PC. Su questa console non sono stati provati giochi |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | il pulsante **Crea i file dei caratteri** funziona (segnalazione di un utente) |

Le prime due righe sono state provate con la versione 1.0. La versione 1.1 cambia il modo in cui vengono creati i file dei caratteri e ciò che lo schermo mostra in caso di errore; è stata provata solo in un emulatore. La riparazione automatica aggiunta nella versione 1.2 è stata provata solo su PC, non su una console.

I testi dell'app sono stati rivisti dopo queste prove. I nuovi testi sono stati controllati solo in un emulatore.

**Nient'altro è stato provato su una console vera.** Il pulsante **Crea i file dei caratteri** su console americane, giapponesi, cinesi e taiwanesi e l'impostazione «Carattere unificato» sono stati provati solo in un emulatore. I giochi sui vecchi modelli e su console di altre regioni sono stati provati solo con una simulazione. Altre versioni del sistema o di Luma3DS non sono state provate.

Se fai una prova su un'altra console, facci sapere com'è andata aprendo una issue.

## Nessun file di Nintendo

Né questo repository né il download contengono caratteri. Non condividere i file dei caratteri creati sulla tua console e non allegarli alle issue.

## Come funziona

Come funziona il carattere condiviso del 3DS, come il plugin lo sostituisce mentre altri programmi lo leggono e perché il menu HOME mantiene le sue lettere.

**[Leggi come funziona](../how-it-works/it.md)**

## Per gli sviluppatori

Vedi [docs/BUILD.md](../BUILD.md) (in inglese).

| Cartella | Contenuto |
|---|---|
| `plugin/` | il plugin che cambia il carattere all'avvio di un gioco |
| `app/` | l'app FontSwap |
| `src/`, `include/` | le regole per scegliere il carattere (comuni a entrambi) |
| `tools/` | lo stesso strumento di creazione dei caratteri, per PC, e gli strumenti per preparare il plugin e il pacchetto da pubblicare |
| `tests/` | test da eseguire su PC |

## Licenza

[MIT License](../../LICENSE). Le librerie hanno le proprie licenze: [THIRD_PARTY.md](../../THIRD_PARTY.md).

Questo è un progetto non ufficiale creato da fan. Non è prodotto né supportato da Nintendo. Nintendo 3DS è un marchio di Nintendo. Usalo a tuo rischio e conserva un backup.
