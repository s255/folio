# Folio

Ein Tag auf einem Blatt. Folio setzt Aufgaben, Termine, Wetter, einen Weg und eine Notiz auf ein querliegendes A4. Kontakte und eine Fläche bleiben liniert, zum Schreiben mit dem Stift. Die obere Reihe steht auf dem Kopf. Die obere Hälfte nach hinten falten, dann den Titel nach vorn.

Die Idee stammt von [Paper Phone](https://specialprojects.studio/project/paper-phone/) von Special Projects. Folio ist ein eigenes Programm für Omarchy und enthält weder deren Code noch deren Bilder.

![Das Blatt](images/sheet.png)

Beim Öffnen liegt das Blatt da. Das Wetter wird geholt. Enter stellt die Fragen. Eine leere Zeile und Enter gehen weiter. Hoch und Runter wählen eine Zeile, die Rücktaste löscht sie.

## Tasten

| Taste | |
| --- | --- |
| `Enter` | Fragen stellen. Im Terminal übernimmt Enter die Zeile, eine leere Zeile geht weiter |
| `1` … `8` | Feld wählen |
| `Hoch` `Runter` | Zeile wählen |
| `Rücktaste` | Gewählte Zeile löschen |
| `H` `L` | Vorheriges und nächstes Feld |
| `W` | Wetter neu holen |
| `Space` | Blatt als PDF ausgeben |
| `Ctrl+Z` | Rückgängig |
| `Ctrl+Shift+Z` | Wiederholen |
| `?` | Kurzbefehle |
| `Q` | Beenden |
| `Esc` | Vom Terminal zum Blatt |

Gefragt wird nach Aufgaben, Terminen, Weg, Notiz und Name. Das Wetter kommt von allein.

Zeilen bleiben Text. Termine sehen aus wie `09:00 Markt`, Aufgaben wie `[ ] Brot`. Beim Weg tippst du das Ziel, zum Beispiel `Markt`. Darunter steht die Entfernung in Kilometern, Luftlinie. Der Ort wird nicht auf das Blatt geschrieben.

## Datei

Das Heft liegt in `$XDG_DATA_HOME/folio/booklet.json`, sonst in `~/.local/share/folio/booklet.json`. Eine ungültige Datei wird nicht überschrieben. Space schreibt `folio-JJJJ-MM-TT.pdf` nach `~/Documents/folio/` und öffnet sie.

```text
folio export --out blatt.pdf --json
folio skill install
```

## Bauen

```text
./bin/build
./bin/test
./bin/install
```
