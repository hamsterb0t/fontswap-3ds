# So funktioniert FontSwap

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Diese Seite erklärt, was FontSwap im System macht. Um die App zu benutzen, musst du das nicht wissen. Dafür gibt es die [Anleitung](../tutorial/de.md).

## 1. Das Problem

Ein 3DS hat eine einzige **gemeinsame Schrift**. Beim Start des Systems entpackt ein Systemmodul (NS) die Schrift der Systemregion aus dem Systemspeicher (NAND) in einen festen Bereich des Arbeitsspeichers (RAM). Das HOME-Menü und fast alle Spiele zeichnen ihren Text mit dieser einen Kopie.

Es gibt vier solche Schriften:

| Kurzname | Region | Wichtigste Zeichen |
|---|---|---|
| `std` | Japan, USA, Europa, Australien | lateinische Buchstaben, Kana, japanische Kanji |
| `kr` | Korea | lateinische Buchstaben, Hangul |
| `cn` | China | lateinische Buchstaben, vereinfachtes Chinesisch |
| `tw` | Taiwan | lateinische Buchstaben, traditionelles Chinesisch |

Ein koreanisches Spiel auf einem US-System verlangt Hangul, die Schrift `std` hat keines, und das Spiel zeigt Kästchen.

FontSwap legt die richtige Schrift in diesen Bereich des RAM, kurz bevor das Spiel startet, und für das HOME-Menü wieder die eigene Schrift des Systems. Der NAND wird nur gelesen. Nach einem Neustart füllt NS den Bereich neu, von der Änderung bleibt also nichts übrig.

## 2. Die Teile

| Teil | Wo | Was es macht |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | läuft beim Start jedes Spiels, wählt die Schrift aus und schreibt sie |
| App | `3ds/fontswap.3dsx` | erstellt einmalig die Schriftdateien, erstellt Regionsdateien, verwaltet die Einstellungen |
| Schriftdateien | `3ds/fontswap/fonts/` | auf deinem System aus dessen eigenen Schriften erstellt |

Das Plugin benutzt den Plugin Loader von [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS lädt `default.3gx` in jedes Spiel und führt es **vor** dem ersten Befehl des Spiels aus. Wenn das Plugin fertig ist, startet das Spiel und findet die richtige Schrift vor, als wäre sie schon immer da gewesen.

## 3. Wie eine Schriftdatei aussieht

```
Kopf        Zeilenhöhe und wo die anderen Teile liegen
Bögen       Bilder mit allen Zeichen in gleich großen Feldern, 16 Graustufen
CWDH        die Breite des Zeichens in jedem Feld
CMAP        welches Zeichen in welchem Feld liegt
```

Um ein „A“ zu zeichnen, sucht ein Programm in CMAP das Feld von „A“ und in CWDH seine Breite. Dann kopiert es das Feld aus dem Bogen. Im RAM sind die Teile über Adressen miteinander verbunden, und der Bereich hat Platz für 3.350.400 Byte Schrift. Zwei vollständige Schriften passen nicht hinein.

## 4. Was beim Start eines Spiels passiert

1. Das Plugin fragt Luma3DS nach der Titel-ID des Programms, in dem es läuft. Es macht nur bei Spielen und Demos weiter.
2. Es sucht den Bereich und prüft, ob dort wirklich eine Schrift liegt. Sieht irgendetwas falsch aus, schreibt es nichts.
3. Es liest die Region des Systems aus dem Bereich selbst (eine Zahl dort gibt an, welche der vier Schriften beim Start geladen wurde). Es fragt nicht das Betriebssystem, weil Luma3DS mit der Region des Spiels antworten könnte (siehe Abschnitt 8).
4. Es liest die Region des Spiels aus der Icon-Datei des Spiels. Darin steht eine Liste der erlaubten Regionen.
5. Es wählt die Schrift. Die erste passende Regel gilt:
   1. eine Schrift, die du für dieses Spiel gewählt hast
   2. ein Profil, das dieses Spiel nennt
   3. eine Schrift, die du für die Region des Spiels gewählt hast
   4. ein Profil für die Region des Spiels
   5. die Region in der Regionsdatei des Spiels, `locale.txt`
   6. die Region im Icon des Spiels
   7. die eigene Schrift des Systems
6. Liegt diese Schrift schon im Bereich, wird nichts geschrieben. Damit FontSwap das erkennt, hinterlässt es an einer unbenutzten Stelle des Bereichs einen kleinen Vermerk (`FSWP` und den Namen der Schrift).
7. Andernfalls schreibt es die Schrift, und das Spiel startet.

Spiele, die in jeder Region laufen, bekommen die eigene Schrift des Systems. Was entschieden wurde, steht in `3ds/fontswap/plugin.log`.

## 5. Eine Schrift für zwei Programme

Das HOME-Menü läuft hinter dem Spiel weiter und benutzt denselben Bereich. Das macht einen einfachen Austausch der Schriften schwierig: Text, den das HOME-Menü schon angeordnet hat, merkt es sich als **Positionen von Feldern**, nicht als Zeichen. Wird eine andere Schrift eingesetzt, enthalten dieselben Felder andere Zeichen, und das HOME-Menü zeigt falsche an.

Für koreanische Spiele auf japanischen, amerikanischen und europäischen Systemen erstellt die App deshalb eine besondere Schrift, `dual_std_kr.bcfnt`:

- Sie beginnt als genaue Kopie der Schrift `std`. Jedes Zeichen, das bleibt, behält sein Feld. Text, den das HOME-Menü schon angeordnet hat, bleibt also richtig.
- Die koreanischen Zeichen kommen in leere Felder und in die Felder seltener Kanji. Die Reihenfolge steht fest: zuerst Kanji, die nicht in der japanischen Standardliste der häufigen Kanji stehen (JIS-Stufe 1), und häufige nur, wenn das nicht reicht. Kana sowie griechische und russische Buchstaben werden gemeinsam benutzt.
- Sie hat **zwei Listen** (CMAP) für dieselben Bilder. Die HOME-Liste enthält die Zeichen von `std` und dazu Hangul. Die Spielliste enthält die Zeichen und Breiten der koreanischen Schrift. So hat der Text des Spiels die Breite, die seine Entwickler vorgesehen haben.

```
                 ┌─ HOME-Liste ─→ std-Zeichen + Hangul
ein Satz Felder ─┤
                 └─ Spielliste ─→ Zeichen und Breiten der koreanischen Schrift
```

Beim Wechsel zwischen HOME-Menü und Spiel müssen dann nur zwei Zahlen im Kopf geändert und nicht 3 MB geschrieben werden. Folgt ein amerikanisches oder europäisches Spiel auf ein koreanisches, darf die Schrift bleiben, denn solche Spiele benutzen die seltenen Kanji nicht.

Bei allen anderen Kombinationen, etwa einem chinesischen Spiel auf einem US-System, schreibt das Plugin die vollständige Schrift der Spielregion. Wenn sich das HOME-Menü öffnet oder das Spiel endet, schreibt es wieder die eigene Schrift des Systems.

**Einheitsschrift** (eine Einstellung) benutzt `uni_std_kr.bcfnt`. Diese Schrift enthält die Zeichen von `std` und Hangul mit nur einer Liste und behält mehr von den Kanji. Sie wird nach dem Start des Systems einmal geschrieben und danach nie mehr geändert.

## 6. Schreiben, während andere lesen

Das HOME-Menü kann jederzeit ein Zeichen nachschlagen, auch mitten im Schreiben. Würde es einer halb geschriebenen Adresse folgen, würde es abstürzen. Auf einem New 3DS ist das mit einer frühen Version wirklich passiert. Jetzt arbeitet das Plugin in dieser Reihenfolge:

1. Im Bereich den Vermerk „nicht fertig“ hinterlassen. Wird das System jetzt ausgeschaltet oder das Spiel gewaltsam beendet, weiß der nächste Lauf, dass er noch einmal schreiben muss.
2. Die neuen Tabellen (CWDH und CMAP) an eine Stelle schreiben, die niemand liest, und ihre Adressen vervollständigen.
3. Den Kopf in einem Zug auf die neuen Tabellen umstellen.
4. 60 ms warten, länger als jedes Nachschlagen dauert. Erst danach werden die alten Tabellen überschrieben.
5. Die Bilder schreiben. Schlimmstenfalls sieht ein Zeichen für einen Moment falsch aus, aber nichts kann abstürzen.
6. Den Vermerk durch den Namen der Schrift ersetzen.

Bricht das Lesen der Schriftdatei auf halbem Weg ab, wird die eigene Schrift des Systems wieder eingesetzt.

**Wie das Plugin an den Bereich kommt.** Spiele können den Bereich nur lesen. Luma3DS öffnet für Plugins ein Fenster zum physischen Speicher, und der Bereich liegt immer am Anfang des Teils, der dem Betriebssystem gehört. Durch dieses Fenster schreibt das Plugin. Der Adressraum des Spiels bleibt genau so, wie er war. Das ist wichtig: Mit einer frühen Version, die ihn veränderte, blieb ein Spiel gleich beim Start stehen.

## 7. Zurück zur Schrift des Systems

Luma3DS teilt dem Plugin mit, wenn sich das HOME-Menü öffnet, wenn das Spiel weitergeht und wenn es endet. Ein kleiner zweiter Thread wartet auf diese Meldungen und wechselt jedes Mal die Schrift. Luma3DS leitet sie aus den eigenen Aufrufen des Spiels ab. Die Meldung „Das Spiel geht weiter“ kann deshalb etwas zu früh kommen. Mit der Schrift aus Abschnitt 5 schadet das nicht. Bei einem vollständigen Austausch kann das HOME-Menü für einen Moment falsche Zeichen zeigen.

## 8. Regionsdateien

Manche Spiele fragen das System beim Start nach seiner Region und bleiben stehen, wenn es nicht ihre eigene ist. Luma3DS kann einem einzelnen Spiel eine andere Antwort geben, wenn es eine Datei `luma/titles/<Titel-ID>/locale.txt` gibt, in der zum Beispiel `KOR KO` steht. **Regionsdateien erstellen** schreibt diese Datei für installierte Spiele einer anderen Region. Dabei wird die Sprache deines Systems benutzt, wenn Spiele dieser Region sie haben. Dateien, die schon vorhanden sind, werden nie geändert. Luma3DS liest sie nur, wenn **Enable game patching** eingeschaltet ist.

## 9. Warum die Schriften auf deinem System erstellt werden

Die Schriften gehören Nintendo, deshalb enthält der Download keine. Ein System hat aber auch Schriften anderer Regionen in seinem NAND, und zwar als gewöhnliche Systemdaten, die eine App öffnen darf. Eine Schrift, die nicht vorhanden ist, wird ausgelassen. **Schriftdateien erstellen** entpackt sie, erstellt die besonderen Schriften und speichert alles auf der SD Card. Jede Datei bekommt ihren Namen erst, wenn sie vollständig ist. Eine halb geschriebene Datei wird also nie benutzt. Fehlt auf dem System eine Schrift, die die App braucht, fragt sie zuerst und installiert dann das Original von Nintendos Update-Server (WLAN nötig). Nur dann schreibt sie in den Systemspeicher. Eine vorhandene Schrift wird nur ersetzt, wenn du es auswählst: Ist die koreanische Schrift des Systems nicht das Original (zum Beispiel eine kombinierte koreanisch-japanische Schrift), fragt die App, ob du die **Originalschrift wiederherstellen** oder die **jetzige Schrift behalten** und die Dateien daraus erstellen willst. Starte das System nach dem Wiederherstellen neu.

Denselben Programmcode gibt es auch für den PC (`tools/inplace.py`). Die Tests vergleichen beide, und auf einem koreanischen System waren die Dateien Byte für Byte gleich.

## 10. Grenzen

- Nur die gemeinsame Schrift wird ausgetauscht. Ein Spiel, das seine eigene Schrift mitbringt, braucht das nicht. Einem Spiel, das Zeichen erwartet, die keine Schrift hat, ist nicht zu helfen.
- Luma3DS führt in einem Spiel nur ein Plugin aus. Hat ein Spiel sein eigenes in `luma/plugins/<Titel-ID>/`, läuft FontSwap dort nicht.
- Emulatoren haben kein Fenster zum physischen Speicher. Dort bindet das Plugin den Bereich auf andere Weise ein, und die Meldungen über das HOME-Menü gibt es nicht.
- Was auf einem echten System getestet wurde und was nicht, steht in der [README](../../README.md#what-has-been-tested).

## Wo es im Quellcode steht

| Thema | Datei |
|---|---|
| Start eines Spiels, Schreiben, HOME-Menü | `plugin/source/main.c` |
| Auswahl der Schrift | `src/fontrule.c`, `src/fontrule_ex.c` |
| Erstellen der Schriften | `app/source/fontmake.c`, dasselbe für den PC in `tools/inplace.py` |
| Regionsdateien | `app/source/main.c` |
