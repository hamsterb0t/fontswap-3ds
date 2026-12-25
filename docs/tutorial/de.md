# FontSwap für Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Ein 3DS kennt nur die Schriftzeichen seiner eigenen Region richtig. Ein koreanisches Spiel auf einem amerikanischen System kann zum Beispiel leere Kästchen statt Text zeigen. FontSwap setzt beim Start eines Spiels die passende Schrift ein und beim Beenden wieder die des Systems.

- Funktioniert bei jedem Spiel automatisch
- Erkennt die Region jedes Spiels selbst, du musst nichts einstellen
- Ändert nur die Schrift im Arbeitsspeicher. In den Systemspeicher (NAND) wird nichts geschrieben, und ein Neustart stellt alles wieder her
- Die Schriftdateien werden auf deinem eigenen System aus den Schriften erstellt, die schon darin sind

## 1. Was du brauchst

- Ein System mit **Luma3DS 13 oder neuer** (Custom Firmware). Falls noch nicht vorhanden, folge zuerst [3ds.hacks.guide](https://3ds.hacks.guide/)
- Etwa 20 MB freien Platz auf der SD Card

## 2. Dateien kopieren

1. Lade `fontswap-3ds-v1.3.zip` von der Releases-Seite herunter und entpacke es.
2. Schalte das System aus und stecke die SD Card in den PC.
3. Falls es `luma/plugins/default.3gx` auf der SD Card schon gibt, benenne die Datei zuerst um. Es kann immer nur ein solches Plugin benutzt werden.
4. Kopiere die Ordner `luma` und `3ds` aus der Zip-Datei in das Hauptverzeichnis der SD Card. Wenn du gefragt wirst, führe die Ordner zusammen.
5. Setze die SD Card wieder ein. **Halte SELECT gedrückt**, während du das System einschaltest.
6. Aktiviere im Luma3DS-Menü **Enable game patching** und drücke START zum Speichern.

## 3. Plugin Loader einschalten

1. Drücke gleichzeitig **L + Steuerkreuz unten + SELECT**. Das Rosalina-Menü öffnet sich.
2. Stelle **Plugin Loader** auf **[Enabled]**.
3. Wähle **Save settings**, damit die Einstellung nach einem Neustart erhalten bleibt, falls deine Luma3DS-Version diesen Eintrag hat.
4. Drücke B, um das Menü zu verlassen.

## 4. Schriftdateien erstellen (einmalig)

Die Schriften gehören Nintendo und sind deshalb nicht im Download. Die App erstellt die Dateien aus den Schriften deines Systems. Ein PC ist nicht nötig.

1. Öffne den Homebrew Launcher und starte **FontSwap**.
2. FontSwap erstellt die Schriftdateien von selbst. Warte, bis **Schriftdateien erstellt** erscheint. Schalte das System nicht aus. Fehlt auf dem System eine Schrift, fragt die App, ob sie installiert werden soll: Tippe auf **Installieren**.
3. Wenn die Schaltfläche **Regionsdateien erstellen** zu sehen ist, tippe auch darauf. Spiele aus anderen Regionen brauchen diese kleinen Dateien, um richtig zu starten.
4. Wenn auf dem oberen Bildschirm **Alles bereit. Mehr ist nicht nötig.** steht, beende die App mit START.

![Schriftdateien erstellen](../images/make-de.png) ![Alles bereit. Mehr ist nicht nötig.](../images/ready-de.png)

## 5. Spielen

Starte einfach ein Spiel, mehr ist nicht nötig. Wenn du neue Spiele aus anderen Regionen installiert hast, öffne FontSwap noch einmal und tippe auf **Regionsdateien erstellen**, falls die Schaltfläche erscheint.

- **Automatisch (empfohlen)**: Jedes Spiel bekommt die Schriftzeichen seiner eigenen Region
- **Einheitsschrift (immer dieselbe)**: immer dieselbe Schrift für Koreanisch und Japanisch. Seltene japanische Zeichen können fehlen. Noch nicht auf einem echten System getestet und nur für japanische, amerikanische und europäische Systeme verfügbar

## 6. Ausschalten oder entfernen

Stelle Plugin Loader im Rosalina-Menü auf [Disabled] oder lösche `luma/plugins/default.3gx`, und starte danach das System neu. Den Ordner `3ds/fontswap` kannst du ebenfalls löschen.

## 7. Wenn etwas nicht klappt

**Der Text im Spiel fehlt immer noch**  
Prüfe, ob Plugin Loader auf [Enabled] steht und FontSwap „Alles bereit. Mehr ist nicht nötig.“ anzeigt.

**Ein Spiel hängt sich beim Start auf**  
Öffne FontSwap und tippe auf Regionsdateien erstellen. Wenn es weiterhin hängt, stelle Plugin Loader auf [Disabled], solange du dieses Spiel spielst. Prüfe auch, ob Enable game patching eingeschaltet ist (dazu beim Einschalten SELECT gedrückt halten).

**„Outdated plugin loader“ erscheint**  
Aktualisiere Luma3DS auf die neueste Version.

**Die Schriftdateien lassen sich nicht erstellen**  
Prüfe, ob auf der SD Card genug Platz frei ist und ob sie nicht schreibgeschützt ist, und versuche es dann noch einmal. Fehlt auf dem System eine Schrift, die die App braucht, fragt sie zuerst und installiert dann das Original von Nintendos Update-Server (WLAN nötig). Nur dann schreibt sie in den Systemspeicher. Eine vorhandene Schrift wird nur ersetzt, wenn du es auswählst: Ist die koreanische Schrift des Systems nicht das Original (zum Beispiel eine kombinierte koreanisch-japanische Schrift), fragt die App, ob du die **Originalschrift wiederherstellen** oder die **jetzige Schrift behalten** und die Dateien daraus erstellen willst. Starte das System nach dem Wiederherstellen neu.

**Manche Menüs zeigen falsche Zeichen**  
Starte das System neu. Die Originalschrift wird wieder geladen.

## 8. Getestete Systeme

Getestet wurde nur auf diesen echten Systemen:

| System | Systemversion | Luma3DS | Was getestet wurde |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Koreanische und amerikanische Spiele im automatischen Modus. |
| Älterer 3DS (Korea) | 11.16.0-42K | 13.5 | Schriftdateien über die Schaltfläche in der App erstellen (nur auf diesem System). Spiele wurden darauf nicht ausprobiert |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | die Schaltfläche Schriftdateien erstellen funktioniert (Meldung eines Nutzers) |

Die ersten beiden Zeilen wurden mit Version 1.0 getestet. Version 1.1 ändert, wie die Schriftdateien erstellt werden und was der Bildschirm bei einem Fehler anzeigt; das wurde nur im Emulator ausprobiert. Die automatische Reparatur aus Version 1.2 wurde nur am PC getestet, nicht auf einem System.

**Alles andere wurde nicht auf einem echten System getestet.** Andere Regionen, Modelle und Versionen wurden höchstens im Emulator oder in einer Simulation ausprobiert. Sichere zuerst die SD Card und berichte uns in einem Issue, wie es gelaufen ist.
