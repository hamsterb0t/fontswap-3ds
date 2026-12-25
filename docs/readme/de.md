[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# FontSwap für Nintendo 3DS

Ein 3DS kennt nur die Schriftzeichen seiner eigenen Region richtig. Spiele aus anderen Regionen können leere Kästchen statt Text zeigen. FontSwap gibt jedem Spiel automatisch eine Schrift mit den passenden Zeichen und setzt danach wieder die des Systems ein.

**[Schritt-für-Schritt-Anleitung](../tutorial/de.md)**: Installation und Benutzung, mit Bildern.

| Erster Start: Tippe auf **Schriftdateien erstellen** | Danach: nichts weiter zu tun |
|---|---|
| ![First start](../images/make-de.png) | ![Ready](../images/ready-de.png) |

Koreanischer Text mit der Schrift eines US-Systems. Das ist ein kleines Testprogramm in einem Emulator, kein Spiel:

| Ohne FontSwap | Mit FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## Funktionen

- Liest beim Start eines Spiels dessen Region und tauscht die gemeinsame Schrift im Arbeitsspeicher aus
- Für einzelne Spiele ist nichts einzustellen. Wer möchte, findet erweiterte Einstellungen
- Die Schriftdateien werden **auf deinem System** aus den Schriften erstellt, die schon darin sind. Ein PC ist nicht nötig
- In den Systemspeicher (NAND) wird nichts geschrieben. Ein Neustart stellt alles wieder her. Fehlt auf dem System eine Schrift, die die App braucht, fragt sie zuerst und installiert dann das Original von Nintendos Update-Server (WLAN nötig). Nur dann schreibt sie in den Systemspeicher. Eine vorhandene Schrift wird nur ersetzt, wenn du es auswählst: Ist die koreanische Schrift des Systems nicht das Original (zum Beispiel eine kombinierte koreanisch-japanische Schrift), fragt die App, ob du die **Originalschrift wiederherstellen** oder die **jetzige Schrift behalten** und die Dateien daraus erstellen willst. Starte das System nach dem Wiederherstellen neu.
- App in 12 Sprachen

## Installation in Kürze

1. Du brauchst ein System mit [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 oder neuer.
2. Lade die Zip-Datei unter **Releases** herunter und kopiere `luma` und `3ds` ins Hauptverzeichnis der SD Card.
3. Halte beim Einschalten SELECT gedrückt, aktiviere **Enable game patching** und drücke START.
4. Drücke L + Steuerkreuz unten + SELECT, stelle **Plugin Loader** auf **[Enabled]** und wähle **Save settings**.
5. Öffne **FontSwap** im Homebrew Launcher. Die Schriftdateien erstellt es von selbst. Tippe danach auf **Regionsdateien erstellen**, falls es angezeigt wird.

Wenn du schon eine andere `luma/plugins/default.3gx` hast, benenne sie zuerst um. Es kann nur eine benutzt werden.

## Testumgebung

| System | Systemversion | Luma3DS | Was getestet wurde |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | automatischer Modus mit koreanischen und amerikanischen Spielen |
| Älterer 3DS (Korea) | 11.16.0-42K | 13.5 | die Schaltfläche **Schriftdateien erstellen**. Die Dateien waren identisch mit den am PC erstellten. Spiele wurden auf diesem System nicht ausprobiert |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | die Schaltfläche **Schriftdateien erstellen** funktioniert (Meldung eines Nutzers) |

Die ersten beiden Zeilen wurden mit Version 1.0 getestet. Version 1.1 ändert, wie die Schriftdateien erstellt werden und was der Bildschirm bei einem Fehler anzeigt; das wurde nur im Emulator ausprobiert. Die automatische Reparatur aus Version 1.2 wurde nur am PC getestet, nicht auf einem System.

Die Texte der App wurden nach diesen Tests überarbeitet. Die neuen Texte wurden nur in einem Emulator geprüft.

**Alles andere wurde nicht auf einem echten System getestet.** Die Schaltfläche **Schriftdateien erstellen** auf amerikanischen, japanischen, chinesischen und taiwanischen Systemen und die Einstellung „Einheitsschrift“ wurden nur in einem Emulator ausprobiert. Spiele auf älteren Modellen und auf Systemen anderer Regionen wurden nur per Simulation ausprobiert. Andere Versionen des Systems oder von Luma3DS wurden nicht ausprobiert.

Wenn du es auf einem anderen System ausprobierst, berichte uns bitte in einem Issue, wie es gelaufen ist.

## Keine Dateien von Nintendo

Weder dieses Repository noch der Download enthält Schriften. Bitte gib die auf deinem System erstellten Schriftdateien nicht weiter und hänge sie nicht an Issues an.

## Wie es funktioniert

Wie die gemeinsame Schrift des 3DS funktioniert, wie das Plugin sie austauscht, während andere Programme sie lesen, und warum das HOME-Menü seine Zeichen behält.

**[Funktionsweise lesen](../how-it-works/de.md)**

## Für Entwickler

Siehe [docs/BUILD.md](../BUILD.md) (auf Englisch).

| Ordner | Inhalt |
|---|---|
| `plugin/` | das Plugin, das beim Start eines Spiels die Schrift tauscht |
| `app/` | die FontSwap-App |
| `src/`, `include/` | die Regeln für die Wahl der Schrift (von beiden benutzt) |
| `tools/` | dieselbe Schrifterstellung für den PC, Packprogramme für Plugin und Download |
| `tests/` | Tests, die am PC laufen |

## Lizenz

[MIT License](../../LICENSE). Bibliotheken haben ihre eigenen Lizenzen: [THIRD_PARTY.md](../../THIRD_PARTY.md).

Dies ist ein inoffizielles Fanprojekt. Es wird nicht von Nintendo hergestellt oder unterstützt. Nintendo 3DS ist eine Marke von Nintendo. Benutzung auf eigene Gefahr; mach vorher eine Sicherung.
