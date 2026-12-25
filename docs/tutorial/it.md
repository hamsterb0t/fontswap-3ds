# FontSwap per Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Un 3DS sa mostrare bene solo le lettere della propria regione. Un gioco coreano su una console americana, per esempio, può mostrare quadratini vuoti al posto del testo. FontSwap carica il carattere giusto quando avvii un gioco e rimette quello della console quando esci dal gioco.

- Funziona da solo con ogni gioco
- Riconosce da solo la regione di ogni gioco, quindi non c'è nulla da impostare
- Cambia solo il carattere nella memoria di lavoro (RAM). Non scrive nulla nella memoria interna della console (NAND) e un riavvio riporta tutto com'era
- I file dei caratteri vengono creati sulla tua console a partire dai caratteri già presenti al suo interno

## 1. Cosa serve

- Una console con **Luma3DS 13 o successivo** (custom firmware). Se non ce l'hai ancora, segui prima [3ds.hacks.guide](https://3ds.hacks.guide/)
- Circa 20 MB liberi sulla scheda SD

## 2. Copia i file

1. Scarica `fontswap-3ds-v1.3.zip` dalla pagina Releases ed estrai i file.
2. Spegni la console e inserisci la scheda SD nel PC.
3. Se sulla scheda SD esiste già `luma/plugins/default.3gx`, prima rinominalo. Si può usare un solo plugin di questo tipo alla volta.
4. Copia le cartelle `luma` e `3ds` nella cartella principale della scheda SD. Se richiesto, unisci le cartelle.
5. Rimetti la scheda SD nella console. **Tieni premuto SELECT** mentre la accendi.
6. Nel menu di Luma3DS attiva **Enable game patching**, poi premi START per salvare.

## 3. Attiva il Plugin Loader

1. Premi insieme **L + Giù sulla croce direzionale + SELECT**. Si apre il menu Rosalina.
2. Imposta **Plugin Loader** su **[Enabled]**.
3. Se la tua versione di Luma3DS ha la voce **Save settings**, sceglila: così l'impostazione resta anche dopo un riavvio.
4. Premi B per uscire dal menu.

## 4. Crea i file dei caratteri (una volta sola)

I caratteri appartengono a Nintendo, quindi non sono nel download. L'app crea i file con i caratteri della tua console. Non serve un PC.

1. Apri l'Homebrew Launcher e avvia **FontSwap**.
2. FontSwap crea da solo i file dei caratteri. Attendi il messaggio **File dei caratteri creati**. Non spegnere la console. Se nella console manca un carattere, l'app chiede se installarlo: tocca **Installa**.
3. Se appare il pulsante **Crea i file di regione**, tocca anche quello. I giochi di altre regioni hanno bisogno di questi piccoli file per avviarsi correttamente.
4. Quando lo schermo superiore mostra **Tutto pronto. Non serve altro.**, premi START per uscire.

![Crea i file dei caratteri](../images/make-it.png) ![Tutto pronto. Non serve altro.](../images/ready-it.png)

## 5. Gioca

Avvia un gioco: è tutto qui. Dopo aver installato nuovi giochi di altre regioni, apri di nuovo FontSwap e tocca **Crea i file di regione** se appare.

- **Automatica (consigliata)**: ogni gioco usa il carattere della sua regione
- **Carattere unificato (sempre lo stesso)**: si usa sempre un unico carattere che contiene coreano e giapponese. Possono mancare alcuni kanji rari. Non ancora provato su una console vera; funziona solo su console giapponesi, americane ed europee

## 6. Disattivare o rimuovere

Imposta Plugin Loader su [Disabled] nel menu Rosalina, oppure elimina `luma/plugins/default.3gx`, poi riavvia la console. Puoi eliminare anche la cartella `3ds/fontswap`.

## 7. Se qualcosa non va

**Nel gioco il testo manca ancora**  
Controlla che FontSwap mostri "Tutto pronto. Non serve altro." e che Plugin Loader sia su [Enabled].

**Un gioco si blocca all'avvio**  
Apri FontSwap e tocca Crea i file di regione. Se si blocca ancora, imposta Plugin Loader su [Disabled] per quel gioco. Controlla anche che Enable game patching sia attivo (tieni premuto SELECT all'accensione).

**Appare "Outdated plugin loader"**  
Aggiorna Luma3DS all'ultima versione.

**La creazione dei file dei caratteri non riesce**  
Controlla che sulla scheda SD ci sia abbastanza spazio libero e che non sia protetta da scrittura, poi riprova. Se nella console manca un carattere necessario, l'app chiede prima conferma e poi installa quello originale dal server di aggiornamento di Nintendo (serve il Wi-Fi). È l'unico caso in cui scrive nella memoria della console. Un carattere già presente viene sostituito solo se lo scegli tu: se il carattere coreano della console non è quello originale (per esempio un carattere coreano e giapponese combinato), l'app chiede se vuoi che **ripristini il carattere originale** o **mantenga il carattere attuale** e crei i file con quello. Dopo il ripristino riavvia la console.

**Alcuni menu mostrano lettere sbagliate**  
Riavvia la console: viene ricaricato il carattere originale.

## 8. Console provate

Per le prove sono state usate solo queste console vere:

| Console | Versione del sistema | Luma3DS | Cosa è stato provato |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Giochi coreani e americani in modalità automatica. |
| 3DS vecchio modello (Corea) | 11.16.0-42K | 13.5 | Creazione dei file dei caratteri con il pulsante dell'app (solo su questa console). Su questa console non sono stati provati giochi |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | il pulsante Crea i file dei caratteri funziona (segnalazione di un utente) |

Le prime due righe sono state provate con la versione 1.0. La versione 1.1 cambia il modo in cui vengono creati i file dei caratteri e ciò che lo schermo mostra in caso di errore; è stata provata solo in un emulatore. La riparazione automatica aggiunta nella versione 1.2 è stata provata solo su PC, non su una console.

**Nient'altro è stato provato su una console vera.** Altre regioni, modelli e versioni sono stati provati al massimo in un emulatore o con una simulazione. Fai prima una copia di backup della scheda SD e facci sapere com'è andata aprendo una issue.
